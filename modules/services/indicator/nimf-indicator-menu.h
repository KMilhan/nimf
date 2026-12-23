/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimf-indicator-menu.h
 * This file is part of Nimf.
 *
 * Nimf is free software: you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as published
 * by the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Nimf is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program;  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef __NIMF_INDICATOR_MENU_H__
#define __NIMF_INDICATOR_MENU_H__

#include <gio/gio.h>
#include "nimf.h"

static inline gboolean
nimf_indicator_parse_engine_method (const gchar  *engine_method,
                                    gchar       **engine_id_out,
                                    gchar       **method_id_out)
{
  gchar **strv;

  if (engine_id_out)
    *engine_id_out = NULL;
  if (method_id_out)
    *method_id_out = NULL;

  if (engine_method == NULL || engine_method[0] == '\0')
    return FALSE;

  strv = g_strsplit (engine_method, ",", 2);
  if (strv == NULL || strv[0] == NULL || strv[0][0] == '\0')
  {
    g_strfreev (strv);
    return FALSE;
  }

  if (engine_id_out)
    *engine_id_out = g_strdup (strv[0]);
  if (method_id_out && strv[1] != NULL && strv[1][0] != '\0')
    *method_id_out = g_strdup (strv[1]);

  g_strfreev (strv);
  return TRUE;
}

static inline void
nimf_indicator_populate_method_submenu (GMenu           *submenu1,
                                        const gchar     *engine_id,
                                        NimfMethodInfo **infos,
                                        gboolean         gnome)
{
  GMenu       *submenu2 = NULL;
  const gchar *prev_group = NULL;

  if (submenu1 == NULL || engine_id == NULL || infos == NULL)
    return;

  for (gint j = 0; infos[j]; j++)
  {
    GMenuItem *menu_item;
    gchar     *engine_method;

    if (!gnome && infos[j]->group && g_strcmp0 (infos[j]->group, prev_group))
    {
      GMenuItem *lang_menu;

      g_clear_object (&submenu2);
      submenu2 = g_menu_new ();
      lang_menu = g_menu_item_new (infos[j]->group, NULL);
      g_menu_item_set_submenu (lang_menu, G_MENU_MODEL (submenu2));
      g_menu_append_item (submenu1, lang_menu);
      g_object_unref (lang_menu);
    }

    menu_item = g_menu_item_new (infos[j]->label, "indicator.engine");
    engine_method = g_strjoin (",", engine_id, infos[j]->method_id, NULL);
    g_menu_item_set_attribute (menu_item, G_MENU_ATTRIBUTE_TARGET,
                               "s", engine_method);

    if (!gnome && infos[j]->group && submenu2 != NULL)
      g_menu_append_item (submenu2, menu_item);
    else
      g_menu_append_item (submenu1, menu_item);

    prev_group = infos[j]->group;

    g_object_unref (menu_item);
    g_free (engine_method);
  }

  g_clear_object (&submenu2);
}

#endif /* __NIMF_INDICATOR_MENU_H__ */
