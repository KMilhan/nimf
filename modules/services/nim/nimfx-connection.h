/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-connection.h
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

#ifndef __NIMFX_CONNECTION_H__
#define __NIMFX_CONNECTION_H__

#include <glib-object.h>
#include "nimfx-nim.h"
#include "nimfx-message-private.h"

G_BEGIN_DECLS

#define NIMFX_TYPE_CONNECTION             (nimfx_connection_get_type ())
#define NIMFX_CONNECTION(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), NIMFX_TYPE_CONNECTION, NimfxConnection))
#define NIMFX_CONNECTION_CLASS(class)     (G_TYPE_CHECK_CLASS_CAST ((class), NIMFX_TYPE_CONNECTION, NimfxConnectionClass))
#define NIMFX_IS_CONNECTION(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), NIMFX_TYPE_CONNECTION))
#define NIMFX_IS_CONNECTION_CLASS(class)  (G_TYPE_CHECK_CLASS_TYPE ((class), NIMFX_TYPE_CONNECTION))
#define NIMFX_CONNECTION_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), NIMFX_TYPE_CONNECTION, NimfxConnectionClass))

typedef struct _NimfxConnection      NimfxConnection;
typedef struct _NimfxConnectionClass NimfxConnectionClass;

struct _NimfxConnection
{
  GObject parent_instance;

  guint16            id;
  NimfxNim          *nim;
  GSocket           *socket;
  NimfxResult       *result;
  GSource           *source;
  GSocketConnection *socket_connection;
  GHashTable        *ics;
};

struct _NimfxConnectionClass
{
  GObjectClass parent_class;
};

GType            nimfx_connection_get_type         (void) G_GNUC_CONST;
NimfxConnection *nimfx_connection_new              (void);
guint16          nimfx_connection_get_id           (NimfxConnection  *connection);
void             nimfx_connection_change_engine_by_id
                                                 (NimfxConnection    *connection,
                                                  const gchar        *engine_id);
void             nimfx_connection_change_engine    (NimfxConnection  *connection,
                                                    const gchar      *engine_id,
                                                    const gchar      *method_id);
G_DEFINE_AUTOPTR_CLEANUP_FUNC (NimfxConnection, g_object_unref)
G_END_DECLS

#endif /* __NIMFX_CONNECTION_H__ */
