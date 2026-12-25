/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * test-nimfx-settings.c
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

#include "nimfx-settings-helpers.h"
#include "nimfx-settings-login.h"
#include "nimfx-xkb-private.h"
#include <errno.h>
#include <glib/gstdio.h>
#include <locale.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static gchar *self_exe = NULL;

static void
assert_strv_equal (gchar **actual, const gchar *const *expected)
{
  gsize i = 0;

  g_assert_nonnull (actual);
  if (actual == NULL)
    return;
  while (expected[i] != NULL)
  {
    g_assert_nonnull (actual[i]);
    g_assert_cmpstr (actual[i], ==, expected[i]);
    i++;
  }
  g_assert_null (actual[i]);
}

static void
test_active_engines_strv (void)
{
  const gchar *const empty_default[] = { "", NULL };
  const gchar *const dup_list[] = { "a", "b", "a", "", "b", NULL };
  const gchar *const exp_add_first[] = { "nimfx-libhangul", NULL };
  const gchar *const exp_add_second[] = { "a", "b", "c", NULL };
  const gchar *const exp_dedup_add[] = { "a", "b", NULL };
  const gchar *const exp_remove_all[] = { "b", NULL };
  const gchar *const exp_noop_null[] = { "a", "b", NULL };
  gchar **out;

  out = nimfx_settings_update_active_engines_strv (NULL, "nimfx-libhangul", TRUE);
  assert_strv_equal (out, exp_add_first);
  g_strfreev (out);

  out = nimfx_settings_update_active_engines_strv (empty_default, "nimfx-libhangul", TRUE);
  assert_strv_equal (out, exp_add_first);
  g_strfreev (out);

  out = nimfx_settings_update_active_engines_strv (dup_list, "a", TRUE);
  assert_strv_equal (out, exp_dedup_add);
  g_strfreev (out);

  out = nimfx_settings_update_active_engines_strv (dup_list, "c", TRUE);
  assert_strv_equal (out, exp_add_second);
  g_strfreev (out);

  out = nimfx_settings_update_active_engines_strv (dup_list, "a", FALSE);
  assert_strv_equal (out, exp_remove_all);
  g_strfreev (out);

  out = nimfx_settings_update_active_engines_strv (dup_list, "missing", FALSE);
  assert_strv_equal (out, exp_dedup_add);
  g_strfreev (out);

  out = nimfx_settings_update_active_engines_strv (dup_list, "", TRUE);
  assert_strv_equal (out, exp_noop_null);
  g_strfreev (out);
}

static gboolean
check_wait_status (gint wait_status, GError **error)
{
  return g_spawn_check_wait_status (wait_status, error);
}

static gboolean
compile_test_schemas (const gchar *schema_dir, GError **error)
{
  const gchar *nimfx_xml =
    "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
    "<schemalist>\n"
    "  <schema id=\"org.nimfx\" path=\"/org/nimfx/\">\n"
    "    <key type=\"as\" name=\"hidden-active-engines\">\n"
    "      <default>['']</default>\n"
    "    </key>\n"
    "  </schema>\n"
    "  <schema id=\"org.nimfx.engines.test-engine\" path=\"/org/nimfx/engines/test-engine/\">\n"
    "    <key type=\"b\" name=\"active-engine\">\n"
    "      <default>false</default>\n"
    "    </key>\n"
    "  </schema>\n"
    "</schemalist>\n";
  gchar *xml_path;
  gchar *compiler;
  gchar *argv[4];
  gint   wait_status = 0;
  gboolean ok;

  if (g_mkdir_with_parents (schema_dir, 0700) != 0)
  {
    g_set_error (error, G_FILE_ERROR, g_file_error_from_errno (errno),
                 "Failed to create %s", schema_dir);
    return FALSE;
  }

  xml_path = g_build_filename (schema_dir, "test.gschema.xml", NULL);
  ok = g_file_set_contents (xml_path, nimfx_xml, -1, error);
  g_free (xml_path);
  if (!ok)
    return FALSE;

  compiler = g_find_program_in_path ("glib-compile-schemas");
  if (compiler == NULL)
    return FALSE;

  argv[0] = compiler;
  argv[1] = (gchar *) schema_dir;
  argv[2] = NULL;

  ok = g_spawn_sync (NULL, argv, NULL, G_SPAWN_DEFAULT, NULL, NULL,
                       NULL, NULL, &wait_status, error) &&
       check_wait_status (wait_status, error);
  g_free (compiler);
  return ok;
}

