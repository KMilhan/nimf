/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * test-nimfx-libhangul.c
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

#include "config.h"
#include "nimfx-profile-private.h"
#include <glib.h>
#include <glib/gstdio.h>
#include <math.h>
#include <nimfx.h>
#include <string.h>

extern void  module_register_type (GTypeModule *type_module);
extern GType module_get_type      (void);

typedef struct
{
  gchar             *preedit;
  NimfxPreeditAttr **attrs;
  gint               cursor_pos;
  gint               changed_count;
  gboolean           preedit_active;
  gboolean           changed_while_inactive;
  gint               start_count;
  gint               end_count;
  gint               commit_count;
  gchar             *last_commit;
  gboolean           reset_on_commit;
  gboolean           candidate_visible;
  gint               current_page;
  gint               n_pages;
  gchar             *surrounding_text;
  gint               surrounding_cursor;
  gboolean           surrounding_available;
} CapturedState;

static CapturedState captured;

static void
captured_clear (void)
{
  g_clear_pointer (&captured.preedit, g_free);
  g_clear_pointer (&captured.attrs, nimfx_preedit_attr_freev);
  g_clear_pointer (&captured.last_commit, g_free);
  g_clear_pointer (&captured.surrounding_text, g_free);
  captured.cursor_pos = -1;
  captured.changed_count = 0;
  captured.preedit_active = FALSE;
  captured.changed_while_inactive = FALSE;
  captured.start_count = 0;
  captured.end_count = 0;
  captured.commit_count = 0;
  captured.reset_on_commit = FALSE;
  captured.candidate_visible = FALSE;
  captured.current_page = 0;
  captured.n_pages = 0;
  captured.surrounding_cursor = 0;
  captured.surrounding_available = FALSE;
}

/* Minimal in-process stubs for NimfxEngine and NimfxCandidatable so the real
 * libhangul engine can be exercised without a running daemon or display. */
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
  return NULL;
}

void
nimfx_engine_emit_preedit_start (G_GNUC_UNUSED NimfxEngine    *engine,
                                 G_GNUC_UNUSED NimfxServiceIC *ic)
{
  captured.preedit_active = TRUE;
  captured.start_count++;
}

void
nimfx_engine_emit_preedit_changed (G_GNUC_UNUSED NimfxEngine    *engine,
                                   G_GNUC_UNUSED NimfxServiceIC *ic,
                                   const gchar                  *preedit_string,
                                   NimfxPreeditAttr            **attrs,
                                   gint                          cursor_pos)
{
  if (!captured.preedit_active)
    captured.changed_while_inactive = TRUE;

  g_free (captured.preedit);
  nimfx_preedit_attr_freev (captured.attrs);
  captured.preedit = g_strdup (preedit_string);
  captured.attrs = nimfx_preedit_attrs_copy (attrs);
  captured.cursor_pos = cursor_pos;
  captured.changed_count++;
}

void
nimfx_engine_emit_preedit_end (G_GNUC_UNUSED NimfxEngine    *engine,
                               G_GNUC_UNUSED NimfxServiceIC *ic)
{
  captured.preedit_active = FALSE;
  captured.end_count++;
}

void
nimfx_engine_emit_commit (NimfxEngine    *engine,
                          NimfxServiceIC *ic,
                          const gchar    *text)
{
  captured.commit_count++;
  g_free (captured.last_commit);
  captured.last_commit = g_strdup (text);

  if (captured.reset_on_commit)
  {
    captured.reset_on_commit = FALSE;
    NIMFX_ENGINE_GET_CLASS (engine)->reset (engine, ic);
  }
}

gboolean
nimfx_engine_emit_delete_surrounding (G_GNUC_UNUSED NimfxEngine    *engine,
                                      G_GNUC_UNUSED NimfxServiceIC *ic,
                                      G_GNUC_UNUSED gint            offset,
                                      G_GNUC_UNUSED gint            n_chars)
{
  return FALSE;
}

