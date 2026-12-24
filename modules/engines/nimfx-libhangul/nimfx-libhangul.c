/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-libhangul.c
 * This file is part of Nimfx.
 *
 * Copyright (C) 2015-2020 Hodong Kim <cogniti@gmail.com>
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
#include "config.h"
#include <nimfx.h>
#include <hangul.h>
#include <glib/gi18n.h>
#include <math.h>

#define NIMFX_TYPE_LIBHANGUL             (nimfx_libhangul_get_type ())
#define NIMFX_LIBHANGUL(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), NIMFX_TYPE_LIBHANGUL, NimfxLibhangul))
#define NIMFX_LIBHANGUL_CLASS(klass)     (G_TYPE_CHECK_CLASS_CAST ((klass), NIMFX_TYPE_LIBHANGUL, NimfxLibhangulClass))
#define NIMFX_IS_LIBHANGUL(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), NIMFX_TYPE_LIBHANGUL))
#define NIMFX_IS_LIBHANGUL_CLASS(klass)  (G_TYPE_CHECK_CLASS_TYPE ((klass), NIMFX_TYPE_LIBHANGUL))
#define NIMFX_LIBHANGUL_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), NIMFX_TYPE_LIBHANGUL, NimfxLibhangulClass))

typedef struct _NimfxLibhangul      NimfxLibhangul;
typedef struct _NimfxLibhangulClass NimfxLibhangulClass;

struct _NimfxLibhangul
{
  NimfxEngine parent_instance;

  NimfxCandidatable  *candidatable;
  HangulInputContext *context;
  gchar              *preedit_string;
  NimfxPreeditAttr  **preedit_attrs;
  NimfxPreeditState   preedit_state;
  gchar              *id;

  NimfxKey          **hanja_keys;
  GSettings          *settings;
  gboolean            is_double_consonant_rule;
  gboolean            auto_reordering;
  gchar              *method;
  /* workaround: ignore reset called by commit callback in application */
  gboolean            ignore_reset_in_commit_cb;
  gboolean            is_committing;

  HanjaList          *hanja_list;
  gint                current_page;
  gint                n_pages;
};

struct _NimfxLibhangulClass
{
  /*< private >*/
  NimfxEngineClass parent_class;
};

static HanjaTable *nimfx_libhangul_hanja_table  = NULL;
static HanjaTable *nimfx_libhangul_symbol_table = NULL;
static gint        nimfx_libhangul_hanja_table_ref_count = 0;

G_DEFINE_DYNAMIC_TYPE (NimfxLibhangul, nimfx_libhangul, NIMFX_TYPE_ENGINE);

static void
nimfx_libhangul_update_preedit (NimfxEngine    *engine,
                                NimfxServiceIC *target,
                                gchar          *new_preedit)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxLibhangul *hangul = NIMFX_LIBHANGUL (engine);

  /* preedit-start */
  if (hangul->preedit_state == NIMFX_PREEDIT_STATE_END && new_preedit[0] != 0)
  {
    hangul->preedit_state = NIMFX_PREEDIT_STATE_START;
    nimfx_engine_emit_preedit_start (engine, target);
  }
  /* preedit-changed */
  if (hangul->preedit_string[0] != 0 || new_preedit[0] != 0)
  {
    glong n_chars;

    g_free (hangul->preedit_string);
    hangul->preedit_string = new_preedit;
    n_chars = g_utf8_strlen (hangul->preedit_string, -1);
    hangul->preedit_attrs[0]->end_index = n_chars;
    nimfx_engine_emit_preedit_changed (engine, target, hangul->preedit_string,
                                       hangul->preedit_attrs, n_chars);
  }
  else
    g_free (new_preedit);
  /* preedit-end */
  if (hangul->preedit_state == NIMFX_PREEDIT_STATE_START &&
      hangul->preedit_string[0] == 0)
  {
    hangul->preedit_state = NIMFX_PREEDIT_STATE_END;
    nimfx_engine_emit_preedit_end (engine, target);
  }
}

