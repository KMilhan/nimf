/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * test-gtk4-im.c
 * This file is part of Nimfx.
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

#include "im-nimfx-gtk4.c"
#include "nimfx-message-private.h"
#include <gio/gunixsocketaddress.h>
#include <glib/gstdio.h>
#include <string.h>

typedef struct
{
  GTypeModule parent_instance;
} TestTypeModule;

typedef struct
{
  GTypeModuleClass parent_class;
} TestTypeModuleClass;

G_DEFINE_TYPE (TestTypeModule, test_type_module, G_TYPE_TYPE_MODULE)

static gboolean
test_type_module_load (G_GNUC_UNUSED GTypeModule *module)
{
  return TRUE;
}

static void
test_type_module_unload (G_GNUC_UNUSED GTypeModule *module)
{
}

static void
test_type_module_init (G_GNUC_UNUSED TestTypeModule *module)
{
}

static void
test_type_module_class_init (TestTypeModuleClass *klass)
{
  GTypeModuleClass *module_class = G_TYPE_MODULE_CLASS (klass);
  module_class->load = test_type_module_load;
  module_class->unload = test_type_module_unload;
}

typedef struct
{
  GSocket  *listener;
  GThread  *thread;
  gboolean  probe_surrounding_on_reset;
  gboolean  got_retrieve_reply;
  gboolean  got_delete_reply;
  gboolean  retrieve_reply;
  gboolean  delete_reply;
  guint     surrounding_count;
  gchar    *last_surrounding_text;
  gint      last_surrounding_len;
  gint      last_surrounding_cursor;
  guint     cursor_location_count;
  gboolean  password_mode;
  GMutex    lock;
} FakeGtk4Server;

static gchar *socket_path;
static TestTypeModule *test_module;

static gpointer
serve_gtk4 (gpointer data)
{
  FakeGtk4Server *server = data;
  GSocket *conn = g_socket_accept (server->listener, NULL, NULL);
  g_assert_nonnull (conn);

  NimfxMessage *message;
  while ((message = nimfx_recv_message (conn)))
  {
    guint16 icid = message->header.icid;
    NimfxMessageType type = message->header.type;

    if (type == NIMFX_MESSAGE_SET_SURROUNDING)
    {
      gsize text_len = strlen (message->data);
      gint len = 0;
      gint cursor = 0;
      memcpy (&len, message->data + text_len + 1, sizeof (gint));
      memcpy (&cursor, message->data + text_len + 1 + sizeof (gint), sizeof (gint));

      g_mutex_lock (&server->lock);
      server->surrounding_count++;
      g_free (server->last_surrounding_text);
      server->last_surrounding_text = g_strdup (message->data);
      server->last_surrounding_len = len;
      server->last_surrounding_cursor = cursor;
      g_mutex_unlock (&server->lock);
    }
    else if (type == NIMFX_MESSAGE_SET_CURSOR_LOCATION)
    {
      g_mutex_lock (&server->lock);
      server->cursor_location_count++;
      g_mutex_unlock (&server->lock);
    }
    else if (type == NIMFX_MESSAGE_SET_PASSWORD_MODE)
    {
      g_mutex_lock (&server->lock);
      memcpy (&server->password_mode, message->data, sizeof (gboolean));
      g_mutex_unlock (&server->lock);
    }
    else if (type == NIMFX_MESSAGE_RESET)
    {
      gboolean probe;
      g_mutex_lock (&server->lock);
      probe = server->probe_surrounding_on_reset;
      g_mutex_unlock (&server->lock);

      if (probe)
      {
        g_assert_true (nimfx_send_message (conn, icid,
                                           NIMFX_MESSAGE_RETRIEVE_SURROUNDING,
                                           NULL, 0, NULL));
        NimfxMessage *reply = nimfx_recv_message (conn);
        g_assert_nonnull (reply);
        g_assert_cmpint (reply->header.type, ==,
                         NIMFX_MESSAGE_RETRIEVE_SURROUNDING_REPLY);
        g_assert_cmpuint (reply->header.data_len, ==, sizeof (gboolean));
        gboolean retrieve_val = FALSE;
        memcpy (&retrieve_val, reply->data, sizeof (gboolean));
        nimfx_message_unref (reply);

        gint delete_args[2] = { -2, 1 };
        g_assert_true (nimfx_send_message (conn, icid,
                                           NIMFX_MESSAGE_DELETE_SURROUNDING,
                                           delete_args, sizeof (delete_args), NULL));
        reply = nimfx_recv_message (conn);
        g_assert_nonnull (reply);
        g_assert_cmpint (reply->header.type, ==,
                         NIMFX_MESSAGE_DELETE_SURROUNDING_REPLY);
        g_assert_cmpuint (reply->header.data_len, ==, sizeof (gboolean));
        gboolean delete_val = FALSE;
        memcpy (&delete_val, reply->data, sizeof (gboolean));
        nimfx_message_unref (reply);

        g_mutex_lock (&server->lock);
        server->got_retrieve_reply = TRUE;
        server->got_delete_reply = TRUE;
        server->retrieve_reply = retrieve_val;
        server->delete_reply = delete_val;
        g_mutex_unlock (&server->lock);
      }
    }

    nimfx_message_unref (message);
    g_assert_true (nimfx_send_message (conn, icid, type + 1, NULL, 0, NULL));
  }

  g_object_unref (conn);
  return NULL;
}

