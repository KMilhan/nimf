/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-im.c
 * This file is part of Nimfx.
 *
 * Copyright (C) 2015-2019 Hodong Kim <cogniti@gmail.com>
 *
 * Nimfx is free software: you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as published
 * by the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Nimfx is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program;  If not, see <http://www.gnu.org/licenses/>.
 */

#include "nimfx-profile-private.h"
#include "nimfx-im.h"
#include <string.h>
#include "nimfx-marshalers-private.h"
#include "nimfx-message-private.h"
#include <errno.h>
#include <glib/gstdio.h>
#include <gio/gunixsocketaddress.h>
#include "nimfx-utils.h"
#include <stdlib.h>

enum {
  PREEDIT_START,
  PREEDIT_END,
  PREEDIT_CHANGED,
  COMMIT,
  RETRIEVE_SURROUNDING,
  DELETE_SURROUNDING,
  BEEP,
  LAST_SIGNAL
};

static guint         im_signals[LAST_SIGNAL] = { 0 };
static GMainContext *nimfx_im_context        = NULL;
static GSource      *nimfx_im_socket_source  = NULL;
static GSource      *nimfx_im_default_source = NULL;
static GHashTable   *nimfx_im_table          = NULL;
static NimfxResult  *nimfx_im_result         = NULL;
static GSocket      *nimfx_im_socket         = NULL;
static gchar        *nimfx_im_socket_path    = NULL;
static GRecMutex     nimfx_im_mutex;

struct _NimfxIMPrivate
{
  GObject parent_instance;

  gchar             *preedit_string;
  NimfxPreeditAttr **preedit_attrs;
  gint               cursor_pos;

  guint16       id;
  GFileMonitor *monitor;
  gulong        monitor_handler;
  uid_t         uid;
  gboolean      created;
  /* Set while a new server context receives its first messages. */
  gboolean      creating;
  /* Sent again to each new server context. */
  gboolean      focused;
  gboolean      use_preedit;
  gboolean      password_mode;
  /* Last location sent to the current server context. */
  NimfxRectangle cursor_area;
  gboolean       has_cursor_area;
};

G_DEFINE_TYPE_WITH_PRIVATE (NimfxIM, nimfx_im, G_TYPE_OBJECT);

static uid_t
get_login_uid (void)
{
  g_autofree gchar *nptr = NULL;
  gsize  length;
  uid_t  uid;

  if (!g_file_get_contents ("/proc/self/loginuid", &nptr, &length, NULL))
    return -1;

  errno = 0;
  uid = strtol (nptr, NULL, 10);

  if (errno)
    return -1;
  else
    return uid;
}

static gboolean
rectangle_equal (const NimfxRectangle *a, const NimfxRectangle *b)
{
  return a->x == b->x && a->y == b->y &&
         a->width == b->width && a->height == b->height;
}

static gboolean
nimfx_im_is_connected ()
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return nimfx_im_socket && g_socket_is_connected (nimfx_im_socket);
}

/* Profiled separately from the toolkit handlers that the emission runs. */
#define EMIT_PROFILED(message, ...) G_STMT_START { \
  NIMFX_PROFILE_SCOPE (NIMFX_PROFILE_CLIENT_SIGNAL, (message)->header.type); \
  g_signal_emit (__VA_ARGS__); \
} G_STMT_END

static void
update_preedit_state (NimfxIM *im, const NimfxMessage *message)
{
  NIMFX_PROFILE_SCOPE (NIMFX_PROFILE_CLIENT_STATE, message->header.type);
  gint i;

  g_free (im->priv->preedit_string);
  im->priv->preedit_string = g_strndup (message->data,
                                        message->header.data_len - 1 - sizeof (gint));

  gint str_len = strlen (message->data);
  gint n_attr = (message->header.data_len - str_len - 1 - sizeof (gint)) /
                 sizeof (NimfxPreeditAttr);

  nimfx_preedit_attr_freev (im->priv->preedit_attrs);
  im->priv->preedit_attrs = g_malloc0_n (n_attr + 1, sizeof (NimfxPreeditAttr *));

  for (i = 0; i < n_attr; i++)
    im->priv->preedit_attrs[i] = g_memdup2 (message->data + str_len + 1 + i * sizeof (NimfxPreeditAttr),
                                           sizeof (NimfxPreeditAttr));

  im->priv->preedit_attrs[n_attr] = NULL;

  memcpy (&im->priv->cursor_pos,
          message->data + message->header.data_len - sizeof (gint),
          sizeof (gint));
}

