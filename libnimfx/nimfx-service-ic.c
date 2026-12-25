/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-service-ic.c
 * This file is part of Nimfx.
 *
 * Copyright (C) 2015-2019 Hodong Kim <cogniti@gmail.com>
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

#include "nimfx-profile-private.h"
#include "nimfx-service-ic.h"
#include "nimfx-module-private.h"
#include <string.h>
#include "nimfx-preeditable.h"
#include "nimfx-key-syms.h"
#include "nimfx-server-private.h"
#include "nimfx-server.h"
#include "nimfx-service.h"

#define NIMFX_SYSTEM_KEYBOARD_ID "nimfx-system-keyboard"

struct _NimfxServiceICPrivate
{
  NimfxServer       *server; /* Weak; the server owns the registry. */
  NimfxEngine       *engine; /* What the user selected, also in password mode. */
  GList             *engines;
  gboolean           use_preedit;
  gboolean           focused;
  gboolean           password_mode;
  NimfxRectangle     cursor_area;
  /* preedit */
  NimfxPreeditState  preedit_state;
  gchar             *preedit_string;
  NimfxPreeditAttr **preedit_attrs;
  gint               preedit_cursor_pos;
};

G_DEFINE_ABSTRACT_TYPE_WITH_PRIVATE (NimfxServiceIC, nimfx_service_ic, G_TYPE_OBJECT);

/**
 * nimfx_service_ic_emit_preedit_start:
 * @ic: a #NimfxServiceIC
 *
 * Emits a #NimfxIM::preedit-start signal.
 */
void nimfx_service_ic_emit_preedit_start (NimfxServiceIC *ic)
{
  g_autoptr(GObject) retained_context = ic ? g_object_ref (G_OBJECT (ic)) : NULL;

  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (G_UNLIKELY (!ic))
    return;

  ic->priv->preedit_state = NIMFX_PREEDIT_STATE_START;

  NimfxServiceICClass *class  = NIMFX_SERVICE_IC_GET_CLASS (ic);

  if (class->emit_preedit_start && ic->priv->use_preedit)
    class->emit_preedit_start (ic);
}

/**
 * nimfx_service_ic_emit_preedit_changed:
 * @ic: a #NimfxServiceIC
 * @preedit_string: preedit string
 * @attrs: an array of #NimfxPreeditAttr
 * @cursor_pos: cursor position
 *
 * Emits a #NimfxIM::preedit-changed signal.
 */
void
nimfx_service_ic_emit_preedit_changed (NimfxServiceIC    *ic,
                                       const gchar       *preedit_string,
                                       NimfxPreeditAttr **attrs,
                                       gint               cursor_pos)
{
  g_autoptr(GObject) retained_context = ic ? g_object_ref (G_OBJECT (ic)) : NULL;

  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (G_UNLIKELY (!ic))
    return;

  g_return_if_fail (preedit_string != NULL);
  g_return_if_fail (attrs != NULL);

  /* Inputs can alias our fields, and callbacks can replace those fields. */
  g_autofree gchar *text = g_strdup (preedit_string);
  g_assert (text != NULL);
  NimfxPreeditAttr **attributes = nimfx_preedit_attrs_copy (attrs);
  g_free (ic->priv->preedit_string);
  nimfx_preedit_attr_freev (ic->priv->preedit_attrs);

  ic->priv->preedit_string     = g_strdup (text);
  ic->priv->preedit_attrs      = nimfx_preedit_attrs_copy (attributes);
  ic->priv->preedit_cursor_pos = cursor_pos;

  NimfxServiceICClass *class  = NIMFX_SERVICE_IC_GET_CLASS (ic);

  if (class->emit_preedit_changed && ic->priv->use_preedit)
    class->emit_preedit_changed (ic, text, attributes, cursor_pos);

  NimfxServer *server = nimfx_server_get_default ();
  if (server && server->priv->preeditable)
  {
    gboolean candidate_visible = server->priv->candidatable &&
      nimfx_candidatable_is_visible (server->priv->candidatable);

    if (!ic->priv->use_preedit && !candidate_visible && text[0] != '\0')
    {
      /* Other contexts can move the shared window; position it for this one. */
      nimfx_preeditable_set_cursor_location (server->priv->preeditable,
                                             &ic->priv->cursor_area);
      nimfx_preeditable_set_text (server->priv->preeditable,
                                  text, cursor_pos);
      nimfx_preeditable_show (server->priv->preeditable);
    }
    else
    {
      nimfx_preeditable_hide (server->priv->preeditable);
    }
  }
  nimfx_preedit_attr_freev (attributes);
}

