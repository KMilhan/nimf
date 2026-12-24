/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-nim.h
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

#ifndef __NIMFX_NIM_H__
#define __NIMFX_NIM_H__

#include "config.h"
#include <nimfx.h>
#include <glib/gi18n.h>

G_BEGIN_DECLS

#define NIMFX_TYPE_NIM               (nimfx_nim_get_type ())
#define NIMFX_NIM(object)            (G_TYPE_CHECK_INSTANCE_CAST ((object), NIMFX_TYPE_NIM, NimfxNim))
#define NIMFX_NIM_CLASS(class)       (G_TYPE_CHECK_CLASS_CAST ((class), NIMFX_TYPE_NIM, NimfxNimClass))
#define NIMFX_IS_NIM(object)         (G_TYPE_CHECK_INSTANCE_TYPE ((object), NIMFX_TYPE_NIM))
#define NIMFX_IS_NIM_CLASS(class)    (G_TYPE_CHECK_CLASS_TYPE ((class), NIMFX_TYPE_NIM))
#define NIMFX_NIM_GET_CLASS(object)  (G_TYPE_INSTANCE_GET_CLASS ((object), NIMFX_TYPE_NIM, NimfxNimClass))

typedef struct _NimfxNim      NimfxNim;
typedef struct _NimfxNimClass NimfxNimClass;

struct _NimfxNim
{
  NimfxService parent_instance;

  gchar          *id;
  gboolean        active;
  GHashTable     *connections;
  guint16         next_id;
  guint16         last_focused_conn_id;
  guint16         last_focused_icid;
  GSocketService *service;
};

struct _NimfxNimClass
{
  NimfxServiceClass parent_class;
};

GType nimfx_nim_get_type (void) G_GNUC_CONST;

G_END_DECLS

#endif /* __NIMFX_NIM_H__ */
