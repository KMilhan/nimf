/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * test-ibus-preedit.c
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

#include "nimfx-ibus-preedit.h"
#include "nimfx-message-private.h"
#include <gio/gunixsocketaddress.h>
#include <glib/gstdio.h>
#include <string.h>

static void
test_ibus_preedit_character_offsets (void)
{
  NimfxPreeditAttr a0 = { NIMFX_PREEDIT_ATTR_UNDERLINE, 0, 1 };
  NimfxPreeditAttr *attrs[] = { &a0, NULL };
  guint cursor = 99;

  IBusText *text = g_object_ref_sink (
    nimfx_ibus_build_preedit_text ("한", attrs, 1, &cursor));
  g_assert_cmpstr (ibus_text_get_text (text), ==, "한");
  g_assert_cmpuint (cursor, ==, 1);

  IBusAttrList *list = ibus_text_get_attributes (text);
  g_assert_nonnull (list);
  IBusAttribute *attr0 = ibus_attr_list_get (list, 0);
  g_assert_nonnull (attr0);
  g_assert_cmpuint (attr0->type, ==, IBUS_ATTR_TYPE_UNDERLINE);
  g_assert_cmpuint (attr0->value, ==, IBUS_ATTR_UNDERLINE_SINGLE);
  g_assert_cmpuint (attr0->start_index, ==, 0);
  g_assert_cmpuint (attr0->end_index, ==, 1);
  g_assert_null (ibus_attr_list_get (list, 1));
  g_object_unref (text);
}

static void
test_ibus_preedit_clamping_and_filtering (void)
{
  NimfxPreeditAttr u0       = { NIMFX_PREEDIT_ATTR_UNDERLINE, 0, 99 };
  NimfxPreeditAttr h0       = { NIMFX_PREEDIT_ATTR_HIGHLIGHT, 1, 2 };
  NimfxPreeditAttr empty    = { NIMFX_PREEDIT_ATTR_UNDERLINE, 0, 0 };
  NimfxPreeditAttr inverted = { NIMFX_PREEDIT_ATTR_UNDERLINE, 2, 1 };
  NimfxPreeditAttr *attrs[] = { &u0, &h0, &empty, &inverted, NULL };
  guint cursor = 0;

  IBusText *text = g_object_ref_sink (
    nimfx_ibus_build_preedit_text ("日本語", attrs, 99, &cursor));
  g_assert_cmpuint (cursor, ==, 3);

  IBusAttrList *list = ibus_text_get_attributes (text);
  IBusAttribute *a0 = ibus_attr_list_get (list, 0);
  IBusAttribute *a1 = ibus_attr_list_get (list, 1);
  g_assert_nonnull (a0);
  g_assert_nonnull (a1);
  g_assert_null (ibus_attr_list_get (list, 2));

  g_assert_cmpuint (a0->value, ==, IBUS_ATTR_UNDERLINE_SINGLE);
  g_assert_cmpuint (a0->start_index, ==, 0);
  g_assert_cmpuint (a0->end_index, ==, 3);

  g_assert_cmpuint (a1->value, ==, IBUS_ATTR_UNDERLINE_DOUBLE);
  g_assert_cmpuint (a1->start_index, ==, 1);
  g_assert_cmpuint (a1->end_index, ==, 2);
  g_object_unref (text);

  /* Negative cursor, NULL text, and NULL attrs are handled safely. */
  cursor = 99;
  text = g_object_ref_sink (
    nimfx_ibus_build_preedit_text (NULL, attrs, -5, &cursor));
  g_assert_cmpstr (ibus_text_get_text (text), ==, "");
  g_assert_cmpuint (cursor, ==, 0);
  IBusAttrList *empty_list = ibus_text_get_attributes (text);
  g_assert_true (empty_list == NULL || ibus_attr_list_get (empty_list, 0) == NULL);
  g_object_unref (text);

  cursor = 0;
  text = g_object_ref_sink (
    nimfx_ibus_build_preedit_text ("a한😀b", NULL, 3, &cursor));
  g_assert_cmpstr (ibus_text_get_text (text), ==, "a한😀b");
  g_assert_cmpuint (cursor, ==, 3);
  empty_list = ibus_text_get_attributes (text);
  g_assert_true (empty_list == NULL || ibus_attr_list_get (empty_list, 0) == NULL);
  g_object_unref (text);

  /* start_index past n_chars is skipped; end_index == G_MAXUINT clamps to n_chars. */
  NimfxPreeditAttr past_end = { NIMFX_PREEDIT_ATTR_UNDERLINE, 10, 20 };
  NimfxPreeditAttr huge     = { NIMFX_PREEDIT_ATTR_HIGHLIGHT, 1, G_MAXUINT };
  NimfxPreeditAttr *mixed_attrs[] = { &past_end, &huge, NULL };
  cursor = 0;
  text = g_object_ref_sink (
    nimfx_ibus_build_preedit_text ("a한😀b", mixed_attrs, 4, &cursor));
  g_assert_cmpuint (cursor, ==, 4);
  list = ibus_text_get_attributes (text);
  a0 = ibus_attr_list_get (list, 0);
  g_assert_nonnull (a0);
  g_assert_cmpuint (a0->value, ==, IBUS_ATTR_UNDERLINE_DOUBLE);
  g_assert_cmpuint (a0->start_index, ==, 1);
  g_assert_cmpuint (a0->end_index, ==, 4);
  g_assert_null (ibus_attr_list_get (list, 1));
  g_object_unref (text);
}

static gchar *socket_path;