/**
 * nimfx_service_ic_emit_preedit_end:
 * @ic: a #NimfxServiceIC
 *
 * Emits a #NimfxIM::preedit-end signal.
 */
void
nimfx_service_ic_emit_preedit_end (NimfxServiceIC *ic)
{
  g_autoptr(GObject) retained_context = ic ? g_object_ref (G_OBJECT (ic)) : NULL;

  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (G_UNLIKELY (!ic))
    return;

  ic->priv->preedit_state = NIMFX_PREEDIT_STATE_END;

  NimfxServiceICClass *class  = NIMFX_SERVICE_IC_GET_CLASS (ic);

  if (class->emit_preedit_end && ic->priv->use_preedit)
    class->emit_preedit_end (ic);

  NimfxServer *server = nimfx_server_get_default ();
  if (!ic->priv->use_preedit && server && server->priv->preeditable)
    nimfx_preeditable_hide (server->priv->preeditable);
}

/**
 * nimfx_service_ic_emit_commit:
 * @ic: a #NimfxServiceIC
 * @text: text to commit
 *
 * Emits a #NimfxIM::commit signal.
 */
void
nimfx_service_ic_emit_commit (NimfxServiceIC *ic,
                              const gchar    *text)
{
  g_autoptr(GObject) retained_context = ic ? g_object_ref (G_OBJECT (ic)) : NULL;

  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (G_UNLIKELY (!ic))
    return;

  NimfxServiceICClass *class = NIMFX_SERVICE_IC_GET_CLASS (ic);

  if (class->emit_commit)
    class->emit_commit (ic, text);
}

/**
 * nimfx_service_ic_emit_retrieve_surrounding:
 * @ic: a #NimfxServiceIC
 *
 * Emits a #NimfxIM::retrieve-surrounding signal.
 */
gboolean
nimfx_service_ic_emit_retrieve_surrounding (NimfxServiceIC *ic)
{
  g_autoptr(GObject) retained_context = ic ? g_object_ref (G_OBJECT (ic)) : NULL;

  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (G_UNLIKELY (!ic))
    return FALSE;

  NimfxServiceICClass *class = NIMFX_SERVICE_IC_GET_CLASS (ic);

  if (class->emit_retrieve_surrounding)
    return class->emit_retrieve_surrounding (ic);
  else
    return FALSE;
}

/**
 * nimfx_service_ic_emit_delete_surrounding:
 * @ic: a #NimfxServiceIC
 * @offset:  the character offset from the cursor position of the text to be
 *           deleted. A negative value indicates a position before the cursor.
 * @n_chars: the number of characters to be deleted
 *
 * Emits a #NimfxIM::delete-surrounding signal.
 *
 * Returns: %TRUE if the signal was handled.
 */
gboolean
nimfx_service_ic_emit_delete_surrounding (NimfxServiceIC *ic,
                                          gint            offset,
                                          gint            n_chars)
{
  g_autoptr(GObject) retained_context = ic ? g_object_ref (G_OBJECT (ic)) : NULL;

  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (G_UNLIKELY (!ic))
    return FALSE;

  NimfxServiceICClass *class = NIMFX_SERVICE_IC_GET_CLASS (ic);

  if (class->emit_delete_surrounding)
    return class->emit_delete_surrounding (ic, offset, n_chars);
  else
    return FALSE;
}

