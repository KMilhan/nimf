/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimf-rime.c
 * This file is part of Nimf.
 *
 * Copyright (C) 2016-2020 Hodong Kim <cogniti@gmail.com>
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

#include <nimf.h>
#undef Bool
#include <rime_api.h>
/* Include deprecated API header for newer librime versions (>= 1.10.0) */
#if __has_include(<rime_api_deprecated.h>)
#include <rime_api_deprecated.h>
#endif
#include <glib/gi18n.h>
#include <math.h>
#include <string.h>

/* For librime 1.13+, we need to use the API structure */
static RimeApi *g_rime_api = NULL;

static inline void ensure_rime_api(void) {
  if (!g_rime_api) {
    g_rime_api = rime_get_api();
    if (!g_rime_api) {
      g_error("Failed to get Rime API");
    }
  }
}

/* Redefine all Rime functions to use the API structure */
#define RimeSetupLogging(x) /* deprecated in new versions */
#define RimeSetNotificationHandler(f, ctx) do { ensure_rime_api(); if (g_rime_api->set_notification_handler) g_rime_api->set_notification_handler(f, ctx); } while(0)
#define RimeInitialize(t) do { ensure_rime_api(); if (g_rime_api->initialize) g_rime_api->initialize(t); } while(0)
#define RimeStartMaintenance(x) do { ensure_rime_api(); if (g_rime_api->start_maintenance) g_rime_api->start_maintenance(x); } while(0)
#define RimeFinalize() do { ensure_rime_api(); if (g_rime_api->finalize) g_rime_api->finalize(); } while(0)
#define RimeCreateSession() (ensure_rime_api(), g_rime_api->create_session ? g_rime_api->create_session() : 0)
#define RimeDestroySession(s) do { ensure_rime_api(); if (g_rime_api->destroy_session) g_rime_api->destroy_session(s); } while(0)
#define RimeProcessKey(s, k, m) (ensure_rime_api(), g_rime_api->process_key ? g_rime_api->process_key(s, k, m) : False)
#define RimeGetContext(s, c) (ensure_rime_api(), g_rime_api->get_context ? g_rime_api->get_context(s, c) : False)
#define RimeFreeContext(c) do { ensure_rime_api(); if (g_rime_api->free_context) g_rime_api->free_context(c); } while(0)
#define RimeGetCommit(s, c) (ensure_rime_api(), g_rime_api->get_commit ? g_rime_api->get_commit(s, c) : False)
#define RimeFreeCommit(c) do { ensure_rime_api(); if (g_rime_api->free_commit) g_rime_api->free_commit(c); } while(0)
#define RimeGetOption(s, o) (ensure_rime_api(), g_rime_api->get_option ? g_rime_api->get_option(s, o) : False)
#define RimeSetOption(s, o, v) do { ensure_rime_api(); if (g_rime_api->set_option) g_rime_api->set_option(s, o, v); } while(0)
#define RimeGetVersion() (ensure_rime_api(), g_rime_api->get_version ? g_rime_api->get_version() : "unknown")

#define NIMF_TYPE_RIME             (nimf_rime_get_type ())
#define NIMF_RIME(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), NIMF_TYPE_RIME, NimfRime))
#define NIMF_RIME_CLASS(klass)     (G_TYPE_CHECK_CLASS_CAST ((klass), NIMF_TYPE_RIME, NimfRimeClass))
#define NIMF_IS_RIME(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), NIMF_TYPE_RIME))
#define NIMF_IS_RIME_CLASS(klass)  (G_TYPE_CHECK_CLASS_TYPE ((klass), NIMF_TYPE_RIME))
#define NIMF_RIME_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), NIMF_TYPE_RIME, NimfRimeClass))

typedef struct _NimfRime      NimfRime;
typedef struct _NimfRimeClass NimfRimeClass;

typedef struct
{
  GWeakRef ref;
  gint     ref_count;
} NimfRimeHandle;

struct _NimfRime
{
  NimfEngine parent_instance;

