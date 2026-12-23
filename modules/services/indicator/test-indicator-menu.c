/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * test-indicator-menu.c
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

#include <string.h>
#include "nimf-indicator-menu.h"

static void
test_parse_engine_method (void)
{
  gchar *engine_id = NULL;
  gchar *method_id = NULL;

  g_assert_false (nimf_indicator_parse_engine_method (NULL, &engine_id, &method_id));
  g_assert_false (nimf_indicator_parse_engine_method ("", &engine_id, &method_id));
  g_assert_false (nimf_indicator_parse_engine_method (",method", &engine_id, &method_id));

  g_assert_true (nimf_indicator_parse_engine_method ("nimf-libhangul", &engine_id, &method_id));
  g_assert_cmpstr (engine_id, ==, "nimf-libhangul");
  g_assert_null (method_id);
  g_clear_pointer (&engine_id, g_free);

  g_assert_true (nimf_indicator_parse_engine_method ("nimf-libhangul,", &engine_id, &method_id));
  g_assert_cmpstr (engine_id, ==, "nimf-libhangul");
  g_assert_null (method_id);
  g_clear_pointer (&engine_id, g_free);

  g_assert_true (nimf_indicator_parse_engine_method ("nimf-m17n,ko,han2", &engine_id, &method_id));
  g_assert_cmpstr (engine_id, ==, "nimf-m17n");
  g_assert_cmpstr (method_id, ==, "ko,han2");
  g_clear_pointer (&engine_id, g_free);
  g_clear_pointer (&method_id, g_free);
}

static void
test_populate_method_submenu_groups (void)
{
  NimfMethodInfo m0 = { "m0", "Label 0", "Group A" };
  NimfMethodInfo m1 = { "m1", "Label 1", "Group A" };
  NimfMethodInfo m2 = { "m2", "Label 2", "Group B" };
  NimfMethodInfo m3 = { "m3", "Label 3", NULL };
  NimfMethodInfo *infos[] = { &m0, &m1, &m2, &m3, NULL };

  GMenu *root = g_menu_new ();
  nimf_indicator_populate_method_submenu (root, "nimf-test", infos, FALSE);

  g_assert_cmpint (g_menu_model_get_n_items (G_MENU_MODEL (root)), ==, 3);

  GMenuModel *group_a = g_menu_model_get_item_link (G_MENU_MODEL (root), 0,
                                                    G_MENU_LINK_SUBMENU);
  g_assert_nonnull (group_a);
  g_assert_cmpint (g_menu_model_get_n_items (group_a), ==, 2);

  gchar *target = NULL;
  g_menu_model_get_item_attribute (group_a, 1, G_MENU_ATTRIBUTE_TARGET, "s", &target);
  g_assert_cmpstr (target, ==, "nimf-test,m1");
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
  nimf_indicator_populate_method_submenu (root, "nimf-test", infos, TRUE);
  g_assert_cmpint (g_menu_model_get_n_items (G_MENU_MODEL (root)), ==, 4);
  g_object_unref (root);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/indicator/menu/parse_engine_method", test_parse_engine_method);
  g_test_add_func ("/indicator/menu/populate_groups", test_populate_method_submenu_groups);
  return g_test_run ();
}
