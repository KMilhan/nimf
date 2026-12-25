/* NimfxIM client behavior against a private in-process server. */
#include "nimfx.h"
#include "nimfx-message-private.h"
#include <gio/gunixsocketaddress.h>
#include <glib/gstdio.h>
#include <string.h>
#include <unistd.h>

typedef struct
{
  GSocket *listener;
  GSocket *connection;
  GThread *thread;
  GMutex   lock;
  GArray  *cursor_areas;
  guint    created;
  guint    focus_ins;
  gboolean use_preedit;
  gboolean password_mode;
  guint    password_mode_count;
  /* Sends a commit to the first context before it answers this message type
   * of a later context. */
  NimfxMessageType interrupted_type;
  guint16  first_icid;
  gboolean interleave_filter_event;
  gboolean got_retrieve_reply;
  gboolean got_set_surrounding;
} FakeServer;

static gchar *socket_path;

static gpointer
serve (gpointer data)
{
  FakeServer *server = data;
  GSocket *connection = g_socket_accept (server->listener, NULL, NULL);
  g_assert_nonnull (connection);
  g_mutex_lock (&server->lock);
  server->connection = g_object_ref (connection);
  g_mutex_unlock (&server->lock);

  NimfxMessage *message;
  gboolean pending_filter_reply = FALSE;
  guint16  pending_filter_icid = 0;

  while ((message = nimfx_recv_message (connection)))
  {
    gboolean handled = FALSE;
    gboolean boolean_reply = message->header.type == NIMFX_MESSAGE_FILTER_EVENT;
    gboolean send_reply = TRUE;
    g_mutex_lock (&server->lock);
    if (message->header.type == NIMFX_MESSAGE_CREATE_CONTEXT)
    {
      if (server->created++ == 0)
        server->first_icid = message->header.icid;
    }
    else if (message->header.type == NIMFX_MESSAGE_FOCUS_IN)
      server->focus_ins++;
    else if (message->header.type == NIMFX_MESSAGE_SET_USE_PREEDIT)
      memcpy (&server->use_preedit, message->data, sizeof server->use_preedit);
    else if (message->header.type == NIMFX_MESSAGE_SET_PASSWORD_MODE)
    {
      memcpy (&server->password_mode, message->data, sizeof server->password_mode);
      server->password_mode_count++;
    }
    else if (message->header.type == NIMFX_MESSAGE_SET_CURSOR_LOCATION)
      g_array_append_vals (server->cursor_areas, message->data, 1);
    else if (message->header.type == NIMFX_MESSAGE_RETRIEVE_SURROUNDING_REPLY)
      server->got_retrieve_reply = TRUE;
    else if (message->header.type == NIMFX_MESSAGE_SET_SURROUNDING)
      server->got_set_surrounding = TRUE;
    g_mutex_unlock (&server->lock);

    if (message->header.type == server->interrupted_type &&
        message->header.icid != server->first_icid)
      g_assert_true (nimfx_send_message (connection, server->first_icid,
                                         NIMFX_MESSAGE_COMMIT, "a", 2, NULL));

    if (message->header.type == NIMFX_MESSAGE_COMMIT_REPLY)
    {
      send_reply = FALSE;
    }
    else if (server->interleave_filter_event &&
        message->header.type == NIMFX_MESSAGE_FILTER_EVENT)
    {
      pending_filter_reply = TRUE;
      pending_filter_icid = message->header.icid;
      send_reply = FALSE;
      g_assert_true (nimfx_send_message (connection, message->header.icid,
                                         NIMFX_MESSAGE_RETRIEVE_SURROUNDING,
                                         NULL, 0, NULL));
    }
    else if (message->header.type == NIMFX_MESSAGE_RETRIEVE_SURROUNDING_REPLY)
    {
      send_reply = FALSE;
    }
    else if (pending_filter_reply &&
             message->header.type == NIMFX_MESSAGE_SET_SURROUNDING)
    {
      /* Deliver outer FILTER_EVENT_REPLY before inner SET_SURROUNDING_REPLY. */
      gboolean filter_handled = TRUE;
      g_assert_true (nimfx_send_message (connection, pending_filter_icid,
                                         NIMFX_MESSAGE_FILTER_EVENT_REPLY,
                                         &filter_handled, sizeof filter_handled, NULL));
      pending_filter_reply = FALSE;
    }

    if (send_reply)
      g_assert_true (nimfx_send_message (connection, message->header.icid,
                                         message->header.type + 1,
                                         boolean_reply ? &handled : NULL,
                                         boolean_reply ? sizeof handled : 0, NULL));
    nimfx_message_unref (message);
  }
  g_object_unref (connection);
  return NULL;
}

