#include "nimfx-nim-ic.h"
#include "nimfx-connection.h"
#include "nimfx-message-private.h"
#include <string.h>
#include <sys/socket.h>

void nimfx_nim_ic_emit_commit (NimfxServiceIC *ic, const gchar *text);
void nimfx_nim_ic_emit_preedit_changed (NimfxServiceIC *ic,
                                        const gchar *preedit_string,
                                        NimfxPreeditAttr **attrs,
                                        gint cursor_pos);

typedef struct
{
  GSocket *socket;
  GThread *thread;
  GMutex   lock;
  GString *committed;
  guint    commit_chunks;
  gboolean got_preedit;
  gsize    preedit_size;
  gchar   *preedit_text;
  GArray  *preedit_attrs;
  gint     preedit_cursor;
  gboolean send_out_of_order;
} FakeClient;

static gboolean
on_connection_incoming (GSocket *socket,
                        GIOCondition condition,
                        gpointer user_data)
{
  NimfxConnection *connection = user_data;
  NimfxMessage *message = NULL;

  if (!(condition & (G_IO_HUP | G_IO_ERR)))
    message = nimfx_recv_message (socket);

  if (message == NULL)
  {
    connection->result->cancelled = TRUE;
    g_clear_pointer (&connection->result->reply, nimfx_message_unref);
    connection->result->is_dispatched = TRUE;
    return G_SOURCE_REMOVE;
  }

  nimfx_result_push_reply (connection->result, message);
  nimfx_message_unref (message);
  return G_SOURCE_CONTINUE;
}

static gpointer
run_fake_client (gpointer data)
{
  FakeClient *client = data;
  NimfxMessage *message;

  while ((message = nimfx_recv_message (client->socket)) != NULL)
  {
    if (message->header.type == NIMFX_MESSAGE_COMMIT)
    {
      g_assert_cmpuint (message->header.data_len, <=, G_MAXUINT16 - 1);
      g_assert_true (g_utf8_validate (message->data,
                                      message->header.data_len - 1, NULL));
      g_mutex_lock (&client->lock);
      g_string_append (client->committed, message->data);
      client->commit_chunks++;
      g_mutex_unlock (&client->lock);

      if (client->send_out_of_order)
      {
        g_assert_true (nimfx_send_message (client->socket, 99,
                                           NIMFX_MESSAGE_COMMIT_REPLY,
                                           NULL, 0, NULL));
        client->send_out_of_order = FALSE;
      }
      g_assert_true (nimfx_send_message (client->socket, message->header.icid,
                                         NIMFX_MESSAGE_COMMIT_REPLY,
                                         NULL, 0, NULL));
    }
    else if (message->header.type == NIMFX_MESSAGE_PREEDIT_CHANGED)
    {
      gsize text_len = strlen (message->data);
      gsize attrs_bytes = message->header.data_len - text_len - 1 - sizeof (gint);
      gsize n_attrs = attrs_bytes / sizeof (NimfxPreeditAttr);
      gint cursor = 0;

      g_assert_cmpuint (message->header.data_len, <=, G_MAXUINT16);
      g_assert_true (g_utf8_validate (message->data, (gssize) text_len, NULL));
      memcpy (&cursor, message->data + message->header.data_len - sizeof cursor,
              sizeof cursor);

      g_mutex_lock (&client->lock);
      client->got_preedit = TRUE;
      client->preedit_size = message->header.data_len;
      g_free (client->preedit_text);
      client->preedit_text = g_strdup (message->data);
      g_array_set_size (client->preedit_attrs, 0);
      if (n_attrs > 0)
        g_array_append_vals (client->preedit_attrs,
                             message->data + text_len + 1, (guint) n_attrs);
      client->preedit_cursor = cursor;
      g_mutex_unlock (&client->lock);

      g_assert_true (nimfx_send_message (client->socket, message->header.icid,
                                         NIMFX_MESSAGE_PREEDIT_CHANGED_REPLY,
                                         NULL, 0, NULL));
    }
    nimfx_message_unref (message);
  }

  return NULL;
}

typedef struct
{
  NimfxConnection *connection;
  NimfxNimIC      *nic;
  GSocket         *peer;
  FakeClient      *client;
} TestHarness;

static TestHarness *
harness_new (gboolean send_out_of_order)
{
  TestHarness *h = g_new0 (TestHarness, 1);
  gint fds[2];

  g_assert_cmpint (socketpair (AF_UNIX, SOCK_STREAM, 0, fds), ==, 0);
  h->connection = nimfx_connection_new ();
  h->connection->socket = g_socket_new_from_fd (fds[0], NULL);
  h->connection->source = g_socket_create_source (h->connection->socket, G_IO_IN, NULL);
  g_source_set_can_recurse (h->connection->source, TRUE);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wcast-function-type"
  g_source_set_callback (h->connection->source,
                         (GSourceFunc) on_connection_incoming,
                         h->connection, NULL);
#pragma GCC diagnostic pop
  g_source_attach (h->connection->source, NULL);

  h->nic = NIMFX_NIM_IC (g_type_create_instance (NIMFX_TYPE_NIM_IC));
  g_set_weak_pointer (&h->nic->connection, h->connection);
  h->nic->icid = 7;

  h->peer = g_socket_new_from_fd (fds[1], NULL);
  h->client = g_new0 (FakeClient, 1);
  h->client->socket = h->peer;
  h->client->send_out_of_order = send_out_of_order;
  g_mutex_init (&h->client->lock);
  h->client->committed = g_string_new (NULL);
  h->client->preedit_attrs = g_array_new (FALSE, FALSE, sizeof (NimfxPreeditAttr));
  h->client->thread = g_thread_new ("fake-client", run_fake_client, h->client);

  return h;
}

