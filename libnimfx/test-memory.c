#include "nimfx-message-private.h"
#include <sys/socket.h>
#include <string.h>
#include <unistd.h>

static NimfxMessage *
receive_body (NimfxMessageType type, const gchar *body, guint16 length)
{
  gint fds[2];
  g_assert_cmpint (socketpair (AF_UNIX, SOCK_STREAM, 0, fds), ==, 0);
  g_autoptr(GSocket) sender = g_socket_new_from_fd (fds[0], NULL);
  g_autoptr(GSocket) receiver = g_socket_new_from_fd (fds[1], NULL);
  NimfxMessageHeader header = { .icid = 1, .type = type, .data_len = length };
  g_assert_cmpint (g_socket_send (sender, (gchar *) &header, sizeof header,
                                 NULL, NULL), ==, sizeof header);
  if (length)
    g_assert_cmpint (g_socket_send (sender, body, length, NULL, NULL), ==, length);
  g_socket_close (sender, NULL);
  return nimfx_recv_message (receiver);
}

static guint destroyed;

static void
destroy_body (gpointer data)
{
  destroyed++;
  g_free (data);
}

static void
test_result_owns_reply (void)
{
  destroyed = 0;
  NimfxResult *result = nimfx_result_new ();
  result->reply = nimfx_message_new_full (NIMFX_MESSAGE_COMMIT, 1,
                                         g_strdup ("text"), 5, destroy_body);
  NimfxMessage *retained = nimfx_message_ref (result->reply);
  nimfx_result_unref (result);
  g_assert_cmpuint (destroyed, ==, 0);
  nimfx_message_unref (retained);
  g_assert_cmpuint (destroyed, ==, 1);
}

static void
test_replace_body (void)
{
  destroyed = 0;
  NimfxMessage *message = nimfx_message_new_full (NIMFX_MESSAGE_COMMIT, 1,
                                             g_strdup ("old"), 4, destroy_body);
  nimfx_message_set_body (message, g_strdup ("new"), 4, destroy_body);
  g_assert_cmpuint (destroyed, ==, 1);
  g_assert_cmpstr (nimfx_message_get_body (message), ==, "new");
  nimfx_message_unref (message);
  g_assert_cmpuint (destroyed, ==, 2);
}

static void
test_invalid_bodies (void)
{
  const NimfxMessageType types[] = {
    NIMFX_MESSAGE_FILTER_EVENT, NIMFX_MESSAGE_SET_CURSOR_LOCATION,
    NIMFX_MESSAGE_SET_USE_PREEDIT, NIMFX_MESSAGE_SET_PASSWORD_MODE,
    NIMFX_MESSAGE_SET_SURROUNDING,
    NIMFX_MESSAGE_PREEDIT_CHANGED, NIMFX_MESSAGE_COMMIT,
    NIMFX_MESSAGE_DELETE_SURROUNDING, NIMFX_MESSAGE_FILTER_EVENT_REPLY,
    NIMFX_MESSAGE_RETRIEVE_SURROUNDING_REPLY,
    NIMFX_MESSAGE_DELETE_SURROUNDING_REPLY
  };
  for (guint i = 0; i < G_N_ELEMENTS (types); i++)
    g_assert_null (receive_body (types[i], NULL, 0));
  g_assert_null (receive_body (NIMFX_MESSAGE_COMMIT, "bad", 3));
  g_assert_null (receive_body (NIMFX_MESSAGE_PREEDIT_CHANGED, "bad!tail", 8));
  g_assert_null (receive_body (NIMFX_MESSAGE_CREATE_CONTEXT, "x", 1));
  g_assert_null (receive_body (G_MAXINT, NULL, 0));
}

static void
test_valid_bodies (void)
{
  g_autoptr(NimfxMessage) commit = receive_body (NIMFX_MESSAGE_COMMIT, "日本語", 10);
  g_assert_nonnull (commit);
  g_assert_cmpstr (nimfx_message_get_body (commit), ==, "日本語");

  gchar preedit[2 + sizeof (NimfxPreeditAttr) + sizeof (gint)] = { 'a', 0 };
  NimfxPreeditAttr attr = { 0 };
  gint cursor = 1;
  memcpy (preedit + 2, &attr, sizeof attr);
  memcpy (preedit + 2 + sizeof attr, &cursor, sizeof cursor);
  g_autoptr(NimfxMessage) message = receive_body (NIMFX_MESSAGE_PREEDIT_CHANGED,
                                               preedit, sizeof preedit);
  g_assert_nonnull (message);
}