/**
 * nimfx_service_ic_engine_changed:
 * @ic: a #NimfxServiceIC
 * @engine_id: engine id
 * @name: name
 */
void
nimfx_service_ic_engine_changed (NimfxServiceIC *ic,
                                 const gchar    *engine_id,
                                 const gchar    *name)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (G_UNLIKELY (!ic))
    return;

  NimfxServer *server = nimfx_server_get_default ();

  if (server)
    g_signal_emit_by_name (server, "engine-changed", engine_id, name);
}

/* Programs do not wait for each other, so another context can get the focus
 * before this one loses it. The other context then owns the shared engine. */
static gboolean
nimfx_service_ic_has_focus (NimfxServiceIC *ic)
{
  NimfxServer *server = nimfx_server_get_default ();

  return ic->priv->focused &&
         (server == NULL || server->priv->last_focused_im == ic);
}

/* Shows the engine that gets the keys, for example in the tray. */
static void
nimfx_service_ic_announce_engine (NimfxServiceIC *ic)
{
  if (ic->priv->password_mode)
    nimfx_service_ic_engine_changed (ic, NIMFX_SYSTEM_KEYBOARD_ID,
                                     NIMFX_SYSTEM_KEYBOARD_ID);
  else if (ic->priv->engine)
    nimfx_service_ic_engine_changed (ic, nimfx_engine_get_id (ic->priv->engine),
                                     nimfx_engine_get_icon_name (ic->priv->engine));
}

/**
 * nimfx_service_ic_emit_beep:
 * @ic: a #NimfxServiceIC
 *
 * Emits a #NimfxIM::beep signal.
 */
void
nimfx_service_ic_emit_beep (NimfxServiceIC *ic)
{
  g_autoptr(GObject) retained_context = ic ? g_object_ref (G_OBJECT (ic)) : NULL;

  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (G_UNLIKELY (!ic))
    return;

  NimfxServiceICClass *class = NIMFX_SERVICE_IC_GET_CLASS (ic);

  if (class->emit_beep)
    class->emit_beep (ic);
}

/**
 * nimfx_service_ic_focus_in:
 * @ic: a #NimfxServiceIC
 */
void
nimfx_service_ic_focus_in (NimfxServiceIC *ic)
{
  g_autoptr(GObject) retained_context = ic ? g_object_ref (G_OBJECT (ic)) : NULL;

  g_return_if_fail (ic != NULL);

  g_debug (G_STRLOC ": %s", G_STRFUNC);

  ic->priv->focused = TRUE;

  if (G_UNLIKELY (ic->priv->engine == NULL))
    return;

  nimfx_engine_focus_in (ic->priv->engine, ic);
  NimfxServer *server = nimfx_server_get_default ();
  if (server)
  {
    nimfx_server_set_last_focused_im (server, ic);
    server->priv->last_focused_service = nimfx_service_ic_get_service_id (ic);
  }
  nimfx_service_ic_announce_engine (ic);
}

/**
 * nimfx_service_ic_focus_out:
 * @ic: a #NimfxServiceIC
 */
void
nimfx_service_ic_focus_out (NimfxServiceIC *ic)
{
  g_autoptr(GObject) retained_context = ic ? g_object_ref (G_OBJECT (ic)) : NULL;

  g_return_if_fail (ic != NULL);

  g_debug (G_STRLOC ": %s", G_STRFUNC);

  ic->priv->focused = FALSE;

  if (G_UNLIKELY (ic->priv->engine == NULL))
    return;

  nimfx_engine_focus_out (ic->priv->engine, ic);
  NimfxServer *server = nimfx_server_get_default ();

  if (server)
  {
    if (server->priv->last_focused_im == ic)
      nimfx_service_ic_engine_changed (ic, NULL, "nimfx-focus-out");

    if (server->priv->preeditable)
      nimfx_preeditable_hide (server->priv->preeditable);
  }
}

