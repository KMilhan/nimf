/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * test-gtk-preedit.c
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

#include "nimfx-gtk-preedit.h"
#include "nimfx-message-private.h"
#include <gio/gunixsocketaddress.h>
#include <glib/gstdio.h>
#include <string.h>

typedef struct
{
  PangoAttrType type;
  guint         start_index;
  guint         end_index;
  gint          int_value;
  guint16       red;
  guint16       green;
  guint16       blue;
} ExpectedAttr;

static GArray *
collect_attrs (PangoAttrList *list)
{
  GArray *out = g_array_new (FALSE, FALSE, sizeof (ExpectedAttr));
  PangoAttrIterator *iter = pango_attr_list_get_iterator (list);

  do
  {
    GSList *attrs = pango_attr_iterator_get_attrs (iter);
    for (GSList *l = attrs; l != NULL; l = l->next)
    {
      PangoAttribute *attr = l->data;
      ExpectedAttr item = {
        .type = attr->klass->type,
        .start_index = attr->start_index,
        .end_index = attr->end_index
      };
      if (attr->klass->type == PANGO_ATTR_UNDERLINE)
        item.int_value = ((PangoAttrInt *) attr)->value;
      else if (attr->klass->type == PANGO_ATTR_BACKGROUND ||
               attr->klass->type == PANGO_ATTR_FOREGROUND)
      {
        PangoColor *c = &((PangoAttrColor *) attr)->color;
        item.red = c->red;
        item.green = c->green;
        item.blue = c->blue;
      }
      gboolean seen = FALSE;
      for (guint i = 0; i < out->len; i++)
      {
        ExpectedAttr *prev = &g_array_index (out, ExpectedAttr, i);
        if (prev->type == item.type &&
            prev->start_index == item.start_index &&
            prev->end_index == item.end_index &&
            prev->int_value == item.int_value &&
            prev->red == item.red &&
            prev->green == item.green &&
            prev->blue == item.blue)
        {
          seen = TRUE;
          break;
        }
      }
      if (!seen)
        g_array_append_val (out, item);
      pango_attribute_destroy (attr);
    }
    g_slist_free (attrs);
  } while (pango_attr_iterator_next (iter));

  pango_attr_iterator_destroy (iter);
  return out;
}

static gboolean
has_underline (GArray *attrs, guint start, guint end, PangoUnderline style)
{
  for (guint i = 0; i < attrs->len; i++)
  {
    ExpectedAttr *a = &g_array_index (attrs, ExpectedAttr, i);
    if (a->type == PANGO_ATTR_UNDERLINE &&
        a->start_index == start && a->end_index == end &&
        a->int_value == (gint) style)
      return TRUE;
  }
  return FALSE;
}

static gboolean
has_color (GArray *attrs, PangoAttrType type, guint start, guint end,
           guint16 red, guint16 green, guint16 blue)
{
  for (guint i = 0; i < attrs->len; i++)
  {
    ExpectedAttr *a = &g_array_index (attrs, ExpectedAttr, i);
    if (a->type == type &&
        a->start_index == start && a->end_index == end &&
        a->red == red && a->green == green && a->blue == blue)
      return TRUE;
  }
  return FALSE;
}

