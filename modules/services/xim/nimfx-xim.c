/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-xim.c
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

#include "nimfx-xim.h"
#include "IMdkit/i18nMethod.h"
#include "IMdkit/i18nX.h"
#include "IMdkit/XimFunc.h"

G_DEFINE_DYNAMIC_TYPE (NimfxXim, nimfx_xim, NIMFX_TYPE_SERVICE);

static void
nimfx_xim_change_engine (NimfxService *service,
                         const gchar *engine_id,
                         const gchar *method_id)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxXim       *xim = NIMFX_XIM (service);
  NimfxServiceIC *ic;

  ic = g_hash_table_lookup (xim->ics,
                            GUINT_TO_POINTER (xim->last_focused_icid));
  if (ic)
    nimfx_service_ic_change_engine (ic, engine_id, method_id);
}

static void
nimfx_xim_change_engine_by_id (NimfxService *service,
                               const gchar *engine_id)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxXim       *xim = NIMFX_XIM (service);
  NimfxServiceIC *ic;

  ic = g_hash_table_lookup (xim->ics,
                            GUINT_TO_POINTER (xim->last_focused_icid));
  if (ic)
    nimfx_service_ic_change_engine_by_id (ic, engine_id);
}

static int nimfx_xim_set_ic_values (NimfxXim         *xim,
                                    IMChangeICStruct *data)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxServiceIC *ic;
  NimfxXimIC     *xic;
  CARD16 i;

  ic = g_hash_table_lookup (xim->ics, GUINT_TO_POINTER (data->icid));
  if (ic == NULL)
    return False;
  xic = NIMFX_XIM_IC (ic);

  for (i = 0; i < data->ic_attr_num; i++)
  {
    if (data->ic_attr[i].value == NULL ||
        data->ic_attr[i].value_length < (int) sizeof (CARD32))
      return False;
    if (!g_strcmp0 (XNInputStyle, data->ic_attr[i].name))
    {
      CARD32 style;
      memcpy (&style, data->ic_attr[i].value, sizeof style);
      xic->input_style = style;
      nimfx_service_ic_set_use_preedit (ic, !!(xic->input_style & XIMPreeditCallbacks));
    }
    else if (!g_strcmp0 (XNClientWindow, data->ic_attr[i].name))
    {
      CARD32 window;
      memcpy (&window, data->ic_attr[i].value, sizeof window);
      xic->client_window = window;
    }
    else if (!g_strcmp0 (XNFocusWindow, data->ic_attr[i].name))
    {
      CARD32 window;
      memcpy (&window, data->ic_attr[i].value, sizeof window);
      xic->focus_window = window;
    }
    else
    {
      g_warning (G_STRLOC ": %s %s", G_STRFUNC, data->ic_attr[i].name);
    }
  }

  for (i = 0; i < data->preedit_attr_num; i++)
  {
    if (g_strcmp0 (XNPreeditState, data->preedit_attr[i].name) == 0)
    {
      CARD32 state;
      if (data->preedit_attr[i].value == NULL ||
          data->preedit_attr[i].value_length < (int) sizeof state)
        return False;
      memcpy (&state, data->preedit_attr[i].value, sizeof state);
      switch (state)
      {
        case XIMPreeditEnable:
          nimfx_service_ic_set_use_preedit (ic, TRUE);
          break;
        case XIMPreeditDisable:
          nimfx_service_ic_set_use_preedit (ic, FALSE);
          break;
        case XIMPreeditUnKnown:
          break;
        default:
          g_warning (G_STRLOC ": %s: XIMPreeditState: %u is ignored",
                     G_STRFUNC, state);
          break;
      }
    }
    else if (g_strcmp0 (XNSpotLocation, data->preedit_attr[i].name) == 0)
    {
      XPoint point;
      if (data->preedit_attr[i].value == NULL ||
          data->preedit_attr[i].value_length < (int) sizeof point)
        return False;
      memcpy (&point, data->preedit_attr[i].value, sizeof point);
      nimfx_xim_ic_set_cursor_location (xic, point.x, point.y);
      NimfxServer      *server      = nimfx_server_get_default ();
      NimfxPreeditable *preeditable = nimfx_server_get_preeditable (server);
      if (preeditable != NULL && nimfx_preeditable_is_visible (preeditable))
        nimfx_preeditable_show (preeditable);
    }
    else
    {
      g_critical (G_STRLOC ": %s: %s is ignored",
                  G_STRFUNC, data->preedit_attr[i].name);
    }
  }

  for (i = 0; i < data->status_attr_num; i++)
  {
    g_critical (G_STRLOC ": %s: %s is ignored",
                G_STRFUNC, data->status_attr[i].name);
  }

  return 1;
}