  NimfCandidatable *candidatable;
  gchar            *id;
  GString          *preedit;
  NimfPreeditAttr **preedit_attrs;
  NimfPreeditState  preedit_state;
  gint              cursor_pos;
  RimeSessionId     session_id;
  gint              current_page;
  gint              n_pages;
  GSettings        *settings;
  gboolean          is_simplified;
  NimfRimeHandle   *handle;
};

struct _NimfRimeClass
{
  /*< private >*/
  NimfEngineClass parent_class;
};

static gint       nimf_rime_ref_count = 0;
static GMutex     nimf_rime_instances_lock;
static GPtrArray *nimf_rime_instances = NULL;

typedef struct
{
  NimfRimeHandle *handle;
  RimeSessionId   session_id;
  gboolean        is_simplified;
} NimfRimeOptionNotification;

static NimfRimeHandle *
nimf_rime_handle_new (NimfRime *rime)
{
  NimfRimeHandle *handle = g_new0 (NimfRimeHandle, 1);

  g_weak_ref_init (&handle->ref, rime);
  handle->ref_count = 1;
  return handle;
}

static NimfRimeHandle *
nimf_rime_handle_ref (NimfRimeHandle *handle)
{
  g_atomic_int_inc (&handle->ref_count);
  return handle;
}

static void
nimf_rime_handle_unref (gpointer data)
{
  NimfRimeHandle *handle = data;

  if (handle == NULL)
    return;

  if (g_atomic_int_dec_and_test (&handle->ref_count))
  {
    g_weak_ref_clear (&handle->ref);
    g_free (handle);
  }
}

static void
nimf_rime_option_notification_free (gpointer data)
{
  NimfRimeOptionNotification *note = data;

  if (note == NULL)
    return;

  g_clear_pointer (&note->handle, nimf_rime_handle_unref);
  g_free (note);
}

static gint
nimf_rime_cursor_byte_to_char (const gchar *text, gint byte_pos)
{
  gsize len;

  if (text == NULL || byte_pos <= 0)
    return 0;

  len = strlen (text);
  if ((gsize) byte_pos > len)
    byte_pos = (gint) len;

  return (gint) g_utf8_strlen (text, byte_pos);
}

G_DEFINE_DYNAMIC_TYPE (NimfRime, nimf_rime, NIMF_TYPE_ENGINE);

/* Helper function to show candidatable with proper positioning */
static void nimf_rime_show_candidatable (NimfRime *rime, NimfServiceIC *target)
{
  gboolean use_preedit = nimf_service_ic_get_use_preedit (target);
  
  /* For both X11 and Wayland: use consistent preedit logic */
  nimf_candidatable_show (rime->candidatable, target, !use_preedit);
  
  g_debug ("RIME: Showing candidatable with use_preedit=%d, show_entry=%d", 
           use_preedit, !use_preedit);
}

static void nimf_rime_update_preedit (NimfEngine    *engine,
                                      NimfServiceIC *target,
                                      const gchar   *new_preedit,
                                      gint           cursor_pos)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfRime *rime = NIMF_RIME (engine);

  if (rime->preedit_state == NIMF_PREEDIT_STATE_END && new_preedit[0] != 0)
  {
    rime->preedit_state = NIMF_PREEDIT_STATE_START;
    nimf_engine_emit_preedit_start (engine, target);
  }

  if (rime->preedit->len > 0 || new_preedit[0] != 0)
  {
    g_string_assign (rime->preedit, new_preedit);
    rime->cursor_pos = cursor_pos;
    rime->preedit_attrs[0]->start_index = 0;
    rime->preedit_attrs[0]->end_index = g_utf8_strlen (rime->preedit->str, -1);
    nimf_engine_emit_preedit_changed (engine, target, rime->preedit->str,
                                      rime->preedit_attrs, cursor_pos);
  }

  if (rime->preedit_state == NIMF_PREEDIT_STATE_START && rime->preedit->len == 0)
  {
    rime->preedit_state = NIMF_PREEDIT_STATE_END;
    nimf_engine_emit_preedit_end (engine, target);
  }
}

