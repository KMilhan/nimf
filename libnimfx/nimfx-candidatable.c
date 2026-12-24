/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-candidatable.c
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

#include "nimfx-candidatable.h"

G_DEFINE_INTERFACE (NimfxCandidatable, nimfx_candidatable, G_TYPE_OBJECT)

static void
nimfx_candidatable_default_init (G_GNUC_UNUSED NimfxCandidatableInterface *iface)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

/**
 * nimfx_candidatable_show:
 * @candidatable: a #NimfxCandidatable
 * @target: a #NimfxServiceIC
 * @show_entry: %TRUE if the entry for auxiliary text should be shown
 */
void
nimfx_candidatable_show (NimfxCandidatable *candidatable,
                         NimfxServiceIC    *target,
                         gboolean           show_entry)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidatableInterface *iface;

  g_return_if_fail (NIMFX_IS_CANDIDATABLE (candidatable));

  iface = NIMFX_CANDIDATABLE_GET_IFACE (candidatable);

  if (iface->show)
    iface->show (candidatable, target, show_entry);
}

/**
 * nimfx_candidatable_hide:
 * @candidatable: a #NimfxCandidatable
 *
 * Hides the candidatable
 */
void
nimfx_candidatable_hide (NimfxCandidatable *candidatable)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidatableInterface *iface;

  g_return_if_fail (NIMFX_IS_CANDIDATABLE (candidatable));

  iface = NIMFX_CANDIDATABLE_GET_IFACE (candidatable);

  if (iface->hide)
    iface->hide (candidatable);
}

/**
 * nimfx_candidatable_is_visible:
 * @candidatable: a #NimfxCandidatable
 *
 * Returns: %TRUE if the @candidatable is visible
 */
gboolean
nimfx_candidatable_is_visible (NimfxCandidatable *candidatable)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidatableInterface *iface;

  g_return_val_if_fail (NIMFX_IS_CANDIDATABLE (candidatable), FALSE);

  iface = NIMFX_CANDIDATABLE_GET_IFACE (candidatable);

  if (iface->is_visible)
    return iface->is_visible (candidatable);

  return FALSE;
}

/**
 * nimfx_candidatable_clear:
 * @candidatable: a #NimfxCandidatable
 * @target: a #NimfxServiceIC
 *
 * Clears the contents of the candidatable
 */
void
nimfx_candidatable_clear (NimfxCandidatable *candidatable,
                          NimfxServiceIC    *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidatableInterface *iface;

  g_return_if_fail (NIMFX_IS_CANDIDATABLE (candidatable));

  iface = NIMFX_CANDIDATABLE_GET_IFACE (candidatable);

  if (iface->clear)
    iface->clear (candidatable, target);
}

/**
 * nimfx_candidatable_set_page_values:
 * @candidatable: a #NimfxCandidatable
 * @target: a #NimfxServiceIC
 * @page_index: page index
 * @n_pages: the number of pages
 * @page_size: page size
 *
 * Sets page values.
 */
void
nimfx_candidatable_set_page_values (NimfxCandidatable *candidatable,
                                    NimfxServiceIC    *target,
                                    gint               page_index,
                                    gint               n_pages,
                                    gint               page_size)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidatableInterface *iface;

  g_return_if_fail (NIMFX_IS_CANDIDATABLE (candidatable));

  iface = NIMFX_CANDIDATABLE_GET_IFACE (candidatable);

  if (iface->set_page_values)
    iface->set_page_values (candidatable,
                            target,
                            page_index,
                            n_pages,
                            page_size);
}

/**
 * nimfx_candidatable_append:
 * @candidatable: a #NimfxCandidatable
 * @text1: text for the first column; @text1 must be non-%NULL.
 * @text2: (nullable): text for the second column; @text2 allows %NULL.
 *
 * After appending a row, adds @text1 to the first column and @text2 to the
 * second column.
 */
void
nimfx_candidatable_append (NimfxCandidatable *candidatable,
                           const gchar       *text1,
                           const gchar       *text2)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidatableInterface *iface;

  g_return_if_fail (NIMFX_IS_CANDIDATABLE (candidatable));

  iface = NIMFX_CANDIDATABLE_GET_IFACE (candidatable);

  if (iface->append)
    iface->append (candidatable, text1, text2);
}

/**
 * nimfx_candidatable_get_selected_index:
 * @candidatable: a #NimfxCandidatable
 *
 * Returns: index of the selected row
 */