static int nimfx_xim_create_ic (NimfxXim         *xim,
                                IMChangeICStruct *data)
{
  g_debug (G_STRLOC ": %s, data->connect_id: %d", G_STRFUNC, data->connect_id);

  NimfxXimIC *xic;
  gboolean    created = FALSE;
  xic = g_hash_table_lookup (xim->ics, GUINT_TO_POINTER (data->icid));

  if (!xic)
  {
    guint16 icid;

    if (g_hash_table_size (xim->ics) >= G_MAXUINT16)
      return 0;

    do
      icid = xim->next_icid++;
    while (icid == 0 ||
           g_hash_table_contains (xim->ics, GUINT_TO_POINTER (icid)));

    xic = nimfx_xim_ic_new (xim, data->connect_id, icid);
    g_hash_table_insert (xim->ics, GUINT_TO_POINTER (icid), xic);
    data->icid = icid;
    created = TRUE;
    g_debug (G_STRLOC ": icid = %d", data->icid);
  }

  if (!nimfx_xim_set_ic_values (xim, data))
  {
    if (created)
    {
      g_hash_table_remove (xim->ics, GUINT_TO_POINTER (data->icid));
      data->icid = 0;
    }
    return 0;
  }

  return 1;
}

static int nimfx_xim_destroy_ic (NimfxXim          *xim,
                                 IMDestroyICStruct *data)
{
  g_debug (G_STRLOC ": %s, data->icid = %d", G_STRFUNC, data->icid);

  if (data->icid == xim->last_focused_icid)
    xim->last_focused_icid = 0;

  return g_hash_table_remove (xim->ics, GUINT_TO_POINTER (data->icid));
}

static int nimfx_xim_get_ic_values (NimfxXim         *xim,
                                    IMChangeICStruct *data)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxServiceIC *ic;
  ic = g_hash_table_lookup (xim->ics, GUINT_TO_POINTER (data->icid));
  if (ic == NULL)
    return 0;
  CARD16 i;

  for (i = 0; i < data->ic_attr_num; i++)
  {
    if (g_strcmp0 (XNFilterEvents, data->ic_attr[i].name) == 0)
    {
      data->ic_attr[i].value_length = sizeof (CARD32);
      data->ic_attr[i].value = g_malloc (sizeof (CARD32));
      *(CARD32 *) data->ic_attr[i].value = KeyPressMask | KeyReleaseMask;
    }
    else
      g_critical (G_STRLOC ": %s: %s is ignored",
                  G_STRFUNC, data->ic_attr[i].name);
  }

  for (i = 0; i < data->preedit_attr_num; i++)
  {
    if (g_strcmp0 (XNPreeditState, data->preedit_attr[i].name) == 0)
    {
      data->preedit_attr[i].value_length = sizeof (XIMPreeditState);
      data->preedit_attr[i].value = g_malloc (sizeof (XIMPreeditState));

      if (nimfx_service_ic_get_use_preedit (ic))
        *(XIMPreeditState *) data->preedit_attr[i].value = XIMPreeditEnable;
      else
        *(XIMPreeditState *) data->preedit_attr[i].value = XIMPreeditDisable;
    }
    else
      g_critical (G_STRLOC ": %s: %s is ignored",
                  G_STRFUNC, data->preedit_attr[i].name);
  }

  for (i = 0; i < data->status_attr_num; i++)
    g_critical (G_STRLOC ": %s: %s is ignored",
                G_STRFUNC, data->status_attr[i].name);

  return 1;
}