void nimf_rime_reset (NimfEngine    *engine,
                      NimfServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfRime *rime = NIMF_RIME (engine);

  nimf_candidatable_hide (rime->candidatable);
  nimf_rime_update_preedit (engine, target, "", 0);
  if (rime->session_id)
    RimeProcessKey (rime->session_id, NIMF_KEY_Escape, 0);
}

void
nimf_rime_focus_in (G_GNUC_UNUSED NimfEngine    *engine,
                    G_GNUC_UNUSED NimfServiceIC *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

void
nimf_rime_focus_out (NimfEngine    *engine,
                     NimfServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimf_candidatable_hide (NIMF_RIME (engine)->candidatable);
  nimf_rime_reset (engine, target);
}

static void
nimf_rime_update_candidate (NimfEngine    *engine,
                            NimfServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfRime *rime = NIMF_RIME (engine);
  int i;

  RIME_STRUCT (RimeContext, context);

  if (!RimeGetContext (rime->session_id, &context))
  {
    rime->current_page = 0;
    rime->n_pages = 0;
    nimf_candidatable_hide (rime->candidatable);
    RimeFreeContext (&context);
    return;
  }

  /* Update page values even when no candidates to maintain state */
  if (context.menu.num_candidates == 0)
  {
    rime->current_page = 0;
    rime->n_pages = 0;
    nimf_candidatable_clear (rime->candidatable, target);
    RimeFreeContext (&context);
    return;
  }

  rime->current_page = context.menu.page_no + 1;
  rime->n_pages = context.menu.page_no + 1;

  if (!context.menu.is_last_page)
    rime->n_pages++;

  nimf_candidatable_clear (rime->candidatable, target);

  g_debug ("RIME: Adding %d candidates to candidatable", context.menu.num_candidates);
  
  for (i = 0; i < context.menu.num_candidates; i++)
  {
    const gchar *candidate_text = context.menu.candidates[i].text;
    const gchar *candidate_comment = context.menu.candidates[i].comment;
    
    g_debug ("RIME: Candidate %d: text='%s', comment='%s'", 
             i, candidate_text ? candidate_text : "NULL",
             candidate_comment ? candidate_comment : "NULL");
    
    nimf_candidatable_append (rime->candidatable,
                              candidate_text,
                              candidate_comment);
  }
  
  /* Set selection after all candidates are added */
  if (context.menu.num_candidates > 0)
  {
    g_debug ("RIME: Setting highlighted candidate index: %d", context.menu.highlighted_candidate_index);
    nimf_candidatable_select_item_by_index_in_page (rime->candidatable,
                                                    context.menu.highlighted_candidate_index);
  }

  gint page_size = context.menu.page_size > 0 ? context.menu.page_size : 5;
  nimf_candidatable_set_page_values (rime->candidatable, target,
                                     context.menu.page_no + 1, rime->n_pages,
                                     page_size);
  
  /* Always ensure candidatable is visible after adding candidates */
  if (!nimf_candidatable_is_visible (rime->candidatable))
  {
    g_debug ("RIME: Showing candidatable with %d candidates", context.menu.num_candidates);
    nimf_rime_show_candidatable (rime, target);
  }
  
  RimeFreeContext (&context);
}

static void nimf_rime_update_preedit2 (NimfEngine    *engine,
                                       NimfServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfRime *rime = NIMF_RIME (engine);

  RIME_STRUCT (RimeContext, context);

  if (!RimeGetContext (rime->session_id, &context) ||
      context.composition.length == 0)
  {
    nimf_rime_update_preedit (engine, target, "", 0);
    RimeFreeContext (&context);
    return;
  }

  if (context.commit_text_preview)
    nimf_rime_update_preedit (engine, target, context.commit_text_preview,
                              g_utf8_strlen (context.commit_text_preview, -1));
  else
    nimf_rime_update_preedit (engine, target, "", 0);

  /* Set auxiliary text and ensure candidatable is visible in Wayland */
  if (context.composition.preedit && context.composition.length > 0)
  {
    gint cursor_pos = nimf_rime_cursor_byte_to_char (context.composition.preedit,
                                                     context.composition.cursor_pos);
    g_debug ("RIME: Setting auxiliary text: '%s' (cursor_pos=%d)",
             context.composition.preedit, cursor_pos);
    nimf_candidatable_set_auxiliary_text (rime->candidatable,
                                          context.composition.preedit,
                                          cursor_pos);
    
    /* Show candidatable if not visible and we have candidates or composition */
    if (!nimf_candidatable_is_visible (rime->candidatable))
    {
      g_debug ("RIME: Showing candidatable for composition: %s", context.composition.preedit);
      nimf_rime_show_candidatable (rime, target);
    }
  }
  RimeFreeContext (&context);
}

static void nimf_rime_update (NimfEngine    *engine,
                              NimfServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfRime *rime = NIMF_RIME (engine);

  /* commit text */
  RIME_STRUCT (RimeCommit, commit);

  if (RimeGetCommit (rime->session_id, &commit))
  {
    if (commit.text)
    {
      g_debug ("RIME: Committing text: %s", commit.text);
      nimf_engine_emit_commit (engine, target, commit.text);
    }
    RimeFreeCommit (&commit);
  }

  RIME_STRUCT (RimeContext, context);

  if (!RimeGetContext (rime->session_id, &context))
  {
    g_debug ("RIME: Failed to get context");
    rime->current_page = 0;
    rime->n_pages = 0;
    nimf_rime_update_preedit (engine, target, "", 0);
    nimf_candidatable_clear (rime->candidatable, target);
    nimf_candidatable_hide (rime->candidatable);
    RimeFreeContext (&context);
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
    nimf_rime_update_preedit (engine, target, "", 0);
    nimf_candidatable_clear (rime->candidatable, target);
    nimf_candidatable_hide (rime->candidatable);
    RimeFreeContext (&context);
    return;
  }

  /* Update preedit first */
  nimf_rime_update_preedit2 (engine, target);

  /* Then handle candidates */
  if (context.menu.num_candidates > 0)
  {
    /* Update candidates first */
    nimf_rime_update_candidate (engine, target);
    
    /* Show candidate window if not visible */
    if (!nimf_candidatable_is_visible (rime->candidatable))
    {
      g_debug ("RIME: Showing candidatable with %d candidates", context.menu.num_candidates);
      nimf_rime_show_candidatable (rime, target);
    }
  }
  else if (context.composition.length > 0)
  {
    /* Keep candidatable visible even without candidates if composing */
    g_debug ("RIME: Composition exists but no candidates, keeping candidatable");
    nimf_candidatable_clear (rime->candidatable, target);
    
    /* Show empty candidatable with auxiliary text for composition */
    if (!nimf_candidatable_is_visible (rime->candidatable))
    {
      g_debug ("RIME: Showing empty candidatable for composition");
      nimf_rime_show_candidatable (rime, target);
    }
  }
  else
  {
    /* Hide only when no composition and no candidates */
    g_debug ("RIME: No composition and no candidates");
    nimf_candidatable_clear (rime->candidatable, target);
    
    /* Hide candidatable when no content */
    g_debug ("RIME: Hiding candidatable (no content)");
    nimf_candidatable_hide (rime->candidatable);
  }

  RimeFreeContext (&context);
}

static void
on_candidate_clicked (NimfEngine    *engine,
                      NimfServiceIC *target,
                      G_GNUC_UNUSED gchar         *text,
                      gint           index)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfRime *nimf_rime = NIMF_RIME (engine);
  ensure_rime_api();

  if (RIME_API_AVAILABLE (g_rime_api, select_candidate_on_current_page) ||
      RIME_API_AVAILABLE (g_rime_api, select_candidate))
  {
    RIME_STRUCT(RimeContext, context);
    gint page_size;

    if (!RimeGetContext (nimf_rime->session_id, &context) ||
        context.composition.length == 0 ||
        index < 0 || index >= context.menu.num_candidates)
    {
      RimeFreeContext (&context);
      return;
    }

    page_size = context.menu.page_size > 0 ? context.menu.page_size : 5;
    if (RIME_API_AVAILABLE (g_rime_api, select_candidate_on_current_page))
      g_rime_api->select_candidate_on_current_page (nimf_rime->session_id,
                                                    (size_t) index);
    else
      g_rime_api->select_candidate (nimf_rime->session_id,
                                    (size_t) (context.menu.page_no * page_size + index));
    RimeFreeContext (&context);
    nimf_rime_update (engine, target);
  }
}

