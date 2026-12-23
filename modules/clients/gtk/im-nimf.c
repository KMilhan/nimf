/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * im-nimf.c
 * This file is part of Nimf.
 *
 * Copyright (C) 2015-2019 Hodong Kim <cogniti@gmail.com>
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

#include "config.h"
#include "nimf-profile-private.h"
#include <gtk/gtk.h>
#include <gtk/gtkimmodule.h>
#include <glib/gi18n.h>
#include <nimf.h>
#include "nimf-gtk-preedit.h"
#include <X11/XKBlib.h>
#if GTK_CHECK_VERSION (3, 6, 0)
  #include <gdk/gdkx.h>
#endif


#define NIMF_GTK_TYPE_IM_CONTEXT  (nimf_gtk_im_context_get_type ())
#define NIMF_GTK_IM_CONTEXT(obj)  (G_TYPE_CHECK_INSTANCE_CAST ((obj), NIMF_GTK_TYPE_IM_CONTEXT, NimfGtkIMContext))
#define NIMF_GTK_IS_IM_CONTEXT(obj)  (G_TYPE_CHECK_INSTANCE_TYPE ((obj), NIMF_GTK_TYPE_IM_CONTEXT))

typedef struct _NimfGtkIMContext      NimfGtkIMContext;
typedef struct _NimfGtkIMContextClass NimfGtkIMContextClass;

struct _NimfGtkIMContext
{
  GtkIMContext  parent_instance;

  NimfIM       *im;
  GtkIMContext *simple;
  GdkWindow    *client_window;
  /* Root coordinates of client_window (0, 0). Reusing them skips an X round
   * trip while the geometry below stays the way GDK already tracks it. */
  GdkWindow    *cursor_window;
  gboolean      has_cursor_origin;
  gint          cursor_origin_x;
  gint          cursor_origin_y;
  /* Geometry GDK already knows about, taken together with the origin. A move
   * or a resize changes it, so the cached origin stops being usable. GDK keeps
   * these values in its own cache, so checking them costs no round trip. */
  GdkWindow    *cursor_toplevel;
  gint          cursor_rel_x;
  gint          cursor_rel_y;
  gint          cursor_ancestor_depth;
  gint          cursor_window_width;
  gint          cursor_window_height;
  gint          cursor_toplevel_x;
  gint          cursor_toplevel_y;
  gint          cursor_toplevel_width;
  gint          cursor_toplevel_height;
  GSettings    *settings;
  gboolean      is_reset_on_gdk_button_press_event;
  gboolean      is_hook_gdk_event_key;
  gboolean      has_focus;
  gboolean      has_event_filter;
  gboolean      is_destroying;
};

struct _NimfGtkIMContextClass
{
  GtkIMContextClass parent_class;
};

G_DEFINE_DYNAMIC_TYPE (NimfGtkIMContext, nimf_gtk_im_context, GTK_TYPE_IM_CONTEXT);

static NimfEvent *
translate_gdk_event_key (GdkEventKey *event)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfEvent *nimf_event = nimf_event_new (NIMF_EVENT_NOTHING);

  if (event->type == GDK_KEY_PRESS)
    nimf_event->key.type = NIMF_EVENT_KEY_PRESS;
  else
    nimf_event->key.type = NIMF_EVENT_KEY_RELEASE;

  nimf_event->key.state  = event->state;
  nimf_event->key.keyval = event->keyval;
  nimf_event->key.hardware_keycode = event->hardware_keycode;

  return nimf_event;
}

static NimfEvent *
translate_xkey_event (XEvent *xevent)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GdkKeymap *keymap = gdk_keymap_get_for_display (gdk_display_get_default ());

  NimfEvent *nimf_event = nimf_event_new (NIMF_EVENT_NOTHING);

  if (xevent->type == KeyPress)
    nimf_event->key.type = NIMF_EVENT_KEY_PRESS;
  else
    nimf_event->key.type = NIMF_EVENT_KEY_RELEASE;

  nimf_event->key.state = (NimfModifierType) xevent->xkey.state;

