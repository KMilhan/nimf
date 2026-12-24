/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-mozc.c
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

#include <nimfx.h>
#include <gio/gio.h>
#include <glib/gi18n.h>
#include <string.h>
#include "nimfx-mozc-helper.h"
#include "nimfx-mozc-key.h"
#include "nimfx-mozc-protocol.h"

#define NIMFX_TYPE_MOZC             (nimfx_mozc_get_type ())
#define NIMFX_MOZC(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), NIMFX_TYPE_MOZC, NimfxMozc))
#define NIMFX_MOZC_CLASS(klass)     (G_TYPE_CHECK_CLASS_CAST ((klass), NIMFX_TYPE_MOZC, NimfxMozcClass))
#define NIMFX_IS_MOZC(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), NIMFX_TYPE_MOZC))
#define NIMFX_IS_MOZC_CLASS(klass)  (G_TYPE_CHECK_CLASS_TYPE ((klass), NIMFX_TYPE_MOZC))
#define NIMFX_MOZC_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), NIMFX_TYPE_MOZC, NimfxMozcClass))

#define NIMFX_MOZC_HELPER_PROGRAM   "mozc_emacs_helper"
/* A reply takes 1 to 15 ms, or about 200 ms while mozc_server starts.
 * filter_event blocks the whole server, so the limit stays short. */
#define NIMFX_MOZC_TIMEOUT_MS       3000
#define NIMFX_MOZC_RETRY_DELAY_MS   30000
#define NIMFX_MOZC_DEFAULT_PAGE_SIZE 9
#define NIMFX_MOZC_MAX_SHORTCUTS    9
#define NIMFX_MOZC_ICON             "nimfx-mozc"
#define NIMFX_MOZC_UNAVAILABLE_ICON "dialog-warning"

typedef struct _NimfxMozc      NimfxMozc;
typedef struct _NimfxMozcClass NimfxMozcClass;

struct _NimfxMozc
{
  NimfxEngine parent_instance;

  NimfxCandidatable *candidatable;
  NimfxMozcHelper   *helper;
  GString           *preedit;
  NimfxPreeditAttr **preedit_attrs;
  NimfxPreeditState  preedit_state;
  gint               cursor_pos;
  gint               current_page;
  gint               n_pages;
  gboolean           has_candidates;
  gboolean           is_unavailable;
};

struct _NimfxMozcClass
{
  /*< private >*/
  NimfxEngineClass parent_class;
};

G_DEFINE_DYNAMIC_TYPE (NimfxMozc, nimfx_mozc, NIMFX_TYPE_ENGINE);

static void
nimfx_mozc_set_preedit (NimfxEngine       *engine,
                        NimfxServiceIC    *target,
                        const gchar       *text,
                        NimfxPreeditAttr **attrs,
                        gint               cursor_pos)
{
  NimfxMozc *mozc       = NIMFX_MOZC (engine);
  gboolean   had_text   = mozc->preedit->len > 0;

  g_string_assign (mozc->preedit, text);
  nimfx_preedit_attr_freev (mozc->preedit_attrs);
  mozc->preedit_attrs = attrs;
  mozc->cursor_pos    = cursor_pos;

  if (mozc->preedit_state == NIMFX_PREEDIT_STATE_END && mozc->preedit->len > 0)
  {
    mozc->preedit_state = NIMFX_PREEDIT_STATE_START;
    nimfx_engine_emit_preedit_start (engine, target);
  }

  if (had_text || mozc->preedit->len > 0)
    nimfx_engine_emit_preedit_changed (engine, target, mozc->preedit->str,
                                       mozc->preedit_attrs, cursor_pos);

  if (mozc->preedit_state == NIMFX_PREEDIT_STATE_START && mozc->preedit->len == 0)
  {
    mozc->preedit_state = NIMFX_PREEDIT_STATE_END;
    nimfx_engine_emit_preedit_end (engine, target);
  }
}

static NimfxPreeditAttr **
nimfx_mozc_attrs_new_empty (void)
{
  return g_new0 (NimfxPreeditAttr *, 1);
}

