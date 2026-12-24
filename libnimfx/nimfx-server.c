/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-server.c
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

#include <glib.h>
#include <glib-object.h>
#include "nimfx-server.h"
#include "nimfx-server-private.h"
#include "nimfx-service.h"
#include <glib/gstdio.h>
#include "nimfx-marshalers-private.h"
#include "nimfx-module-private.h"
#include <string.h>
#include "nimfx-service-ic-private.h"

enum {
  ENGINE_CHANGED,
  ENGINE_STATUS_CHANGED,
  ENGINE_LOADED,
  ENGINE_UNLOADED,
  LAST_SIGNAL
};

static guint nimfx_server_signals[LAST_SIGNAL] = { 0 };
static NimfxServer *_nimfx_server_ = NULL;

G_DEFINE_TYPE_WITH_PRIVATE (NimfxServer, nimfx_server, G_TYPE_OBJECT);

static gint
on_comparing_engine_with_id (NimfxEngine *engine, const gchar *engine_id)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return g_strcmp0 (nimfx_engine_get_id (engine), engine_id);
}

NimfxEngine *
nimfx_server_get_engine_by_id (NimfxServer *server,
                               const gchar *engine_id)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GList *list;

  list = g_list_find_custom (server->priv->engines, engine_id,
                             (GCompareFunc) on_comparing_engine_with_id);
  if (list)
    return list->data;

  return NULL;
}

NimfxEngine *
nimfx_server_get_next_engine (NimfxServer *server, NimfxEngine *engine)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GList *list;

  if (server->priv->engines == NULL)
    return NULL;

  list = g_list_find (server->priv->engines, engine);

  if (list == NULL && engine != NULL)
    list = g_list_find_custom (server->priv->engines, nimfx_engine_get_id (engine),
                               (GCompareFunc) on_comparing_engine_with_id);

  list = g_list_next (list);

  if (list == NULL)
    list = server->priv->engines;

  return list->data;
}

NimfxEngine *
nimfx_server_get_default_engine (NimfxServer *server)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GSettings   *settings;
  gchar       *engine_id;
  NimfxEngine *engine;

  settings  = g_settings_new ("org.nimfx.engines");
  engine_id = g_settings_get_string (settings, "default-engine");
  engine    = nimfx_server_get_engine_by_id (server, engine_id);

  if (G_UNLIKELY (engine == NULL))
  {
    g_settings_reset (settings, "default-engine");
    g_free (engine_id);
    engine_id = g_settings_get_string (settings, "default-engine");
    engine = nimfx_server_get_engine_by_id (server, engine_id);
  }

  g_free (engine_id);
  g_object_unref (settings);

  return engine;
}

/**
 * nimfx_server_get_default:
 *
 * Returns the default #NimfxServer instance.
 *
 * If there is no default server then %NULL is returned.
 *
 * Returns: (transfer none): the default server, or %NULL if server is not
 * running
 */
NimfxServer *
nimfx_server_get_default ()
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return _nimfx_server_;
}

/**
 * nimfx_server_get_preeditable:
 * @server: a #NimfxServer
 *
 * Returns the #NimfxPreeditable instance.
 *
 * If there is no default preeditable then %NULL is returned.
 *
 * Returns: (transfer none): a #NimfxPreeditable, or %NULL
 */
NimfxPreeditable *
nimfx_server_get_preeditable (NimfxServer *server)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return server->priv->preeditable;
}

static void
on_changed_hotkeys (GSettings   *settings,
                    gchar       *key,
                    NimfxServer *server)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  gchar **keys = g_settings_get_strv (settings, key);

  nimfx_key_freev (server->priv->hotkeys);
  server->priv->hotkeys = nimfx_key_newv ((const gchar **) keys);

  g_strfreev (keys);
}

static void
on_use_singleton (G_GNUC_UNUSED GSettings  *settings,
                  G_GNUC_UNUSED gchar      *key,
                  NimfxServer *server)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  server->priv->use_singleton = g_settings_get_boolean (server->priv->settings,
                                                        "use-singleton");
}