static gint
on_comparing_engine_with_id (NimfxEngine *engine, const gchar *id)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return g_strcmp0 (nimfx_engine_get_id (engine), id);
}

static GList *
nimfx_service_ic_load_engines (G_GNUC_UNUSED NimfxServiceIC *ic)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GList *engines = NULL;
  NimfxServer *server;
  GList *l;

  server = nimfx_server_get_default ();
  if (server == NULL)
    return NULL;

  for (l = server->priv->engines; l != NULL; l = l->next)
  {
    NimfxModule *module;
    const gchar *engine_id;

    engine_id = nimfx_engine_get_id (NIMFX_ENGINE (l->data));
    module = g_hash_table_lookup (server->priv->modules, engine_id);
    if (module == NULL || !g_type_module_use (G_TYPE_MODULE (module)))
      continue;
    engines = g_list_prepend (engines, g_object_new (module->type, NULL));
    g_type_module_unuse (G_TYPE_MODULE (module));
  }

  return engines;
}

static NimfxEngine *
nimfx_service_ic_get_engine_by_id (NimfxServiceIC *ic, const gchar *engine_id)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GList *list;

  if (ic->priv->engines == NULL)
    ic->priv->engines = nimfx_service_ic_load_engines (ic);

  list = g_list_find_custom (ic->priv->engines, engine_id,
                             (GCompareFunc) on_comparing_engine_with_id);
  if (list)
    return list->data;

  return NULL;
}

static NimfxEngine *
nimfx_service_ic_get_next_engine (NimfxServiceIC *ic, NimfxEngine *engine)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GList *list;

  if (ic->priv->engines == NULL)
    ic->priv->engines = nimfx_service_ic_load_engines (ic);

  if (ic->priv->engines == NULL)
    return NULL;

  list = g_list_find (ic->priv->engines, engine);

  if (list == NULL && engine != NULL)
    list = g_list_find_custom (ic->priv->engines, nimfx_engine_get_id (engine),
                               (GCompareFunc) on_comparing_engine_with_id);

  list = g_list_next (list);

  if (list == NULL)
    list = ic->priv->engines;

  return list->data;
}

/**
 * nimfx_service_ic_filter_event:
 * @ic: a #NimfxServiceIC
 * @event: a #NimfxEvent
 *
 * Returns: TRUE if the event is consumed.
 */
gboolean
nimfx_service_ic_filter_event (NimfxServiceIC *ic,
                               NimfxEvent     *event)
{
  NIMFX_PROFILE_SCOPE (NIMFX_PROFILE_SERVER_FILTER, event ? event->key.type : -1);
  g_autoptr(GObject) retained_context = ic ? g_object_ref (G_OBJECT (ic)) : NULL;

  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (ic != NULL, FALSE);

  if (G_UNLIKELY (ic->priv->engine == NULL))
    return FALSE;

  GHashTableIter iter;
  NimfxShortcut *shortcut;
  gpointer       engine_id;
  g_autofree gchar *engine_id0 = g_strdup (nimfx_engine_get_id (ic->priv->engine));
  /* Keys that switch from the selected language or from the system keyboard do
   * nothing in password mode. They still do not reach the application, where
   * Shift+Space would add an invisible space. */
  gboolean       password_mode = ic->priv->password_mode;
  NimfxServer    *server = nimfx_server_get_default ();

  if (server == NULL)
    return !password_mode &&
           nimfx_engine_filter_event (ic->priv->engine, ic, event);

  g_hash_table_iter_init (&iter, server->priv->shortcuts);

  while (g_hash_table_iter_next (&iter, &engine_id, (gpointer) &shortcut))
  {
    if ((shortcut->to_lang &&
         nimfx_event_matches (event, (const NimfxKey **) shortcut->to_lang) &&
         (password_mode || g_strcmp0 (engine_id0, engine_id))))
    {
      if (event->key.type == NIMFX_EVENT_KEY_PRESS && !password_mode)
      {
        g_autofree gchar *selected_id = g_strdup (engine_id);
        nimfx_service_ic_reset (ic);
        nimfx_service_ic_change_engine_by_id (ic, selected_id);
      }

      if (event->key.keyval == NIMFX_KEY_Escape)
        return FALSE;

      return TRUE;
    }

    if ((shortcut->to_sys &&
         nimfx_event_matches (event, (const NimfxKey **) shortcut->to_sys) &&
         !g_strcmp0 (engine_id0, engine_id)))
    {
      if (event->key.type == NIMFX_EVENT_KEY_PRESS && !password_mode)
      {
        nimfx_service_ic_reset (ic);
        nimfx_service_ic_change_engine_by_id (ic, NIMFX_SYSTEM_KEYBOARD_ID);
      }

      if (event->key.keyval == NIMFX_KEY_Escape)
        return FALSE;

      return TRUE;
    }
  }

  if (nimfx_event_matches (event, (const NimfxKey **) server->priv->hotkeys))
  {
    if (event->key.type == NIMFX_EVENT_KEY_PRESS && !password_mode)
    {
      nimfx_service_ic_reset (ic);

      NimfxEngine *next_engine = server->priv->use_singleton ?
        nimfx_server_get_next_engine (server, ic->priv->engine) :
        nimfx_service_ic_get_next_engine (ic, ic->priv->engine);
      if (next_engine)
      {
        g_set_object (&ic->priv->engine, next_engine);
        nimfx_service_ic_announce_engine (ic);
      }
    }

    return TRUE;
  }

  return !password_mode &&
         nimfx_engine_filter_event (ic->priv->engine, ic, event);
}