gint
nimfx_candidatable_get_selected_index (NimfxCandidatable *candidatable)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidatableInterface *iface;

  g_return_val_if_fail (NIMFX_IS_CANDIDATABLE (candidatable), 0);

  iface = NIMFX_CANDIDATABLE_GET_IFACE (candidatable);

  if (iface->get_selected_index)
    return iface->get_selected_index (candidatable);

  return 0;
}

/**
 * nimfx_candidatable_get_selected_text:
 * @candidatable: a #NimfxCandidatable
 *
 * Returns: text of the first column in the selected row
 */
gchar *
nimfx_candidatable_get_selected_text (NimfxCandidatable *candidatable)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidatableInterface *iface;

  g_return_val_if_fail (NIMFX_IS_CANDIDATABLE (candidatable), NULL);

  iface = NIMFX_CANDIDATABLE_GET_IFACE (candidatable);

  if (iface->get_selected_text)
    return iface->get_selected_text (candidatable);

  return NULL;
}

/**
 * nimfx_candidatable_select_first_item_in_page:
 * @candidatable: a #NimfxCandidatable
 *
 * Selects the first item in the page.
 */
void
nimfx_candidatable_select_first_item_in_page (NimfxCandidatable *candidatable)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidatableInterface *iface;

  g_return_if_fail (NIMFX_IS_CANDIDATABLE (candidatable));

  iface = NIMFX_CANDIDATABLE_GET_IFACE (candidatable);

  if (iface->select_first_item_in_page)
    iface->select_first_item_in_page (candidatable);
}

/**
 * nimfx_candidatable_select_last_item_in_page:
 * @candidatable: a #NimfxCandidatable
 *
 * Selects the last item in the page.
 */
void
nimfx_candidatable_select_last_item_in_page (NimfxCandidatable *candidatable)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidatableInterface *iface;

  g_return_if_fail (NIMFX_IS_CANDIDATABLE (candidatable));

  iface = NIMFX_CANDIDATABLE_GET_IFACE (candidatable);

  if (iface->select_last_item_in_page)
    iface->select_last_item_in_page (candidatable);
}

/**
 * nimfx_candidatable_select_item_by_index_in_page:
 * @candidatable: a #NimfxCandidatable
 * @index: a gint
 *
 * Selects an item by the index in the page.
 */
void
nimfx_candidatable_select_item_by_index_in_page (NimfxCandidatable *candidatable,
                                                 gint               index)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidatableInterface *iface;

  g_return_if_fail (NIMFX_IS_CANDIDATABLE (candidatable));

  iface = NIMFX_CANDIDATABLE_GET_IFACE (candidatable);

  if (iface->select_item_by_index_in_page)
    iface->select_item_by_index_in_page (candidatable, index);
}

/**
 * nimfx_candidatable_select_previous_item:
 * @candidatable: a #NimfxCandidatable
 *
 * Selects the previous item.
 */
void
nimfx_candidatable_select_previous_item (NimfxCandidatable *candidatable)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidatableInterface *iface;

  g_return_if_fail (NIMFX_IS_CANDIDATABLE (candidatable));

  iface = NIMFX_CANDIDATABLE_GET_IFACE (candidatable);

  if (iface->select_previous_item)
    iface->select_previous_item (candidatable);
}

/**
 * nimfx_candidatable_select_next_item:
 * @candidatable: a #NimfxCandidatable
 *
 * Selects the next item.
 */
void
nimfx_candidatable_select_next_item (NimfxCandidatable *candidatable)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidatableInterface *iface;

  g_return_if_fail (NIMFX_IS_CANDIDATABLE (candidatable));

  iface = NIMFX_CANDIDATABLE_GET_IFACE (candidatable);

  if (iface->select_next_item)
    iface->select_next_item (candidatable);
}

/**
 * nimfx_candidatable_set_auxiliary_text:
 * @candidatable: a #NimfxCandidatable
 * @text: text
 * @cursor_pos: cursor position within @text
 *
 * Sets auxiliary text.
 */
void
nimfx_candidatable_set_auxiliary_text (NimfxCandidatable *candidatable,
                                       const gchar       *text,
                                       gint               cursor_pos)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidatableInterface *iface;

  g_return_if_fail (NIMFX_IS_CANDIDATABLE (candidatable));

  iface = NIMFX_CANDIDATABLE_GET_IFACE (candidatable);

  if (iface->set_auxiliary_text)
    iface->set_auxiliary_text (candidatable, text, cursor_pos);
}
