/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimf-nim.c
 * This file is part of Nimf.
 *
 * Copyright (C) 2015-2019 Hodong Kim <cogniti@gmail.com>
 *
 * Nimf is free software: you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as published
 * by the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Nimf is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program;  If not, see <http://www.gnu.org/licenses/>.
 */

#include "nimf-nim.h"
#include "nimf-nim-ic.h"
#include "nimf-message-private.h"
#include "nimf-connection.h"
#include <gio/gunixsocketaddress.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "nimf-utils.h"

G_DEFINE_DYNAMIC_TYPE (NimfNim, nimf_nim, NIMF_TYPE_SERVICE);

static const gchar *
nimf_nim_get_id (NimfService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (NIMF_IS_SERVICE (service), NULL);

  return NIMF_NIM (service)->id;
}

static GQuark
nimf_nim_ic_focused_quark (void)
{
  static GQuark quark = 0;

  if (G_UNLIKELY (quark == 0))
    quark = g_quark_from_static_string ("nimf-nim-ic-focused");

  return quark;
}

static gboolean
is_ic_focused (NimfServiceIC *ic)
{
  return g_object_get_qdata (G_OBJECT (ic), nimf_nim_ic_focused_quark ()) != NULL;
}

static void
set_ic_focused (NimfServiceIC *ic,
                gboolean       focused)
{
  g_object_set_qdata (G_OBJECT (ic), nimf_nim_ic_focused_quark (),
                      GINT_TO_POINTER (focused));
}

