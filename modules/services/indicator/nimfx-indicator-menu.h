/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-indicator-menu.h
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

#ifndef __NIMFX_INDICATOR_MENU_H__
#define __NIMFX_INDICATOR_MENU_H__

#include <gio/gio.h>
#include "nimfx.h"

static inline gboolean
nimfx_indicator_parse_engine_method (const gchar  *engine_method,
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
nimfx_indicator_populate_method_submenu (GMenu            *submenu1,
                                         const gchar      *engine_id,
                                         NimfxMethodInfo **infos,
                                         gboolean          gnome)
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

/* com.canonical.dbusmenu tree materialized from a GMenuModel. */
typedef struct _NimfxDbusMenuNode NimfxDbusMenuNode;

struct _NimfxDbusMenuNode
{
  gint32     id;
  gboolean   is_separator;
  gchar     *label;
  gchar     *icon_name;
  gchar     *action;
  gchar     *target;
  GPtrArray *children; /* element-type: NimfxDbusMenuNode* */
};

static inline void
nimfx_dbus_menu_node_free (gpointer data)
{
  NimfxDbusMenuNode *node = data;

  if (node == NULL)
    return;

  g_free (node->label);
  g_free (node->icon_name);
  g_free (node->action);
  g_free (node->target);
  if (node->children != NULL)
    g_ptr_array_unref (node->children);
  g_free (node);
}

static inline NimfxDbusMenuNode *
nimfx_dbus_menu_node_new (gint32 id)
{
  NimfxDbusMenuNode *node = g_new0 (NimfxDbusMenuNode, 1);

  node->id = id;
  node->children = g_ptr_array_new_with_free_func (nimfx_dbus_menu_node_free);
  return node;
}

static inline void
nimfx_dbus_menu_append_model (NimfxDbusMenuNode *parent,
                              GMenuModel        *model,
                              gint32            *next_id,
                              GHashTable        *id_map)
{
  gint n_items;

  if (parent == NULL || model == NULL)
    return;

  n_items = g_menu_model_get_n_items (model);
  for (gint i = 0; i < n_items; i++)
  {
    g_autoptr(GMenuModel) section = g_menu_model_get_item_link (model, i, G_MENU_LINK_SECTION);

    if (section != NULL)
    {
      if (parent->children->len > 0 && g_menu_model_get_n_items (section) > 0)
      {
        NimfxDbusMenuNode *sep = nimfx_dbus_menu_node_new ((*next_id)++);
        sep->is_separator = TRUE;
        g_ptr_array_add (parent->children, sep);
        if (id_map != NULL)
          g_hash_table_insert (id_map, GINT_TO_POINTER (sep->id), sep);
      }
      nimfx_dbus_menu_append_model (parent, section, next_id, id_map);
      continue;
    }

    NimfxDbusMenuNode *node = nimfx_dbus_menu_node_new ((*next_id)++);
    g_menu_model_get_item_attribute (model, i, G_MENU_ATTRIBUTE_LABEL, "s", &node->label);
    g_menu_model_get_item_attribute (model, i, G_MENU_ATTRIBUTE_ACTION, "s", &node->action);
    g_menu_model_get_item_attribute (model, i, G_MENU_ATTRIBUTE_TARGET, "s", &node->target);

    g_autoptr(GVariant) icon_val = g_menu_model_get_item_attribute_value (model, i,
                                                                          G_MENU_ATTRIBUTE_ICON,
                                                                          NULL);
    if (icon_val != NULL)
    {
      g_autoptr(GIcon) icon = g_icon_deserialize (icon_val);
      if (G_IS_THEMED_ICON (icon))
      {
        const gchar *const *names = g_themed_icon_get_names (G_THEMED_ICON (icon));
        if (names != NULL && names[0] != NULL)
          node->icon_name = g_strdup (names[0]);
      }
    }

    g_ptr_array_add (parent->children, node);
    if (id_map != NULL)
      g_hash_table_insert (id_map, GINT_TO_POINTER (node->id), node);

    g_autoptr(GMenuModel) submenu = g_menu_model_get_item_link (model, i, G_MENU_LINK_SUBMENU);
    if (submenu != NULL)
      nimfx_dbus_menu_append_model (node, submenu, next_id, id_map);
  }
}

static inline NimfxDbusMenuNode *
nimfx_dbus_menu_build_tree (GMenuModel  *model,
                            GHashTable **id_map_out)
{
  NimfxDbusMenuNode *root = nimfx_dbus_menu_node_new (0);
  GHashTable        *id_map = g_hash_table_new (g_direct_hash, g_direct_equal);
  gint32             next_id = 1;

  g_hash_table_insert (id_map, GINT_TO_POINTER (0), root);
  nimfx_dbus_menu_append_model (root, model, &next_id, id_map);

  if (id_map_out != NULL)
    *id_map_out = id_map;
  else
    g_hash_table_unref (id_map);

  return root;
}

static inline gboolean
nimfx_dbus_menu_want_prop (const gchar *const *property_names,
                           const gchar        *name)
{
  if (property_names == NULL || property_names[0] == NULL)
    return TRUE;

  return g_strv_contains (property_names, name);
}

static inline GVariant *
nimfx_dbus_menu_node_props_variant (const NimfxDbusMenuNode *node,
                                    const gchar *const      *property_names)
{
  GVariantBuilder builder;

  g_variant_builder_init (&builder, G_VARIANT_TYPE ("a{sv}"));

  if (node->id == 0)
  {
    if (node->children->len > 0 &&
        nimfx_dbus_menu_want_prop (property_names, "children-display"))
      g_variant_builder_add (&builder, "{sv}", "children-display",
                             g_variant_new_string ("submenu"));
    return g_variant_builder_end (&builder);
  }

  if (node->is_separator)
  {
    if (nimfx_dbus_menu_want_prop (property_names, "type"))
      g_variant_builder_add (&builder, "{sv}", "type",
                             g_variant_new_string ("separator"));
    return g_variant_builder_end (&builder);
  }

  if (node->label != NULL && nimfx_dbus_menu_want_prop (property_names, "label"))
    g_variant_builder_add (&builder, "{sv}", "label",
                           g_variant_new_string (node->label));

  if (node->icon_name != NULL && nimfx_dbus_menu_want_prop (property_names, "icon-name"))
    g_variant_builder_add (&builder, "{sv}", "icon-name",
                           g_variant_new_string (node->icon_name));

  if (nimfx_dbus_menu_want_prop (property_names, "enabled"))
    g_variant_builder_add (&builder, "{sv}", "enabled",
                           g_variant_new_boolean (TRUE));

  if (nimfx_dbus_menu_want_prop (property_names, "visible"))
    g_variant_builder_add (&builder, "{sv}", "visible",
                           g_variant_new_boolean (TRUE));

  if (node->children->len > 0 &&
      nimfx_dbus_menu_want_prop (property_names, "children-display"))
    g_variant_builder_add (&builder, "{sv}", "children-display",
                           g_variant_new_string ("submenu"));

  return g_variant_builder_end (&builder);
}

static inline GVariant *
nimfx_dbus_menu_node_layout_variant (const NimfxDbusMenuNode *node,
                                     gint32                   recursion_depth,
                                     const gchar *const      *property_names)
{
  GVariantBuilder children_builder;

  g_variant_builder_init (&children_builder, G_VARIANT_TYPE ("av"));
  if (recursion_depth != 0)
  {
    gint32 next_depth = recursion_depth > 0 ? recursion_depth - 1 : -1;
    for (guint i = 0; i < node->children->len; i++)
    {
      const NimfxDbusMenuNode *child = g_ptr_array_index (node->children, i);
      GVariant *child_layout = nimfx_dbus_menu_node_layout_variant (child,
                                                                    next_depth,
                                                                    property_names);
      g_variant_builder_add (&children_builder, "v", child_layout);
    }
  }

  return g_variant_new ("(i@a{sv}@av)",
                        node->id,
                        nimfx_dbus_menu_node_props_variant (node, property_names),
                        g_variant_builder_end (&children_builder));
}

#endif /* __NIMFX_INDICATOR_MENU_H__ */
