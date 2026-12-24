/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-rime.c
 * This file is part of Nimfx.
 *
 * Copyright (C) 2016-2020 Hodong Kim <cogniti@gmail.com>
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
#undef Bool
#include <rime_api.h>
#include <glib/gi18n.h>
#include <math.h>
#include <string.h>

static RimeApi *g_rime_api = NULL;

static inline RimeApi *
nimfx_rime_get_api (void)
{
  if (g_rime_api == NULL)
  {
    g_rime_api = rime_get_api ();
    if (g_rime_api == NULL)
      g_error ("Failed to get Rime API");
  }

  return g_rime_api;
}

#define NIMFX_TYPE_RIME             (nimfx_rime_get_type ())
#define NIMFX_RIME(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), NIMFX_TYPE_RIME, NimfxRime))
#define NIMFX_RIME_CLASS(klass)     (G_TYPE_CHECK_CLASS_CAST ((klass), NIMFX_TYPE_RIME, NimfxRimeClass))
#define NIMFX_IS_RIME(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), NIMFX_TYPE_RIME))
#define NIMFX_IS_RIME_CLASS(klass)  (G_TYPE_CHECK_CLASS_TYPE ((klass), NIMFX_TYPE_RIME))
#define NIMFX_RIME_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), NIMFX_TYPE_RIME, NimfxRimeClass))

typedef struct _NimfxRime      NimfxRime;
typedef struct _NimfxRimeClass NimfxRimeClass;

typedef struct
{
  GWeakRef ref;
  gint     ref_count;
} NimfxRimeHandle;

struct _NimfxRime
{
  NimfxEngine parent_instance;

  NimfxCandidatable *candidatable;
  gchar             *id;
  GString           *preedit;
  NimfxPreeditAttr **preedit_attrs;
  NimfxPreeditState  preedit_state;
  gint               cursor_pos;
  RimeSessionId      session_id;
  gint               current_page;
  gint               n_pages;
  GSettings         *settings;
  gboolean           is_simplified;
  NimfxRimeHandle   *handle;
};

struct _NimfxRimeClass
{
  /*< private >*/
  NimfxEngineClass parent_class;
};

static gint       nimfx_rime_ref_count = 0;
static GMutex     nimfx_rime_instances_lock;
static GPtrArray *nimfx_rime_instances = NULL;

typedef struct
{
  NimfxRimeHandle *handle;
  RimeSessionId    session_id;
  gboolean         is_simplified;
} NimfxRimeOptionNotification;

static NimfxRimeHandle *
nimfx_rime_handle_new (NimfxRime *rime)
{
  NimfxRimeHandle *handle = g_new0 (NimfxRimeHandle, 1);

  g_weak_ref_init (&handle->ref, rime);
  handle->ref_count = 1;
  return handle;
}

static NimfxRimeHandle *
nimfx_rime_handle_ref (NimfxRimeHandle *handle)
{
  g_atomic_int_inc (&handle->ref_count);
  return handle;
}

static void
nimfx_rime_handle_unref (gpointer data)
{
  NimfxRimeHandle *handle = data;

  if (handle == NULL)
    return;

  if (g_atomic_int_dec_and_test (&handle->ref_count))
  {
    g_weak_ref_clear (&handle->ref);
    g_free (handle);
  }
}

static void
nimfx_rime_option_notification_free (gpointer data)
{
  NimfxRimeOptionNotification *note = data;

  if (note == NULL)
    return;

  g_clear_pointer (&note->handle, nimfx_rime_handle_unref);
  g_free (note);
}

static gint
nimfx_rime_cursor_byte_to_char (const gchar *text, gint byte_pos)
{
  gsize len;

  if (text == NULL || byte_pos <= 0)
    return 0;

  len = strlen (text);
  if ((gsize) byte_pos > len)
    byte_pos = (gint) len;

  return (gint) g_utf8_strlen (text, byte_pos);
}

