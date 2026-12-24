/* -*- Mode: C++; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * test-qt6-text.cpp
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

#include <QString>
#include <climits>
#include <glib.h>
#include <string.h>

#include "nimfx-qt-text.h"

static void
test_codepoint_to_utf16_offsets (void)
{
  const QString empty;
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (empty, -1), ==, 0);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (empty, 0), ==, 0);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (empty, 5), ==, 0);

  const QString ascii = QString::fromUtf8 ("abc");
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (ascii, -2), ==, 0);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (ascii, 0), ==, 0);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (ascii, 1), ==, 1);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (ascii, 3), ==, 3);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (ascii, 10), ==, 3);

  const QString hangul = QString::fromUtf8 (u8"한글");
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (hangul, 0), ==, 0);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (hangul, 1), ==, 1);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (hangul, 2), ==, 2);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (hangul, 9), ==, 2);

  /* Regression: cursor before an emoji must stay at 0, not shift by total
   * low-surrogate count in the string. */
  const QString bmp_then_emoji = QString::fromUtf8 (u8"가😀");
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (bmp_then_emoji, -1), ==, 0);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (bmp_then_emoji, 0), ==, 0);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (bmp_then_emoji, 1), ==, 1);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (bmp_then_emoji, 2), ==, 3);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (bmp_then_emoji, 3), ==, 3);

  const QString two_emoji = QString::fromUtf8 (u8"😀😀");
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (two_emoji, 0), ==, 0);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (two_emoji, 1), ==, 2);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (two_emoji, 2), ==, 4);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (two_emoji, 5), ==, 4);

  const QString emoji_then_hangul = QString::fromUtf8 (u8"😀한");
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (emoji_then_hangul, 0), ==, 0);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (emoji_then_hangul, 1), ==, 2);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (emoji_then_hangul, 2), ==, 3);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (emoji_then_hangul, 4), ==, 3);

  const QString two_emoji_hangul = QString::fromUtf8 (u8"😀😀한");
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (two_emoji_hangul, 0), ==, 0);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (two_emoji_hangul, 1), ==, 2);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (two_emoji_hangul, 2), ==, 4);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (two_emoji_hangul, 3), ==, 5);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (two_emoji_hangul, 100), ==, 5);
}

static void
test_utf16_to_codepoint_offsets (void)
{
  const QString empty;
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (empty, -1), ==, 0);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (empty, 0), ==, 0);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (empty, 5), ==, 0);

  const QString ascii = QString::fromUtf8 ("abc");
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (ascii, -3), ==, 0);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (ascii, 0), ==, 0);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (ascii, 2), ==, 2);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (ascii, 3), ==, 3);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (ascii, 99), ==, 3);

  const QString hangul = QString::fromUtf8 (u8"한글");
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (hangul, 0), ==, 0);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (hangul, 1), ==, 1);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (hangul, 2), ==, 2);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (hangul, 5), ==, 2);

  /* UTF-16 offset inside a surrogate pair must stop before that pair. */
  const QString bmp_then_emoji = QString::fromUtf8 (u8"가😀");
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (bmp_then_emoji, 0), ==, 0);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (bmp_then_emoji, 1), ==, 1);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (bmp_then_emoji, 2), ==, 1);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (bmp_then_emoji, 3), ==, 2);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (bmp_then_emoji, 8), ==, 2);

  const QString two_emoji = QString::fromUtf8 (u8"😀😀");
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (two_emoji, 0), ==, 0);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (two_emoji, 1), ==, 0);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (two_emoji, 2), ==, 1);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (two_emoji, 3), ==, 1);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (two_emoji, 4), ==, 2);

  const QString emoji_then_hangul = QString::fromUtf8 (u8"😀한");
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (emoji_then_hangul, 1), ==, 0);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (emoji_then_hangul, 2), ==, 1);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (emoji_then_hangul, 3), ==, 2);

  const QString two_emoji_hangul = QString::fromUtf8 (u8"😀😀한");
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (two_emoji_hangul, 0), ==, 0);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (two_emoji_hangul, 1), ==, 0);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (two_emoji_hangul, 2), ==, 1);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (two_emoji_hangul, 3), ==, 1);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (two_emoji_hangul, 4), ==, 2);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (two_emoji_hangul, 5), ==, 3);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (two_emoji_hangul, 20), ==, 3);
}

static void
test_lone_and_reversed_surrogates (void)
{
  const QChar lone_high_buf[] = { QChar (0xD83D), QChar ('a') };
  const QString lone_high (lone_high_buf, 2);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (lone_high, 1), ==, 1);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (lone_high, 2), ==, 2);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (lone_high, 1), ==, 1);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (lone_high, 2), ==, 2);

  const QChar lone_low_buf[] = { QChar (0xDE00), QChar ('b') };
  const QString lone_low (lone_low_buf, 2);
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (lone_low, 1), ==, 1);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (lone_low, 1), ==, 1);

  const QChar reversed_buf[] = { QChar (0xDE00), QChar (0xD83D) };
  const QString reversed (reversed_buf, 2);
  g_assert_false (nimfx_qt_is_surrogate_pair (reversed.constData (), 2, 0));
  g_assert_cmpint (nimfx_qt_codepoint_to_utf16_offset (reversed, 1), ==, 1);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (reversed, 1), ==, 1);
  g_assert_cmpint (nimfx_qt_utf16_to_codepoint_offset (reversed, 2), ==, 2);
}

