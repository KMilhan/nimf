/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-engine.c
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
#include "nimfx-engine.h"
#include "nimfx-server.h"
#include "nimfx-server-private.h"

struct _NimfxEnginePrivate
{
  gchar *surrounding_text;
  gint   surrounding_cursor_index;
};

G_DEFINE_ABSTRACT_TYPE_WITH_PRIVATE (NimfxEngine, nimfx_engine, G_TYPE_OBJECT);

/**
 * nimfx_engine_reset:
 * @engine: a #NimfxEngine
 * @ic: a #NimfxServiceIC associated with @engine
 *
 * Resets the @engine.
 */
void nimfx_engine_reset (NimfxEngine    *engine,
                         NimfxServiceIC *ic)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_if_fail (NIMFX_IS_ENGINE (engine));

  g_autoptr(GObject) retained = g_object_ref (G_OBJECT (engine));
  NimfxEngineClass *class = NIMFX_ENGINE_GET_CLASS (engine);

  if (class->reset)
    class->reset (engine, ic);
}

/**
 * nimfx_engine_focus_in:
 * @engine: a #NimfxEngine
 * @ic: a #NimfxServiceIC associated with @engine
 *
 * Notifies the language engine that the caller has gained focus.
 */
void
nimfx_engine_focus_in (NimfxEngine    *engine,
                       NimfxServiceIC *ic)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_if_fail (NIMFX_IS_ENGINE (engine));

  g_autoptr(GObject) retained = g_object_ref (G_OBJECT (engine));
  NimfxEngineClass *class = NIMFX_ENGINE_GET_CLASS (engine);

  if (class->focus_in)
    class->focus_in (engine, ic);
}

/**
 * nimfx_engine_focus_out:
 * @engine: a #NimfxEngine
 * @ic: a #NimfxServiceIC associated with @engine
 *
 * Notifies the language engine that the caller has lost focus.
 */
void nimfx_engine_focus_out (NimfxEngine    *engine,
                             NimfxServiceIC *ic)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_if_fail (NIMFX_IS_ENGINE (engine));

  g_autoptr(GObject) retained = g_object_ref (G_OBJECT (engine));
  NimfxEngineClass *class = NIMFX_ENGINE_GET_CLASS (engine);

  if (class->focus_out)
    class->focus_out (engine, ic);
}

/**
 * nimfx_engine_filter_event:
 * @engine: a #NimfxEngine
 * @ic: a #NimfxServiceIC associated with @engine
 * @event: a #NimfxEvent
 *
 * Let the language engine handle the event.
 *
 * Returns: %TRUE if the language engine consumed the event.
 */
gboolean
nimfx_engine_filter_event (NimfxEngine    *engine,
                           NimfxServiceIC *ic,
                           NimfxEvent     *event)
{
  NIMFX_PROFILE_SCOPE (NIMFX_PROFILE_ENGINE_FILTER, event ? event->key.type : -1);
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_autoptr(GObject) retained = g_object_ref (G_OBJECT (engine));
  NimfxEngineClass *class = NIMFX_ENGINE_GET_CLASS (engine);

  if (class->filter_event)
    return class->filter_event (engine, ic, event);
  else
    return FALSE;
}

/**
 * nimfx_engine_set_surrounding:
 * @engine: a #NimfxEngine
 * @text: surrounding text
 * @len: the byte length of @text
 * @cursor_index: the character index of the cursor within @text.
 *
 * Sets surrounding text in @engine. This function is expected to be
 * called in response to nimfx_engine_get_surrounding().
 */
void
nimfx_engine_set_surrounding (NimfxEngine *engine,
                              const char *text,
                              gint        len,
                              gint        cursor_index)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_if_fail (NIMFX_IS_ENGINE (engine));
  g_return_if_fail (len >= -1);
  g_return_if_fail (text != NULL || len == 0);

  gchar *copy;
  if (len == -1)
    copy = g_strdup (text);
  else if (len == 0)
    copy = g_strdup ("");
  else
    copy = g_strndup (text, (gsize) len);

  g_free (engine->priv->surrounding_text);
  engine->priv->surrounding_text         = copy;
  engine->priv->surrounding_cursor_index = cursor_index;
}