static void
on_changed_shortcuts (GSettings   *settings,
                      gchar       *key,
                      NimfxServer *server)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxShortcut *shortcut;
  const gchar   *engine_id;
  gchar         *schema_id;

  g_object_get (settings, "schema-id", &schema_id, NULL);
  if (schema_id && g_str_has_prefix (schema_id, "org.nimfx.engines."))
  {
    engine_id = schema_id + strlen ("org.nimfx.engines.");
    shortcut  = g_hash_table_lookup (server->priv->shortcuts, engine_id);
  }
  else
  {
    shortcut = NULL;
  }

  if (shortcut == NULL)
  {
    g_free (schema_id);
    return;
  }

  if (g_strcmp0 (key, "shortcuts-to-lang") == 0)
  {
    gchar **keys;

    keys = g_settings_get_strv (settings, key);
    nimfx_key_freev (shortcut->to_lang);
    shortcut->to_lang = nimfx_key_newv ((const gchar **) keys);

    g_strfreev (keys);
  }
  else if (g_strcmp0 (key, "shortcuts-to-sys") == 0)
  {
    gchar **keys;

    keys = g_settings_get_strv (settings, key);
    nimfx_key_freev (shortcut->to_sys);
    shortcut->to_sys = nimfx_key_newv ((const gchar **) keys);

    g_strfreev (keys);
  }

  g_free (schema_id);
}

static NimfxShortcut *
nimfx_server_shortcut_new (NimfxServer *server,
                           GSettings   *settings)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GSettingsSchemaSource *source;
  GSettingsSchema       *schema;
  NimfxShortcut         *shortcut;
  gchar                 *schema_id;

  g_object_get (settings, "schema-id", &schema_id, NULL);
  source   = g_settings_schema_source_get_default ();
  schema   = (source && schema_id) ?
             g_settings_schema_source_lookup (source, schema_id, TRUE) : NULL;
  shortcut = g_new0 (NimfxShortcut, 1);

  if (schema && g_settings_schema_has_key (schema, "shortcuts-to-lang"))
  {
    gchar **to_lang;

    to_lang = g_settings_get_strv (settings, "shortcuts-to-lang");
    shortcut->to_lang = nimfx_key_newv ((const gchar **) to_lang);
    g_signal_connect (settings, "changed::shortcuts-to-lang",
                      G_CALLBACK (on_changed_shortcuts), server);

    g_strfreev (to_lang);
  }

  if (schema && g_settings_schema_has_key (schema, "shortcuts-to-sys"))
  {
    gchar **to_sys;

    to_sys = g_settings_get_strv (settings, "shortcuts-to-sys");
    shortcut->to_sys  = nimfx_key_newv ((const gchar **) to_sys);
    g_signal_connect (settings, "changed::shortcuts-to-sys",
                      G_CALLBACK (on_changed_shortcuts), server);

    g_strfreev (to_sys);
  }

  shortcut->settings = settings;

  g_free (schema_id);
  g_clear_pointer (&schema, g_settings_schema_unref);

  return shortcut;
}

static void
nimfx_server_shortcut_free (NimfxShortcut *shortcut)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (shortcut->settings)
    g_object_unref (shortcut->settings);

  if (shortcut->to_lang)
    nimfx_key_freev (shortcut->to_lang);

  if (shortcut->to_sys)
    nimfx_key_freev (shortcut->to_sys);

  g_free (shortcut);
}

