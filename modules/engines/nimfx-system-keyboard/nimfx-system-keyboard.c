/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-system-keyboard.c
 * This file is part of Nimfx.
 *
 * Copyright (C) 2016-2018 Hodong Kim <cogniti@gmail.com>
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

#include <nimfx.h>
#include <glib/gi18n.h>
#include <xkbcommon/xkbcommon-compose.h>
#include <locale.h>

#define NIMFX_TYPE_SYSTEM_KEYBOARD               (nimfx_system_keyboard_get_type ())
#define NIMFX_SYSTEM_KEYBOARD(object)            (G_TYPE_CHECK_INSTANCE_CAST ((object), NIMFX_TYPE_SYSTEM_KEYBOARD, NimfxSystemKeyboard))
#define NIMFX_SYSTEM_KEYBOARD_CLASS(class)       (G_TYPE_CHECK_CLASS_CAST ((class), NIMFX_TYPE_SYSTEM_KEYBOARD, NimfxSystemKeyboardClass))
#define NIMFX_IS_SYSTEM_KEYBOARD(object)         (G_TYPE_CHECK_INSTANCE_TYPE ((object), NIMFX_TYPE_SYSTEM_KEYBOARD))
#define NIMFX_IS_SYSTEM_KEYBOARD_CLASS(class)    (G_TYPE_CHECK_CLASS_TYPE ((class), NIMFX_TYPE_SYSTEM_KEYBOARD))
#define NIMFX_SYSTEM_KEYBOARD_GET_CLASS(object)  (G_TYPE_INSTANCE_GET_CLASS ((object), NIMFX_TYPE_SYSTEM_KEYBOARD, NimfxSystemKeyboardClass))

typedef struct _NimfxSystemKeyboard      NimfxSystemKeyboard;
typedef struct _NimfxSystemKeyboardClass NimfxSystemKeyboardClass;

struct _NimfxSystemKeyboard
{
  NimfxEngine parent_instance;

  gchar *id;
  /* preedit */
  gchar               *preedit_string;
  NimfxPreeditAttr   **preedit_attrs;
  NimfxPreeditState    preedit_state;
  /* compose */
  struct xkb_context       *xkb_context;
  struct xkb_compose_table *xkb_compose_table;
  struct xkb_compose_state *xkb_compose_state;
  gchar                     buffer[8];
};

struct _NimfxSystemKeyboardClass
{
  NimfxEngineClass parent_class;
};

GType nimfx_system_keyboard_get_type (void) G_GNUC_CONST;

G_DEFINE_DYNAMIC_TYPE (NimfxSystemKeyboard, nimfx_system_keyboard, NIMFX_TYPE_ENGINE);

static const gchar *
nimfx_system_keyboard_get_id (NimfxEngine *engine)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (NIMFX_IS_ENGINE (engine), NULL);

  return NIMFX_SYSTEM_KEYBOARD (engine)->id;
}

static const gchar *
nimfx_system_keyboard_get_icon_name (NimfxEngine *engine)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (NIMFX_IS_ENGINE (engine), NULL);

  return NIMFX_SYSTEM_KEYBOARD (engine)->id;
}

static void
nimfx_system_keyboard_init (NimfxSystemKeyboard *keyboard)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  keyboard->id = g_strdup ("nimfx-system-keyboard");
  keyboard->preedit_string = g_strdup ("");
  keyboard->preedit_attrs  = g_malloc0_n (2, sizeof (NimfxPreeditAttr *));
  keyboard->preedit_attrs[0] = nimfx_preedit_attr_new (NIMFX_PREEDIT_ATTR_UNDERLINE, 0, 0);
  keyboard->preedit_attrs[1] = NULL;
  keyboard->xkb_context = xkb_context_new (XKB_CONTEXT_NO_FLAGS);
  if (!keyboard->xkb_context)
  {
    g_warning ("xkb compose is disabled");
    return;
  }

  const char *locale = setlocale (LC_CTYPE, NULL);
  if (locale)
    keyboard->xkb_compose_table =
      xkb_compose_table_new_from_locale (keyboard->xkb_context, locale,
                                         XKB_COMPOSE_COMPILE_NO_FLAGS);
  if (!keyboard->xkb_compose_table)
    keyboard->xkb_compose_table =
      xkb_compose_table_new_from_locale (keyboard->xkb_context, "C",
                                         XKB_COMPOSE_COMPILE_NO_FLAGS);

  if (!keyboard->xkb_compose_table)
  {
    g_warning ("xkb compose is disabled");
    return;
  }

  keyboard->xkb_compose_state =
    xkb_compose_state_new (keyboard->xkb_compose_table,
                           XKB_COMPOSE_STATE_NO_FLAGS);
  if (!keyboard->xkb_compose_state)
    g_warning ("xkb compose is disabled");
}

