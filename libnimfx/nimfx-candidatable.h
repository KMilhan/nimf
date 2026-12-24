/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-candidatable.h
 * This file is part of Nimfx.
 *
 * Copyright (C) 2018,2019 Hodong Kim <cogniti@gmail.com>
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

#ifndef __NIMFX_CANDIDATABLE_H__
#define __NIMFX_CANDIDATABLE_H__

#include <glib-object.h>
#include "nimfx-service-ic.h"

G_BEGIN_DECLS

#define NIMFX_TYPE_CANDIDATABLE nimfx_candidatable_get_type ()

G_DECLARE_INTERFACE (NimfxCandidatable, nimfx_candidatable, NIMFX, CANDIDATABLE, GObject)

#ifndef __GTK_DOC_IGNORE__
typedef struct _NimfxServiceIC NimfxServiceIC;
#endif
typedef struct _NimfxCandidatable          NimfxCandidatable; /* dummy typedef */
typedef struct _NimfxCandidatableInterface NimfxCandidatableInterface;

/**
 * NimfxCandidatableInterface:
 * @parent: The parent interface.
 * @show: Shows the candidatable.
 * @hide: Hides the candidatable.
 * @is_visible: Determines whether the candidatable is visible.
 * @clear: Clears the contents of the candidatable.
 * @set_page_values: Sets page values.
 * @append: Appends a new candidate.
 * @get_selected_index: Gets the index of the selected candidatable.
 * @get_selected_text: Gets the text of the selected candidatable.
 * @select_first_item_in_page: Selects first item in page.
 * @select_last_item_in_page: Selects last item in page.
 * @select_item_by_index_in_page: Selects item in page with the index given as the argument.
 * @select_previous_item: Selects previus item.
 * @select_next_item: Selects a next item.
 * @set_auxiliary_text: Selects auxiliary text.
 *
 * Provides an interface for candidate window.
 */
struct _NimfxCandidatableInterface
{
  GTypeInterface parent;

  void     (* show)                         (NimfxCandidatable *candidatable,
                                             NimfxServiceIC    *target,
                                             gboolean           show_entry);
  void     (* hide)                         (NimfxCandidatable *candidatable);
  gboolean (* is_visible)                   (NimfxCandidatable *candidatable);
  void     (* clear)                        (NimfxCandidatable *candidatable,
                                             NimfxServiceIC    *target);
  void     (* set_page_values)              (NimfxCandidatable *candidatable,
                                             NimfxServiceIC    *target,
                                             gint               page_index,
                                             gint               n_pages,
                                             gint               page_size);
  void     (* append)                       (NimfxCandidatable *candidatable,
                                             const gchar       *item1,
                                             const gchar       *item2);
  gint     (* get_selected_index)           (NimfxCandidatable *candidatable);
  gchar *  (* get_selected_text)            (NimfxCandidatable *candidatable);
  void     (* select_first_item_in_page)    (NimfxCandidatable *candidatable);
  void     (* select_last_item_in_page)     (NimfxCandidatable *candidatable);
  void     (* select_item_by_index_in_page) (NimfxCandidatable *candidatable,
                                             gint               index);
  void     (* select_previous_item)         (NimfxCandidatable *candidatable);
  void     (* select_next_item)             (NimfxCandidatable *candidatable);
  void     (* set_auxiliary_text)           (NimfxCandidatable *candidatable,
                                             const gchar       *text,
                                             gint               cursor_pos);
};

void     nimfx_candidatable_show            (NimfxCandidatable *candidatable,
                                             NimfxServiceIC    *target,
                                             gboolean           show_entry);
void     nimfx_candidatable_hide            (NimfxCandidatable *candidatable);
gboolean nimfx_candidatable_is_visible      (NimfxCandidatable *candidatable);
void     nimfx_candidatable_clear           (NimfxCandidatable *candidatable,
                                             NimfxServiceIC    *target);
void     nimfx_candidatable_set_page_values (NimfxCandidatable *candidatable,
                                             NimfxServiceIC    *target,
                                             gint               page_index,
                                             gint               n_pages,
                                             gint               page_size);
void     nimfx_candidatable_append          (NimfxCandidatable *candidatable,
                                             const gchar       *text1,
                                             const gchar       *text2);
gint     nimfx_candidatable_get_selected_index
                                           (NimfxCandidatable *candidatable);
gchar   *nimfx_candidatable_get_selected_text
                                           (NimfxCandidatable *candidatable);
void     nimfx_candidatable_select_first_item_in_page
                                           (NimfxCandidatable *candidatable);
void     nimfx_candidatable_select_last_item_in_page
                                           (NimfxCandidatable *candidatable);
void     nimfx_candidatable_select_item_by_index_in_page
                                           (NimfxCandidatable *candidatable,
                                            gint               index);
void     nimfx_candidatable_select_previous_item
                                           (NimfxCandidatable *candidatable);
void     nimfx_candidatable_select_next_item
                                           (NimfxCandidatable *candidatable);
void     nimfx_candidatable_set_auxiliary_text
                                           (NimfxCandidatable *candidatable,
                                            const gchar       *text,
                                            gint               cursor_pos);
G_END_DECLS

#endif /* __NIMFX_CANDIDATABLE_H__ */