static FakeServer *
fake_server_start (void)
{
  FakeServer *server = g_new0 (FakeServer, 1);
  g_autoptr(GSocketAddress) address =
    g_unix_socket_address_new_with_type (socket_path, -1, G_UNIX_SOCKET_ADDRESS_PATH);
  g_mutex_init (&server->lock);
  server->use_preedit = TRUE;
  server->interrupted_type = NIMFX_MESSAGE_NONE;
  server->cursor_areas = g_array_new (FALSE, FALSE, sizeof (NimfxRectangle));
  server->listener = g_socket_new (G_SOCKET_FAMILY_UNIX, G_SOCKET_TYPE_STREAM,
                                   G_SOCKET_PROTOCOL_DEFAULT, NULL);
  g_assert_true (g_socket_bind (server->listener, address, FALSE, NULL));
  g_assert_true (g_socket_listen (server->listener, NULL));
  server->thread = g_thread_new ("fake-nimfx", serve, server);
  return server;
}

/* Joins after the client closes, or after shutdown() forces a disconnect. */
static void
fake_server_stop (FakeServer *server, gboolean disconnect)
{
  if (disconnect)
  {
    g_mutex_lock (&server->lock);
    g_assert_true (g_socket_shutdown (server->connection, TRUE, TRUE, NULL));
    g_mutex_unlock (&server->lock);
  }
  g_thread_join (server->thread);
  g_clear_object (&server->connection);
  g_object_unref (server->listener);
  g_assert_cmpint (g_unlink (socket_path), ==, 0);
  g_array_unref (server->cursor_areas);
  g_mutex_clear (&server->lock);
  g_free (server);
}

static guint
cursor_count (FakeServer *server)
{
  g_mutex_lock (&server->lock);
  guint count = server->cursor_areas->len;
  g_mutex_unlock (&server->lock);
  return count;
}

static void
assert_last_cursor (FakeServer *server, const NimfxRectangle *expected)
{
  g_mutex_lock (&server->lock);
  g_assert_cmpuint (server->cursor_areas->len, >, 0);
  NimfxRectangle last = g_array_index (server->cursor_areas, NimfxRectangle,
                                       server->cursor_areas->len - 1);
  g_mutex_unlock (&server->lock);
  g_assert_cmpmem (&last, sizeof last, expected, sizeof *expected);
}

/* The client connects when its socket monitor sees the new server. */
static void
wait_for_context (FakeServer *server)
{
  gint64 deadline = g_get_monotonic_time () + 5 * G_TIME_SPAN_SECOND;
  for (;;)
  {
    g_mutex_lock (&server->lock);
    gboolean created = server->created == 1;
    g_mutex_unlock (&server->lock);
    if (created)
      break;
    g_assert_cmpint (g_get_monotonic_time (), <, deadline);
    g_main_context_iteration (NULL, FALSE);
    g_usleep (10 * G_TIME_SPAN_MILLISECOND);
  }
}

static void
assert_client_state (FakeServer *server, guint focus_ins, gboolean use_preedit)
{
  g_mutex_lock (&server->lock);
  g_assert_cmpuint (server->created, ==, 1);
  g_assert_cmpuint (server->focus_ins, ==, focus_ins);
  g_assert_cmpint (server->use_preedit, ==, use_preedit);
  g_mutex_unlock (&server->lock);
}

static void
test_unchanged_cursor_location_is_sent_once (void)
{
  const NimfxRectangle first  = { 10, 20, 0, 18 };
  const NimfxRectangle second = { 24, 20, 0, 18 };
  FakeServer *server = fake_server_start ();
  NimfxIM *im = nimfx_im_new ();

  nimfx_im_set_cursor_location (im, &first);
  nimfx_im_set_cursor_location (im, &first);
  g_assert_cmpuint (cursor_count (server), ==, 1);
  assert_last_cursor (server, &first);

  nimfx_im_set_cursor_location (im, &second);
  nimfx_im_set_cursor_location (im, &second);
  nimfx_im_set_cursor_location (im, &first);
  g_assert_cmpuint (cursor_count (server), ==, 3);
  assert_last_cursor (server, &first);

  g_object_unref (im);
  fake_server_stop (server, FALSE);
}

static void
test_reconnect_resends_cursor_location (void)
{
  const NimfxRectangle area = { 10, 20, 0, 18 };
  FakeServer *server = fake_server_start ();
  NimfxIM *im = nimfx_im_new ();
  nimfx_im_set_cursor_location (im, &area);
  g_assert_cmpuint (cursor_count (server), ==, 1);

  /* Let the client observe the hangup before the socket file reappears. */
  fake_server_stop (server, TRUE);
  while (g_main_context_iteration (NULL, FALSE))
    ;

  server = fake_server_start ();
  wait_for_context (server);

  nimfx_im_set_cursor_location (im, &area);
  g_assert_cmpuint (cursor_count (server), ==, 1);
  assert_last_cursor (server, &area);

  g_object_unref (im);
  fake_server_stop (server, FALSE);
}