static void
nimfx_server_init (NimfxServer *server)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  _nimfx_server_ = server;
  server->priv = nimfx_server_get_instance_private (server);
  server->priv->ics = g_ptr_array_new ();
  server->priv->settings = g_settings_new ("org.nimfx");
  server->priv->use_singleton = g_settings_get_boolean (server->priv->settings,
                                                        "use-singleton");
  server->priv->shortcuts =
    g_hash_table_new_full (g_str_hash, g_str_equal, g_free,
                           (GDestroyNotify) nimfx_server_shortcut_free);
  gchar **hotkeys = g_settings_get_strv (server->priv->settings, "hotkeys");
  server->priv->hotkeys = nimfx_key_newv ((const gchar **) hotkeys);
  g_strfreev (hotkeys);

  /* GLib keeps GTypeModule instances alive once dynamic types are registered
   * and emits a critical if g_object_unref() disposes them. */
  server->priv->modules  = g_hash_table_new_full (g_str_hash, g_str_equal,
                                                  g_free, NULL);
  server->priv->services = g_hash_table_new_full (g_str_hash, g_str_equal,
                                                  g_free, g_object_unref);
}

static void
nimfx_server_dispose (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxServer    *server = NIMFX_SERVER (object);
  GHashTableIter  iter;
  gpointer        service;

  g_clear_weak_pointer (&server->priv->last_focused_im);
  server->priv->last_focused_service = NULL;
  if (server->priv->services)
  {
    g_hash_table_iter_init (&iter, server->priv->services);
    while (g_hash_table_iter_next (&iter, NULL, &service))
      nimfx_service_stop (NIMFX_SERVICE (service));
    g_clear_pointer (&server->priv->services, g_hash_table_unref);
    server->priv->candidatable = NULL;
    server->priv->preeditable = NULL;
  }

  if (server->priv->engines)
  {
    g_list_free_full (server->priv->engines, g_object_unref);
    server->priv->engines = NULL;
  }

  g_clear_object (&server->priv->settings);
  g_clear_pointer (&server->priv->shortcuts, g_hash_table_unref);
  if (_nimfx_server_ == server)
    _nimfx_server_ = NULL;

  G_OBJECT_CLASS (nimfx_server_parent_class)->dispose (object);
}

static void
nimfx_server_finalize (GObject *object)
{
  NimfxServer *server = NIMFX_SERVER (object);

  /* Contexts unregister while services are disposed. */
  g_ptr_array_unref (server->priv->ics);
  g_hash_table_unref (server->priv->modules);
  nimfx_key_freev    (server->priv->hotkeys);

  G_OBJECT_CLASS (nimfx_server_parent_class)->finalize (object);
}