static void
remove_tree (const gchar *path)
{
  GDir *dir = g_dir_open (path, 0, NULL);

  if (dir != NULL)
  {
    const gchar *name;

    while ((name = g_dir_read_name (dir)) != NULL)
    {
      gchar *child = g_build_filename (path, name, NULL);
      if (g_file_test (child, G_FILE_TEST_IS_DIR) &&
          !g_file_test (child, G_FILE_TEST_IS_SYMLINK))
        remove_tree (child);
      else
        g_unlink (child);
      g_free (child);
    }
    g_dir_close (dir);
  }

  g_rmdir (path);
}

static gint
run_gsettings_child_mode (const gchar *mode)
{
  GSettingsSchemaSource *source = g_settings_schema_source_get_default ();
  GSettingsSchema       *nimfx_schema;
  GSettingsSchema       *engine_schema;
  GSettings             *nimfx_settings;
  GSettings             *engine_settings;
  gchar                **active;
  const gchar *const     exp_on[] = { "test-engine", NULL };
  const gchar *const     exp_off[] = { NULL };

  if (g_strcmp0 (mode, "dirs-absent") == 0)
  {
    g_assert_false (nimfx_settings_default_dirs_have_schema ("org.nimfx"));
    return 0;
  }

  if (g_strcmp0 (mode, "dirs-present") == 0)
  {
    g_assert_true (nimfx_settings_default_dirs_have_schema ("org.nimfx"));
    return 0;
  }

  nimfx_schema = nimfx_settings_lookup_schema_with_fallback (source, "org.nimfx");
  engine_schema = nimfx_settings_lookup_schema_with_fallback (source,
                                                              "org.nimfx.engines.test-engine");
  g_assert_nonnull (nimfx_schema);
  g_assert_nonnull (engine_schema);

  nimfx_settings = g_settings_new_full (nimfx_schema, NULL, NULL);
  engine_settings = g_settings_new_full (engine_schema, NULL, NULL);

  g_assert_true (nimfx_settings_set_engine_active ("org.nimfx.engines.test-engine",
                                                   "test-engine", TRUE));
  g_assert_true (g_settings_get_boolean (engine_settings, "active-engine"));
  active = g_settings_get_strv (nimfx_settings, "hidden-active-engines");
  assert_strv_equal (active, exp_on);
  g_strfreev (active);

  /* Toggling to the same state is a no-op and does not duplicate entries. */
  g_assert_false (nimfx_settings_set_engine_active ("org.nimfx.engines.test-engine",
                                                    "test-engine", TRUE));
  active = g_settings_get_strv (nimfx_settings, "hidden-active-engines");
  assert_strv_equal (active, exp_on);
  g_strfreev (active);

  g_assert_true (nimfx_settings_set_engine_active ("org.nimfx.engines.test-engine",
                                                   "test-engine", FALSE));
  g_assert_false (g_settings_get_boolean (engine_settings, "active-engine"));
  active = g_settings_get_strv (nimfx_settings, "hidden-active-engines");
  assert_strv_equal (active, exp_off);
  g_strfreev (active);

  g_object_unref (engine_settings);
  g_object_unref (nimfx_settings);
  g_settings_schema_unref (engine_schema);
  g_settings_schema_unref (nimfx_schema);
  return 0;
}

static void
run_child_with_env (const gchar *mode, gchar **envp)
{
  gchar   *argv[4];
  gchar   *stderr_buf = NULL;
  gint     wait_status = 0;
  GError  *error = NULL;
  gboolean ok;

  argv[0] = self_exe;
  argv[1] = (gchar *) "--child";
  argv[2] = (gchar *) mode;
  argv[3] = NULL;

  ok = g_spawn_sync (NULL, argv, envp, G_SPAWN_DEFAULT, NULL, NULL,
                       NULL, &stderr_buf, &wait_status, &error);
  if (!ok || !check_wait_status (wait_status, &error))
  {
    g_test_message ("child mode '%s' failed: %s\nstderr: %s",
                    mode, error ? error->message : "unknown",
                    stderr_buf ? stderr_buf : "");
    g_assert_not_reached ();
  }

  g_clear_error (&error);
  g_free (stderr_buf);
}