static FakeGtk4Server *
start_server (void)
{
  FakeGtk4Server *server = g_new0 (FakeGtk4Server, 1);
  g_mutex_init (&server->lock);

  g_autoptr(GSocketAddress) address =
    g_unix_socket_address_new_with_type (socket_path, -1,
                                         G_UNIX_SOCKET_ADDRESS_PATH);
  server->listener = g_socket_new (G_SOCKET_FAMILY_UNIX, G_SOCKET_TYPE_STREAM,
                                   G_SOCKET_PROTOCOL_DEFAULT, NULL);
  g_assert_true (g_socket_bind (server->listener, address, FALSE, NULL));
  g_assert_true (g_socket_listen (server->listener, NULL));
  server->thread = g_thread_new ("fake-gtk4-im", serve_gtk4, server);
  return server;
}

static void
stop_server (FakeGtk4Server *server)
{
  g_thread_join (server->thread);
  g_object_unref (server->listener);
  g_assert_cmpint (g_unlink (socket_path), ==, 0);
  g_free (server->last_surrounding_text);
  g_mutex_clear (&server->lock);
  g_free (server);
}

typedef struct
{
  gboolean retrieve_result;
  gboolean delete_result;
  gint     delete_offset;
  gint     delete_n_chars;
  guint    retrieve_calls;
  guint    delete_calls;
} SurroundingSignalState;

static gboolean
handle_retrieve_surrounding (G_GNUC_UNUSED GtkIMContext *context,
                             gpointer                    user_data)
{
  SurroundingSignalState *state = user_data;
  state->retrieve_calls++;
  return state->retrieve_result;
}

static gboolean
handle_delete_surrounding (G_GNUC_UNUSED GtkIMContext *context,
                           gint                        offset,
                           gint                        n_chars,
                           gpointer                    user_data)
{
  SurroundingSignalState *state = user_data;
  state->delete_calls++;
  state->delete_offset = offset;
  state->delete_n_chars = n_chars;
  return state->delete_result;
}

static void
test_dynamic_type_registration (void)
{
  GType type = NIMFX_GTK4_TYPE_IM_CONTEXT;
  g_assert_true (g_type_is_a (type, GTK_TYPE_IM_CONTEXT));
  g_assert_true (g_type_get_plugin (type) == G_TYPE_PLUGIN (test_module));
}