static void
test_truncated_body (void)
{
  gint fds[2];
  g_assert_cmpint (socketpair (AF_UNIX, SOCK_STREAM, 0, fds), ==, 0);
  g_autoptr(GSocket) sender = g_socket_new_from_fd (fds[0], NULL);
  g_autoptr(GSocket) receiver = g_socket_new_from_fd (fds[1], NULL);
  NimfxMessageHeader header = { .icid = 1, .type = NIMFX_MESSAGE_COMMIT,
                                .data_len = 20 };
  g_socket_send (sender, (gchar *) &header, sizeof header, NULL, NULL);
  g_socket_send (sender, "short", 6, NULL, NULL);
  g_socket_close (sender, NULL);
  g_assert_null (nimfx_recv_message (receiver));
}

static void
test_cancelled_wait (void)
{
  g_autoptr(NimfxResult) result = nimfx_result_new ();
  g_autoptr(GMainContext) context = g_main_context_new ();
  result->cancelled = TRUE;
  /* A disconnected peer must not enter a main loop with no reply source. */
  nimfx_result_iteration_until (result, context, 1, NIMFX_MESSAGE_COMMIT_REPLY);
}

static void
test_oversized_send (void)
{
  gint fds[2];
  g_assert_cmpint (socketpair (AF_UNIX, SOCK_STREAM, 0, fds), ==, 0);
  g_autoptr(GSocket) sender = g_socket_new_from_fd (fds[0], NULL);
  g_autoptr(GSocket) receiver = g_socket_new_from_fd (fds[1], NULL);
  destroyed = 0;
  g_assert_false (nimfx_send_message (sender, 1, NIMFX_MESSAGE_COMMIT,
                                   g_malloc0 (G_MAXUINT16 + 1), G_MAXUINT16 + 1,
                                   destroy_body));
  g_assert_cmpuint (destroyed, ==, 1);
  g_assert_true (g_socket_is_closed (sender));
}

static void
test_unknown_header_rejected_without_body (void)
{
  gint fds[2];
  g_assert_cmpint (socketpair (AF_UNIX, SOCK_STREAM, 0, fds), ==, 0);
  g_autoptr(GSocket) sender = g_socket_new_from_fd (fds[0], NULL);
  g_autoptr(GSocket) receiver = g_socket_new_from_fd (fds[1], NULL);

  const NimfxMessageHeader headers[] = {
    { .icid = 1, .type = G_MAXINT, .data_len = G_MAXUINT16 },
    { .icid = 1, .type = NIMFX_MESSAGE_NONE, .data_len = G_MAXUINT16 },
    { .icid = 1, .type = NIMFX_MESSAGE_CREATE_CONTEXT, .data_len = G_MAXUINT16 },
    { .icid = 1, .type = NIMFX_MESSAGE_COMMIT, .data_len = 0 }
  };

  /* Keep sender open so recv would block if it tried to read a bogus body. */
  for (guint i = 0; i < G_N_ELEMENTS (headers); i++)
  {
    g_assert_cmpint (g_socket_send (sender, (const gchar *) &headers[i],
                                    sizeof headers[i], NULL, NULL),
                     ==, sizeof headers[i]);
    g_assert_null (nimfx_recv_message (receiver));
  }
}

typedef struct
{
  GSocket     *socket;
  const gchar *bytes;
  gsize        len;
  gsize        chunk_size;
} FragmentSender;

static gpointer
send_fragmented (gpointer data)
{
  FragmentSender *ctx = data;
  gsize offset = 0;

  while (offset < ctx->len)
  {
    gsize step = MIN (ctx->chunk_size, ctx->len - offset);
    gssize written = g_socket_send (ctx->socket, ctx->bytes + offset, step,
                                    NULL, NULL);
    g_assert_cmpint (written, >, 0);
    offset += (gsize) written;
    g_thread_yield ();
  }

  return NULL;
}

