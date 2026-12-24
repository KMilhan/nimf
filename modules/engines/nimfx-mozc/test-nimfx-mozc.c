/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * test-nimfx-mozc.c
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
#include <nimfx.h>
#include <string.h>
#include "nimfx-mozc-helper.h"
#include "nimfx-mozc-key.h"
#include "nimfx-mozc-protocol.h"
#include "nimfx-mozc-sexp.h"

extern void  module_register_type (GTypeModule *type_module);
extern GType module_get_type      (void);

typedef struct
{
  gboolean candidate_visible;
  gint     set_page_values_count;
  gint     last_n_pages;
  gboolean reset_on_commit;
  gint     commit_count;
} MozcTestState;

static MozcTestState mozc_state;

static void
mozc_state_clear (void)
{
  memset (&mozc_state, 0, sizeof (mozc_state));
}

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
nimfx_engine_emit_commit (NimfxEngine    *engine,
                          NimfxServiceIC *ic,
                          G_GNUC_UNUSED const gchar *text)
{
  mozc_state.commit_count++;
  if (mozc_state.reset_on_commit)
  {
    mozc_state.reset_on_commit = FALSE;
    NIMFX_ENGINE_GET_CLASS (engine)->reset (engine, ic);
  }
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

gboolean nimfx_candidatable_is_visible (G_GNUC_UNUSED NimfxCandidatable *c) { return mozc_state.candidate_visible; }
void     nimfx_candidatable_show (G_GNUC_UNUSED NimfxCandidatable *c, G_GNUC_UNUSED NimfxServiceIC *ic, G_GNUC_UNUSED gboolean s) { mozc_state.candidate_visible = TRUE; }
void     nimfx_candidatable_hide (G_GNUC_UNUSED NimfxCandidatable *c) { mozc_state.candidate_visible = FALSE; }
void     nimfx_candidatable_clear (G_GNUC_UNUSED NimfxCandidatable *c, G_GNUC_UNUSED NimfxServiceIC *ic) {}
void     nimfx_candidatable_append (G_GNUC_UNUSED NimfxCandidatable *c, G_GNUC_UNUSED const gchar *i1, G_GNUC_UNUSED const gchar *i2) {}
void     nimfx_candidatable_set_page_values (G_GNUC_UNUSED NimfxCandidatable *c, G_GNUC_UNUSED NimfxServiceIC *ic, G_GNUC_UNUSED gint p, gint n, G_GNUC_UNUSED gint l)
{
  mozc_state.set_page_values_count++;
  mozc_state.last_n_pages = n;
}
void     nimfx_candidatable_set_auxiliary_text (G_GNUC_UNUSED NimfxCandidatable *c, G_GNUC_UNUSED const gchar *t, G_GNUC_UNUSED gint pos) {}
void     nimfx_candidatable_select_item_by_index_in_page (G_GNUC_UNUSED NimfxCandidatable *c, G_GNUC_UNUSED gint i) {}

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

/* Recorded from mozc_emacs_helper 2.29.5160.102, shortened to the used fields. */
static const gchar conversion_reply[] =
  "((emacs-event-id . 58)(emacs-session-id . 1)(output . ("
  "(id . \"9606594367642925272\")(mode . hiragana)(consumed . t)"
  "(preedit . ((cursor . 9)"
  "(segment ((annotation . underline)(value . \"私の\")(value-length . 2)(key . \"わたしの\"))"
  "((annotation . highlight)(value . \"生絵は\")(value-length . 3)(key . \"なまえは\")))"
  "(highlighted-position . 2)))"
  "(candidates . ((focused-index . 10)(size . 17)"
  "(candidate ((index . 9)(value . \"名前は\")(annotation . ((description . \"ひらがな\")(shortcut . \"1\")))(id . -3))"
  "((index . 10)(value . \"生絵は\")(annotation . ((shortcut . \"2\")))(id . 1)))"
  "(page-size . 9))))))";

static const gchar passthrough_reply[] =
  "((emacs-event-id . 8)(emacs-session-id . 1)(output . ((consumed . nil)"
  "(key . ((key-code . 99)(modifier-keys ctrl))))))";

static void
test_sexp_reply (void)
{
  NimfxMozcSexp       *reply = nimfx_mozc_sexp_parse (conversion_reply);
  const NimfxMozcSexp *output;
  const NimfxMozcSexp *preedit;
  const NimfxMozcSexp *segments;
  const NimfxMozcSexp *candidates;
  const NimfxMozcSexp *candidate;
  const NimfxMozcSexp *first;

  g_assert_nonnull (reply);
  g_assert_cmpint (nimfx_mozc_sexp_get_int (reply, "emacs-event-id", -1), ==, 58);

  output = nimfx_mozc_sexp_lookup (reply, "output");
  g_assert_cmpstr (nimfx_mozc_sexp_get_text (output, "consumed"), ==, "t");
  g_assert_cmpstr (nimfx_mozc_sexp_get_text (output, "id"), ==, "9606594367642925272");

  preedit = nimfx_mozc_sexp_lookup (output, "preedit");
  g_assert_cmpint (nimfx_mozc_sexp_get_int (preedit, "cursor", -1), ==, 9);

  segments = nimfx_mozc_sexp_lookup (preedit, "segment");
  g_assert_cmpuint (nimfx_mozc_sexp_length (segments), ==, 3);
  g_assert_cmpstr (nimfx_mozc_sexp_get_text (nimfx_mozc_sexp_item (segments, 2), "value"),
                   ==, "生絵は");

  candidates = nimfx_mozc_get_candidate_window (output);
  g_assert_cmpint (nimfx_mozc_sexp_get_int (candidates, "focused-index", -1), ==, 10);
  g_assert_cmpint (nimfx_mozc_sexp_get_int (candidates, "page-size", -1), ==, 9);

  candidate = nimfx_mozc_sexp_lookup (candidates, "candidate");
  first     = nimfx_mozc_sexp_item (candidate, 1);
  g_assert_cmpint (nimfx_mozc_sexp_get_int (first, "index", -1), ==, 9);
  g_assert_cmpint (nimfx_mozc_sexp_get_int (first, "id", 0), ==, -3);
  g_assert_cmpstr (nimfx_mozc_sexp_get_text (nimfx_mozc_sexp_lookup (first, "annotation"),
                                             "shortcut"), ==, "1");

  nimfx_mozc_sexp_free (reply);
}

static void
test_candidate_window (void)
{
  /* Mozc 3.34, reduced to the fields used by the candidate UI. */
  NimfxMozcSexp *output = nimfx_mozc_sexp_parse (
    "((candidate-window . ((focused-index . 1)(size . 10)(page-size . 9)"
    "(candidate ((index . 0)(value . \"日本語\")(id . 0))"
    "((index . 1)(value . \"ニホンゴ\")(id . 1))))))");
  const NimfxMozcSexp *window = nimfx_mozc_get_candidate_window (output);
  const NimfxMozcSexp *candidates = nimfx_mozc_sexp_lookup (window, "candidate");

  g_assert_cmpint (nimfx_mozc_sexp_get_int (window, "focused-index", -1), ==, 1);
  g_assert_cmpint (nimfx_mozc_sexp_get_int (window, "size", 0), ==, 10);
  g_assert_cmpint (nimfx_mozc_sexp_get_int (window, "page-size", 0), ==, 9);
  g_assert_cmpstr (nimfx_mozc_sexp_get_text (nimfx_mozc_sexp_item (candidates, 2),
                                          "value"), ==, "ニホンゴ");
  nimfx_mozc_sexp_free (output);

  /* all-candidate-words is not a visible, selectable candidate window. */
  output = nimfx_mozc_sexp_parse (
    "((all-candidate-words . ((candidates ((id . 0)(value . \"日本語\"))))))");
  g_assert_null (nimfx_mozc_get_candidate_window (output));
  nimfx_mozc_sexp_free (output);
}

static void
test_sexp_forms (void)
{
  NimfxMozcSexp       *sexp;
  const NimfxMozcSexp *key;

  sexp = nimfx_mozc_sexp_parse (passthrough_reply);
  g_assert_nonnull (sexp);
  key = nimfx_mozc_sexp_lookup (nimfx_mozc_sexp_lookup (sexp, "output"), "key");
  g_assert_cmpint (nimfx_mozc_sexp_get_int (key, "key-code", -1), ==, 99);
  g_assert_cmpstr (nimfx_mozc_sexp_get_text (key, "modifier-keys"), ==, "ctrl");
  nimfx_mozc_sexp_free (sexp);

  sexp = nimfx_mozc_sexp_parse ("((output . ()))");
  g_assert_nonnull (sexp);
  g_assert_cmpuint (nimfx_mozc_sexp_length (nimfx_mozc_sexp_lookup (sexp, "output")), ==, 1);
  g_assert_null (nimfx_mozc_sexp_get_text (sexp, "output"));
  nimfx_mozc_sexp_free (sexp);

  sexp = nimfx_mozc_sexp_parse ("((value . \"a\\\"b\\\\c\"))");
  g_assert_nonnull (sexp);
  g_assert_cmpstr (nimfx_mozc_sexp_get_text (sexp, "value"), ==, "a\"b\\c");
  nimfx_mozc_sexp_free (sexp);
}

static void
test_sexp_malformed (void)
{
  const gchar *inputs[] = {
    "", "(", ")", "((a . 1)", "(a . )", "(a . 1 2)", "(\"open)", "(a) b"
  };
  GString *deep = g_string_new (NULL);
  guint    i;

  for (i = 0; i < G_N_ELEMENTS (inputs); i++)
    g_assert_null (nimfx_mozc_sexp_parse (inputs[i]));

  for (i = 0; i < 100000; i++)
    g_string_append_c (deep, '(');

  g_assert_null (nimfx_mozc_sexp_parse (deep->str));
  g_string_free (deep, TRUE);
}

static void
assert_tokens (guint32 keyval, guint32 state, const gchar *expected)
{
  gchar *tokens = nimfx_mozc_key_to_tokens (keyval, state);

  g_assert_cmpstr (tokens, ==, expected);
  g_free (tokens);
}

static void
test_key_tokens (void)
{
  assert_tokens (NIMFX_KEY_a, 0, "97");
  assert_tokens (NIMFX_KEY_A, NIMFX_SHIFT_MASK, "65");
  assert_tokens (NIMFX_KEY_a, NIMFX_CONTROL_MASK, "ctrl 97");
  assert_tokens (NIMFX_KEY_a, NIMFX_MOD1_MASK, "alt 97");
  assert_tokens (NIMFX_KEY_space, 0, "space");
  assert_tokens (NIMFX_KEY_space, NIMFX_SHIFT_MASK, "shift space");
  assert_tokens (NIMFX_KEY_Return, 0, "enter");
  assert_tokens (NIMFX_KEY_KP_Enter, 0, "enter");
  assert_tokens (NIMFX_KEY_Page_Down, 0, "pagedown");
  assert_tokens (NIMFX_KEY_F7, 0, "f7");
  assert_tokens (NIMFX_KEY_ISO_Left_Tab, NIMFX_SHIFT_MASK, "shift tab");

  assert_tokens (NIMFX_KEY_Shift_L, 0, NULL);
  assert_tokens (NIMFX_KEY_a, NIMFX_MOD4_MASK, NULL);
  assert_tokens (NIMFX_KEY_a, NIMFX_SUPER_MASK, NULL);
  assert_tokens (0x20ac, 0, NULL);
}

static NimfxMozcHelper *
fake_helper_new (const gchar *mode, gint timeout_ms, gint retry_delay_ms)
{
  g_setenv ("FAKE_MODE", mode, TRUE);

  return nimfx_mozc_helper_new (FAKE_HELPER, timeout_ms, retry_delay_ms);
}

static void
test_helper_send_key (void)
{
  NimfxMozcHelper     *helper = fake_helper_new ("ok", 2000, 0);
  NimfxMozcSexp       *reply;
  const NimfxMozcSexp *output;
  gint                 i;

  for (i = 0; i < 3; i++)
  {
    g_autoptr(GError) error = NULL;

    reply = nimfx_mozc_helper_send_key (helper, "97", &error);
    g_assert_no_error (error);
    g_assert_nonnull (reply);
    output = nimfx_mozc_sexp_lookup (reply, "output");
    g_assert_cmpstr (nimfx_mozc_sexp_get_text (output, "echo"), ==, "7 97)");
    nimfx_mozc_sexp_free (reply);
  }

  nimfx_mozc_helper_free (helper);
}

/* Sends one key that must fail with @code. */
static void
assert_send_fails (NimfxMozcHelper *helper, NimfxMozcHelperError code)
{
  g_autoptr(GError) error = NULL;

  g_assert_null (nimfx_mozc_helper_send_key (helper, "97", &error));
  g_assert_error (error, NIMFX_MOZC_HELPER_ERROR, code);
}

static void
assert_mode_fails (const gchar *mode, NimfxMozcHelperError code)
{
  NimfxMozcHelper *helper = fake_helper_new (mode, 200, 0);

  g_test_expect_message ("nimfx", G_LOG_LEVEL_WARNING, "*nimfx-mozc:*");
  assert_send_fails (helper, code);
  g_test_assert_expected_messages ();

  nimfx_mozc_helper_free (helper);
}

static void
test_helper_failures (void)
{
  assert_mode_fails ("exit",        NIMFX_MOZC_HELPER_ERROR_LOST);
  assert_mode_fails ("hang",        NIMFX_MOZC_HELPER_ERROR_FAILED);
  assert_mode_fails ("garbage",     NIMFX_MOZC_HELPER_ERROR_FAILED);
  assert_mode_fails ("error",       NIMFX_MOZC_HELPER_ERROR_FAILED);
  assert_mode_fails ("wrong-event", NIMFX_MOZC_HELPER_ERROR_FAILED);
}

static void
test_helper_missing_program (void)
{
  NimfxMozcHelper *helper;

  helper = nimfx_mozc_helper_new ("/nonexistent/mozc_emacs_helper", 200, 0);

  g_test_expect_message ("nimfx", G_LOG_LEVEL_WARNING, "*nimfx-mozc:*");
  assert_send_fails (helper, NIMFX_MOZC_HELPER_ERROR_NOT_FOUND);
  g_test_assert_expected_messages ();

  nimfx_mozc_helper_free (helper);
}

/* A started session clears the old failure, so a later exit reads as LOST. */
static void
test_helper_recovery_clears_failure (void)
{
  NimfxMozcHelper *helper = fake_helper_new ("garbage", 200, 0);

  g_test_expect_message ("nimfx", G_LOG_LEVEL_WARNING, "*malformed*");
  assert_send_fails (helper, NIMFX_MOZC_HELPER_ERROR_FAILED);
  g_test_assert_expected_messages ();

  /* The fake helper starts a session in every mode, then exits on SendKey. */
  g_setenv ("FAKE_MODE", "exit", TRUE);
  g_test_expect_message ("nimfx", G_LOG_LEVEL_WARNING, "*process exited*");
  assert_send_fails (helper, NIMFX_MOZC_HELPER_ERROR_LOST);
  g_test_assert_expected_messages ();

  nimfx_mozc_helper_free (helper);
}

/* The delay is long on purpose: an exit must not wait for it. */
static void
test_helper_restarts_after_exit (void)
{
  NimfxMozcHelper *helper = fake_helper_new ("exit", 500, 60000);
  g_autoptr(GError) error = NULL;
  NimfxMozcSexp   *reply;

  g_test_expect_message ("nimfx", G_LOG_LEVEL_WARNING, "*nimfx-mozc:*");
  assert_send_fails (helper, NIMFX_MOZC_HELPER_ERROR_LOST);
  g_test_assert_expected_messages ();

  g_setenv ("FAKE_MODE", "ok", TRUE);
  reply = nimfx_mozc_helper_send_key (helper, "97", &error);
  g_assert_no_error (error);
  g_assert_nonnull (reply);
  nimfx_mozc_sexp_free (reply);

  nimfx_mozc_helper_free (helper);
}

static void
test_helper_timeout_delays_retry (void)
{
  NimfxMozcHelper *helper = fake_helper_new ("hang", 200, 60000);

  g_test_expect_message ("nimfx", G_LOG_LEVEL_WARNING, "*timed out*");
  assert_send_fails (helper, NIMFX_MOZC_HELPER_ERROR_FAILED);
  g_test_assert_expected_messages ();

  /* No warning here: the delay blocks the restart without touching a process. */
  g_setenv ("FAKE_MODE", "ok", TRUE);
  assert_send_fails (helper, NIMFX_MOZC_HELPER_ERROR_FAILED);

  nimfx_mozc_helper_free (helper);
}

static void
test_helper_start_failure_delays_retry (void)
{
  NimfxMozcHelper *helper;

  helper = nimfx_mozc_helper_new ("/nonexistent/mozc_emacs_helper", 200, 60000);

  g_test_expect_message ("nimfx", G_LOG_LEVEL_WARNING, "*nimfx-mozc:*");
  assert_send_fails (helper, NIMFX_MOZC_HELPER_ERROR_NOT_FOUND);
  g_test_assert_expected_messages ();

  /* The retry delay keeps the reason, so the caller still knows the fix. */
  assert_send_fails (helper, NIMFX_MOZC_HELPER_ERROR_NOT_FOUND);

  nimfx_mozc_helper_free (helper);
}

/* mozc_server inherits the helper pipes, so a dead helper gives no EOF.
 * Waiting for the timeout here would freeze all input in the nimfx server. */
static void
test_helper_detects_exit_with_open_pipe (void)
{
  NimfxMozcHelper *helper = fake_helper_new ("orphan", 10000, 0);
  gint64           start  = g_get_monotonic_time ();

  g_test_expect_message ("nimfx", G_LOG_LEVEL_WARNING, "*process exited*");
  assert_send_fails (helper, NIMFX_MOZC_HELPER_ERROR_LOST);
  g_test_assert_expected_messages ();

  g_assert_cmpint (g_get_monotonic_time () - start, <, 2 * G_TIME_SPAN_SECOND);

  nimfx_mozc_helper_free (helper);
}

static gchar *
install_fake_mozc_script (const gchar *dir, const gchar *script_body, const gchar *log_path)
{
  g_autofree gchar *helper_path = g_build_filename (dir, "mozc_emacs_helper", NULL);
  g_autoptr(GError) error = NULL;
  const gchar *old_path = g_getenv ("PATH");
  gchar *saved_path = g_strdup (old_path ? old_path : "");
  g_autofree gchar *new_path = g_strdup_printf ("%s:%s", dir, saved_path);

  g_assert_true (g_file_set_contents (helper_path, script_body, -1, &error));
  g_assert_no_error (error);
  g_assert_cmpint (g_chmod (helper_path, 0755), ==, 0);
  if (log_path)
    g_setenv ("MOZC_TEST_LOG", log_path, TRUE);
  g_setenv ("PATH", new_path, TRUE);
  return saved_path;
}

static void
restore_fake_mozc_script (const gchar *dir, gchar *saved_path)
{
  g_autofree gchar *helper_path = g_build_filename (dir, "mozc_emacs_helper", NULL);
  const gchar *log_path = g_getenv ("MOZC_TEST_LOG");

  if (saved_path)
    g_setenv ("PATH", saved_path, TRUE);
  g_free (saved_path);
  if (log_path)
  {
    g_unlink (log_path);
    g_unsetenv ("MOZC_TEST_LOG");
  }
  g_unlink (helper_path);
  g_rmdir (dir);
}

static void
test_engine_zero_size_candidates (void)
{
  static const gchar script[] =
    "#!/bin/sh\n"
    "echo '((mozc-emacs-helper . t)(version . \"0\"))'\n"
    "while read -r event command rest; do\n"
    "  event=${event#(}\n"
    "  case \"$command\" in\n"
    "    CreateSession*)\n"
    "      echo \"((emacs-event-id . $event)(emacs-session-id . 1)(output . ()))\"\n"
    "      ;;\n"
    "    *)\n"
    "      echo \"((emacs-event-id . $event)(emacs-session-id . 1)(output . ((consumed . t)(candidates . ((focused-index . 0)(size . 0)(page-size . 9)(candidate ((index . 0)(value . \\\"x\\\"))))))))\"\n"
    "      ;;\n"
    "  esac\n"
    "done\n";
  g_autofree gchar *dir = g_dir_make_tmp ("nimfx-test-mozc-XXXXXX", NULL);
  gchar *saved_path = install_fake_mozc_script (dir, script, NULL);
  NimfxEngine *engine = g_object_new (module_get_type (), NULL);
  NimfxEvent event = {
    .key = { .type = NIMFX_EVENT_KEY_PRESS, .state = 0, .keyval = NIMFX_KEY_a }
  };

  mozc_state_clear ();
  mozc_state.candidate_visible = TRUE;
  g_assert_true (NIMFX_ENGINE_GET_CLASS (engine)->filter_event (engine, NULL, &event));
  g_assert_cmpint (mozc_state.set_page_values_count, ==, 0);
  g_assert_false (mozc_state.candidate_visible);

  g_object_unref (engine);
  restore_fake_mozc_script (dir, saved_path);
}

static void
test_engine_commit_reentrant_reset (void)
{
  static const gchar script[] =
    "#!/bin/sh\n"
    "echo '((mozc-emacs-helper . t)(version . \"0\"))'\n"
    "while read -r event command rest; do\n"
    "  event=${event#(}\n"
    "  case \"$command\" in\n"
    "    CreateSession*)\n"
    "      echo \"((emacs-event-id . $event)(emacs-session-id . 1)(output . ()))\"\n"
    "      ;;\n"
    "    *)\n"
    "      echo \"$command $rest\" >> \"$MOZC_TEST_LOG\"\n"
    "      case \"$rest\" in\n"
    "        *97*)\n"
    "          echo \"((emacs-event-id . $event)(emacs-session-id . 1)(output . ((consumed . t)(preedit . ((cursor . 1)(segment ((annotation . underline)(value . \\\"あ\\\"))))))))\"\n"
    "          ;;\n"
    "        *)\n"
    "          echo \"((emacs-event-id . $event)(emacs-session-id . 1)(output . ((consumed . t)(result . ((value . \\\"亜\\\"))))))\"\n"
    "          ;;\n"
    "      esac\n"
    "      ;;\n"
    "  esac\n"
    "done\n";
  g_autofree gchar *dir = g_dir_make_tmp ("nimfx-test-mozc-XXXXXX", NULL);
  g_autofree gchar *log_path = g_build_filename (dir, "log", NULL);
  g_autofree gchar *log_contents = NULL;
  gchar **lines;
  gchar *saved_path = install_fake_mozc_script (dir, script, log_path);
  NimfxEngine *engine = g_object_new (module_get_type (), NULL);
  NimfxEvent key_a = {
    .key = { .type = NIMFX_EVENT_KEY_PRESS, .state = 0, .keyval = NIMFX_KEY_a }
  };
  NimfxEvent key_enter = {
    .key = { .type = NIMFX_EVENT_KEY_PRESS, .state = 0, .keyval = NIMFX_KEY_Return }
  };

  mozc_state_clear ();
  g_assert_true (NIMFX_ENGINE_GET_CLASS (engine)->filter_event (engine, NULL, &key_a));

  mozc_state.reset_on_commit = TRUE;
  g_assert_true (NIMFX_ENGINE_GET_CLASS (engine)->filter_event (engine, NULL, &key_enter));
  g_assert_cmpint (mozc_state.commit_count, ==, 1);

  g_assert_true (g_file_get_contents (log_path, &log_contents, NULL, NULL));
  lines = g_strsplit (g_strstrip (log_contents), "\n", -1);
  g_assert_cmpuint (g_strv_length (lines), ==, 2);
  g_strfreev (lines);

  g_object_unref (engine);
  restore_fake_mozc_script (dir, saved_path);
}

static void
test_engine_reset_clears_has_candidates (void)
{
  static const gchar script[] =
    "#!/bin/sh\n"
    "echo '((mozc-emacs-helper . t)(version . \"0\"))'\n"
    "while read -r event command rest; do\n"
    "  event=${event#(}\n"
    "  case \"$command\" in\n"
    "    CreateSession*)\n"
    "      echo \"((emacs-event-id . $event)(emacs-session-id . 1)(output . ()))\"\n"
    "      ;;\n"
    "    *)\n"
    "      echo \"$command $rest\" >> \"$MOZC_TEST_LOG\"\n"
    "      echo \"((emacs-event-id . $event)(emacs-session-id . 1)(output . ((consumed . t)(candidates . ((focused-index . 0)(size . 2)(page-size . 9)(candidate ((index . 0)(value . \\\"a\\\"))((index . 1)(value . \\\"b\\\"))))))))\"\n"
    "      ;;\n"
    "  esac\n"
    "done\n";
  g_autofree gchar *dir = g_dir_make_tmp ("nimfx-test-mozc-XXXXXX", NULL);
  g_autofree gchar *log_path = g_build_filename (dir, "log", NULL);
  g_autofree gchar *log_contents = NULL;
  gchar **lines;
  gchar *saved_path = install_fake_mozc_script (dir, script, log_path);
  NimfxEngine *engine = g_object_new (module_get_type (), NULL);
  NimfxEngineClass *klass = NIMFX_ENGINE_GET_CLASS (engine);
  NimfxEvent key_a = {
    .key = { .type = NIMFX_EVENT_KEY_PRESS, .state = 0, .keyval = NIMFX_KEY_a }
  };

  mozc_state_clear ();
  g_assert_true (klass->filter_event (engine, NULL, &key_a));
  g_assert_true (mozc_state.candidate_visible);

  /* preedit is empty, yet reset() must still clear has_candidates. */
  klass->reset (engine, NULL);
  g_assert_false (mozc_state.candidate_visible);
  klass->candidate_clicked (engine, NULL, NULL, 0);

  g_assert_true (g_file_get_contents (log_path, &log_contents, NULL, NULL));
  lines = g_strsplit (g_strstrip (log_contents), "\n", -1);
  g_assert_cmpuint (g_strv_length (lines), ==, 1);
  g_strfreev (lines);

  g_object_unref (engine);
  restore_fake_mozc_script (dir, saved_path);
}

int
main (int argc, char **argv)
{
  GTypeModule *module = g_object_new (test_type_module_get_type (), NULL);
  g_assert_true (g_type_module_use (module));

  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/mozc/sexp/reply", test_sexp_reply);
  g_test_add_func ("/mozc/protocol/candidate-window", test_candidate_window);
  g_test_add_func ("/mozc/sexp/forms", test_sexp_forms);
  g_test_add_func ("/mozc/sexp/malformed", test_sexp_malformed);
  g_test_add_func ("/mozc/key/tokens", test_key_tokens);
  g_test_add_func ("/mozc/helper/send-key", test_helper_send_key);
  g_test_add_func ("/mozc/helper/failures", test_helper_failures);
  g_test_add_func ("/mozc/helper/missing-program", test_helper_missing_program);
  g_test_add_func ("/mozc/helper/recovery-clears-failure",
                   test_helper_recovery_clears_failure);
  g_test_add_func ("/mozc/helper/restarts-after-exit", test_helper_restarts_after_exit);
  g_test_add_func ("/mozc/helper/timeout-delays-retry", test_helper_timeout_delays_retry);
  g_test_add_func ("/mozc/helper/start-failure-delays-retry",
                   test_helper_start_failure_delays_retry);
  g_test_add_func ("/mozc/helper/exit-with-open-pipe",
                   test_helper_detects_exit_with_open_pipe);
  g_test_add_func ("/mozc/engine/zero-size-candidates",
                   test_engine_zero_size_candidates);
  g_test_add_func ("/mozc/engine/commit-reentrant-reset",
                   test_engine_commit_reentrant_reset);
  g_test_add_func ("/mozc/engine/reset-clears-has-candidates",
                   test_engine_reset_clears_has_candidates);

  return g_test_run ();
}
