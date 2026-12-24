/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-mozc-sexp.c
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

#include "nimfx-profile-private.h"
#include "nimfx-mozc-sexp.h"
#include <string.h>

/* Replies nest about ten levels deep. This bound stops runaway recursion. */
#define NIMFX_MOZC_SEXP_MAX_DEPTH 64

struct _NimfxMozcSexp
{
  gchar     *text;  /* atom or string value, NULL for a list */
  GPtrArray *items; /* list items, NULL for an atom or string */
};

static NimfxMozcSexp *parse_value (const gchar **cursor, guint depth);

static void
skip_spaces (const gchar **cursor)
{
  while (g_ascii_isspace (**cursor))
    (*cursor)++;
}

static gboolean
is_atom_end (gchar c)
{
  return c == '\0' || c == '(' || c == ')' || c == '"' || g_ascii_isspace (c);
}

static NimfxMozcSexp *
sexp_new_list (void)
{
  NimfxMozcSexp *sexp = g_new0 (NimfxMozcSexp, 1);

  sexp->items = g_ptr_array_new_with_free_func
                  ((GDestroyNotify) nimfx_mozc_sexp_free);

  return sexp;
}

static NimfxMozcSexp *
sexp_new_text (gchar *text)
{
  NimfxMozcSexp *sexp = g_new0 (NimfxMozcSexp, 1);

  sexp->text = text;

  return sexp;
}

static NimfxMozcSexp *
parse_string (const gchar **cursor)
{
  GString     *value = g_string_new (NULL);
  const gchar *p     = *cursor + 1;

  for (; *p != '\0' && *p != '"'; p++)
  {
    if (*p == '\\' && p[1] != '\0')
      p++;

    g_string_append_c (value, *p);
  }

  if (*p != '"')
  {
    g_string_free (value, TRUE);
    return NULL;
  }

  *cursor = p + 1;

  return sexp_new_text (g_string_free (value, FALSE));
}

static NimfxMozcSexp *
parse_atom (const gchar **cursor)
{
  const gchar *start = *cursor;

  while (!is_atom_end (**cursor))
    (*cursor)++;

  if (*cursor == start)
    return NULL;

  return sexp_new_text (g_strndup (start, *cursor - start));
}

static gboolean
is_dot (const gchar *cursor)
{
  return cursor[0] == '.' && is_atom_end (cursor[1]);
}

/* Appends the value after a dot. A list value is spliced into the parent. */
static gboolean
parse_dotted_tail (const gchar **cursor, NimfxMozcSexp *list, guint depth)
{
  NimfxMozcSexp *tail;

  (*cursor)++;
  tail = parse_value (cursor, depth);

  if (tail == NULL)
    return FALSE;

  if (tail->items == NULL)
  {
    g_ptr_array_add (list->items, tail);
    return TRUE;
  }

  while (tail->items->len > 0)
    g_ptr_array_add (list->items, g_ptr_array_steal_index (tail->items, 0));

  nimfx_mozc_sexp_free (tail);

  return TRUE;
}

static NimfxMozcSexp *
parse_list (const gchar **cursor, guint depth)
{
  NimfxMozcSexp *list = sexp_new_list ();

  (*cursor)++;

  while (TRUE)
  {
    skip_spaces (cursor);

    if (**cursor == ')')
    {
      (*cursor)++;
      return list;
    }

    if (is_dot (*cursor))
    {
      if (!parse_dotted_tail (cursor, list, depth))
        break;

      skip_spaces (cursor);

      if (**cursor != ')')
        break;

      continue;
    }

    NimfxMozcSexp *item = parse_value (cursor, depth);

    if (item == NULL)
      break;

    g_ptr_array_add (list->items, item);
  }

  nimfx_mozc_sexp_free (list);

  return NULL;
}

static NimfxMozcSexp *
parse_value (const gchar **cursor, guint depth)
{
  if (depth >= NIMFX_MOZC_SEXP_MAX_DEPTH)
    return NULL;

  skip_spaces (cursor);

  switch (**cursor)
  {
    case '(':
      return parse_list (cursor, depth + 1);
    case '"':
      return parse_string (cursor);
    default:
      return parse_atom (cursor);
  }
}

/**
 * nimfx_mozc_sexp_parse:
 * @text: one reply line
 *
 * Returns: (nullable): the parsed value, or %NULL when @text is malformed
 */
NimfxMozcSexp *
nimfx_mozc_sexp_parse (const gchar *text)
{
  NIMFX_PROFILE_SCOPE (NIMFX_PROFILE_MOZC_PARSE, 0);
  const gchar   *cursor = text;
  NimfxMozcSexp *sexp   = parse_value (&cursor, 0);

  if (sexp == NULL)
    return NULL;

  skip_spaces (&cursor);

  if (*cursor != '\0')
  {
    nimfx_mozc_sexp_free (sexp);
    return NULL;
  }

  return sexp;
}

void
nimfx_mozc_sexp_free (NimfxMozcSexp *sexp)
{
  if (sexp == NULL)
    return;

  if (sexp->items)
    g_ptr_array_unref (sexp->items);

  g_free (sexp->text);
  g_free (sexp);
}

guint
nimfx_mozc_sexp_length (const NimfxMozcSexp *sexp)
{
  return sexp && sexp->items ? sexp->items->len : 0;
}

const NimfxMozcSexp *
nimfx_mozc_sexp_item (const NimfxMozcSexp *sexp, guint index)
{
  if (index >= nimfx_mozc_sexp_length (sexp))
    return NULL;

  return g_ptr_array_index (sexp->items, index);
}

/**
 * nimfx_mozc_sexp_lookup:
 * @sexp: (nullable): an alist, or an alist entry holding a nested alist
 * @key: the entry key
 *
 * Returns: (nullable): the first entry whose key is @key
 */
const NimfxMozcSexp *
nimfx_mozc_sexp_lookup (const NimfxMozcSexp *sexp, const gchar *key)
{
  guint n = nimfx_mozc_sexp_length (sexp);
  guint i;

  for (i = 0; i < n; i++)
  {
    const NimfxMozcSexp *entry = nimfx_mozc_sexp_item (sexp, i);
    const NimfxMozcSexp *head  = nimfx_mozc_sexp_item (entry, 0);

    if (head && head->text && strcmp (head->text, key) == 0)
      return entry;
  }

  return NULL;
}

/**
 * nimfx_mozc_sexp_get_text:
 * @sexp: (nullable): an alist
 * @key: the entry key
 *
 * Returns: (nullable): the atom or string stored under @key
 */
const gchar *
nimfx_mozc_sexp_get_text (const NimfxMozcSexp *sexp, const gchar *key)
{
  const NimfxMozcSexp *value;

  value = nimfx_mozc_sexp_item (nimfx_mozc_sexp_lookup (sexp, key), 1);

  return value ? value->text : NULL;
}

gint
nimfx_mozc_sexp_get_int (const NimfxMozcSexp *sexp,
                         const gchar         *key,
                         gint                 fallback)
{
  const gchar *text = nimfx_mozc_sexp_get_text (sexp, key);
  gchar       *end;
  gint64       value;

  if (text == NULL)
    return fallback;

  value = g_ascii_strtoll (text, &end, 10);

  return end != text && *end == '\0' ? (gint) value : fallback;
}