static void
test_set_engine_active_sync (void)
{
  gchar  *compiler;
  gchar  *tmp_root;
  gchar  *schema_dir;
  gchar  *empty_dir;
  gchar **envp;
  GError *error = NULL;

  compiler = g_find_program_in_path ("glib-compile-schemas");
  if (compiler == NULL)
  {
    g_test_skip ("glib-compile-schemas not found");
    return;
  }
  g_free (compiler);

  tmp_root = g_dir_make_tmp ("nimfx-settings-test-XXXXXX", &error);
  g_assert_no_error (error);
  schema_dir = g_build_filename (tmp_root, "glib-2.0", "schemas", NULL);
  empty_dir = g_build_filename (tmp_root, "empty", NULL);
  g_assert_cmpint (g_mkdir_with_parents (empty_dir, 0700), ==, 0);
  g_assert_true (compile_test_schemas (schema_dir, &error));
  g_assert_no_error (error);

  /* Test direct schema dir with memory backend. */
  envp = g_get_environ ();
  envp = g_environ_setenv (envp, "GSETTINGS_BACKEND", "memory", TRUE);
  envp = g_environ_setenv (envp, "GSETTINGS_SCHEMA_DIR", schema_dir, TRUE);
  run_child_with_env ("sync", envp);
  g_strfreev (envp);

  /* Test XDG_DATA_DIRS fallback without GSETTINGS_SCHEMA_DIR. */
  envp = g_get_environ ();
  envp = g_environ_unsetenv (envp, "GSETTINGS_SCHEMA_DIR");
  envp = g_environ_setenv (envp, "GSETTINGS_BACKEND", "memory", TRUE);
  envp = g_environ_setenv (envp, "XDG_DATA_HOME", empty_dir, TRUE);
  envp = g_environ_setenv (envp, "XDG_DATA_DIRS", tmp_root, TRUE);
  run_child_with_env ("sync", envp);
  run_child_with_env ("dirs-present", envp);
  g_strfreev (envp);

  /* Test default dir probe reports absent when XDG dirs contain no org.nimfx. */
  envp = g_get_environ ();
  envp = g_environ_unsetenv (envp, "GSETTINGS_SCHEMA_DIR");
  envp = g_environ_setenv (envp, "XDG_DATA_HOME", empty_dir, TRUE);
  envp = g_environ_setenv (envp, "XDG_DATA_DIRS", empty_dir, TRUE);
  run_child_with_env ("dirs-absent", envp);
  g_strfreev (envp);

  remove_tree (tmp_root);
  g_free (empty_dir);
  g_free (schema_dir);
  g_free (tmp_root);
}

static void
test_xprofile_append (void)
{
  gchar  *tmp_root;
  gchar  *path;
  gchar  *contents = NULL;
  GError *error = NULL;
  const gchar *line = "export TEST_VAR=1";

  tmp_root = g_dir_make_tmp ("nimfx-xprofile-test-XXXXXX", &error);
  g_assert_no_error (error);
  path = g_build_filename (tmp_root, ".xprofile", NULL);

  /* Non-existent file */
  g_assert_true (nimfx_settings_append_line_to_file (path, line));
  g_assert_true (g_file_get_contents (path, &contents, NULL, &error));
  g_assert_no_error (error);
  g_assert_cmpstr (contents, ==, "export TEST_VAR=1\n");
  g_free (contents);

  /* Empty file */
  g_assert_true (g_file_set_contents (path, "", 0, &error));
  g_assert_no_error (error);
  g_assert_true (nimfx_settings_append_line_to_file (path, line));
  g_assert_true (g_file_get_contents (path, &contents, NULL, &error));
  g_assert_no_error (error);
  g_assert_cmpstr (contents, ==, "export TEST_VAR=1\n");
  g_free (contents);

  /* Existing file ending with newline */
  g_assert_true (g_file_set_contents (path, "export FOO=1\n", -1, &error));
  g_assert_no_error (error);
  g_assert_true (nimfx_settings_append_line_to_file (path, line));
  g_assert_true (g_file_get_contents (path, &contents, NULL, &error));
  g_assert_no_error (error);
  g_assert_cmpstr (contents, ==, "export FOO=1\nexport TEST_VAR=1\n");
  g_free (contents);

  /* Existing file missing trailing newline */
  g_assert_true (g_file_set_contents (path, "export FOO=1", -1, &error));
  g_assert_no_error (error);
  g_assert_true (nimfx_settings_append_line_to_file (path, line));
  g_assert_true (g_file_get_contents (path, &contents, NULL, &error));
  g_assert_no_error (error);
  g_assert_cmpstr (contents, ==, "export FOO=1\nexport TEST_VAR=1\n");
  g_free (contents);

  remove_tree (tmp_root);
  g_free (path);
  g_free (tmp_root);
}

static void
test_remove_dangling_symlink (void)
{
  gchar    *tmp_root;
  gchar    *link_path;
  gchar    *target_path;
  gchar    *reg_path;
  GStatBuf  st;
  GError   *error = NULL;

  tmp_root = g_dir_make_tmp ("nimfx-symlink-test-XXXXXX", &error);
  g_assert_no_error (error);
  link_path = g_build_filename (tmp_root, "50-input.conf", NULL);
  target_path = g_build_filename (tmp_root, "does-not-exist.conf", NULL);
  reg_path = g_build_filename (tmp_root, "regular.conf", NULL);

  g_assert_cmpint (symlink (target_path, link_path), ==, 0);
  g_assert_cmpint (g_lstat (link_path, &st), ==, 0);
  g_assert_cmpint (g_access (link_path, F_OK), !=, 0);

  g_assert_true (nimfx_settings_remove_path_if_exists (link_path));
  g_assert_cmpint (g_lstat (link_path, &st), !=, 0);

  /* Non-existent path returns TRUE. */
  g_assert_true (nimfx_settings_remove_path_if_exists (link_path));

  /* Regular file is also removed. */
  g_assert_true (g_file_set_contents (reg_path, "test", -1, &error));
  g_assert_no_error (error);
  g_assert_true (nimfx_settings_remove_path_if_exists (reg_path));
  g_assert_cmpint (g_lstat (reg_path, &st), !=, 0);

  remove_tree (tmp_root);
  g_free (reg_path);
  g_free (target_path);
  g_free (link_path);
  g_free (tmp_root);
}