static int nimfx_xim_forward_event (NimfxXim             *xim,
                                    IMForwardEventStruct *data)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxServiceIC    *ic;
  XKeyEvent         *xevent;
  NimfxEvent        *event;
  gboolean           retval;
  KeySym             keysym;

  ic = g_hash_table_lookup (xim->ics, GUINT_TO_POINTER (data->icid));
  if (ic == NULL)
    return 0;

  xevent = (XKeyEvent*) &(data->event);

  event = nimfx_event_new (NIMFX_EVENT_NOTHING);

  if (xevent->type == KeyPress)
    event->key.type = NIMFX_EVENT_KEY_PRESS;
  else
    event->key.type = NIMFX_EVENT_KEY_RELEASE;

  event->key.state = (NimfxModifierType) xevent->state;
  event->key.keyval = NIMFX_KEY_VoidSymbol;
  event->key.hardware_keycode = xevent->keycode;

  /* Keep raw modifiers: engines and keycode mapping expect Shift intact. */
  XkbLookupKeySym (xim->display,
                   event->key.hardware_keycode,
                   event->key.state,
                   NULL, &keysym);
  event->key.keyval = (guint) keysym;

  retval = nimfx_service_ic_filter_event (ic, event);
  nimfx_event_free (event);

  if (G_UNLIKELY (!retval))
    return xi18n_forwardEvent (xim, (XPointer) data);

  return 1;
}

static const gchar *
nimfx_xim_get_id (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (NIMFX_IS_SERVICE (service), NULL);

  return NIMFX_XIM (service)->id;
}

static int nimfx_xim_set_ic_focus (NimfxXim            *xim,
                                   IMChangeFocusStruct *data)
{
  NimfxServiceIC *ic;
  NimfxXimIC     *xic;

  ic  = g_hash_table_lookup (xim->ics, GUINT_TO_POINTER (data->icid));
  if (ic == NULL)
    return 0;
  xic = NIMFX_XIM_IC (ic);

  g_debug (G_STRLOC ": %s, icid = %d, connection id = %d",
           G_STRFUNC, data->icid, xic->icid);

  /* Set focus target before focus_in callbacks query it. */
  xim->last_focused_icid = xic->icid;
  nimfx_service_ic_focus_in (ic);

  if (xic->input_style & XIMPreeditNothing)
    nimfx_xim_ic_set_cursor_location (xic, -1, -1);

  return 1;
}

static int nimfx_xim_unset_ic_focus (NimfxXim            *xim,
                                     IMChangeFocusStruct *data)
{
  NimfxServiceIC *ic;
  ic = g_hash_table_lookup (xim->ics, GUINT_TO_POINTER (data->icid));
  if (ic == NULL)
    return 0;

  g_debug (G_STRLOC ": %s, icid = %d", G_STRFUNC, data->icid);

  nimfx_service_ic_focus_out (ic);

  return 1;
}

static int nimfx_xim_reset_ic (NimfxXim        *xim,
                               IMResetICStruct *data)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxServiceIC *ic;
  ic = g_hash_table_lookup (xim->ics, GUINT_TO_POINTER (data->icid));
  if (ic == NULL)
    return 0;
  nimfx_service_ic_reset (ic);

  return 1;
}

static gboolean
match_ic_connect_id (G_GNUC_UNUSED gpointer key,
                     gpointer              value,
                     gpointer              user_data)
{
  NimfxXimIC *xic = NIMFX_XIM_IC (value);
  guint16 connect_id = (guint16) GPOINTER_TO_UINT (user_data);

  return xic->connect_id == connect_id;
}