void
nimfx_libhangul_emit_commit (NimfxEngine    *engine,
                             NimfxServiceIC *target,
                             const gchar    *text)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxLibhangul *hangul = NIMFX_LIBHANGUL (engine);
  hangul->is_committing = TRUE;
  nimfx_engine_emit_commit (engine, target, text);
  hangul->is_committing = FALSE;
}

void
nimfx_libhangul_reset (NimfxEngine    *engine,
                       NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_if_fail (NIMFX_IS_ENGINE (engine));

  NimfxLibhangul *hangul = NIMFX_LIBHANGUL (engine);

  /* workaround: ignore reset called by commit callback in application */
  if (G_UNLIKELY (hangul->ignore_reset_in_commit_cb && hangul->is_committing))
    return;

  nimfx_candidatable_hide (hangul->candidatable);

  const ucschar *flush;
  flush = hangul_ic_flush (hangul->context);

  if (flush[0] != 0)
  {
    gchar *text = g_ucs4_to_utf8 (flush, -1, NULL, NULL, NULL);
    if (text)
    {
      nimfx_libhangul_emit_commit (engine, target, text);
      g_free (text);
    }
  }

  nimfx_libhangul_update_preedit (engine, target, g_strdup (""));
}

void
nimfx_libhangul_focus_in (NimfxEngine   *engine,
                          G_GNUC_UNUSED NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_if_fail (NIMFX_IS_ENGINE (engine));
}

void
nimfx_libhangul_focus_out (NimfxEngine    *engine,
                           NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_if_fail (NIMFX_IS_ENGINE (engine));

  nimfx_libhangul_reset (engine, target);
}

static void
on_candidate_clicked (NimfxEngine    *engine,
                      NimfxServiceIC *target,
                      gchar          *text,
                      G_GNUC_UNUSED  gint           index)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxLibhangul *hangul = NIMFX_LIBHANGUL (engine);

  if (text)
  {
    /* commit text inside hangul_ic disappears */
    hangul_ic_reset (hangul->context);

    if (hangul->preedit_string[0] == 0)
      nimfx_engine_emit_delete_surrounding (engine, target, -1, 1);

    nimfx_libhangul_emit_commit (engine, target, text);

    if (hangul->preedit_string[0] != 0)
      nimfx_libhangul_update_preedit (engine, target, g_strdup (""));
  }

  nimfx_candidatable_hide (hangul->candidatable);
}

static gint
nimfx_libhangul_get_current_page (NimfxEngine *engine)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return NIMFX_LIBHANGUL (engine)->current_page;
}

static void
nimfx_libhangul_update_page (NimfxEngine    *engine,
                             NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxLibhangul *hangul = NIMFX_LIBHANGUL (engine);

  if (hangul->hanja_list == NULL)
    return;

  gint i;
  gint list_len = hanja_list_get_size (hangul->hanja_list);
  nimfx_candidatable_clear (hangul->candidatable, target);

  for (i = (hangul->current_page - 1) * 10;
       i < MIN (hangul->current_page * 10, list_len); i++)
  {
    const Hanja *hanja = hanja_list_get_nth (hangul->hanja_list, i);
    const char  *item1 = hanja_get_value    (hanja);
    const char  *item2 = hanja_get_comment  (hanja);
    nimfx_candidatable_append (hangul->candidatable, item1, item2);
  }

  nimfx_candidatable_set_page_values (hangul->candidatable, target,
                                      hangul->current_page, hangul->n_pages, 10);
}

static gboolean
nimfx_libhangul_page_up (NimfxEngine *engine, NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxLibhangul *hangul = NIMFX_LIBHANGUL (engine);

  if (hangul->hanja_list == NULL)
    return FALSE;

  if (hangul->current_page <= 1)
  {
    nimfx_candidatable_select_first_item_in_page (hangul->candidatable);
    return FALSE;
  }

  hangul->current_page--;
  nimfx_libhangul_update_page (engine, target);
  nimfx_candidatable_select_last_item_in_page (hangul->candidatable);

  return TRUE;
}