static void
test_group_title_markup (void)
{
  gchar *markup = nimfx_settings_format_group_title_markup ("A & B <C>");

  g_assert_cmpstr (markup, ==,
                   "<span weight=\"bold\" size=\"large\">A &amp; B &lt;C&gt;</span>");
  g_free (markup);
}

static gchar *
write_executable (const gchar *dir, const gchar *name, const gchar *body)
{
  gchar  *path = g_build_filename (dir, name, NULL);
  GError *error = NULL;

  g_assert_true (g_file_set_contents (path, body, -1, &error));
  g_assert_no_error (error);
  g_assert_cmpint (g_chmod (path, 0755), ==, 0);
  return path;
}

static void
copy_wrapper (const gchar *src, const gchar *dst_dir, gchar **out_path)
{
  gchar  *contents = NULL;
  gsize   len = 0;
  gchar  *dst = g_build_filename (dst_dir, "nimfx-settings-wrapper", NULL);
  GError *error = NULL;

  g_assert_true (g_file_get_contents (src, &contents, &len, &error));
  g_assert_no_error (error);
  g_assert_true (g_file_set_contents (dst, contents, len, &error));
  g_assert_no_error (error);
  g_assert_cmpint (g_chmod (dst, 0755), ==, 0);
  g_free (contents);
  *out_path = dst;
}

static guint
count_lines (const gchar *path)
{
  gchar  *contents = NULL;
  gchar **lines;
  guint   count = 0;

  if (!g_file_get_contents (path, &contents, NULL, NULL))
    return 0;

  lines = g_strsplit (contents, "\n", -1);
  for (gint i = 0; lines[i] != NULL; i++)
    if (lines[i][0] != '\0')
      count++;

  g_strfreev (lines);
  g_free (contents);
  return count;
}

