/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-m17n.c
 * This file is part of Nimfx.
 *
 * Copyright (C) 2019 Hodong Kim <cogniti@gmail.com>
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

#include "nimfx-m17n.h"
#include "nimfx.h"
#include <glib/gi18n.h>

G_DEFINE_ABSTRACT_TYPE (NimfxM17n, nimfx_m17n, NIMFX_TYPE_ENGINE);

static NimfxServiceIC *nimfx_service_im_target = NULL;

static void
nimfx_m17n_update_preedit (NimfxEngine    *engine,
                           NimfxServiceIC *target,
                           gchar          *new_preedit)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxM17n *m17n = NIMFX_M17N (engine);

  /* preedit-start */
  if (m17n->preedit_state == NIMFX_PREEDIT_STATE_END &&
      new_preedit[0] != 0)
  {
    m17n->preedit_state = NIMFX_PREEDIT_STATE_START;
    nimfx_engine_emit_preedit_start (engine, target);
  }
  /* preedit-changed */
  if (m17n->preedit[0] != 0 || new_preedit[0] != 0)
  {
    g_free (m17n->preedit);
    m17n->preedit = new_preedit;
    m17n->preedit_attrs[0]->end_index = g_utf8_strlen (m17n->preedit, -1);
    nimfx_engine_emit_preedit_changed (engine, target, m17n->preedit,
                                       m17n->preedit_attrs,
                                       m17n->ic->cursor_pos);
  }
  else
  {
    g_free (new_preedit);
  }
  /* preedit-end */
  if (m17n->preedit_state == NIMFX_PREEDIT_STATE_START &&
      m17n->preedit[0] == 0)
  {
    m17n->preedit_state = NIMFX_PREEDIT_STATE_END;
    nimfx_engine_emit_preedit_end (engine, target);
  }
}

void
nimfx_m17n_reset (NimfxEngine    *engine,
                  NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxM17n *m17n = NIMFX_M17N (engine);

  g_return_if_fail (m17n->im != NULL);

  nimfx_candidatable_hide (m17n->candidatable);
  minput_filter (m17n->ic, Mnil, NULL);
  nimfx_m17n_update_preedit (engine, target, g_strdup (""));
  minput_reset_ic (m17n->ic);
}

void
nimfx_m17n_focus_in (NimfxEngine    *engine,
                     NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_if_fail (NIMFX_M17N (engine)->im != NULL);
}

void
nimfx_m17n_focus_out (NimfxEngine    *engine,
                      NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_if_fail (NIMFX_M17N (engine)->im != NULL);

  nimfx_m17n_reset (engine, target);
}

static gchar *
nimfx_m17n_mtext_to_utf8 (NimfxM17n *m17n, MText *mt)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (mt != NULL, NULL);

  gint   buf_len = (mtext_len (mt) + 1) * 6;
  gchar *buf = g_malloc0 (buf_len);

  mconv_reset_converter (m17n->converter);
  mconv_rebind_buffer   (m17n->converter, (unsigned char *) buf, buf_len);
  mconv_encode (m17n->converter, mt);
  buf[m17n->converter->nbytes] = '\0';

  return buf;
}

static void
nimfx_m17n_update_candidate (NimfxEngine    *engine,
                             NimfxServiceIC *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxM17n *m17n = NIMFX_M17N (engine);

  nimfx_candidatable_clear (m17n->candidatable, target);

  MPlist *page;
  m17n->current_page = m17n->ic->candidate_index / 10 + 1;
  m17n->n_pages = 0;

  for (page = m17n->ic->candidate_list;
       page && mplist_key (page) != Mnil;
       page = mplist_next (page))
  {
    MSymbol type = mplist_key (page);
    m17n->n_pages++;

    if (m17n->current_page != m17n->n_pages)
      continue;

    if (type == Mplist)
    {
      MPlist *items;

      for (items = mplist_value (page);
           items && mplist_key (items) != Mnil;
           items = mplist_next (items))
      {
        gchar *item;

        item = nimfx_m17n_mtext_to_utf8 (m17n, mplist_value (items));
        nimfx_candidatable_append (m17n->candidatable, item, NULL);

        g_free (item);
      }
    }
    else if (type == Mtext)
    {
      gchar *items;
      gint   i, len;

      items = nimfx_m17n_mtext_to_utf8 (m17n, (MText *) mplist_value (page));
      len   = g_utf8_strlen (items, -1);

      for (i = 0; i < len; i++)
      {
        gchar  item[7]; /* g_utf8_strncpy () needs up to 6 bytes plus NUL */
        gchar *p = g_utf8_offset_to_pointer (items, i);
        g_utf8_strncpy (item, p, 1);
        nimfx_candidatable_append (m17n->candidatable, item, NULL);
      }

      g_free (items);
    }
  }

  nimfx_candidatable_select_item_by_index_in_page (m17n->candidatable,
                                                   m17n->ic->candidate_index % 10);
  nimfx_candidatable_set_page_values (m17n->candidatable, target,
                                      m17n->current_page, m17n->n_pages, 10);
}

