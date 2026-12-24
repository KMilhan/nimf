/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-settings-helpers.h
 * This file is part of Nimfx.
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

#ifndef __NIMFX_SETTINGS_HELPERS_H__
#define __NIMFX_SETTINGS_HELPERS_H__

#include <gio/gio.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <libintl.h>
#include <string.h>

#define NIMFX_SETTINGS_ENGINE_SCHEMA_PREFIX "org.nimfx.engines."
#define NIMFX_SETTINGS_XKB_DOMAIN           "xkeyboard-config"

static inline gboolean
nimfx_settings_str_equal (gconstpointer a, gconstpointer b)
{
  return g_strcmp0 ((const gchar *) a, (const gchar *) b) == 0;
}

static inline GSettingsSchema *
nimfx_settings_lookup_schema_with_fallback (GSettingsSchemaSource *source,
                                            const gchar           *schema_id)
{
  GSettingsSchema *schema = NULL;
  const gchar     *xdg_data_dirs;
  gchar          **data_dirs;

  if (schema_id == NULL || *schema_id == '\0')
    return NULL;

  if (source != NULL)
  {
    schema = g_settings_schema_source_lookup (source, schema_id, FALSE);
    if (schema != NULL)
      return schema;
  }

  xdg_data_dirs = g_getenv ("XDG_DATA_DIRS");
  if (xdg_data_dirs == NULL)
    xdg_data_dirs = "/usr/local/share:/usr/share";

  data_dirs = g_strsplit (xdg_data_dirs, ":", -1);
  for (gint i = 0; data_dirs[i] != NULL && schema == NULL; i++)
  {
    gchar *schema_dir;

    if (data_dirs[i][0] == '\0')
      continue;

    schema_dir = g_build_filename (data_dirs[i], "glib-2.0", "schemas", NULL);
    if (g_file_test (schema_dir, G_FILE_TEST_IS_DIR))
    {
      GSettingsSchemaSource *additional_source;
      GError                *error = NULL;

      additional_source = g_settings_schema_source_new_from_directory (schema_dir,
                                                                       source,
                                                                       FALSE,
                                                                       &error);
      if (additional_source != NULL)
      {
        schema = g_settings_schema_source_lookup (additional_source, schema_id, FALSE);
        g_settings_schema_source_unref (additional_source);
      }
      else if (error != NULL)
      {
        g_debug ("Failed to load schema source from %s: %s", schema_dir, error->message);
        g_error_free (error);
      }
    }
    g_free (schema_dir);
  }
  g_strfreev (data_dirs);

  return schema;
}

static inline gboolean
nimfx_settings_dir_has_schema (const gchar *data_dir,
                               const gchar *schema_id)
{
  gchar                 *schema_dir;
  GSettingsSchemaSource *source;
  GSettingsSchema       *schema;
  gboolean               found = FALSE;

  if (data_dir == NULL || *data_dir == '\0')
    return FALSE;

  schema_dir = g_build_filename (data_dir, "glib-2.0", "schemas", NULL);
  source = g_settings_schema_source_new_from_directory (schema_dir, NULL, FALSE, NULL);
  g_free (schema_dir);

  if (source == NULL)
    return FALSE;

  schema = g_settings_schema_source_lookup (source, schema_id, FALSE);
  if (schema != NULL)
  {
    found = TRUE;
    g_settings_schema_unref (schema);
  }

  g_settings_schema_source_unref (source);
  return found;
}

/* Probe XDG dirs directly so GLib does not cache the default source before
 * main() decides whether to set GSETTINGS_SCHEMA_DIR. */
static inline gboolean
nimfx_settings_default_dirs_have_schema (const gchar *schema_id)
{
  const gchar *const *system_dirs;

  if (schema_id == NULL || *schema_id == '\0')
    return FALSE;

  if (nimfx_settings_dir_has_schema (g_get_user_data_dir (), schema_id))
    return TRUE;

  system_dirs = g_get_system_data_dirs ();
  for (gint i = 0; system_dirs != NULL && system_dirs[i] != NULL; i++)
  {
    if (nimfx_settings_dir_has_schema (system_dirs[i], schema_id))
      return TRUE;
  }

  return FALSE;
}

static inline gchar **
nimfx_settings_update_active_engines_strv (const gchar *const *current,
                                           const gchar        *engine_id,
                                           gboolean            active)
{
  GPtrArray *engine_ids = g_ptr_array_new_with_free_func (g_free);

  for (gint i = 0; current != NULL && current[i] != NULL; i++)
  {
    const gchar *entry = current[i];

    /* Skip empty placeholder defaults (e.g. ['']) and deduplicate entries. */
    if (*entry == '\0')
      continue;
    if (!active && engine_id != NULL && g_strcmp0 (entry, engine_id) == 0)
      continue;
    if (!g_ptr_array_find_with_equal_func (engine_ids, entry, nimfx_settings_str_equal, NULL))
      g_ptr_array_add (engine_ids, g_strdup (entry));
  }

  if (active && engine_id != NULL && *engine_id != '\0')
  {
    if (!g_ptr_array_find_with_equal_func (engine_ids, engine_id, nimfx_settings_str_equal, NULL))
      g_ptr_array_add (engine_ids, g_strdup (engine_id));
  }

  g_ptr_array_add (engine_ids, NULL);
  return (gchar **) g_ptr_array_free (engine_ids, FALSE);
}