static gboolean
on_incoming (GSocket        *socket,
             GIOCondition    condition,
             NimfConnection *connection)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  /* The connection table holds the only reference, so a source that stop()
     already destroyed must not read the connection again. */
  if (g_source_is_destroyed (g_main_current_source ()))
    return G_SOURCE_REMOVE;

  /* Dispatch can recurse while an engine waits for a client reply. */
  g_autoptr(NimfConnection) retained = g_object_ref (connection);
  g_autoptr(NimfMessage) message = NULL;
  g_autoptr(GObject) context = NULL;
  gboolean     retval;

  if (!(condition & (G_IO_HUP | G_IO_ERR)))
    message = nimf_recv_message (socket);

  if (message == NULL)
  {
    connection->result->cancelled = TRUE;
    g_clear_pointer (&connection->result->reply, nimf_message_unref);
    connection->result->is_dispatched = TRUE;
    g_debug (G_STRLOC ": condition & (G_IO_HUP | G_IO_ERR)");

    g_source_destroy (connection->source);
    g_socket_close (socket, NULL);

    GHashTableIter  iter;
    gpointer        ic;

    g_hash_table_iter_init (&iter, connection->ics);

    while (g_hash_table_iter_next (&iter, NULL, &ic))
    {
      if (is_ic_focused (ic))
      {
        set_ic_focused (ic, FALSE);
        nimf_service_ic_focus_out (ic);
      }
      nimf_service_ic_reset (ic);
    }

    if (connection->nim)
    {
      if (connection->nim->last_focused_conn_id == connection->id)
      {
        connection->nim->last_focused_conn_id = 0;
        connection->nim->last_focused_icid = 0;
      }
      g_hash_table_remove (connection->nim->connections,
                         GUINT_TO_POINTER (nimf_connection_get_id (connection)));
    }

    return G_SOURCE_REMOVE;
  }

  switch (message->header.type)
  {
    case NIMF_MESSAGE_PREEDIT_START_REPLY:
    case NIMF_MESSAGE_PREEDIT_CHANGED_REPLY:
    case NIMF_MESSAGE_PREEDIT_END_REPLY:
    case NIMF_MESSAGE_COMMIT_REPLY:
    case NIMF_MESSAGE_RETRIEVE_SURROUNDING_REPLY:
    case NIMF_MESSAGE_DELETE_SURROUNDING_REPLY:
    case NIMF_MESSAGE_BEEP_REPLY:
      nimf_result_push_reply (connection->result, message);
      return G_SOURCE_CONTINUE;
    default:
      break;
  }

  NimfNimIC *nic;
  guint16    icid = message->header.icid;

  nic = g_hash_table_lookup (connection->ics, GUINT_TO_POINTER (icid));

  if (nic)
    context = g_object_ref (G_OBJECT (nic));
  else if (message->header.type != NIMF_MESSAGE_CREATE_CONTEXT &&
           message->header.type != NIMF_MESSAGE_DESTROY_CONTEXT)
  {
    if (message->header.type % 2 == 1)
    {
      gboolean handled = FALSE;
      gboolean boolean_reply = message->header.type == NIMF_MESSAGE_FILTER_EVENT;
      nimf_send_message (socket, icid, message->header.type + 1,
                         boolean_reply ? &handled : NULL,
                         boolean_reply ? sizeof handled : 0, NULL);
    }
    return G_SOURCE_CONTINUE;
  }

  switch (message->header.type)
  {
    case NIMF_MESSAGE_CREATE_CONTEXT:
      nic = nimf_nim_ic_new (icid, connection);
      g_hash_table_insert (connection->ics, GUINT_TO_POINTER (icid), nic);
      nimf_send_message (socket, icid, NIMF_MESSAGE_CREATE_CONTEXT_REPLY,
                         NULL, 0, NULL);
      break;
    case NIMF_MESSAGE_DESTROY_CONTEXT:
      g_hash_table_remove (connection->ics, GUINT_TO_POINTER (icid));
      nimf_send_message (socket, icid, NIMF_MESSAGE_DESTROY_CONTEXT_REPLY,
                         NULL, 0, NULL);
      break;
    case NIMF_MESSAGE_FILTER_EVENT:
      retval = nimf_service_ic_filter_event (NIMF_SERVICE_IC (nic), (NimfEvent *) message->data);
      nimf_send_message (socket, icid, NIMF_MESSAGE_FILTER_EVENT_REPLY,
                         &retval, sizeof (gboolean), NULL);
      break;
    case NIMF_MESSAGE_RESET:
      nimf_service_ic_reset (NIMF_SERVICE_IC (nic));
      nimf_send_message (socket, icid, NIMF_MESSAGE_RESET_REPLY,
                         NULL, 0, NULL);
      break;
    case NIMF_MESSAGE_FOCUS_IN:
      /* Record focus before calling focus_in() so re-entrant focus changes win. */
      if (connection->nim)
      {
        connection->nim->last_focused_conn_id = connection->id;
        connection->nim->last_focused_icid = icid;
      }
      set_ic_focused (NIMF_SERVICE_IC (nic), TRUE);
      nimf_service_ic_focus_in (NIMF_SERVICE_IC (nic));
      nimf_send_message (socket, icid, NIMF_MESSAGE_FOCUS_IN_REPLY,
                         NULL, 0, NULL);
      break;
    case NIMF_MESSAGE_FOCUS_OUT:
      set_ic_focused (NIMF_SERVICE_IC (nic), FALSE);
      nimf_service_ic_focus_out (NIMF_SERVICE_IC (nic));
      nimf_send_message (socket, icid, NIMF_MESSAGE_FOCUS_OUT_REPLY,
                         NULL, 0, NULL);
      break;
    case NIMF_MESSAGE_SET_SURROUNDING:
      {
        gchar   *data     = message->data;
        guint16  data_len = message->header.data_len;

        gint   str_len      = data_len - 1 - 2 * sizeof (gint);
        gint   cursor_index;
        memcpy (&cursor_index, data + data_len - sizeof cursor_index,
                sizeof cursor_index);

        nimf_service_ic_set_surrounding (NIMF_SERVICE_IC (nic), data, str_len, cursor_index);
        nimf_send_message (socket, icid,
                           NIMF_MESSAGE_SET_SURROUNDING_REPLY, NULL, 0, NULL);
      }
      break;
    case NIMF_MESSAGE_SET_CURSOR_LOCATION:
      nimf_service_ic_set_cursor_location (NIMF_SERVICE_IC (nic), (NimfRectangle *) message->data);
      nimf_send_message (socket, icid, NIMF_MESSAGE_SET_CURSOR_LOCATION_REPLY,
                         NULL, 0, NULL);
      break;
    case NIMF_MESSAGE_SET_USE_PREEDIT:
      nimf_service_ic_set_use_preedit (NIMF_SERVICE_IC (nic), *(gboolean *) message->data);
      nimf_send_message (socket, icid, NIMF_MESSAGE_SET_USE_PREEDIT_REPLY,
                         NULL, 0, NULL);
      break;
    case NIMF_MESSAGE_PREEDIT_START_REPLY:
    case NIMF_MESSAGE_PREEDIT_CHANGED_REPLY:
    case NIMF_MESSAGE_PREEDIT_END_REPLY:
    case NIMF_MESSAGE_COMMIT_REPLY:
    case NIMF_MESSAGE_RETRIEVE_SURROUNDING_REPLY:
    case NIMF_MESSAGE_DELETE_SURROUNDING_REPLY:
    case NIMF_MESSAGE_BEEP_REPLY:
      break;
    default:
      g_warning ("Unknown message type: %d", message->header.type);
      break;
  }

  return G_SOURCE_CONTINUE;
}

static guint16
nimf_nim_add_connection (NimfNim        *nim,
                         NimfConnection *connection)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  guint16 id;

  do
    id = nim->next_id++;
  while (id == 0 || g_hash_table_contains (nim->connections,
                                           GUINT_TO_POINTER (id)));
  connection->id  = id;
  g_set_weak_pointer (&connection->nim, nim);
  g_hash_table_insert (nim->connections, GUINT_TO_POINTER (id), connection);

  return id;
}