static gboolean
dispatch_incoming_message (GSocket     *socket,
                           GIOCondition condition)
{
  g_debug (G_STRLOC ": %s: socket fd:%d", G_STRFUNC, g_socket_get_fd (socket));

  g_autoptr(NimfxMessage) message = NULL;
  g_autoptr(GObject) context = NULL;

  if (!(condition & (G_IO_HUP | G_IO_ERR)))
    message = nimfx_recv_message (socket);

  if (message == NULL)
  {
    nimfx_im_result->cancelled = TRUE;
    g_clear_pointer (&nimfx_im_result->reply, nimfx_message_unref);
    nimfx_im_result->is_dispatched = TRUE;
    g_debug (G_STRLOC ": %s: G_IO_HUP | G_IO_ERR", G_STRFUNC);
    /* Because two GSource is created over one socket,
     * when G_IO_HUP | G_IO_ERR, callback can run two times.
     * the following code avoid that callback runs two times. */
    GSource *source = g_main_current_source ();

    if (source == nimfx_im_default_source)
      g_source_destroy (nimfx_im_socket_source);
    else if (source == nimfx_im_socket_source)
      g_source_destroy (nimfx_im_default_source);

    if (!g_socket_is_closed (socket))
      g_socket_close (socket, NULL);

    gpointer       im;
    GHashTableIter iter;

    g_hash_table_iter_init (&iter, nimfx_im_table);

    while (g_hash_table_iter_next (&iter, NULL, &im))
      NIMFX_IM (im)->priv->created = FALSE;

    return G_SOURCE_REMOVE;
  }

  NIMFX_PROFILE_SCOPE (NIMFX_PROFILE_CLIENT_DISPATCH, message->header.type);
  gboolean retval;

  NimfxIM *im;
  im = g_hash_table_lookup (nimfx_im_table,
                            GUINT_TO_POINTER (message->header.icid));

  switch (message->header.type)
  {
    case NIMFX_MESSAGE_PREEDIT_START:
    case NIMFX_MESSAGE_PREEDIT_END:
    case NIMFX_MESSAGE_PREEDIT_CHANGED:
    case NIMFX_MESSAGE_COMMIT:
    case NIMFX_MESSAGE_RETRIEVE_SURROUNDING:
    case NIMFX_MESSAGE_DELETE_SURROUNDING:
    case NIMFX_MESSAGE_BEEP:
      if (im == NULL)
      {
        gboolean handled = FALSE;
        gboolean boolean_reply = message->header.type == NIMFX_MESSAGE_RETRIEVE_SURROUNDING ||
                                  message->header.type == NIMFX_MESSAGE_DELETE_SURROUNDING;
        nimfx_send_message (socket, message->header.icid, message->header.type + 1,
                            boolean_reply ? &handled : NULL,
                            boolean_reply ? sizeof handled : 0, NULL);
        return G_SOURCE_CONTINUE;
      }
      context = g_object_ref (G_OBJECT (im));
      break;
    default:
      break;
  }

  switch (message->header.type)
  {
    /* signals */
    case NIMFX_MESSAGE_PREEDIT_START:
      EMIT_PROFILED (message, im, im_signals[PREEDIT_START], 0);
      nimfx_send_message (socket, im->priv->id, NIMFX_MESSAGE_PREEDIT_START_REPLY,
                          NULL, 0, NULL);
      break;
    case NIMFX_MESSAGE_PREEDIT_END:
      EMIT_PROFILED (message, im, im_signals[PREEDIT_END], 0);
      nimfx_send_message (socket, im->priv->id, NIMFX_MESSAGE_PREEDIT_END_REPLY,
                          NULL, 0, NULL);
      break;
    case NIMFX_MESSAGE_PREEDIT_CHANGED:
      update_preedit_state (im, message);
      EMIT_PROFILED (message, im, im_signals[PREEDIT_CHANGED], 0);
      nimfx_send_message (socket, im->priv->id,
                          NIMFX_MESSAGE_PREEDIT_CHANGED_REPLY, NULL, 0, NULL);
      break;
    case NIMFX_MESSAGE_COMMIT:
      EMIT_PROFILED (message, im, im_signals[COMMIT], 0, (const gchar *) message->data);
      nimfx_send_message (socket, im->priv->id, NIMFX_MESSAGE_COMMIT_REPLY,
                          NULL, 0, NULL);
      break;
    case NIMFX_MESSAGE_RETRIEVE_SURROUNDING:
      EMIT_PROFILED (message, im, im_signals[RETRIEVE_SURROUNDING], 0, &retval);
      nimfx_send_message (socket, im->priv->id,
                          NIMFX_MESSAGE_RETRIEVE_SURROUNDING_REPLY,
                          &retval, sizeof (gboolean), NULL);
      break;
    case NIMFX_MESSAGE_DELETE_SURROUNDING:
      EMIT_PROFILED (message, im, im_signals[DELETE_SURROUNDING], 0,
                     ((gint *) message->data)[0],
                     ((gint *) message->data)[1], &retval);
      nimfx_send_message (socket, im->priv->id,
                          NIMFX_MESSAGE_DELETE_SURROUNDING_REPLY,
                          &retval, sizeof (gboolean), NULL);
      break;
    case NIMFX_MESSAGE_BEEP:
      EMIT_PROFILED (message, im, im_signals[BEEP], 0);
      nimfx_send_message (socket, im->priv->id, NIMFX_MESSAGE_BEEP_REPLY,
                          NULL, 0, NULL);
      break;
    /* reply */
    case NIMFX_MESSAGE_CREATE_CONTEXT_REPLY:
    case NIMFX_MESSAGE_DESTROY_CONTEXT_REPLY:
    case NIMFX_MESSAGE_FILTER_EVENT_REPLY:
    case NIMFX_MESSAGE_RESET_REPLY:
    case NIMFX_MESSAGE_FOCUS_IN_REPLY:
    case NIMFX_MESSAGE_FOCUS_OUT_REPLY:
    case NIMFX_MESSAGE_SET_SURROUNDING_REPLY:
    case NIMFX_MESSAGE_SET_CURSOR_LOCATION_REPLY:
    case NIMFX_MESSAGE_SET_USE_PREEDIT_REPLY:
    case NIMFX_MESSAGE_SET_PASSWORD_MODE_REPLY:
      nimfx_result_push_reply (nimfx_im_result, message);
      break;
    default:
      g_debug (G_STRLOC ": %s: Unknown message type: %d",
               G_STRFUNC, message->header.type);
      break;
  }

  return G_SOURCE_CONTINUE;
}