static void
test_attrs_multibyte_utf8 (void)
{
  /* Single 3-byte Hangul syllable: 1 char -> 3 bytes. */
  NimfxPreeditAttr a0 = { NIMFX_PREEDIT_ATTR_UNDERLINE, 0, 1 };
  NimfxPreeditAttr *hangul_attrs[] = { &a0, NULL };
  PangoAttrList *list = nimfx_gtk_preedit_attrs_to_pango ("한", hangul_attrs);
  g_autoptr(GArray) got = collect_attrs (list);
  g_assert_cmpuint (got->len, ==, 1);
  g_assert_true (has_underline (got, 0, 3, PANGO_UNDERLINE_SINGLE));
  pango_attr_list_unref (list);

  /* Multi-segment Japanese: underline [0,3] -> [0,9], highlight [1,2] -> [3,6]. */
  NimfxPreeditAttr j0 = { NIMFX_PREEDIT_ATTR_UNDERLINE, 0, 3 };
  NimfxPreeditAttr j1 = { NIMFX_PREEDIT_ATTR_HIGHLIGHT, 1, 2 };
  NimfxPreeditAttr *ja_attrs[] = { &j0, &j1, NULL };
  list = nimfx_gtk_preedit_attrs_to_pango ("日本語", ja_attrs);
  g_autoptr(GArray) got_ja = collect_attrs (list);
  g_assert_cmpuint (got_ja->len, ==, 3);
  g_assert_true (has_underline (got_ja, 0, 9, PANGO_UNDERLINE_SINGLE));
  g_assert_true (has_color (got_ja, PANGO_ATTR_BACKGROUND, 3, 6, 0, 0xffff, 0));
  g_assert_true (has_color (got_ja, PANGO_ATTR_FOREGROUND, 3, 6, 0, 0, 0));
  pango_attr_list_unref (list);

  /* Mixed 1-byte, 3-byte, and 4-byte UTF-8: "a한😀b", chars [1,3) -> bytes [1,8). */
  NimfxPreeditAttr m0 = { NIMFX_PREEDIT_ATTR_UNDERLINE, 1, 3 };
  NimfxPreeditAttr *mixed_attrs[] = { &m0, NULL };
  list = nimfx_gtk_preedit_attrs_to_pango ("a한😀b", mixed_attrs);
  g_autoptr(GArray) got_mixed = collect_attrs (list);
  g_assert_cmpuint (got_mixed->len, ==, 1);
  g_assert_true (has_underline (got_mixed, 1, 8, PANGO_UNDERLINE_SINGLE));
  pango_attr_list_unref (list);
}

static void
test_attrs_clamping_and_filtering (void)
{
  NimfxPreeditAttr oversized = { NIMFX_PREEDIT_ATTR_UNDERLINE, 0, 99 };
  NimfxPreeditAttr huge      = { NIMFX_PREEDIT_ATTR_HIGHLIGHT, 1, G_MAXUINT };
  NimfxPreeditAttr empty     = { NIMFX_PREEDIT_ATTR_UNDERLINE, 0, 0 };
  NimfxPreeditAttr inverted  = { NIMFX_PREEDIT_ATTR_UNDERLINE, 2, 1 };
  NimfxPreeditAttr past_end  = { NIMFX_PREEDIT_ATTR_UNDERLINE, 10, 20 };
  NimfxPreeditAttr unknown   = { (NimfxPreeditAttrType) 99, 0, 2 };
  NimfxPreeditAttr *attrs[]  = {
    &oversized, &huge, &empty, &inverted, &past_end, &unknown, NULL
  };

  PangoAttrList *list = nimfx_gtk_preedit_attrs_to_pango ("한글", attrs);
  g_autoptr(GArray) got = collect_attrs (list);
  g_assert_cmpuint (got->len, ==, 3);
  g_assert_true (has_underline (got, 0, 6, PANGO_UNDERLINE_SINGLE));
  g_assert_true (has_color (got, PANGO_ATTR_BACKGROUND, 3, 6, 0, 0xffff, 0));
  g_assert_true (has_color (got, PANGO_ATTR_FOREGROUND, 3, 6, 0, 0, 0));
  pango_attr_list_unref (list);

  /* Empty text and NULL inputs produce an empty list without crashing. */
  list = nimfx_gtk_preedit_attrs_to_pango ("", attrs);
  g_autoptr(GArray) got_empty = collect_attrs (list);
  g_assert_cmpuint (got_empty->len, ==, 0);
  pango_attr_list_unref (list);

  list = nimfx_gtk_preedit_attrs_to_pango (NULL, attrs);
  g_autoptr(GArray) got_null_str = collect_attrs (list);
  g_assert_cmpuint (got_null_str->len, ==, 0);
  pango_attr_list_unref (list);

  list = nimfx_gtk_preedit_attrs_to_pango ("한", NULL);
  g_autoptr(GArray) got_null_attrs = collect_attrs (list);
  g_assert_cmpuint (got_null_attrs->len, ==, 0);
  pango_attr_list_unref (list);
}

