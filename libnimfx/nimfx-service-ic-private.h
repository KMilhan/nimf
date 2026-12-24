/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-service-ic-private.h
 * This file is part of Nimfx.
 *
 * Copyright (C) 2019 Hodong Kim <cogniti@gmail.com>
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

#ifndef __NIMFX_SERVICE_IC_PRIVATE_H__
#define __NIMFX_SERVICE_IC_PRIVATE_H__

#include "nimfx-service-ic.h"

G_BEGIN_DECLS

extern void
nimfx_service_ic_load_engine (NimfxServiceIC *ic,
                              const gchar    *engine_id,
                              NimfxServer    *server);
extern void
nimfx_service_ic_unload_engine (NimfxServiceIC *ic,
                                const gchar    *engine_id,
                                NimfxEngine    *signleton_engine_to_be_deleted,
                                NimfxServer    *server);

G_END_DECLS

#endif /* __NIMFX_SERVICE_IC_PRIVATE_H__ */