G_DEFINE_DYNAMIC_TYPE (NimfxRime, nimfx_rime, NIMFX_TYPE_ENGINE);

/* Helper function to show candidatable with proper positioning */
static void nimfx_rime_show_candidatable (NimfxRime *rime, NimfxServiceIC *target)
{
  gboolean use_preedit = nimfx_service_ic_get_use_preedit (target);
  
  /* For both X11 and Wayland: use consistent preedit logic */
  nimfx_candidatable_show (rime->candidatable, target, !use_preedit);
  
  g_debug ("RIME: Showing candidatable with use_preedit=%d, show_entry=%d", 
           use_preedit, !use_preedit);
}

static void nimfx_rime_update_preedit (NimfxEngine    *engine,
                                       NimfxServiceIC *target,
                                       const gchar    *new_preedit,
                                       gint            cursor_pos)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxRime *rime = NIMFX_RIME (engine);

  if (rime->preedit_state == NIMFX_PREEDIT_STATE_END && new_preedit[0] != 0)
  {
    rime->preedit_state = NIMFX_PREEDIT_STATE_START;
    nimfx_engine_emit_preedit_start (engine, target);
  }

  if (rime->preedit->len > 0 || new_preedit[0] != 0)
  {
    g_string_assign (rime->preedit, new_preedit);
    rime->cursor_pos = cursor_pos;
    rime->preedit_attrs[0]->start_index = 0;
    rime->preedit_attrs[0]->end_index = g_utf8_strlen (rime->preedit->str, -1);
    nimfx_engine_emit_preedit_changed (engine, target, rime->preedit->str,
                                       rime->preedit_attrs, cursor_pos);
  }

  if (rime->preedit_state == NIMFX_PREEDIT_STATE_START && rime->preedit->len == 0)
  {
    rime->preedit_state = NIMFX_PREEDIT_STATE_END;
    nimfx_engine_emit_preedit_end (engine, target);
  }
}

void nimfx_rime_reset (NimfxEngine    *engine,
                       NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxRime *rime = NIMFX_RIME (engine);

  nimfx_candidatable_hide (rime->candidatable);
  nimfx_rime_update_preedit (engine, target, "", 0);
  if (rime->session_id)
    nimfx_rime_get_api ()->process_key (rime->session_id, NIMFX_KEY_Escape, 0);
}