static void
nimfx_mozc_apply_preedit (NimfxEngine         *engine,
                          NimfxServiceIC      *target,
                          const NimfxMozcSexp *output)
{
  const NimfxMozcSexp *preedit  = nimfx_mozc_sexp_lookup (output, "preedit");
  const NimfxMozcSexp *segments = nimfx_mozc_sexp_lookup (preedit, "segment");
  GString   *text  = g_string_new (NULL);
  GPtrArray *attrs = g_ptr_array_new ();
  guint      offset = 0;
  guint      i;

  /* Item 0 of an alist entry is its key. */
  for (i = 1; i < nimfx_mozc_sexp_length (segments); i++)
  {
    const NimfxMozcSexp *segment = nimfx_mozc_sexp_item (segments, i);
    const gchar *value      = nimfx_mozc_sexp_get_text (segment, "value");
    const gchar *annotation = nimfx_mozc_sexp_get_text (segment, "annotation");
    guint        length;

    if (value == NULL)
      continue;

    length = g_utf8_strlen (value, -1);
    g_string_append (text, value);
    g_ptr_array_add (attrs, nimfx_preedit_attr_new
                     (g_strcmp0 (annotation, "highlight") == 0 ?
                        NIMFX_PREEDIT_ATTR_HIGHLIGHT : NIMFX_PREEDIT_ATTR_UNDERLINE,
                      offset, offset + length));
    offset += length;
  }

  g_ptr_array_add (attrs, NULL);
  nimfx_mozc_set_preedit (engine, target, text->str,
                          (NimfxPreeditAttr **) g_ptr_array_free (attrs, FALSE),
                          nimfx_mozc_sexp_get_int (preedit, "cursor", 0));
  g_string_free (text, TRUE);
}

static gboolean
nimfx_mozc_fill_candidates (NimfxMozc           *mozc,
                            NimfxServiceIC      *target,
                            const NimfxMozcSexp *candidates)
{
  const NimfxMozcSexp *list  = nimfx_mozc_sexp_lookup (candidates, "candidate");
  const NimfxMozcSexp *first = nimfx_mozc_sexp_item (list, 1);
  gint  page_size   = nimfx_mozc_sexp_get_int (candidates, "page-size",
                                               NIMFX_MOZC_DEFAULT_PAGE_SIZE);
  gint  size        = nimfx_mozc_sexp_get_int (candidates, "size", 0);
  gint  focused     = nimfx_mozc_sexp_get_int (candidates, "focused-index", 0);
  gint  first_index = nimfx_mozc_sexp_get_int (first, "index", 0);
  guint i;

  if (size <= 0 || nimfx_mozc_sexp_length (list) <= 1)
    return FALSE;

  if (page_size <= 0)
    page_size = NIMFX_MOZC_DEFAULT_PAGE_SIZE;

  for (i = 1; i < nimfx_mozc_sexp_length (list); i++)
  {
    const NimfxMozcSexp *candidate  = nimfx_mozc_sexp_item (list, i);
    const NimfxMozcSexp *annotation = nimfx_mozc_sexp_lookup (candidate, "annotation");

    nimfx_candidatable_append (mozc->candidatable,
                               nimfx_mozc_sexp_get_text (candidate, "value"),
                               nimfx_mozc_sexp_get_text (annotation, "description"));
  }

  if (first_index < 0)
    first_index = 0;

  mozc->n_pages      = (size + page_size - 1) / page_size;
  mozc->current_page = CLAMP (first_index / page_size + 1, 1, mozc->n_pages);

  nimfx_candidatable_select_item_by_index_in_page (mozc->candidatable,
                                                   focused - first_index);
  nimfx_candidatable_set_page_values (mozc->candidatable, target,
                                      mozc->current_page, mozc->n_pages,
                                      page_size);
  return TRUE;
}

/* Suggestions shown while typing have no focused-index and no shortcut keys,
 * so a click could not select them. Only selectable lists reach the window. */