/* g_source_set_callback only takes GSourceFunc, so the source carries the
   socket it was created for. The condition is rechecked under the lock. */
static gboolean
on_incoming_message (gpointer user_data)
{
  GSocket *socket = user_data;

  if (!g_rec_mutex_trylock (&nimfx_im_mutex))
    return G_SOURCE_CONTINUE;

  gboolean keep = G_SOURCE_REMOVE;
  if (socket == nimfx_im_socket && nimfx_im_result)
  {
    GIOCondition condition = g_socket_is_closed (socket) ? G_IO_HUP :
      g_socket_condition_check (socket, G_IO_IN | G_IO_HUP | G_IO_ERR);
    keep = condition ? dispatch_incoming_message (socket, condition) :
                       G_SOURCE_CONTINUE;
  }
  g_rec_mutex_unlock (&nimfx_im_mutex);
  return keep;
}

/* Returns when the server has gone to the background, before it listens. */
static void
nimfx_im_spawn_server (void)
{
  g_autoptr(GError) error = NULL;

  if (!g_spawn_command_line_sync ("nimfx", NULL, NULL, NULL, &error))
    g_debug (G_STRLOC ": %s: %s", G_STRFUNC, error->message);
}

/* Tries once and never waits, because toolkits call this from their main
 * thread. The socket monitor and focus-in try again for a server that is still
 * starting. */
static void
nimfx_im_connect (NimfxIM *im, gboolean spawn_server)
{
  g_rec_mutex_lock (&nimfx_im_mutex);

  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (!nimfx_im_is_connected ())
  {
    GSocketAddress *address;
    GStatBuf        info;
    GError         *error = NULL;

    if (nimfx_im_socket)
    {
      if (nimfx_im_socket_source)
      {
        g_source_destroy (nimfx_im_socket_source);
        g_source_unref   (nimfx_im_socket_source);
        nimfx_im_socket_source = NULL;
      }

      if (nimfx_im_default_source)
      {
        g_source_destroy (nimfx_im_default_source);
        g_source_unref   (nimfx_im_default_source);
        nimfx_im_default_source = NULL;
      }

      g_object_unref (nimfx_im_socket);
      nimfx_im_socket = NULL;
    }

    nimfx_im_socket = g_socket_new (G_SOCKET_FAMILY_UNIX, G_SOCKET_TYPE_STREAM,
                                    G_SOCKET_PROTOCOL_DEFAULT, &error);
    if (nimfx_im_socket == NULL)
    {
      g_warning (G_STRLOC ": %s: %s", G_STRFUNC,
                 error ? error->message : "Failed to create socket");
      g_clear_error (&error);
      g_rec_mutex_unlock (&nimfx_im_mutex);
      return;
    }
    address = g_unix_socket_address_new_with_type (nimfx_im_socket_path, -1,
                                                   G_UNIX_SOCKET_ADDRESS_PATH);

    gboolean exists = g_stat (nimfx_im_socket_path, &info) == 0;

    if (exists && im->priv->uid != info.st_uid)
    {
      g_debug (G_STRLOC ": %s: Can't authenticate", G_STRFUNC);
    }
    else if (!exists || !g_socket_connect (nimfx_im_socket, address, NULL, &error))
    {
      g_debug (G_STRLOC ": %s: %s", G_STRFUNC, error ? error->message : "No socket");
      g_clear_error (&error);
      if (spawn_server)
        nimfx_im_spawn_server ();
    }

    g_object_unref (address);

    if (nimfx_im_is_connected ())
    {
      if (nimfx_im_result->cancelled)
      {
        g_clear_pointer (&nimfx_im_result, nimfx_result_unref);
        nimfx_im_result = nimfx_result_new ();
      }
      /* when g_main_context_iteration(), iterate only socket */
      nimfx_im_socket_source = g_socket_create_source (nimfx_im_socket, G_IO_IN, NULL);
      g_source_set_can_recurse (nimfx_im_socket_source, TRUE);
      g_source_set_callback (nimfx_im_socket_source, on_incoming_message,
                             g_object_ref (nimfx_im_socket), g_object_unref);
      g_source_attach (nimfx_im_socket_source, nimfx_im_context);

      nimfx_im_default_source = g_socket_create_source (nimfx_im_socket, G_IO_IN, NULL);
      g_source_set_can_recurse (nimfx_im_default_source, TRUE);
      g_source_set_callback (nimfx_im_default_source, on_incoming_message,
                             g_object_ref (nimfx_im_socket), g_object_unref);
      g_source_attach (nimfx_im_default_source, NULL);
    }
    else
    {
      g_debug (G_STRLOC ": %s: Couldn't connect to nimfx server", G_STRFUNC);
    }
  }

  g_rec_mutex_unlock (&nimfx_im_mutex);
}