static gboolean
nimfx_libhangul_page_down (NimfxEngine *engine, NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxLibhangul *hangul = NIMFX_LIBHANGUL (engine);

  if (hangul->hanja_list == NULL)
    return FALSE;

  if (hangul->current_page >= hangul->n_pages)
  {
    nimfx_candidatable_select_last_item_in_page (hangul->candidatable);
    return FALSE;
  }

  hangul->current_page++;
  nimfx_libhangul_update_page (engine, target);
  nimfx_candidatable_select_first_item_in_page (hangul->candidatable);

  return TRUE;
}

static void
nimfx_libhangul_page_home (NimfxEngine *engine, NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxLibhangul *hangul = NIMFX_LIBHANGUL (engine);

  if (hangul->hanja_list == NULL)
    return;

  if (hangul->current_page <= 1)
  {
    nimfx_candidatable_select_first_item_in_page (hangul->candidatable);
    return;
  }

  hangul->current_page = 1;
  nimfx_libhangul_update_page (engine, target);
  nimfx_candidatable_select_first_item_in_page (hangul->candidatable);
}

static void
nimfx_libhangul_page_end (NimfxEngine *engine, NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxLibhangul *hangul = NIMFX_LIBHANGUL (engine);

  if (hangul->hanja_list == NULL)
    return;

  if (hangul->current_page >= hangul->n_pages)
  {
    nimfx_candidatable_select_last_item_in_page (hangul->candidatable);
    return;
  }

  hangul->current_page = hangul->n_pages;
  nimfx_libhangul_update_page (engine, target);
  nimfx_candidatable_select_last_item_in_page (hangul->candidatable);
}

static void
on_candidate_scrolled (NimfxEngine    *engine,
                       NimfxServiceIC *target,
                       gdouble         value)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxLibhangul *hangul = NIMFX_LIBHANGUL (engine);
  gint target_page;

  if (hangul->hanja_list == NULL || hangul->n_pages <= 1 || isnan (value))
    return;

  if (value <= 1.0)
    target_page = 1;
  else if (value >= (gdouble) hangul->n_pages)
    target_page = hangul->n_pages;
  else
    target_page = (gint) value;

  if (target_page == nimfx_libhangul_get_current_page (engine))
    return;

  while (hangul->hanja_list != NULL && hangul->n_pages > 1)
  {
    gint current_page = nimfx_libhangul_get_current_page (engine);
    gint d = target_page - current_page;
    gboolean moved;

    if (d > 0)
      moved = nimfx_libhangul_page_down (engine, target);
    else if (d < 0)
      moved = nimfx_libhangul_page_up (engine, target);
    else
      break;

    if (!moved)
      break;

    if (ABS (target_page - nimfx_libhangul_get_current_page (engine)) >= ABS (d))
      break;
  }
}

static gboolean
nimfx_libhangul_filter_leading_consonant (NimfxEngine    *engine,
                                          NimfxServiceIC *target,
                                          guint           keyval)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxLibhangul *hangul = NIMFX_LIBHANGUL (engine);

  const ucschar *ucs_preedit;
  ucs_preedit = hangul_ic_get_preedit_string (hangul->context);

  /* check ㄱ ㄷ ㅂ ㅅ ㅈ */
  if ((keyval == 'r' && ucs_preedit[0] == 0x3131 && ucs_preedit[1] == 0) ||
      (keyval == 'e' && ucs_preedit[0] == 0x3137 && ucs_preedit[1] == 0) ||
      (keyval == 'q' && ucs_preedit[0] == 0x3142 && ucs_preedit[1] == 0) ||
      (keyval == 't' && ucs_preedit[0] == 0x3145 && ucs_preedit[1] == 0) ||
      (keyval == 'w' && ucs_preedit[0] == 0x3148 && ucs_preedit[1] == 0))
  {
    gchar *preedit = g_ucs4_to_utf8 (ucs_preedit, -1, NULL, NULL, NULL);
    gchar *new_preedit;

    if (!preedit)
      return FALSE;

    /* Reset before emitting commit so a re-entrant reset() cannot flush
     * the same consonant a second time. */
    hangul_ic_reset (hangul->context);
    nimfx_libhangul_emit_commit (engine, target, preedit);
    g_free (preedit);

    hangul_ic_process (hangul->context, keyval);
    ucs_preedit = hangul_ic_get_preedit_string (hangul->context);
    new_preedit = g_ucs4_to_utf8 (ucs_preedit, -1, NULL, NULL, NULL);
    nimfx_libhangul_update_preedit (engine, target,
                                    new_preedit ? new_preedit : g_strdup (""));
    return TRUE;
  }

  return FALSE;
}

