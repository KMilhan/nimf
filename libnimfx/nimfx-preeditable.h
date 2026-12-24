/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-preeditable.h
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

#ifndef __NIMFX_PREEDITABLE_H__
#define __NIMFX_PREEDITABLE_H__

#include <glib-object.h>
#include "nimfx-types.h"

G_BEGIN_DECLS

#define NIMFX_TYPE_PREEDITABLE nimfx_preeditable_get_type ()

G_DECLARE_INTERFACE (NimfxPreeditable, nimfx_preeditable, NIMFX, PREEDITABLE, GObject)

/**
 * NimfxPreeditableInterface:
 * @parent: The parent interface.
 * @show: Shows the preeditable.
 * @hide: Hides the preeditable.
 * @is_visible: Checks if the preeditable is visible.
 * @set_text: Sets the text in the preeditable to the given value, replacing
 *   the current contents.
 * @set_cursor_location: Sets the cursor position.
 *
 * Provides an interface for preedit gadget.
 */
struct _NimfxPreeditableInterface
{
  GTypeInterface parent;

  void     (* show)                (NimfxPreeditable     *preeditable);
  void     (* hide)                (NimfxPreeditable     *preeditable);
  gboolean (* is_visible)          (NimfxPreeditable     *preeditable);
  void     (* set_text)            (NimfxPreeditable     *preeditable,
                                    const gchar          *text,
                                    gint                  cursor_pos);
  void     (* set_cursor_location) (NimfxPreeditable     *preeditable,
                                    const NimfxRectangle *area);
};

void     nimfx_preeditable_show                (NimfxPreeditable     *preeditable);
void     nimfx_preeditable_hide                (NimfxPreeditable     *preeditable);
gboolean nimfx_preeditable_is_visible          (NimfxPreeditable     *preeditable);
void     nimfx_preeditable_set_text            (NimfxPreeditable     *preeditable,
                                                const gchar          *text,
                                                gint                  cursor_pos);
void     nimfx_preeditable_set_cursor_location (NimfxPreeditable     *preeditable,
                                                const NimfxRectangle *area);

G_END_DECLS

#endif /* __NIMFX_PREEDITABLE_H__ */