static void
test_surrounding_signal_return_values (void)
{
  FakeGtk4Server *server = start_server ();
  GtkIMContext *context = g_object_new (NIMFX_GTK4_TYPE_IM_CONTEXT, NULL);
  SurroundingSignalState state = {
    .retrieve_result = TRUE,
    .delete_result = TRUE,
  };

  g_signal_connect (context, "retrieve-surrounding",
                    G_CALLBACK (handle_retrieve_surrounding), &state);
  g_signal_connect (context, "delete-surrounding",
                    G_CALLBACK (handle_delete_surrounding), &state);

  g_mutex_lock (&server->lock);
  server->probe_surrounding_on_reset = TRUE;
  g_mutex_unlock (&server->lock);

  gtk_im_context_reset (context);
  g_assert_cmpuint (state.retrieve_calls, ==, 1);
  g_assert_cmpuint (state.delete_calls, ==, 1);
  g_assert_cmpint (state.delete_offset, ==, -2);
  g_assert_cmpint (state.delete_n_chars, ==, 1);

  g_mutex_lock (&server->lock);
  g_assert_true (server->got_retrieve_reply);
  g_assert_true (server->got_delete_reply);
  g_assert_true (server->retrieve_reply);
  g_assert_true (server->delete_reply);
  server->got_retrieve_reply = FALSE;
  server->got_delete_reply = FALSE;
  g_mutex_unlock (&server->lock);

  state.retrieve_result = FALSE;
  state.delete_result = FALSE;
  gtk_im_context_reset (context);
  g_assert_cmpuint (state.retrieve_calls, ==, 2);
  g_assert_cmpuint (state.delete_calls, ==, 2);

  g_mutex_lock (&server->lock);
  g_assert_true (server->got_retrieve_reply);
  g_assert_true (server->got_delete_reply);
  g_assert_false (server->retrieve_reply);
  g_assert_false (server->delete_reply);
  g_mutex_unlock (&server->lock);

  g_object_unref (context);
  stop_server (server);
}

static void
test_surrounding_offsets_and_selection (void)
{
  FakeGtk4Server *server = start_server ();
  GtkIMContext *context = g_object_new (NIMFX_GTK4_TYPE_IM_CONTEXT, NULL);
  const gchar *mixed = "a한😀b";

  /* Cursor byte 8 -> char 3; anchor byte 1 stays byte 1 on simple context. */
  gtk_im_context_set_surrounding_with_selection (context, mixed, -1, 8, 1);
  g_mutex_lock (&server->lock);
  g_assert_cmpuint (server->surrounding_count, ==, 1);
  g_assert_cmpstr (server->last_surrounding_text, ==, mixed);
  g_assert_cmpint (server->last_surrounding_len, ==, 9);
  g_assert_cmpint (server->last_surrounding_cursor, ==, 3);
  g_mutex_unlock (&server->lock);

  /* NULL text is ignored safely without sending a message. */
  nimfx_gtk4_im_context_set_surrounding_with_selection (context, NULL, -1, 0, 0);
  g_mutex_lock (&server->lock);
  g_assert_cmpuint (server->surrounding_count, ==, 1);
  g_mutex_unlock (&server->lock);

  /* Explicit len and out-of-range cursor_index clamp to UTF-8 character count. */
  nimfx_gtk4_im_context_set_surrounding (context, mixed, 4, 99);
  g_mutex_lock (&server->lock);
  g_assert_cmpuint (server->surrounding_count, ==, 2);
  g_assert_cmpstr (server->last_surrounding_text, ==, "a한");
  g_assert_cmpint (server->last_surrounding_len, ==, 4);
  g_assert_cmpint (server->last_surrounding_cursor, ==, 2);
  g_mutex_unlock (&server->lock);

  nimfx_gtk4_im_context_set_surrounding (context, mixed, -1, -5);
  g_mutex_lock (&server->lock);
  g_assert_cmpuint (server->surrounding_count, ==, 3);
  g_assert_cmpint (server->last_surrounding_len, ==, -1);
  g_assert_cmpint (server->last_surrounding_cursor, ==, 0);
  g_mutex_unlock (&server->lock);

  g_object_unref (context);
  stop_server (server);
}