/**
 * nimfx_service_ic_set_surrounding:
 * @ic: a #NimfxServiceIC
 * @text: text
 * @len: length
 * @cursor_index: cursor index
 */
void
nimfx_service_ic_set_surrounding (NimfxServiceIC *ic,
                                  const char     *text,
                                  gint            len,
                                  gint            cursor_index)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_if_fail (ic != NULL);

  if (G_UNLIKELY (ic->priv->engine == NULL))
    return;

  nimfx_engine_set_surrounding (ic->priv->engine, text, len, cursor_index);
}

/**
 * nimfx_service_ic_set_use_preedit:
 * @ic: a #NimfxServiceIC
 * @use_preedit: whether the input method should use an on-the-spot input style
 *
 * If @use_preedit is %FALSE (default is %TRUE), then the input method may use
 * some other input styles, such as over-the-spot, off-the-spot or root-window.
 */
void
nimfx_service_ic_set_use_preedit (NimfxServiceIC *ic,
                                  gboolean        use_preedit)
{
  g_autoptr(GObject) retained_context = ic ? g_object_ref (G_OBJECT (ic)) : NULL;

  g_debug (G_STRLOC ": %s: %d", G_STRFUNC, use_preedit);

  g_return_if_fail (ic != NULL);

  if (ic->priv->use_preedit == TRUE && use_preedit == FALSE)
  {
    ic->priv->use_preedit = FALSE;

    if (ic->priv->preedit_state == NIMFX_PREEDIT_STATE_START)
    {
      nimfx_service_ic_emit_preedit_changed (ic, ic->priv->preedit_string,
                                                 ic->priv->preedit_attrs,
                                                 ic->priv->preedit_cursor_pos);
      nimfx_service_ic_emit_preedit_end (ic);
    }
  }
  else if (ic->priv->use_preedit == FALSE && use_preedit == TRUE)
  {
    ic->priv->use_preedit = TRUE;

    if (ic->priv->preedit_string[0] != 0)
    {
      nimfx_service_ic_emit_preedit_start   (ic);
      nimfx_service_ic_emit_preedit_changed (ic, ic->priv->preedit_string,
                                                 ic->priv->preedit_attrs,
                                                 ic->priv->preedit_cursor_pos);
    }
  }
}

/**
 * nimfx_service_ic_get_use_preedit:
 * @ic: a #NimfxServiceIC
 *
 * Returns: TRUE if an on-the-spot input style is used
 */