/* GNOME gives an IBus engine 4 seconds to start, and at login the server can
 * need most of that. */
static void
test_new_does_not_wait_for_the_server (void)
{
  gint64 start = g_get_monotonic_time ();
  NimfxIM *im = nimfx_im_new ();
  g_assert_cmpint (g_get_monotonic_time () - start, <, G_TIME_SPAN_SECOND / 2);

  NimfxEvent event = { 0 };
  event.key.type = NIMFX_EVENT_KEY_PRESS;
  g_assert_false (nimfx_im_filter_event (im, &event));
  g_object_unref (im);
}

static void
test_late_server_receives_client_state (void)
{
  NimfxIM *im = nimfx_im_new ();
  nimfx_im_set_use_preedit (im, FALSE);
  nimfx_im_focus_in (im);

  FakeServer *server = fake_server_start ();
  wait_for_context (server);
  assert_client_state (server, 1, FALSE);

  g_object_unref (im);
  fake_server_stop (server, FALSE);
}

static void
test_late_server_ignores_lost_focus (void)
{
  NimfxIM *im = nimfx_im_new ();
  nimfx_im_focus_in (im);
  nimfx_im_focus_out (im);

  FakeServer *server = fake_server_start ();
  wait_for_context (server);
  assert_client_state (server, 0, TRUE);

  g_object_unref (im);
  fake_server_stop (server, FALSE);
}

/* A toolkit that does not run the GLib main loop gets no monitor events. */
static void
test_focus_in_connects_without_main_loop (void)
{
  NimfxIM *im = nimfx_im_new ();
  FakeServer *server = fake_server_start ();
  nimfx_im_focus_in (im);
  assert_client_state (server, 1, TRUE);

  g_object_unref (im);
  fake_server_stop (server, FALSE);
}

static void
assert_password_mode (FakeServer *server, gboolean password_mode, guint count)
{
  g_mutex_lock (&server->lock);
  g_assert_cmpint (server->password_mode, ==, password_mode);
  g_assert_cmpuint (server->password_mode_count, ==, count);
  g_mutex_unlock (&server->lock);
}

static void
test_password_mode_is_sent_on_change (void)
{
  FakeServer *server = fake_server_start ();
  NimfxIM *im = nimfx_im_new ();

  nimfx_im_set_password_mode (im, FALSE);
  assert_password_mode (server, FALSE, 0);
  nimfx_im_set_password_mode (im, TRUE);
  nimfx_im_set_password_mode (im, TRUE);
  assert_password_mode (server, TRUE, 1);
  nimfx_im_set_password_mode (im, FALSE);
  assert_password_mode (server, FALSE, 2);

  g_object_unref (im);
  fake_server_stop (server, FALSE);
}

/* The daemon can start or restart while a password field has the focus. */
static void
test_late_server_receives_password_mode (void)
{
  NimfxIM *im = nimfx_im_new ();
  nimfx_im_set_password_mode (im, TRUE);
  nimfx_im_focus_in (im);

  for (guint i = 0; i < 2; i++)
  {
    FakeServer *server = fake_server_start ();
    wait_for_context (server);
    assert_client_state (server, 1, TRUE);
    assert_password_mode (server, TRUE, 1);
    fake_server_stop (server, TRUE);
    while (g_main_context_iteration (NULL, FALSE))
      ;
  }

  g_object_unref (im);
}

static void
focus_other (G_GNUC_UNUSED NimfxIM *im, G_GNUC_UNUSED const gchar *text, gpointer other)
{
  nimfx_im_focus_in (other);
}

/* A handler of one context focuses another that is still being created. */
static void
test_focus_in_during_creation_is_sent_once (gconstpointer type)
{
  NimfxIM *first = nimfx_im_new ();
  NimfxIM *second = nimfx_im_new ();
  nimfx_im_set_use_preedit (second, FALSE);
  g_signal_connect (first, "commit", G_CALLBACK (focus_other), second);

  FakeServer *server = fake_server_start ();
  g_mutex_lock (&server->lock);
  server->interrupted_type = GPOINTER_TO_INT (type);
  g_mutex_unlock (&server->lock);
  nimfx_im_focus_in (first);
  nimfx_im_focus_out (first);

  gint64 deadline = g_get_monotonic_time () + 5 * G_TIME_SPAN_SECOND;
  guint focus_ins = 0;
  while (focus_ins < 2)
  {
    g_assert_cmpint (g_get_monotonic_time (), <, deadline);
    g_main_context_iteration (NULL, FALSE);
    g_usleep (10 * G_TIME_SPAN_MILLISECOND);
    g_mutex_lock (&server->lock);
    focus_ins = server->focus_ins;
    g_mutex_unlock (&server->lock);
  }
  g_mutex_lock (&server->lock);
  g_assert_cmpuint (server->created, ==, 2);
  g_assert_cmpuint (server->focus_ins, ==, 2);
  g_assert_false (server->use_preedit);
  g_mutex_unlock (&server->lock);

  g_object_unref (second);
  g_object_unref (first);
  fake_server_stop (server, FALSE);
}