static void
test_wrapper (void)
{
  const gchar *wrapper_src = g_getenv ("NIMFX_SETTINGS_WRAPPER");
  gchar       *tmp_root;
  gchar       *wrapper_dir;
  gchar       *sibling_dir;
  gchar       *evil_cwd;
  gchar       *fake_bin;
  gchar       *wrapper_copy;
  gchar       *sibling_wrapper;
  gchar       *evil_marker;
  gchar       *path_marker;
  gchar       *sibling_marker;
  gchar       *sig_log;
  gchar       *cli_log;
  gchar       *script;
  gchar       *path_env;
  gchar      **envp;
  gchar       *argv[3];
  gchar       *stderr_buf = NULL;
  gint         wait_status = 0;
  GError      *error = NULL;

  if (wrapper_src == NULL)
    wrapper_src = "nimfx-settings-wrapper";
  if (!g_file_test (wrapper_src, G_FILE_TEST_EXISTS))
  {
    g_test_skip ("nimfx-settings-wrapper not found (set NIMFX_SETTINGS_WRAPPER)");
    return;
  }

  tmp_root = g_dir_make_tmp ("nimfx-wrapper-test-XXXXXX", &error);
  g_assert_no_error (error);
  wrapper_dir = g_build_filename (tmp_root, "wrapper", NULL);
  sibling_dir = g_build_filename (tmp_root, "sibling", NULL);
  evil_cwd = g_build_filename (tmp_root, "evil", NULL);
  fake_bin = g_build_filename (tmp_root, "bin", NULL);
  g_assert_cmpint (g_mkdir_with_parents (wrapper_dir, 0700), ==, 0);
  g_assert_cmpint (g_mkdir_with_parents (sibling_dir, 0700), ==, 0);
  g_assert_cmpint (g_mkdir_with_parents (evil_cwd, 0700), ==, 0);
  g_assert_cmpint (g_mkdir_with_parents (fake_bin, 0700), ==, 0);

  copy_wrapper (wrapper_src, wrapper_dir, &wrapper_copy);
  copy_wrapper (wrapper_src, sibling_dir, &sibling_wrapper);

  evil_marker = g_build_filename (tmp_root, "evil-ran", NULL);
  path_marker = g_build_filename (tmp_root, "path-ran", NULL);
  sibling_marker = g_build_filename (tmp_root, "sibling-ran", NULL);
  sig_log = g_build_filename (tmp_root, "sig-log", NULL);
  cli_log = g_build_filename (tmp_root, "cli-log", NULL);

  script = g_strdup_printf ("#!/bin/sh\ntouch '%s'\nexit 0\n", evil_marker);
  g_free (write_executable (evil_cwd, "nimfx-settings", script));
  g_free (script);

  script = g_strdup_printf ("#!/bin/sh\ntouch '%s'\nexit 0\n", path_marker);
  g_free (write_executable (fake_bin, "nimfx-settings", script));
  g_free (script);

  path_env = g_strdup_printf ("%s:/usr/bin:/bin", fake_bin);
  envp = g_get_environ ();
  envp = g_environ_setenv (envp, "PATH", path_env, TRUE);

  /* Case 1: must NOT execute ./nimfx-settings from CWD. */
  argv[0] = wrapper_copy;
  argv[1] = NULL;
  g_assert_true (g_spawn_sync (evil_cwd, argv, envp, G_SPAWN_DEFAULT, NULL, NULL,
                               NULL, &stderr_buf, &wait_status, &error));
  g_assert_no_error (error);
  g_assert_true (check_wait_status (wait_status, &error));
  g_assert_false (g_file_test (evil_marker, G_FILE_TEST_EXISTS));
  g_assert_true (g_file_test (path_marker, G_FILE_TEST_EXISTS));
  g_clear_pointer (&stderr_buf, g_free);

  /* Case 2: prefers sibling executable over PATH. */
  g_unlink (path_marker);
  script = g_strdup_printf ("#!/bin/sh\ntouch '%s'\nexit 0\n", sibling_marker);
  g_free (write_executable (sibling_dir, "nimfx-settings", script));
  g_free (script);

  argv[0] = sibling_wrapper;
  argv[1] = NULL;
  g_assert_true (g_spawn_sync (evil_cwd, argv, envp, G_SPAWN_DEFAULT, NULL, NULL,
                               NULL, &stderr_buf, &wait_status, &error));
  g_assert_no_error (error);
  g_assert_true (check_wait_status (wait_status, &error));
  g_assert_true (g_file_test (sibling_marker, G_FILE_TEST_EXISTS));
  g_assert_false (g_file_test (path_marker, G_FILE_TEST_EXISTS));
  g_assert_false (g_file_test (evil_marker, G_FILE_TEST_EXISTS));
  g_clear_pointer (&stderr_buf, g_free);

  /* Case 3: does NOT retry on signal exit status 143 (SIGTERM). */
  script = g_strdup_printf ("#!/bin/sh\necho run >> '%s'\nexit 143\n", sig_log);
  g_free (write_executable (sibling_dir, "nimfx-settings", script));
  g_free (script);

  argv[0] = sibling_wrapper;
  argv[1] = NULL;
  g_assert_true (g_spawn_sync (evil_cwd, argv, envp, G_SPAWN_DEFAULT, NULL, NULL,
                               NULL, &stderr_buf, &wait_status, &error));
  g_assert_no_error (error);
  g_assert_true (WIFEXITED (wait_status));
  g_assert_cmpint (WEXITSTATUS (wait_status), ==, 143);
  g_assert_cmpuint (count_lines (sig_log), ==, 1);
  g_clear_pointer (&stderr_buf, g_free);

  /* Case 4: does NOT retry on CLI usage error and preserves stderr. */
  script = g_strdup_printf (
    "#!/bin/sh\necho run >> '%s'\necho 'Unknown option --bogus' >&2\nexit 1\n",
    cli_log);
  g_free (write_executable (sibling_dir, "nimfx-settings", script));
  g_free (script);

  argv[0] = sibling_wrapper;
  argv[1] = (gchar *) "--bogus";
  argv[2] = NULL;
  g_assert_true (g_spawn_sync (evil_cwd, argv, envp, G_SPAWN_DEFAULT, NULL, NULL,
                               NULL, &stderr_buf, &wait_status, &error));
  g_assert_no_error (error);
  g_assert_true (WIFEXITED (wait_status));
  g_assert_cmpint (WEXITSTATUS (wait_status), ==, 1);
  g_assert_cmpuint (count_lines (cli_log), ==, 1);
  g_assert_nonnull (stderr_buf);
  g_assert_nonnull (strstr (stderr_buf, "Unknown option --bogus"));
  g_clear_pointer (&stderr_buf, g_free);

  g_strfreev (envp);
  g_free (path_env);
  g_free (cli_log);
  g_free (sig_log);
  g_free (sibling_marker);
  g_free (path_marker);
  g_free (evil_marker);
  g_free (sibling_wrapper);
  g_free (wrapper_copy);
  g_free (fake_bin);
  g_free (evil_cwd);
  g_free (sibling_dir);
  g_free (wrapper_dir);
  remove_tree (tmp_root);
  g_free (tmp_root);
}