static void
harness_free (TestHarness *h)
{
  g_socket_close (h->connection->socket, NULL);
  g_thread_join (h->client->thread);

  g_object_unref (h->nic);
  g_object_unref (h->connection->socket);
  g_object_unref (h->connection);
  g_object_unref (h->peer);
  g_string_free (h->client->committed, TRUE);
  g_free (h->client->preedit_text);
  g_array_unref (h->client->preedit_attrs);
  g_mutex_clear (&h->client->lock);
  g_free (h->client);
  g_free (h);
}

static void
test_commit_chunks_utf8_over_64k (void)
{
  TestHarness *h = harness_new (TRUE);
  g_autoptr(GString) text = g_string_new (NULL);

  while (text->len < 100000)
    g_string_append (text, "가나다라");

  nimfx_nim_ic_emit_commit (NIMFX_SERVICE_IC (h->nic), text->str);

  g_mutex_lock (&h->client->lock);
  g_assert_cmpuint (h->client->commit_chunks, >=, 2);
  g_assert_cmpstr (h->client->committed->str, ==, text->str);
  g_mutex_unlock (&h->client->lock);
  g_assert_false (g_socket_is_closed (h->connection->socket));

  harness_free (h);
}

static void
test_commit_chunks_boundary_65534 (void)
{
  TestHarness *h = harness_new (FALSE);
  g_autofree gchar *text = g_malloc (65535);
  memset (text, 'a', 65534);
  text[65534] = '\0';

  nimfx_nim_ic_emit_commit (NIMFX_SERVICE_IC (h->nic), text);

  g_mutex_lock (&h->client->lock);
  g_assert_cmpuint (h->client->commit_chunks, ==, 2);
  g_assert_cmpstr (h->client->committed->str, ==, text);
  g_mutex_unlock (&h->client->lock);
  g_assert_false (g_socket_is_closed (h->connection->socket));

  harness_free (h);
}

static void
test_preedit_truncates_and_clamps_attrs (void)
{
  TestHarness *h = harness_new (FALSE);
  g_autoptr(GString) text = g_string_new (NULL);

  while (text->len < 70000)
    g_string_append (text, "한글");

  NimfxPreeditAttr a0 = { NIMFX_PREEDIT_ATTR_UNDERLINE, 0, 10 };
  NimfxPreeditAttr a1 = { NIMFX_PREEDIT_ATTR_HIGHLIGHT, 5, 99999 };
  NimfxPreeditAttr a2 = { NIMFX_PREEDIT_ATTR_UNDERLINE, 50000, 60000 };
  NimfxPreeditAttr a3 = { NIMFX_PREEDIT_ATTR_UNDERLINE, 1, 4 };
  NimfxPreeditAttr *attrs[] = { &a0, &a1, &a2, &a3, NULL };

  nimfx_nim_ic_emit_preedit_changed (NIMFX_SERVICE_IC (h->nic), text->str, attrs, 99999);

  g_mutex_lock (&h->client->lock);
  g_assert_true (h->client->got_preedit);
  g_assert_cmpuint (h->client->preedit_size, <=, G_MAXUINT16);
  gsize got_bytes = strlen (h->client->preedit_text);
  g_assert_cmpuint (got_bytes, <=, G_MAXUINT16 - 1 - sizeof (gint));
  g_assert_true (g_str_has_prefix (text->str, h->client->preedit_text));
  glong got_chars = g_utf8_strlen (h->client->preedit_text, (gssize) got_bytes);
  g_assert_cmpint (h->client->preedit_cursor, ==, got_chars);
  /* 65526 UTF-8 bytes leaves 4 packet bytes (< sizeof (NimfxPreeditAttr)). */
  g_assert_cmpuint (h->client->preedit_attrs->len, ==, 0);
  g_mutex_unlock (&h->client->lock);
  g_assert_false (g_socket_is_closed (h->connection->socket));

  harness_free (h);
}