static void
nimfx_mozc_apply_candidates (NimfxMozc           *mozc,
                             NimfxServiceIC      *target,
                             const NimfxMozcSexp *output)
{
  const NimfxMozcSexp *candidates = nimfx_mozc_get_candidate_window (output);
  gboolean use_preedit  = nimfx_service_ic_get_use_preedit (target);
  gboolean needs_window;

  mozc->has_candidates =
    nimfx_mozc_sexp_lookup (candidates, "focused-index") != NULL;

  nimfx_candidatable_clear (mozc->candidatable, target);

  if (mozc->has_candidates)
    mozc->has_candidates = nimfx_mozc_fill_candidates (mozc, target, candidates);

  /* Without preedit support the window entry is the only composition view. */
  needs_window = mozc->has_candidates || (!use_preedit && mozc->preedit->len > 0);

  if (!use_preedit)
    nimfx_candidatable_set_auxiliary_text (mozc->candidatable, mozc->preedit->str,
                                           mozc->cursor_pos);

  if (!needs_window)
    nimfx_candidatable_hide (mozc->candidatable);
  else if (!nimfx_candidatable_is_visible (mozc->candidatable))
    nimfx_candidatable_show (mozc->candidatable, target, !use_preedit);
}

static void
nimfx_mozc_apply_output (NimfxEngine         *engine,
                         NimfxServiceIC      *target,
                         const NimfxMozcSexp *output)
{
  const NimfxMozcSexp *result = nimfx_mozc_sexp_lookup (output, "result");
  g_autofree gchar    *commit = g_strdup (nimfx_mozc_sexp_get_text (result, "value"));

  /* Update preedit and candidates before emit_commit so a re-entrant reset()
   * sees the cleared state and does not send a spurious "enter". */
  nimfx_mozc_apply_preedit (engine, target, output);
  nimfx_mozc_apply_candidates (NIMFX_MOZC (engine), target, output);

  if (commit)
    nimfx_engine_emit_commit (engine, target, commit);
}

/* The helper lost its state. Keep what the user sees instead of erasing it. */
static void
nimfx_mozc_drop_composition (NimfxEngine *engine, NimfxServiceIC *target)
{
  NimfxMozc *mozc = NIMFX_MOZC (engine);

  if (mozc->preedit->len > 0)
  {
    gchar *text = g_strdup (mozc->preedit->str);

    nimfx_mozc_set_preedit (engine, target, "", nimfx_mozc_attrs_new_empty (), 0);
    nimfx_engine_emit_commit (engine, target, text);
    g_free (text);
  }

  mozc->has_candidates = FALSE;
  nimfx_candidatable_hide (mozc->candidatable);
}

static void
on_notification_bus (G_GNUC_UNUSED GObject *source,
                     GAsyncResult *result,
                     gpointer      user_data)
{
  g_autoptr(GVariant)        parameters = user_data;
  g_autoptr(GError)          error      = NULL;
  g_autoptr(GDBusConnection) bus        = g_bus_get_finish (result, &error);

  if (bus == NULL)
  {
    g_debug ("nimfx-mozc: no session bus for the notification: %s", error->message);
    return;
  }

  g_dbus_connection_call (bus, "org.freedesktop.Notifications",
                          "/org/freedesktop/Notifications",
                          "org.freedesktop.Notifications", "Notify",
                          parameters, NULL, G_DBUS_CALL_FLAGS_NONE, -1,
                          NULL, NULL, NULL);
}

/* Keys go to the application as plain text while mozc is off. Without this
 * message the user sees Latin letters with no explanation. */