static void
test_xkb_join_options (void)
{
  const gchar *const empty_opts[] = { NULL };
  const gchar *const blank_opts[] = { "", "", NULL };
  const gchar *const mixed_opts[] = { "ctrl:nocaps", "", "korean:ralt_hangul", NULL };
  gchar *joined;

  joined = nimfx_xkb_join_options (NULL);
  g_assert_cmpstr (joined, ==, "");
  g_free (joined);

  joined = nimfx_xkb_join_options (empty_opts);
  g_assert_cmpstr (joined, ==, "");
  g_free (joined);

  joined = nimfx_xkb_join_options (blank_opts);
  g_assert_cmpstr (joined, ==, "");
  g_free (joined);

  joined = nimfx_xkb_join_options (mixed_opts);
  g_assert_cmpstr (joined, ==, "ctrl:nocaps,korean:ralt_hangul");
  g_free (joined);
}

static void
test_xkb_label (void)
{
  const gchar *po =
    "msgid \"\"\n"
    "msgstr \"Content-Type: text/plain; charset=UTF-8\\n\"\n"
    "msgid \"Ctrl position\"\n"
    "msgstr \"Ctrl 위치\"\n";

  g_assert_cmpstr (nimfx_settings_xkb_label (NULL, "ctrl"), ==, "ctrl");
  g_assert_cmpstr (nimfx_settings_xkb_label ("", "ctrl"), ==, "ctrl");
  g_assert_cmpstr (nimfx_settings_xkb_label ("Unknown group", "ctrl"), ==, "Unknown group");

  /* gettext ignores LANGUAGE in the C locales. */
  if (setlocale (LC_ALL, "ko_KR.UTF-8") == NULL &&
      setlocale (LC_ALL, "en_US.UTF-8") == NULL)
  {
    g_test_skip ("needs the ko_KR.UTF-8 or en_US.UTF-8 locale");
    return;
  }

  gchar *dir = g_dir_make_tmp ("nimfx-xkb-label-XXXXXX", NULL);
  gchar *messages = g_build_filename (dir, "ko", "LC_MESSAGES", NULL);
  gchar *po_path = g_build_filename (dir, "ko.po", NULL);
  gchar *mo_path = g_build_filename (messages, NIMFX_SETTINGS_XKB_DOMAIN ".mo", NULL);
  gchar *argv[] = { "msgfmt", "-o", mo_path, po_path, NULL };
  gint   status = 0;

  g_assert_cmpint (g_mkdir_with_parents (messages, 0700), ==, 0);
  g_assert_true (g_file_set_contents (po_path, po, -1, NULL));
  g_assert_true (g_spawn_sync (NULL, argv, NULL, G_SPAWN_SEARCH_PATH, NULL,
                               NULL, NULL, NULL, &status, NULL));
  g_assert_true (check_wait_status (status, NULL));

  g_setenv ("LANGUAGE", "ko", TRUE);
  bindtextdomain (NIMFX_SETTINGS_XKB_DOMAIN, dir);
  bind_textdomain_codeset (NIMFX_SETTINGS_XKB_DOMAIN, "UTF-8");
  g_assert_cmpstr (nimfx_settings_xkb_label ("Ctrl position", "ctrl"), ==, "Ctrl 위치");
  g_unsetenv ("LANGUAGE");
  setlocale (LC_ALL, "C");

  g_unlink (mo_path);
  g_unlink (po_path);
  g_rmdir (messages);
  gchar *language = g_build_filename (dir, "ko", NULL);
  g_rmdir (language);
  g_rmdir (dir);
  g_free (language);
  g_free (mo_path);
  g_free (po_path);
  g_free (messages);
  g_free (dir);
}

#define EXPORT_LINE "export $(/usr/lib/systemd/user-environment-generators/30-systemd-environment-d-generator)\n"

static void
write_file (const gchar *dir,
            const gchar *name,
            const gchar *contents)
{
  g_autofree gchar *path = g_build_filename (dir, name, NULL);
  g_autofree gchar *parent = g_path_get_dirname (path);
  GError           *error = NULL;

  g_assert_cmpint (g_mkdir_with_parents (parent, 0700), ==, 0);
  g_file_set_contents (path, contents, -1, &error);
  g_assert_no_error (error);
}

static void
assert_file (const gchar *dir,
             const gchar *name,
             const gchar *expected)
{
  g_autofree gchar *path = g_build_filename (dir, name, NULL);
  g_autofree gchar *contents = NULL;

  g_file_get_contents (path, &contents, NULL, NULL);
  g_assert_cmpstr (contents, ==, expected);
}