static void
nimfx_m17n_page_up (NimfxM17n *m17n)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (--m17n->current_page < 1)
    m17n->current_page = m17n->n_pages;
}

static void
nimfx_m17n_page_down (NimfxM17n *m17n)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (++m17n->current_page > m17n->n_pages)
    m17n->current_page = 1;
}

gboolean
nimfx_m17n_filter_event (NimfxEngine    *engine,
                         NimfxServiceIC *target,
                         NimfxEvent     *event)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxM17n *m17n = NIMFX_M17N (engine);

  g_return_val_if_fail (m17n->im != NULL, FALSE);

  if (event->key.type   == NIMFX_EVENT_KEY_RELEASE ||
      event->key.keyval == NIMFX_KEY_Shift_L       ||
      event->key.keyval == NIMFX_KEY_Shift_R)
    return FALSE;

  nimfx_service_im_target = target;
  guint keyval = event->key.keyval;
  gboolean move = FALSE;

  if (nimfx_candidatable_is_visible (m17n->candidatable))
  {
    switch (keyval)
    {
      case NIMFX_KEY_Up:
      case NIMFX_KEY_KP_Up:
        keyval = NIMFX_KEY_Left;
        break;
      case NIMFX_KEY_Down:
      case NIMFX_KEY_KP_Down:
        keyval = NIMFX_KEY_Right;
        break;
      case NIMFX_KEY_Left:
      case NIMFX_KEY_KP_Left:
      case NIMFX_KEY_Page_Up:
      case NIMFX_KEY_KP_Page_Up:
        keyval = NIMFX_KEY_Up;
        nimfx_m17n_page_up (m17n);
        break;
      case NIMFX_KEY_Right:
      case NIMFX_KEY_KP_Right:
      case NIMFX_KEY_Page_Down:
      case NIMFX_KEY_KP_Page_Down:
        keyval = NIMFX_KEY_Down;
        nimfx_m17n_page_down (m17n);
        break;
      case NIMFX_KEY_KP_0:
        keyval = NIMFX_KEY_0;
        break;
      case NIMFX_KEY_KP_1:
        keyval = NIMFX_KEY_1;
        break;
      case NIMFX_KEY_KP_2:
        keyval = NIMFX_KEY_2;
        break;
      case NIMFX_KEY_KP_3:
        keyval = NIMFX_KEY_3;
        break;
      case NIMFX_KEY_KP_4:
        keyval = NIMFX_KEY_4;
        break;
      case NIMFX_KEY_KP_5:
        keyval = NIMFX_KEY_5;
        break;
      case NIMFX_KEY_KP_6:
        keyval = NIMFX_KEY_6;
        break;
      case NIMFX_KEY_KP_7:
        keyval = NIMFX_KEY_7;
        break;
      case NIMFX_KEY_KP_8:
        keyval = NIMFX_KEY_8;
        break;
      case NIMFX_KEY_KP_9:
        keyval = NIMFX_KEY_9;
        break;
      default:
        move = TRUE;
        break;
    }
  }

  const gchar *keysym_name;
  gboolean retval;

  keysym_name = nimfx_keyval_to_keysym_name (keyval);
  MSymbol symbol;

  if (keysym_name)
  {
    GString *string;
    string = g_string_new ("");

    if (event->key.state & NIMFX_HYPER_MASK)
      g_string_append (string, "H-");

    if (event->key.state & NIMFX_SUPER_MASK)
      g_string_append (string, "s-");

    if (event->key.state & NIMFX_MOD5_MASK)
      g_string_append (string, "G-");

    if (event->key.state & NIMFX_MOD1_MASK)
      g_string_append (string, "A-");

    if (event->key.state & NIMFX_META_MASK)
      g_string_append (string, "M-");

    if (event->key.state & NIMFX_CONTROL_MASK)
      g_string_append (string, "C-");

    if (event->key.state & NIMFX_SHIFT_MASK)
      g_string_append (string, "S-");

    g_string_append (string, keysym_name);
    symbol = msymbol (string->str);
    g_string_free (string, TRUE);
  }
  else
  {
    g_warning (G_STRLOC ": %s: keysym name not found", G_STRFUNC);
    symbol = Mnil;
  }

  retval = minput_filter (m17n->ic, symbol, NULL);

  if (!retval)
  {
    MText *produced;
    produced = mtext ();
    retval = !minput_lookup (m17n->ic, symbol, NULL, produced);

    if (mtext_len (produced) > 0)
    {
      gchar *buf;
      buf = nimfx_m17n_mtext_to_utf8 (m17n, produced);

      if (m17n->converter->nbytes > 0)
        nimfx_engine_emit_commit (engine, target, (const gchar *) buf);

      g_free (buf);
    }

    m17n_object_unref (produced);
  }

  if (m17n->ic->preedit_changed)
  {
    gchar *new_preedit = nimfx_m17n_mtext_to_utf8 (m17n, m17n->ic->preedit);
    nimfx_m17n_update_preedit (engine, target, new_preedit);
  }

  if (m17n->ic->status_changed)
  {
    gchar *status;
    status = nimfx_m17n_mtext_to_utf8 (m17n, m17n->ic->status);

    if (status && strlen (status))
      g_debug ("Minput_status_draw: %s", status);

    g_free (status);
  }

  if (m17n->ic->candidate_list && m17n->ic->candidate_show)
  {
    nimfx_m17n_update_candidate (engine, target);

    if (!nimfx_candidatable_is_visible (m17n->candidatable))
      nimfx_candidatable_show (m17n->candidatable, target, FALSE);
    else if (move)
      nimfx_candidatable_show (m17n->candidatable, target, FALSE);
  }
  else
  {
    nimfx_candidatable_hide (m17n->candidatable);
  }

  nimfx_service_im_target = NULL;

  return retval;
}