static gboolean
on_new_connection (G_GNUC_UNUSED GSocketService *service,
                   GSocketConnection             *socket_connection,
                   G_GNUC_UNUSED GObject          *source_object,
                   NimfNim                        *nim)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfConnection *connection;
  connection = nimf_connection_new ();
  connection->socket = g_socket_connection_get_socket (socket_connection);
  nimf_nim_add_connection (nim, connection);

  connection->source = g_socket_create_source (connection->socket, G_IO_IN, NULL);
  connection->socket_connection = g_object_ref (socket_connection);
  g_source_set_can_recurse (connection->source, TRUE);
  /* A socket source dispatches GSocketSourceFunc, but g_source_set_callback
     only takes GSourceFunc. The service owns the connection, so keep the
     GLib contract instead of carrying the pointers through user_data. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wcast-function-type"
  g_source_set_callback (connection->source,
                         (GSourceFunc) on_incoming,
                         connection, NULL);
#pragma GCC diagnostic pop
  g_source_attach (connection->source, NULL);

  return TRUE;
}

static void nimf_nim_change_engine (NimfService *service,
                                    const gchar *engine_id,
                                    const gchar *method_id)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfNim *nim = NIMF_NIM (service);

  if (nim->last_focused_conn_id > 0)
  {
    NimfConnection *connection;
    connection = g_hash_table_lookup (nim->connections,
                                      GUINT_TO_POINTER (nim->last_focused_conn_id));
    if (connection)
      nimf_connection_change_engine (connection, engine_id, method_id);
  }
}

static void nimf_nim_change_engine_by_id (NimfService *service,
                                          const gchar *engine_id)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfNim *nim = NIMF_NIM (service);

  if (nim->last_focused_conn_id > 0)
  {
    NimfConnection *connection;
    connection = g_hash_table_lookup (nim->connections,
                                      GUINT_TO_POINTER (nim->last_focused_conn_id));
    if (connection)
      nimf_connection_change_engine_by_id (connection, engine_id);
  }
}

static gboolean nimf_nim_is_active (NimfService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return NIMF_NIM (service)->active;
}

static gboolean
nimf_nim_start (NimfService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfNim *nim = NIMF_NIM (service);

  if (nim->active)
    return TRUE;

  g_autoptr(GSocketAddress) address = NULL;
  g_autofree gchar *path = NULL;
  g_autoptr(GError) error = NULL;

  nim->service = g_socket_service_new ();
  path = nimf_get_socket_path ();
  address = g_unix_socket_address_new_with_type (path, -1,
                                                 G_UNIX_SOCKET_ADDRESS_PATH);
  g_socket_listener_add_address (G_SOCKET_LISTENER (nim->service), address,
                                 G_SOCKET_TYPE_STREAM,
                                 G_SOCKET_PROTOCOL_DEFAULT,
                                 NULL, NULL, &error);
  g_chmod (path, 0600);

  if (error)
  {
    g_critical (G_STRLOC ": %s: %s", G_STRFUNC, error->message);
    g_clear_object (&nim->service);

    return FALSE;
  }

  g_signal_connect (nim->service, "incoming",
                    G_CALLBACK (on_new_connection), nim);
  g_socket_service_start (nim->service);

  return nim->active = TRUE;
}

static void nimf_nim_stop (NimfService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfNim *nim = NIMF_NIM (service);

  if (nim->service)
  {
    g_signal_handlers_disconnect_by_data (nim->service, nim);
    g_socket_service_stop (nim->service);
    g_socket_listener_close (G_SOCKET_LISTENER (nim->service));
    g_clear_object (&nim->service);
  }

  GHashTableIter iter;
  gpointer value;
  g_hash_table_iter_init (&iter, nim->connections);
  while (g_hash_table_iter_next (&iter, NULL, &value))
  {
    NimfConnection *connection = value;
    connection->result->cancelled = TRUE;
    g_source_destroy (connection->source);
    g_socket_close (connection->socket, NULL);
  }
  g_hash_table_remove_all (nim->connections);
  nim->last_focused_conn_id = 0;
  nim->last_focused_icid = 0;

  nim->active = FALSE;
}

static void
nimf_nim_init (NimfNim *nim)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nim->id  = g_strdup ("nimf-nim");
  nim->connections = g_hash_table_new_full (g_direct_hash, g_direct_equal, NULL,
                                            (GDestroyNotify) g_object_unref);
}

static void nimf_nim_finalize (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfService *service = NIMF_SERVICE (object);
  NimfNim     *nim     = NIMF_NIM (object);

  nimf_nim_stop (service);

  g_hash_table_unref (nim->connections);
  g_free (nim->id);

  G_OBJECT_CLASS (nimf_nim_parent_class)->finalize (object);
}

static void
nimf_nim_class_init (NimfNimClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GObjectClass     *object_class  = G_OBJECT_CLASS (class);
  NimfServiceClass *service_class = NIMF_SERVICE_CLASS (class);

  service_class->get_id              = nimf_nim_get_id;
  service_class->start               = nimf_nim_start;
  service_class->stop                = nimf_nim_stop;
  service_class->is_active           = nimf_nim_is_active;
  service_class->change_engine       = nimf_nim_change_engine;
  service_class->change_engine_by_id = nimf_nim_change_engine_by_id;

  object_class->finalize = nimf_nim_finalize;
}

static void
nimf_nim_class_finalize (G_GNUC_UNUSED NimfNimClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

void module_register_type (GTypeModule *type_module)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimf_nim_register_type (type_module);
}

GType module_get_type ()
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return nimf_nim_get_type ();
}
