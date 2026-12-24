/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-xim-ic.c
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

#include "nimfx-xim-ic.h"
#include "nimfx-xim-feedback.h"
#include <X11/Xutil.h>
#include "IMdkit/i18nMethod.h"

G_DEFINE_TYPE (NimfxXimIC, nimfx_xim_ic, NIMFX_TYPE_SERVICE_IC);

void nimfx_xim_ic_set_cursor_location (NimfxXimIC *xic,
                                       gint        x,
                                       gint        y)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxRectangle area = {0};
  Window         window;

  if (xic->focus_window)
    window = xic->focus_window;
  else
    window = xic->client_window;

  if (window && xic->xim != NULL && xic->xim->display != NULL)
  {
    Window             child;
    XWindowAttributes  attr;
    const char        *xft_dpi;
    int dpi   = 0;
    int dpi_x = 0;
    int dpi_y = 0;
    int tx    = 0;
    int ty    = 0;
    Bool translated;

    if (!XGetWindowAttributes (xic->xim->display, window, &attr))
    {
      nimfx_service_ic_set_cursor_location (NIMFX_SERVICE_IC (xic), &area);
      return;
    }

    if (x < 0 && y < 0)
      translated = XTranslateCoordinates (xic->xim->display, window, attr.root,
                                          0, attr.height, &tx, &ty, &child);
    else
      translated = XTranslateCoordinates (xic->xim->display, window, attr.root,
                                          x, y, &tx, &ty, &child);

    if (!translated)
    {
      nimfx_service_ic_set_cursor_location (NIMFX_SERVICE_IC (xic), &area);
      return;
    }

    area.x = tx;
    area.y = ty;

    xft_dpi = XGetDefault (xic->xim->display, "Xft", "dpi");

    if (xft_dpi)
      dpi = atoi (xft_dpi);

    if (dpi > 0)
    {
      area.x = (double) area.x * (96.0 / dpi);
      area.y = (double) area.y * (96.0 / dpi);
    }
    else if (attr.screen != NULL)
    {
      int width_mm  = WidthMMOfScreen (attr.screen);
      int height_mm = HeightMMOfScreen (attr.screen);

      if (width_mm > 0 && height_mm > 0)
      {
        dpi_x = ((double) WidthOfScreen (attr.screen)) * 25.4 / (double) width_mm;
        dpi_y = ((double) HeightOfScreen (attr.screen)) * 25.4 / (double) height_mm;
        if (dpi_x > 0 && dpi_y > 0)
        {
          area.x = (double) area.x * (96.0 / dpi_x);
          area.y = (double) area.y * (96.0 / dpi_y);
        }
      }
    }
  }

  nimfx_service_ic_set_cursor_location (NIMFX_SERVICE_IC (xic), &area);
}

static void
nimfx_xim_ic_emit_commit (NimfxServiceIC *ic,
                          const gchar    *text)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxXimIC *xic = NIMFX_XIM_IC (ic);
  XTextProperty property = {0};

  if (text == NULL || xic->xim == NULL || xic->xim->display == NULL)
    return;

  if (Xutf8TextListToTextProperty (xic->xim->display,
                                   (char **) &text, 1, XCompoundTextStyle,
                                   &property) < Success ||
      property.value == NULL)
  {
    if (property.value != NULL)
      XFree (property.value);
    return;
  }

  IMCommitStruct commit_data = {0};
  commit_data.major_code    = XIM_COMMIT;
  commit_data.connect_id    = xic->connect_id;
  commit_data.icid          = xic->icid;
  commit_data.flag          = XimLookupChars;
  commit_data.commit_string = (gchar *) property.value;
  xi18n_commit (xic->xim, (XPointer) &commit_data);

  XFree (property.value);
}

static void nimfx_xim_ic_emit_preedit_end (NimfxServiceIC *ic)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxXimIC *xic = NIMFX_XIM_IC (ic);

  IMPreeditCBStruct preedit_cb_data = {0};
  preedit_cb_data.major_code = XIM_PREEDIT_DONE;
  preedit_cb_data.connect_id = xic->connect_id;
  preedit_cb_data.icid       = xic->icid;
  nimfx_xim_call_callback (xic->xim, (XPointer) &preedit_cb_data);
}