static inline gboolean
nimfx_settings_set_engine_active (const gchar *schema_id,
                                  const gchar *engine_id,
                                  gboolean     active)
{
  GSettingsSchemaSource *source;
  GSettingsSchema       *schema;
  GSettingsSchema       *nimfx_schema;
  GSettings             *gsettings;

  if (schema_id == NULL || *schema_id == '\0')
    return FALSE;

  if ((engine_id == NULL || *engine_id == '\0') &&
      g_str_has_prefix (schema_id, NIMFX_SETTINGS_ENGINE_SCHEMA_PREFIX))
    engine_id = schema_id + strlen (NIMFX_SETTINGS_ENGINE_SCHEMA_PREFIX);

  source = g_settings_schema_source_get_default ();
  schema = nimfx_settings_lookup_schema_with_fallback (source, schema_id);
  if (schema == NULL)
  {
    g_warning ("Schema '%s' is not installed, skipping activation toggle", schema_id);
    return FALSE;
  }

  if (!g_settings_schema_has_key (schema, "active-engine"))
  {
    g_settings_schema_unref (schema);
    return FALSE;
  }

  gsettings = g_settings_new_full (schema, NULL, NULL);
  if (g_settings_get_boolean (gsettings, "active-engine") == active)
  {
    g_object_unref (gsettings);
    g_settings_schema_unref (schema);
    return FALSE;
  }

  nimfx_schema = nimfx_settings_lookup_schema_with_fallback (source, "org.nimfx");
  if (nimfx_schema != NULL)
  {
    GSettings *nimfx_settings = g_settings_new_full (nimfx_schema, NULL, NULL);
    gchar    **current = g_settings_get_strv (nimfx_settings, "hidden-active-engines");
    gchar    **updated = nimfx_settings_update_active_engines_strv ((const gchar *const *) current,
                                                                    engine_id,
                                                                    active);

    g_settings_set_strv (nimfx_settings, "hidden-active-engines",
                         (const gchar *const *) updated);

    g_strfreev (updated);
    g_strfreev (current);
    g_object_unref (nimfx_settings);
    g_settings_schema_unref (nimfx_schema);
  }
  else
  {
    g_warning ("Schema 'org.nimfx' is not installed, cannot update hidden-active-engines");
  }

  g_settings_set_boolean (gsettings, "active-engine", active);
  g_settings_sync ();

  g_object_unref (gsettings);
  g_settings_schema_unref (schema);
  return TRUE;
}

static inline gboolean
nimfx_settings_remove_path_if_exists (const gchar *path)
{
  GStatBuf st;

  if (path == NULL || *path == '\0')
    return FALSE;

  /* Use lstat so dangling symlinks are detected and removed. */
  if (g_lstat (path, &st) == 0)
    return g_unlink (path) == 0;

  return TRUE;
}

static inline gboolean
nimfx_settings_file_needs_trailing_newline (const gchar *path)
{
  GFile            *file = g_file_new_for_path (path);
  GFileInputStream *fis = g_file_read (file, NULL, NULL);
  gboolean          needs_nl = FALSE;

  if (fis != NULL)
  {
    GSeekable *seekable = G_SEEKABLE (fis);

    if (g_seekable_can_seek (seekable) &&
        g_seekable_seek (seekable, 0, G_SEEK_END, NULL, NULL) &&
        g_seekable_tell (seekable) > 0 &&
        g_seekable_seek (seekable, -1, G_SEEK_END, NULL, NULL))
    {
      gchar last = '\n';

      if (g_input_stream_read (G_INPUT_STREAM (fis), &last, 1, NULL, NULL) == 1 &&
          last != '\n')
        needs_nl = TRUE;
    }

    g_input_stream_close (G_INPUT_STREAM (fis), NULL, NULL);
    g_object_unref (fis);
  }

  g_object_unref (file);
  return needs_nl;
}

static inline gboolean
nimfx_settings_append_line_to_file (const gchar *path,
                                    const gchar *line)
{
  GFile             *file;
  GFileOutputStream *fos;
  gboolean           needs_leading_newline;
  gboolean           success = FALSE;

  if (path == NULL || line == NULL)
    return FALSE;

  needs_leading_newline = nimfx_settings_file_needs_trailing_newline (path);
  file = g_file_new_for_path (path);
  fos = g_file_append_to (file, G_FILE_CREATE_NONE, NULL, NULL);

  if (fos != NULL)
  {
    gchar *payload = g_strdup_printf ("%s%s\n",
                                      needs_leading_newline ? "\n" : "",
                                      line);
    gsize  count = strlen (payload);
    gsize  written = 0;

    success = g_output_stream_write_all (G_OUTPUT_STREAM (fos),
                                         payload, count, &written, NULL, NULL) &&
              written == count;

    g_free (payload);
    g_output_stream_close (G_OUTPUT_STREAM (fos), NULL, NULL);
    g_object_unref (fos);
  }

  g_object_unref (file);
  return success;
}

static inline gchar *
nimfx_settings_format_group_title_markup (const gchar *title)
{
  return g_markup_printf_escaped ("<span weight=\"bold\" size=\"large\">%s</span>",
                                  title != NULL ? title : "");
}

/* libxkbregistry returns the untranslated text of xkeyboard-config. */
static inline const gchar *
nimfx_settings_xkb_label (const gchar *description,
                          const gchar *name)
{
  if (description == NULL || *description == '\0')
    return name;

  return dgettext (NIMFX_SETTINGS_XKB_DOMAIN, description);
}

#endif /* __NIMFX_SETTINGS_HELPERS_H__ */