static void
test_null_event_and_no_surface_cursor (void)
{
  FakeGtk4Server *server = start_server ();
  GtkIMContext *context = g_object_new (NIMFX_GTK4_TYPE_IM_CONTEXT, NULL);
  GdkRectangle area = { 12, 34, 2, 16 };

  g_assert_false (nimfx_gtk4_im_context_filter_keypress (context, NULL));

  gtk_im_context_set_cursor_location (context, &area);
  g_mutex_lock (&server->lock);
  g_assert_cmpuint (server->cursor_location_count, ==, 0);
  g_mutex_unlock (&server->lock);

  gtk_im_context_set_client_widget (context, NULL);
  g_object_unref (context);
  stop_server (server);
}

static gboolean
server_password_mode (FakeGtk4Server *server)
{
  g_mutex_lock (&server->lock);
  gboolean password_mode = server->password_mode;
  g_mutex_unlock (&server->lock);
  return password_mode;
}

static void
test_password_purpose (void)
{
  FakeGtk4Server *server = start_server ();
  GtkIMContext *context = g_object_new (NIMFX_GTK4_TYPE_IM_CONTEXT, NULL);

  /* The purpose of a field counts once the field has the focus. */
  g_object_set (context, "input-purpose", GTK_INPUT_PURPOSE_PASSWORD, NULL);
  g_assert_false (server_password_mode (server));
  gtk_im_context_focus_in (context);
  g_assert_true (server_password_mode (server));

  g_object_set (context, "input-purpose", GTK_INPUT_PURPOSE_FREE_FORM, NULL);
  g_assert_false (server_password_mode (server));
  g_object_set (context, "input-purpose", GTK_INPUT_PURPOSE_PIN, NULL);
  g_assert_true (server_password_mode (server));

  g_object_unref (context);
  stop_server (server);
}

int
main (int argc, char **argv)
{
  g_autofree gchar *runtime = g_dir_make_tmp ("nimfx-test-gtk4-im-XXXXXX", NULL);
  g_assert_nonnull (runtime);
  g_setenv ("XDG_RUNTIME_DIR", runtime, TRUE);
  g_autofree gchar *directory = g_build_filename (runtime, "nimfx", NULL);
  g_assert_cmpint (g_mkdir (directory, 0700), ==, 0);
  socket_path = g_build_filename (directory, "socket", NULL);

  /* Avoid initializing EGL/Mesa caches when running under LeakSanitizer. */
  g_unsetenv ("DISPLAY");
  g_unsetenv ("WAYLAND_DISPLAY");
  g_setenv ("GSK_RENDERER", "cairo", TRUE);
  g_setenv ("GDK_DISABLE", "gl,vulkan", TRUE);
  /* Prevent GTK4 from loading an installed libim-nimfx-gtk4.so plugin that
   * would register NimfxGtk4IMContext before test_module does. */
  g_setenv ("GTK_IM_MODULE", "none", TRUE);
  g_setenv ("GIO_MODULE_DIR", runtime, TRUE);
  g_setenv ("GTK_PATH", runtime, TRUE);
  g_setenv ("GTK_EXE_PREFIX", runtime, TRUE);

  g_test_init (&argc, &argv, NULL);
  gtk_init_check ();

  test_module = g_object_new (test_type_module_get_type (), NULL);
  g_assert_true (g_type_module_use (G_TYPE_MODULE (test_module)));
  nimfx_gtk4_im_context_register_type (G_TYPE_MODULE (test_module));

  g_test_add_func ("/gtk4/im/dynamic-type", test_dynamic_type_registration);
  g_test_add_func ("/gtk4/im/surrounding-signal-return",
                   test_surrounding_signal_return_values);
  g_test_add_func ("/gtk4/im/surrounding-offsets-and-selection",
                   test_surrounding_offsets_and_selection);
  g_test_add_func ("/gtk4/im/null-event-and-no-surface-cursor",
                   test_null_event_and_no_surface_cursor);
  g_test_add_func ("/gtk4/im/password-purpose", test_password_purpose);
  gint status = g_test_run ();

  g_rmdir (directory);
  g_rmdir (runtime);
  g_free (socket_path);
  return status;
}
