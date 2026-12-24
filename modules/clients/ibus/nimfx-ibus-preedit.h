/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-ibus-preedit.h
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

#ifndef __NIMFX_IBUS_PREEDIT_H__
#define __NIMFX_IBUS_PREEDIT_H__

#include <ibus.h>
#include <nimfx.h>

static inline IBusText *
nimfx_ibus_build_preedit_text (const gchar       *text,
                               NimfxPreeditAttr **attrs,
                               gint               cursor,
                               guint             *cursor_out)
{
  const gchar *safe_text = text ? text : "";
  glong n_chars = g_utf8_strlen (safe_text, -1);
  IBusText *preedit = ibus_text_new_from_string (safe_text);

  /* A double underline marks the highlighted segment without fixed colors. */
  for (guint i = 0; attrs && attrs[i]; i++)
  {
    guint start = MIN (attrs[i]->start_index, (guint) n_chars);
    guint end   = MIN (attrs[i]->end_index, (guint) n_chars);

    if (end <= start)
      continue;

    ibus_text_append_attribute (preedit, IBUS_ATTR_TYPE_UNDERLINE,
                                attrs[i]->type == NIMFX_PREEDIT_ATTR_HIGHLIGHT
                                  ? IBUS_ATTR_UNDERLINE_DOUBLE
                                  : IBUS_ATTR_UNDERLINE_SINGLE,
                                start, (gint) MIN (end, (guint) G_MAXINT));
  }

  if (cursor_out)
    *cursor_out = (guint) CLAMP (cursor, 0, n_chars);

  return preedit;
}

static inline void
nimfx_ibus_clear_im (NimfxIM **im, gpointer owner)
{
  if (im && *im)
  {
    g_signal_handlers_disconnect_by_data (*im, owner);
    g_clear_object (im);
  }
}

#endif /* __NIMFX_IBUS_PREEDIT_H__ */