static void
test_surrounding_cursor_to_chars (void)
{
  gint out_len = -99;
  gint out_cursor = -99;

  /* NULL text returns 0 and normalize rejects it. */
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars (NULL, -1, 5), ==, 0);
  g_assert_false (nimfx_gtk_normalize_surrounding (NULL, -1, 5, &out_len, &out_cursor));

  /* Empty string with negative, zero, and past-end cursor indices. */
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars ("", -1, -1), ==, 0);
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars ("", -1, 0), ==, 0);
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars ("", 0, 5), ==, 0);

  /* Mixed 1-byte, 3-byte, and 4-byte UTF-8: "a한😀b" (9 bytes, 4 chars). */
  const gchar *mixed = "a한😀b";
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars (mixed, -1, -5), ==, 0);
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars (mixed, -1, 0), ==, 0);
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars (mixed, -1, 1), ==, 1);
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars (mixed, -1, 2), ==, 1);
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars (mixed, -1, 3), ==, 1);
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars (mixed, -1, 4), ==, 2);
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars (mixed, -1, 5), ==, 2);
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars (mixed, -1, 8), ==, 3);
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars (mixed, -1, 9), ==, 4);
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars (mixed, -1, 99), ==, 4);

  /* Explicit byte length clamps cursor_index and allows non-NUL buffers. */
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars (mixed, 4, 99), ==, 2);
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars (mixed, 4, 4), ==, 2);
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars (mixed, 4, 1), ==, 1);
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars (mixed, 4, -1), ==, 0);
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars (mixed, 0, 5), ==, 0);

  const gchar raw[] = { 'a', '\xed', '\x95', '\x9c', 'X' };
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars (raw, 4, 4), ==, 2);

  /* Negative lengths below -1 normalize to -1. */
  g_assert_true (nimfx_gtk_normalize_surrounding (mixed, -2, 8, &out_len, &out_cursor));
  g_assert_cmpint (out_len, ==, -1);
  g_assert_cmpint (out_cursor, ==, 3);

  /* Japanese 3-byte characters. */
  const gchar *ja = "日本語";
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars (ja, -1, 0), ==, 0);
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars (ja, -1, 3), ==, 1);
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars (ja, -1, 6), ==, 2);
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars (ja, -1, 9), ==, 3);
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars (ja, -1, 12), ==, 3);

  /* Invalid UTF-8 stops at the valid prefix length. */
  g_assert_cmpint (nimfx_gtk_surrounding_cursor_to_chars ("a\xff한", -1, 5), ==, 1);
}

static void
test_event_dedup (void)
{
  NimfxGtkEventDedup dedup = { NULL };
  gint ev1 = 1;
  gint ev2 = 2;

  g_assert_null (nimfx_gtk_event_dedup_take_match (&dedup, &ev1));
  g_assert_null (nimfx_gtk_event_dedup_replace (&dedup, &ev1));

  /* Mismatched event leaves the stored event intact. */
  g_assert_null (nimfx_gtk_event_dedup_take_match (&dedup, &ev2));
  g_assert_true (nimfx_gtk_event_dedup_take_match (&dedup, &ev1) == &ev1);

  /* Matching consumes the slot so a later duplicate call does not match. */
  g_assert_null (nimfx_gtk_event_dedup_take_match (&dedup, &ev1));

  /* Replacing returns the previous pointer so callers can unref it. */
  g_assert_null (nimfx_gtk_event_dedup_replace (&dedup, &ev1));
  g_assert_true (nimfx_gtk_event_dedup_replace (&dedup, &ev2) == &ev1);
  g_assert_true (nimfx_gtk_event_dedup_replace (&dedup, NULL) == &ev2);
  g_assert_null (nimfx_gtk_event_dedup_take_match (&dedup, &ev2));
}

