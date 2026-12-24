/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-service.h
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

#ifndef __NIMFX_SERVICE_H__
#define __NIMFX_SERVICE_H__

#if !defined (__NIMFX_H_INSIDE__) && !defined (NIMFX_COMPILATION)
#error "Only <nimfx.h> can be included directly."
#endif

#include <glib-object.h>

G_BEGIN_DECLS

#define NIMFX_TYPE_SERVICE             (nimfx_service_get_type ())
#define NIMFX_SERVICE(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), NIMFX_TYPE_SERVICE, NimfxService))
#define NIMFX_SERVICE_CLASS(class)     (G_TYPE_CHECK_CLASS_CAST ((class), NIMFX_TYPE_SERVICE, NimfxServiceClass))
#define NIMFX_IS_SERVICE(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), NIMFX_TYPE_SERVICE))
#define NIMFX_SERVICE_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), NIMFX_TYPE_SERVICE, NimfxServiceClass))

typedef struct _NimfxService       NimfxService;
typedef struct _NimfxServiceClass  NimfxServiceClass;

struct _NimfxService
{
  GObject parent_instance;
};

/**
 * NimfxServiceClass:
 * @get_id: Returns a service id.
 * @start: Starts a service.
 * @stop: Stops a service.
 * @is_active: Whether a service is active or not
 * @change_engine_by_id: Changes an engine by engine id.
 * @change_engine: Changes an engine with engine id and method id.
 */
struct _NimfxServiceClass
{
  /*< private >*/
  GObjectClass parent_class;

  /*< public >*/
  /* Virtual functions */
  const gchar * (* get_id)              (NimfxService *service);
  gboolean      (* start)               (NimfxService *service);
  void          (* stop)                (NimfxService *service);
  gboolean      (* is_active)           (NimfxService *service);
  void          (* change_engine_by_id) (NimfxService *service,
                                         const gchar *engine_id);
  void          (* change_engine)       (NimfxService *service,
                                         const gchar *engine_id,
                                         const gchar *method_id);
};

GType        nimfx_service_get_type            (void) G_GNUC_CONST;
gboolean     nimfx_service_start               (NimfxService *service);
void         nimfx_service_stop                (NimfxService *service);
gboolean     nimfx_service_is_active           (NimfxService *service);
const gchar *nimfx_service_get_id              (NimfxService *service);
void         nimfx_service_change_engine_by_id (NimfxService *service,
                                                const gchar *engine_id);
void         nimfx_service_change_engine       (NimfxService *service,
                                                const gchar *engine_id,
                                                const gchar *method_id);

G_END_DECLS

#endif /* __NIMFX_SERVICE_H__ */
