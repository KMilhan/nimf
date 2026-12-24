/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-service.c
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

#include "nimfx-service.h"

G_DEFINE_ABSTRACT_TYPE (NimfxService, nimfx_service, G_TYPE_OBJECT);

enum
{
  PROP_0,
  PROP_SERVER
};

static void
nimfx_service_init (G_GNUC_UNUSED NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

static void
nimfx_service_finalize (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  G_OBJECT_CLASS (nimfx_service_parent_class)->finalize (object);
}

/**
 * nimfx_service_get_id:
 * @service: a #NimfxService
 *
 * Gets the ID of a @service.
 *
 * Returns: the ID of a service
 */
const gchar *
nimfx_service_get_id (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxServiceClass *class = NIMFX_SERVICE_GET_CLASS (service);

  if (class->get_id (service))
    return class->get_id (service);
  else
    g_error (G_STRLOC ": %s: You should implement your_service_get_id ()",
             G_STRFUNC);

  return NULL;
}

/**
 * nimfx_service_start:
 * @service: a #NimfxService
 *
 * Starts @service.
 *
 * Returns: %TRUE if a service is started.
 */
gboolean
nimfx_service_start (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxServiceClass *class = NIMFX_SERVICE_GET_CLASS (service);

  if (class->start)
    return class->start (service);
  else
    return FALSE;
}

/**
 * nimfx_service_stop:
 * @service: a #NimfxService
 *
 * Stops a @service.
 */
void
nimfx_service_stop (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxServiceClass *class = NIMFX_SERVICE_GET_CLASS (service);

  if (class->stop)
    class->stop (service);
}

/**
 * nimfx_service_is_active:
 * @service: a #NimfxService
 *
 * Returns: %TRUE if a service is active
 */
gboolean
nimfx_service_is_active (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxServiceClass *class = NIMFX_SERVICE_GET_CLASS (service);

  if (class->is_active)
    return class->is_active (service);
  else
    g_error (G_STRLOC ": %s: You should implement your_service_is_active ()",
             G_STRFUNC);

  return FALSE;
}

/**
 * nimfx_service_change_engine_by_id:
 * @service: a #NimfxService
 * @engine_id: engine id
 */
void
nimfx_service_change_engine_by_id (NimfxService *service,
                                   const gchar *engine_id)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxServiceClass *class = NIMFX_SERVICE_GET_CLASS (service);

  if (class->change_engine_by_id)
    class->change_engine_by_id (service, engine_id);
}

/**
 * nimfx_service_change_engine:
 * @service: a #NimfxService
 * @engine_id: engine id
 * @method_id: method id
 */
void
nimfx_service_change_engine (NimfxService *service,
                             const gchar *engine_id,
                             const gchar *method_id)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxServiceClass *class = NIMFX_SERVICE_GET_CLASS (service);

  if (class->change_engine)
    class->change_engine (service, engine_id, method_id);
}

static void
nimfx_service_class_init (NimfxServiceClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  G_OBJECT_CLASS (class)->finalize = nimfx_service_finalize;
}