typedef struct
{
  GSocket *listener;
  GThread *thread;
} FakeIBusServer;

static gpointer
serve_ibus (gpointer data)
{
  FakeIBusServer *server = data;
  GSocket *conn = g_socket_accept (server->listener, NULL, NULL);
  g_assert_nonnull (conn);

  NimfxMessage *message;
  while ((message = nimfx_recv_message (conn)))
  {
    guint16 icid = message->header.icid;
    NimfxMessageType type = message->header.type;
    nimfx_message_unref (message);
    g_assert_true (nimfx_send_message (conn, icid, type + 1, NULL, 0, NULL));
  }

  g_object_unref (conn);
  return NULL;
}

static FakeIBusServer *
start_ibus_server (void)
{
  FakeIBusServer *server = g_new0 (FakeIBusServer, 1);
  g_autoptr(GSocketAddress) address =
    g_unix_socket_address_new_with_type (socket_path, -1,
                                         G_UNIX_SOCKET_ADDRESS_PATH);
  server->listener = g_socket_new (G_SOCKET_FAMILY_UNIX, G_SOCKET_TYPE_STREAM,
                                   G_SOCKET_PROTOCOL_DEFAULT, NULL);
  g_assert_true (g_socket_bind (server->listener, address, FALSE, NULL));
  g_assert_true (g_socket_listen (server->listener, NULL));
  server->thread = g_thread_new ("fake-ibus-server", serve_ibus, server);
  return server;
}

static void
stop_ibus_server (FakeIBusServer *server)
{
  g_thread_join (server->thread);
  g_object_unref (server->listener);
  g_assert_cmpint (g_unlink (socket_path), ==, 0);
  g_free (server);
}

static void
on_void_signal (G_GNUC_UNUSED NimfxIM *im, gpointer user_data)
{
  guint *count = user_data;
  (*count)++;
}

static void
on_commit_signal (G_GNUC_UNUSED NimfxIM *im,
                  G_GNUC_UNUSED const gchar *text,
                  gpointer user_data)
{
  guint *count = user_data;
  (*count)++;
}

static gboolean
on_retrieve_signal (G_GNUC_UNUSED NimfxIM *im, gpointer user_data)
{
  guint *count = user_data;
  (*count)++;
  return TRUE;
}

static gboolean
on_delete_signal (G_GNUC_UNUSED NimfxIM *im,
                  G_GNUC_UNUSED gint offset,
                  G_GNUC_UNUSED gint n_chars,
                  gpointer user_data)
{
  guint *count = user_data;
  (*count)++;
  return TRUE;
}

static void
test_ibus_clear_im_disconnects_signals (void)
{
  FakeIBusServer *server = start_ibus_server ();
  NimfxIM *im = nimfx_im_new ();
  NimfxIM *retained = g_object_ref (im);
  guint owner_calls = 0;
  guint other_calls = 0;

  g_signal_connect (im, "commit", G_CALLBACK (on_commit_signal), &owner_calls);
  g_signal_connect (im, "preedit-changed", G_CALLBACK (on_void_signal), &owner_calls);
  g_signal_connect (im, "preedit-end", G_CALLBACK (on_void_signal), &owner_calls);
  g_signal_connect (im, "retrieve-surrounding", G_CALLBACK (on_retrieve_signal), &owner_calls);
  g_signal_connect (im, "delete-surrounding", G_CALLBACK (on_delete_signal), &owner_calls);
  g_signal_connect (im, "commit", G_CALLBACK (on_commit_signal), &other_calls);

  nimfx_ibus_clear_im (&im, &owner_calls);
  g_assert_null (im);

  /* Emitting signals while an external ref keeps NimfxIM alive must not reach
   * the disconnected owner's handlers, while leaving other listeners intact. */
  gboolean handled = FALSE;
  g_signal_emit_by_name (retained, "commit", "a");
  g_signal_emit_by_name (retained, "preedit-changed");
  g_signal_emit_by_name (retained, "preedit-end");
  g_signal_emit_by_name (retained, "retrieve-surrounding", &handled);
  g_assert_false (handled);
  g_signal_emit_by_name (retained, "delete-surrounding", -1, 1, &handled);
  g_assert_false (handled);

  g_assert_cmpuint (owner_calls, ==, 0);
  g_assert_cmpuint (other_calls, ==, 1);

  nimfx_ibus_clear_im (&im, &owner_calls);
  nimfx_ibus_clear_im (NULL, &owner_calls);

  g_object_unref (retained);
  stop_ibus_server (server);
}

int
main (int argc, char **argv)
{
  g_autofree gchar *runtime = g_dir_make_tmp ("nimfx-test-ibus-preedit-XXXXXX", NULL);
  g_assert_nonnull (runtime);
  g_setenv ("XDG_RUNTIME_DIR", runtime, TRUE);
  g_autofree gchar *directory = g_build_filename (runtime, "nimfx", NULL);
  g_assert_cmpint (g_mkdir (directory, 0700), ==, 0);
  socket_path = g_build_filename (directory, "socket", NULL);

  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/ibus/preedit/character-offsets",
                   test_ibus_preedit_character_offsets);
  g_test_add_func ("/ibus/preedit/clamping-and-filtering",
                   test_ibus_preedit_clamping_and_filtering);
  g_test_add_func ("/ibus/dispose/disconnects-signals",
                   test_ibus_clear_im_disconnects_signals);
  gint status = g_test_run ();

  g_rmdir (directory);
  g_rmdir (runtime);
  g_free (socket_path);
  return status;
}