#if GTK_CHECK_VERSION (3, 6, 0)
  gint group = gdk_x11_keymap_get_group_for_state (keymap, xevent->xkey.state);
#else
  gint group = XkbGroupForCoreState (xevent->xkey.state);
#endif

  nimf_event->key.hardware_keycode = xevent->xkey.keycode;
  nimf_event->key.keyval = NIMF_KEY_VoidSymbol;

  /* Keep consumed modifiers in event->key.state: engines such as libhangul
   * and anthy read NIMF_SHIFT_MASK from state, matching translate_gdk_event_key. */
  gdk_keymap_translate_keyboard_state (keymap,
                                       nimf_event->key.hardware_keycode,
                                       nimf_event->key.state,
                                       group,
                                       &nimf_event->key.keyval,
                                       NULL, NULL, NULL);

  return nimf_event;
}

static gboolean
nimf_gtk_im_context_filter_keypress (GtkIMContext *context,
                                     GdkEventKey  *event)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  gboolean   retval;
  NimfEvent *nimf_event;

  nimf_event = translate_gdk_event_key (event);
  retval = nimf_im_filter_event (NIMF_GTK_IM_CONTEXT (context)->im, nimf_event);
  nimf_event_free (nimf_event);

  if (retval == FALSE)
    return gtk_im_context_filter_keypress (NIMF_GTK_IM_CONTEXT (context)->simple, event);

  return retval;
}

static void
nimf_gtk_im_context_reset (GtkIMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimf_im_reset (NIMF_GTK_IM_CONTEXT (context)->im);
  gtk_im_context_reset (NIMF_GTK_IM_CONTEXT (context)->simple);
}

static GdkFilterReturn
on_gdk_x_event (XEvent           *xevent,
                G_GNUC_UNUSED GdkEvent         *event,
                NimfGtkIMContext *context)
{
  g_debug (G_STRLOC ": %s: %p, %" G_GINT64_FORMAT, G_STRFUNC, context,
           g_get_real_time ());

  gboolean retval = FALSE;

  if (context->has_focus == FALSE || context->client_window == NULL)
    return GDK_FILTER_CONTINUE;

  switch (xevent->type)
  {
    case KeyPress:
    case KeyRelease:
      if (context->is_hook_gdk_event_key)
      {
        NimfEvent *nimf_event = translate_xkey_event (xevent);
        retval = nimf_im_filter_event (context->im, nimf_event);
        nimf_event_free (nimf_event);
      }
      break;
    case ButtonPress:
      if (context->is_reset_on_gdk_button_press_event)
        nimf_im_reset (context->im);
      break;
    default:
      break;
  }

  if (retval == FALSE)
    return GDK_FILTER_CONTINUE;
  else
    return GDK_FILTER_REMOVE;
}

static void
nimf_gtk_im_context_clear_cursor_origin (NimfGtkIMContext *context)
{
  g_clear_object (&context->cursor_window);
  context->has_cursor_origin = FALSE;
  context->cursor_toplevel = NULL;
}

/* Walk GDK's cached parent chain up to toplevel so moves or reparenting of
 * intermediate ancestor windows invalidate the cached root origin. */
static gboolean
nimf_gtk_im_context_get_relative_origin (GdkWindow *window,
                                         GdkWindow *toplevel,
                                         gint      *rel_x,
                                         gint      *rel_y,
                                         gint      *depth)
{
  gint sum_x = 0;
  gint sum_y = 0;
  gint steps = 0;
  GdkWindow *w = window;

  while (w != NULL && w != toplevel)
  {
    gint x = 0, y = 0;
    gdk_window_get_position (w, &x, &y);
    sum_x += x;
    sum_y += y;
    steps++;
    w = gdk_window_get_parent (w);
  }

  if (w != toplevel)
    return FALSE;

  *rel_x = sum_x;
  *rel_y = sum_y;
  *depth = steps;
  return TRUE;
}

/* The cached origin belongs to the window it was taken from. It stays usable
 * while the client window, its intermediate ancestors, and its toplevel keep
 * the geometry that GDK already tracks, so a move or resize forces a fresh
 * coordinate lookup. */
