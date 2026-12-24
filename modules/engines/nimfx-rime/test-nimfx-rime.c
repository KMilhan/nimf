/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * test-nimfx-rime.c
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

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include <glib.h>
#include <glib/gstdio.h>
#include <math.h>
#include <nimfx.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static gint dummy_candidatable;

/* Minimal in-process stubs for NimfxEngine and NimfxCandidatable so the real
 * rime engine can be exercised without a running daemon or display. */
G_DEFINE_ABSTRACT_TYPE (NimfxEngine, nimfx_engine, G_TYPE_OBJECT)

static void
nimfx_engine_init (G_GNUC_UNUSED NimfxEngine *engine)
{
}

static void
nimfx_engine_class_init (G_GNUC_UNUSED NimfxEngineClass *klass)
{
}

NimfxCandidatable *
nimfx_engine_get_candidatable (G_GNUC_UNUSED NimfxEngine *engine)
{
  return (NimfxCandidatable *) &dummy_candidatable;
}

void
nimfx_engine_emit_preedit_start (G_GNUC_UNUSED NimfxEngine    *engine,
                                 G_GNUC_UNUSED NimfxServiceIC *ic)
{
}

void
nimfx_engine_emit_preedit_changed (G_GNUC_UNUSED NimfxEngine    *engine,
                                   G_GNUC_UNUSED NimfxServiceIC *ic,
                                   G_GNUC_UNUSED const gchar    *preedit_string,
                                   G_GNUC_UNUSED NimfxPreeditAttr **attrs,
                                   G_GNUC_UNUSED gint           cursor_pos)
{
}

void
nimfx_engine_emit_preedit_end (G_GNUC_UNUSED NimfxEngine    *engine,
                               G_GNUC_UNUSED NimfxServiceIC *ic)
{
}

void
nimfx_engine_emit_commit (G_GNUC_UNUSED NimfxEngine    *engine,
                          G_GNUC_UNUSED NimfxServiceIC *ic,
                          G_GNUC_UNUSED const gchar    *text)
{
}

void
nimfx_engine_status_changed (G_GNUC_UNUSED NimfxEngine *engine)
{
}

gboolean
nimfx_service_ic_get_use_preedit (G_GNUC_UNUSED NimfxServiceIC *ic)
{
  return TRUE;
}

gboolean nimfx_candidatable_is_visible (G_GNUC_UNUSED NimfxCandidatable *c) { return FALSE; }
void     nimfx_candidatable_show (G_GNUC_UNUSED NimfxCandidatable *c, G_GNUC_UNUSED NimfxServiceIC *ic, G_GNUC_UNUSED gboolean s) {}
void     nimfx_candidatable_hide (G_GNUC_UNUSED NimfxCandidatable *c) {}
void     nimfx_candidatable_clear (G_GNUC_UNUSED NimfxCandidatable *c, G_GNUC_UNUSED NimfxServiceIC *ic) {}
void     nimfx_candidatable_append (G_GNUC_UNUSED NimfxCandidatable *c, G_GNUC_UNUSED const gchar *i1, G_GNUC_UNUSED const gchar *i2) {}
void     nimfx_candidatable_set_page_values (G_GNUC_UNUSED NimfxCandidatable *c, G_GNUC_UNUSED NimfxServiceIC *ic, G_GNUC_UNUSED gint p, G_GNUC_UNUSED gint n, G_GNUC_UNUSED gint l) {}
void     nimfx_candidatable_set_auxiliary_text (G_GNUC_UNUSED NimfxCandidatable *c, G_GNUC_UNUSED const gchar *t, G_GNUC_UNUSED gint pos) {}
void     nimfx_candidatable_select_item_by_index_in_page (G_GNUC_UNUSED NimfxCandidatable *c, G_GNUC_UNUSED gint i) {}

/* Include implementation so static helpers and notification dispatch can be
 * tested directly without exporting private symbols from libnimfx-rime.so. */
#include "nimfx-rime.c"

typedef struct
{
  GTypeModule parent_instance;
} TestTypeModule;

typedef struct
{
  GTypeModuleClass parent_class;
} TestTypeModuleClass;

G_DEFINE_TYPE (TestTypeModule, test_type_module, G_TYPE_TYPE_MODULE)

static gboolean
test_type_module_load (G_GNUC_UNUSED GTypeModule *module)
{
  module_register_type (module);
  return TRUE;
}

static void
test_type_module_unload (G_GNUC_UNUSED GTypeModule *module)
{
}

static void
test_type_module_init (G_GNUC_UNUSED TestTypeModule *self)
{
}

static void
test_type_module_class_init (TestTypeModuleClass *klass)
{
  GTypeModuleClass *module_class = G_TYPE_MODULE_CLASS (klass);
  module_class->load = test_type_module_load;
  module_class->unload = test_type_module_unload;
}

