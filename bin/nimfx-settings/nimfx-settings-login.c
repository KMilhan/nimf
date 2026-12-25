/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-settings-login.c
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

#include "nimfx-settings-login.h"
#include "nimfx-settings-helpers.h"
#include <gio/gio.h>
#include <glib/gstdio.h>
#include <string.h>
#include <unistd.h>

#define EXPORT_ENVIRONMENT "export $(/usr/lib/systemd/user-environment-generators/30-systemd-environment-d-generator)"

typedef struct
{
  /* systemd reads this directory, for Wayland sessions. */
  gchar *environment_link;
  gchar *environment_target;
  /* Most display managers read this file in X11 sessions. */
  gchar *xprofile;
  /* The X11 login script of openSUSE reads this file instead. NULL on other
   * systems. */
  gchar *xim;
  /* The X11 login script of Fedora clears the variables, and then sets those of
   * the input method behind this link. NULL on other systems. */
  gchar *imsettings_link;
  gchar *imsettings_target;
} LoginFiles;

static LoginFiles *
login_files_new (const gchar *system_root)
{
  LoginFiles  *files = g_new0 (LoginFiles, 1);
  const gchar *home = g_get_home_dir ();
  const gchar *config = g_get_user_config_dir ();

  g_autofree gchar *suse_script = g_strconcat (system_root, "/etc/X11/xinit/xinitrc.common", NULL);
  g_autofree gchar *suse_usr_script = g_strconcat (system_root, "/usr/etc/X11/xinit/xinitrc.common", NULL);
  g_autofree gchar *fedora_script = g_strconcat (system_root, "/etc/X11/xinit/xinitrc.d/50-xinput.sh", NULL);
  g_autofree gchar *fedora_config = g_strconcat (system_root, "/etc/X11/xinit/xinput.d/nimfx.conf", NULL);

  files->environment_link = g_build_filename (config, "environment.d", "50-input.conf", NULL);
  files->environment_target = g_strconcat (system_root, "/etc/input.d/nimfx.conf", NULL);
  files->xprofile = g_build_filename (home, ".xprofile", NULL);

  if (g_file_test (suse_script, G_FILE_TEST_EXISTS) ||
      g_file_test (suse_usr_script, G_FILE_TEST_EXISTS))
    files->xim = g_build_filename (home, ".xim", NULL);

  /* A build without --with-imsettings-data has no file for imsettings. */
  if (g_file_test (fedora_script, G_FILE_TEST_EXISTS) &&
      g_file_test (fedora_config, G_FILE_TEST_EXISTS))
  {
    files->imsettings_link = g_build_filename (config, "imsettings", "xinputrc", NULL);
    files->imsettings_target = g_steal_pointer (&fedora_config);
  }

  return files;
}

static void
login_files_free (LoginFiles *files)
{
  g_free (files->environment_link);
  g_free (files->environment_target);
  g_free (files->xprofile);
  g_free (files->xim);
  g_free (files->imsettings_link);
  g_free (files->imsettings_target);
  g_free (files);
}

G_DEFINE_AUTOPTR_CLEANUP_FUNC (LoginFiles, login_files_free)

static gboolean
is_link_to (const gchar *path,
            const gchar *target)
{
  g_autofree gchar *current = g_file_read_link (path, NULL);

  return g_strcmp0 (current, target) == 0;
}

/* imsettings uses the name .bak too, so an older backup can exist. */
static gboolean
back_up_file (const gchar *path)
{
  g_autofree gchar *backup = g_strconcat (path, ".bak", NULL);

  for (gint i = 1; g_file_test (backup, G_FILE_TEST_EXISTS); i++)
  {
    g_free (backup);
    backup = g_strdup_printf ("%s.bak.%d", path, i);
  }

  return g_rename (path, backup) == 0;
}