static gboolean
nimf_rime_page_up (NimfEngine *engine, NimfServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfRime *rime = NIMF_RIME (engine);
  gboolean handled;

  if (!rime->session_id)
    return FALSE;

  handled = RimeProcessKey (rime->session_id, NIMF_KEY_Page_Up, 0);
  nimf_rime_update_candidate (engine, target);

  return handled;
}

static gboolean
nimf_rime_page_down (NimfEngine *engine, NimfServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfRime *rime = NIMF_RIME (engine);
  gboolean handled;

  if (!rime->session_id)
    return FALSE;

  handled = RimeProcessKey (rime->session_id, NIMF_KEY_Page_Down, 0);
  nimf_rime_update_candidate (engine, target);

  return handled;
}

static void
on_candidate_scrolled (NimfEngine    *engine,
                       NimfServiceIC *target,
                       gdouble        value)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfRime *rime = NIMF_RIME (engine);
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
      moved = nimf_rime_page_down (engine, target);
    else if (d < 0)
      moved = nimf_rime_page_up (engine, target);
    else
      break;

    if (!moved || rime->n_pages == 0)
      break;

    if (ABS (target_page - rime->current_page) >= ABS (d))
      break;
  }

  nimf_rime_update_preedit2 (engine, target);
}

gboolean
nimf_rime_filter_event (NimfEngine    *engine,
                        NimfServiceIC *target,
                        NimfEvent     *event)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfRime *rime = NIMF_RIME (engine);

  gboolean retval = FALSE;

  if (event->key.type == NIMF_EVENT_KEY_RELEASE)
    return FALSE;

  if (!rime->session_id) {
    g_warning ("Invalid Rime session ID");
    return FALSE;
  }

  g_debug ("RIME: Processing key - keyval=%d (%c), state=%d, session_id=%lu",
           event->key.keyval, (char) event->key.keyval, event->key.state,
           (gulong) rime->session_id);
  
  /* Check if candidatable is visible for special key handling */
  gboolean candidatable_visible = nimf_candidatable_is_visible (rime->candidatable);
  
  /* Handle Escape directly; Up/Down/Return go to Rime so highlight and commit
   * behavior stay synchronized with the active schema. */
  if (candidatable_visible && event->key.keyval == NIMF_KEY_Escape)
  {
    g_debug ("RIME: Escape key pressed");
    nimf_rime_reset (engine, target);
    return TRUE;
  }
  
  /* Process key through Rime */
  retval = RimeProcessKey (rime->session_id, event->key.keyval,
                           event->key.state & NIMF_MODIFIER_MASK);
  
  g_debug ("RIME: RimeProcessKey returned %d", retval);
  
  /* Update state after key processing */
  nimf_rime_update (engine, target);
  
  /* On Wayland, only keep non-shortcut keys consumed while actively composing. */
  const gchar *session_type = g_getenv ("XDG_SESSION_TYPE");
  if (!retval && session_type && g_strcmp0 (session_type, "wayland") == 0)
  {
    guint32 shortcut_mods = NIMF_CONTROL_MASK | NIMF_MOD1_MASK |
                            NIMF_MOD4_MASK | NIMF_SUPER_MASK |
                            NIMF_HYPER_MASK | NIMF_META_MASK;

    if (!(event->key.state & shortcut_mods))
    {
      RIME_STRUCT (RimeContext, context);
      gboolean has_composition = FALSE;
      gboolean has_candidates = FALSE;

      if (RimeGetContext (rime->session_id, &context))
      {
        has_composition = (context.composition.length > 0);
        has_candidates = (context.menu.num_candidates > 0);
        g_debug ("RIME: Post-update state - composition.length=%d, candidates=%d, commit_preview=%s",
                 context.composition.length, context.menu.num_candidates,
                 context.commit_text_preview ? context.commit_text_preview : "NULL");
        RimeFreeContext (&context);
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
                           NimfRime  *rime)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (!rime->session_id)
    return;

  Bool is_simplified  = RimeGetOption (rime->session_id, "simplification");
  rime->is_simplified = g_settings_get_boolean (settings, key);

  if (!rime->is_simplified != !is_simplified)
    RimeSetOption (rime->session_id, "simplification", rime->is_simplified);

  nimf_engine_status_changed (NIMF_ENGINE (rime));
}

static gboolean
apply_option_notification (gpointer data)
{
  NimfRimeOptionNotification *note = data;
  NimfRime *rime = g_weak_ref_get (&note->handle->ref);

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
    nimf_engine_status_changed (NIMF_ENGINE (rime));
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
     * a strong ref to NimfRime (finalizing here would self-join). */
    g_mutex_lock (&nimf_rime_instances_lock);
    if (nimf_rime_instances != NULL)
    {
      live = g_ptr_array_new_with_free_func (nimf_rime_handle_unref);
      for (i = 0; i < nimf_rime_instances->len; i++)
      {
        NimfRimeHandle *handle = g_ptr_array_index (nimf_rime_instances, i);
        g_ptr_array_add (live, nimf_rime_handle_ref (handle));
      }
    }
    g_mutex_unlock (&nimf_rime_instances_lock);

    if (live != NULL)
    {
      for (i = 0; i < live->len; i++)
      {
        NimfRimeHandle *handle = g_ptr_array_index (live, i);
        NimfRimeOptionNotification *note = g_new0 (NimfRimeOptionNotification, 1);

        note->handle = nimf_rime_handle_ref (handle);
        note->session_id = session_id;
        note->is_simplified = is_simplified;
        /* Always queue asynchronously: g_main_context_invoke_full() can run
         * synchronously on the main thread while librime holds Service::Notify's
         * non-recursive mutex, causing a self-deadlock on RimeSetOption(). */
        {
          GSource *source = g_idle_source_new ();
          g_source_set_priority (source, G_PRIORITY_DEFAULT);
          g_source_set_callback (source, apply_option_notification, note,
                                 nimf_rime_option_notification_free);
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
                 "See /tmp/nimf-rime.WARNING for details.");
  }
}

static void
nimf_rime_init (NimfRime *rime)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  rime->settings  = g_settings_new ("org.nimf.engines.nimf-rime");
  rime->is_simplified =
    g_settings_get_boolean (rime->settings, "simplification");
  rime->id        = g_strdup ("nimf-rime");
  rime->preedit   = g_string_new ("");
  rime->preedit_attrs  = g_malloc0_n (2, sizeof (NimfPreeditAttr *));
  rime->preedit_attrs[0] = nimf_preedit_attr_new (NIMF_PREEDIT_ATTR_UNDERLINE, 0, 0);
  rime->preedit_attrs[1] = NULL;

  rime->handle = nimf_rime_handle_new (rime);
  g_mutex_lock (&nimf_rime_instances_lock);
  if (nimf_rime_instances == NULL)
    nimf_rime_instances = g_ptr_array_new_with_free_func (nimf_rime_handle_unref);
  g_ptr_array_add (nimf_rime_instances, nimf_rime_handle_ref (rime->handle));
  g_mutex_unlock (&nimf_rime_instances_lock);

  if (nimf_rime_ref_count == 0)
  {
    gchar *user_data_dir;
    static gboolean logging = FALSE;

    if (logging == FALSE)
    {
      RimeSetupLogging ("nimf-rime");
      logging = TRUE;
    }

    user_data_dir = g_build_filename (g_get_user_config_dir (),
                                      "nimf", "rime", NULL);

    if (!g_file_test (user_data_dir, G_FILE_TEST_IS_DIR))
      g_mkdir_with_parents (user_data_dir, 0700);

    RimeSetNotificationHandler (on_notification, NULL);
    RIME_STRUCT (RimeTraits, traits);
    traits.shared_data_dir        = "/usr/share/rime-data";
    traits.user_data_dir          = user_data_dir;
    traits.distribution_name      = _("Rime");
    traits.distribution_code_name = "nimf-rime";
    traits.distribution_version   = RimeGetVersion();
    traits.app_name               = "nimf-rime";

    RimeInitialize (&traits);
    RimeStartMaintenance (False);

    g_free (user_data_dir);
  }

  nimf_rime_ref_count++;

  rime->session_id = RimeCreateSession();
  g_message ("RIME: Created session with ID=%lu", (gulong) rime->session_id);
  
  if (rime->session_id) {
    RimeSetOption (rime->session_id, "simplification", rime->is_simplified);
  } else {
    g_warning ("Failed to create Rime session");
  }

  g_signal_connect_data (rime->settings, "changed::simplification",
          G_CALLBACK (on_changed_simplification), rime, NULL, G_CONNECT_AFTER);
}

static void
nimf_rime_finalize (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfRime *rime = NIMF_RIME (object);

  NimfRimeHandle *handle = NULL;

  g_mutex_lock (&nimf_rime_instances_lock);
  if (rime->handle != NULL)
  {
    handle = rime->handle;
    rime->handle = NULL;
    g_weak_ref_set (&handle->ref, NULL);
    if (nimf_rime_instances != NULL)
    {
      g_ptr_array_remove (nimf_rime_instances, handle);
      if (nimf_rime_instances->len == 0)
        g_clear_pointer (&nimf_rime_instances, g_ptr_array_unref);
    }
  }
  g_mutex_unlock (&nimf_rime_instances_lock);

  g_clear_pointer (&handle, nimf_rime_handle_unref);

  g_signal_handlers_disconnect_by_data (rime->settings, rime);

  g_string_free (rime->preedit, TRUE);
  nimf_preedit_attr_freev (rime->preedit_attrs);
  g_free (rime->id);

  if (rime->session_id)
  {
    RimeDestroySession (rime->session_id);
    rime->session_id = 0;
  }

  if (--nimf_rime_ref_count == 0)
  {
    RimeSetNotificationHandler (NULL, NULL);
    if (RIME_API_AVAILABLE (g_rime_api, join_maintenance_thread))
      g_rime_api->join_maintenance_thread ();
    RimeFinalize ();
  }

  g_object_unref (rime->settings);

  G_OBJECT_CLASS (nimf_rime_parent_class)->finalize (object);
}

const gchar *
nimf_rime_get_id (NimfEngine *engine)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (NIMF_IS_ENGINE (engine), NULL);

  return NIMF_RIME (engine)->id;
}