void
nimfx_rime_focus_in (G_GNUC_UNUSED NimfxEngine    *engine,
                     G_GNUC_UNUSED NimfxServiceIC *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

void
nimfx_rime_focus_out (NimfxEngine    *engine,
                      NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimfx_candidatable_hide (NIMFX_RIME (engine)->candidatable);
  nimfx_rime_reset (engine, target);
}

static void
nimfx_rime_update_candidate (NimfxEngine    *engine,
                             NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxRime *rime = NIMFX_RIME (engine);
  int i;

  RimeApi *api = nimfx_rime_get_api ();
  RIME_STRUCT (RimeContext, context);

  if (!api->get_context (rime->session_id, &context))
  {
    rime->current_page = 0;
    rime->n_pages = 0;
    nimfx_candidatable_hide (rime->candidatable);
    api->free_context (&context);
    return;
  }

  /* Update page values even when no candidates to maintain state */
  if (context.menu.num_candidates == 0)
  {
    rime->current_page = 0;
    rime->n_pages = 0;
    nimfx_candidatable_clear (rime->candidatable, target);
    api->free_context (&context);
    return;
  }

  rime->current_page = context.menu.page_no + 1;
  rime->n_pages = context.menu.page_no + 1;

  if (!context.menu.is_last_page)
    rime->n_pages++;

  nimfx_candidatable_clear (rime->candidatable, target);

  g_debug ("RIME: Adding %d candidates to candidatable", context.menu.num_candidates);
  
  for (i = 0; i < context.menu.num_candidates; i++)
  {
    const gchar *candidate_text = context.menu.candidates[i].text;
    const gchar *candidate_comment = context.menu.candidates[i].comment;
    
    g_debug ("RIME: Candidate %d: text='%s', comment='%s'", 
             i, candidate_text ? candidate_text : "NULL",
             candidate_comment ? candidate_comment : "NULL");
    
    nimfx_candidatable_append (rime->candidatable,
                               candidate_text,
                               candidate_comment);
  }
  
  /* Set selection after all candidates are added */
  if (context.menu.num_candidates > 0)
  {
    g_debug ("RIME: Setting highlighted candidate index: %d", context.menu.highlighted_candidate_index);
    nimfx_candidatable_select_item_by_index_in_page (rime->candidatable,
                                                     context.menu.highlighted_candidate_index);
  }

  gint page_size = context.menu.page_size > 0 ? context.menu.page_size : 5;
  nimfx_candidatable_set_page_values (rime->candidatable, target,
                                      context.menu.page_no + 1, rime->n_pages,
                                      page_size);
  
  /* Always ensure candidatable is visible after adding candidates */
  if (!nimfx_candidatable_is_visible (rime->candidatable))
  {
    g_debug ("RIME: Showing candidatable with %d candidates", context.menu.num_candidates);
    nimfx_rime_show_candidatable (rime, target);
  }
  
  api->free_context (&context);
}

static void nimfx_rime_update_preedit2 (NimfxEngine    *engine,
                                        NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxRime *rime = NIMFX_RIME (engine);
  RimeApi   *api  = nimfx_rime_get_api ();

  RIME_STRUCT (RimeContext, context);

  if (!api->get_context (rime->session_id, &context) ||
      context.composition.length == 0)
  {
    nimfx_rime_update_preedit (engine, target, "", 0);
    api->free_context (&context);
    return;
  }

  if (context.commit_text_preview)
    nimfx_rime_update_preedit (engine, target, context.commit_text_preview,
                               g_utf8_strlen (context.commit_text_preview, -1));
  else
    nimfx_rime_update_preedit (engine, target, "", 0);

  /* Set auxiliary text and ensure candidatable is visible in Wayland */
  if (context.composition.preedit && context.composition.length > 0)
  {
    gint cursor_pos = nimfx_rime_cursor_byte_to_char (context.composition.preedit,
                                                      context.composition.cursor_pos);
    g_debug ("RIME: Setting auxiliary text: '%s' (cursor_pos=%d)",
             context.composition.preedit, cursor_pos);
    nimfx_candidatable_set_auxiliary_text (rime->candidatable,
                                           context.composition.preedit,
                                           cursor_pos);
    
    /* Show candidatable if not visible and we have candidates or composition */
    if (!nimfx_candidatable_is_visible (rime->candidatable))
    {
      g_debug ("RIME: Showing candidatable for composition: %s", context.composition.preedit);
      nimfx_rime_show_candidatable (rime, target);
    }
  }
  api->free_context (&context);
}

static void nimfx_rime_update (NimfxEngine    *engine,
                               NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxRime *rime = NIMFX_RIME (engine);
  RimeApi   *api  = nimfx_rime_get_api ();

  /* commit text */
  RIME_STRUCT (RimeCommit, commit);

  if (api->get_commit (rime->session_id, &commit))
  {
    if (commit.text)
    {
      g_debug ("RIME: Committing text: %s", commit.text);
      nimfx_engine_emit_commit (engine, target, commit.text);
    }
    api->free_commit (&commit);
  }

  RIME_STRUCT (RimeContext, context);

  if (!api->get_context (rime->session_id, &context))
  {
    g_debug ("RIME: Failed to get context");
    rime->current_page = 0;
    rime->n_pages = 0;
    nimfx_rime_update_preedit (engine, target, "", 0);
    nimfx_candidatable_clear (rime->candidatable, target);
    nimfx_candidatable_hide (rime->candidatable);
    api->free_context (&context);
    return;
  }

  g_debug ("RIME: Got context - composition.length=%d, menu.num_candidates=%d, preview=%s",
           context.composition.length, context.menu.num_candidates,
           context.commit_text_preview ? context.commit_text_preview : "NULL");

  /* Only hide when there's absolutely nothing to show */
  if (context.composition.length == 0 && 
      context.menu.num_candidates == 0 && 
      !context.commit_text_preview)
  {
    rime->current_page = 0;
    rime->n_pages = 0;
    nimfx_rime_update_preedit (engine, target, "", 0);
    nimfx_candidatable_clear (rime->candidatable, target);
    nimfx_candidatable_hide (rime->candidatable);
    api->free_context (&context);
    return;
  }

  /* Update preedit first */
  nimfx_rime_update_preedit2 (engine, target);

  /* Then handle candidates */
  if (context.menu.num_candidates > 0)
  {
    /* Update candidates first */
    nimfx_rime_update_candidate (engine, target);
    
    /* Show candidate window if not visible */
    if (!nimfx_candidatable_is_visible (rime->candidatable))
    {
      g_debug ("RIME: Showing candidatable with %d candidates", context.menu.num_candidates);
      nimfx_rime_show_candidatable (rime, target);
    }
  }
  else if (context.composition.length > 0)
  {
    /* Keep candidatable visible even without candidates if composing */
    g_debug ("RIME: Composition exists but no candidates, keeping candidatable");
    nimfx_candidatable_clear (rime->candidatable, target);
    
    /* Show empty candidatable with auxiliary text for composition */
    if (!nimfx_candidatable_is_visible (rime->candidatable))
    {
      g_debug ("RIME: Showing empty candidatable for composition");
      nimfx_rime_show_candidatable (rime, target);
    }
  }
  else
  {
    /* Hide only when no composition and no candidates */
    g_debug ("RIME: No composition and no candidates");
    nimfx_candidatable_clear (rime->candidatable, target);
    
    /* Hide candidatable when no content */
    g_debug ("RIME: Hiding candidatable (no content)");
    nimfx_candidatable_hide (rime->candidatable);
  }

  api->free_context (&context);
}

static void
on_candidate_clicked (NimfxEngine    *engine,
                      NimfxServiceIC *target,
                      G_GNUC_UNUSED gchar         *text,
                      gint           index)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxRime *nimfx_rime = NIMFX_RIME (engine);
  RimeApi   *api        = nimfx_rime_get_api ();

  if (RIME_API_AVAILABLE (api, select_candidate_on_current_page) ||
      RIME_API_AVAILABLE (api, select_candidate))
  {
    RIME_STRUCT(RimeContext, context);
    gint page_size;

    if (!api->get_context (nimfx_rime->session_id, &context) ||
        context.composition.length == 0 ||
        index < 0 || index >= context.menu.num_candidates)
    {
      api->free_context (&context);
      return;
    }

    page_size = context.menu.page_size > 0 ? context.menu.page_size : 5;
    if (RIME_API_AVAILABLE (api, select_candidate_on_current_page))
      api->select_candidate_on_current_page (nimfx_rime->session_id,
                                             (size_t) index);
    else
      api->select_candidate (nimfx_rime->session_id,
                             (size_t) (context.menu.page_no * page_size + index));
    api->free_context (&context);
    nimfx_rime_update (engine, target);
  }
}