gboolean
nimfx_engine_get_surrounding (G_GNUC_UNUSED NimfxEngine     *engine,
                              G_GNUC_UNUSED NimfxServiceIC  *ic,
                              gchar                        **text,
                              gint                          *cursor_index)
{
  if (captured.surrounding_available)
  {
    if (text)
      *text = g_strdup (captured.surrounding_text);
    if (cursor_index)
      *cursor_index = captured.surrounding_cursor;
    return TRUE;
  }

  if (text)
    *text = NULL;
  if (cursor_index)
    *cursor_index = 0;
  return FALSE;
}

gboolean
nimfx_service_ic_get_use_preedit (G_GNUC_UNUSED NimfxServiceIC *ic)
{
  return TRUE;
}

gboolean nimfx_candidatable_is_visible (G_GNUC_UNUSED NimfxCandidatable *c) { return captured.candidate_visible; }
void     nimfx_candidatable_show (G_GNUC_UNUSED NimfxCandidatable *c, G_GNUC_UNUSED NimfxServiceIC *ic, G_GNUC_UNUSED gboolean s) { captured.candidate_visible = TRUE; }
void     nimfx_candidatable_hide (G_GNUC_UNUSED NimfxCandidatable *c) { captured.candidate_visible = FALSE; }
void     nimfx_candidatable_clear (G_GNUC_UNUSED NimfxCandidatable *c, G_GNUC_UNUSED NimfxServiceIC *ic) {}
void     nimfx_candidatable_append (G_GNUC_UNUSED NimfxCandidatable *c, G_GNUC_UNUSED const gchar *i1, G_GNUC_UNUSED const gchar *i2) {}
void     nimfx_candidatable_set_page_values (G_GNUC_UNUSED NimfxCandidatable *c, G_GNUC_UNUSED NimfxServiceIC *ic, gint p, gint n, G_GNUC_UNUSED gint l)
{
  captured.current_page = p;
  captured.n_pages = n;
}
void     nimfx_candidatable_set_auxiliary_text (G_GNUC_UNUSED NimfxCandidatable *c, G_GNUC_UNUSED const gchar *t, G_GNUC_UNUSED gint pos) {}
void     nimfx_candidatable_select_first_item_in_page (G_GNUC_UNUSED NimfxCandidatable *c) {}
void     nimfx_candidatable_select_last_item_in_page (G_GNUC_UNUSED NimfxCandidatable *c) {}
void     nimfx_candidatable_select_previous_item (G_GNUC_UNUSED NimfxCandidatable *c) {}
void     nimfx_candidatable_select_next_item (G_GNUC_UNUSED NimfxCandidatable *c) {}
gchar   *nimfx_candidatable_get_selected_text (G_GNUC_UNUSED NimfxCandidatable *c) { return NULL; }

#ifdef NIMFX_ENABLE_PROFILING
void nimfx_profile_begin (G_GNUC_UNUSED NimfxProfileScope *s, G_GNUC_UNUSED NimfxProfilePoint p, G_GNUC_UNUSED gint d) {}
void nimfx_profile_end (G_GNUC_UNUSED NimfxProfileScope *s) {}
#endif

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

static gboolean
send_key_state (NimfxEngine *engine, guint keyval, guint16 keycode, guint32 state)
{
  NimfxEvent event = {
    .key = {
      .type = NIMFX_EVENT_KEY_PRESS,
      .state = state,
      .keyval = keyval,
      .hardware_keycode = keycode,
    }
  };
  return NIMFX_ENGINE_GET_CLASS (engine)->filter_event (engine, NULL, &event);
}

static void
send_key (NimfxEngine *engine, guint keyval, guint16 keycode)
{
  g_assert_true (send_key_state (engine, keyval, keycode, 0));
}