static void
test_fragmented_stream_receive (void)
{
  g_autoptr(GString) text = g_string_new (NULL);
  while (text->len < 20000)
    g_string_append (text, "가나다라");

  NimfxMessageHeader commit_header = {
    .icid = 3,
    .type = NIMFX_MESSAGE_COMMIT,
    .data_len = (guint16) (text->len + 1)
  };
  g_autoptr(GByteArray) stream = g_byte_array_new ();
  g_byte_array_append (stream, (const guint8 *) &commit_header, sizeof commit_header);
  g_byte_array_append (stream, (const guint8 *) text->str, text->len + 1);

  NimfxPreeditAttr attr = {
    .type = NIMFX_PREEDIT_ATTR_UNDERLINE,
    .start_index = 0,
    .end_index = (guint) g_utf8_strlen (text->str, (gssize) text->len)
  };
  gint cursor = 7;
  NimfxMessageHeader preedit_header = {
    .icid = 4,
    .type = NIMFX_MESSAGE_PREEDIT_CHANGED,
    .data_len = (guint16) (text->len + 1 + sizeof attr + sizeof cursor)
  };
  g_byte_array_append (stream, (const guint8 *) &preedit_header, sizeof preedit_header);
  g_byte_array_append (stream, (const guint8 *) text->str, text->len + 1);
  g_byte_array_append (stream, (const guint8 *) &attr, sizeof attr);
  g_byte_array_append (stream, (const guint8 *) &cursor, sizeof cursor);

  gint fds[2];
  g_assert_cmpint (socketpair (AF_UNIX, SOCK_STREAM, 0, fds), ==, 0);
  g_autoptr(GSocket) sender = g_socket_new_from_fd (fds[0], NULL);
  g_autoptr(GSocket) receiver = g_socket_new_from_fd (fds[1], NULL);

  FragmentSender ctx = {
    .socket = sender,
    .bytes = (const gchar *) stream->data,
    .len = stream->len,
    .chunk_size = 13
  };
  GThread *thread = g_thread_new ("frag-send", send_fragmented, &ctx);

  g_autoptr(NimfxMessage) commit = nimfx_recv_message (receiver);
  g_assert_nonnull (commit);
  g_assert_cmpuint (commit->header.icid, ==, 3);
  g_assert_cmpint (commit->header.type, ==, NIMFX_MESSAGE_COMMIT);
  g_assert_cmpstr (nimfx_message_get_body (commit), ==, text->str);

  g_autoptr(NimfxMessage) preedit = nimfx_recv_message (receiver);
  g_assert_nonnull (preedit);
  g_assert_cmpuint (preedit->header.icid, ==, 4);
  g_assert_cmpint (preedit->header.type, ==, NIMFX_MESSAGE_PREEDIT_CHANGED);
  g_assert_cmpstr (nimfx_message_get_body (preedit), ==, text->str);
  gint got_cursor = 0;
  memcpy (&got_cursor, preedit->data + preedit->header.data_len - sizeof got_cursor,
          sizeof got_cursor);
  g_assert_cmpint (got_cursor, ==, cursor);

  g_thread_join (thread);
}

typedef struct
{
  GSocket *socket;
  gchar   *payload;
  gsize    len;
} LargeSender;

static gpointer
send_large_message (gpointer data)
{
  LargeSender *ctx = data;
  g_assert_true (nimfx_send_message (ctx->socket, 9, NIMFX_MESSAGE_COMMIT,
                                     ctx->payload, ctx->len, NULL));
  return NULL;
}

static void
test_nonblocking_large_transfer (void)
{
  const gsize body_len = 60000;
  g_autofree gchar *payload = g_malloc (body_len);
  memset (payload, 'x', body_len - 1);
  payload[body_len - 1] = '\0';

  gint fds[2];
  g_assert_cmpint (socketpair (AF_UNIX, SOCK_STREAM, 0, fds), ==, 0);
  g_autoptr(GSocket) sender = g_socket_new_from_fd (fds[0], NULL);
  g_autoptr(GSocket) receiver = g_socket_new_from_fd (fds[1], NULL);
  g_socket_set_blocking (sender, FALSE);
  g_socket_set_blocking (receiver, FALSE);

  LargeSender ctx = { .socket = sender, .payload = payload, .len = body_len };
  GThread *thread = g_thread_new ("nb-send", send_large_message, &ctx);

  g_autoptr(NimfxMessage) received = nimfx_recv_message (receiver);
  g_thread_join (thread);

  g_assert_nonnull (received);
  g_assert_cmpuint (received->header.icid, ==, 9);
  g_assert_cmpuint (received->header.data_len, ==, body_len);
  g_assert_cmpmem (received->data, body_len, payload, body_len);
}