/* Called with nimfx_im_mutex held. The result can outlive a reconnect. */
static gboolean
nimfx_im_request (NimfxIM *im, NimfxMessageType type, gpointer data,
                  gsize size, GDestroyNotify destroy)
{
  NIMFX_PROFILE_SCOPE (NIMFX_PROFILE_CLIENT_REQUEST, type);
  g_autoptr(NimfxResult) result = nimfx_result_ref (nimfx_im_result);
  if (!nimfx_send_message (nimfx_im_socket, im->priv->id, type, data, size, destroy))
  {
    result->cancelled = TRUE;
    return FALSE;
  }
  g_autoptr(NimfxMessage) reply =
    nimfx_result_wait_reply (result, nimfx_im_context, im->priv->id, type + 1);
  if (result->cancelled || reply == NULL)
    return FALSE;
  if (type == NIMFX_MESSAGE_FILTER_EVENT)
  {
    gboolean handled;
    memcpy (&handled, reply->data, sizeof handled);
    return handled;
  }
  return TRUE;
}

static void
nimfx_im_create_context (NimfxIM *im)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_rec_mutex_lock (&nimfx_im_mutex);
  im->priv->creating = TRUE;
  /* A new server context has no cursor location yet. */
  im->priv->has_cursor_area = FALSE;
  im->priv->created = nimfx_im_request (im, NIMFX_MESSAGE_CREATE_CONTEXT, NULL, 0, NULL);
  if (im->priv->created && !im->priv->use_preedit)
    nimfx_im_request (im, NIMFX_MESSAGE_SET_USE_PREEDIT,
                      &im->priv->use_preedit, sizeof (gboolean), NULL);
  if (im->priv->created && im->priv->password_mode)
    nimfx_im_request (im, NIMFX_MESSAGE_SET_PASSWORD_MODE,
                      &im->priv->password_mode, sizeof (gboolean), NULL);
  im->priv->creating = FALSE;
  if (im->priv->created && im->priv->focused)
    nimfx_im_request (im, NIMFX_MESSAGE_FOCUS_IN, NULL, 0, NULL);
  g_rec_mutex_unlock (&nimfx_im_mutex);
}

/* Called with nimfx_im_mutex held. */
static void
nimfx_im_ensure_context (NimfxIM *im, gboolean spawn_server)
{
  /* A request can run signal handlers of other contexts, which may focus this
   * one. nimfx_im_create_context() sends that focus when it is done. */
  if (im->priv->creating)
    return;

  if (!nimfx_im_is_connected ())
    nimfx_im_connect (im, spawn_server);

  if (nimfx_im_is_connected () && !im->priv->created)
    nimfx_im_create_context (im);
}

static void
on_changed (G_GNUC_UNUSED GFileMonitor     *monitor,
            G_GNUC_UNUSED GFile            *file,
            G_GNUC_UNUSED GFile            *other_file,
            GFileMonitorEvent event_type,
            gpointer          user_data)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_autoptr(GObject) retained = g_weak_ref_get (user_data);
  if (retained == NULL)
    return;
  NimfxIM *im = NIMFX_IM (retained);
  g_rec_mutex_lock (&nimfx_im_mutex);

  /* The file appears before the server listens on it. The server then sets the
   * file mode, so the second event covers a connection that came too early. */
  if (event_type == G_FILE_MONITOR_EVENT_CREATED ||
      event_type == G_FILE_MONITOR_EVENT_ATTRIBUTE_CHANGED)
    nimfx_im_ensure_context (im, FALSE);
  g_rec_mutex_unlock (&nimfx_im_mutex);
}