static gboolean
nimfx_rime_page_up (NimfxEngine *engine, NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxRime *rime = NIMFX_RIME (engine);
  gboolean handled;

  if (!rime->session_id)
    return FALSE;

  handled = nimfx_rime_get_api ()->process_key (rime->session_id, NIMFX_KEY_Page_Up, 0);
  nimfx_rime_update_candidate (engine, target);

  return handled;
}

static gboolean
nimfx_rime_page_down (NimfxEngine *engine, NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxRime *rime = NIMFX_RIME (engine);
  gboolean handled;

  if (!rime->session_id)
    return FALSE;

  handled = nimfx_rime_get_api ()->process_key (rime->session_id, NIMFX_KEY_Page_Down, 0);
  nimfx_rime_update_candidate (engine, target);

  return handled;
}

static void
on_candidate_scrolled (NimfxEngine    *engine,
                       NimfxServiceIC *target,
                       gdouble         value)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxRime *rime = NIMFX_RIME (engine);
  gint target_page;

  if (!rime->session_id || rime->n_pages <= 1 || isnan (value))
    return;

  if (value <= 1.0)
    target_page = 1;
  else if (value >= (gdouble) rime->n_pages)
    target_page = rime->n_pages;
  else
    target_page = (gint) value;

  if (target_page == rime->current_page)
    return;

  while (rime->n_pages > 1)
  {
    gint current_page = rime->current_page;
    gint d = target_page - current_page;
    gboolean moved;

    if (d > 0)
      moved = nimfx_rime_page_down (engine, target);
    else if (d < 0)
      moved = nimfx_rime_page_up (engine, target);
    else
      break;

    if (!moved || rime->n_pages == 0)
      break;

    if (ABS (target_page - rime->current_page) >= ABS (d))
      break;
  }

  nimfx_rime_update_preedit2 (engine, target);
}

