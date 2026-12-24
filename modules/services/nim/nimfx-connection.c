/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-connection.c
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

#include "nimfx-connection.h"
#include "nimfx-events.h"
#include "nimfx-service-ic.h"
#include <string.h>
#include "nimfx-nim-ic.h"

G_DEFINE_TYPE (NimfxConnection, nimfx_connection, G_TYPE_OBJECT);

void
nimfx_connection_change_engine_by_id (NimfxConnection *connection,
                                      const gchar     *engine_id)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_autoptr(NimfxConnection) retained = g_object_ref (connection);
  if (connection->nim == NULL)
    return;
  GObject *ic = g_hash_table_lookup (connection->ics,
                    GUINT_TO_POINTER (connection->nim->last_focused_icid));
  if (ic)
  {
    g_autoptr(GObject) context = g_object_ref (ic);
    nimfx_service_ic_change_engine_by_id (NIMFX_SERVICE_IC (ic), engine_id);
  }
}

void
nimfx_connection_change_engine (NimfxConnection *connection,
                                const gchar     *engine_id,
                                const gchar     *method_id)
{
  g_autoptr(NimfxConnection) retained = g_object_ref (connection);
  if (connection->nim == NULL)
    return;
  GObject *ic = g_hash_table_lookup (connection->ics,
                    GUINT_TO_POINTER (connection->nim->last_focused_icid));
  if (ic)
  {
    g_autoptr(GObject) context = g_object_ref (ic);
    nimfx_service_ic_change_engine (NIMFX_SERVICE_IC (ic), engine_id, method_id);
  }
}

static void
nimfx_connection_init (NimfxConnection *connection)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  connection->result = nimfx_result_new ();
  connection->ics = g_hash_table_new_full (g_direct_hash, g_direct_equal, NULL,
                                           (GDestroyNotify) g_object_unref);
}

static void
nimfx_connection_finalize (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxConnection *connection = NIMFX_CONNECTION (object);

  if (connection->source)
  {
    g_source_destroy (connection->source);
    g_source_unref   (connection->source);
  }

  if (connection->socket_connection)
    g_object_unref (connection->socket_connection);

  g_clear_weak_pointer (&connection->nim);
  nimfx_result_unref (connection->result);
  g_hash_table_unref (connection->ics);

  G_OBJECT_CLASS (nimfx_connection_parent_class)->finalize (object);
}

static void
nimfx_connection_class_init (NimfxConnectionClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GObjectClass *object_class = G_OBJECT_CLASS (class);
  object_class->finalize = nimfx_connection_finalize;
}

NimfxConnection *
nimfx_connection_new ()
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return g_object_new (NIMFX_TYPE_CONNECTION, NULL);
}

guint16
nimfx_connection_get_id (NimfxConnection *connection)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (NIMFX_IS_CONNECTION (connection), 0);

  return connection->id;
}