const gchar *
nimf_rime_get_icon_name (NimfEngine *engine)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (NIMF_IS_ENGINE (engine), NULL);

  NimfRime *rime = NIMF_RIME (engine);

  if (rime->session_id && RimeGetOption (rime->session_id, "simplification"))
    return "nimf-rime-simplified";
  else
    return "nimf-rime-traditional";
}

static void
nimf_rime_constructed (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfRime *rime = NIMF_RIME (object);

  rime->candidatable = nimf_engine_get_candidatable (NIMF_ENGINE (rime));
  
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
nimf_rime_class_init (NimfRimeClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GObjectClass *object_class = G_OBJECT_CLASS (class);
  NimfEngineClass *engine_class = NIMF_ENGINE_CLASS (class);

  engine_class->filter_event       = nimf_rime_filter_event;
  engine_class->reset              = nimf_rime_reset;
  engine_class->focus_in           = nimf_rime_focus_in;
  engine_class->focus_out          = nimf_rime_focus_out;

  engine_class->candidate_page_up   = nimf_rime_page_up;
  engine_class->candidate_page_down = nimf_rime_page_down;
  engine_class->candidate_clicked   = on_candidate_clicked;
  engine_class->candidate_scrolled  = on_candidate_scrolled;

  engine_class->get_id             = nimf_rime_get_id;
  engine_class->get_icon_name      = nimf_rime_get_icon_name;

  object_class->constructed = nimf_rime_constructed;
  object_class->finalize    = nimf_rime_finalize;
}

static void
nimf_rime_class_finalize (G_GNUC_UNUSED NimfRimeClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

void module_register_type (GTypeModule *type_module)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimf_rime_register_type (type_module);
}

GType module_get_type ()
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return nimf_rime_get_type ();
}