static gboolean
nimf_gtk_im_context_cursor_origin_is_usable (NimfGtkIMContext *context)
{
  GdkWindow *window = context->client_window;
  GdkWindow *toplevel = window ? gdk_window_get_toplevel (window) : NULL;
  gint rel_x, rel_y, depth, x, y;

  if (!context->has_cursor_origin || context->cursor_window != window ||
      context->cursor_toplevel != toplevel || !toplevel)
    return FALSE;

  if (!nimf_gtk_im_context_get_relative_origin (window, toplevel,
                                                &rel_x, &rel_y, &depth))
    return FALSE;

  if (context->cursor_rel_x != rel_x || context->cursor_rel_y != rel_y ||
      context->cursor_ancestor_depth != depth ||
      context->cursor_window_width  != gdk_window_get_width (window) ||
      context->cursor_window_height != gdk_window_get_height (window))
    return FALSE;

  gdk_window_get_position (toplevel, &x, &y);

  if (context->cursor_toplevel_x != x || context->cursor_toplevel_y != y ||
      context->cursor_toplevel_width  != gdk_window_get_width (toplevel) ||
      context->cursor_toplevel_height != gdk_window_get_height (toplevel))
    return FALSE;

  return TRUE;
}

static void
nimf_gtk_im_context_set_cursor_origin (NimfGtkIMContext *context,
                                       gint              origin_x,
                                       gint              origin_y)
{
  GdkWindow *window = context->client_window;
  GdkWindow *toplevel = window ? gdk_window_get_toplevel (window) : NULL;
  gint rel_x, rel_y, depth, x, y;

  if (!window || !toplevel ||
      !nimf_gtk_im_context_get_relative_origin (window, toplevel,
                                                &rel_x, &rel_y, &depth))
  {
    nimf_gtk_im_context_clear_cursor_origin (context);
    return;
  }

  if (context->cursor_window != context->client_window)
  {
    g_clear_object (&context->cursor_window);
    context->cursor_window = g_object_ref (context->client_window);
  }

  context->has_cursor_origin = TRUE;
  context->cursor_origin_x = origin_x;
  context->cursor_origin_y = origin_y;
  context->cursor_toplevel = toplevel;
  context->cursor_rel_x = rel_x;
  context->cursor_rel_y = rel_y;
  context->cursor_ancestor_depth = depth;
  context->cursor_window_width = gdk_window_get_width (window);
  context->cursor_window_height = gdk_window_get_height (window);

  gdk_window_get_position (toplevel, &x, &y);
  context->cursor_toplevel_x = x;
  context->cursor_toplevel_y = y;
  context->cursor_toplevel_width = gdk_window_get_width (toplevel);
  context->cursor_toplevel_height = gdk_window_get_height (toplevel);
}

static void
nimf_gtk_im_context_set_client_window (GtkIMContext *context,
                                       GdkWindow    *window)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfGtkIMContext *a_context = NIMF_GTK_IM_CONTEXT (context);

  if (a_context->client_window)
  {
    g_object_unref (a_context->client_window);
    a_context->client_window = NULL;
  }

  nimf_gtk_im_context_clear_cursor_origin (a_context);

  if (window)
    a_context->client_window = g_object_ref (window);
}

static void
nimf_gtk_im_context_get_preedit_string (GtkIMContext   *context,
                                        gchar         **str,
                                        PangoAttrList **attrs,
                                        gint           *cursor_pos)
{
  NIMF_PROFILE_SCOPE (NIMF_PROFILE_GTK_PREEDIT, 0);
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimf_gtk_get_preedit_string (NIMF_GTK_IM_CONTEXT (context)->im,
                               str, attrs, cursor_pos);
}

static void
nimf_gtk_im_context_focus_in (GtkIMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfGtkIMContext *a_context = NIMF_GTK_IM_CONTEXT (context);
  a_context->has_focus = TRUE;
  nimf_im_focus_in (a_context->im);
}