static void nimfx_xim_ic_emit_preedit_start (NimfxServiceIC *ic)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxXimIC *xic = NIMFX_XIM_IC (ic);

  IMPreeditCBStruct preedit_cb_data = {0};
  preedit_cb_data.major_code = XIM_PREEDIT_START;
  preedit_cb_data.connect_id = xic->connect_id;
  preedit_cb_data.icid       = xic->icid;
  nimfx_xim_call_callback (xic->xim, (XPointer) &preedit_cb_data);
}

static void
nimfx_xim_ic_emit_preedit_changed (NimfxServiceIC    *ic,
                                   const gchar       *preedit_string,
                                   NimfxPreeditAttr **attrs,
                                   gint               cursor_pos)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxXimIC *xic = NIMFX_XIM_IC (ic);

  IMPreeditCBStruct preedit_cb_data = {0};
  XIMText           text;
  XTextProperty     text_property = {0};

  XIMFeedback      *feedback;
  gint              len;

  len = g_utf8_strlen (preedit_string, -1);
  feedback = g_malloc0 (sizeof (XIMFeedback) * (len + 1));

  nimfx_xim_fill_feedback (feedback, (guint) len, attrs);

  feedback[len] = 0;

  preedit_cb_data.major_code           = XIM_PREEDIT_DRAW;
  preedit_cb_data.connect_id           = xic->connect_id;
  preedit_cb_data.icid                 = xic->icid;
  preedit_cb_data.todo.draw.caret      = CLAMP (cursor_pos, 0, len);
  preedit_cb_data.todo.draw.chg_first  = 0;
  preedit_cb_data.todo.draw.chg_length = xic->prev_preedit_length;
  preedit_cb_data.todo.draw.text       = &text;

  text.feedback = feedback;

  if (len > 0)
  {
    if (Xutf8TextListToTextProperty (xic->xim->display,
                                     (char **) &preedit_string, 1,
                                     XCompoundTextStyle, &text_property) < Success ||
        text_property.value == NULL)
    {
      if (text_property.value != NULL)
        XFree (text_property.value);
      g_free (feedback);
      return;
    }

    text.encoding_is_wchar = 0;
    text.length = strlen ((char *) text_property.value);
    text.string.multi_byte = (char *) text_property.value;
    nimfx_xim_call_callback (xic->xim, (XPointer) &preedit_cb_data);
    XFree (text_property.value);
  }
  else
  {
    text.encoding_is_wchar = 0;
    text.length = 0;
    text.string.multi_byte = "";
    nimfx_xim_call_callback (xic->xim, (XPointer) &preedit_cb_data);
    len = 0;
  }

  xic->prev_preedit_length = len;

  g_free (feedback);
}

NimfxXimIC *
nimfx_xim_ic_new (NimfxXim *xim,
                  guint16   connect_id,
                  guint16   icid)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxXimIC *xic = g_object_new (NIMFX_TYPE_XIM_IC, NULL);

  xic->xim        = xim;
  xic->connect_id = connect_id;
  xic->icid       = icid;

  return xic;
}

const gchar *
nimfx_xim_ic_get_service_id (NimfxServiceIC *ic)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return nimfx_service_get_id (NIMFX_SERVICE (NIMFX_XIM_IC (ic)->xim));
}

static void
nimfx_xim_ic_init (G_GNUC_UNUSED NimfxXimIC *xic)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

static void
nimfx_xim_ic_finalize (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  G_OBJECT_CLASS (nimfx_xim_ic_parent_class)->finalize (object);
}

static void
nimfx_xim_ic_class_init (NimfxXimICClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GObjectClass        *object_class     = G_OBJECT_CLASS (class);
  NimfxServiceICClass *service_im_class = NIMFX_SERVICE_IC_CLASS (class);

  service_im_class->emit_commit          = nimfx_xim_ic_emit_commit;
  service_im_class->emit_preedit_start   = nimfx_xim_ic_emit_preedit_start;
  service_im_class->emit_preedit_changed = nimfx_xim_ic_emit_preedit_changed;
  service_im_class->emit_preedit_end     = nimfx_xim_ic_emit_preedit_end;
  service_im_class->get_service_id       = nimfx_xim_ic_get_service_id;

  object_class->finalize = nimfx_xim_ic_finalize;
}
