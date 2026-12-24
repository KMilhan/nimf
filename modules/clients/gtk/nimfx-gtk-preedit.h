/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-gtk-preedit.h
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

#ifndef __NIMFX_GTK_PREEDIT_H__
#define __NIMFX_GTK_PREEDIT_H__

#include <pango/pango.h>
#include <nimfx.h>
#include <string.h>

/* Pango counts byte offsets, while NimfxPreeditAttr counts characters. */
static inline PangoAttrList *
nimfx_gtk_preedit_attrs_to_pango (const gchar       *preedit_str,
                                  NimfxPreeditAttr **nimfx_attrs)
{
  PangoAttrList *pango_attrs = pango_attr_list_new ();

  if (!preedit_str || !nimfx_attrs)
    return pango_attrs;

  glong n_chars = g_utf8_strlen (preedit_str, -1);

  for (gint i = 0; nimfx_attrs[i] != NULL; i++)
  {
    guint start_char = MIN (nimfx_attrs[i]->start_index, (guint) n_chars);
    guint end_char   = MIN (nimfx_attrs[i]->end_index, (guint) n_chars);

    if (end_char <= start_char)
      continue;

    guint start_byte = g_utf8_offset_to_pointer (preedit_str,
                                                 start_char) - preedit_str;
    guint end_byte   = g_utf8_offset_to_pointer (preedit_str,
                                                 end_char) - preedit_str;
    PangoAttribute *attr = NULL;

    switch (nimfx_attrs[i]->type)
    {
      case NIMFX_PREEDIT_ATTR_UNDERLINE:
        attr = pango_attr_underline_new (PANGO_UNDERLINE_SINGLE);
        break;
      case NIMFX_PREEDIT_ATTR_HIGHLIGHT:
        attr = pango_attr_background_new (0, 0xffff, 0);
        attr->start_index = start_byte;
        attr->end_index   = end_byte;
        pango_attr_list_insert (pango_attrs, attr);

        attr = pango_attr_foreground_new (0, 0, 0);
        break;
      default:
        break;
    }

    if (attr)
    {
      attr->start_index = start_byte;
      attr->end_index   = end_byte;
      pango_attr_list_insert (pango_attrs, attr);
    }
  }

  return pango_attrs;
}

static inline void
nimfx_gtk_get_preedit_string (NimfxIM        *im,
                              gchar         **str,
                              PangoAttrList **attrs,
                              gint           *cursor_pos)
{
  if (!im)
  {
    if (str)
      *str = g_strdup ("");
    if (attrs)
      *attrs = pango_attr_list_new ();
    if (cursor_pos)
      *cursor_pos = 0;
    return;
  }

  gchar *preedit_str = NULL;
  NimfxPreeditAttr **nimfx_attrs = NULL;

  if (cursor_pos)
    *cursor_pos = 0;

  nimfx_im_get_preedit_string (im, &preedit_str,
                               attrs ? &nimfx_attrs : NULL, cursor_pos);

  if (!preedit_str)
    preedit_str = g_strdup ("");

  if (attrs)
    *attrs = nimfx_gtk_preedit_attrs_to_pango (preedit_str, nimfx_attrs);

  if (cursor_pos)
  {
    glong n_chars = g_utf8_strlen (preedit_str, -1);
    *cursor_pos = CLAMP (*cursor_pos, 0, (gint) MIN (n_chars, G_MAXINT));
  }

  nimfx_preedit_attr_freev (nimfx_attrs);

  if (str)
    *str = preedit_str;
  else
    g_free (preedit_str);
}

/* GTK passes byte offsets for surrounding text, while Nimfx expects UTF-8
 * character offsets. */
static inline gint
nimfx_gtk_surrounding_cursor_to_chars (const gchar *text,
                                       gint         len,
                                       gint         cursor_index)
{
  if (!text)
    return 0;

  gsize byte_len = len < 0 ? strlen (text) : (gsize) len;
  gsize clamped_cursor = 0;

  if (cursor_index > 0)
    clamped_cursor = MIN ((gsize) cursor_index, byte_len);

  if (clamped_cursor == 0)
    return 0;

  /* Stop at the valid UTF-8 prefix so truncated or invalid bytes never push
   * g_utf8_strlen past clamped_cursor. */
  const gchar *end = NULL;
  g_utf8_validate (text, (gssize) MIN (clamped_cursor, (gsize) G_MAXSSIZE), &end);

  glong n_chars = g_utf8_strlen (text, end - text);
  return (gint) MIN (n_chars, (glong) G_MAXINT);
}

static inline gboolean
nimfx_gtk_normalize_surrounding (const gchar *text,
                                 gint         len,
                                 gint         cursor_index,
                                 gint        *out_len,
                                 gint        *out_cursor_chars)
{
  if (!text)
    return FALSE;

  gint safe_len = len < 0 ? -1 : len;
  gint cursor_chars = nimfx_gtk_surrounding_cursor_to_chars (text, safe_len,
                                                             cursor_index);
  if (out_len)
    *out_len = safe_len;
  if (out_cursor_chars)
    *out_cursor_chars = cursor_chars;

  return TRUE;
}

/* Tracks an unhandled key event between GTK4 capture and bubble phases so the
 * same event is not forwarded to Nimfx twice. Callers own ref/unref. */
typedef struct
{
  gpointer event;
} NimfxGtkEventDedup;

static inline gpointer
nimfx_gtk_event_dedup_replace (NimfxGtkEventDedup *dedup,
                               gpointer            new_event)
{
  gpointer prev = dedup->event;
  dedup->event = new_event;
  return prev;
}

static inline gpointer
nimfx_gtk_event_dedup_take_match (NimfxGtkEventDedup *dedup,
                                  gconstpointer       event)
{
  if (dedup->event != NULL && dedup->event == event)
  {
    gpointer prev = dedup->event;
    dedup->event = NULL;
    return prev;
  }

  return NULL;
}

#endif /* __NIMFX_GTK_PREEDIT_H__ */