static void
test_preedit_attr_uses_char_length (void)
{
  NimfxEngine *engine = g_object_new (module_get_type (), NULL);
  NimfxEngineClass *klass = NIMFX_ENGINE_GET_CLASS (engine);

  captured_clear ();

  /* Type g (ㅎ), k (ㅏ), s (ㄴ) -> "한" (3 UTF-8 bytes, 1 character). */
  send_key (engine, 'g', 42);
  g_assert_cmpstr (captured.preedit, ==, "ㅎ");
  g_assert_cmpuint (strlen (captured.preedit), ==, 3);
  g_assert_nonnull (captured.attrs);
  g_assert_nonnull (captured.attrs[0]);
  g_assert_cmpuint (captured.attrs[0]->start_index, ==, 0);
  g_assert_cmpuint (captured.attrs[0]->end_index, ==, 1);
  g_assert_cmpint (captured.cursor_pos, ==, 1);

  send_key (engine, 'k', 45);
  send_key (engine, 's', 39);
  g_assert_cmpstr (captured.preedit, ==, "한");
  g_assert_cmpuint (strlen (captured.preedit), ==, 3);
  g_assert_cmpuint (captured.attrs[0]->start_index, ==, 0);
  g_assert_cmpuint (captured.attrs[0]->end_index, ==, 1);
  g_assert_cmpint (captured.cursor_pos, ==, 1);

  /* Reset clears preedit and updates end_index to 0. */
  klass->reset (engine, NULL);
  g_assert_cmpstr (captured.preedit, ==, "");
  g_assert_cmpuint (captured.attrs[0]->start_index, ==, 0);
  g_assert_cmpuint (captured.attrs[0]->end_index, ==, 0);
  g_assert_cmpint (captured.cursor_pos, ==, 0);

  captured_clear ();
  g_object_unref (engine);
}

static void
test_hanja_surrounding_oob (void)
{
  NimfxEngine *engine = g_object_new (module_get_type (), NULL);

  captured_clear ();
  captured.surrounding_available = TRUE;
  captured.surrounding_text = g_strdup ("한글");
  captured.surrounding_cursor = 10;
  g_assert_false (send_key_state (engine, NIMFX_KEY_Hangul_Hanja, 0, 0));
  g_assert_false (captured.candidate_visible);

  g_free (captured.surrounding_text);
  captured.surrounding_text = g_strdup ("\xff\xfe");
  captured.surrounding_cursor = 1;
  g_assert_false (send_key_state (engine, NIMFX_KEY_Hangul_Hanja, 0, 0));
  g_assert_false (captured.candidate_visible);

  captured_clear ();
  g_object_unref (engine);
}

static void
test_candidate_scrolled_bounds (void)
{
  NimfxEngine *engine = g_object_new (module_get_type (), NULL);
  NimfxEngineClass *klass = NIMFX_ENGINE_GET_CLASS (engine);

  captured_clear ();
  /* With hanja_list == NULL this must return immediately. */
  klass->candidate_scrolled (engine, NULL, 5.0);
  g_assert_cmpint (captured.current_page, ==, 0);

  /* 'r' (ㄱ, keycode 27) + Hangul_Hanja opens symbol candidates (>1 page). */
  send_key (engine, 'r', 27);
  send_key (engine, NIMFX_KEY_Hangul_Hanja, 0);
  g_assert_true (captured.candidate_visible);
  g_assert_cmpint (captured.n_pages, >, 1);

  klass->candidate_scrolled (engine, NULL, 999.0);
  g_assert_cmpint (captured.current_page, ==, captured.n_pages);

  klass->candidate_scrolled (engine, NULL, 0.0);
  g_assert_cmpint (captured.current_page, ==, 1);

  klass->candidate_scrolled (engine, NULL, NAN);
  g_assert_cmpint (captured.current_page, ==, 1);

  klass->candidate_scrolled (engine, NULL, INFINITY);
  g_assert_cmpint (captured.current_page, ==, captured.n_pages);

  klass->candidate_scrolled (engine, NULL, -INFINITY);
  g_assert_cmpint (captured.current_page, ==, 1);

  klass->reset (engine, NULL);
  captured_clear ();
  g_object_unref (engine);
}