gboolean
nimfx_rime_filter_event (NimfxEngine    *engine,
                         NimfxServiceIC *target,
                         NimfxEvent     *event)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxRime *rime = NIMFX_RIME (engine);

  gboolean retval = FALSE;

  if (event->key.type == NIMFX_EVENT_KEY_RELEASE)
    return FALSE;

  if (!rime->session_id) {
    g_warning ("Invalid Rime session ID");
    return FALSE;
  }

  g_debug ("RIME: Processing key - keyval=%d (%c), state=%d, session_id=%lu",
           event->key.keyval, (char) event->key.keyval, event->key.state,
           (gulong) rime->session_id);
  
  /* Check if candidatable is visible for special key handling */
  gboolean candidatable_visible = nimfx_candidatable_is_visible (rime->candidatable);
  
  /* Handle Escape directly; Up/Down/Return go to Rime so highlight and commit
   * behavior stay synchronized with the active schema. */
  if (candidatable_visible && event->key.keyval == NIMFX_KEY_Escape)
  {
    g_debug ("RIME: Escape key pressed");
    nimfx_rime_reset (engine, target);
    return TRUE;
  }
  
  /* Process key through Rime */
  RimeApi *api = nimfx_rime_get_api ();
  retval = api->process_key (rime->session_id, event->key.keyval,
                             event->key.state & NIMFX_MODIFIER_MASK);
  
  g_debug ("RIME: process_key returned %d", retval);
  
  /* Update state after key processing */
  nimfx_rime_update (engine, target);
  
  /* On Wayland, only keep non-shortcut keys consumed while actively composing. */
  const gchar *session_type = g_getenv ("XDG_SESSION_TYPE");
  if (!retval && session_type && g_strcmp0 (session_type, "wayland") == 0)
  {
    guint32 shortcut_mods = NIMFX_CONTROL_MASK | NIMFX_MOD1_MASK |
                            NIMFX_MOD4_MASK | NIMFX_SUPER_MASK |
                            NIMFX_HYPER_MASK | NIMFX_META_MASK;

    if (!(event->key.state & shortcut_mods))
    {
      RIME_STRUCT (RimeContext, context);
      gboolean has_composition = FALSE;
      gboolean has_candidates = FALSE;

      if (api->get_context (rime->session_id, &context))
      {
        has_composition = (context.composition.length > 0);
        has_candidates = (context.menu.num_candidates > 0);
        g_debug ("RIME: Post-update state - composition.length=%d, candidates=%d, commit_preview=%s",
                 context.composition.length, context.menu.num_candidates,
                 context.commit_text_preview ? context.commit_text_preview : "NULL");
        api->free_context (&context);
      }

      if (has_composition || has_candidates || candidatable_visible)
      {
        g_debug ("RIME: Wayland consuming key '%c' (%d) - comp=%d, cand=%d, visible=%d",
                 (char) event->key.keyval, event->key.keyval,
                 has_composition, has_candidates, candidatable_visible);
        return TRUE;
      }
    }

    g_debug ("RIME: Wayland NOT consuming key '%c' (%d)",
             (char) event->key.keyval, event->key.keyval);
  }

  return retval;
}