static void
on_get_surrounding_text (MInputContext *context,
                         MSymbol        command)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxM17n *m17n = context->arg;

  if (!NIMFX_IS_M17N (m17n) || !nimfx_service_im_target)
    return;

  gchar *text;
  gint   cursor_pos, nchars, nbytes;
  MText *mt, *surround = NULL;
  int    len, pos;

  nimfx_engine_get_surrounding (NIMFX_ENGINE (m17n),
                                nimfx_service_im_target,
                                &text,
                                &cursor_pos);
  if (text == NULL)
    return;

  nchars = g_utf8_strlen (text, -1);
  nbytes = strlen (text);

  mt = mconv_decode_buffer (Mcoding_utf_8,
                            (const unsigned char *) text, nbytes);
  g_free (text);

  len = (long) mplist_value (m17n->ic->plist);

  if (len < 0)
  {
    pos = cursor_pos + len;

    if (pos < 0)
      pos = 0;

    surround = mtext_duplicate (mt, pos, cursor_pos);
  }
  else if (len > 0)
  {
    pos = cursor_pos + len;

    if (pos > nchars)
      pos = nchars;

    surround = mtext_duplicate (mt, cursor_pos, pos);
  }

  if (!surround)
    surround = mtext ();

  m17n_object_unref (mt);
  mplist_set (m17n->ic->plist, Mtext, surround);
  m17n_object_unref (surround);
}

static void
on_delete_surrounding_text (MInputContext *context,
                            MSymbol        command)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxM17n *m17n = context->arg;

  if (!NIMFX_IS_M17N (m17n) || !nimfx_service_im_target)
    return;

  int len = (long) mplist_value (m17n->ic->plist);

  if (len < 0)
    nimfx_engine_emit_delete_surrounding (NIMFX_ENGINE (m17n),
                                          nimfx_service_im_target, len, -len);
  else
    nimfx_engine_emit_delete_surrounding (NIMFX_ENGINE (m17n),
                                          nimfx_service_im_target, 0, len);
}

