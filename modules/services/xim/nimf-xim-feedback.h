/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimf-xim-feedback.h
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

#ifndef __NIMF_XIM_FEEDBACK_H__
#define __NIMF_XIM_FEEDBACK_H__

#include <X11/Xlib.h>
#include <nimf.h>

static inline void
nimf_xim_fill_feedback (XIMFeedback      *feedback,
                        guint             len,
                        NimfPreeditAttr **attrs)
{
  for (gint i = 0; attrs && attrs[i]; i++)
  {
    guint start = MIN (attrs[i]->start_index, len);
    guint end   = MIN (attrs[i]->end_index, len);

    if (end <= start)
      continue;

    switch (attrs[i]->type)
    {
      case NIMF_PREEDIT_ATTR_HIGHLIGHT:
        for (guint j = start; j < end; j++)
          feedback[j] |= XIMHighlight;
        break;
      case NIMF_PREEDIT_ATTR_UNDERLINE:
        for (guint j = start; j < end; j++)
          feedback[j] |= XIMUnderline;
        break;
      default:
        break;
    }
  }
}

#endif /* __NIMF_XIM_FEEDBACK_H__ */
