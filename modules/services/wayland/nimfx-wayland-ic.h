/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*-  */
/*
 * nimfx-wayland-ic.h
 * This file is part of Nimfx.
 *
 * Copyright (C) 2017-2019 Hodong Kim <cogniti@gmail.com>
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

#ifndef __NIMFX_WAYLAND_IC_H__
#define __NIMFX_WAYLAND_IC_H__

#include "nimfx.h"
#include "nimfx-wayland.h"

G_BEGIN_DECLS

#define NIMFX_TYPE_WAYLAND_IC             (nimfx_wayland_ic_get_type ())
#define NIMFX_WAYLAND_IC(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), NIMFX_TYPE_WAYLAND_IC, NimfxWaylandIC))
#define NIMFX_WAYLAND_IC_CLASS(class)     (G_TYPE_CHECK_CLASS_CAST ((class), NIMFX_TYPE_WAYLAND_IC, NimfxWaylandICClass))
#define NIMFX_IS_WAYLAND_IC(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), NIMFX_TYPE_WAYLAND_IC))
#define NIMFX_IS_WAYLAND_IC_CLASS(class)  (G_TYPE_CHECK_CLASS_TYPE ((class), NIMFX_TYPE_WAYLAND_IC))
#define NIMFX_WAYLAND_IC_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), NIMFX_TYPE_WAYLAND_IC, NimfxWaylandICClass))

typedef struct _NimfxWayland NimfxWayland;

typedef struct _NimfxWaylandIC      NimfxWaylandIC;
typedef struct _NimfxWaylandICClass NimfxWaylandICClass;

struct _NimfxWaylandICClass
{
  NimfxServiceICClass parent_class;
};

struct _NimfxWaylandIC
{
  NimfxServiceIC parent_instance;
  NimfxWayland *wayland;

  /* Last preedit from the engine, sent again after a surrounding delete. */
  gchar             *preedit_string;
  NimfxPreeditAttr **preedit_attrs;
  gint               preedit_cursor;
};

GType           nimfx_wayland_ic_get_type (void) G_GNUC_CONST;
NimfxWaylandIC *nimfx_wayland_ic_new      (NimfxWayland *wayland);

G_END_DECLS

#endif /* __NIMFX_WAYLAND_IC_H__ */