void
nimfx_m17n_open_im (NimfxM17n *m17n)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  gchar **strv;

  m17n->preedit = g_strdup ("");
  m17n->preedit_attrs[0] = nimfx_preedit_attr_new (NIMFX_PREEDIT_ATTR_UNDERLINE, 0, 0);
  m17n->preedit_attrs[0]->type = NIMFX_PREEDIT_ATTR_UNDERLINE;
  m17n->preedit_attrs[0]->start_index = 0;
  m17n->preedit_attrs[0]->end_index   = 0;
  m17n->preedit_attrs[1] = NULL;

  M17N_INIT();

  strv = g_strsplit (m17n->method, ":", 2);

  if (g_strv_length (strv) > 1)
  {
#if !M17N_CHECK_VERSION(1, 8, 0)
    if (!g_strcmp0 (strv[0], "uk"))
      strv[0][1] = 'a';
#endif
    m17n->im = minput_open_im (msymbol (strv[0]), msymbol (strv[1]), NULL);

    if (m17n->im)
    {
      mplist_put (m17n->im->driver.callback_list,
                  Minput_get_surrounding_text, on_get_surrounding_text);
      mplist_put (m17n->im->driver.callback_list,
                  Minput_delete_surrounding_text, on_delete_surrounding_text);
      m17n->ic = minput_create_ic (m17n->im, m17n);
      m17n->converter = mconv_buffer_converter (Mcoding_utf_8, NULL, 0);
    }
  }

  g_strfreev (strv);

  g_return_if_fail (m17n->im != NULL);
}

static void
nimfx_m17n_close_im (NimfxM17n *m17n)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (m17n->converter)
    mconv_free_converter (m17n->converter);

  if (m17n->ic)
    minput_destroy_ic    (m17n->ic);

  if (m17n->im)
    minput_close_im      (m17n->im);


  m17n->converter = NULL;
  m17n->ic        = NULL;
  m17n->im        = NULL;

  M17N_FINI ();

  g_free (m17n->preedit);
}

void
on_changed_method (GSettings *settings,
                   gchar     *key,
                   NimfxM17n *m17n)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_free (m17n->method);
  m17n->method = g_settings_get_string (settings, key);

  if (m17n->ic)
    minput_reset_ic (m17n->ic);

  nimfx_m17n_close_im (m17n);
  nimfx_m17n_open_im  (m17n);
}

static void
nimfx_m17n_init (NimfxM17n *m17n)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

static void
nimfx_m17n_finalize (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxM17n *m17n = NIMFX_M17N (object);

  nimfx_m17n_close_im (m17n);

  nimfx_preedit_attr_freev (m17n->preedit_attrs);
  g_free (m17n->id);
  g_free (m17n->method);
  g_object_unref (m17n->settings);

  G_OBJECT_CLASS (nimfx_m17n_parent_class)->finalize (object);
}

const gchar *
nimfx_m17n_get_id (NimfxEngine *engine)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (NIMFX_IS_ENGINE (engine), NULL);

  return NIMFX_M17N (engine)->id;
}

const gchar *
nimfx_m17n_get_icon_name (NimfxEngine *engine)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (NIMFX_IS_ENGINE (engine), NULL);

  return NIMFX_M17N (engine)->id;
}

void
nimfx_m17n_set_method (NimfxEngine *engine, const gchar *method_id)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_settings_set_string (NIMFX_M17N (engine)->settings,
                         "get-method-infos", method_id);
}

static void
nimfx_m17n_constructed (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxM17n *m17n = NIMFX_M17N (object);

  m17n->candidatable = nimfx_engine_get_candidatable (NIMFX_ENGINE (m17n));
}

static void
nimfx_m17n_class_init (NimfxM17nClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GObjectClass     *object_class = G_OBJECT_CLASS (class);
  NimfxEngineClass *engine_class = NIMFX_ENGINE_CLASS (class);

  engine_class->filter_event  = nimfx_m17n_filter_event;
  engine_class->reset         = nimfx_m17n_reset;
  engine_class->focus_in      = nimfx_m17n_focus_in;
  engine_class->focus_out     = nimfx_m17n_focus_out;

  engine_class->get_id        = nimfx_m17n_get_id;
  engine_class->get_icon_name = nimfx_m17n_get_icon_name;
  engine_class->set_method    = nimfx_m17n_set_method;

  object_class->constructed = nimfx_m17n_constructed;
  object_class->finalize    = nimfx_m17n_finalize;
}