static void
test_partial_send_small_sndbuf (void)
{
  const gsize body_len = 65000;
  g_autofree gchar *payload = g_malloc (body_len);
  for (gsize i = 0; i < body_len - 1; i++)
    payload[i] = (gchar) ('a' + (i % 26));
  payload[body_len - 1] = '\0';

  gint fds[2];
  gint sndbuf = 4096;
  g_assert_cmpint (socketpair (AF_UNIX, SOCK_STREAM, 0, fds), ==, 0);
  g_assert_cmpint (setsockopt (fds[0], SOL_SOCKET, SO_SNDBUF,
                               &sndbuf, sizeof sndbuf), ==, 0);
  g_autoptr(GSocket) sender = g_socket_new_from_fd (fds[0], NULL);
  g_autoptr(GSocket) receiver = g_socket_new_from_fd (fds[1], NULL);

  /* Small SO_SNDBUF forces partial sendmsg() writes that return OK in GLib. */
  LargeSender ctx = { .socket = sender, .payload = payload, .len = body_len };
  GThread *thread = g_thread_new ("partial-send", send_large_message, &ctx);

  g_autoptr(NimfxMessage) received = nimfx_recv_message (receiver);
  g_thread_join (thread);

  g_assert_nonnull (received);
  g_assert_cmpuint (received->header.icid, ==, 9);
  g_assert_cmpuint (received->header.data_len, ==, body_len);
  g_assert_cmpmem (received->data, body_len, payload, body_len);
}

typedef struct
{
  NimfxResult  *result;
  GMainContext *context;
  gboolean      inner_ok;
} NestedReplyState;

static gboolean
push_interleaved_replies (gpointer data)
{
  NestedReplyState *state = data;
  gboolean *yes = g_new (gboolean, 1);
  gboolean *no = g_new (gboolean, 1);
  *yes = TRUE;
  *no = FALSE;

  g_autoptr(NimfxMessage) outer_reply =
    nimfx_message_new_full (NIMFX_MESSAGE_COMMIT_REPLY, 1, NULL, 0, NULL);
  g_autoptr(NimfxMessage) inner_reply =
    nimfx_message_new_full (NIMFX_MESSAGE_PREEDIT_END_REPLY, 2, NULL, 0, NULL);
  g_autoptr(NimfxMessage) dup1 =
    nimfx_message_new_full (NIMFX_MESSAGE_DELETE_SURROUNDING_REPLY, 1,
                            no, sizeof (*no), g_free);
  g_autoptr(NimfxMessage) dup2 =
    nimfx_message_new_full (NIMFX_MESSAGE_DELETE_SURROUNDING_REPLY, 1,
                            yes, sizeof (*yes), g_free);

  nimfx_result_push_reply (state->result, outer_reply);
  nimfx_result_push_reply (state->result, dup1);
  nimfx_result_push_reply (state->result, dup2);
  nimfx_result_push_reply (state->result, inner_reply);

  g_autoptr(NimfxMessage) got_inner =
    nimfx_result_wait_reply (state->result, state->context, 2,
                             NIMFX_MESSAGE_PREEDIT_END_REPLY);
  state->inner_ok = got_inner != NULL &&
                    got_inner->header.icid == 2 &&
                    got_inner->header.type == NIMFX_MESSAGE_PREEDIT_END_REPLY;
  return G_SOURCE_REMOVE;
}

static void
test_interleaved_replies (void)
{
  g_autoptr(NimfxResult) result = nimfx_result_new ();
  g_autoptr(GMainContext) context = g_main_context_new ();
  NestedReplyState state = { .result = result, .context = context };

  GSource *source = g_idle_source_new ();
  g_source_set_callback (source, push_interleaved_replies, &state, NULL);
  g_source_attach (source, context);
  g_source_unref (source);

  g_autoptr(NimfxMessage) got_outer =
    nimfx_result_wait_reply (result, context, 1, NIMFX_MESSAGE_COMMIT_REPLY);
  g_assert_true (state.inner_ok);
  g_assert_nonnull (got_outer);
  g_assert_cmpuint (got_outer->header.icid, ==, 1);
  g_assert_cmpint (got_outer->header.type, ==, NIMFX_MESSAGE_COMMIT_REPLY);

  g_autoptr(NimfxMessage) first =
    nimfx_result_wait_reply (result, context, 1,
                             NIMFX_MESSAGE_DELETE_SURROUNDING_REPLY);
  g_autoptr(NimfxMessage) second =
    nimfx_result_wait_reply (result, context, 1,
                             NIMFX_MESSAGE_DELETE_SURROUNDING_REPLY);
  g_assert_nonnull (first);
  g_assert_nonnull (second);
  g_assert_false (*(gboolean *) first->data);
  g_assert_true (*(gboolean *) second->data);
}