static void
monitor_target_free (gpointer data, G_GNUC_UNUSED GClosure *closure)
{
  g_weak_ref_clear (data);
  g_free (data);
}

/**
 * nimfx_im_focus_out:
 * @im: a #NimfxIM
 *
 * Notifies the input method that the caller has lost focus.
 */
void
nimfx_im_focus_out (NimfxIM *im)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_if_fail (NIMFX_IS_IM (im));

  g_rec_mutex_lock (&nimfx_im_mutex);
  im->priv->focused = FALSE;
  if (!nimfx_im_is_connected ())
  {
    g_rec_mutex_unlock (&nimfx_im_mutex);
    return;
  }
  g_autoptr(GObject) retained = g_object_ref (G_OBJECT (im));
  nimfx_im_request (im, NIMFX_MESSAGE_FOCUS_OUT,
                     NULL, 0, NULL);
  g_rec_mutex_unlock (&nimfx_im_mutex);
}

/**
 * nimfx_im_set_cursor_location:
 * @im: a #NimfxIM
 * @area: new location
 *
 * Notifies the input method that a change in cursor position has been made. The
 * location is the position of a window position in root window coordinates.
 * A location equal to the last one sent to the input method is not sent again.
 */
void
nimfx_im_set_cursor_location (NimfxIM              *im,
                              const NimfxRectangle *area)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_if_fail (area != NULL);
  g_rec_mutex_lock (&nimfx_im_mutex);
  if (!NIMFX_IS_IM (im) || !nimfx_im_is_connected () ||
      (im->priv->has_cursor_area && rectangle_equal (&im->priv->cursor_area, area)))
  {
    g_rec_mutex_unlock (&nimfx_im_mutex);
    return;
  }
  g_autoptr(GObject) retained = g_object_ref (G_OBJECT (im));
  /* Record before the request: nested dispatch can send a newer location. */
  im->priv->cursor_area     = *area;
  im->priv->has_cursor_area = TRUE;
  if (!nimfx_im_request (im, NIMFX_MESSAGE_SET_CURSOR_LOCATION,
                         (gchar *) area, sizeof (NimfxRectangle), NULL))
    im->priv->has_cursor_area = FALSE;
  g_rec_mutex_unlock (&nimfx_im_mutex);
}

/**
 * nimfx_im_set_use_preedit:
 * @im: a #NimfxIM
 * @use_preedit: whether the input method should use an on-the-spot input style
 *
 * If @use_preedit is %FALSE (default is %TRUE), then the input method may use
 * some other input styles, such as over-the-spot, off-the-spot or root-window.
 */
void
nimfx_im_set_use_preedit (NimfxIM  *im,
                          gboolean  use_preedit)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_if_fail (NIMFX_IS_IM (im));

  g_rec_mutex_lock (&nimfx_im_mutex);
  im->priv->use_preedit = use_preedit;
  if (!nimfx_im_is_connected ())
  {
    g_rec_mutex_unlock (&nimfx_im_mutex);
    return;
  }
  g_autoptr(GObject) retained = g_object_ref (G_OBJECT (im));
  nimfx_im_request (im, NIMFX_MESSAGE_SET_USE_PREEDIT,
                     (gchar *) &use_preedit, sizeof (gboolean), NULL);
  g_rec_mutex_unlock (&nimfx_im_mutex);
}

/**
 * nimfx_im_set_password_mode:
 * @im: a #NimfxIM
 * @password_mode: whether the focused field takes a password
 *
 * While @password_mode is %TRUE (default is %FALSE), keys reach the application
 * as the system keyboard types them. The language that the user selected comes
 * back when it is %FALSE again.
 */
void
nimfx_im_set_password_mode (NimfxIM  *im,
                            gboolean  password_mode)
{
  g_debug (G_STRLOC ": %s: %d", G_STRFUNC, password_mode);

  g_return_if_fail (NIMFX_IS_IM (im));

  password_mode = !!password_mode;
  g_rec_mutex_lock (&nimfx_im_mutex);
  /* Toolkits call this on every focus change, so skip needless requests. */
  if (im->priv->password_mode != password_mode)
  {
    g_autoptr(GObject) retained = g_object_ref (G_OBJECT (im));
    im->priv->password_mode = password_mode;
    /* A context that does not exist yet gets the mode when it is created. */
    if (nimfx_im_is_connected () && im->priv->created)
      nimfx_im_request (im, NIMFX_MESSAGE_SET_PASSWORD_MODE,
                        &password_mode, sizeof (gboolean), NULL);
  }
  g_rec_mutex_unlock (&nimfx_im_mutex);
}