static gboolean
on_retrieve_surrounding (NimfxIM *im, gpointer user_data)
{
  gboolean *called = user_data;
  *called = TRUE;
  nimfx_im_set_surrounding (im, "hello", -1, 5);
  return TRUE;
}

static void
test_interleaved_out_of_order_replies (void)
{
  FakeServer *server = fake_server_start ();
  server->interleave_filter_event = TRUE;
  NimfxIM *im = nimfx_im_new ();
  gboolean retrieve_called = FALSE;

  g_signal_connect (im, "retrieve-surrounding",
                    G_CALLBACK (on_retrieve_surrounding), &retrieve_called);

  g_autofree gchar *preedit = NULL;
  NimfxPreeditAttr **attrs = NULL;
  gint cursor_pos = -1;
  nimfx_im_get_preedit_string (im, &preedit, &attrs, &cursor_pos);
  g_assert_cmpstr (preedit, ==, "");
  g_assert_nonnull (attrs);
  g_assert_null (attrs[0]);
  nimfx_preedit_attr_freev (attrs);

  NimfxEvent event = { 0 };
  event.key.type = NIMFX_EVENT_KEY_PRESS;
  g_assert_true (nimfx_im_filter_event (im, &event));
  g_assert_true (retrieve_called);

  g_mutex_lock (&server->lock);
  gboolean got_set_surrounding = server->got_set_surrounding;
  g_mutex_unlock (&server->lock);
  g_assert_true (got_set_surrounding);

  g_object_unref (im);
  fake_server_stop (server, FALSE);
}

int
main (int argc, char **argv)
{
  /* Read once by GLib; set before any runtime-directory lookup. */
  g_autofree gchar *runtime = g_dir_make_tmp ("nimfx-test-im-XXXXXX", NULL);
  g_assert_nonnull (runtime);
  g_setenv ("XDG_RUNTIME_DIR", runtime, TRUE);
  g_autofree gchar *directory = g_build_filename (runtime, "nimfx", NULL);
  g_assert_cmpint (g_mkdir (directory, 0700), ==, 0);
  socket_path = g_build_filename (directory, "socket", NULL);

  /* Stands in for a server that has started but does not listen yet. */
  g_autofree gchar *stub = g_build_filename (runtime, "nimfx-stub", NULL);
  g_autofree gchar *stub_nimfx = g_build_filename (stub, "nimfx", NULL);
  g_autofree gchar *true_path = g_find_program_in_path ("true");
  g_assert_nonnull (true_path);
  g_assert_cmpint (g_mkdir (stub, 0700), ==, 0);
  g_assert_cmpint (symlink (true_path, stub_nimfx), ==, 0);
  g_setenv ("PATH", stub, TRUE);

  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/im/unchanged-cursor-location-is-sent-once",
                   test_unchanged_cursor_location_is_sent_once);
  g_test_add_func ("/im/reconnect-resends-cursor-location",
                   test_reconnect_resends_cursor_location);
  g_test_add_func ("/im/new-does-not-wait-for-the-server",
                   test_new_does_not_wait_for_the_server);
  g_test_add_func ("/im/late-server-receives-client-state",
                   test_late_server_receives_client_state);
  g_test_add_func ("/im/late-server-ignores-lost-focus",
                   test_late_server_ignores_lost_focus);
  g_test_add_func ("/im/focus-in-connects-without-main-loop",
                   test_focus_in_connects_without_main_loop);
  g_test_add_func ("/im/password-mode-is-sent-on-change",
                   test_password_mode_is_sent_on_change);
  g_test_add_func ("/im/late-server-receives-password-mode",
                   test_late_server_receives_password_mode);
  g_test_add_data_func ("/im/focus-in-while-context-is-created",
                        GINT_TO_POINTER (NIMFX_MESSAGE_CREATE_CONTEXT),
                        test_focus_in_during_creation_is_sent_once);
  g_test_add_data_func ("/im/focus-in-while-preedit-mode-is-sent",
                        GINT_TO_POINTER (NIMFX_MESSAGE_SET_USE_PREEDIT),
                        test_focus_in_during_creation_is_sent_once);
  g_test_add_func ("/im/interleaved-out-of-order-replies",
                   test_interleaved_out_of_order_replies);
  gint status = g_test_run ();

  g_unlink (stub_nimfx);
  g_rmdir (stub);
  g_rmdir (directory);
  g_rmdir (runtime);
  g_free (socket_path);
  return status;
}