gboolean
nimfx_service_ic_get_use_preedit (NimfxServiceIC *ic)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return ic->priv->use_preedit;
}

/**
 * nimfx_service_ic_set_password_mode:
 * @ic: a #NimfxServiceIC
 * @password_mode: whether the focused field takes a password
 *
 * While @password_mode is %TRUE (default is %FALSE), keys bypass the engine. The
 * engine itself stays selected and gets the keys again afterwards.
 */
void
nimfx_service_ic_set_password_mode (NimfxServiceIC *ic,
                                    gboolean        password_mode)
{
  g_autoptr(GObject) retained_context = ic ? g_object_ref (G_OBJECT (ic)) : NULL;

  g_debug (G_STRLOC ": %s: %d", G_STRFUNC, password_mode);

  g_return_if_fail (ic != NULL);

  password_mode = !!password_mode;
  if (ic->priv->password_mode == password_mode)
    return;

  ic->priv->password_mode = password_mode;

  /* Contexts can share the engine. Without the focus, its composition belongs
   * to another field. */
  if (!nimfx_service_ic_has_focus (ic))
    return;

  /* This waits for the client, which can change the mode or the focus. */
  if (password_mode)
    nimfx_service_ic_reset (ic);
  if (nimfx_service_ic_has_focus (ic))
    nimfx_service_ic_announce_engine (ic);
}

/**
 * nimfx_service_ic_set_cursor_location:
 * @ic: a #NimfxServiceIC
 * @area: a #NimfxRectangle
 *
 * Notifies the service @ic that a change in cursor position has been made. The
 * location is the position of a window position in root window coordinates.
 */
void
nimfx_service_ic_set_cursor_location (NimfxServiceIC       *ic,
                                      const NimfxRectangle *area)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_if_fail (ic != NULL);
  g_return_if_fail (area != NULL);

  /* Clients send unchanged locations once, so keep them even without an engine. */
  ic->priv->cursor_area = *area;

  if (G_UNLIKELY (ic->priv->engine == NULL))
    return;

  NimfxServer *server = nimfx_server_get_default ();

  if (!ic->priv->use_preedit && server && server->priv->preeditable)
    nimfx_preeditable_set_cursor_location (server->priv->preeditable, area);
}

/**
 * nimfx_service_ic_get_cursor_location:
 * @ic: a #NimfxServiceIC
 *
 * Returns: (transfer none): a #NimfxRectangle
 */
const NimfxRectangle *
nimfx_service_ic_get_cursor_location (NimfxServiceIC  *ic)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return &ic->priv->cursor_area;
}

/**
 * nimfx_service_ic_reset:
 * @ic: a #NimfxServiceIC
 */
void
nimfx_service_ic_reset (NimfxServiceIC *ic)
{
  g_autoptr(GObject) retained_context = ic ? g_object_ref (G_OBJECT (ic)) : NULL;

  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_if_fail (ic != NULL);

  if (G_LIKELY (ic->priv->engine))
    nimfx_engine_reset (ic->priv->engine, ic);
}

/**
 * nimfx_service_ic_change_engine_by_id:
 * @ic: a #NimfxServiceIC
 * @engine_id: engine id
 *
 * Changes the engine by engine id.
 */
void
nimfx_service_ic_change_engine_by_id (NimfxServiceIC *ic,
                                      const gchar    *engine_id)
{
  g_return_if_fail (ic != NULL);
  g_autoptr(GObject) retained_context = ic ? g_object_ref (G_OBJECT (ic)) : NULL;

  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxEngine *engine;
  NimfxServer *server = nimfx_server_get_default ();

  if (server == NULL)
    return;

  if (server->priv->use_singleton)
    engine = nimfx_server_get_engine_by_id (server, engine_id);
  else
    engine = nimfx_service_ic_get_engine_by_id (ic, engine_id);

  g_return_if_fail (engine != NULL);

  g_set_object (&ic->priv->engine, engine);
  nimfx_service_ic_announce_engine (ic);
}