static void
nimfx_server_class_init (NimfxServerClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  G_OBJECT_CLASS (class)->finalize = nimfx_server_finalize;
  G_OBJECT_CLASS (class)->dispose = nimfx_server_dispose;

  /**
   * NimfxServer::engine-changed:
   * @server: a #NimfxServer
   * @engine_id: engine id
   * @icon_name: icon name
   *
   * The #NimfxServer::engine-changed signal is emitted when the engine is
   * changed.
   */
  nimfx_server_signals[ENGINE_CHANGED] =
    g_signal_new (g_intern_static_string ("engine-changed"),
                  G_TYPE_FROM_CLASS (class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (NimfxServerClass, engine_changed),
                  NULL, NULL,
                  nimfx_cclosure_marshal_VOID__STRING_STRING,
                  G_TYPE_NONE, 2,
                  G_TYPE_STRING,
                  G_TYPE_STRING);
  /**
   * NimfxServer::engine-status-changed:
   * @server: a #NimfxServer
   * @engine_id: engine id
   * @icon_name: icon name
   *
   * The #NimfxServer::engine-status-changed signal is emitted when the engine
   * status is changed.
   */
  nimfx_server_signals[ENGINE_STATUS_CHANGED] =
    g_signal_new (g_intern_static_string ("engine-status-changed"),
                  G_TYPE_FROM_CLASS (class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (NimfxServerClass, engine_status_changed),
                  NULL, NULL,
                  nimfx_cclosure_marshal_VOID__STRING_STRING,
                  G_TYPE_NONE, 2,
                  G_TYPE_STRING,
                  G_TYPE_STRING);
  /**
   * NimfxServer::engine-loaded:
   * @server: a #NimfxServer
   * @engine_id: engine id
   *
   * The #NimfxServer::engine-loaded signal is emitted when the engine is loaded.
   */
  nimfx_server_signals[ENGINE_LOADED] =
    g_signal_new (g_intern_static_string ("engine-loaded"),
                  G_TYPE_FROM_CLASS (class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (NimfxServerClass, engine_loaded),
                  NULL, NULL,
                  nimfx_cclosure_marshal_VOID__STRING,
                  G_TYPE_NONE, 1,
                  G_TYPE_STRING);
  /**
   * NimfxServer::engine-unloaded:
   * @server: a #NimfxServer
   * @engine_id: engine id
   *
   * The #NimfxServer::engine-unloaded signal is emitted when the engine is
   * unloaded.
   */
  nimfx_server_signals[ENGINE_UNLOADED] =
    g_signal_new (g_intern_static_string ("engine-unloaded"),
                  G_TYPE_FROM_CLASS (class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (NimfxServerClass, engine_unloaded),
                  NULL, NULL,
                  nimfx_cclosure_marshal_VOID__STRING,
                  G_TYPE_NONE, 1,
                  G_TYPE_STRING);
}

/**
 * nimfx_server_change_engine_by_id:
 * @server: a #NimfxServer
 * @engine_id: engine id
 *
 * Changes the last focused engine to the engine with the given ID.
 */
void
nimfx_server_change_engine_by_id (NimfxServer *server,
                                  const gchar *engine_id)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GHashTableIter  iter;
  gpointer        service;

  g_hash_table_iter_init (&iter, server->priv->services);

  while (g_hash_table_iter_next (&iter, NULL, &service))
  {
    if (!g_strcmp0 (server->priv->last_focused_service,
                    nimfx_service_get_id (service)))
      nimfx_service_change_engine_by_id (service, engine_id);
  }
}

/**
 * nimfx_server_change_engine:
 * @server: a #NimfxServer
 * @engine_id: engine id
 * @method_id: method id
 */
void
nimfx_server_change_engine (NimfxServer *server,
                            const gchar *engine_id,
                            const gchar *method_id)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GHashTableIter  iter;
  gpointer        service;

  g_hash_table_iter_init (&iter, server->priv->services);

  while (g_hash_table_iter_next (&iter, NULL, &service))
  {
    if (!g_strcmp0 (server->priv->last_focused_service,
                    nimfx_service_get_id (service)))
      nimfx_service_change_engine (service, engine_id, method_id);
  }
}

static gint
on_comparison (gconstpointer engine_id_a,
               gconstpointer engine_id_b)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  const gchar           *id_a = *(const gchar *const *) engine_id_a;
  const gchar           *id_b = *(const gchar *const *) engine_id_b;
  GSettingsSchemaSource *source = g_settings_schema_source_get_default ();
  g_autofree gchar      *schema_id_a = g_strdup_printf ("org.nimfx.engines.%s", id_a);
  g_autofree gchar      *schema_id_b = g_strdup_printf ("org.nimfx.engines.%s", id_b);
  g_autoptr(GSettingsSchema) schema_a = source ?
    g_settings_schema_source_lookup (source, schema_id_a, TRUE) : NULL;
  g_autoptr(GSettingsSchema) schema_b = source ?
    g_settings_schema_source_lookup (source, schema_id_b, TRUE) : NULL;
  g_autoptr(GSettings) settings_a = NULL;
  g_autoptr(GSettings) settings_b = NULL;
  g_autofree gchar *schema_name_a = NULL;
  g_autofree gchar *schema_name_b = NULL;

  if (schema_a && g_settings_schema_has_key (schema_a, "hidden-schema-name"))
  {
    settings_a = g_settings_new (schema_id_a);
    schema_name_a = g_settings_get_string (settings_a, "hidden-schema-name");
  }

  if (schema_b && g_settings_schema_has_key (schema_b, "hidden-schema-name"))
  {
    settings_b = g_settings_new (schema_id_b);
    schema_name_b = g_settings_get_string (settings_b, "hidden-schema-name");
  }

  return g_utf8_collate (schema_name_a ? schema_name_a : id_a,
                         schema_name_b ? schema_name_b : id_b);
}

/**
 * nimfx_server_get_loaded_engine_ids:
 * @server: a #NimfxServer
 *
 * The array is %NULL-terminated.
 *
 * Returns: (transfer full): a new %NULL-terminated engine id array
 */
gchar **nimfx_server_get_loaded_engine_ids (NimfxServer *server)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GList       *list;
  const gchar *engine_id;

  GPtrArray *array = g_ptr_array_new ();

  for (list = server->priv->engines; list != NULL; list = list->next)
  {
    engine_id = nimfx_engine_get_id (list->data);
    g_ptr_array_add (array, g_strdup (engine_id));
  }

  g_ptr_array_sort (array, on_comparison);
  g_ptr_array_add (array, NULL);

  return (gchar **) g_ptr_array_free (array, FALSE);
}

