/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * test-nimf-anthy.c
 * This file is part of Nimf.
 *
 * Nimf is free software: you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as published
 * by the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Nimf is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program;  If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"
#include <glib.h>
#include <glib/gstdio.h>
#include <math.h>
#include <nimf.h>

extern void  module_register_type (GTypeModule *type_module);
extern GType module_get_type      (void);

typedef struct
{
  gchar            *preedit;
  NimfPreeditAttr **attrs;
  gint              cursor_pos;
  gboolean          preedit_active;
  gboolean          changed_while_inactive;
  gint              commit_count;
  gchar            *last_commit;
  gboolean          candidate_visible;
  gint              current_page;
  gint              n_pages;
  gint              selected_index;
} CapturedState;

static CapturedState captured;

static void
captured_clear (void)
{
  g_clear_pointer (&captured.preedit, g_free);
  g_clear_pointer (&captured.attrs, nimf_preedit_attr_freev);
  g_clear_pointer (&captured.last_commit, g_free);
  captured.cursor_pos = -1;
  captured.preedit_active = FALSE;
  captured.changed_while_inactive = FALSE;
  captured.commit_count = 0;
  captured.candidate_visible = FALSE;
  captured.current_page = 0;
  captured.n_pages = 0;
  captured.selected_index = -1;
}

G_DEFINE_ABSTRACT_TYPE (NimfEngine, nimf_engine, G_TYPE_OBJECT)

static void
nimf_engine_init (G_GNUC_UNUSED NimfEngine *engine)
{
}

static void
nimf_engine_class_init (G_GNUC_UNUSED NimfEngineClass *klass)
{
}

NimfCandidatable *
nimf_engine_get_candidatable (G_GNUC_UNUSED NimfEngine *engine)
{
  return NULL;
}

void
nimf_engine_emit_preedit_start (G_GNUC_UNUSED NimfEngine    *engine,
                                G_GNUC_UNUSED NimfServiceIC *ic)
{
  captured.preedit_active = TRUE;
}

void
nimf_engine_emit_preedit_changed (G_GNUC_UNUSED NimfEngine    *engine,
                                  G_GNUC_UNUSED NimfServiceIC *ic,
                                  const gchar                 *preedit_string,
                                  NimfPreeditAttr            **attrs,
                                  gint                         cursor_pos)
{
  if (!captured.preedit_active)
    captured.changed_while_inactive = TRUE;

  g_free (captured.preedit);
  nimf_preedit_attr_freev (captured.attrs);
  captured.preedit = g_strdup (preedit_string);
  captured.attrs = nimf_preedit_attrs_copy (attrs);
  captured.cursor_pos = cursor_pos;
}

void
nimf_engine_emit_preedit_end (G_GNUC_UNUSED NimfEngine    *engine,
                              G_GNUC_UNUSED NimfServiceIC *ic)
{
  captured.preedit_active = FALSE;
}

void
nimf_engine_emit_commit (G_GNUC_UNUSED NimfEngine    *engine,
                         G_GNUC_UNUSED NimfServiceIC *ic,
                         const gchar                 *text)
{
  captured.commit_count++;
  g_free (captured.last_commit);
  captured.last_commit = g_strdup (text);
}

gboolean
nimf_service_ic_get_use_preedit (G_GNUC_UNUSED NimfServiceIC *ic)
{
  return TRUE;
}