/**
 * nimfx_service_ic_change_engine:
 * @ic: a #NimfxServiceIC
 * @engine_id: engine id
 * @method_id: method id
 *
 * Changes the engine by engine id and method id.
 */
void
nimfx_service_ic_change_engine (NimfxServiceIC *ic,
                                const gchar    *engine_id,
                                const gchar    *method_id)
{
  g_return_if_fail (ic != NULL);
  g_autoptr(GObject) retained_context = ic ? g_object_ref (G_OBJECT (ic)) : NULL;

  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxEngine *engine;
  NimfxServer *server = nimfx_server_get_default ();

  if (server == NULL)
    return;

  if (server->priv->use_singleton)
    engine = nimfx_server_get_engine_by_id (server, engine_id);
  else
    engine = nimfx_service_ic_get_engine_by_id (ic, engine_id);

  g_return_if_fail (engine != NULL);

  g_set_object (&ic->priv->engine, engine);
  nimfx_engine_set_method (engine, method_id);
  nimfx_service_ic_announce_engine (ic);
}

/**
 * nimfx_service_ic_get_service_id:
 * @ic: a #NimfxServiceIC
 *
 * Returns: (transfer none): a service id
 */
const gchar *
nimfx_service_ic_get_service_id (NimfxServiceIC *ic)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxServiceICClass *class = NIMFX_SERVICE_IC_GET_CLASS (ic);

  if (class->get_service_id)
  {
    return class->get_service_id (ic);
  }
  else
  {
    g_critical (G_STRLOC ": %s: You should implement your_get_service_id ()",
                G_STRFUNC);
    return NULL;
  }
}

/**
 * nimfx_service_ic_get_engine:
 * @ic: a #NimfxServiceIC
 *
 * Returns the associated #NimfxEngine instance.
 *
 * Returns: (transfer none): the engine instance
 */
NimfxEngine *
nimfx_service_ic_get_engine (NimfxServiceIC *ic)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return ic->priv->engine;
}

static NimfxEngine *
nimfx_service_ic_get_default_engine (NimfxServiceIC *ic)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GSettings   *settings;
  gchar       *engine_id;
  NimfxEngine *engine;

  settings  = g_settings_new ("org.nimfx.engines");
  engine_id = g_settings_get_string (settings, "default-engine");
  engine    = nimfx_service_ic_get_engine_by_id (ic, engine_id);

  if (G_UNLIKELY (engine == NULL))
  {
    g_settings_reset (settings, "default-engine");
    g_free (engine_id);
    engine_id = g_settings_get_string (settings, "default-engine");
    engine = nimfx_service_ic_get_engine_by_id (ic, engine_id);
  }

  g_free (engine_id);
  g_object_unref (settings);

  return engine;
}

static void
nimfx_service_ic_init (NimfxServiceIC *ic)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  ic->priv = nimfx_service_ic_get_instance_private (ic);
}

void
nimfx_service_ic_load_engine (NimfxServiceIC *ic,
                              const gchar    *engine_id,
                              NimfxServer    *server)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (ic->priv->engines)
  {
    if (server->priv->use_singleton)
    {
      if (ic->priv->engine &&
          g_list_find (server->priv->engines, ic->priv->engine) == NULL)
      {
        const gchar *id = nimfx_engine_get_id (ic->priv->engine);
        g_set_object (&ic->priv->engine, nimfx_server_get_engine_by_id (server, id));
      }

      g_list_free_full (ic->priv->engines, g_object_unref);
      ic->priv->engines = NULL;
    }
    else
    {
      NimfxModule *module;
      NimfxEngine *engine;

      module = g_hash_table_lookup (server->priv->modules, engine_id);
      if (module == NULL || !g_type_module_use (G_TYPE_MODULE (module)))
        return;
      engine = g_object_new (module->type, NULL);
      g_type_module_unuse (G_TYPE_MODULE (module));
      ic->priv->engines = g_list_prepend (ic->priv->engines, engine);
    }
  }
}

