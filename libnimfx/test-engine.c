#include "nimfx-engine.h"
#include "nimfx-events.h"
#include "nimfx-key-syms.h"
#include "nimfx-module-private.h"
#include "nimfx-service-ic.h"
#include <string.h>

typedef struct
{
  NimfxEngine parent_instance;
} TestEngine;

typedef struct
{
  NimfxEngineClass parent_class;
} TestEngineClass;

G_DEFINE_TYPE (TestEngine, test_engine, NIMFX_TYPE_ENGINE)

static const gchar *
test_engine_get_id (G_GNUC_UNUSED NimfxEngine *engine)
{
  return "test-engine";
}

static const gchar *
test_engine_get_icon_name (G_GNUC_UNUSED NimfxEngine *engine)
{
  return "test-icon";
}

static void
test_engine_init (G_GNUC_UNUSED TestEngine *engine)
{
}

static void
test_engine_class_init (TestEngineClass *class)
{
  NimfxEngineClass *engine_class = NIMFX_ENGINE_CLASS (class);
  engine_class->get_id = test_engine_get_id;
  engine_class->get_icon_name = test_engine_get_icon_name;
}

typedef struct
{
  NimfxServiceIC parent_instance;
} TestIC;

typedef struct
{
  NimfxServiceICClass parent_class;
} TestICClass;

G_DEFINE_TYPE (TestIC, test_ic, NIMFX_TYPE_SERVICE_IC)

static const gchar *
test_ic_get_service_id (G_GNUC_UNUSED NimfxServiceIC *ic)
{
  return "test-service";
}

static gboolean
test_ic_retrieve_surrounding (G_GNUC_UNUSED NimfxServiceIC *ic)
{
  return TRUE;
}

static void
test_ic_init (G_GNUC_UNUSED TestIC *ic)
{
}

static void
test_ic_class_init (TestICClass *class)
{
  NimfxServiceICClass *ic_class = NIMFX_SERVICE_IC_CLASS (class);
  ic_class->get_service_id = test_ic_get_service_id;
  ic_class->emit_retrieve_surrounding = test_ic_retrieve_surrounding;
}

static void
test_surrounding_lengths (void)
{
  NimfxEngine *engine = g_object_new (test_engine_get_type (), NULL);
  NimfxServiceIC *ic = NIMFX_SERVICE_IC (g_type_create_instance (test_ic_get_type ()));
  g_autofree gchar *text = NULL;
  gint cursor = -1;

  nimfx_engine_set_surrounding (engine, "한글 테스트", -1, 3);
  g_assert_true (nimfx_engine_get_surrounding (engine, ic, &text, &cursor));
  g_assert_cmpstr (text, ==, "한글 테스트");
  g_assert_cmpint (cursor, ==, 3);
  g_clear_pointer (&text, g_free);

  nimfx_engine_set_surrounding (engine, "가나다", 6, 2);
  g_assert_true (nimfx_engine_get_surrounding (engine, ic, &text, &cursor));
  g_assert_cmpstr (text, ==, "가나");
  g_assert_cmpint (cursor, ==, 2);
  g_clear_pointer (&text, g_free);

  nimfx_engine_set_surrounding (engine, NULL, 0, 0);
  g_assert_true (nimfx_engine_get_surrounding (engine, ic, &text, &cursor));
  g_assert_cmpstr (text, ==, "");
  g_assert_cmpint (cursor, ==, 0);
  g_clear_pointer (&text, g_free);

  nimfx_engine_set_surrounding (engine, "abc", 0, 1);
  g_assert_true (nimfx_engine_get_surrounding (engine, ic, &text, &cursor));
  g_assert_cmpstr (text, ==, "");
  g_assert_cmpint (cursor, ==, 1);

  g_object_unref (ic);
  g_object_unref (engine);
}

static void
test_surrounding_rejects_negative_len_subprocess (void)
{
  NimfxEngine *engine = g_object_new (test_engine_get_type (), NULL);
  nimfx_engine_set_surrounding (engine, "abc", -2, 0);
  g_object_unref (engine);
}

static void
test_surrounding_rejects_negative_len (void)
{
  if (g_test_subprocess ())
  {
    test_surrounding_rejects_negative_len_subprocess ();
    return;
  }

  g_test_trap_subprocess (NULL, 0, 0);
  g_test_trap_assert_failed ();
  g_test_trap_assert_stderr ("*len >= -1*");
}

static void
test_module_load_failure_clears_library (void)
{
  NimfxModule *module = nimfx_module_new ("/nonexistent/libnimfx-missing.so");
  g_test_expect_message ("nimfx", G_LOG_LEVEL_WARNING, "*");
  g_assert_false (g_type_module_use (G_TYPE_MODULE (module)));
  g_test_assert_expected_messages ();
  g_assert_null (module->library);
  g_object_unref (module);
}

static void
test_shortcut_respects_case (void)
{
  const gchar *nicks[] = { "<Control> <Mod1> j", "<Shift> J", NULL };
  NimfxEvent event = { .key = { .type = NIMFX_EVENT_KEY_PRESS,
                                .state = NIMFX_CONTROL_MASK | NIMFX_MOD1_MASK,
                                .keyval = NIMFX_KEY_j } };
  NimfxKey **keys = nimfx_key_newv (nicks);

  g_assert_cmpuint (keys[0]->keyval, ==, NIMFX_KEY_j);
  g_assert_cmpuint (keys[1]->keyval, ==, NIMFX_KEY_J);
  g_assert_true (nimfx_event_matches (&event, (const NimfxKey **) keys));

  nimfx_key_freev (keys);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/key/shortcut-respects-case", test_shortcut_respects_case);
  g_test_add_func ("/engine/surrounding-lengths", test_surrounding_lengths);
  g_test_add_func ("/engine/surrounding-rejects-negative-len",
                   test_surrounding_rejects_negative_len);
  g_test_add_func ("/module/load-failure-clears-library",
                   test_module_load_failure_clears_library);
  return g_test_run ();
}