gboolean nimf_candidatable_is_visible (G_GNUC_UNUSED NimfCandidatable *c) { return captured.candidate_visible; }
void     nimf_candidatable_show (G_GNUC_UNUSED NimfCandidatable *c, G_GNUC_UNUSED NimfServiceIC *ic, G_GNUC_UNUSED gboolean s) { captured.candidate_visible = TRUE; }
void     nimf_candidatable_hide (G_GNUC_UNUSED NimfCandidatable *c) { captured.candidate_visible = FALSE; }
void     nimf_candidatable_clear (G_GNUC_UNUSED NimfCandidatable *c, G_GNUC_UNUSED NimfServiceIC *ic) {}
void     nimf_candidatable_append (G_GNUC_UNUSED NimfCandidatable *c, G_GNUC_UNUSED const gchar *i1, G_GNUC_UNUSED const gchar *i2) {}
void     nimf_candidatable_set_page_values (G_GNUC_UNUSED NimfCandidatable *c, G_GNUC_UNUSED NimfServiceIC *ic, gint p, gint n, G_GNUC_UNUSED gint l)
{
  captured.current_page = p;
  captured.n_pages = n;
}
void     nimf_candidatable_set_auxiliary_text (G_GNUC_UNUSED NimfCandidatable *c, G_GNUC_UNUSED const gchar *t, G_GNUC_UNUSED gint pos) {}
void     nimf_candidatable_select_first_item_in_page (G_GNUC_UNUSED NimfCandidatable *c) { captured.selected_index = 0; }
void     nimf_candidatable_select_last_item_in_page (G_GNUC_UNUSED NimfCandidatable *c) {}
void     nimf_candidatable_select_previous_item (G_GNUC_UNUSED NimfCandidatable *c) {}
void     nimf_candidatable_select_next_item (G_GNUC_UNUSED NimfCandidatable *c) {}
void     nimf_candidatable_select_item_by_index_in_page (G_GNUC_UNUSED NimfCandidatable *c, gint i) { captured.selected_index = i; }
gint     nimf_candidatable_get_selected_index (G_GNUC_UNUSED NimfCandidatable *c) { return captured.selected_index; }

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
send_key_full (NimfEngine *engine, guint keyval, guint32 keycode, guint32 state)
{
  NimfEvent event = {
    .key = {
      .type = NIMF_EVENT_KEY_PRESS,
      .state = state,
      .keyval = keyval,
      .hardware_keycode = keycode,
    }
  };
  return NIMF_ENGINE_GET_CLASS (engine)->filter_event (engine, NULL, &event);
}

static void
send_key (NimfEngine *engine, guint keyval)
{
  g_assert_true (send_key_full (engine, keyval, 0, 0));
}

static void
send_text (NimfEngine *engine, const gchar *keys)
{
  for (const gchar *p = keys; *p != '\0'; p++)
    send_key (engine, (guint) *p);
}

static void
test_kana_conversion_updates_preedit_attrs (void)
{
  NimfEngine *engine = g_object_new (module_get_type (), NULL);
  NimfEngineClass *klass = NIMF_ENGINE_GET_CLASS (engine);

  captured_clear ();

  /* Type "nihongo" -> "にほんご" (4 characters). */
  const gchar *keys = "nihongo";
  for (const gchar *p = keys; *p != '\0'; p++)
    send_key (engine, (guint) *p);

  g_assert_cmpstr (captured.preedit, ==, "にほんご");
  g_assert_cmpuint (captured.attrs[0]->start_index, ==, 0);
  g_assert_cmpuint (captured.attrs[0]->end_index, ==, 4);
  g_assert_cmpuint (captured.attrs[1]->end_index, ==, 0);

  /* Convert with Space so preedit length shrinks and highlight attr is set. */
  send_key (engine, NIMF_KEY_space);
  glong converted_len = g_utf8_strlen (captured.preedit, -1);
  g_assert_cmpint (converted_len, >, 0);
  g_assert_cmpuint (captured.attrs[0]->end_index, ==, (guint) converted_len);
  g_assert_cmpuint (captured.attrs[1]->end_index, >, 0);

  /* Convert back to Hiragana (F6): attrs[0] must match new length and highlight
   * attrs[1] must be cleared instead of keeping stale offsets. */
  send_key (engine, NIMF_KEY_F6);
  glong hira_len = g_utf8_strlen (captured.preedit, -1);
  g_assert_cmpstr (captured.preedit, ==, "にほんご");
  g_assert_cmpuint (captured.attrs[0]->start_index, ==, 0);
  g_assert_cmpuint (captured.attrs[0]->end_index, ==, (guint) hira_len);
  g_assert_cmpuint (captured.attrs[1]->start_index, ==, 0);
  g_assert_cmpuint (captured.attrs[1]->end_index, ==, 0);
  g_assert_cmpint (captured.cursor_pos, ==, (gint) hira_len);

  /* Convert to Katakana (F7) after Space conversion as well. */
  send_key (engine, NIMF_KEY_space);
  send_key (engine, NIMF_KEY_F7);
  glong kata_len = g_utf8_strlen (captured.preedit, -1);
  g_assert_cmpstr (captured.preedit, ==, "ニホンゴ");
  g_assert_cmpuint (captured.attrs[0]->start_index, ==, 0);
  g_assert_cmpuint (captured.attrs[0]->end_index, ==, (guint) kata_len);
  g_assert_cmpuint (captured.attrs[1]->start_index, ==, 0);
  g_assert_cmpuint (captured.attrs[1]->end_index, ==, 0);
  g_assert_cmpint (captured.cursor_pos, ==, (gint) kata_len);

  klass->reset (engine, NULL);
  captured_clear ();
  g_object_unref (engine);
}