/* expected is a path below root, or NULL if there must be no link. */
static void
assert_link (const gchar *root,
             const gchar *dir,
             const gchar *name,
             const gchar *expected)
{
  g_autofree gchar *path = g_build_filename (dir, name, NULL);
  g_autofree gchar *target = g_file_read_link (path, NULL);
  g_autofree gchar *expected_path = expected ? g_strconcat (root, expected, NULL) : NULL;

  g_assert_cmpstr (target, ==, expected_path);
}

/* The test runs with empty home and configuration directories. */
static gchar *
make_system_root (void)
{
  GError *error = NULL;
  gchar  *root = g_dir_make_tmp ("nimfx-login-test-XXXXXX", &error);

  g_assert_no_error (error);
  g_assert_cmpint (g_mkdir_with_parents (g_get_home_dir (), 0700), ==, 0);
  write_file (root, "etc/input.d/nimfx.conf", "GTK_IM_MODULE=nimfx\n");
  return root;
}

static void
test_login_common (void)
{
  g_autofree gchar *root = make_system_root ();
  const gchar      *home = g_get_home_dir ();
  const gchar      *config = g_get_user_config_dir ();

  write_file (home, ".xprofile", "export FOO=1\n");
  g_assert_false (nimfx_settings_login_is_selected (root));

  /* The second call must not add the line again. */
  g_assert_true (nimfx_settings_login_select (root));
  g_assert_true (nimfx_settings_login_select (root));
  g_assert_true (nimfx_settings_login_is_selected (root));
  assert_link (root, config, "environment.d/50-input.conf", "/etc/input.d/nimfx.conf");
  assert_file (home, ".xprofile", "export FOO=1\n" EXPORT_LINE);

  /* Other systems do not read these files. */
  assert_file (home, ".xim", NULL);
  assert_link (root, config, "imsettings/xinputrc", NULL);

  nimfx_settings_login_deselect (root);
  g_assert_false (nimfx_settings_login_is_selected (root));
  assert_link (root, config, "environment.d/50-input.conf", NULL);
  assert_file (home, ".xprofile", "export FOO=1\n" EXPORT_LINE);

  remove_tree (root);
}

static void
test_login_replaces_nimf (void)
{
  g_autofree gchar *root = make_system_root ();
  const gchar      *config = g_get_user_config_dir ();
  g_autofree gchar *link = g_build_filename (config, "environment.d", "50-input.conf", NULL);
  g_autofree gchar *nimf = g_strconcat (root, "/etc/input.d/nimf.conf", NULL);

  /* The file of nimf can stay after nimf is removed. */
  write_file (root, "etc/input.d/nimf.conf", "GTK_IM_MODULE=nimf\n");
  write_file (g_get_home_dir (), ".xprofile", EXPORT_LINE);
  write_file (config, "environment.d/other.conf", "FOO=1\n");
  g_assert_cmpint (symlink (nimf, link), ==, 0);
  g_assert_false (nimfx_settings_login_is_selected (root));

  /* Turning the option off keeps what other programs selected. */
  nimfx_settings_login_deselect (root);
  assert_link (root, config, "environment.d/50-input.conf", "/etc/input.d/nimf.conf");

  g_assert_true (nimfx_settings_login_select (root));
  assert_link (root, config, "environment.d/50-input.conf", "/etc/input.d/nimfx.conf");
  assert_file (config, "environment.d/other.conf", "FOO=1\n");

  remove_tree (root);
}

static void
test_login_fedora (void)
{
  g_autofree gchar *root = make_system_root ();
  const gchar      *config = g_get_user_config_dir ();

  /* Without its configuration for imsettings, Nimfx ignores imsettings. */
  write_file (root, "etc/X11/xinit/xinitrc.d/50-xinput.sh", "");
  g_assert_true (nimfx_settings_login_select (root));
  g_assert_true (nimfx_settings_login_is_selected (root));

  write_file (root, "etc/X11/xinit/xinput.d/nimfx.conf", "GTK_IM_MODULE=nimfx\n");
  g_assert_false (nimfx_settings_login_is_selected (root));

  write_file (config, "imsettings/xinputrc", "GTK_IM_MODULE=mine\n");
  g_assert_true (nimfx_settings_login_select (root));
  g_assert_true (nimfx_settings_login_is_selected (root));
  assert_link (root, config, "imsettings/xinputrc", "/etc/X11/xinit/xinput.d/nimfx.conf");
  assert_file (config, "imsettings/xinputrc.bak", "GTK_IM_MODULE=mine\n");

  nimfx_settings_login_deselect (root);
  assert_link (root, config, "imsettings/xinputrc", NULL);

  /* An earlier backup stays. */
  write_file (config, "imsettings/xinputrc", "GTK_IM_MODULE=other\n");
  g_assert_true (nimfx_settings_login_select (root));
  assert_file (config, "imsettings/xinputrc.bak", "GTK_IM_MODULE=mine\n");
  assert_file (config, "imsettings/xinputrc.bak.1", "GTK_IM_MODULE=other\n");

  remove_tree (root);
}

