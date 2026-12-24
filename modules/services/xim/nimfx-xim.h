/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-xim.h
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

#ifndef __NIMFX_XIM_H__
#define __NIMFX_XIM_H__

#include "config.h"
#include <nimfx.h>
#include <glib/gi18n.h>
#include <X11/XKBlib.h>
#include "nimfx-xim-ic.h"
#include "IMdkit/Xi18n.h"

G_BEGIN_DECLS

#define NIMFX_TYPE_XIM               (nimfx_xim_get_type ())
#define NIMFX_XIM(object)            (G_TYPE_CHECK_INSTANCE_CAST ((object), NIMFX_TYPE_XIM, NimfxXim))
#define NIMFX_XIM_CLASS(class)       (G_TYPE_CHECK_CLASS_CAST ((class), NIMFX_TYPE_XIM, NimfxXimClass))
#define NIMFX_IS_XIM(object)         (G_TYPE_CHECK_INSTANCE_TYPE ((object), NIMFX_TYPE_XIM))
#define NIMFX_IS_XIM_CLASS(class)    (G_TYPE_CHECK_CLASS_TYPE ((class), NIMFX_TYPE_XIM))
#define NIMFX_XIM_GET_CLASS(object)  (G_TYPE_INSTANCE_GET_CLASS ((object), NIMFX_TYPE_XIM, NimfxXimClass))

typedef struct _NimfxXim      NimfxXim;
typedef struct _NimfxXimClass NimfxXimClass;

struct _NimfxXim
{
  NimfxService parent_instance;

  GSource    *xevent_source;
  gchar      *id;
  GHashTable *ics;
  guint16     next_icid;
  guint16     last_focused_icid;
  gboolean    active;

  Display     *display;
  Window       im_window;
  XIMStyles    im_styles;
  CARD32       im_event_mask;
  Atom         _xconnect;
  Atom         _protocol;
  Bool         sync;
  Xi18nAddressRec address;
  CARD8        byte_order;
};

struct _NimfxXimClass
{
  NimfxServiceClass parent_class;
};

GType nimfx_xim_get_type (void) G_GNUC_CONST;

G_END_DECLS

#endif /* __NIMFX_XIM_H__ */