static int
nimfx_xim_close_im (NimfxXim      *xim,
                    IMCloseStruct *data)
{
  g_debug (G_STRLOC ": XIM_CLOSE: connect_id: %u", data->connect_id);

  g_hash_table_foreach_remove (xim->ics, match_ic_connect_id,
                               GUINT_TO_POINTER (data->connect_id));
  if (xim->last_focused_icid != 0 &&
      !g_hash_table_contains (xim->ics,
                              GUINT_TO_POINTER (xim->last_focused_icid)))
    xim->last_focused_icid = 0;

  return 1;
}
/* FIXME */
int
on_incoming_message (NimfxXim   *xim,
                     IMProtocol *data)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (data != NULL, True);

  int retval;

  switch (data->major_code)
  {
    case XIM_OPEN:
      g_debug (G_STRLOC ": XIM_OPEN: connect_id: %u", data->imopen.connect_id);
      retval = 1;
      break;
    case XIM_CLOSE:
      retval = nimfx_xim_close_im (xim, &data->imclose);
      break;
    case XIM_PREEDIT_START_REPLY:
      g_debug (G_STRLOC ": XIM_PREEDIT_START_REPLY");
      retval = 1;
      break;
    case XIM_CREATE_IC:
      retval = nimfx_xim_create_ic (xim, &data->changeic);
      break;
    case XIM_DESTROY_IC:
      retval = nimfx_xim_destroy_ic (xim, &data->destroyic);
      break;
    case XIM_SET_IC_VALUES:
      retval = nimfx_xim_set_ic_values (xim, &data->changeic);
      break;
    case XIM_GET_IC_VALUES:
      retval = nimfx_xim_get_ic_values (xim, &data->changeic);
      break;
    case XIM_FORWARD_EVENT:
      retval = nimfx_xim_forward_event (xim, &data->forwardevent);
      break;
    case XIM_SET_IC_FOCUS:
      retval = nimfx_xim_set_ic_focus (xim, &data->changefocus);
      break;
    case XIM_UNSET_IC_FOCUS:
      retval = nimfx_xim_unset_ic_focus (xim, &data->changefocus);
      break;
    case XIM_RESET_IC:
      retval = nimfx_xim_reset_ic (xim, &data->resetic);
      break;
    default:
      g_warning (G_STRLOC ": %s: major op code %d not handled", G_STRFUNC,
                 data->major_code);
      retval = 0;
      break;
  }

  return retval;
}

static int
on_xerror (Display     *display,
           XErrorEvent *error)
{
  gchar buf[64];

  XGetErrorText (display, error->error_code, buf, 63);

  g_warning (G_STRLOC ": %s: %s", G_STRFUNC, buf);
  g_warning ("type: %d",         error->type);
  g_warning ("display name: %s", DisplayString (error->display));
  g_warning ("serial: %lu",      error->serial);
  g_warning ("error_code: %d",   error->error_code);
  g_warning ("request_code: %d", error->request_code);
  g_warning ("minor_code: %d",   error->minor_code);
  g_warning ("resourceid: %lu",  error->resourceid);

  return 1;
}

typedef struct
{
  GSource   source;
  NimfxXim *xim;
  GPollFD   poll_fd;
} NimfxXEventSource;

static gboolean nimfx_xevent_source_prepare (GSource *source,
                                             gint    *timeout)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  Display *display = ((NimfxXEventSource *) source)->xim->display;
  *timeout = -1;
  return XPending (display) > 0;
}

static gboolean nimfx_xevent_source_check (GSource *source)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxXEventSource *display_source = (NimfxXEventSource *) source;

  if (display_source->poll_fd.revents & G_IO_IN)
    return XPending (display_source->xim->display) > 0;
  else
    return FALSE;
}

static gboolean
nimfx_xevent_source_dispatch (GSource     *source,
                              G_GNUC_UNUSED GSourceFunc  callback,
                              G_GNUC_UNUSED gpointer     user_data)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxXim *xim = ((NimfxXEventSource*) source)->xim;
  XEvent    event;

  while (XPending (xim->display) > 0)
  {
    XNextEvent (xim->display, &event);
    if (!XFilterEvent (&event, None))
    {
      switch (event.type)
      {
        case SelectionRequest:
          WaitXSelectionRequest (xim, &event);
          break;
        case ClientMessage:
          {
            XClientMessageEvent cme = *(XClientMessageEvent *) &event;

            if (cme.message_type == xim->_xconnect)
              ReadXConnectMessage (xim, (XClientMessageEvent *) &event);
            else if (cme.message_type == xim->_protocol)
              WaitXIMProtocol (xim, &event);
            else
              g_warning (G_STRLOC ": %s: ClientMessage type: %ld not handled",
                         G_STRFUNC, cme.message_type);
          }
          break;
        case MappingNotify:
          g_message (G_STRLOC ": %s: MappingNotify", G_STRFUNC);
          break;
        default:
          g_warning (G_STRLOC ": %s: event type: %d not filtered",
                     G_STRFUNC, event.type);
          break;
      }
    }
  }

  return TRUE;
}

static void nimfx_xevent_source_finalize (G_GNUC_UNUSED GSource *source)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

static GSourceFuncs event_funcs = {
  .prepare  = nimfx_xevent_source_prepare,
  .check    = nimfx_xevent_source_check,
  .dispatch = nimfx_xevent_source_dispatch,
  .finalize = nimfx_xevent_source_finalize,
};

