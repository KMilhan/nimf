/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * test-indicator-menu.c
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

#include <string.h>
#include "nimfx-indicator-menu.h"

static void
test_parse_engine_method (void)
{
  gchar *engine_id = NULL;
  gchar *method_id = NULL;

  g_assert_false (nimfx_indicator_parse_engine_method (NULL, &engine_id, &method_id));
  g_assert_false (nimfx_indicator_parse_engine_method ("", &engine_id, &method_id));
  g_assert_false (nimfx_indicator_parse_engine_method (",method", &engine_id, &method_id));

  g_assert_true (nimfx_indicator_parse_engine_method ("nimfx-libhangul", &engine_id, &method_id));
  g_assert_cmpstr (engine_id, ==, "nimfx-libhangul");
  g_assert_null (method_id);
  g_clear_pointer (&engine_id, g_free);

  g_assert_true (nimfx_indicator_parse_engine_method ("nimfx-libhangul,", &engine_id, &method_id));
  g_assert_cmpstr (engine_id, ==, "nimfx-libhangul");
  g_assert_null (method_id);
  g_clear_pointer (&engine_id, g_free);

  g_assert_true (nimfx_indicator_parse_engine_method ("nimfx-m17n,ko,han2", &engine_id, &method_id));
  g_assert_cmpstr (engine_id, ==, "nimfx-m17n");
  g_assert_cmpstr (method_id, ==, "ko,han2");
  g_clear_pointer (&engine_id, g_free);
  g_clear_pointer (&method_id, g_free);
}

static void
test_populate_method_submenu_groups (void)
{
  NimfxMethodInfo m0 = { "m0", "Label 0", "Group A" };
  NimfxMethodInfo m1 = { "m1", "Label 1", "Group A" };
  NimfxMethodInfo m2 = { "m2", "Label 2", "Group B" };
  NimfxMethodInfo m3 = { "m3", "Label 3", NULL };
  NimfxMethodInfo *infos[] = { &m0, &m1, &m2, &m3, NULL };

  GMenu *root = g_menu_new ();
  nimfx_indicator_populate_method_submenu (root, "nimfx-test", infos, FALSE);

  g_assert_cmpint (g_menu_model_get_n_items (G_MENU_MODEL (root)), ==, 3);

  GMenuModel *group_a = g_menu_model_get_item_link (G_MENU_MODEL (root), 0,
                                                    G_MENU_LINK_SUBMENU);
  g_assert_nonnull (group_a);
  g_assert_cmpint (g_menu_model_get_n_items (group_a), ==, 2);

  gchar *target = NULL;
  g_menu_model_get_item_attribute (group_a, 1, G_MENU_ATTRIBUTE_TARGET, "s", &target);
  g_assert_cmpstr (target, ==, "nimfx-test,m1");
  g_free (target);
  g_object_unref (group_a);

  GMenuModel *group_b = g_menu_model_get_item_link (G_MENU_MODEL (root), 1,
                                                    G_MENU_LINK_SUBMENU);
  g_assert_nonnull (group_b);
  g_assert_cmpint (g_menu_model_get_n_items (group_b), ==, 1);
  g_object_unref (group_b);

  g_object_unref (root);

  /* In GNOME mode, all items are appended flat under submenu1. */
  root = g_menu_new ();
  nimfx_indicator_populate_method_submenu (root, "nimfx-test", infos, TRUE);
  g_assert_cmpint (g_menu_model_get_n_items (G_MENU_MODEL (root)), ==, 4);
  g_object_unref (root);
}

static void
test_dbusmenu_tree_and_layout (void)
{
  GMenu     *root_menu = g_menu_new ();
  GMenu     *section1  = g_menu_new ();
  GMenu     *section2  = g_menu_new ();
  GMenu     *submenu   = g_menu_new ();
  GMenuItem *engine    = g_menu_item_new ("Korean", "indicator.engine");
  GMenuItem *settings  = g_menu_item_new ("Settings", "indicator.settings");
  GIcon     *icon      = g_themed_icon_new ("preferences-system");

  NimfxMethodInfo m0 = { "2", "Dubeolsik", NULL };
  NimfxMethodInfo *infos[] = { &m0, NULL };
  nimfx_indicator_populate_method_submenu (submenu, "nimfx-libhangul", infos, TRUE);
  g_menu_item_set_submenu (engine, G_MENU_MODEL (submenu));
  g_menu_append_item (section1, engine);

  g_menu_item_set_icon (settings, icon);
  g_menu_append_item (section2, settings);

  g_menu_append_section (root_menu, NULL, G_MENU_MODEL (section1));
  g_menu_append_section (root_menu, NULL, G_MENU_MODEL (section2));

  GHashTable *id_map = NULL;
  NimfxDbusMenuNode *tree = nimfx_dbus_menu_build_tree (G_MENU_MODEL (root_menu), &id_map);
  g_assert_nonnull (tree);
  g_assert_nonnull (id_map);

  /* Root should contain: Korean (submenu), separator, Settings. */
  g_assert_cmpuint (tree->children->len, ==, 3);
  NimfxDbusMenuNode *eng_node = g_ptr_array_index (tree->children, 0);
  NimfxDbusMenuNode *sep_node = g_ptr_array_index (tree->children, 1);
  NimfxDbusMenuNode *set_node = g_ptr_array_index (tree->children, 2);

  g_assert_cmpstr (eng_node->label, ==, "Korean");
  g_assert_cmpuint (eng_node->children->len, ==, 1);
  NimfxDbusMenuNode *m0_node = g_ptr_array_index (eng_node->children, 0);
  g_assert_cmpstr (m0_node->action, ==, "indicator.engine");
  g_assert_cmpstr (m0_node->target, ==, "nimfx-libhangul,2");
  g_assert_true (g_hash_table_lookup (id_map, GINT_TO_POINTER (m0_node->id)) == m0_node);

  g_assert_true (sep_node->is_separator);
  g_assert_cmpstr (set_node->label, ==, "Settings");
  g_assert_cmpstr (set_node->icon_name, ==, "preferences-system");
  g_assert_cmpstr (set_node->action, ==, "indicator.settings");

  g_autoptr(GVariant) layout = g_variant_ref_sink (
    nimfx_dbus_menu_node_layout_variant (tree, -1, NULL));
  g_assert_true (g_variant_is_of_type (layout, G_VARIANT_TYPE ("(ia{sv}av)")));

  g_hash_table_unref (id_map);
  nimfx_dbus_menu_node_free (tree);
  g_object_unref (icon);
  g_object_unref (settings);
  g_object_unref (engine);
  g_object_unref (submenu);
  g_object_unref (section2);
  g_object_unref (section1);
  g_object_unref (root_menu);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/indicator/menu/parse_engine_method", test_parse_engine_method);
  g_test_add_func ("/indicator/menu/populate_groups", test_populate_method_submenu_groups);
  g_test_add_func ("/indicator/menu/dbusmenu_tree_and_layout", test_dbusmenu_tree_and_layout);
  return g_test_run ();
}
