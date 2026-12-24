/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * test-nimfx-system-keyboard.c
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

#include <glib.h>
#include <locale.h>
#include <nimfx.h>

extern void  module_register_type (GTypeModule *type_module);
extern GType module_get_type      (void);

G_DEFINE_ABSTRACT_TYPE (NimfxEngine, nimfx_engine, G_TYPE_OBJECT)

static void
nimfx_engine_init (G_GNUC_UNUSED NimfxEngine *engine)
{
}

static void
nimfx_engine_class_init (G_GNUC_UNUSED NimfxEngineClass *klass)
{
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
test_lifecycle (void)
{
  NimfxEngine *engine;
  NimfxEngineClass *klass;
  NimfxEvent event = {
    .key = {
      .type = NIMFX_EVENT_KEY_PRESS,
      .state = 0,
      .keyval = NIMFX_KEY_a,
      .hardware_keycode = 38,
    }
  };

  setlocale (LC_CTYPE, "C");
  engine = g_object_new (module_get_type (), NULL);
  klass = NIMFX_ENGINE_GET_CLASS (engine);

  g_assert_cmpstr (klass->get_id (engine), ==, "nimfx-system-keyboard");
  g_assert_cmpstr (klass->get_icon_name (engine), ==, "nimfx-system-keyboard");
  g_assert_false (klass->filter_event (engine, NULL, &event));
  klass->reset (engine, NULL);

  g_object_unref (engine);
}

int
main (int argc, char **argv)
{
  GTypeModule *module = g_object_new (test_type_module_get_type (), NULL);
  g_assert_true (g_type_module_use (module));

  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/system-keyboard/lifecycle", test_lifecycle);
  return g_test_run ();
}