static void
nimfx_mozc_notify_unavailable (const GError *error)
{
  g_autofree gchar *body = NULL;
  GVariant         *parameters;

  if (g_error_matches (error, NIMFX_MOZC_HELPER_ERROR,
                       NIMFX_MOZC_HELPER_ERROR_NOT_FOUND))
    body = g_strdup_printf (_("%s is not installed, so keys are entered as plain "
                              "text. Install the emacs-mozc-bin, mozc or "
                              "emacs-mozc package of your distribution."),
                            NIMFX_MOZC_HELPER_PROGRAM);
  else
    body = g_strdup_printf (_("Mozc stopped responding, so keys are entered as "
                              "plain text. Nimfx tries again after %d seconds."),
                            NIMFX_MOZC_RETRY_DELAY_MS / 1000);

  /* The bus call is asynchronous, so a missing notification daemon cannot
   * block key handling. */
  parameters = g_variant_ref_sink (
    g_variant_new ("(susssasa{sv}i)", "Nimfx", 0, NIMFX_MOZC_ICON,
                   _("Mozc is unavailable"), body, NULL, NULL, -1));
  g_bus_get (G_BUS_TYPE_SESSION, NULL, on_notification_bus, parameters);
}

/* NOT_FOUND and FAILED leave Japanese input off until a retry. LOST restarts
 * on the next key, so it does not change the state. */
static void
nimfx_mozc_update_availability (NimfxEngine *engine, const GError *error)
{
  NimfxMozc *mozc = NIMFX_MOZC (engine);

  if (g_error_matches (error, NIMFX_MOZC_HELPER_ERROR, NIMFX_MOZC_HELPER_ERROR_LOST) ||
      mozc->is_unavailable == (error != NULL))
    return;

  mozc->is_unavailable = error != NULL;
  nimfx_engine_status_changed (engine);

  if (error != NULL)
    nimfx_mozc_notify_unavailable (error);
}

/* Returns TRUE when mozc consumed the key. */
static gboolean
nimfx_mozc_send_key (NimfxEngine    *engine,
                     NimfxServiceIC *target,
                     const gchar    *tokens)
{
  g_autoptr(NimfxMozcSexp) reply = NULL;
  g_autoptr(GError)        error = NULL;
  const NimfxMozcSexp *output;
  gboolean             consumed;

  reply = nimfx_mozc_helper_send_key (NIMFX_MOZC (engine)->helper, tokens, &error);
  nimfx_mozc_update_availability (engine, error);

  if (reply == NULL)
  {
    nimfx_mozc_drop_composition (engine, target);
    return FALSE;
  }

  output   = nimfx_mozc_sexp_lookup (reply, "output");
  consumed = g_strcmp0 (nimfx_mozc_sexp_get_text (output, "consumed"), "t") == 0;
  nimfx_mozc_apply_output (engine, target, output);

  return consumed;
}

static gboolean
nimfx_mozc_filter_event (NimfxEngine    *engine,
                         NimfxServiceIC *target,
                         NimfxEvent     *event)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  gchar   *tokens;
  gboolean consumed;

  if (event->key.type == NIMFX_EVENT_KEY_RELEASE)
    return FALSE;

  tokens = nimfx_mozc_key_to_tokens (event->key.keyval, event->key.state);

  if (tokens == NULL)
    return FALSE;

  consumed = nimfx_mozc_send_key (engine, target, tokens);
  g_free (tokens);

  return consumed;
}

/* The helper has no reset command, so Enter commits the composition. */
static void
nimfx_mozc_reset (NimfxEngine *engine, NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxMozc *mozc = NIMFX_MOZC (engine);

  if (mozc->preedit->len > 0)
    nimfx_mozc_send_key (engine, target, "enter");

  mozc->has_candidates = FALSE;
  nimfx_candidatable_hide (mozc->candidatable);
}