NimfxServiceIC *
nimfx_server_get_last_focused_im (NimfxServer *server)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return server->priv->last_focused_im;
}

void
nimfx_server_set_last_focused_im (NimfxServer    *server,
                                  NimfxServiceIC *im)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_set_weak_pointer (&server->priv->last_focused_im, im);
}

static void
nimfx_server_load_service (NimfxServer *server,
                           const gchar *path)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxModule  *module;
  NimfxService *service;

  module = nimfx_module_new (path);

  if (!g_type_module_use (G_TYPE_MODULE (module)))
  {
    g_warning (G_STRLOC ":" "Failed to load module: %s", path);
    g_object_unref (module);
    return;
  }

  service = g_object_new (module->type, NULL);
  g_hash_table_insert (server->priv->services,
                       g_strdup (nimfx_service_get_id (service)), service);

  g_type_module_unuse (G_TYPE_MODULE (module));
}

static void
nimfx_server_load_services (NimfxServer *server)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GDir        *dir;
  GError      *error = NULL;
  const gchar *filename;
  gchar       *path;

  dir = g_dir_open (NIMFX_SERVICE_MODULE_DIR, 0, &error);

  if (error)
  {
    g_warning (G_STRLOC ": %s: %s", G_STRFUNC, error->message);
    g_clear_error (&error);
    return;
  }

  while ((filename = g_dir_read_name (dir)))
  {
    path = g_build_path (G_DIR_SEPARATOR_S, NIMFX_SERVICE_MODULE_DIR, filename, NULL);
    nimfx_server_load_service (server, path);
    g_free (path);
  }

  g_dir_close (dir);
}

