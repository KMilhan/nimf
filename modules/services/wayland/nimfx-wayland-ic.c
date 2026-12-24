/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*-  */
/*
 * nimfx-wayland-ic.c
 * This file is part of Nimfx.
 *
 * Copyright (C) 2017-2019 Hodong Kim <cogniti@gmail.com>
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

#include "nimfx-wayland-helpers.h"
#include "nimfx-wayland-ic.h"
#include "input-method-unstable-v1-client-protocol.h"
#include "input-method-unstable-v2-client-protocol.h"
#include "text-input-unstable-v1-client-protocol.h"

G_DEFINE_TYPE (NimfxWaylandIC, nimfx_wayland_ic, NIMFX_TYPE_SERVICE_IC);

NimfxWaylandIC *
nimfx_wayland_ic_new (NimfxWayland *wayland)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWaylandIC *wic;

  wic = g_object_new (NIMFX_TYPE_WAYLAND_IC, NULL);
  g_set_weak_pointer (&wic->wayland, wayland);

  return wic;
}

static gboolean
nimfx_wayland_ic_v2_ready (NimfxWayland *wayland)
{
  return wayland != NULL &&
         wayland->input_method_v2 != NULL &&
         wayland->v2_active &&
         !wayland->v2_suppress_send;
}

static void
nimfx_wayland_ic_queue_v2_preedit (NimfxWaylandIC *wic)
{
  NimfxWayland *wayland = wic->wayland;
  const gchar *preedit_string = wic->preedit_string;

  if (preedit_string == NULL || *preedit_string == '\0')
    return;

  glong n_chars = g_utf8_strlen (preedit_string, -1);
  gint  cursor_bytes = (gint) byte_offset_int (preedit_string, n_chars,
                                               wic->preedit_cursor);
  zwp_input_method_v2_set_preedit_string (wayland->input_method_v2,
                                          preedit_string,
                                          cursor_bytes,
                                          cursor_bytes);
}

void
nimfx_wayland_ic_emit_commit (NimfxServiceIC *ic,
                              const gchar    *text)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWayland *wayland = NIMFX_WAYLAND_IC (ic)->wayland;

  if (wayland == NULL)
    return;

  if (nimfx_wayland_ic_v2_ready (wayland))
  {
    if (text != NULL && *text != '\0')
      zwp_input_method_v2_commit_string (wayland->input_method_v2, text);
    zwp_input_method_v2_commit (wayland->input_method_v2, wayland->serial);
    g_clear_pointer (&wayland->surrounding_text, g_free);
    wayland->surrounding_cursor = 0;
    return;
  }

  if (wayland->context == NULL)
    return;

  zwp_input_method_context_v1_commit_string (wayland->context,
                                             wayland->serial,
                                             text);
  /* The commit changes the text; wait for the client's fresh copy. */
  g_clear_pointer (&wayland->surrounding_text, g_free);
  wayland->surrounding_cursor = 0;
}

void
nimfx_wayland_ic_emit_preedit_start (G_GNUC_UNUSED NimfxServiceIC *ic)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

static void
nimfx_wayland_ic_send_preedit (NimfxWaylandIC *wic)
{
  NimfxWayland *wayland = wic->wayland;
  const gchar *preedit_string = wic->preedit_string;
  NimfxPreeditAttr **attrs = wic->preedit_attrs;
  glong n_chars;

  if (wayland == NULL || preedit_string == NULL)
    return;

  if (nimfx_wayland_ic_v2_ready (wayland))
  {
    nimfx_wayland_ic_queue_v2_preedit (wic);
    zwp_input_method_v2_commit (wayland->input_method_v2, wayland->serial);
    return;
  }

  if (wayland->context == NULL)
    return;

  n_chars = g_utf8_strlen (preedit_string, -1);

  for (guint i = 0; attrs && attrs[i]; i++)
  {
    guint start = byte_offset_uint (preedit_string, n_chars, attrs[i]->start_index);
    guint end   = byte_offset_uint (preedit_string, n_chars, attrs[i]->end_index);

    if (end <= start)
      continue;

    zwp_input_method_context_v1_preedit_styling (wayland->context,
      start, end - start,
      attrs[i]->type == NIMFX_PREEDIT_ATTR_HIGHLIGHT
        ? ZWP_TEXT_INPUT_V1_PREEDIT_STYLE_HIGHLIGHT
        : ZWP_TEXT_INPUT_V1_PREEDIT_STYLE_UNDERLINE);
  }

  zwp_input_method_context_v1_preedit_cursor (wayland->context,
    byte_offset_int (preedit_string, n_chars, wic->preedit_cursor));
  zwp_input_method_context_v1_preedit_string (wayland->context,
               wayland->serial, preedit_string, preedit_string);
}