static void
on_changed_simplification (GSettings *settings,
                           gchar     *key,
                           NimfxRime *rime)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (!rime->session_id)
    return;

  RimeApi *api = nimfx_rime_get_api ();
  Bool is_simplified  = api->get_option (rime->session_id, "simplification");
  rime->is_simplified = g_settings_get_boolean (settings, key);

  if (!rime->is_simplified != !is_simplified)
    api->set_option (rime->session_id, "simplification", rime->is_simplified);

  nimfx_engine_status_changed (NIMFX_ENGINE (rime));
}

static gboolean
apply_option_notification (gpointer data)
{
  NimfxRimeOptionNotification *note = data;
  NimfxRime *rime = g_weak_ref_get (&note->handle->ref);

  if (rime == NULL)
    return G_SOURCE_REMOVE;

  if (rime->session_id != 0 &&
      (note->session_id == 0 || rime->session_id == note->session_id) &&
      g_settings_get_boolean (rime->settings, "simplification") != note->is_simplified)
  {
    rime->is_simplified = note->is_simplified;
    /* Block our own handler so persisting a Rime notification cannot echo
     * RimeSetOption() back and spin on alternating queued notifications. */
    g_signal_handlers_block_by_func (rime->settings,
                                     on_changed_simplification, rime);
    g_settings_set_boolean (rime->settings, "simplification", note->is_simplified);
    g_signal_handlers_unblock_by_func (rime->settings,
                                       on_changed_simplification, rime);
    nimfx_engine_status_changed (NIMFX_ENGINE (rime));
  }

  g_object_unref (rime);
  return G_SOURCE_REMOVE;
}

static void on_notification (G_GNUC_UNUSED void *context_object,
                             RimeSessionId        session_id,
                             const char          *message_type,
                             const char          *message_value)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (!g_strcmp0 (message_type, "option"))
  {
    gboolean is_simplified;
    GPtrArray *live = NULL;
    guint i;

    if (!g_strcmp0 (message_value, "simplification"))
      is_simplified = TRUE;
    else if (!g_strcmp0 (message_value, "!simplification"))
      is_simplified = FALSE;
    else
      return;

    /* Snapshot handle refs only so the worker thread never acquires or drops
     * a strong ref to NimfxRime (finalizing here would self-join). */
    g_mutex_lock (&nimfx_rime_instances_lock);
    if (nimfx_rime_instances != NULL)
    {
      live = g_ptr_array_new_with_free_func (nimfx_rime_handle_unref);
      for (i = 0; i < nimfx_rime_instances->len; i++)
      {
        NimfxRimeHandle *handle = g_ptr_array_index (nimfx_rime_instances, i);
        g_ptr_array_add (live, nimfx_rime_handle_ref (handle));
      }
    }
    g_mutex_unlock (&nimfx_rime_instances_lock);

    if (live != NULL)
    {
      for (i = 0; i < live->len; i++)
      {
        NimfxRimeHandle *handle = g_ptr_array_index (live, i);
        NimfxRimeOptionNotification *note = g_new0 (NimfxRimeOptionNotification, 1);

        note->handle = nimfx_rime_handle_ref (handle);
        note->session_id = session_id;
        note->is_simplified = is_simplified;
        /* Always queue asynchronously: g_main_context_invoke_full() can run
         * synchronously on the main thread while librime holds Service::Notify's
         * non-recursive mutex, causing a self-deadlock on RimeSetOption(). */
        {
          GSource *source = g_idle_source_new ();
          g_source_set_priority (source, G_PRIORITY_DEFAULT);
          g_source_set_callback (source, apply_option_notification, note,
                                 nimfx_rime_option_notification_free);
          g_source_attach (source, NULL);
          g_source_unref (source);
        }
      }
      g_ptr_array_free (live, TRUE);
    }
  }
  else if (!g_strcmp0 (message_type, "deploy"))
  {
    if (!g_strcmp0 (message_value, "start"))
      g_message ("Rime is under maintenance ...");
    else if (!g_strcmp0 (message_value, "success"))
      g_message ("Rime is ready.");
    else if (!g_strcmp0 (message_value, "failure"))
      g_warning ("Rime has encountered an error. "
                 "See /tmp/nimfx-rime.WARNING for details.");
  }
}

