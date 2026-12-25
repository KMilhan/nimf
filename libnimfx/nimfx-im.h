/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-im.h
 * This file is part of Nimfx.
 *
 * Copyright (C) 2015-2019 Hodong Kim <cogniti@gmail.com>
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

#ifndef __NIMFX_IM_H__
#define __NIMFX_IM_H__

#if !defined (__NIMFX_H_INSIDE__) && !defined (NIMFX_COMPILATION)
#error "Only <nimfx.h> can be included directly."
#endif

#include <glib-object.h>
#include "nimfx-events.h"
#include "nimfx-types.h"

G_BEGIN_DECLS

#define NIMFX_TYPE_IM             (nimfx_im_get_type ())
#define NIMFX_IM(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), NIMFX_TYPE_IM, NimfxIM))
#define NIMFX_IM_CLASS(klass)     (G_TYPE_CHECK_CLASS_CAST ((klass), NIMFX_TYPE_IM, NimfxIMClass))
#define NIMFX_IS_IM(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), NIMFX_TYPE_IM))
#define NIMFX_IM_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), NIMFX_TYPE_IM, NimfxIMClass))

typedef struct _NimfxIM        NimfxIM;
typedef struct _NimfxIMClass   NimfxIMClass;
typedef struct _NimfxIMPrivate NimfxIMPrivate;

struct _NimfxIM
{
  GObject parent_instance;
  NimfxIMPrivate *priv;
};

struct _NimfxIMClass
{
  /*< private >*/
  GObjectClass parent_class;

  /*< public >*/
  /* Signals */
  void     (*preedit_start)        (NimfxIM *im);
  void     (*preedit_end)          (NimfxIM *im);
  void     (*preedit_changed)      (NimfxIM *im);
  void     (*commit)               (NimfxIM *im, const gchar *text);
  gboolean (*retrieve_surrounding) (NimfxIM *im);
  gboolean (*delete_surrounding)   (NimfxIM *im,
                                    gint     offset,
                                    gint     n_chars);
  void     (*beep)                 (NimfxIM *im);
};

GType     nimfx_im_get_type                (void) G_GNUC_CONST;
NimfxIM  *nimfx_im_new                     (void);
void      nimfx_im_focus_in                (NimfxIM              *im);
void      nimfx_im_focus_out               (NimfxIM              *im);
void      nimfx_im_reset                   (NimfxIM              *im);
gboolean  nimfx_im_filter_event            (NimfxIM              *im,
                                            NimfxEvent           *event);
void      nimfx_im_get_preedit_string      (NimfxIM              *im,
                                            gchar               **str,
                                            NimfxPreeditAttr   ***attrs,
                                            gint                 *cursor_pos);
void      nimfx_im_set_cursor_location     (NimfxIM              *im,
                                            const NimfxRectangle *area);
void      nimfx_im_set_use_preedit         (NimfxIM              *im,
                                            gboolean              use_preedit);
void      nimfx_im_set_password_mode       (NimfxIM              *im,
                                            gboolean              password_mode);
void      nimfx_im_set_surrounding         (NimfxIM              *im,
                                            const char           *text,
                                            gint                  len,
                                            gint                  cursor_index);

G_END_DECLS

#endif /* __NIMFX_IM_H__ */