static GSource *nimfx_xevent_source_new (NimfxXim *xim)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GSource *source;
  NimfxXEventSource *xevent_source;

  source = g_source_new (&event_funcs, sizeof (NimfxXEventSource));
  xevent_source = (NimfxXEventSource *) source;
  xevent_source->xim = xim;

  xevent_source->poll_fd.fd = ConnectionNumber (xevent_source->xim->display);
  xevent_source->poll_fd.events = G_IO_IN;
  g_source_add_poll (source, &xevent_source->poll_fd);

  g_source_set_priority (source, G_PRIORITY_DEFAULT);
  g_source_set_can_recurse (source, TRUE);

  return source;
}

static gboolean nimfx_xim_is_active (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return NIMFX_XIM (service)->active;
}

static gboolean nimfx_xim_start (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxXim *xim = NIMFX_XIM (service);

  if (xim->active)
    return TRUE;

  xim->display = XOpenDisplay (NULL);

  if (xim->display == NULL)
  {
    g_warning (G_STRLOC ": %s: Can't open display", G_STRFUNC);
    return FALSE;
  }

/*
 * https://www.x.org/releases/X11R7.7/doc/libX11/libX11/libX11.html
 * https://www.x.org/releases/X11R7.7/doc/libX11/XIM/xim.html
 *
 * The preedit category defines what type of support is provided by the input
 * method for preedit information.
 *
 * XIMPreeditArea      (as known as off-the-spot)
 *
 * The client application provides display windows for the pre-edit data to the
 * input method which displays into them directly.
 * If chosen, the input method would require the client to provide some area
 * values for it to do its preediting. Refer to XIC values XNArea and
 * XNAreaNeeded.
 *
 * XIMPreeditCallbacks (as known as on-the-spot)
 *
 * The client application is directed by the IM Server to display all pre-edit
 * data at the site of text insertion. The client registers callbacks invoked by
 * the input method during pre-editing.
 * If chosen, the input method would require the client to define the set of
 * preedit callbacks. Refer to XIC values XNPreeditStartCallback,
 * XNPreeditDoneCallback, XNPreeditDrawCallback, and XNPreeditCaretCallback.
 *
 * XIMPreeditPosition  (as known as over-the-spot)
 *
 * The input method displays pre-edit data in a window which it brings up
 * directly over the text insertion position.
 * If chosen, the input method would require the client to provide positional
 * values. Refer to XIC values XNSpotLocation and XNFocusWindow.
 *
 * XIMPreeditNothing   (as known as root-window)
 *
 * The input method displays all pre-edit data in a separate area of the screen
 * in a window specific to the input method.
 * If chosen, the input method can function without any preedit values.
 *
 * XIMPreeditNone      none
 *
 * The input method does not provide any preedit feedback. Any preedit value is
 * ignored. This style is mutually exclusive with the other preedit styles.
 *
 *
 * The status category defines what type of support is provided by the input
 * method for status information.
 *
 * XIMStatusArea
 *
 * The input method requires the client to provide some area values for it to do
 * its status feedback. See XNArea and XNAreaNeeded.
 *
 * XIMStatusCallbacks
 *
 * The input method requires the client to define the set of status callbacks,
 * XNStatusStartCallback, XNStatusDoneCallback, and XNStatusDrawCallback.
 *
 * XIMStatusNothing
 *
 * The input method can function without any status values.
 *
 * XIMStatusNone
 *
 * The input method does not provide any status feedback. If chosen, any status
 * value is ignored. This style is mutually exclusive with the other status
 * styles.
 */

  xim->im_styles.count_styles = 6;
  xim->im_styles.supported_styles = g_malloc (sizeof (XIMStyle) * xim->im_styles.count_styles);
  /* on-the-spot */
  xim->im_styles.supported_styles[0] = XIMPreeditCallbacks | XIMStatusNothing;
  xim->im_styles.supported_styles[1] = XIMPreeditCallbacks | XIMStatusNone;
  /* over-the-spot */
  xim->im_styles.supported_styles[2] = XIMPreeditPosition  | XIMStatusNothing;
  xim->im_styles.supported_styles[3] = XIMPreeditPosition  | XIMStatusNone;
  /* root-window */
  xim->im_styles.supported_styles[4] = XIMPreeditNothing   | XIMStatusNothing;
  xim->im_styles.supported_styles[5] = XIMPreeditNothing   | XIMStatusNone;

  xim->im_event_mask = KeyPressMask | KeyReleaseMask;

  XSetWindowAttributes attrs;

  attrs.event_mask = xim->im_event_mask;
  attrs.override_redirect = True;

  xim->im_window = XCreateWindow (xim->display, /* Display *display */
                                  DefaultRootWindow (xim->display),  /* Window parent */
                                  0, 0,         /* int x, y */
                                  1, 1,         /* unsigned int width, height */
                                  0,            /* unsigned int border_width */
                                  0,            /* int depth */
                                  InputOutput,  /* unsigned int class */
                                  CopyFromParent, /* Visual *visual */
                                  CWOverrideRedirect | CWEventMask, /* unsigned long valuemask */
                                  &attrs);      /* XSetWindowAttributes *attributes */

  if (G_BYTE_ORDER == G_LITTLE_ENDIAN)
      xim->byte_order = 'l';
  else
      xim->byte_order = 'B';

  _Xi18nInitAttrList  (xim);
  _Xi18nInitExtension (xim);

  if (!xi18n_openIM (xim, xim->im_window))
  {
    g_clear_pointer (&xim->im_styles.supported_styles, g_free);
    xim->im_styles.count_styles = 0;
    XDestroyWindow (xim->display, xim->im_window);
    XCloseDisplay  (xim->display);
    xim->im_window = 0;
    xim->display = NULL;
    g_warning (G_STRLOC ": %s: XIM is not started.", G_STRFUNC);

    return FALSE;
  }

  xim->xevent_source = nimfx_xevent_source_new (xim);
  g_source_attach (xim->xevent_source, NULL);
  XSetErrorHandler (on_xerror);

  xim->active = TRUE;

  return TRUE;
}