static void
test_get_preedit_string_null_im (void)
{
  gchar *str = NULL;
  PangoAttrList *attrs = NULL;
  gint cursor_pos = -1;

  nimfx_gtk_get_preedit_string (NULL, &str, &attrs, &cursor_pos);
  g_assert_cmpstr (str, ==, "");
  g_assert_nonnull (attrs);
  g_assert_cmpint (cursor_pos, ==, 0);

  g_free (str);
  pango_attr_list_unref (attrs);
}

typedef struct
{
  GSocket       *listener;
  GThread       *thread;
  const gchar   *preedit_text;
  NimfxPreeditAttr attrs[4];
  guint          n_attrs;
  gint           cursor_pos;
} FakePreeditServer;

static gchar *socket_path;

static gpointer
serve_preedit (gpointer data)
{
  FakePreeditServer *server = data;
  GSocket *conn = g_socket_accept (server->listener, NULL, NULL);
  g_assert_nonnull (conn);

  NimfxMessage *message;
  while ((message = nimfx_recv_message (conn)))
  {
    guint16 icid = message->header.icid;
    NimfxMessageType type = message->header.type;
    nimfx_message_unref (message);

    if (type == NIMFX_MESSAGE_FOCUS_IN)
    {
      gsize text_len = strlen (server->preedit_text);
      gsize payload_len = text_len + 1 +
                          server->n_attrs * sizeof (NimfxPreeditAttr) +
                          sizeof (gint);
      g_autofree gchar *payload = g_malloc0 (payload_len);
      memcpy (payload, server->preedit_text, text_len + 1);
      if (server->n_attrs > 0)
        memcpy (payload + text_len + 1, server->attrs,
                server->n_attrs * sizeof (NimfxPreeditAttr));
      memcpy (payload + payload_len - sizeof (gint),
              &server->cursor_pos, sizeof (gint));

      g_assert_true (nimfx_send_message (conn, icid,
                                         NIMFX_MESSAGE_PREEDIT_CHANGED,
                                         payload, payload_len, NULL));
      NimfxMessage *reply = nimfx_recv_message (conn);
      g_assert_nonnull (reply);
      g_assert_cmpint (reply->header.type, ==,
                       NIMFX_MESSAGE_PREEDIT_CHANGED_REPLY);
      nimfx_message_unref (reply);
    }

    g_assert_true (nimfx_send_message (conn, icid, type + 1, NULL, 0, NULL));
  }

  g_object_unref (conn);
  return NULL;
}

static FakePreeditServer *
start_preedit_server (const gchar *text, const NimfxPreeditAttr *attrs,
                      guint n_attrs, gint cursor_pos)
{
  FakePreeditServer *server = g_new0 (FakePreeditServer, 1);
  server->preedit_text = text;
  server->n_attrs = n_attrs;
  if (n_attrs > 0)
    memcpy (server->attrs, attrs, n_attrs * sizeof (NimfxPreeditAttr));
  server->cursor_pos = cursor_pos;

  g_autoptr(GSocketAddress) address =
    g_unix_socket_address_new_with_type (socket_path, -1,
                                         G_UNIX_SOCKET_ADDRESS_PATH);
  server->listener = g_socket_new (G_SOCKET_FAMILY_UNIX, G_SOCKET_TYPE_STREAM,
                                   G_SOCKET_PROTOCOL_DEFAULT, NULL);
  g_assert_true (g_socket_bind (server->listener, address, FALSE, NULL));
  g_assert_true (g_socket_listen (server->listener, NULL));
  server->thread = g_thread_new ("fake-gtk-preedit", serve_preedit, server);
  return server;
}

static void
stop_preedit_server (FakePreeditServer *server)
{
  g_thread_join (server->thread);
  g_object_unref (server->listener);
  g_assert_cmpint (g_unlink (socket_path), ==, 0);
  g_free (server);
}