/**
 * nimfx_im_set_surrounding:
 * @im: a #NimfxIM
 * @text: surrounding text
 * @len: the byte length of @text, or -1 if @text is nul-terminated.
 * @cursor_index: the character index of the cursor within @text.
 *
 * Sets surrounding text to input method. This function is expected to be
 * called in response to NimfxIM::retrieve-surrounding which is emitted by
 * nimfx_engine_emit_retrieve_surrounding().
 */
void
nimfx_im_set_surrounding (NimfxIM    *im,
                          const char *text,
                          gint        len,
                          gint        cursor_index)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_if_fail (text != NULL);
  g_return_if_fail (len >= -1);
  gsize str_len = len == -1 ? strlen (text) : (gsize) len;
  g_return_if_fail (str_len <= G_MAXUINT16 - 1 - 2 * sizeof (gint));

  gchar *data = g_malloc0 (str_len + 1 + 2 * sizeof (gint));
  memcpy (data, text, str_len);

  memcpy (data + str_len + 1, &len, sizeof len);
  memcpy (data + str_len + 1 + sizeof len, &cursor_index, sizeof cursor_index);

  g_rec_mutex_lock (&nimfx_im_mutex);
  if (!NIMFX_IS_IM (im) || !nimfx_im_is_connected ())
  {
    g_rec_mutex_unlock (&nimfx_im_mutex);
    g_free (data);
    return;
  }
  g_autoptr(GObject) retained = g_object_ref (G_OBJECT (im));
  nimfx_im_request (im, NIMFX_MESSAGE_SET_SURROUNDING,
                     data, str_len + 1 + 2 * sizeof (gint), g_free);
  g_rec_mutex_unlock (&nimfx_im_mutex);
}

/**
 * nimfx_im_focus_in:
 * @im: a #NimfxIM
 *
 * Notifies the input method that the caller has gained focus.
 */
void
nimfx_im_focus_in (NimfxIM *im)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_if_fail (NIMFX_IS_IM (im));

  g_rec_mutex_lock (&nimfx_im_mutex);
  g_autoptr(GObject) retained = g_object_ref (G_OBJECT (im));
  im->priv->focused = TRUE;
  if (nimfx_im_is_connected () && im->priv->created && !im->priv->creating)
    nimfx_im_request (im, NIMFX_MESSAGE_FOCUS_IN, NULL, 0, NULL);
  else
    nimfx_im_ensure_context (im, FALSE);
  g_rec_mutex_unlock (&nimfx_im_mutex);
}

/**
 * nimfx_im_get_preedit_string:
 * @im:         a #NimfxIM
 * @str:        (out) (transfer full): location to store the retrieved
 *              string. The string retrieved must be freed with g_free().
 * @attrs:      (out) (transfer full): location to store the retrieved
 *              attribute array. When you are done with this array, you
 *              must free it with nimfx_preedit_attr_freev().
 * @cursor_pos: (out) (transfer full): location to store position of cursor (in
 *              characters) within the preedit string.
 *
 * Retrieve the current preedit string, an array of attributes to apply to the
 * string and position of cursor within the preedit string from the input
 * method.
 */
void
nimfx_im_get_preedit_string (NimfxIM            *im,
                             gchar             **str,
                             NimfxPreeditAttr ***attrs,
                             gint               *cursor_pos)
{
  g_debug (G_STRLOC ":%s", G_STRFUNC);

  g_return_if_fail (NIMFX_IS_IM (im));
  g_rec_mutex_lock (&nimfx_im_mutex);

  if (str)
    *str = g_strdup (im->priv->preedit_string);

  if (attrs)
    *attrs = nimfx_preedit_attrs_copy (im->priv->preedit_attrs);

  if (cursor_pos)
    *cursor_pos = im->priv->cursor_pos;
  g_rec_mutex_unlock (&nimfx_im_mutex);
}

/**
 * nimfx_im_reset:
 * @im: a #NimfxIM
 *
 * Reset the input method.
 */
void
nimfx_im_reset (NimfxIM *im)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_rec_mutex_lock (&nimfx_im_mutex);
  if (!NIMFX_IS_IM (im) || !nimfx_im_is_connected ())
  {
    g_rec_mutex_unlock (&nimfx_im_mutex);
    return;
  }
  g_autoptr(GObject) retained = g_object_ref (G_OBJECT (im));
  nimfx_im_request (im, NIMFX_MESSAGE_RESET, NULL, 0, NULL);
  g_rec_mutex_unlock (&nimfx_im_mutex);
}

/**
 * nimfx_im_filter_event:
 * @im: a #NimfxIM
 * @event: a #NimfxEvent
 *
 * Let the input method handle the @event.
 *
 * Returns: %TRUE if the input method handled the @event.
 */
