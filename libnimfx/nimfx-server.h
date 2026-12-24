/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-server.h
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

#ifndef __NIMFX_SERVER_H__
#define __NIMFX_SERVER_H__

#include <glib-object.h>
#include <gio/gio.h>
#include "nimfx-preeditable.h"

G_BEGIN_DECLS

#define NIMFX_TYPE_SERVER             (nimfx_server_get_type ())
#define NIMFX_SERVER(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), NIMFX_TYPE_SERVER, NimfxServer))
#define NIMFX_SERVER_CLASS(class)     (G_TYPE_CHECK_CLASS_CAST ((class), NIMFX_TYPE_SERVER, NimfxServerClass))
#define NIMFX_IS_SERVER(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), NIMFX_TYPE_SERVER))
#define NIMFX_SERVER_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), NIMFX_TYPE_SERVER, NimfxServerClass))

typedef struct _NimfxServer        NimfxServer;
typedef struct _NimfxServerClass   NimfxServerClass;
typedef struct _NimfxServerPrivate NimfxServerPrivate;

struct _NimfxServer
{
  GObject parent_instance;
  NimfxServerPrivate *priv;
};

struct _NimfxServerClass
{
  /*< private >*/
  GObjectClass parent_class;

  /*< public >*/
  /* Signals */
  void (* engine_changed)        (NimfxServer *server,
                                  const gchar *engine_id,
                                  const gchar *icon_name);
  void (* engine_status_changed) (NimfxServer *server,
                                  const gchar *engine_id,
                                  const gchar *icon_name);
  void (* engine_loaded)         (NimfxServer *server,
                                  const gchar *engine_id);
  void (* engine_unloaded)       (NimfxServer *server,
                                  const gchar *engine_id);
};

GType             nimfx_server_get_type              (void) G_GNUC_CONST;
void              nimfx_server_change_engine_by_id   (NimfxServer  *server,
                                                      const gchar  *engine_id);
void              nimfx_server_change_engine         (NimfxServer  *server,
                                                      const gchar  *engine_id,
                                                      const gchar  *method_id);
gchar           **nimfx_server_get_loaded_engine_ids (NimfxServer  *server);
NimfxServer      *nimfx_server_get_default           (void);
NimfxPreeditable *nimfx_server_get_preeditable       (NimfxServer   *server);

G_END_DECLS

#endif /* __NIMFX_SERVER_H__ */
