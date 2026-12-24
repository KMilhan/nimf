/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*-  */
/*
 * nimfx-module-private.h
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

#ifndef __NIMFX_MODULE_H__
#define __NIMFX_MODULE_H__

#if !defined (__NIMFX_H_INSIDE__) && !defined (NIMFX_COMPILATION)
#error "Only <nimfx.h> can be included directly."
#endif

#include <glib-object.h>
#include <gmodule.h>
#include "nimfx-engine.h"

G_BEGIN_DECLS

#define NIMFX_TYPE_MODULE             (nimfx_module_get_type ())
#define NIMFX_MODULE(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), NIMFX_TYPE_MODULE, NimfxModule))
#define NIMFX_MODULE_CLASS(klass)     (G_TYPE_CHECK_CLASS_CAST ((klass), NIMFX_TYPE_MODULE, NimfxModuleClass))
#define NIMFX_IS_MODULE(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), NIMFX_TYPE_MODULE))
#define NIMFX_IS_MODULE_CLASS(klass)  (G_TYPE_CHECK_CLASS_TYPE ((klass), NIMFX_TYPE_MODULE))
#define NIMFX_MODULE_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), NIMFX_TYPE_MODULE, NimfxModuleClass))

typedef struct _NimfxModule      NimfxModule;
typedef struct _NimfxModuleClass NimfxModuleClass;

struct _NimfxModule
{
  GTypeModule parent_instance;

  gchar   *path;
  GModule *library;
  GType    type;
};

struct _NimfxModuleClass
{
  GTypeModuleClass parent_class;
};

GType        nimfx_module_get_type (void) G_GNUC_CONST;
NimfxModule *nimfx_module_new      (const gchar *path);

G_END_DECLS

#endif /* __NIMFX_MODULE_H__ */