static void
nimfx_system_keyboard_finalize (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxSystemKeyboard *keyboard = NIMFX_SYSTEM_KEYBOARD (object);

  g_free (keyboard->preedit_string);
  nimfx_preedit_attr_freev (keyboard->preedit_attrs);

  xkb_compose_state_unref (keyboard->xkb_compose_state);
  xkb_compose_table_unref (keyboard->xkb_compose_table);
  xkb_context_unref       (keyboard->xkb_context);

  g_free (NIMFX_SYSTEM_KEYBOARD (object)->id);

  G_OBJECT_CLASS (nimfx_system_keyboard_parent_class)->finalize (object);
}

static void
nimfx_system_keyboard_update_preedit (NimfxEngine    *engine,
                                      NimfxServiceIC *target,
                                      gchar          *new_preedit)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxSystemKeyboard *keyboard = NIMFX_SYSTEM_KEYBOARD (engine);

  /* preedit-start */
  if (keyboard->preedit_state == NIMFX_PREEDIT_STATE_END && new_preedit[0] != 0)
  {
    keyboard->preedit_state = NIMFX_PREEDIT_STATE_START;
    nimfx_engine_emit_preedit_start (engine, target);
  }
  /* preedit-changed */
  if (keyboard->preedit_string[0] != 0 || new_preedit[0] != 0)
  {
    g_free (keyboard->preedit_string);
    keyboard->preedit_string = new_preedit;
    keyboard->preedit_attrs[0]->end_index = g_utf8_strlen (keyboard->preedit_string, -1);
    nimfx_engine_emit_preedit_changed (engine, target, keyboard->preedit_string,
                                       keyboard->preedit_attrs,
                                       g_utf8_strlen (keyboard->preedit_string,
                                                      -1));
  }
  else
  {
    g_free (new_preedit);
  }
  /* preedit-end */
  if (keyboard->preedit_state == NIMFX_PREEDIT_STATE_START &&
      keyboard->preedit_string[0] == 0)
  {
    keyboard->preedit_state = NIMFX_PREEDIT_STATE_END;
    nimfx_engine_emit_preedit_end (engine, target);
  }
}

static gboolean
nimfx_system_keyboard_filter_event (G_GNUC_UNUSED NimfxEngine    *engine,
                                    G_GNUC_UNUSED NimfxServiceIC *target,
                                    G_GNUC_UNUSED NimfxEvent     *event)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  /* System Keyboard 엔진은 모든 키 이벤트를 애플리케이션에 전달 */
  return FALSE;
}

static void
nimfx_system_keyboard_reset (NimfxEngine    *engine,
                             NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxSystemKeyboard *keyboard = NIMFX_SYSTEM_KEYBOARD (engine);

  if (G_UNLIKELY (!keyboard->xkb_compose_state))
    return;

  xkb_compose_state_reset (keyboard->xkb_compose_state);
  nimfx_system_keyboard_update_preedit (engine, target, g_strdup (""));
}

static void
nimfx_system_keyboard_class_init (NimfxSystemKeyboardClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GObjectClass     *object_class = G_OBJECT_CLASS (class);
  NimfxEngineClass *engine_class = NIMFX_ENGINE_CLASS (class);

  engine_class->filter_event  = nimfx_system_keyboard_filter_event;
  engine_class->reset         = nimfx_system_keyboard_reset;
  engine_class->get_id        = nimfx_system_keyboard_get_id;
  engine_class->get_icon_name = nimfx_system_keyboard_get_icon_name;

  object_class->finalize = nimfx_system_keyboard_finalize;
}

static void
nimfx_system_keyboard_class_finalize (G_GNUC_UNUSED NimfxSystemKeyboardClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

void module_register_type (GTypeModule *type_module)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimfx_system_keyboard_register_type (type_module);
}

GType module_get_type ()
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return nimfx_system_keyboard_get_type ();
}