static void
nimf_gtk_im_context_focus_out (GtkIMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfGtkIMContext *a_context = NIMF_GTK_IM_CONTEXT (context);
  a_context->has_focus = FALSE;
  nimf_im_focus_out (a_context->im);
}

static void
nimf_gtk_im_context_set_cursor_location (GtkIMContext *context,
                                         GdkRectangle *area)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfGtkIMContext *nimf_context = NIMF_GTK_IM_CONTEXT (context);

  GdkRectangle root_area = *area;

  if (nimf_context->client_window)
  {
    NIMF_PROFILE_SCOPE (NIMF_PROFILE_GTK_CURSOR, 0);

    if (nimf_gtk_im_context_cursor_origin_is_usable (nimf_context))
    {
      root_area.x = nimf_context->cursor_origin_x + area->x;
      root_area.y = nimf_context->cursor_origin_y + area->y;
    }
    else
    {
      gint origin_x, origin_y;
      gdk_window_get_root_coords (nimf_context->client_window, 0, 0,
                                  &origin_x, &origin_y);
      nimf_gtk_im_context_set_cursor_origin (nimf_context, origin_x,
                                             origin_y);
      root_area.x = origin_x + area->x;
      root_area.y = origin_y + area->y;
    }
  }

  nimf_im_set_cursor_location (NIMF_GTK_IM_CONTEXT (context)->im,
                               (const NimfRectangle *) &root_area);
}

static void
nimf_gtk_im_context_set_use_preedit (GtkIMContext *context,
                                     gboolean      use_preedit)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimf_im_set_use_preedit (NIMF_GTK_IM_CONTEXT (context)->im, use_preedit);
}

static void
nimf_gtk_im_context_set_surrounding (GtkIMContext *context,
                                     const char   *text,
                                     gint          len,
                                     gint          cursor_index)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  gint safe_len = 0;
  gint cursor_chars = 0;

  if (!nimf_gtk_normalize_surrounding (text, len, cursor_index,
                                       &safe_len, &cursor_chars))
    return;

  nimf_im_set_surrounding (NIMF_GTK_IM_CONTEXT (context)->im,
                           text, safe_len, cursor_chars);
}

GtkIMContext *
nimf_gtk_im_context_new (void)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return g_object_new (NIMF_GTK_TYPE_IM_CONTEXT, NULL);
}

static void
on_commit (G_GNUC_UNUSED NimfIM           *im,
           const gchar      *text,
           NimfGtkIMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  /* Validate: Check if context is valid and not being destroyed */
  if (context == NULL || context->is_destroying)
    return;

  if (!NIMF_GTK_IS_IM_CONTEXT (context))
    return;

  g_signal_emit_by_name (context, "commit", text);
}

static gboolean
on_delete_surrounding (G_GNUC_UNUSED NimfIM           *im,
                       gint              offset,
                       gint              n_chars,
                       NimfGtkIMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  /* Validate: Check if context is valid and not being destroyed */
  if (context == NULL || context->is_destroying)
    return FALSE;

  if (!NIMF_GTK_IS_IM_CONTEXT (context))
    return FALSE;

  gboolean retval;
  g_signal_emit_by_name (context,
                         "delete-surrounding", offset, n_chars, &retval);
  return retval;
}

static void
on_preedit_changed (G_GNUC_UNUSED NimfIM           *im,
                    NimfGtkIMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  /* Validate: Check if context is valid and not being destroyed */
  if (context == NULL || context->is_destroying)
    return;

  if (!NIMF_GTK_IS_IM_CONTEXT (context))
    return;

  g_signal_emit_by_name (context, "preedit-changed");
}

static void
on_preedit_end (G_GNUC_UNUSED NimfIM           *im,
                NimfGtkIMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  /* Validate: Check if context is valid and not being destroyed */
  if (context == NULL || context->is_destroying)
    return;

  if (!NIMF_GTK_IS_IM_CONTEXT (context))
    return;

  g_signal_emit_by_name (context, "preedit-end");
}