gboolean
nimfx_libhangul_filter_event (NimfxEngine    *engine,
                              NimfxServiceIC *target,
                              NimfxEvent     *event)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  guint    keyval;
  gboolean retval = FALSE;

  NimfxLibhangul *hangul = NIMFX_LIBHANGUL (engine);

  if (event->key.type   == NIMFX_EVENT_KEY_RELEASE ||
      event->key.keyval == NIMFX_KEY_Shift_L       ||
      event->key.keyval == NIMFX_KEY_Shift_R)
    return FALSE;

  if (event->key.state & (NIMFX_CONTROL_MASK | NIMFX_MOD1_MASK))
  {
    nimfx_libhangul_reset (engine, target);
    return FALSE;
  }

  if (G_UNLIKELY (nimfx_event_matches (event,
                  (const NimfxKey **) hangul->hanja_keys)))
  {
    if (nimfx_candidatable_is_visible (hangul->candidatable) == FALSE)
    {
      gchar item[7] = { 0 }; /* g_utf8_strncpy () needs up to 6 bytes plus NUL */
      const char *key = hangul->preedit_string;
      gboolean use_preedit;

      if (hangul->preedit_string[0] == 0)
      {
        gchar *text = NULL;
        gint   cursor_pos = 0;

        nimfx_engine_get_surrounding (engine, target, &text, &cursor_pos);

        if (text && cursor_pos > 0 && g_utf8_validate (text, -1, NULL))
        {
          glong text_len = g_utf8_strlen (text, -1);

          if (cursor_pos <= text_len)
          {
            gchar *p = g_utf8_offset_to_pointer (text, cursor_pos - 1);
            g_utf8_strncpy (item, p, 1);

            if (g_utf8_validate (item, -1, NULL))
              key = item;
          }
        }

        g_free (text);
      }

      hanja_list_delete (hangul->hanja_list);
      nimfx_candidatable_clear (hangul->candidatable, target);
      hangul->hanja_list = hanja_table_match_exact (nimfx_libhangul_hanja_table, key);

      if (hangul->hanja_list == NULL)
        hangul->hanja_list = hanja_table_match_exact (nimfx_libhangul_symbol_table, key);

      if (hangul->hanja_list == NULL)
	      return FALSE;

      hangul->n_pages = (hanja_list_get_size (hangul->hanja_list) + 9) / 10;
      hangul->current_page = 1;
      nimfx_libhangul_update_page (engine, target);
      use_preedit = nimfx_service_ic_get_use_preedit (target);

      if (!use_preedit)
        nimfx_candidatable_set_auxiliary_text (hangul->candidatable,
                                               key, g_utf8_strlen (key, -1));

      nimfx_candidatable_show (hangul->candidatable, target, !use_preedit);
      nimfx_candidatable_select_first_item_in_page (hangul->candidatable);
    }
    else
    {
      nimfx_candidatable_hide (hangul->candidatable);
      nimfx_candidatable_clear (hangul->candidatable, target);
      hanja_list_delete (hangul->hanja_list);
      hangul->hanja_list = NULL;
      hangul->current_page = 0;
      hangul->n_pages = 0;
    }

    return TRUE;
  }

  if (nimfx_candidatable_is_visible (hangul->candidatable))
  {
    switch (event->key.keyval)
    {
      case NIMFX_KEY_Return:
      case NIMFX_KEY_KP_Enter:
        {
          gchar *text;

          text = nimfx_candidatable_get_selected_text (hangul->candidatable);
          on_candidate_clicked (engine, target, text, -1);

          g_free (text);
        }
        break;
      case NIMFX_KEY_Up:
      case NIMFX_KEY_KP_Up:
        nimfx_candidatable_select_previous_item (hangul->candidatable);
        break;
      case NIMFX_KEY_Down:
      case NIMFX_KEY_KP_Down:
        nimfx_candidatable_select_next_item (hangul->candidatable);
        break;
      case NIMFX_KEY_Page_Up:
      case NIMFX_KEY_KP_Page_Up:
        nimfx_libhangul_page_up (engine, target);
        break;
      case NIMFX_KEY_Page_Down:
      case NIMFX_KEY_KP_Page_Down:
        nimfx_libhangul_page_down (engine, target);
        break;
      case NIMFX_KEY_Home:
        nimfx_libhangul_page_home (engine, target);
        break;
      case NIMFX_KEY_End:
        nimfx_libhangul_page_end (engine, target);
        break;
      case NIMFX_KEY_Escape:
        nimfx_candidatable_hide (hangul->candidatable);
        break;
      case NIMFX_KEY_0:
      case NIMFX_KEY_1:
      case NIMFX_KEY_2:
      case NIMFX_KEY_3:
      case NIMFX_KEY_4:
      case NIMFX_KEY_5:
      case NIMFX_KEY_6:
      case NIMFX_KEY_7:
      case NIMFX_KEY_8:
      case NIMFX_KEY_9:
      case NIMFX_KEY_KP_0:
      case NIMFX_KEY_KP_1:
      case NIMFX_KEY_KP_2:
      case NIMFX_KEY_KP_3:
      case NIMFX_KEY_KP_4:
      case NIMFX_KEY_KP_5:
      case NIMFX_KEY_KP_6:
      case NIMFX_KEY_KP_7:
      case NIMFX_KEY_KP_8:
      case NIMFX_KEY_KP_9:
        {
          if (hangul->hanja_list == NULL || hangul->current_page < 1)
            break;

          gint i, n;
          gint list_len = hanja_list_get_size (hangul->hanja_list);

          if (event->key.keyval >= NIMFX_KEY_0 &&
              event->key.keyval <= NIMFX_KEY_9)
            n = (event->key.keyval - NIMFX_KEY_0 + 9) % 10;
          else if (event->key.keyval >= NIMFX_KEY_KP_0 &&
                   event->key.keyval <= NIMFX_KEY_KP_9)
            n = (event->key.keyval - NIMFX_KEY_KP_0 + 9) % 10;
          else
            break;

          i = (hangul->current_page - 1) * 10 + n;

          if (i < MIN (hangul->current_page * 10, list_len))
          {
            const Hanja *hanja = hanja_list_get_nth (hangul->hanja_list, i);
            const char  *text = hanja_get_value (hanja);
            on_candidate_clicked (engine, target, (gchar *) text, -1);
          }
        }
        break;
      default:
        break;
    }

    return TRUE;
  }

  const ucschar *ucs_commit;
  const ucschar *ucs_preedit;

  if (G_UNLIKELY (event->key.keyval == NIMFX_KEY_BackSpace))
  {
    retval = hangul_ic_backspace (hangul->context);

    if (retval)
    {
      ucs_preedit = hangul_ic_get_preedit_string (hangul->context);
      gchar *new_preedit = g_ucs4_to_utf8 (ucs_preedit, -1, NULL, NULL, NULL);
      nimfx_libhangul_update_preedit (engine, target,
                                      new_preedit ? new_preedit : g_strdup (""));
    }

    return retval;
  }

  if (G_UNLIKELY (g_strcmp0 (hangul->method, "ro") == 0))
    keyval = event->key.keyval;
  else
    keyval = nimfx_event_keycode_to_qwerty_keyval (event);

  /* Handle Enter key - flush composition completely and pass through */
  if (event->key.keyval == NIMFX_KEY_Return || event->key.keyval == NIMFX_KEY_KP_Enter)
  {
    const ucschar *flush = hangul_ic_flush (hangul->context);
    if (flush[0] != 0)
    {
      gchar *flush_str = g_ucs4_to_utf8 (flush, -1, NULL, NULL, NULL);
      if (flush_str)
      {
        nimfx_libhangul_emit_commit (engine, target, flush_str);
        g_free (flush_str);
      }
      nimfx_libhangul_update_preedit (engine, target, g_strdup (""));
    }
    return FALSE; /* Pass through Enter key to application */
  }

  if (!hangul->is_double_consonant_rule &&
      (g_strcmp0 (hangul->method, "2") == 0) &&
      nimfx_libhangul_filter_leading_consonant (engine, target, keyval))
    return TRUE;

  {
    NIMFX_PROFILE_SCOPE (NIMFX_PROFILE_HANGUL_PROCESS, 0);
    retval = hangul_ic_process (hangul->context, keyval);
  }

  ucs_commit  = hangul_ic_get_commit_string  (hangul->context);
  ucs_preedit = hangul_ic_get_preedit_string (hangul->context);

  gchar *new_commit  = g_ucs4_to_utf8 (ucs_commit,  -1, NULL, NULL, NULL);

  /* Commit a completed syllable and its printable delimiter together.
   * Firefox can replace the first of two commits from the same key event. */
  if (!retval && ucs_commit[0] != 0 && new_commit && keyval >= 0x20 && keyval <= 0x7e &&
      !(event->key.state & (NIMFX_MOD4_MASK | NIMFX_SUPER_MASK |
                           NIMFX_HYPER_MASK | NIMFX_META_MASK)))
  {
    gchar *combined = g_strdup_printf ("%s%c", new_commit, (gchar) keyval);
    g_free (new_commit);
    new_commit = combined;
    retval = TRUE;
  }

  if (ucs_commit[0] != 0 && new_commit)
    nimfx_libhangul_emit_commit (engine, target, new_commit);

  g_free (new_commit);

  gchar *new_preedit = g_ucs4_to_utf8 (ucs_preedit, -1, NULL, NULL, NULL);
  nimfx_libhangul_update_preedit (engine, target,
                                  new_preedit ? new_preedit : g_strdup (""));

  if (!retval &&
      !(event->key.state & (NIMFX_MOD4_MASK | NIMFX_SUPER_MASK |
                            NIMFX_HYPER_MASK | NIMFX_META_MASK)))
  {
    switch (keyval)
    {
      case '_':
      case '-':
      case '+':
      case '=':
      case '{':
      case '[':
      case '}':
      case ']':
      case ':':
      case ';':
      case '\"':
      case '\'':
      case '<':
      case ',':
      case '>':
      case '.':
      case '?':
      case '/':
        {
          gchar str[2] = {keyval, '\0'};
          nimfx_libhangul_emit_commit (engine, target, str);
          retval = TRUE;
        }
        break;
      default:
        break;
    }
  }

  return retval;
}