gboolean
nimfx_im_filter_event (NimfxIM    *im,
                       NimfxEvent *event)
{
  NIMFX_PROFILE_SCOPE (NIMFX_PROFILE_CLIENT_FILTER, event ? event->key.type : -1);
  g_debug (G_STRLOC ":%s", G_STRFUNC);

  {
    NIMFX_PROFILE_SCOPE (NIMFX_PROFILE_CLIENT_LOCK, 0);
    g_rec_mutex_lock (&nimfx_im_mutex);
  }
  if (!NIMFX_IS_IM (im) || !nimfx_im_is_connected ())
  {
    g_rec_mutex_unlock (&nimfx_im_mutex);
    return FALSE;
  }
  g_autoptr(GObject) retained = g_object_ref (G_OBJECT (im));
  gboolean handled = nimfx_im_request (im, NIMFX_MESSAGE_FILTER_EVENT,
                                       event, sizeof (NimfxEvent), NULL);
  g_rec_mutex_unlock (&nimfx_im_mutex);
  return handled;
}

/**
 * nimfx_im_new:
 *
 * Creates a new #NimfxIM.
 *
 * Returns: a new #NimfxIM
 */
NimfxIM *
nimfx_im_new ()
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return g_object_new (NIMFX_TYPE_IM, NULL);
}

static void
nimfx_im_init (NimfxIM *im)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  im->priv = nimfx_im_get_instance_private (im);
  im->priv->use_preedit = TRUE;

  static guint16 next_id = 0;
  guint16 id;

  g_rec_mutex_lock (&nimfx_im_mutex);

  if ((im->priv->uid = get_login_uid ()) == (uid_t) -1)
    im->priv->uid = getuid ();

  if (!nimfx_im_socket_path)
    nimfx_im_socket_path = nimfx_get_socket_path ();

  if (nimfx_im_context == NULL)
    nimfx_im_context = g_main_context_new ();
  else
    g_main_context_ref (nimfx_im_context);

  if (nimfx_im_result == NULL)
    nimfx_im_result = nimfx_result_new ();

  if (nimfx_im_table == NULL)
    nimfx_im_table = g_hash_table_new_full (g_direct_hash, g_direct_equal,
                                            NULL, NULL);

  if (im->priv->monitor == NULL)
  {
    GFile *file;

    file = g_file_new_for_path (nimfx_im_socket_path);
    im->priv->monitor = g_file_monitor_file (file, G_FILE_MONITOR_NONE, NULL, NULL);
    if (im->priv->monitor)
    {
      /* Set an explicit millisecond debounce limit rather than G_PRIORITY_LOW. */
      g_file_monitor_set_rate_limit (im->priv->monitor, 250);
      GWeakRef *target = g_new0 (GWeakRef, 1);
      g_weak_ref_init (target, im);
      im->priv->monitor_handler = g_signal_connect_data (im->priv->monitor, "changed",
                                G_CALLBACK (on_changed), target, monitor_target_free, 0);
    }

    g_object_unref (file);
  }

  im->priv->preedit_string = g_strdup ("");
  im->priv->preedit_attrs  = g_malloc0_n (1, sizeof (NimfxPreeditAttr *));

  do {
    id = next_id++;
  } while (id == 0 || g_hash_table_contains (nimfx_im_table,
                                             GUINT_TO_POINTER (id)));

  im->priv->id = id;

  g_hash_table_insert (nimfx_im_table, GUINT_TO_POINTER (im->priv->id), im);

  nimfx_im_ensure_context (im, TRUE);

  g_rec_mutex_unlock (&nimfx_im_mutex);
}

static void
nimfx_im_finalize (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxIM *im = NIMFX_IM (object);

  g_rec_mutex_lock (&nimfx_im_mutex);

  g_hash_table_remove (nimfx_im_table, GUINT_TO_POINTER (im->priv->id));
  if (im->priv->monitor)
  {
    g_signal_handler_disconnect (im->priv->monitor, im->priv->monitor_handler);
    g_file_monitor_cancel (im->priv->monitor);
  }

  if (nimfx_im_is_connected () && im->priv->created)
  {
    nimfx_im_request (im, NIMFX_MESSAGE_DESTROY_CONTEXT, NULL, 0, NULL);
  }

  g_main_context_unref (nimfx_im_context);

  if (im->priv->monitor)
    g_object_unref (im->priv->monitor);

  if (g_hash_table_size (nimfx_im_table) == 0)
  {
    g_hash_table_unref (nimfx_im_table);
    nimfx_result_unref (nimfx_im_result);

    if (nimfx_im_socket)
      g_object_unref (nimfx_im_socket);

    if (nimfx_im_socket_source)
      g_source_destroy (nimfx_im_socket_source);

    if (nimfx_im_socket_source)
      g_source_unref   (nimfx_im_socket_source);

    if (nimfx_im_default_source)
      g_source_destroy (nimfx_im_default_source);

    if (nimfx_im_default_source)
      g_source_unref   (nimfx_im_default_source);

    g_free (nimfx_im_socket_path);

    nimfx_im_socket         = NULL;
    nimfx_im_socket_source  = NULL;
    nimfx_im_default_source = NULL;
    nimfx_im_context        = NULL;
    nimfx_im_result         = NULL;
    nimfx_im_table          = NULL;
    nimfx_im_socket_path    = NULL;
  }

  g_free (im->priv->preedit_string);
  nimfx_preedit_attr_freev (im->priv->preedit_attrs);

  g_rec_mutex_unlock (&nimfx_im_mutex);

  G_OBJECT_CLASS (nimfx_im_parent_class)->finalize (object);
}

