/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-nim-ic.h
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

#ifndef __NIMFX_NIM_IC_H__
#define __NIMFX_NIM_IC_H__

#include <glib-object.h>
#include "nimfx-service-ic.h"
#include "nimfx-connection.h"

G_BEGIN_DECLS

#define NIMFX_TYPE_NIM_IC             (nimfx_nim_ic_get_type ())
#define NIMFX_NIM_IC(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), NIMFX_TYPE_NIM_IC, NimfxNimIC))
#define NIMFX_NIM_IC_CLASS(class)     (G_TYPE_CHECK_CLASS_CAST ((class), NIMFX_TYPE_NIM_IC, NimfxNimICClass))
#define NIMFX_IS_NIM_IC(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), NIMFX_TYPE_NIM_IC))
#define NIMFX_IS_NIM_IC_CLASS(class)  (G_TYPE_CHECK_CLASS_TYPE ((class), NIMFX_TYPE_NIM_IC))
#define NIMFX_NIM_IC_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), NIMFX_TYPE_NIM_IC, NimfxNimICClass))

typedef struct _NimfxNimIC      NimfxNimIC;
typedef struct _NimfxNimICClass NimfxNimICClass;

struct _NimfxNimICClass
{
  NimfxServiceICClass parent_class;
};

struct _NimfxNimIC
{
  NimfxServiceIC parent_instance;
  NimfxConnection *connection;
  guint16          icid;
};

GType       nimfx_nim_ic_get_type (void) G_GNUC_CONST;
NimfxNimIC *nimfx_nim_ic_new      (guint16 icid, NimfxConnection *connection);

G_END_DECLS

#endif /* __NIMFX_NIM_IC_H__ */