static void
on_changed_method (GSettings      *settings,
                   gchar          *key,
                   NimfxLibhangul *hangul)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_free (hangul->method);
  hangul->method = g_settings_get_string (settings, key);
  hangul_ic_select_keyboard (hangul->context, hangul->method);
  hangul_ic_set_option (hangul->context, HANGUL_IC_OPTION_AUTO_REORDER,
                        hangul->auto_reordering);
}

static void
on_changed_auto_reordering (GSettings      *settings,
                            gchar          *key,
                            NimfxLibhangul *hangul)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  hangul->auto_reordering = g_settings_get_boolean (settings, key);
  hangul_ic_set_option (hangul->context, HANGUL_IC_OPTION_AUTO_REORDER,
                        hangul->auto_reordering);
}

static void
on_changed_keys (GSettings      *settings,
                 gchar          *key,
                 NimfxLibhangul *hangul)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  gchar **keys = g_settings_get_strv (settings, key);

  if (g_strcmp0 (key, "hanja-keys") == 0)
  {
    nimfx_key_freev (hangul->hanja_keys);
    hangul->hanja_keys = nimfx_key_newv ((const gchar **) keys);
  }

  g_strfreev (keys);
}

static void
on_changed_double_consonant_rule (GSettings      *settings,
                                  gchar          *key,
                                  NimfxLibhangul *hangul)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  hangul->is_double_consonant_rule = g_settings_get_boolean (settings, key);
}