void
nimfx_service_ic_unload_engine (NimfxServiceIC *ic,
                                const gchar    *engine_id,
                                G_GNUC_UNUSED  NimfxEngine    *singleton_engine,
                                NimfxServer    *server)
{
  g_return_if_fail (ic != NULL);
  g_return_if_fail (server != NULL);
  g_autoptr(GObject) retained_context = g_object_ref (G_OBJECT (ic));

  gboolean active = ic->priv->engine &&
    g_strcmp0 (nimfx_engine_get_id (ic->priv->engine), engine_id) == 0;

  if (active)
  {
    nimfx_engine_reset (ic->priv->engine, ic);
    if (ic->priv->preedit_state == NIMFX_PREEDIT_STATE_START)
      nimfx_service_ic_emit_preedit_end (ic);
    g_free (ic->priv->preedit_string);
    nimfx_preedit_attr_freev (ic->priv->preedit_attrs);
    ic->priv->preedit_string = g_strdup ("");
    ic->priv->preedit_attrs = g_malloc0_n (1, sizeof (NimfxPreeditAttr *));
    ic->priv->preedit_cursor_pos = 0;
  }

  GList *link = g_list_find_custom (ic->priv->engines, engine_id,
                                    (GCompareFunc) on_comparing_engine_with_id);
  if (link)
  {
    NimfxEngine *removed = link->data;
    ic->priv->engines = g_list_delete_link (ic->priv->engines, link);
    g_object_unref (removed);
  }

  if (active && ic->priv->engine &&
      g_strcmp0 (nimfx_engine_get_id (ic->priv->engine), engine_id) == 0)
  {
    NimfxEngine *replacement = server->priv->use_singleton ?
      nimfx_server_get_default_engine (server) : nimfx_service_ic_get_default_engine (ic);
    g_set_object (&ic->priv->engine, replacement);
    nimfx_service_ic_announce_engine (ic);
  }
}

static void
nimfx_service_ic_constructed (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxServiceIC *ic     = NIMFX_SERVICE_IC (object);
  NimfxServer    *server = nimfx_server_get_default ();

  ic->priv->use_preedit   = TRUE;
  ic->priv->preedit_state = NIMFX_PREEDIT_STATE_END;

  if (server->priv->use_singleton)
  {
    g_set_object (&ic->priv->engine, nimfx_server_get_default_engine (server));
  }
  else
  {
    ic->priv->engines = nimfx_service_ic_load_engines (ic);
    g_set_object (&ic->priv->engine, nimfx_service_ic_get_default_engine (ic));
  }

  ic->priv->preedit_string     = g_strdup ("");
  ic->priv->preedit_attrs      = g_malloc0_n (1, sizeof (NimfxPreeditAttr *));
  ic->priv->preedit_attrs[0]   = NULL;
  ic->priv->preedit_cursor_pos = 0;

  g_set_weak_pointer (&ic->priv->server, server);
  g_ptr_array_add (server->priv->ics, ic);
}

static void
nimfx_service_ic_finalize (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxServiceIC *ic     = NIMFX_SERVICE_IC (object);
  NimfxServer    *server = ic->priv->server;

  if (server != NULL)
    g_ptr_array_remove_fast (server->priv->ics, ic);
  g_clear_weak_pointer (&ic->priv->server);

  g_clear_object (&ic->priv->engine);
  if (ic->priv->engines)
    g_list_free_full (ic->priv->engines, g_object_unref);

  g_free                   (ic->priv->preedit_string);
  nimfx_preedit_attr_freev (ic->priv->preedit_attrs);

  G_OBJECT_CLASS (nimfx_service_ic_parent_class)->finalize (object);
}

static void
nimfx_service_ic_class_init (NimfxServiceICClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GObjectClass *object_class = G_OBJECT_CLASS (class);

  object_class->finalize    = nimfx_service_ic_finalize;
  object_class->constructed = nimfx_service_ic_constructed;
}