static void
drain_main_context (void)
{
  while (g_main_context_iteration (NULL, FALSE))
    ;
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
      g_autofree gchar *child = g_build_filename (path, name, NULL);
      if (g_file_test (child, G_FILE_TEST_IS_DIR) &&
          !g_file_test (child, G_FILE_TEST_IS_SYMLINK))
        remove_tree (child);
      else
        g_unlink (child);
    }

    g_dir_close (dir);
  }

  g_rmdir (path);
}

static gpointer
notify_thread_func (gpointer data)
{
  RimeSessionId session_id = GPOINTER_TO_SIZE (data);

  on_notification (NULL, session_id, "option", "!simplification");
  return NULL;
}

static gpointer
notify_spam_thread_func (gpointer data)
{
  gint *stop = data;

  while (!g_atomic_int_get (stop))
  {
    on_notification (NULL, 0, "option", "simplification");
    on_notification (NULL, 0, "option", "!simplification");
    g_usleep (1000);
  }

  return NULL;
}

static void
test_cursor_byte_to_char (void)
{
  const gchar *text = "你好a";

  g_assert_cmpint (nimfx_rime_cursor_byte_to_char (NULL, 3), ==, 0);
  g_assert_cmpint (nimfx_rime_cursor_byte_to_char (text, -1), ==, 0);
  g_assert_cmpint (nimfx_rime_cursor_byte_to_char (text, 0), ==, 0);
  g_assert_cmpint (nimfx_rime_cursor_byte_to_char (text, 3), ==, 1);
  g_assert_cmpint (nimfx_rime_cursor_byte_to_char (text, 6), ==, 2);
  g_assert_cmpint (nimfx_rime_cursor_byte_to_char (text, 7), ==, 3);
  g_assert_cmpint (nimfx_rime_cursor_byte_to_char (text, 99), ==, 3);
}

static void
test_multi_instance_and_lifecycle (void)
{
  if (!g_file_test ("/usr/share/rime-data", G_FILE_TEST_IS_DIR))
  {
    g_test_skip ("/usr/share/rime-data is not installed");
    return;
  }

  NimfxEngine *e1 = g_object_new (module_get_type (), NULL);
  NimfxEngine *e2 = g_object_new (module_get_type (), NULL);
  NimfxRime *r2 = NIMFX_RIME (e2);
  RimeSessionId s2 = r2->session_id;
  GThread *thread;

  g_assert_cmpuint ((gulong) s2, !=, 0);
  g_settings_set_boolean (r2->settings, "simplification", TRUE);

  /* Finalize the first instance (which registered the global handler) before
   * firing notifications so any dangling raw pointer triggers a UAF. */
  g_object_unref (e1);

  thread = g_thread_new ("rime-notify", notify_thread_func, GSIZE_TO_POINTER (s2));
  g_thread_join (thread);
  drain_main_context ();
  g_assert_false (g_settings_get_boolean (r2->settings, "simplification"));

  on_notification (NULL, 0, "option", "simplification");
  drain_main_context ();
  g_assert_true (g_settings_get_boolean (r2->settings, "simplification"));

  /* Candidate scrolling with out-of-range values must terminate cleanly. */
  r2->n_pages = 3;
  r2->current_page = 1;
  on_candidate_scrolled (e2, NULL, 999.0);
  on_candidate_scrolled (e2, NULL, 0.0);
  on_candidate_scrolled (e2, NULL, NAN);

  /* Wayland mode must not swallow Ctrl+C or bare ASCII/digits/spaces when
   * Rime returns FALSE with no composition. */
  g_setenv ("XDG_SESSION_TYPE", "wayland", TRUE);
  nimfx_rime_get_api ()->set_option (r2->session_id, "ascii_mode", True);

  {
    NimfxEvent ctrl_c = {
      .key = { .type = NIMFX_EVENT_KEY_PRESS, .state = NIMFX_CONTROL_MASK, .keyval = NIMFX_KEY_c }
    };
    guint bare_keys[] = { NIMFX_KEY_a, NIMFX_KEY_1, NIMFX_KEY_space };
    guint i;

    g_assert_false (nimfx_rime_filter_event (e2, NULL, &ctrl_c));

    for (i = 0; i < G_N_ELEMENTS (bare_keys); i++)
    {
      NimfxEvent event = {
        .key = { .type = NIMFX_EVENT_KEY_PRESS, .state = 0, .keyval = bare_keys[i] }
      };
      g_assert_false (nimfx_rime_filter_event (e2, NULL, &event));
    }
  }

  /* Repeatedly finalize instances while a worker thread delivers notifications
   * so any strong ref held on the worker thread would race finalization. */
  {
    gint stop = 0;
    GThread *spam_thread = g_thread_new ("rime-notify-spam",
                                         notify_spam_thread_func, &stop);
    for (gint i = 0; i < 20; i++)
    {
      NimfxEngine *temp = g_object_new (module_get_type (), NULL);
      g_object_unref (temp);
      g_thread_yield ();
    }
    g_atomic_int_set (&stop, 1);
    g_thread_join (spam_thread);
    drain_main_context ();
  }

  g_object_unref (e2);
  drain_main_context ();
}

