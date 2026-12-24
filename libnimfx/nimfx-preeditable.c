/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-preeditable.c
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

#include "nimfx-preeditable.h"

G_DEFINE_INTERFACE (NimfxPreeditable, nimfx_preeditable, G_TYPE_OBJECT)

static void
nimfx_preeditable_default_init (G_GNUC_UNUSED NimfxPreeditableInterface *iface)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

/**
 * nimfx_preeditable_show:
 * @preeditable: a #NimfxPreeditable
 *
 * Shows @preeditable
 */
void
nimfx_preeditable_show (NimfxPreeditable *preeditable)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_if_fail (NIMFX_IS_PREEDITABLE (preeditable));

  NimfxPreeditableInterface *iface = NIMFX_PREEDITABLE_GET_IFACE (preeditable);

  if (iface->show)
    iface->show (preeditable);
}

/**
 * nimfx_preeditable_hide:
 * @preeditable: a #NimfxPreeditable
 *
 * Hides the @preeditable
 */
void
nimfx_preeditable_hide (NimfxPreeditable *preeditable)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_if_fail (NIMFX_IS_PREEDITABLE (preeditable));

  NimfxPreeditableInterface *iface = NIMFX_PREEDITABLE_GET_IFACE (preeditable);

  if (iface->hide)
    iface->hide (preeditable);
}

/**
 * nimfx_preeditable_is_visible:
 * @preeditable: a #NimfxPreeditable
 *
 * Returns: %TRUE if the @preeditable is visible
 */
gboolean
nimfx_preeditable_is_visible (NimfxPreeditable *preeditable)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (NIMFX_IS_PREEDITABLE (preeditable), FALSE);

  NimfxPreeditableInterface *iface = NIMFX_PREEDITABLE_GET_IFACE (preeditable);

  if (iface->is_visible)
    return iface->is_visible (preeditable);

  return FALSE;
}

/**
 * nimfx_preeditable_set_text:
 * @preeditable: a #NimfxPreeditable
 * @text: text
 * @cursor_pos: cursor position
 *
 * Sets @text to @preeditable.
 */
void
nimfx_preeditable_set_text (NimfxPreeditable *preeditable,
                            const gchar      *text,
                            gint              cursor_pos)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_if_fail (NIMFX_IS_PREEDITABLE (preeditable));

  NimfxPreeditableInterface *iface = NIMFX_PREEDITABLE_GET_IFACE (preeditable);

  if (iface->set_text)
    iface->set_text (preeditable, text, cursor_pos);
}

/**
 * nimfx_preeditable_set_cursor_location:
 * @preeditable: a #NimfxPreeditable
 * @area: a #NimfxRectangle
 *
 * Notifies the @preeditable that a change in cursor position has been made.
 * The location is the position of a window position in root window coordinates.
 */
void
nimfx_preeditable_set_cursor_location (NimfxPreeditable     *preeditable,
                                       const NimfxRectangle *area)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_if_fail (NIMFX_IS_PREEDITABLE (preeditable));

  NimfxPreeditableInterface *iface = NIMFX_PREEDITABLE_GET_IFACE (preeditable);

  if (iface->set_cursor_location)
    iface->set_cursor_location (preeditable, area);
}