static void
nimfx_server_load_engines (NimfxServer *server)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GSettingsSchemaSource  *source; /* do not free */
  gchar                 **schema_ids = NULL;
  GPtrArray              *engine_ids;
  gchar                 **active_engines;
  gint                    i;

  engine_ids = g_ptr_array_new ();
  source = g_settings_schema_source_get_default ();
  if (source)
    g_settings_schema_source_list_schemas (source, TRUE, &schema_ids, NULL);

  for (i = 0; schema_ids && schema_ids[i] != NULL; i++)
  {
    if (g_str_has_prefix (schema_ids[i], "org.nimfx.engines."))
    {
      GSettingsSchema *schema;
      g_autoptr(GSettings) settings = NULL;
      const gchar     *engine_id;
      gboolean         active = TRUE;

      engine_id = schema_ids[i] + strlen ("org.nimfx.engines.");
      schema = g_settings_schema_source_lookup (source, schema_ids[i], TRUE);
      if (!schema)
        continue;
      settings = g_settings_new (schema_ids[i]);

      if (g_settings_schema_has_key (schema, "active-engine"))
        active = g_settings_get_boolean (settings, "active-engine");

      if (active)
      {
        NimfxModule *module;
        NimfxEngine *engine;
        gchar       *path;

        G_GNUC_BEGIN_IGNORE_DEPRECATIONS
        /* Module file names still follow the libtool layout. */
        path = g_module_build_path (NIMFX_MODULE_DIR, engine_id);
        G_GNUC_END_IGNORE_DEPRECATIONS
        module = nimfx_module_new (path);

        if (!g_type_module_use (G_TYPE_MODULE (module)))
        {
          g_warning (G_STRLOC ": Failed to load module: %s", path);

          g_object_unref (module);
          g_free (path);
          g_settings_schema_unref (schema);

          continue;
        }

        g_hash_table_insert (server->priv->modules, g_strdup (engine_id), module);
        engine = g_object_new (module->type, NULL);
        g_type_module_unuse (G_TYPE_MODULE (module));
        server->priv->engines = g_list_prepend (server->priv->engines, engine);
        g_ptr_array_add (engine_ids, g_strdup (engine_id));

        if (g_settings_schema_has_key (schema, "shortcuts-to-lang"))
          g_hash_table_insert (server->priv->shortcuts, g_strdup (engine_id),
                               nimfx_server_shortcut_new (server, g_steal_pointer (&settings)));

        g_free (path);
      }

      g_settings_schema_unref (schema);
    }
  }

  g_strfreev (schema_ids);
  g_ptr_array_add (engine_ids, NULL);
  active_engines = (gchar **) g_ptr_array_free (engine_ids, FALSE);
  g_settings_set_strv (server->priv->settings, "hidden-active-engines",
                       (const gchar *const *) active_engines);
  g_strfreev (active_engines);
}

static void
on_changed_active_engines (GSettings   *settings,
                           gchar       *key,
                           NimfxServer *server)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GSettingsSchemaSource *source;
  gchar **engine_ids;
  gint    i;

  source = g_settings_schema_source_get_default ();
  engine_ids = g_settings_get_strv (settings, key);

  for (i = 0; engine_ids[i]; i++)
  {
    if (!nimfx_server_get_engine_by_id (server, engine_ids[i]))
    {
      GSettingsSchema *schema;
      gchar       *schema_id;
      NimfxEngine *engine;
      NimfxModule *module = g_hash_table_lookup (server->priv->modules, engine_ids[i]);
      guint        index;

      if (!module)
      {
        gchar *path;

        G_GNUC_BEGIN_IGNORE_DEPRECATIONS
        path = g_module_build_path (NIMFX_MODULE_DIR, engine_ids[i]);
        G_GNUC_END_IGNORE_DEPRECATIONS
        module = nimfx_module_new (path);

        if (!g_type_module_use (G_TYPE_MODULE (module)))
        {
          g_warning (G_STRLOC ": Failed to load module: %s", path);

          g_object_unref (module);
          g_free (path);

          continue;
        }

        g_free (path);
        g_hash_table_insert (server->priv->modules, g_strdup (engine_ids[i]), module);
      }
      else if (!g_type_module_use (G_TYPE_MODULE (module)))
      {
        g_warning (G_STRLOC ": Failed to reload module: %s", engine_ids[i]);
        continue;
      }

      engine = g_object_new (module->type, NULL);
      g_type_module_unuse (G_TYPE_MODULE (module));

      server->priv->engines = g_list_prepend (server->priv->engines, engine);

      for (index = 0; index < server->priv->ics->len; index++)
      {
        NimfxServiceIC *ic = g_ptr_array_index (server->priv->ics, index);
        nimfx_service_ic_load_engine (ic, engine_ids[i], server);
      }

      schema_id = g_strdup_printf ("org.nimfx.engines.%s", engine_ids[i]);
      schema = source ? g_settings_schema_source_lookup (source, schema_id, TRUE) : NULL;

      if (schema && g_settings_schema_has_key (schema, "shortcuts-to-lang"))
        g_hash_table_insert (server->priv->shortcuts, g_strdup (engine_ids[i]),
                             nimfx_server_shortcut_new (server, g_settings_new (schema_id)));

      g_signal_emit (server, nimfx_server_signals[ENGINE_LOADED], 0, engine_ids[i]);

      g_free (schema_id);
      g_clear_pointer (&schema, g_settings_schema_unref);
    }
  }

  GList *l = server->priv->engines;

  while (l != NULL)
  {
    const gchar *engine_id = nimfx_engine_get_id (l->data);
    GList       *next      = l->next;

    if (g_strcmp0 (engine_id, "nimfx-system-keyboard") &&
        !g_strv_contains ((const gchar * const *) engine_ids, engine_id))
    {
      NimfxEngine *engine = l->data;
      guint        index;

      g_hash_table_remove (server->priv->shortcuts, engine_id);
      server->priv->engines = g_list_delete_link (server->priv->engines, l);

      for (index = 0; index < server->priv->ics->len; index++)
      {
        NimfxServiceIC *ic = g_ptr_array_index (server->priv->ics, index);
        nimfx_service_ic_unload_engine (ic, engine_id, engine, server);
      }

      g_signal_emit (server, nimfx_server_signals[ENGINE_UNLOADED], 0, engine_id);
      g_object_unref (engine);
    }

    l = next;
  }

  g_strfreev (engine_ids);
}