/**
 * nimfx_engine_get_surrounding:
 * @engine: a #NimfxEngine
 * @ic: a #NimfxServiceIC associated with @engine
 * @text: (out) (transfer full): location to store surrounding text
 * @cursor_index: (out) (transfer full): location to store cursor index
 *
 * This function internally calls nimfx_engine_emit_retrieve_surrounding().
 * Gets surrounding text from the caller of nimfx_im_set_surrounding(),
 * if available.
 *
 * Returns: %TRUE if surrounding text is available
 */
gboolean
nimfx_engine_get_surrounding (NimfxEngine     *engine,
                              NimfxServiceIC  *ic,
                              gchar          **text,
                              gint            *cursor_index)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  gboolean retval = nimfx_engine_emit_retrieve_surrounding (engine, ic);

  if (retval)
  {
    if (engine->priv->surrounding_text)
      *text = g_strdup (engine->priv->surrounding_text);
    else
      *text = g_strdup ("");

    *cursor_index = engine->priv->surrounding_cursor_index;
  }
  else
  {
    *text = NULL;
    *cursor_index = 0;
  }

  return retval;
}

/**
 * nimfx_engine_set_method:
 * @engine: a #NimfxEngine
 * @method_id: method id
 *
 * The engine may provide multiple input methods. Sets an input method by
 * @method_id
 */
void
nimfx_engine_set_method (NimfxEngine *engine,
                         const gchar *method_id)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_autoptr(GObject) retained = g_object_ref (G_OBJECT (engine));
  NimfxEngineClass *class = NIMFX_ENGINE_GET_CLASS (engine);

  if (class->set_method)
    class->set_method (engine, method_id);
}

/**
 * nimfx_engine_emit_preedit_start:
 * @engine: a #NimfxEngine
 * @ic: a #NimfxServiceIC associated with @engine
 *
 * Emits the #NimfxIM::preedit-start signal.
 */
void
nimfx_engine_emit_preedit_start (G_GNUC_UNUSED NimfxEngine    *engine,
                                 NimfxServiceIC *ic)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimfx_service_ic_emit_preedit_start (ic);
}

/**
 * nimfx_engine_emit_preedit_changed:
 * @engine: a #NimfxEngine
 * @ic: a #NimfxServiceIC associated with @engine
 * @preedit_string: preedit string
 * @attrs: #NimfxPreeditAttr array
 * @cursor_pos: cursor position within @preedit_string
 *
 * Emits the #NimfxIM::preedit-changed signal.
 */
void
nimfx_engine_emit_preedit_changed (G_GNUC_UNUSED NimfxEngine       *engine,
                                   NimfxServiceIC    *ic,
                                   const gchar       *preedit_string,
                                   NimfxPreeditAttr **attrs,
                                   gint               cursor_pos)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimfx_service_ic_emit_preedit_changed (ic, preedit_string, attrs, cursor_pos);
}

/**
 * nimfx_engine_emit_preedit_end:
 * @engine: a #NimfxEngine
 * @ic: a #NimfxServiceIC associated with @engine
 *
 * Emits the #NimfxIM::preedit-end signal.
 */
void
nimfx_engine_emit_preedit_end (G_GNUC_UNUSED NimfxEngine    *engine,
                               NimfxServiceIC *ic)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimfx_service_ic_emit_preedit_end (ic);
}

/**
 * nimfx_engine_emit_commit:
 * @engine: a #NimfxEngine
 * @ic: a #NimfxServiceIC associated with @engine
 * @text: text to commit
 *
 * Emits the #NimfxIM::commit signal.
 */
void
nimfx_engine_emit_commit (G_GNUC_UNUSED NimfxEngine    *engine,
                          NimfxServiceIC *ic,
                          const gchar    *text)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimfx_service_ic_emit_commit (ic, text);
}