void
nimfx_wayland_ic_emit_preedit_changed (NimfxServiceIC    *ic,
                                       const gchar       *preedit_string,
                                       NimfxPreeditAttr **attrs,
                                       gint               cursor_pos)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWaylandIC *wic = NIMFX_WAYLAND_IC (ic);

  /* Track the engine state even without a context, so it stays current. */
  g_free (wic->preedit_string);
  nimfx_preedit_attr_freev (wic->preedit_attrs);
  wic->preedit_string = g_strdup (preedit_string);
  wic->preedit_attrs  = attrs ? nimfx_preedit_attrs_copy (attrs) : NULL;
  wic->preedit_cursor = cursor_pos;

  nimfx_wayland_ic_send_preedit (wic);
}

static gboolean
nimfx_wayland_ic_emit_retrieve_surrounding (NimfxServiceIC *ic)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWayland *wayland = NIMFX_WAYLAND_IC (ic)->wayland;
  const gchar *text;

  if (wayland == NULL || wayland->surrounding_text == NULL)
    return FALSE;

  text = wayland->surrounding_text;
  nimfx_service_ic_set_surrounding (ic, text, -1,
    g_utf8_pointer_to_offset (text, text + wayland->surrounding_cursor));

  return TRUE;
}

static gboolean
nimfx_wayland_ic_emit_delete_surrounding (NimfxServiceIC *ic,
                                          gint            offset,
                                          gint            n_chars)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWaylandIC *wic = NIMFX_WAYLAND_IC (ic);
  NimfxWayland   *wayland = wic->wayland;
  const gchar    *text, *cursor, *start, *end;
  glong           cursor_index, text_chars;

  if (wayland == NULL || wayland->surrounding_text == NULL || n_chars < 0)
    return FALSE;

  if (nimfx_wayland_ic_v2_ready (wayland))
  {
    uint32_t before_length = 0;
    uint32_t after_length = 0;

    if (!nimfx_wayland_v2_delete_lengths (wayland->surrounding_text,
                                          wayland->surrounding_cursor,
                                          offset, n_chars,
                                          &before_length, &after_length))
      return FALSE;

    zwp_input_method_v2_delete_surrounding_text (wayland->input_method_v2,
                                                 before_length,
                                                 after_length);
    nimfx_wayland_ic_queue_v2_preedit (wic);
    zwp_input_method_v2_commit (wayland->input_method_v2, wayland->serial);
    g_clear_pointer (&wayland->surrounding_text, g_free);
    wayland->surrounding_cursor = 0;
    return TRUE;
  }

  if (wayland->context == NULL)
    return FALSE;

  text         = wayland->surrounding_text;
  cursor       = text + wayland->surrounding_cursor;
  cursor_index = g_utf8_pointer_to_offset (text, cursor);
  text_chars   = g_utf8_strlen (text, -1);

  if (cursor_index + offset < 0 ||
      cursor_index + offset + n_chars > text_chars)
    return FALSE;

  start = g_utf8_offset_to_pointer (text, cursor_index + offset);
  end   = g_utf8_offset_to_pointer (start, n_chars);

  zwp_input_method_context_v1_delete_surrounding_text (wayland->context,
                                                       start - cursor,
                                                       end - start);
  /* The client applies the deletion with the next commit, which also drops
   * its preedit, so send the live preedit again. */
  nimfx_wayland_ic_emit_commit (ic, "");
  if (wic->preedit_string && *wic->preedit_string)
    nimfx_wayland_ic_send_preedit (wic);

  return TRUE;
}

static const gchar *
nimfx_wayland_ic_get_service_id (G_GNUC_UNUSED NimfxServiceIC *ic)
{
  return NIMFX_WAYLAND_ID;
}

void
nimfx_wayland_ic_emit_preedit_end (G_GNUC_UNUSED NimfxServiceIC *ic)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

static void
nimfx_wayland_ic_init (G_GNUC_UNUSED NimfxWaylandIC *wic)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

static void
nimfx_wayland_ic_finalize (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWaylandIC *wic = NIMFX_WAYLAND_IC (object);

  g_clear_weak_pointer (&wic->wayland);
  g_free (wic->preedit_string);
  nimfx_preedit_attr_freev (wic->preedit_attrs);
  G_OBJECT_CLASS (nimfx_wayland_ic_parent_class)->finalize (object);
}

static void
nimfx_wayland_ic_class_init (NimfxWaylandICClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GObjectClass        *object_class     = G_OBJECT_CLASS (class);
  NimfxServiceICClass *service_im_class = NIMFX_SERVICE_IC_CLASS (class);

  object_class->finalize = nimfx_wayland_ic_finalize;

  service_im_class->emit_commit          = nimfx_wayland_ic_emit_commit;
  service_im_class->emit_preedit_start   = nimfx_wayland_ic_emit_preedit_start;
  service_im_class->emit_preedit_changed = nimfx_wayland_ic_emit_preedit_changed;
  service_im_class->emit_preedit_end     = nimfx_wayland_ic_emit_preedit_end;
  service_im_class->emit_retrieve_surrounding =
    nimfx_wayland_ic_emit_retrieve_surrounding;
  service_im_class->emit_delete_surrounding =
    nimfx_wayland_ic_emit_delete_surrounding;
  service_im_class->get_service_id = nimfx_wayland_ic_get_service_id;
}