static void
test_super_punctuation_passthrough (void)
{
  NimfxEngine *engine = g_object_new (module_get_type (), NULL);

  captured_clear ();
  g_assert_false (send_key_state (engine, '.', 60, NIMFX_SUPER_MASK));
  g_assert_false (send_key_state (engine, '/', 61, NIMFX_SUPER_MASK));
  g_assert_false (send_key_state (engine, '.', 60, NIMFX_MOD4_MASK));
  g_assert_false (send_key_state (engine, '/', 61, NIMFX_MOD4_MASK));
  g_assert_cmpint (captured.commit_count, ==, 0);

  captured_clear ();
  g_object_unref (engine);
}

static void
test_leading_consonant_reentrant_reset (void)
{
  g_autoptr(GSettings) settings = g_settings_new ("org.nimfx.engines.nimfx-libhangul");
  NimfxEngine *engine;

  g_settings_set_boolean (settings, "double-consonant-rule", FALSE);
  g_settings_set_boolean (settings, "ignore-reset-in-commit-cb", FALSE);
  engine = g_object_new (module_get_type (), NULL);

  captured_clear ();
  send_key (engine, 'r', 27);
  g_assert_cmpstr (captured.preedit, ==, "ㄱ");

  captured.reset_on_commit = TRUE;
  send_key (engine, 'r', 27);
  g_assert_cmpint (captured.commit_count, ==, 1);
  g_assert_cmpstr (captured.last_commit, ==, "ㄱ");
  g_assert_false (captured.changed_while_inactive);
  g_assert_true (captured.preedit_active);
  g_assert_cmpstr (captured.preedit, ==, "ㄱ");

  NIMFX_ENGINE_GET_CLASS (engine)->reset (engine, NULL);
  g_assert_cmpint (captured.commit_count, ==, 2);
  g_assert_cmpstr (captured.last_commit, ==, "ㄱ");
  g_assert_false (captured.preedit_active);

  g_settings_set_boolean (settings, "ignore-reset-in-commit-cb", TRUE);
  captured_clear ();
  send_key (engine, 'r', 27);
  captured.reset_on_commit = TRUE;
  send_key (engine, 'r', 27);
  g_assert_cmpint (captured.commit_count, ==, 1);
  g_assert_cmpstr (captured.last_commit, ==, "ㄱ");
  g_assert_false (captured.changed_while_inactive);
  g_assert_cmpstr (captured.preedit, ==, "ㄱ");

  NIMFX_ENGINE_GET_CLASS (engine)->reset (engine, NULL);
  captured_clear ();
  g_object_unref (engine);
}

int
main (int argc, char **argv)
{
  g_autofree gchar *schema_dir = g_dir_make_tmp ("nimfx-test-libhangul-XXXXXX", NULL);
  g_assert_nonnull (schema_dir);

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

  g_setenv ("GSETTINGS_SCHEMA_DIR", schema_dir, TRUE);
  g_setenv ("GSETTINGS_BACKEND", "memory", TRUE);

  GTypeModule *module = g_object_new (test_type_module_get_type (), NULL);
  g_assert_true (g_type_module_use (module));

  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/libhangul/preedit-attr-char-length",
                   test_preedit_attr_uses_char_length);
  g_test_add_func ("/libhangul/hanja-surrounding-oob",
                   test_hanja_surrounding_oob);
  g_test_add_func ("/libhangul/candidate-scrolled-bounds",
                   test_candidate_scrolled_bounds);
  g_test_add_func ("/libhangul/super-punctuation-passthrough",
                   test_super_punctuation_passthrough);
  g_test_add_func ("/libhangul/leading-consonant-reentrant-reset",
                   test_leading_consonant_reentrant_reset);
  gint status = g_test_run ();

  g_autofree gchar *compiled = g_build_filename (schema_dir, "gschemas.compiled", NULL);
  g_unlink (compiled);
  g_rmdir (schema_dir);
  return status;
}