#ifdef HAVE_RIME_SET_LOG_HANDLER
static void
quiet_rime_log_handler (G_GNUC_UNUSED void        *user_data,
                        G_GNUC_UNUSED RimeLogLevel level,
                        G_GNUC_UNUSED const char  *file,
                        G_GNUC_UNUSED int          line,
                        G_GNUC_UNUSED const char  *message)
{
}
#endif

static void
prebuild_user_data (RimeApi     *api,
                    const gchar *user_data_dir)
{
  RIME_STRUCT (RimeTraits, traits);

  traits.shared_data_dir        = "/usr/share/rime-data";
  traits.user_data_dir          = user_data_dir;
  traits.distribution_name      = "Rime";
  traits.distribution_code_name = "nimfx-rime";
  traits.distribution_version   = RIME_API_AVAILABLE (api, get_version)
                                    ? api->get_version () : "unknown";
  traits.app_name               = "nimfx-rime";
  traits.min_log_level          = 3;
  traits.log_dir                = "";
  if (RIME_API_AVAILABLE (api, setup))
    api->setup (&traits);
  api->initialize (&traits);
  api->start_maintenance (False);
  if (RIME_API_AVAILABLE (api, join_maintenance_thread))
    api->join_maintenance_thread ();
  api->finalize ();
}

int
main (int argc, char **argv)
{
  g_autofree gchar *tmp_root = g_dir_make_tmp ("nimfx-test-rime-XXXXXX", NULL);
  g_autofree gchar *schema_dir = g_build_filename (tmp_root, "schemas", NULL);
  g_autofree gchar *config_dir = g_build_filename (tmp_root, "config", NULL);

  g_assert_nonnull (tmp_root);
  g_assert_cmpint (g_mkdir_with_parents (schema_dir, 0700), ==, 0);
  g_assert_cmpint (g_mkdir_with_parents (config_dir, 0700), ==, 0);

  gchar *compile_argv[] = {
    "glib-compile-schemas",
    "--targetdir", schema_dir,
    SCHEMA_SRCDIR,
    NULL
  };
  gint exit_status = 0;
  g_assert_true (g_spawn_sync (NULL, compile_argv, NULL, G_SPAWN_SEARCH_PATH,
                               NULL, NULL, NULL, NULL, &exit_status, NULL));
  g_assert_cmpint (exit_status, ==, 0);

  g_setenv ("XDG_CONFIG_HOME", config_dir, TRUE);
  g_setenv ("GSETTINGS_SCHEMA_DIR", schema_dir, TRUE);
  g_setenv ("GSETTINGS_BACKEND", "memory", TRUE);
  g_setenv ("TMPDIR", tmp_root, TRUE);  /* for the logs of librime */
  g_unsetenv ("XDG_SESSION_TYPE");

  /* Prebuild the isolated user_data_dir with a single schema so tests start
   * quickly without racing initial maintenance or spamming compiler logs. */
  if (g_file_test ("/usr/share/rime-data", G_FILE_TEST_IS_DIR))
  {
    g_autofree gchar *user_data_dir = g_build_filename (config_dir, "nimfx", "rime", NULL);
    g_autofree gchar *default_yaml = g_build_filename (user_data_dir, "default.yaml", NULL);
    pid_t pid;
    int status;

    g_assert_cmpint (g_mkdir_with_parents (user_data_dir, 0700), ==, 0);
    if (g_file_test ("/usr/share/rime-data/luna_pinyin.schema.yaml", G_FILE_TEST_EXISTS))
      g_assert_true (g_file_set_contents (default_yaml,
                                          "config_version: '0.1'\n"
                                          "schema_list:\n"
                                          "  - schema: luna_pinyin\n",
                                          -1, NULL));

    RimeApi *api = nimfx_rime_get_api ();
#ifdef HAVE_RIME_SET_LOG_HANDLER
    if (RIME_API_AVAILABLE (api, set_log_handler))
      api->set_log_handler (quiet_rime_log_handler, NULL);
#endif

    /* Before 1.13, librime aborts when a process calls setup() twice, and the
     * engine under test calls it too. */
    pid = fork ();
    g_assert_cmpint (pid, >=, 0);
    if (pid == 0)
    {
      prebuild_user_data (api, user_data_dir);
      _exit (0);
    }
    g_assert_cmpint (waitpid (pid, &status, 0), ==, pid);
    g_assert_cmpint (status, ==, 0);
  }

  GTypeModule *module = g_object_new (test_type_module_get_type (), NULL);
  g_assert_true (g_type_module_use (module));

  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/rime/cursor-byte-to-char", test_cursor_byte_to_char);
  g_test_add_func ("/rime/multi-instance-and-lifecycle",
                   test_multi_instance_and_lifecycle);
  gint status = g_test_run ();

  drain_main_context ();
  remove_tree (tmp_root);
  return status;
}