static gboolean
make_link (const gchar *path,
           const gchar *target)
{
  g_autofree gchar *dir = g_path_get_dirname (path);

  /* A link to a missing file would leave the session without variables. */
  if (!g_file_test (target, G_FILE_TEST_EXISTS))
    return FALSE;

  if (is_link_to (path, target))
    return TRUE;

  /* A link only selects another input method, such as the one of nimf. A file has
   * the text of the user. */
  if (g_file_test (path, G_FILE_TEST_EXISTS) &&
      !g_file_test (path, G_FILE_TEST_IS_SYMLINK) &&
      !back_up_file (path))
    return FALSE;

  return nimfx_settings_remove_path_if_exists (path) &&
         g_mkdir_with_parents (dir, 0700) == 0 &&
         symlink (target, path) == 0;
}

static void
remove_link (const gchar *path,
             const gchar *target)
{
  if (is_link_to (path, target))
    g_unlink (path);
}

static gboolean
is_export_line (const gchar *line)
{
  g_autofree gchar *text = g_strstrip (g_strdup (line));

  return g_strcmp0 (text, EXPORT_ENVIRONMENT) == 0;
}

static gboolean
has_export_line (const gchar *path)
{
  g_autofree gchar *contents = NULL;
  g_auto(GStrv)     lines = NULL;

  if (!g_file_get_contents (path, &contents, NULL, NULL))
    return FALSE;

  lines = g_strsplit (contents, "\n", -1);

  for (gint i = 0; lines[i] != NULL; i++)
  {
    if (is_export_line (lines[i]))
      return TRUE;
  }

  return FALSE;
}

static gboolean
add_export_line (const gchar *path)
{
  return has_export_line (path) ||
         nimfx_settings_append_line_to_file (path, EXPORT_ENVIRONMENT);
}

/* Deletes the file if nothing else is left in it. */
static void
remove_export_line (const gchar *path)
{
  g_autofree gchar  *contents = NULL;
  g_auto(GStrv)      lines = NULL;
  g_autoptr(GString) rest = g_string_new (NULL);
  g_autoptr(GFile)   file = g_file_new_for_path (path);
  g_autoptr(GError)  error = NULL;

  if (!has_export_line (path) || !g_file_get_contents (path, &contents, NULL, NULL))
    return;

  lines = g_strsplit (contents, "\n", -1);

  for (gint i = 0; lines[i] != NULL; i++)
  {
    if (is_export_line (lines[i]))
      continue;

    g_string_append (rest, lines[i]);

    if (lines[i + 1] != NULL)
      g_string_append_c (rest, '\n');
  }

  /* Unlike g_file_set_contents(), this writes through a symbolic link. */
  if (!g_file_replace_contents (file, rest->str, rest->len, NULL, FALSE,
                                G_FILE_CREATE_NONE, NULL, NULL, &error))
    g_warning ("Failed to change %s: %s", path, error->message);
  else if (rest->len == 0)
    g_unlink (path);
}

gboolean
nimfx_settings_login_is_selected (const gchar *system_root)
{
  g_autoptr(LoginFiles) files = login_files_new (system_root);

  return is_link_to (files->environment_link, files->environment_target) &&
         has_export_line (files->xprofile) &&
         (files->xim == NULL || has_export_line (files->xim)) &&
         (files->imsettings_link == NULL ||
          is_link_to (files->imsettings_link, files->imsettings_target));
}

gboolean
nimfx_settings_login_select (const gchar *system_root)
{
  g_autoptr(LoginFiles) files = login_files_new (system_root);

  /* The links replace an earlier choice. Change them last, so that a read-only
   * .xprofile does not lose it. */
  return add_export_line (files->xprofile) &&
         (files->xim == NULL || add_export_line (files->xim)) &&
         (files->imsettings_link == NULL ||
          make_link (files->imsettings_link, files->imsettings_target)) &&
         make_link (files->environment_link, files->environment_target);
}

void
nimfx_settings_login_deselect (const gchar *system_root)
{
  g_autoptr(LoginFiles) files = login_files_new (system_root);

  /* The line stays in .xprofile, because it also loads the other files in
   * environment.d. In .xim it would hide the input method of the system. */
  remove_link (files->environment_link, files->environment_target);

  if (files->xim != NULL)
    remove_export_line (files->xim);

  if (files->imsettings_link != NULL)
    remove_link (files->imsettings_link, files->imsettings_target);
}