static void
test_preedit_fits_text_caps_trailing_attrs (void)
{
  TestHarness *h = harness_new (FALSE);
  g_autofree gchar *text = g_malloc (65501);
  memset (text, 'z', 65500);
  text[65500] = '\0';

  NimfxPreeditAttr attrs_buf[10];
  NimfxPreeditAttr *attrs[11];
  for (gsize i = 0; i < 10; i++)
  {
    attrs_buf[i].type = NIMFX_PREEDIT_ATTR_UNDERLINE;
    attrs_buf[i].start_index = (guint) i;
    attrs_buf[i].end_index = (guint) (i + 1);
    attrs[i] = &attrs_buf[i];
  }
  attrs[10] = NULL;

  nimfx_nim_ic_emit_preedit_changed (NIMFX_SERVICE_IC (h->nic), text, attrs, 42);

  g_mutex_lock (&h->client->lock);
  g_assert_true (h->client->got_preedit);
  g_assert_cmpuint (h->client->preedit_size, <=, G_MAXUINT16);
  g_assert_cmpstr (h->client->preedit_text, ==, text);
  g_assert_cmpint (h->client->preedit_cursor, ==, 42);
  gsize expected = (G_MAXUINT16 - (65500 + 1 + sizeof (gint))) / sizeof (NimfxPreeditAttr);
  g_assert_cmpuint (h->client->preedit_attrs->len, ==, expected);
  for (gsize i = 0; i < expected; i++)
  {
    NimfxPreeditAttr got = g_array_index (h->client->preedit_attrs, NimfxPreeditAttr, i);
    g_assert_cmpuint (got.start_index, ==, (guint) i);
    g_assert_cmpuint (got.end_index, ==, (guint) (i + 1));
  }
  g_mutex_unlock (&h->client->lock);
  g_assert_false (g_socket_is_closed (h->connection->socket));

  harness_free (h);
}

static void
test_preedit_caps_excess_attrs_and_null_attrs (void)
{
  TestHarness *h = harness_new (FALSE);
  NimfxPreeditAttr sample = { NIMFX_PREEDIT_ATTR_UNDERLINE, 0, 1 };
  const gsize count = 6000;
  g_autofree NimfxPreeditAttr **attrs = g_new0 (NimfxPreeditAttr *, count + 1);

  for (gsize i = 0; i < count; i++)
    attrs[i] = &sample;

  nimfx_nim_ic_emit_preedit_changed (NIMFX_SERVICE_IC (h->nic), "a", attrs, 1);

  g_mutex_lock (&h->client->lock);
  g_assert_true (h->client->got_preedit);
  g_assert_cmpuint (h->client->preedit_size, <=, G_MAXUINT16);
  gsize expected_max = (G_MAXUINT16 - (2 + sizeof (gint))) / sizeof (NimfxPreeditAttr);
  g_assert_cmpuint (h->client->preedit_attrs->len, ==, expected_max);
  g_mutex_unlock (&h->client->lock);

  nimfx_nim_ic_emit_preedit_changed (NIMFX_SERVICE_IC (h->nic), "b", NULL, 0);

  g_mutex_lock (&h->client->lock);
  g_assert_cmpstr (h->client->preedit_text, ==, "b");
  g_assert_cmpuint (h->client->preedit_attrs->len, ==, 0);
  g_mutex_unlock (&h->client->lock);
  g_assert_false (g_socket_is_closed (h->connection->socket));

  harness_free (h);
}

static void
test_null_commit_guard (void)
{
  if (g_test_subprocess ())
  {
    NimfxNimIC *nic = NIMFX_NIM_IC (g_type_create_instance (NIMFX_TYPE_NIM_IC));
    nimfx_nim_ic_emit_commit (NIMFX_SERVICE_IC (nic), NULL);
    g_object_unref (nic);
    return;
  }

  g_test_trap_subprocess (NULL, 0, 0);
  g_test_trap_assert_failed ();
  g_test_trap_assert_stderr ("*text != NULL*");
}

static void
test_null_preedit_guard (void)
{
  if (g_test_subprocess ())
  {
    NimfxNimIC *nic = NIMFX_NIM_IC (g_type_create_instance (NIMFX_TYPE_NIM_IC));
    nimfx_nim_ic_emit_preedit_changed (NIMFX_SERVICE_IC (nic), NULL, NULL, 0);
    g_object_unref (nic);
    return;
  }

  g_test_trap_subprocess (NULL, 0, 0);
  g_test_trap_assert_failed ();
  g_test_trap_assert_stderr ("*preedit_string != NULL*");
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/nim-ic/commit-chunks-utf8-over-64k",
                   test_commit_chunks_utf8_over_64k);
  g_test_add_func ("/nim-ic/commit-chunks-boundary-65534",
                   test_commit_chunks_boundary_65534);
  g_test_add_func ("/nim-ic/preedit-truncates-and-clamps-attrs",
                   test_preedit_truncates_and_clamps_attrs);
  g_test_add_func ("/nim-ic/preedit-fits-text-caps-trailing-attrs",
                   test_preedit_fits_text_caps_trailing_attrs);
  g_test_add_func ("/nim-ic/preedit-caps-excess-attrs-and-null-attrs",
                   test_preedit_caps_excess_attrs_and_null_attrs);
  g_test_add_func ("/nim-ic/null-commit-guard", test_null_commit_guard);
  g_test_add_func ("/nim-ic/null-preedit-guard", test_null_preedit_guard);
  return g_test_run ();
}