static void
on_preedit_start (G_GNUC_UNUSED NimfIM           *im,
                  NimfGtkIMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  /* Validate: Check if context is valid and not being destroyed */
  if (context == NULL || context->is_destroying)
    return;

  if (!NIMF_GTK_IS_IM_CONTEXT (context))
    return;

  g_signal_emit_by_name (context, "preedit-start");
}

static gboolean
on_retrieve_surrounding (G_GNUC_UNUSED NimfIM           *im,
                         NimfGtkIMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  /* Validate: Check if context is valid and not being destroyed */
  if (context == NULL || context->is_destroying)
    return FALSE;

  if (!NIMF_GTK_IS_IM_CONTEXT (context))
    return FALSE;

  gboolean retval;
  g_signal_emit_by_name (context, "retrieve-surrounding", &retval);

  return retval;
}

static void
on_beep (G_GNUC_UNUSED NimfIM           *im,
         NimfGtkIMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  /* Validate: Check if context is valid and not being destroyed */
  if (context == NULL || context->is_destroying)
    return;

  if (!NIMF_GTK_IS_IM_CONTEXT (context))
    return;

  gdk_display_beep (gdk_display_get_default ());
}

static void
nimf_gtk_im_context_update_event_filter (NimfGtkIMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (context->is_reset_on_gdk_button_press_event ||
      context->is_hook_gdk_event_key)
  {
    if (context->has_event_filter == FALSE)
    {
      context->has_event_filter = TRUE;
      gdk_window_add_filter (NULL, (GdkFilterFunc) on_gdk_x_event, context);
    }
  }
  else
  {
    if (context->has_event_filter == TRUE)
    {
      context->has_event_filter = FALSE;
      gdk_window_remove_filter (NULL, (GdkFilterFunc) on_gdk_x_event, context);
    }
  }
}

static void
on_changed_reset_on_gdk_button_press_event (G_GNUC_UNUSED GSettings        *settings,
                                            gchar            *key,
                                            NimfGtkIMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  context->is_reset_on_gdk_button_press_event =
    g_settings_get_boolean (context->settings, key);

  nimf_gtk_im_context_update_event_filter (context);
}

static void
on_changed_hook_gdk_event_key (G_GNUC_UNUSED GSettings        *settings,
                               gchar            *key,
                               NimfGtkIMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  context->is_hook_gdk_event_key =
    g_settings_get_boolean (context->settings, key);

  nimf_gtk_im_context_update_event_filter (context);
}

static void
nimf_gtk_im_context_init (NimfGtkIMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  context->is_destroying = FALSE;

  context->im = nimf_im_new ();
  context->simple = gtk_im_context_simple_new ();

  g_signal_connect (context->im, "commit",
                    G_CALLBACK (on_commit), context);
  g_signal_connect (context->im, "delete-surrounding",
                    G_CALLBACK (on_delete_surrounding), context);
  g_signal_connect (context->im, "preedit-changed",
                    G_CALLBACK (on_preedit_changed), context);
  g_signal_connect (context->im, "preedit-end",
                    G_CALLBACK (on_preedit_end), context);
  g_signal_connect (context->im, "preedit-start",
                    G_CALLBACK (on_preedit_start), context);
  g_signal_connect (context->im, "retrieve-surrounding",
                    G_CALLBACK (on_retrieve_surrounding), context);
  g_signal_connect (context->im, "beep",
                    G_CALLBACK (on_beep), context);

  g_signal_connect (context->simple, "commit",
                    G_CALLBACK (on_commit), context);
  g_signal_connect (context->simple, "delete-surrounding",
                    G_CALLBACK (on_delete_surrounding), context);
  g_signal_connect (context->simple, "preedit-changed",
                    G_CALLBACK (on_preedit_changed), context);
  g_signal_connect (context->simple, "preedit-end",
                    G_CALLBACK (on_preedit_end), context);
  g_signal_connect (context->simple, "preedit-start",
                    G_CALLBACK (on_preedit_start), context);
  g_signal_connect (context->simple, "retrieve-surrounding",
                    G_CALLBACK (on_retrieve_surrounding), context);

  context->settings = g_settings_new ("org.nimf.clients.gtk");

  context->is_reset_on_gdk_button_press_event =
    g_settings_get_boolean (context->settings,
                            "reset-on-gdk-button-press-event");

  context->is_hook_gdk_event_key =
    g_settings_get_boolean (context->settings, "hook-gdk-event-key");

  nimf_gtk_im_context_update_event_filter (context);

  g_signal_connect (context->settings,
                    "changed::reset-on-gdk-button-press-event",
                    G_CALLBACK (on_changed_reset_on_gdk_button_press_event),
                    context);
  g_signal_connect (context->settings, "changed::hook-gdk-event-key",
                    G_CALLBACK (on_changed_hook_gdk_event_key), context);
}