gboolean
nimfx_server_start (NimfxServer *server)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (NIMFX_IS_SERVER (server), FALSE);

  nimfx_server_load_services (server);

  /* KWin offers input-method-v1 only on this socket. The popups initialize GTK,
   * which would take the socket before the Wayland service connects. */
  gchar *wayland_socket = g_strdup (g_getenv ("WAYLAND_SOCKET"));
  g_unsetenv ("WAYLAND_SOCKET");

  /* Removing from services drops the sole owning reference. */
  server->priv->candidatable = g_hash_table_lookup (server->priv->services,
                                                    "nimfx-candidate");
  if (server->priv->candidatable &&
      !nimfx_service_start (NIMFX_SERVICE (server->priv->candidatable)))
  {
    g_hash_table_remove (server->priv->services, "nimfx-candidate");
    server->priv->candidatable = NULL;
  }

  server->priv->preeditable  = g_hash_table_lookup (server->priv->services,
                                                    "nimfx-preedit-window");
  if (server->priv->preeditable &&
      !nimfx_service_start (NIMFX_SERVICE (server->priv->preeditable)))
  {
    g_hash_table_remove (server->priv->services, "nimfx-preedit-window");
    server->priv->preeditable = NULL;
  }

  if (wayland_socket)
    g_setenv ("WAYLAND_SOCKET", wayland_socket, TRUE);
  g_free (wayland_socket);

  nimfx_server_load_engines (server);

  GHashTableIter iter;
  gpointer       service;

  g_hash_table_iter_init (&iter, server->priv->services);

  while (g_hash_table_iter_next (&iter, NULL, &service))
  {
    if (!g_strcmp0 (nimfx_service_get_id (NIMFX_SERVICE (service)), "nimfx-candidate"))
      continue;
    else if (!g_strcmp0 (nimfx_service_get_id (NIMFX_SERVICE (service)), "nimfx-preedit-window"))
      continue;

    if (!nimfx_service_start (NIMFX_SERVICE (service)))
      g_hash_table_iter_remove (&iter);
  }

  g_signal_connect (server->priv->settings, "changed::hotkeys",
                    G_CALLBACK (on_changed_hotkeys), server);
  g_signal_connect (server->priv->settings, "changed::use-singleton",
                    G_CALLBACK (on_use_singleton), server);
  g_signal_connect (server->priv->settings, "changed::hidden-active-engines",
                    G_CALLBACK (on_changed_active_engines), server);
  return TRUE;
}
