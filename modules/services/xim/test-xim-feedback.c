/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * test-xim-feedback.c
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

#include "nimfx-xim-feedback.h"

static void
test_xim_feedback_ranges (void)
{
  XIMFeedback feedback[4] = { 0, 0, 0, 0xdeadbeefUL };
  NimfxPreeditAttr u0 = { NIMFX_PREEDIT_ATTR_UNDERLINE, 0, 3 };
  NimfxPreeditAttr h0 = { NIMFX_PREEDIT_ATTR_HIGHLIGHT, 1, 2 };
  NimfxPreeditAttr *attrs[] = { &u0, &h0, NULL };

  nimfx_xim_fill_feedback (feedback, 3, attrs);
  g_assert_cmpuint (feedback[0], ==, XIMUnderline);
  g_assert_cmpuint (feedback[1], ==, XIMUnderline | XIMHighlight);
  g_assert_cmpuint (feedback[2], ==, XIMUnderline);
  g_assert_cmpuint (feedback[3], ==, 0xdeadbeefUL);
}

static void
test_xim_feedback_bounds (void)
{
  /* Previously libhangul sent end_index=3 for a 1-char syllable. */
  XIMFeedback *feedback = g_malloc0 (sizeof (XIMFeedback) * 2);
  feedback[1] = 0xdeadbeefUL;

  NimfxPreeditAttr overflow = { NIMFX_PREEDIT_ATTR_UNDERLINE, 0, 3 };
  NimfxPreeditAttr huge     = { NIMFX_PREEDIT_ATTR_HIGHLIGHT, 0, G_MAXUINT };
  NimfxPreeditAttr past_end = { NIMFX_PREEDIT_ATTR_UNDERLINE, 5, 8 };
  NimfxPreeditAttr inverted = { NIMFX_PREEDIT_ATTR_UNDERLINE, 2, 1 };
  NimfxPreeditAttr empty    = { NIMFX_PREEDIT_ATTR_UNDERLINE, 0, 0 };
  NimfxPreeditAttr unknown  = { (NimfxPreeditAttrType) 99, 0, 1 };
  NimfxPreeditAttr *attrs[] = {
    &overflow, &huge, &past_end, &inverted, &empty, &unknown, NULL
  };

  nimfx_xim_fill_feedback (feedback, 1, attrs);
  g_assert_cmpuint (feedback[0], ==, XIMUnderline | XIMHighlight);
  g_assert_cmpuint (feedback[1], ==, 0xdeadbeefUL);
  g_free (feedback);

  /* NULL attrs, zero length, and unknown types leave feedback untouched. */
  XIMFeedback untouched[2] = { 0, 0xdeadbeefUL };
  NimfxPreeditAttr *unknown_only[] = { &unknown, &past_end, NULL };
  nimfx_xim_fill_feedback (untouched, 1, NULL);
  nimfx_xim_fill_feedback (untouched, 0, attrs);
  nimfx_xim_fill_feedback (untouched, 1, unknown_only);
  g_assert_cmpuint (untouched[0], ==, 0);
  g_assert_cmpuint (untouched[1], ==, 0xdeadbeefUL);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/xim/feedback/ranges", test_xim_feedback_ranges);
  g_test_add_func ("/xim/feedback/bounds", test_xim_feedback_bounds);
  return g_test_run ();
}