static void
nimfx_rime_init (NimfxRime *rime)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  rime->settings  = g_settings_new ("org.nimfx.engines.nimfx-rime");
  rime->is_simplified =
    g_settings_get_boolean (rime->settings, "simplification");
  rime->id        = g_strdup ("nimfx-rime");
  rime->preedit   = g_string_new ("");
  rime->preedit_attrs  = g_malloc0_n (2, sizeof (NimfxPreeditAttr *));
  rime->preedit_attrs[0] = nimfx_preedit_attr_new (NIMFX_PREEDIT_ATTR_UNDERLINE, 0, 0);
  rime->preedit_attrs[1] = NULL;

  rime->handle = nimfx_rime_handle_new (rime);
  g_mutex_lock (&nimfx_rime_instances_lock);
  if (nimfx_rime_instances == NULL)
    nimfx_rime_instances = g_ptr_array_new_with_free_func (nimfx_rime_handle_unref);
  g_ptr_array_add (nimfx_rime_instances, nimfx_rime_handle_ref (rime->handle));
  g_mutex_unlock (&nimfx_rime_instances_lock);

  RimeApi *api = nimfx_rime_get_api ();

  if (nimfx_rime_ref_count == 0)
  {
    gchar *user_data_dir;
    static gboolean setup_done = FALSE;

    user_data_dir = g_build_filename (g_get_user_config_dir (),
                                      "nimfx", "rime", NULL);

    if (!g_file_test (user_data_dir, G_FILE_TEST_IS_DIR))
      g_mkdir_with_parents (user_data_dir, 0700);

    RIME_STRUCT (RimeTraits, traits);
    traits.shared_data_dir        = "/usr/share/rime-data";
    traits.user_data_dir          = user_data_dir;
    traits.distribution_name      = _("Rime");
    traits.distribution_code_name = "nimfx-rime";
    traits.distribution_version   = RIME_API_AVAILABLE (api, get_version)
                                      ? api->get_version () : "unknown";
    traits.app_name               = "nimfx-rime";

    if (!setup_done)
    {
      if (RIME_API_AVAILABLE (api, setup))
        api->setup (&traits);
      setup_done = TRUE;
    }

    api->set_notification_handler (on_notification, NULL);
    api->initialize (&traits);
    api->start_maintenance (False);

    g_free (user_data_dir);
  }

  nimfx_rime_ref_count++;

  rime->session_id = api->create_session ();
  g_message ("RIME: Created session with ID=%lu", (gulong) rime->session_id);
  
  if (rime->session_id) {
    api->set_option (rime->session_id, "simplification", rime->is_simplified);
  } else {
    g_warning ("Failed to create Rime session");
  }

  g_signal_connect_data (rime->settings, "changed::simplification",
          G_CALLBACK (on_changed_simplification), rime, NULL, G_CONNECT_AFTER);
}