static void
test_stalled_recv_timeout (void)
{
  gint fds[2];
  g_assert_cmpint (socketpair (AF_UNIX, SOCK_STREAM, 0, fds), ==, 0);
  g_autoptr(GSocket) sender = g_socket_new_from_fd (fds[0], NULL);
  g_autoptr(GSocket) receiver = g_socket_new_from_fd (fds[1], NULL);
  NimfxMessageHeader header = {
    .icid = 1,
    .type = NIMFX_MESSAGE_COMMIT,
    .data_len = 20
  };
  gint64 start = g_get_monotonic_time ();

  /* Keep sender open after a partial body so recv must hit the timeout. */
  g_assert_cmpint (g_socket_send (sender, (const gchar *) &header, sizeof header,
                                  NULL, NULL), ==, sizeof header);
  g_assert_cmpint (g_socket_send (sender, "a", 1, NULL, NULL), ==, 1);
  g_assert_null (nimfx_recv_message (receiver));
  g_assert_cmpint (g_get_monotonic_time () - start, >=, 1500000);
}

static void
test_stalled_send_timeout (void)
{
  gint fds[2];
  gchar filler[4096];
  gboolean filled = FALSE;
  memset (filler, 'z', sizeof filler);

  g_assert_cmpint (socketpair (AF_UNIX, SOCK_STREAM, 0, fds), ==, 0);
  g_autoptr(GSocket) sender = g_socket_new_from_fd (fds[0], NULL);
  g_autoptr(GSocket) receiver = g_socket_new_from_fd (fds[1], NULL);
  (void) receiver;

  for (guint i = 0; i < 4096; i++)
  {
    g_autoptr(GError) error = NULL;
    gssize written = g_socket_send_with_blocking (sender, filler, sizeof filler,
                                                  FALSE, NULL, &error);
    if (written < 0 &&
        g_error_matches (error, G_IO_ERROR, G_IO_ERROR_WOULD_BLOCK))
    {
      filled = TRUE;
      break;
    }
    g_assert_cmpint (written, >, 0);
  }
  g_assert_true (filled);

  gint64 start = g_get_monotonic_time ();
  g_assert_false (nimfx_send_message (sender, 1, NIMFX_MESSAGE_COMMIT,
                                      g_strdup ("x"), 2, g_free));
  g_assert_cmpint (g_get_monotonic_time () - start, >=, 1500000);
  g_assert_true (g_socket_is_closed (sender));
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/memory/result-owns-reply", test_result_owns_reply);
  g_test_add_func ("/memory/replace-body", test_replace_body);
  g_test_add_func ("/memory/invalid-bodies", test_invalid_bodies);
  g_test_add_func ("/memory/valid-bodies", test_valid_bodies);
  g_test_add_func ("/memory/truncated-body", test_truncated_body);
  g_test_add_func ("/memory/cancelled-wait", test_cancelled_wait);
  g_test_add_func ("/memory/oversized-send", test_oversized_send);
  g_test_add_func ("/memory/unknown-header-rejected-without-body",
                   test_unknown_header_rejected_without_body);
  g_test_add_func ("/memory/fragmented-stream-receive",
                   test_fragmented_stream_receive);
  g_test_add_func ("/memory/nonblocking-large-transfer",
                   test_nonblocking_large_transfer);
  g_test_add_func ("/memory/partial-send-small-sndbuf",
                   test_partial_send_small_sndbuf);
  g_test_add_func ("/memory/interleaved-replies", test_interleaved_replies);
  g_test_add_func ("/memory/stalled-recv-timeout", test_stalled_recv_timeout);
  g_test_add_func ("/memory/stalled-send-timeout", test_stalled_send_timeout);
  return g_test_run ();
}