/**
 * nimfx_engine_emit_delete_surrounding:
 * @engine: a #NimfxEngine
 * @ic: a #NimfxServiceIC associated with @engine
 * @offset:  the character offset from the cursor position of the text to be
 *           deleted. A negative value indicates a position before the cursor.
 * @n_chars: the number of characters to be deleted
 *
 * Emits the #NimfxIM::delete-surrounding signal.
 */
gboolean
nimfx_engine_emit_delete_surrounding (G_GNUC_UNUSED NimfxEngine    *engine,
                                      NimfxServiceIC *ic,
                                      gint            offset,
                                      gint            n_chars)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return nimfx_service_ic_emit_delete_surrounding (ic, offset, n_chars);
}

/**
 * nimfx_engine_emit_retrieve_surrounding:
 * @engine: a #NimfxEngine
 * @ic: a #NimfxServiceIC associated with @engine
 *
 * Emits the #NimfxIM::retrieve-surrounding signal.
 */
gboolean
nimfx_engine_emit_retrieve_surrounding (G_GNUC_UNUSED NimfxEngine    *engine,
                                        NimfxServiceIC *ic)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return nimfx_service_ic_emit_retrieve_surrounding (ic);
}

/**
 * nimfx_engine_status_changed:
 * @engine: a #NimfxEngine
 *
 * Notifies that the status of the @engine has changed.
 */
void
nimfx_engine_status_changed (NimfxEngine *engine)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_signal_emit_by_name (nimfx_server_get_default (), "engine-status-changed",
                         nimfx_engine_get_id (engine),
                         nimfx_engine_get_icon_name (engine));
}

/**
 * nimfx_engine_emit_beep:
 * @engine: a #NimfxEngine
 * @ic: a #NimfxServiceIC associated with @engine
 *
 * Emits the #NimfxIM::beep signal.
 */
void
nimfx_engine_emit_beep (G_GNUC_UNUSED NimfxEngine    *engine,
                        NimfxServiceIC *ic)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimfx_service_ic_emit_beep (ic);
}

static void
nimfx_engine_init (NimfxEngine *engine)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  engine->priv = nimfx_engine_get_instance_private (engine);
}

static void
nimfx_engine_finalize (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxEngine *engine = NIMFX_ENGINE (object);

  g_free (engine->priv->surrounding_text);

  G_OBJECT_CLASS (nimfx_engine_parent_class)->finalize (object);
}

/**
 * nimfx_engine_get_id:
 * @engine: #NimfxEngine
 *
 * Returns: (transfer none): engine id
 */
const gchar *
nimfx_engine_get_id (NimfxEngine *engine)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_autoptr(GObject) retained = g_object_ref (G_OBJECT (engine));
  NimfxEngineClass *class = NIMFX_ENGINE_GET_CLASS (engine);

  if (class->get_id)
    return class->get_id (engine);
  else
    g_critical ("You should implement your_engine_get_id ()");

  return NULL;
}

/**
 * nimfx_engine_get_candidatable:
 * @engine: #NimfxEngine
 *
 * Returns: (transfer none): a #NimfxCandidatable
 */
NimfxCandidatable *
nimfx_engine_get_candidatable (G_GNUC_UNUSED NimfxEngine *engine)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return nimfx_server_get_default ()->priv->candidatable;
}

/**
 * nimfx_engine_get_icon_name:
 * @engine: #NimfxEngine
 *
 * Returns: (transfer none): icon name
 */
const gchar *
nimfx_engine_get_icon_name (NimfxEngine *engine)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_autoptr(GObject) retained = g_object_ref (G_OBJECT (engine));
  NimfxEngineClass *class = NIMFX_ENGINE_GET_CLASS (engine);

  if (class->get_icon_name)
    return class->get_icon_name (engine);
  else
    g_critical ("You should implement your_engine_get_icon_name ()");

  return NULL;
}

static void
nimfx_engine_class_init (NimfxEngineClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  G_OBJECT_CLASS (class)->finalize = nimfx_engine_finalize;
}