static void
nimf_gtk_im_context_dispose (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfGtkIMContext *context = NIMF_GTK_IM_CONTEXT (object);

  /* STEP 1: Mark as destroying */
  context->is_destroying = TRUE;

  /* STEP 2: Disconnect all signals */
  if (context->im)
    g_signal_handlers_disconnect_by_data (context->im, context);

  if (context->simple)
    g_signal_handlers_disconnect_by_data (context->simple, context);

  if (context->settings)
    g_signal_handlers_disconnect_by_data (context->settings, context);

  /* STEP 3: Remove event filter */
  if (context->has_event_filter)
  {
    gdk_window_remove_filter (NULL, (GdkFilterFunc) on_gdk_x_event, context);
    context->has_event_filter = FALSE;
  }

  /* STEP 5: Clean up resources */
  g_clear_object (&context->im);
  g_clear_object (&context->simple);
  g_clear_object (&context->settings);

  g_clear_object (&context->cursor_window);
  g_clear_object (&context->client_window);

  /* STEP 6: Chain up to parent */
  G_OBJECT_CLASS (nimf_gtk_im_context_parent_class)->dispose (object);
}

static void
nimf_gtk_im_context_class_init (NimfGtkIMContextClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GObjectClass *object_class = G_OBJECT_CLASS (class);
  GtkIMContextClass *im_context_class = GTK_IM_CONTEXT_CLASS (class);

  im_context_class->set_client_window   = nimf_gtk_im_context_set_client_window;
  im_context_class->get_preedit_string  = nimf_gtk_im_context_get_preedit_string;
  im_context_class->filter_keypress     = nimf_gtk_im_context_filter_keypress;
  im_context_class->focus_in            = nimf_gtk_im_context_focus_in;
  im_context_class->focus_out           = nimf_gtk_im_context_focus_out;
  im_context_class->reset               = nimf_gtk_im_context_reset;
  im_context_class->set_cursor_location = nimf_gtk_im_context_set_cursor_location;
  im_context_class->set_use_preedit     = nimf_gtk_im_context_set_use_preedit;
  im_context_class->set_surrounding     = nimf_gtk_im_context_set_surrounding;

  object_class->dispose = nimf_gtk_im_context_dispose;
}

static void
nimf_gtk_im_context_class_finalize (G_GNUC_UNUSED NimfGtkIMContextClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

static const GtkIMContextInfo nimf_info = {
  PACKAGE,          /* ID */
  N_("Nimf"),       /* Human readable name */
  GETTEXT_PACKAGE,  /* Translation domain */
  NIMF_LOCALE_DIR,  /* Directory for bindtextdomain */
  "ko:ja:zh"        /* Languages for which this module is the default */
};

static const GtkIMContextInfo *info_list[] = {
  &nimf_info
};

G_MODULE_EXPORT void im_module_init (GTypeModule *type_module)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimf_gtk_im_context_register_type (type_module);
}

G_MODULE_EXPORT void im_module_exit (void)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

G_MODULE_EXPORT void im_module_list (const GtkIMContextInfo ***contexts,
                                     int                      *n_contexts)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  *contexts = info_list;
  *n_contexts = G_N_ELEMENTS (info_list);
}

G_MODULE_EXPORT GtkIMContext *im_module_create (const gchar *context_id)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (g_strcmp0 (context_id, PACKAGE) == 0)
    return nimf_gtk_im_context_new ();
  else
    return NULL;
}
