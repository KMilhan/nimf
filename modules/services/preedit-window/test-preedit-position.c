/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * test-preedit-position.c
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

#include "nimfx-preedit-position.h"

static void
test_preedit_position_primary_and_clamp (void)
{
  gint x, y;

  NimfxRectangle cursor = { 100, 200, 40, 20 };
  nimfx_preedit_compute_position (&cursor, 0, 0, 1920, 1080, 240, 40, &x, &y);
  g_assert_cmpint (x, ==, 100);
  g_assert_cmpint (y, ==, 220);

  NimfxRectangle edge = { 1800, 1050, 10, 20 };
  nimfx_preedit_compute_position (&edge, 0, 0, 1920, 1080, 240, 40, &x, &y);
  g_assert_cmpint (x, ==, 1680);
  g_assert_cmpint (y, ==, 1010);

  /* Popup taller than monitor clamps to left/top origin. */
  NimfxRectangle mid = { 100, 50, 10, 20 };
  nimfx_preedit_compute_position (&mid, 0, 0, 200, 100, 240, 150, &x, &y);
  g_assert_cmpint (x, ==, 0);
  g_assert_cmpint (y, ==, 0);
}

static void
test_preedit_position_multimonitor (void)
{
  gint x, y;

  NimfxRectangle neg_edge = { -100, -30, 10, 20 };
  nimfx_preedit_compute_position (&neg_edge, -1920, -1080, 1920, 1080,
                                  240, 40, &x, &y);
  g_assert_cmpint (x, ==, -240);
  g_assert_cmpint (y, ==, -70);

  NimfxRectangle neg_out = { -2500, -1200, 10, 20 };
  nimfx_preedit_compute_position (&neg_out, -1920, -1080, 1920, 1080,
                                  240, 40, &x, &y);
  g_assert_cmpint (x, ==, -1920);
  g_assert_cmpint (y, ==, -1080);

  NimfxRectangle pos_edge = { 3750, 1050, 10, 20 };
  nimfx_preedit_compute_position (&pos_edge, 1920, 0, 1920, 1080,
                                  240, 40, &x, &y);
  g_assert_cmpint (x, ==, 3600);
  g_assert_cmpint (y, ==, 1010);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/preedit/position/primary_and_clamp",
                   test_preedit_position_primary_and_clamp);
  g_test_add_func ("/preedit/position/multimonitor",
                   test_preedit_position_multimonitor);
  return g_test_run ();
}