static void nimfx_xim_stop (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxXim *xim = NIMFX_XIM (service);

  if (!xim->active)
    return;

  if (xim->xevent_source)
  {
    g_source_destroy (xim->xevent_source);
    g_source_unref   (xim->xevent_source);
    xim->xevent_source = NULL;
  }

  if (xim->im_window)
  {
    XDestroyWindow (xim->display, xim->im_window);
    xim->im_window = 0;
  }

  g_clear_pointer (&xim->im_styles.supported_styles, g_free);
  xim->im_styles.count_styles = 0;

  xi18n_closeIM (xim);

  if (xim->display)
  {
    XCloseDisplay (xim->display);
    xim->display = NULL;
  }

  xim->active = FALSE;
}

static void
nimfx_xim_init (NimfxXim *xim)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  xim->id  = g_strdup ("nimfx-xim");
  xim->ics = g_hash_table_new_full (g_direct_hash, g_direct_equal, NULL,
                                    (GDestroyNotify) g_object_unref);
}

static void nimfx_xim_finalize (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxService *service = NIMFX_SERVICE (object);
  NimfxXim     *xim     = NIMFX_XIM (object);

  if (nimfx_xim_is_active (service))
    nimfx_xim_stop (service);

  g_hash_table_unref (xim->ics);
  g_free (xim->address.xim_attr);
  g_free (xim->address.xic_attr);
  g_free (xim->id);

  G_OBJECT_CLASS (nimfx_xim_parent_class)->finalize (object);
}

static void
nimfx_xim_class_init (NimfxXimClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GObjectClass      *object_class  = G_OBJECT_CLASS (class);
  NimfxServiceClass *service_class = NIMFX_SERVICE_CLASS (class);

  service_class->get_id              = nimfx_xim_get_id;
  service_class->start               = nimfx_xim_start;
  service_class->stop                = nimfx_xim_stop;
  service_class->is_active           = nimfx_xim_is_active;
  service_class->change_engine       = nimfx_xim_change_engine;
  service_class->change_engine_by_id = nimfx_xim_change_engine_by_id;

  object_class->finalize = nimfx_xim_finalize;
}

static void
nimfx_xim_class_finalize (G_GNUC_UNUSED NimfxXimClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

void module_register_type (GTypeModule *type_module)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimfx_xim_register_type (type_module);
}

GType module_get_type ()
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return nimfx_xim_get_type ();
}
