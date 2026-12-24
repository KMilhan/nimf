/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-xim-ic.h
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

#ifndef __NIMFX_XIM_IC_H__
#define __NIMFX_XIM_IC_H__

#include <glib-object.h>
#include "nimfx.h"
#include "IMdkit/Xi18n.h"
#include "nimfx-xim.h"

G_BEGIN_DECLS

#define NIMFX_TYPE_XIM_IC             (nimfx_xim_ic_get_type ())
#define NIMFX_XIM_IC(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), NIMFX_TYPE_XIM_IC, NimfxXimIC))
#define NIMFX_XIM_IC_CLASS(class)     (G_TYPE_CHECK_CLASS_CAST ((class), NIMFX_TYPE_XIM_IC, NimfxXimICClass))
#define NIMFX_IS_XIM_IC(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), NIMFX_TYPE_XIM_IC))
#define NIMFX_IS_XIM_IC_CLASS(class)  (G_TYPE_CHECK_CLASS_TYPE ((class), NIMFX_TYPE_XIM_IC))
#define NIMFX_XIM_IC_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), NIMFX_TYPE_XIM_IC, NimfxXimICClass))

typedef struct _NimfxXim        NimfxXim;
typedef struct _NimfxXimIC      NimfxXimIC;
typedef struct _NimfxXimICClass NimfxXimICClass;

struct _NimfxXimICClass
{
  NimfxServiceICClass parent_class;
};

struct _NimfxXimIC
{
  NimfxServiceIC parent_instance;
  guint16    connect_id;
  guint16    icid;
  gint       prev_preedit_length;
  CARD32     input_style;
  Window     client_window;
  Window     focus_window;
  NimfxXim  *xim;
};

GType       nimfx_xim_ic_get_type (void) G_GNUC_CONST;
NimfxXimIC *nimfx_xim_ic_new      (NimfxXim *xim,
                                   guint16   connect_id,
                                   guint16   icid);
void        nimfx_xim_ic_set_cursor_location (NimfxXimIC  *xic,
                                              gint         x,
                                              gint         y);

G_END_DECLS

#endif /* __NIMFX_XIM_IC_H__ */