static void
nimfx_rime_finalize (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxRime *rime = NIMFX_RIME (object);

  NimfxRimeHandle *handle = NULL;

  g_mutex_lock (&nimfx_rime_instances_lock);
  if (rime->handle != NULL)
  {
    handle = rime->handle;
    rime->handle = NULL;
    g_weak_ref_set (&handle->ref, NULL);
    if (nimfx_rime_instances != NULL)
    {
      g_ptr_array_remove (nimfx_rime_instances, handle);
      if (nimfx_rime_instances->len == 0)
        g_clear_pointer (&nimfx_rime_instances, g_ptr_array_unref);
    }
  }
  g_mutex_unlock (&nimfx_rime_instances_lock);

  g_clear_pointer (&handle, nimfx_rime_handle_unref);

  g_signal_handlers_disconnect_by_data (rime->settings, rime);

  g_string_free (rime->preedit, TRUE);
  nimfx_preedit_attr_freev (rime->preedit_attrs);
  g_free (rime->id);

  RimeApi *api = nimfx_rime_get_api ();

  if (rime->session_id)
  {
    api->destroy_session (rime->session_id);
    rime->session_id = 0;
  }

  if (--nimfx_rime_ref_count == 0)
  {
    if (RIME_API_AVAILABLE (api, join_maintenance_thread))
      api->join_maintenance_thread ();
    api->set_notification_handler (NULL, NULL);
    api->finalize ();
  }

  g_object_unref (rime->settings);

  G_OBJECT_CLASS (nimfx_rime_parent_class)->finalize (object);
}

const gchar *
nimfx_rime_get_id (NimfxEngine *engine)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (NIMFX_IS_ENGINE (engine), NULL);

  return NIMFX_RIME (engine)->id;
}

const gchar *
nimfx_rime_get_icon_name (NimfxEngine *engine)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (NIMFX_IS_ENGINE (engine), NULL);

  NimfxRime *rime = NIMFX_RIME (engine);

  if (rime->session_id &&
      nimfx_rime_get_api ()->get_option (rime->session_id, "simplification"))
    return "nimfx-rime-simplified";
  else
    return "nimfx-rime-traditional";
}

static void
nimfx_rime_constructed (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  G_OBJECT_CLASS (nimfx_rime_parent_class)->constructed (object);

  NimfxRime *rime = NIMFX_RIME (object);

  rime->candidatable = nimfx_engine_get_candidatable (NIMFX_ENGINE (rime));
  
  if (!rime->candidatable)
  {
    g_warning ("RIME: Failed to get candidatable");
  }
  else
  {
    g_debug ("RIME: Candidatable successfully obtained");
    /* Check if we're running on Wayland */
    const gchar *session_type = g_getenv ("XDG_SESSION_TYPE");
    if (session_type && g_strcmp0 (session_type, "wayland") == 0)
    {
      g_debug ("RIME: Running on Wayland, adjusting candidatable behavior");
    }
  }
}

static void
nimfx_rime_class_init (NimfxRimeClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GObjectClass *object_class = G_OBJECT_CLASS (class);
  NimfxEngineClass *engine_class = NIMFX_ENGINE_CLASS (class);

  engine_class->filter_event       = nimfx_rime_filter_event;
  engine_class->reset              = nimfx_rime_reset;
  engine_class->focus_in           = nimfx_rime_focus_in;
  engine_class->focus_out          = nimfx_rime_focus_out;

  engine_class->candidate_page_up   = nimfx_rime_page_up;
  engine_class->candidate_page_down = nimfx_rime_page_down;
  engine_class->candidate_clicked   = on_candidate_clicked;
  engine_class->candidate_scrolled  = on_candidate_scrolled;

  engine_class->get_id             = nimfx_rime_get_id;
  engine_class->get_icon_name      = nimfx_rime_get_icon_name;

  object_class->constructed = nimfx_rime_constructed;
  object_class->finalize    = nimfx_rime_finalize;
}

static void
nimfx_rime_class_finalize (G_GNUC_UNUSED NimfxRimeClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

void module_register_type (GTypeModule *type_module)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimfx_rime_register_type (type_module);
}

GType module_get_type ()
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return nimfx_rime_get_type ();
}