static void
test_login_opensuse (void)
{
  g_autofree gchar *root = make_system_root ();
  const gchar      *home = g_get_home_dir ();
  g_autofree gchar *xim = g_build_filename (home, ".xim", NULL);

  write_file (root, "usr/etc/X11/xinit/xinitrc.common", "");
  g_assert_true (nimfx_settings_login_select (root));
  g_assert_true (nimfx_settings_login_is_selected (root));
  assert_file (home, ".xim", EXPORT_LINE);

  /* An empty .xim would still hide the input method of the system. */
  nimfx_settings_login_deselect (root);
  assert_file (home, ".xim", NULL);

  write_file (home, ".xim", "export FOO=1\n");
  g_assert_true (nimfx_settings_login_select (root));
  assert_file (home, ".xim", "export FOO=1\n" EXPORT_LINE);
  nimfx_settings_login_deselect (root);
  assert_file (home, ".xim", "export FOO=1\n");

  /* A dotfile manager keeps the file itself somewhere else. */
  g_assert_cmpint (g_unlink (xim), ==, 0);
  g_assert_cmpint (symlink ("dotfiles/xim", xim), ==, 0);
  write_file (home, "dotfiles/xim", "export FOO=1\n");
  g_assert_true (nimfx_settings_login_select (root));
  nimfx_settings_login_deselect (root);
  g_assert_true (g_file_test (xim, G_FILE_TEST_IS_SYMLINK));
  assert_file (home, "dotfiles/xim", "export FOO=1\n");

  write_file (home, "dotfiles/xim", "");
  g_assert_true (nimfx_settings_login_select (root));
  nimfx_settings_login_deselect (root);
  assert_file (home, "dotfiles/xim", "");
  assert_file (home, ".xim", NULL);

  remove_tree (root);
}

/* .xprofile is a directory here, because root can write to a read-only file. */
static void
test_login_failure (void)
{
  g_autofree gchar *root = make_system_root ();
  const gchar      *config = g_get_user_config_dir ();

  write_file (g_get_home_dir (), ".xprofile/file", "");
  write_file (config, "environment.d/50-input.conf", "GTK_IM_MODULE=mine\n");
  g_assert_false (nimfx_settings_login_select (root));
  nimfx_settings_login_deselect (root);
  assert_file (config, "environment.d/50-input.conf", "GTK_IM_MODULE=mine\n");

  remove_tree (root);
}

static void
test_login_not_installed (void)
{
  g_autofree gchar *root = make_system_root ();
  g_autofree gchar *conf = g_build_filename (root, "etc", "input.d", "nimfx.conf", NULL);

  g_assert_cmpint (g_unlink (conf), ==, 0);
  g_assert_false (nimfx_settings_login_select (root));
  assert_link (root, g_get_user_config_dir (), "environment.d/50-input.conf", NULL);

  remove_tree (root);
}

int
main (int argc, char **argv)
{
  self_exe = argv[0];

  if (argc == 3 && g_strcmp0 (argv[1], "--child") == 0)
    return run_gsettings_child_mode (argv[2]);

  g_test_init (&argc, &argv, G_TEST_OPTION_ISOLATE_DIRS, NULL);

  g_test_add_func ("/nimfx-settings/active-engines-strv", test_active_engines_strv);
  g_test_add_func ("/nimfx-settings/set-engine-active-sync", test_set_engine_active_sync);
  g_test_add_func ("/nimfx-settings/xprofile-append", test_xprofile_append);
  g_test_add_func ("/nimfx-settings/remove-dangling-symlink", test_remove_dangling_symlink);
  g_test_add_func ("/nimfx-settings/group-title-markup", test_group_title_markup);
  g_test_add_func ("/nimfx-settings/wrapper", test_wrapper);
  g_test_add_func ("/nimfx-settings/xkb-join-options", test_xkb_join_options);
  g_test_add_func ("/nimfx-settings/xkb-label", test_xkb_label);
  g_test_add_func ("/nimfx-settings/login/common", test_login_common);
  g_test_add_func ("/nimfx-settings/login/replaces-nimf", test_login_replaces_nimf);
  g_test_add_func ("/nimfx-settings/login/fedora", test_login_fedora);
  g_test_add_func ("/nimfx-settings/login/opensuse", test_login_opensuse);
  g_test_add_func ("/nimfx-settings/login/failure", test_login_failure);
  g_test_add_func ("/nimfx-settings/login/not-installed", test_login_not_installed);

  return g_test_run ();
}
