/* -*- Mode: C++; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-qt-text.h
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

#ifndef NIMFX_QT_TEXT_H
#define NIMFX_QT_TEXT_H

#include <QString>
#include <QtGlobal>
#include <algorithm>
#include <climits>
#include <cstddef>

struct NimfxQtUtf16Range
{
  int replace_from;
  int replace_length;
};

static inline int
nimfx_qt_clamped_length (const QString &text)
{
  const std::ptrdiff_t len = static_cast<std::ptrdiff_t> (text.size ());

  if (len <= 0)
    return 0;

  return len > INT_MAX ? INT_MAX : static_cast<int> (len);
}

static inline bool
nimfx_qt_is_surrogate_pair (const QChar *data, int len, int index)
{
  return index >= 0 &&
         len - index >= 2 &&
         data[index].isHighSurrogate () &&
         data[index + 1].isLowSurrogate ();
}

/* Converts a Nimfx Unicode codepoint offset into a clamped UTF-16 offset. */
static inline int
nimfx_qt_codepoint_to_utf16_offset (const QString &text, int codepoint_offset)
{
  if (codepoint_offset <= 0)
    return 0;

  const int    len  = nimfx_qt_clamped_length (text);
  const QChar *data = text.constData ();
  int          utf16_pos = 0;
  int          cp_pos    = 0;

  while (utf16_pos < len && cp_pos < codepoint_offset)
  {
    utf16_pos += nimfx_qt_is_surrogate_pair (data, len, utf16_pos) ? 2 : 1;
    cp_pos++;
  }

  return utf16_pos;
}

/* Converts a UTF-16 offset into a Unicode codepoint offset.
 * An offset inside a valid surrogate pair stops before that pair. */
static inline int
nimfx_qt_utf16_to_codepoint_offset (const QString &text, int utf16_offset)
{
  if (utf16_offset <= 0)
    return 0;

  const int    len    = nimfx_qt_clamped_length (text);
  const int    target = std::min (utf16_offset, len);
  const QChar *data   = text.constData ();
  int          utf16_pos = 0;
  int          cp_pos    = 0;

  while (utf16_pos < target)
  {
    if (nimfx_qt_is_surrogate_pair (data, len, utf16_pos))
    {
      if (utf16_pos + 2 > target)
        break;
      utf16_pos += 2;
    }
    else
    {
      utf16_pos += 1;
    }

    cp_pos++;
  }

  return cp_pos;
}

/* Converts Nimfx codepoint (offset, n_chars) relative to cursor_utf16 into
 * clamped UTF-16 (replace_from, replace_length) for QInputMethodEvent. */
static inline bool
nimfx_qt_surrounding_delete_range (const QString    &text,
                                   int                cursor_utf16,
                                   int                offset_chars,
                                   int                n_chars,
                                   NimfxQtUtf16Range *range)
{
  if (!range || n_chars <= 0)
    return false;

  const int text_len             = nimfx_qt_clamped_length (text);
  const int clamped_cursor_utf16 = std::max (0, std::min (cursor_utf16, text_len));
  const int cursor_cp            = nimfx_qt_utf16_to_codepoint_offset (text, clamped_cursor_utf16);
  const int total_cp             = nimfx_qt_utf16_to_codepoint_offset (text, text_len);

  const long long raw_start = static_cast<long long> (cursor_cp) + offset_chars;
  const long long raw_end   = raw_start + n_chars;

  const long long clamped_start = std::max<long long> (0, std::min<long long> (raw_start, total_cp));
  const long long clamped_end   = std::max<long long> (0, std::min<long long> (raw_end, total_cp));

  if (clamped_end <= clamped_start)
    return false;

  const int start_utf16 = nimfx_qt_codepoint_to_utf16_offset (text, static_cast<int> (clamped_start));
  const int end_utf16   = nimfx_qt_codepoint_to_utf16_offset (text, static_cast<int> (clamped_end));

  if (end_utf16 <= start_utf16)
    return false;

  range->replace_from   = start_utf16 - clamped_cursor_utf16;
  range->replace_length = end_utf16 - start_utf16;
  return true;
}

#endif /* NIMFX_QT_TEXT_H */
