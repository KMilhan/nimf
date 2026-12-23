/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimf-candidate-position.h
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

#ifndef __NIMF_CANDIDATE_POSITION_H__
#define __NIMF_CANDIDATE_POSITION_H__

#include "nimf.h"

static inline void
nimf_candidate_compute_position (const NimfRectangle *cursor_area,
                                 gint                 mon_x,
                                 gint                 mon_y,
                                 gint                 mon_w,
                                 gint                 mon_h,
                                 gint                 win_w,
                                 gint                 win_h,
                                 gint                *out_x,
                                 gint                *out_y)
{
  gint x = cursor_area->x;
  gint y = cursor_area->y + cursor_area->height;
  gint max_x = mon_x + mon_w;
  gint max_y = mon_y + mon_h;

  if (x + win_w > max_x)
    x = max_x - win_w;
  if (x < mon_x)
    x = mon_x;

  if (y + win_h > max_y && (cursor_area->y - win_h) >= mon_y)
    y = cursor_area->y - win_h;
  else if (y + win_h > max_y)
    y = max_y - win_h;

  if (y < mon_y)
    y = mon_y;

  *out_x = x;
  *out_y = y;
}

#endif /* __NIMF_CANDIDATE_POSITION_H__ */