static void
test_surrounding_delete_range (void)
{
  NimfxQtUtf16Range range = { 0, 0 };

  const QString empty;
  g_assert_false (nimfx_qt_surrounding_delete_range (empty, 0, -1, 1, &range));
  g_assert_false (nimfx_qt_surrounding_delete_range (empty, 0, 0, 0, &range));
  g_assert_false (nimfx_qt_surrounding_delete_range (empty, 0, 0, -1, &range));
  g_assert_false (nimfx_qt_surrounding_delete_range (empty, 0, 0, 1, NULL));

  /* ASCII and Hangul */
  const QString hangul = QString::fromUtf8 (u8"한글");
  g_assert_true (nimfx_qt_surrounding_delete_range (hangul, 2, -1, 1, &range));
  g_assert_cmpint (range.replace_from, ==, -1);
  g_assert_cmpint (range.replace_length, ==, 1);
  g_assert_false (nimfx_qt_surrounding_delete_range (hangul, 1, 0, 0, &range));
  g_assert_false (nimfx_qt_surrounding_delete_range (hangul, 1, -1, -2, &range));

  /* Delete one emoji before cursor in "가😀" (UTF-16 cursor = 3). */
  const QString bmp_then_emoji = QString::fromUtf8 (u8"가😀");
  g_assert_true (nimfx_qt_surrounding_delete_range (bmp_then_emoji, 3, -1, 1, &range));
  g_assert_cmpint (range.replace_from, ==, -2);
  g_assert_cmpint (range.replace_length, ==, 2);

  /* Delete across BMP + non-BMP before cursor in "가😀". */
  g_assert_true (nimfx_qt_surrounding_delete_range (bmp_then_emoji, 3, -2, 2, &range));
  g_assert_cmpint (range.replace_from, ==, -3);
  g_assert_cmpint (range.replace_length, ==, 3);

  /* Delete across cursor in "가😀한" (UTF-16 len = 4, cursor = 1 after '가'). */
  const QString mixed = QString::fromUtf8 (u8"가😀한");
  g_assert_true (nimfx_qt_surrounding_delete_range (mixed, 1, -1, 2, &range));
  g_assert_cmpint (range.replace_from, ==, -1);
  g_assert_cmpint (range.replace_length, ==, 3);

  /* Delete forward from cursor 0 over "😀😀한". */
  const QString two_emoji_hangul = QString::fromUtf8 (u8"😀😀한");
  g_assert_true (nimfx_qt_surrounding_delete_range (two_emoji_hangul, 0, 0, 2, &range));
  g_assert_cmpint (range.replace_from, ==, 0);
  g_assert_cmpint (range.replace_length, ==, 4);

  g_assert_true (nimfx_qt_surrounding_delete_range (two_emoji_hangul, 0, 1, 2, &range));
  g_assert_cmpint (range.replace_from, ==, 2);
  g_assert_cmpint (range.replace_length, ==, 3);

  /* Clamping past both ends. */
  g_assert_true (nimfx_qt_surrounding_delete_range (two_emoji_hangul, 4, -10, 20, &range));
  g_assert_cmpint (range.replace_from, ==, -4);
  g_assert_cmpint (range.replace_length, ==, 5);

  /* Range completely outside text yields false. */
  g_assert_false (nimfx_qt_surrounding_delete_range (two_emoji_hangul, 0, -5, 2, &range));
  g_assert_false (nimfx_qt_surrounding_delete_range (two_emoji_hangul, 5, 1, 2, &range));

  /* Overflow-safe extreme arguments. */
  g_assert_false (nimfx_qt_surrounding_delete_range (two_emoji_hangul, 2, INT_MIN, INT_MAX, &range));
  g_assert_false (nimfx_qt_surrounding_delete_range (two_emoji_hangul, 2, INT_MAX, INT_MAX, &range));

  /* Cursor inside a surrogate pair in "가😀한" (UTF-16 cursor = 2). */
  g_assert_true (nimfx_qt_surrounding_delete_range (mixed, 2, -1, 1, &range));
  g_assert_cmpint (range.replace_from, ==, -2);
  g_assert_cmpint (range.replace_length, ==, 1);

  g_assert_true (nimfx_qt_surrounding_delete_range (mixed, 2, 0, 1, &range));
  g_assert_cmpint (range.replace_from, ==, -1);
  g_assert_cmpint (range.replace_length, ==, 2);

  /* Out-of-range cursor values are clamped to [0, len]. */
  g_assert_true (nimfx_qt_surrounding_delete_range (bmp_then_emoji, 99, -1, 1, &range));
  g_assert_cmpint (range.replace_from, ==, -2);
  g_assert_cmpint (range.replace_length, ==, 2);

  g_assert_true (nimfx_qt_surrounding_delete_range (bmp_then_emoji, -5, 0, 1, &range));
  g_assert_cmpint (range.replace_from, ==, 0);
  g_assert_cmpint (range.replace_length, ==, 1);
}

int
main (int argc, char *argv[])
{
  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/qt6-text/codepoint-to-utf16", test_codepoint_to_utf16_offsets);
  g_test_add_func ("/qt6-text/utf16-to-codepoint", test_utf16_to_codepoint_offsets);
  g_test_add_func ("/qt6-text/lone-and-reversed-surrogates", test_lone_and_reversed_surrogates);
  g_test_add_func ("/qt6-text/surrounding-delete-range", test_surrounding_delete_range);

  return g_test_run ();
}