static void
test_pc104_bracket_at_zero_offset (void)
{
  g_autoptr(GSettings) settings = g_settings_new ("org.nimf.engines.nimf-anthy");
  NimfEngine *engine;

  g_settings_set_string (settings, "get-method-infos", "pc104");
  engine = g_object_new (module_get_type (), NULL);

  captured_clear ();
  /* Empty preedit with '[' (keycode 34) and ']' (keycode 35). */
  g_assert_true (send_key_full (engine, '[', 34, 0));
  g_assert_true (send_key_full (engine, ']', 35, 0));

  /* Non-empty preedit with cursor moved back to byte offset 0. */
  g_assert_true (send_key_full (engine, 't', 28, 0));
  g_assert_true (send_key_full (engine, NIMF_KEY_Left, 0, 0));
  g_assert_cmpint (captured.cursor_pos, ==, 0);
  g_assert_true (send_key_full (engine, '[', 34, 0));
  g_assert_true (send_key_full (engine, ']', 35, 0));

  NIMF_ENGINE_GET_CLASS (engine)->reset (engine, NULL);
  g_settings_set_string (settings, "get-method-infos", "romaji");
  captured_clear ();
  g_object_unref (engine);
}

static void
test_enter_commits_and_consumes (void)
{
  NimfEngine *engine = g_object_new (module_get_type (), NULL);

  captured_clear ();
  g_assert_false (send_key_full (engine, NIMF_KEY_Return, 0, 0));
  g_assert_false (send_key_full (engine, NIMF_KEY_KP_Enter, 0, 0));

  send_key (engine, 'a');
  g_assert_true (send_key_full (engine, NIMF_KEY_Return, 0, 0));
  g_assert_cmpint (captured.commit_count, ==, 1);
  g_assert_cmpstr (captured.last_commit, ==, "あ");
  g_assert_false (captured.changed_while_inactive);

  send_key (engine, 'i');
  g_assert_true (send_key_full (engine, NIMF_KEY_KP_Enter, 0, 0));
  g_assert_cmpint (captured.commit_count, ==, 2);
  g_assert_cmpstr (captured.last_commit, ==, "い");
  g_assert_false (captured.changed_while_inactive);

  captured_clear ();
  g_object_unref (engine);
}

static void
test_romaji_non_consonant_double (void)
{
  NimfEngine *engine = g_object_new (module_get_type (), NULL);
  NimfEngineClass *klass = NIMF_ENGINE_GET_CLASS (engine);
  const gchar *cases[] = { "2000", "11", "AA", "??" };
  guint i;

  for (i = 0; i < G_N_ELEMENTS (cases); i++)
  {
    captured_clear ();
    send_text (engine, cases[i]);
    g_assert_cmpstr (captured.preedit, ==, cases[i]);
    klass->reset (engine, NULL);
  }

  captured_clear ();
  send_text (engine, "kka");
  g_assert_cmpstr (captured.preedit, ==, "っか");

  klass->reset (engine, NULL);
  captured_clear ();
  g_object_unref (engine);
}

static void
test_candidate_scrolled_and_page2 (void)
{
  NimfEngine *engine = g_object_new (module_get_type (), NULL);
  NimfEngineClass *klass = NIMF_ENGINE_GET_CLASS (engine);

  captured_clear ();
  send_text (engine, "kan");
  send_key (engine, NIMF_KEY_space);
  g_assert_true (captured.candidate_visible);
  g_assert_cmpint (captured.n_pages, >, 1);

  klass->candidate_scrolled (engine, NULL, 999.0);
  g_assert_cmpint (captured.current_page, ==, captured.n_pages);

  klass->candidate_scrolled (engine, NULL, 0.0);
  g_assert_cmpint (captured.current_page, ==, 1);

  klass->candidate_scrolled (engine, NULL, NAN);
  g_assert_cmpint (captured.current_page, ==, 1);

  /* Selecting digit '2' on page 2 must stay on page 2 and highlight slot 1. */
  send_key (engine, NIMF_KEY_Page_Down);
  g_assert_cmpint (captured.current_page, ==, 2);
  send_key (engine, NIMF_KEY_2);
  g_assert_cmpint (captured.current_page, ==, 2);
  g_assert_cmpint (captured.selected_index, ==, 1);

  klass->reset (engine, NULL);
  captured_clear ();
  g_object_unref (engine);
}