static void
test_get_preedit_string_with_im (void)
{
  const NimfxPreeditAttr attrs[] = {
    { NIMFX_PREEDIT_ATTR_UNDERLINE, 0, 2 },
    { NIMFX_PREEDIT_ATTR_HIGHLIGHT, 1, 99 },
    { NIMFX_PREEDIT_ATTR_UNDERLINE, 0, 0 },
    { NIMFX_PREEDIT_ATTR_UNDERLINE, 2, 1 },
  };
  FakePreeditServer *server = start_preedit_server ("한글", attrs, 4, 99);
  NimfxIM *im = nimfx_im_new ();

  nimfx_im_focus_in (im);

  gchar *str = NULL;
  PangoAttrList *pango_attrs = NULL;
  gint cursor_pos = -1;
  nimfx_gtk_get_preedit_string (im, &str, &pango_attrs, &cursor_pos);
  g_assert_cmpstr (str, ==, "한글");
  g_assert_cmpint (cursor_pos, ==, 2);

  g_autoptr(GArray) got = collect_attrs (pango_attrs);
  g_assert_cmpuint (got->len, ==, 3);
  g_assert_true (has_underline (got, 0, 6, PANGO_UNDERLINE_SINGLE));
  g_assert_true (has_color (got, PANGO_ATTR_BACKGROUND, 3, 6, 0, 0xffff, 0));
  g_assert_true (has_color (got, PANGO_ATTR_FOREGROUND, 3, 6, 0, 0, 0));
  g_free (str);
  pango_attr_list_unref (pango_attrs);

  /* Calling with str == NULL must still convert attrs and free preedit_str. */
  pango_attrs = NULL;
  cursor_pos = -1;
  nimfx_gtk_get_preedit_string (im, NULL, &pango_attrs, &cursor_pos);
  g_assert_cmpint (cursor_pos, ==, 2);
  g_autoptr(GArray) got_no_str = collect_attrs (pango_attrs);
  g_assert_cmpuint (got_no_str->len, ==, 3);
  pango_attr_list_unref (pango_attrs);

  /* Calling with attrs == NULL and cursor_pos == NULL. */
  str = NULL;
  nimfx_gtk_get_preedit_string (im, &str, NULL, NULL);
  g_assert_cmpstr (str, ==, "한글");
  g_free (str);

  g_object_unref (im);
  stop_preedit_server (server);

  /* Negative cursor position is clamped to 0. */
  server = start_preedit_server ("한", attrs, 1, -5);
  im = nimfx_im_new ();
  nimfx_im_focus_in (im);
  cursor_pos = 99;
  nimfx_gtk_get_preedit_string (im, NULL, NULL, &cursor_pos);
  g_assert_cmpint (cursor_pos, ==, 0);
  g_object_unref (im);
  stop_preedit_server (server);
}

int
main (int argc, char **argv)
{
  g_autofree gchar *runtime = g_dir_make_tmp ("nimfx-test-gtk-preedit-XXXXXX", NULL);
  g_assert_nonnull (runtime);
  g_setenv ("XDG_RUNTIME_DIR", runtime, TRUE);
  g_autofree gchar *directory = g_build_filename (runtime, "nimfx", NULL);
  g_assert_cmpint (g_mkdir (directory, 0700), ==, 0);
  socket_path = g_build_filename (directory, "socket", NULL);

  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/gtk/preedit/multibyte-utf8", test_attrs_multibyte_utf8);
  g_test_add_func ("/gtk/preedit/clamping-and-filtering", test_attrs_clamping_and_filtering);
  g_test_add_func ("/gtk/preedit/null-im", test_get_preedit_string_null_im);
  g_test_add_func ("/gtk/preedit/with-im", test_get_preedit_string_with_im);
  g_test_add_func ("/gtk/surrounding/cursor-to-chars", test_surrounding_cursor_to_chars);
  g_test_add_func ("/gtk/event-dedup", test_event_dedup);
  gint status = g_test_run ();

  g_rmdir (directory);
  g_rmdir (runtime);
  g_free (socket_path);
  return status;
}
