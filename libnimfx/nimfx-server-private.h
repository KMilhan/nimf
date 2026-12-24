/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-server-private.h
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

#ifndef __NIMFX_SERVER_PRIVATE_H__
#define __NIMFX_SERVER_PRIVATE_H__

#include "nimfx-server.h"
#include "nimfx-service-ic.h"

G_BEGIN_DECLS

struct _NimfxServerPrivate
{
  GHashTable     *modules;
  GHashTable     *services;
  GList          *engines;
  NimfxServiceIC *last_focused_im;
  const gchar    *last_focused_service;
  GSettings      *settings;
  NimfxKey      **hotkeys;
  GHashTable     *shortcuts;
  gboolean        use_singleton;
  GPtrArray      *ics;
  /* facilities */
  NimfxCandidatable *candidatable;
  NimfxPreeditable  *preeditable;
};

typedef struct {
  GSettings  *settings;
  NimfxKey  **to_lang;
  NimfxKey  **to_sys;
} NimfxShortcut;

G_END_DECLS

NimfxEngine *nimfx_server_get_default_engine (NimfxServer  *server);
NimfxEngine *nimfx_server_get_next_engine    (NimfxServer  *server,
                                              NimfxEngine  *engine);
NimfxEngine *nimfx_server_get_engine_by_id   (NimfxServer  *server,
                                              const gchar  *engine_id);
gboolean     nimfx_server_start              (NimfxServer  *server);
void         nimfx_server_set_last_focused_im (NimfxServer *server,
                                              NimfxServiceIC *ic);

#endif /* __NIMFX_SERVER_PRIVATE_H__ */