static void
test_multiple_instances (void)
{
  NimfEngine *e1 = g_object_new (module_get_type (), NULL);
  NimfEngine *e2 = g_object_new (module_get_type (), NULL);

  captured_clear ();
  send_text (e1, "ka");
  send_key (e1, NIMF_KEY_space);
  send_text (e2, "ki");
  send_key (e2, NIMF_KEY_space);

  g_object_unref (e1);

  send_key (e2, NIMF_KEY_Return);
  g_assert_cmpint (captured.commit_count, ==, 1);
  g_object_unref (e2);
  captured_clear ();
}

static void
test_modifiers_not_swallowed (void)
{
  NimfEngine *engine = g_object_new (module_get_type (), NULL);
  guint32 states[] = {
    NIMF_MOD1_MASK,
    NIMF_CONTROL_MASK | NIMF_SHIFT_MASK,
    NIMF_MOD4_MASK,
    NIMF_SUPER_MASK,
    NIMF_HYPER_MASK,
    NIMF_META_MASK
  };
  guint i;

  captured_clear ();
  for (i = 0; i < G_N_ELEMENTS (states); i++)
    g_assert_false (send_key_full (engine, 'a', 0, states[i]));

  captured_clear ();
  g_object_unref (engine);
}

static void
test_candidate_visible_f6_f7_and_enter (void)
{
  NimfEngine *engine = g_object_new (module_get_type (), NULL);
  NimfEngineClass *klass = NIMF_ENGINE_GET_CLASS (engine);

  captured_clear ();
  send_text (engine, "nihongo");
  send_key (engine, NIMF_KEY_space);
  g_assert_true (captured.candidate_visible);

  /* F6 while candidate popup is visible hides popup and clears highlight. */
  send_key (engine, NIMF_KEY_F6);
  g_assert_false (captured.candidate_visible);
  g_assert_cmpstr (captured.preedit, ==, "にほんご");
  g_assert_cmpuint (captured.attrs[1]->end_index, ==, 0);

  /* F7 while candidate popup is visible hides popup and clears highlight. */
  send_key (engine, NIMF_KEY_space);
  g_assert_true (captured.candidate_visible);
  send_key (engine, NIMF_KEY_F7);
  g_assert_false (captured.candidate_visible);
  g_assert_cmpstr (captured.preedit, ==, "ニホンゴ");
  g_assert_cmpuint (captured.attrs[1]->end_index, ==, 0);

  /* KP_Enter commits and clears conversion context. */
  send_key (engine, NIMF_KEY_space);
  g_assert_true (captured.candidate_visible);
  send_key (engine, NIMF_KEY_KP_Enter);
  g_assert_false (captured.candidate_visible);
  g_assert_cmpint (captured.commit_count, ==, 1);

  klass->reset (engine, NULL);
  g_assert_cmpint (captured.commit_count, ==, 1);

  captured_clear ();
  g_object_unref (engine);
}

int
main (int argc, char **argv)
{
  g_autofree gchar *schema_dir = g_dir_make_tmp ("nimf-test-anthy-XXXXXX", NULL);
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
  g_test_add_func ("/anthy/kana-conversion-updates-preedit-attrs",
                   test_kana_conversion_updates_preedit_attrs);
  g_test_add_func ("/anthy/pc104-bracket-at-zero-offset",
                   test_pc104_bracket_at_zero_offset);
  g_test_add_func ("/anthy/enter-commits-and-consumes",
                   test_enter_commits_and_consumes);
  g_test_add_func ("/anthy/romaji-non-consonant-double",
                   test_romaji_non_consonant_double);
  g_test_add_func ("/anthy/candidate-scrolled-and-page2",
                   test_candidate_scrolled_and_page2);
  g_test_add_func ("/anthy/multiple-instances",
                   test_multiple_instances);
  g_test_add_func ("/anthy/modifiers-not-swallowed",
                   test_modifiers_not_swallowed);
  g_test_add_func ("/anthy/candidate-visible-f6-f7-and-enter",
                   test_candidate_visible_f6_f7_and_enter);
  /* Keep one instance alive across subtests so libanthy initializes and quits
   * once (repeated anthy_init/anthy_quit cycles leak inside libanthydic). */
  NimfEngine *keepalive = g_object_new (module_get_type (), NULL);

  gint status = g_test_run ();

  g_object_unref (keepalive);

  g_autofree gchar *compiled = g_build_filename (schema_dir, "gschemas.compiled", NULL);
  g_unlink (compiled);
  g_rmdir (schema_dir);
  return status;
}