static void
nimfx_mozc_focus_in (G_GNUC_UNUSED NimfxEngine *engine, G_GNUC_UNUSED NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

static void
nimfx_mozc_focus_out (NimfxEngine *engine, NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimfx_mozc_reset (engine, target);
}

static gboolean
nimfx_mozc_page_up (NimfxEngine *engine, NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return nimfx_mozc_send_key (engine, target, "pageup");
}

static gboolean
nimfx_mozc_page_down (NimfxEngine *engine, NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return nimfx_mozc_send_key (engine, target, "pagedown");
}

/* The helper has no select command. A digit selects within the current page. */
static void
on_candidate_clicked (NimfxEngine    *engine,
                      NimfxServiceIC *target,
                      G_GNUC_UNUSED gchar         *text,
                      gint           index)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  gchar *tokens;

  if (!NIMFX_MOZC (engine)->has_candidates ||
      index < 0 || index >= NIMFX_MOZC_MAX_SHORTCUTS)
    return;

  tokens = g_strdup_printf ("%d", '1' + index);
  nimfx_mozc_send_key (engine, target, tokens);
  g_free (tokens);
}

static void
on_candidate_scrolled (NimfxEngine    *engine,
                       NimfxServiceIC *target,
                       gdouble         value)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxMozc *mozc  = NIMFX_MOZC (engine);
  gint       delta = (gint) value - mozc->current_page;
  gint       i;

  for (i = 0; i < ABS (delta); i++)
    if (!nimfx_mozc_send_key (engine, target, delta > 0 ? "pagedown" : "pageup"))
      break;
}

static const gchar *
nimfx_mozc_get_id (G_GNUC_UNUSED NimfxEngine *engine)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return "nimfx-mozc";
}

static const gchar *
nimfx_mozc_get_icon_name (NimfxEngine *engine)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return NIMFX_MOZC (engine)->is_unavailable ? NIMFX_MOZC_UNAVAILABLE_ICON
                                             : NIMFX_MOZC_ICON;
}

static void
nimfx_mozc_init (NimfxMozc *mozc)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  mozc->helper = nimfx_mozc_helper_new (NIMFX_MOZC_HELPER_PROGRAM,
                                        NIMFX_MOZC_TIMEOUT_MS,
                                        NIMFX_MOZC_RETRY_DELAY_MS);
  mozc->preedit       = g_string_new (NULL);
  mozc->preedit_attrs = nimfx_mozc_attrs_new_empty ();
  mozc->preedit_state = NIMFX_PREEDIT_STATE_END;
  mozc->current_page  = 1;
  mozc->n_pages       = 1;
}

static void
nimfx_mozc_finalize (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxMozc *mozc = NIMFX_MOZC (object);

  nimfx_mozc_helper_free (mozc->helper);
  g_string_free (mozc->preedit, TRUE);
  nimfx_preedit_attr_freev (mozc->preedit_attrs);

  G_OBJECT_CLASS (nimfx_mozc_parent_class)->finalize (object);
}

static void
nimfx_mozc_constructed (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxMozc *mozc = NIMFX_MOZC (object);

  mozc->candidatable = nimfx_engine_get_candidatable (NIMFX_ENGINE (mozc));
}

static void
nimfx_mozc_class_init (NimfxMozcClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GObjectClass     *object_class = G_OBJECT_CLASS (class);
  NimfxEngineClass *engine_class = NIMFX_ENGINE_CLASS (class);

  engine_class->filter_event        = nimfx_mozc_filter_event;
  engine_class->reset               = nimfx_mozc_reset;
  engine_class->focus_in            = nimfx_mozc_focus_in;
  engine_class->focus_out           = nimfx_mozc_focus_out;

  engine_class->candidate_page_up   = nimfx_mozc_page_up;
  engine_class->candidate_page_down = nimfx_mozc_page_down;
  engine_class->candidate_clicked   = on_candidate_clicked;
  engine_class->candidate_scrolled  = on_candidate_scrolled;

  engine_class->get_id              = nimfx_mozc_get_id;
  engine_class->get_icon_name       = nimfx_mozc_get_icon_name;

  object_class->constructed = nimfx_mozc_constructed;
  object_class->finalize    = nimfx_mozc_finalize;
}

static void
nimfx_mozc_class_finalize (G_GNUC_UNUSED NimfxMozcClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

void
module_register_type (GTypeModule *type_module)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimfx_mozc_register_type (type_module);
}

GType
module_get_type ()
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return nimfx_mozc_get_type ();
}