static void
nimfx_im_class_init (NimfxIMClass *klass)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->finalize = nimfx_im_finalize;

  /**
   * NimfxIM::preedit-start:
   * @im: a #NimfxIM
   *
   * The #NimfxIM::preedit-start signal is emitted when a new preediting
   * sequence starts.
   */
  im_signals[PREEDIT_START] =
    g_signal_new (g_intern_static_string ("preedit-start"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (NimfxIMClass, preedit_start),
                  NULL, NULL,
                  nimfx_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);

  /**
   * NimfxIM::preedit-end:
   * @im: a #NimfxIM
   *
   * The #NimfxIM::preedit-end signal is emitted when a preediting sequence has
   * been completed or canceled.
   */
  im_signals[PREEDIT_END] =
    g_signal_new (g_intern_static_string ("preedit-end"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (NimfxIMClass, preedit_end),
                  NULL, NULL,
                  nimfx_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);

  /**
   * NimfxIM::preedit-changed:
   * @im: a #NimfxIM
   *
   * The #NimfxIM::preedit-changed signal is emitted whenever the preedit
   * sequence has been changed.
   */
  im_signals[PREEDIT_CHANGED] =
    g_signal_new (g_intern_static_string ("preedit-changed"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (NimfxIMClass, preedit_changed),
                  NULL, NULL,
                  nimfx_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);

  /**
   * NimfxIM::commit:
   * @im: a #NimfxIM
   * @text: text to commit
   *
   * The #NimfxIM::commit signal is emitted when a complete input sequence has
   * been entered by the user.
   */
  im_signals[COMMIT] =
    g_signal_new (g_intern_static_string ("commit"),
                  G_OBJECT_CLASS_TYPE (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (NimfxIMClass, commit),
                  NULL, NULL,
                  nimfx_cclosure_marshal_VOID__STRING,
                  G_TYPE_NONE, 1,
                  G_TYPE_STRING);

  /**
   * NimfxIM::retrieve-surrounding:
   * @im: a #NimfxIM
   *
   * The #NimfxIM::retrieve-surrounding signal is emitted when the input method
   * requires the text surrounding the cursor. The callback should set the
   * input method surrounding text by calling the nimfx_im_set_surrounding()
   * method.
   *
   * Returns: %TRUE if the signal was handled.
   */
  im_signals[RETRIEVE_SURROUNDING] =
    g_signal_new (g_intern_static_string ("retrieve-surrounding"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (NimfxIMClass, retrieve_surrounding),
                  g_signal_accumulator_true_handled, NULL,
                  nimfx_cclosure_marshal_BOOLEAN__VOID,
                  G_TYPE_BOOLEAN, 0);

  /**
   * NimfxIM::delete-surrounding:
   * @im: a #NimfxIM
   * @offset:  the character offset from the cursor position of the text to be
   *           deleted. A negative value indicates a position before the cursor.
   * @n_chars: the number of characters to be deleted
   *
   * The #NimfxIM::delete-surrounding signal is emitted when the input method
   * needs to delete all or part of the text surrounding the cursor.
   *
   * Returns: %TRUE if the signal was handled.
   */
  im_signals[DELETE_SURROUNDING] =
    g_signal_new (g_intern_static_string ("delete-surrounding"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (NimfxIMClass, delete_surrounding),
                  g_signal_accumulator_true_handled, NULL,
                  nimfx_cclosure_marshal_BOOLEAN__INT_INT,
                  G_TYPE_BOOLEAN, 2,
                  G_TYPE_INT,
                  G_TYPE_INT);

  /**
   * NimfxIM::beep:
   * @im: a #NimfxIM
   *
   * The #NimfxIM::beep signal is emitted when the input method needs to beep,
   * if supported.
   */
  im_signals[BEEP] =
    g_signal_new (g_intern_static_string ("beep"),
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (NimfxIMClass, beep),
                  NULL, NULL,
                  nimfx_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);
}