static void
on_changed_ignore_reset_in_commit_cb (GSettings      *settings,
                                      gchar          *key,
                                      NimfxLibhangul *hangul)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  hangul->ignore_reset_in_commit_cb = g_settings_get_boolean (settings, key);
}

static void
nimfx_libhangul_init (NimfxLibhangul *hangul)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  gchar **hanja_keys;

  hangul->settings = g_settings_new ("org.nimfx.engines.nimfx-libhangul");
  hangul->method = g_settings_get_string (hangul->settings, "get-method-infos");
  hangul->is_double_consonant_rule =
    g_settings_get_boolean (hangul->settings, "double-consonant-rule");
  hangul->auto_reordering =
    g_settings_get_boolean (hangul->settings, "auto-reordering");
  hangul->ignore_reset_in_commit_cb =
    g_settings_get_boolean (hangul->settings, "ignore-reset-in-commit-cb");

  hanja_keys = g_settings_get_strv (hangul->settings, "hanja-keys");
  hangul->hanja_keys = nimfx_key_newv ((const gchar **) hanja_keys);
  hangul->context = hangul_ic_new (hangul->method);

  hangul->id = g_strdup ("nimfx-libhangul");
  hangul->preedit_string = g_strdup ("");
  hangul->preedit_attrs  = g_malloc0_n (2, sizeof (NimfxPreeditAttr *));
  hangul->preedit_attrs[0] = nimfx_preedit_attr_new (NIMFX_PREEDIT_ATTR_UNDERLINE, 0, 0);
  hangul->preedit_attrs[1] = NULL;

  if (nimfx_libhangul_hanja_table_ref_count == 0)
  {
    nimfx_libhangul_hanja_table  = hanja_table_load (NULL);
    nimfx_libhangul_symbol_table = hanja_table_load (MSSYMBOL_PATH);
  }

  nimfx_libhangul_hanja_table_ref_count++;

  g_strfreev (hanja_keys);

  hangul_ic_set_option (hangul->context, HANGUL_IC_OPTION_AUTO_REORDER,
                        hangul->auto_reordering);

  g_signal_connect_data (hangul->settings, "changed::get-method-infos",
    G_CALLBACK (on_changed_method), hangul, NULL, G_CONNECT_AFTER);
  g_signal_connect_data (hangul->settings, "changed::hanja-keys",
    G_CALLBACK (on_changed_keys), hangul, NULL, G_CONNECT_AFTER);
  g_signal_connect_data (hangul->settings, "changed::double-consonant-rule",
    G_CALLBACK (on_changed_double_consonant_rule), hangul, NULL, G_CONNECT_AFTER);
  g_signal_connect_data (hangul->settings, "changed::auto-reordering",
    G_CALLBACK (on_changed_auto_reordering), hangul, NULL, G_CONNECT_AFTER);
  g_signal_connect_data (hangul->settings, "changed::ignore-reset-in-commit-cb",
    G_CALLBACK (on_changed_ignore_reset_in_commit_cb), hangul, NULL, G_CONNECT_AFTER);
}

static void
nimfx_libhangul_finalize (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxLibhangul *hangul = NIMFX_LIBHANGUL (object);

  if (--nimfx_libhangul_hanja_table_ref_count == 0)
  {
    hanja_table_delete (nimfx_libhangul_hanja_table);
    hanja_table_delete (nimfx_libhangul_symbol_table);
  }

  hanja_list_delete (hangul->hanja_list);
  hangul_ic_delete (hangul->context);
  g_free (hangul->preedit_string);
  nimfx_preedit_attr_freev (hangul->preedit_attrs);
  g_free (hangul->id);
  g_free (hangul->method);
  nimfx_key_freev (hangul->hanja_keys);
  g_object_unref (hangul->settings);

  G_OBJECT_CLASS (nimfx_libhangul_parent_class)->finalize (object);
}

const gchar *
nimfx_libhangul_get_id (NimfxEngine *engine)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (NIMFX_IS_ENGINE (engine), NULL);

  return NIMFX_LIBHANGUL (engine)->id;
}

const gchar *
nimfx_libhangul_get_icon_name (NimfxEngine *engine)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (NIMFX_IS_ENGINE (engine), NULL);

  return NIMFX_LIBHANGUL (engine)->id;
}

void
nimfx_libhangul_set_method (NimfxEngine *engine, const gchar *method_id)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_settings_set_string (NIMFX_LIBHANGUL (engine)->settings,
                         "get-method-infos", method_id);
}

static void
nimfx_libhangul_constructed (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxLibhangul *hangul = NIMFX_LIBHANGUL (object);

  hangul->candidatable = nimfx_engine_get_candidatable (NIMFX_ENGINE (hangul));
}

static void
nimfx_libhangul_class_init (NimfxLibhangulClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GObjectClass *object_class = G_OBJECT_CLASS (class);
  NimfxEngineClass *engine_class = NIMFX_ENGINE_CLASS (class);

  engine_class->filter_event       = nimfx_libhangul_filter_event;
  engine_class->reset              = nimfx_libhangul_reset;
  engine_class->focus_in           = nimfx_libhangul_focus_in;
  engine_class->focus_out          = nimfx_libhangul_focus_out;

  engine_class->candidate_page_up   = nimfx_libhangul_page_up;
  engine_class->candidate_page_down = nimfx_libhangul_page_down;
  engine_class->candidate_clicked   = on_candidate_clicked;
  engine_class->candidate_scrolled  = on_candidate_scrolled;

  engine_class->get_id             = nimfx_libhangul_get_id;
  engine_class->get_icon_name      = nimfx_libhangul_get_icon_name;
  engine_class->set_method         = nimfx_libhangul_set_method;

  object_class->constructed = nimfx_libhangul_constructed;
  object_class->finalize    = nimfx_libhangul_finalize;
}

static void
nimfx_libhangul_class_finalize (G_GNUC_UNUSED NimfxLibhangulClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

NimfxMethodInfo **
nimfx_libhangul_get_method_infos ()
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxMethodInfo **infos;
  gint              n_methods = hangul_keyboard_list_get_count ();
  gint              i;

  infos = g_new0 (NimfxMethodInfo *, n_methods + 1);

  for (i = 0; i < n_methods; i++)
  {
    infos[i] = nimfx_method_info_new ();
    infos[i]->method_id = g_strdup (hangul_keyboard_list_get_keyboard_id (i));
    infos[i]->label     = g_strdup (hangul_keyboard_list_get_keyboard_name (i));
    infos[i]->group     = NULL;
  }

  infos[n_methods] = NULL;

  return infos;
}

void module_register_type (GTypeModule *type_module)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimfx_libhangul_register_type (type_module);
}

GType module_get_type ()
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return nimfx_libhangul_get_type ();
}
