/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * im-nimfx-gtk4-new.c
 * This file is part of Nimfx.
 *
 * Copyright (C) 2019-2025 Kevin Kim at HamoniKR <chaeya@gmail.com>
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

#include "config.h"
#include "nimfx-profile-private.h"
#include <gtk/gtk.h>
#include <glib/gi18n.h>
#include <nimfx.h>
#include <gio/gio.h>
#include "nimfx-gtk-preedit.h"
#include "nimfx-gtk-terminal.h"

#if defined(GDK_WINDOWING_X11) && defined(HAVE_GTK4_X11)
#include <gdk/x11/gdkx.h>
#endif

#define NIMFX_GTK4_TYPE_IM_CONTEXT  (nimfx_gtk4_im_context_get_type ())
#define NIMFX_GTK4_IM_CONTEXT(obj)  (G_TYPE_CHECK_INSTANCE_CAST ((obj), NIMFX_GTK4_TYPE_IM_CONTEXT, NimfxGtk4IMContext))
#define NIMFX_GTK4_IM_CONTEXT_CLASS(klass)  (G_TYPE_CHECK_CLASS_CAST ((klass), NIMFX_GTK4_TYPE_IM_CONTEXT, NimfxGtk4IMContextClass))
#define NIMFX_GTK4_IS_IM_CONTEXT(obj)  (G_TYPE_CHECK_INSTANCE_TYPE ((obj), NIMFX_GTK4_TYPE_IM_CONTEXT))
#define NIMFX_GTK4_IS_IM_CONTEXT_CLASS(klass)  (G_TYPE_CHECK_CLASS_TYPE ((klass), NIMFX_GTK4_TYPE_IM_CONTEXT))

/* GTK4 tracks no surface position and a window move reaches neither the widget
 * nor GdkSurface, so a cached root origin cannot prove itself fresh. It expires
 * after this many microseconds, which bounds how long a moved window keeps a
 * stale candidate position. */
#define NIMFX_GTK4_CURSOR_BASE_TTL_US 250000

typedef struct _NimfxGtk4IMContext      NimfxGtk4IMContext;
typedef struct _NimfxGtk4IMContextClass NimfxGtk4IMContextClass;

struct _NimfxGtk4IMContext
{
  GtkIMContext  parent_instance;

  NimfxIM      *im;
  GtkIMContext *simple;
  GtkWidget    *client_widget;
  GdkSurface   *client_surface;
  gulong        realize_handler;
  gulong        unrealize_handler;
  gulong        notify_root_handler;
  /* Root coordinates of a surface combined with its surface transform and the
   * time they were taken. Reusing them skips an X round trip while the same
   * surface keeps its scale factor and size, and while the entry is new. */
  GdkSurface   *cursor_surface;
  gboolean      has_cursor_base;
  gdouble       cursor_base_x;
  gdouble       cursor_base_y;
  gint          cursor_scale;
  gdouble       cursor_transform_x;
  gdouble       cursor_transform_y;
  gint          cursor_surface_width;
  gint          cursor_surface_height;
  gint64        cursor_base_time;
  GtkEventController *key_controller;
  NimfxGtkEventDedup  unhandled_event;
  gboolean      has_focus;
  gboolean      is_destroying;
};

struct _NimfxGtk4IMContextClass
{
  GtkIMContextClass parent_class;
};

G_DEFINE_DYNAMIC_TYPE (NimfxGtk4IMContext, nimfx_gtk4_im_context, GTK_TYPE_IM_CONTEXT)

/* Signal handlers */
static void
on_commit (G_GNUC_UNUSED NimfxIM *im, const gchar *text, NimfxGtk4IMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  /* Validate: Check if context is valid and not being destroyed */
  if (context == NULL || context->is_destroying)
    return;

  if (!NIMFX_GTK4_IS_IM_CONTEXT (context))
    return;

  g_signal_emit_by_name (context, "commit", text);
}

static void
on_preedit_start (G_GNUC_UNUSED NimfxIM *im, NimfxGtk4IMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  /* Validate: Check if context is valid and not being destroyed */
  if (context == NULL || context->is_destroying)
    return;

  if (!NIMFX_GTK4_IS_IM_CONTEXT (context))
    return;

  g_signal_emit_by_name (context, "preedit-start");
}

static void
on_preedit_end (G_GNUC_UNUSED NimfxIM *im, NimfxGtk4IMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  /* Validate: Check if context is valid and not being destroyed */
  if (context == NULL || context->is_destroying)
    return;

  if (!NIMFX_GTK4_IS_IM_CONTEXT (context))
    return;

  g_signal_emit_by_name (context, "preedit-end");
}

static void
on_preedit_changed (G_GNUC_UNUSED NimfxIM *im, NimfxGtk4IMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  /* Validate: Check if context is valid and not being destroyed */
  if (context == NULL || context->is_destroying)
    return;

  if (!NIMFX_GTK4_IS_IM_CONTEXT (context))
    return;

  g_signal_emit_by_name (context, "preedit-changed");
}

static gboolean
on_retrieve_surrounding (G_GNUC_UNUSED NimfxIM *im, NimfxGtk4IMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (!NIMFX_GTK4_IS_IM_CONTEXT (context) || context->is_destroying)
    return FALSE;

  gboolean retval = FALSE;
  g_signal_emit_by_name (context, "retrieve-surrounding", &retval);

  return retval;
}

static gboolean
on_delete_surrounding (G_GNUC_UNUSED NimfxIM *im, gint offset, gint n_chars, NimfxGtk4IMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (!NIMFX_GTK4_IS_IM_CONTEXT (context) || context->is_destroying)
    return FALSE;

  gboolean retval = FALSE;
  g_signal_emit_by_name (context, "delete-surrounding", offset, n_chars, &retval);

  return retval;
}

static void
on_beep (G_GNUC_UNUSED NimfxIM *im, NimfxGtk4IMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  /* Validate: Check if context is valid and not being destroyed */
  if (context == NULL || context->is_destroying)
    return;

  if (!NIMFX_GTK4_IS_IM_CONTEXT (context))
    return;

  gdk_display_beep (gdk_display_get_default ());
}

/* Key event handling */
static NimfxEvent *
translate_gdk_event_key (GdkEvent *event)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxEvent *nimfx_event = nimfx_event_new (NIMFX_EVENT_NOTHING);

  if (gdk_event_get_event_type (event) == GDK_KEY_PRESS)
    nimfx_event->key.type = NIMFX_EVENT_KEY_PRESS;
  else
    nimfx_event->key.type = NIMFX_EVENT_KEY_RELEASE;

  nimfx_event->key.state = gdk_event_get_modifier_state (event);
  nimfx_event->key.keyval = gdk_key_event_get_keyval (event);
  nimfx_event->key.hardware_keycode = gdk_key_event_get_keycode (event);

  return nimfx_event;
}

static void
nimfx_gtk4_im_context_clear_unhandled_event (NimfxGtk4IMContext *context)
{
  GdkEvent *prev = nimfx_gtk_event_dedup_replace (&context->unhandled_event, NULL);
  if (prev)
    gdk_event_unref (prev);
}

static void
nimfx_gtk4_im_context_set_unhandled_event (NimfxGtk4IMContext *context,
                                           GdkEvent           *event)
{
  GdkEvent *prev = nimfx_gtk_event_dedup_replace (&context->unhandled_event,
                                                  gdk_event_ref (event));
  if (prev)
    gdk_event_unref (prev);
}

static gboolean
nimfx_gtk4_im_context_is_password (NimfxGtk4IMContext *context)
{
  GtkInputPurpose purpose;

  g_object_get (context, "input-purpose", &purpose, NULL);
  if (purpose == GTK_INPUT_PURPOSE_PASSWORD || purpose == GTK_INPUT_PURPOSE_PIN)
    return TRUE;

  /* Many programs hide the text of an entry without setting its purpose. */
  if (GTK_IS_TEXT (context->client_widget))
    return !gtk_text_get_visibility (GTK_TEXT (context->client_widget));

  return nimfx_gtk_terminal_reads_password (context->client_widget);
}

/* Runs before each key too, because an entry or a terminal can start to take a
 * password while it has the focus. The caller keeps a reference to the context,
 * since the request can run signal handlers. */
static void
nimfx_gtk4_im_context_update_password_mode (NimfxGtk4IMContext *context)
{
  if (context->im && context->has_focus)
    nimfx_im_set_password_mode (context->im,
                                nimfx_gtk4_im_context_is_password (context));
}

static gboolean
nimfx_gtk4_im_context_dispatch_event (NimfxGtk4IMContext *context,
                                      GdkEvent           *event,
                                      gboolean            from_capture)
{
  if (!context->im || !event || context->is_destroying)
    return FALSE;

  GdkEventType event_type = gdk_event_get_event_type (event);
  if (event_type != GDK_KEY_PRESS && event_type != GDK_KEY_RELEASE)
    return FALSE;

  g_debug ("GTK4 IM: type=%d, keyval=%u, keycode=%u, state=%u",
           event_type,
           gdk_key_event_get_keyval (event),
           gdk_key_event_get_keycode (event),
           gdk_event_get_modifier_state (event));

  g_autoptr(GObject) self_ref = g_object_ref (G_OBJECT (context));
  nimfx_gtk4_im_context_update_password_mode (context);
  if (context->is_destroying)
    return FALSE;

  NimfxEvent *nimfx_event = translate_gdk_event_key (event);
  gboolean retval = nimfx_im_filter_event (context->im, nimfx_event);
  nimfx_event_free (nimfx_event);

  g_debug ("GTK4 IM: nimfx_im_filter_event returned %s", retval ? "TRUE" : "FALSE");

  if (context->is_destroying)
    return retval;

  /* Delegate unhandled keys to GtkIMContextSimple for ASCII, dead keys,
   * and compose sequences without bypassing modifier shortcuts. */
  if (!retval && context->simple)
  {
    retval = gtk_im_context_filter_keypress (context->simple, event);
    g_debug ("GTK4 IM: fallback simple->filter_keypress returned %s",
             retval ? "TRUE" : "FALSE");
  }

  if (context->is_destroying)
    return retval;

  if (from_capture)
  {
    if (!retval && context->has_focus)
      nimfx_gtk4_im_context_set_unhandled_event (context, event);
    else
      nimfx_gtk4_im_context_clear_unhandled_event (context);
  }

  return retval;
}

static gboolean
on_key_pressed (GtkEventControllerKey *controller,
                G_GNUC_UNUSED guint                  keyval,
                G_GNUC_UNUSED guint                  keycode,
                G_GNUC_UNUSED GdkModifierType        state,
                NimfxGtk4IMContext     *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (!context->has_focus || !context->im || context->is_destroying)
    return FALSE;

  GdkEvent *event = gtk_event_controller_get_current_event (GTK_EVENT_CONTROLLER (controller));
  return nimfx_gtk4_im_context_dispatch_event (context, event, TRUE);
}

static gboolean
on_key_released (GtkEventControllerKey *controller,
                 G_GNUC_UNUSED guint                  keyval,
                 G_GNUC_UNUSED guint                  keycode,
                 G_GNUC_UNUSED GdkModifierType        state,
                 NimfxGtk4IMContext     *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (!context->has_focus || !context->im || context->is_destroying)
    return FALSE;

  GdkEvent *event = gtk_event_controller_get_current_event (GTK_EVENT_CONTROLLER (controller));
  return nimfx_gtk4_im_context_dispatch_event (context, event, TRUE);
}

/* IM Context method implementations */
#if defined(GDK_WINDOWING_X11) && defined(HAVE_GTK4_X11)
static void
nimfx_gtk4_im_context_clear_cursor_base (NimfxGtk4IMContext *context)
{
  g_clear_object (&context->cursor_surface);
  context->has_cursor_base = FALSE;
  context->cursor_base_x = 0;
  context->cursor_base_y = 0;
}

static gboolean
nimfx_gtk4_im_context_cursor_base_is_usable (NimfxGtk4IMContext *context,
                                             GdkSurface         *surface,
                                             gint                scale,
                                             gdouble             transform_x,
                                             gdouble             transform_y)
{
  return context->has_cursor_base &&
         g_get_monotonic_time () - context->cursor_base_time < NIMFX_GTK4_CURSOR_BASE_TTL_US &&
         context->cursor_surface == surface &&
         context->cursor_scale == scale &&
         context->cursor_transform_x == transform_x &&
         context->cursor_transform_y == transform_y &&
         context->cursor_surface_width  == gdk_surface_get_width (surface) &&
         context->cursor_surface_height == gdk_surface_get_height (surface);
}

static void
nimfx_gtk4_im_context_set_cursor_base (NimfxGtk4IMContext *context,
                                       GdkSurface         *surface,
                                       gint                scale,
                                       gdouble             transform_x,
                                       gdouble             transform_y,
                                       gint                root_x,
                                       gint                root_y)
{
  if (context->cursor_surface != surface)
  {
    g_clear_object (&context->cursor_surface);
    if (surface)
      context->cursor_surface = g_object_ref (surface);
  }

  context->has_cursor_base = TRUE;
  context->cursor_base_time = g_get_monotonic_time ();
  context->cursor_scale = scale;
  context->cursor_transform_x = transform_x;
  context->cursor_transform_y = transform_y;
  context->cursor_surface_width = gdk_surface_get_width (surface);
  context->cursor_surface_height = gdk_surface_get_height (surface);
  gdouble scale_factor = scale > 0 ? (gdouble) scale : 1.0;
  context->cursor_base_x = (gdouble) root_x / scale_factor + transform_x;
  context->cursor_base_y = (gdouble) root_y / scale_factor + transform_y;
}
#endif

static void
nimfx_gtk4_im_context_update_surface (NimfxGtk4IMContext *context)
{
  GtkNative *native = context->client_widget
                        ? gtk_widget_get_native (context->client_widget)
                        : NULL;
  GdkSurface *surface = native ? gtk_native_get_surface (native) : NULL;

  if (context->client_surface == surface)
    return;

  g_clear_object (&context->client_surface);
  if (surface)
    context->client_surface = g_object_ref (surface);

#if defined(GDK_WINDOWING_X11) && defined(HAVE_GTK4_X11)
  nimfx_gtk4_im_context_clear_cursor_base (context);
#endif
}

static void
on_client_widget_realize (G_GNUC_UNUSED GtkWidget *widget,
                          NimfxGtk4IMContext      *context)
{
  nimfx_gtk4_im_context_update_surface (context);
}

static void
on_client_widget_unrealize (G_GNUC_UNUSED GtkWidget *widget,
                            NimfxGtk4IMContext      *context)
{
  g_clear_object (&context->client_surface);
#if defined(GDK_WINDOWING_X11) && defined(HAVE_GTK4_X11)
  nimfx_gtk4_im_context_clear_cursor_base (context);
#endif
}

static void
on_client_widget_notify_root (G_GNUC_UNUSED GObject    *object,
                              G_GNUC_UNUSED GParamSpec *pspec,
                              NimfxGtk4IMContext       *context)
{
  nimfx_gtk4_im_context_update_surface (context);
}

static void
nimfx_gtk4_im_context_disconnect_client_widget (NimfxGtk4IMContext *context)
{
  if (context->client_widget)
  {
    if (context->realize_handler)
      g_signal_handler_disconnect (context->client_widget,
                                   context->realize_handler);
    if (context->unrealize_handler)
      g_signal_handler_disconnect (context->client_widget,
                                   context->unrealize_handler);
    if (context->notify_root_handler)
      g_signal_handler_disconnect (context->client_widget,
                                   context->notify_root_handler);
    g_object_remove_weak_pointer (G_OBJECT (context->client_widget),
                                  (gpointer *) &context->client_widget);
    context->client_widget = NULL;
  }

  context->realize_handler = 0;
  context->unrealize_handler = 0;
  context->notify_root_handler = 0;
}

static void
nimfx_gtk4_im_context_set_client_widget (GtkIMContext *context, GtkWidget *widget)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxGtk4IMContext *nimfx_context = NIMFX_GTK4_IM_CONTEXT (context);

  nimfx_gtk4_im_context_clear_unhandled_event (nimfx_context);
  nimfx_gtk4_im_context_disconnect_client_widget (nimfx_context);
  nimfx_context->client_widget = widget;
  if (widget)
    g_object_add_weak_pointer (G_OBJECT (widget),
                               (gpointer *) &nimfx_context->client_widget);

  /* Clean up previous resources */
  g_clear_object (&nimfx_context->client_surface);

#if defined(GDK_WINDOWING_X11) && defined(HAVE_GTK4_X11)
  nimfx_gtk4_im_context_clear_cursor_base (nimfx_context);
#endif

  if (nimfx_context->key_controller)
  {
    GtkWidget *old_widget = gtk_event_controller_get_widget (nimfx_context->key_controller);
    if (old_widget)
      gtk_widget_remove_controller (old_widget, nimfx_context->key_controller);
    g_clear_weak_pointer (&nimfx_context->key_controller);
  }

  /* Always forward client widget updates, including NULL cleanup and
   * widgets attached before realization. */
  if (nimfx_context->simple)
    gtk_im_context_set_client_widget (nimfx_context->simple, widget);

  if (widget)
  {
    nimfx_context->realize_handler =
      g_signal_connect (widget, "realize",
                        G_CALLBACK (on_client_widget_realize), nimfx_context);
    nimfx_context->unrealize_handler =
      g_signal_connect (widget, "unrealize",
                        G_CALLBACK (on_client_widget_unrealize), nimfx_context);
    nimfx_context->notify_root_handler =
      g_signal_connect (widget, "notify::root",
                        G_CALLBACK (on_client_widget_notify_root), nimfx_context);

    nimfx_context->key_controller = gtk_event_controller_key_new ();
    /* Ensure IM gets key events before app-level handlers that may capture Enter */
    gtk_event_controller_set_propagation_phase (nimfx_context->key_controller, GTK_PHASE_CAPTURE);
    gtk_widget_add_controller (widget, nimfx_context->key_controller);
    g_object_add_weak_pointer (G_OBJECT (nimfx_context->key_controller),
                               (gpointer *) &nimfx_context->key_controller);

    g_signal_connect (nimfx_context->key_controller, "key-pressed",
                      G_CALLBACK (on_key_pressed), nimfx_context);
    g_signal_connect (nimfx_context->key_controller, "key-released",
                      G_CALLBACK (on_key_released), nimfx_context);

    nimfx_gtk4_im_context_update_surface (nimfx_context);
  }

  /* Chain up to parent */
  if (GTK_IM_CONTEXT_CLASS (nimfx_gtk4_im_context_parent_class)->set_client_widget)
    GTK_IM_CONTEXT_CLASS (nimfx_gtk4_im_context_parent_class)->set_client_widget (context, widget);
}

static void
nimfx_gtk4_im_context_get_preedit_string (GtkIMContext   *context,
                                          gchar         **str,
                                          PangoAttrList **attrs,
                                          gint           *cursor_pos)
{
  NIMFX_PROFILE_SCOPE (NIMFX_PROFILE_GTK_PREEDIT, 0);
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxGtk4IMContext *nimfx_context = NIMFX_GTK4_IM_CONTEXT (context);

  nimfx_gtk_get_preedit_string (nimfx_context->im, str, attrs, cursor_pos);
}

static gboolean
nimfx_gtk4_im_context_filter_keypress (GtkIMContext *context, GdkEvent *event)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxGtk4IMContext *nimfx_context = NIMFX_GTK4_IM_CONTEXT (context);

  if (!nimfx_context->im || !event || nimfx_context->is_destroying)
    return FALSE;

  GdkEvent *matched =
    nimfx_gtk_event_dedup_take_match (&nimfx_context->unhandled_event, event);
  if (matched)
  {
    gdk_event_unref (matched);
    return FALSE;
  }

  nimfx_gtk4_im_context_clear_unhandled_event (nimfx_context);
  return nimfx_gtk4_im_context_dispatch_event (nimfx_context, event, FALSE);
}

static void
nimfx_gtk4_im_context_focus_in (GtkIMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxGtk4IMContext *nimfx_context = NIMFX_GTK4_IM_CONTEXT (context);

  g_autoptr(GObject) retained = g_object_ref (G_OBJECT (context));
  nimfx_context->has_focus = TRUE;
  nimfx_gtk4_im_context_update_password_mode (nimfx_context);
  /* A signal handler can take the focus away during the request. */
  if (!nimfx_context->has_focus || nimfx_context->is_destroying)
    return;

  if (nimfx_context->im)
    nimfx_im_focus_in (nimfx_context->im);
  if (nimfx_context->simple)
    gtk_im_context_focus_in (nimfx_context->simple);
}

static void
nimfx_gtk4_im_context_focus_out (GtkIMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxGtk4IMContext *nimfx_context = NIMFX_GTK4_IM_CONTEXT (context);

  nimfx_context->has_focus = FALSE;
  nimfx_gtk4_im_context_clear_unhandled_event (nimfx_context);
  if (nimfx_context->im)
    nimfx_im_focus_out (nimfx_context->im);
  if (nimfx_context->simple)
    gtk_im_context_focus_out (nimfx_context->simple);
}

static void
nimfx_gtk4_im_context_reset (GtkIMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxGtk4IMContext *nimfx_context = NIMFX_GTK4_IM_CONTEXT (context);

  if (nimfx_context->im)
    nimfx_im_reset (nimfx_context->im);
  if (nimfx_context->simple)
    gtk_im_context_reset (nimfx_context->simple);
}

static gboolean
nimfx_gtk4_im_context_get_root_cursor (NimfxGtk4IMContext *context,
                                       NimfxRectangle     *area)
{
#if defined(GDK_WINDOWING_X11) && defined(HAVE_GTK4_X11)
  int scale, root_x, root_y;
  Window child;
  GtkWidget *widget = context->client_widget;
  GtkNative *native = widget ? gtk_widget_get_native (widget) : NULL;
  GdkSurface *surface = native ? gtk_native_get_surface (native) : NULL;
  graphene_point_t point = {area->x, area->y};
  graphene_point_t native_point;
  double surface_x, surface_y;

  if (!surface || !GDK_IS_X11_SURFACE (surface) ||
      gdk_surface_is_destroyed (surface) ||
      !gtk_widget_compute_point (widget, GTK_WIDGET (native), &point, &native_point))
    return FALSE;

  scale = gdk_surface_get_scale_factor (surface);
  gtk_native_get_surface_transform (native, &surface_x, &surface_y);

  if (nimfx_gtk4_im_context_cursor_base_is_usable (context, surface, scale,
                                                   surface_x, surface_y))
  {
    area->x = context->cursor_base_x + native_point.x;
    area->y = context->cursor_base_y + native_point.y;
    return TRUE;
  }

  GdkDisplay *display = gdk_surface_get_display (surface);
  G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  /* GTK4 has no supported X11 handle, and the X11 path needs the surface XID. */
  Display *xdisplay = gdk_x11_display_get_xdisplay (display);
  if (!XTranslateCoordinates (xdisplay, gdk_x11_surface_get_xid (surface),
                              DefaultRootWindow (xdisplay), 0, 0,
                              &root_x, &root_y, &child))
    return FALSE;
  G_GNUC_END_IGNORE_DEPRECATIONS

  /* The candidate service uses logical screen coordinates, as GTK3 does. */
  nimfx_gtk4_im_context_set_cursor_base (context, surface, scale, surface_x,
                                         surface_y, root_x, root_y);
  area->x = context->cursor_base_x + native_point.x;
  area->y = context->cursor_base_y + native_point.y;
  return TRUE;
#else
  (void) context;
  (void) area;
  return FALSE;
#endif
}

static void
nimfx_gtk4_im_context_set_cursor_location (GtkIMContext *context, GdkRectangle *area)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxGtk4IMContext *nimfx_context = NIMFX_GTK4_IM_CONTEXT (context);

  if (nimfx_context->im && area)
  {
    NimfxRectangle nimfx_area = {area->x, area->y, area->width, area->height};
    gboolean has_root_cursor;
    {
      NIMFX_PROFILE_SCOPE (NIMFX_PROFILE_GTK_CURSOR, 0);
      has_root_cursor = nimfx_gtk4_im_context_get_root_cursor (nimfx_context, &nimfx_area);
    }
    if (has_root_cursor)
      nimfx_im_set_cursor_location (nimfx_context->im, &nimfx_area);
  }

  if (nimfx_context->simple && area)
    gtk_im_context_set_cursor_location (nimfx_context->simple, area);
}

static void
nimfx_gtk4_im_context_set_use_preedit (GtkIMContext *context, gboolean use_preedit)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxGtk4IMContext *nimfx_context = NIMFX_GTK4_IM_CONTEXT (context);

  if (nimfx_context->im)
    nimfx_im_set_use_preedit (nimfx_context->im, use_preedit);
  if (nimfx_context->simple)
    gtk_im_context_set_use_preedit (nimfx_context->simple, use_preedit);
}

static void
nimfx_gtk4_im_context_set_surrounding_with_selection (GtkIMContext *context,
                                                      const gchar  *text,
                                                      gint          len,
                                                      gint          cursor_index,
                                                      gint          anchor_index)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxGtk4IMContext *nimfx_context = NIMFX_GTK4_IM_CONTEXT (context);
  gint safe_len = 0;
  gint cursor_chars = 0;

  if (!nimfx_gtk_normalize_surrounding (text, len, cursor_index,
                                        &safe_len, &cursor_chars))
    return;

  if (nimfx_context->im)
    nimfx_im_set_surrounding (nimfx_context->im, text, safe_len, cursor_chars);
  if (nimfx_context->simple)
  {
    gint byte_len = safe_len < 0 ? (gint) MIN (strlen (text), (gsize) G_MAXINT) : safe_len;
    gint safe_cursor = CLAMP (cursor_index, 0, byte_len);
    gint safe_anchor = CLAMP (anchor_index, 0, byte_len);
    gtk_im_context_set_surrounding_with_selection (nimfx_context->simple,
                                                   text, byte_len,
                                                   safe_cursor, safe_anchor);
  }
}

static gboolean
nimfx_gtk4_im_context_get_surrounding_with_selection (GtkIMContext *context,
                                                      gchar       **text,
                                                      gint         *cursor_index,
                                                      gint         *anchor_index)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxGtk4IMContext *nimfx_context = NIMFX_GTK4_IM_CONTEXT (context);

  if (nimfx_context->simple)
    return gtk_im_context_get_surrounding_with_selection (nimfx_context->simple,
                                                          text,
                                                          cursor_index,
                                                          anchor_index);

  return FALSE;
}

static void
nimfx_gtk4_im_context_set_surrounding (GtkIMContext *context,
                                       const gchar  *text,
                                       gint          len,
                                       gint          cursor_index)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimfx_gtk4_im_context_set_surrounding_with_selection (context, text, len,
                                                        cursor_index,
                                                        cursor_index);
}

static gboolean
nimfx_gtk4_im_context_get_surrounding (GtkIMContext *context,
                                       gchar       **text,
                                       gint         *cursor_index)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return nimfx_gtk4_im_context_get_surrounding_with_selection (context, text,
                                                               cursor_index,
                                                               NULL);
}

/* Object lifecycle */
static void
nimfx_gtk4_im_context_init (NimfxGtk4IMContext *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  /* Initialize all pointers to NULL */
  context->im = NULL;
  context->simple = NULL;
  context->client_surface = NULL;
  context->key_controller = NULL;
  context->has_focus = FALSE;
  context->is_destroying = FALSE;

  /* Create Nimfx IM instance */
  context->im = nimfx_im_new ();
  if (!context->im)
  {
    g_warning ("Failed to create Nimfx IM instance");
    return;
  }

  /* Create simple fallback context */
  context->simple = gtk_im_context_simple_new ();
  if (!context->simple)
  {
    g_warning ("Failed to create GTK simple IM context");
    g_clear_object (&context->im);
    return;
  }

  /* Connect Nimfx IM signals */
  g_signal_connect (context->im, "commit", G_CALLBACK (on_commit), context);
  g_signal_connect (context->im, "preedit-start", G_CALLBACK (on_preedit_start), context);
  g_signal_connect (context->im, "preedit-end", G_CALLBACK (on_preedit_end), context);
  g_signal_connect (context->im, "preedit-changed", G_CALLBACK (on_preedit_changed), context);
  g_signal_connect (context->im, "retrieve-surrounding", G_CALLBACK (on_retrieve_surrounding), context);
  g_signal_connect (context->im, "delete-surrounding", G_CALLBACK (on_delete_surrounding), context);
  g_signal_connect (context->im, "beep", G_CALLBACK (on_beep), context);

  /* Connect GTK simple IM signals for fallback path */
  g_signal_connect (context->simple, "commit", G_CALLBACK (on_commit), context);
  g_signal_connect (context->simple, "preedit-start", G_CALLBACK (on_preedit_start), context);
  g_signal_connect (context->simple, "preedit-end", G_CALLBACK (on_preedit_end), context);
  g_signal_connect (context->simple, "preedit-changed", G_CALLBACK (on_preedit_changed), context);
  g_signal_connect (context->simple, "retrieve-surrounding", G_CALLBACK (on_retrieve_surrounding), context);
  g_signal_connect (context->simple, "delete-surrounding", G_CALLBACK (on_delete_surrounding), context);

  g_signal_connect (context, "notify::input-purpose",
                    G_CALLBACK (nimfx_gtk4_im_context_update_password_mode), NULL);
}

static void
nimfx_gtk4_im_context_dispose (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxGtk4IMContext *context = NIMFX_GTK4_IM_CONTEXT (object);

  /* STEP 1: Mark as destroying to prevent new signal emissions */
  context->is_destroying = TRUE;

  /* STEP 2: Disconnect all signals BEFORE cleanup */
  if (context->im)
    g_signal_handlers_disconnect_by_data (context->im, context);

  if (context->simple)
    g_signal_handlers_disconnect_by_data (context->simple, context);

  nimfx_gtk4_im_context_clear_unhandled_event (context);
  nimfx_gtk4_im_context_disconnect_client_widget (context);

  /* STEP 3: Clean up key controller */
  if (context->key_controller)
  {
    GtkWidget *widget = gtk_event_controller_get_widget (context->key_controller);
    if (widget)
      gtk_widget_remove_controller (widget, context->key_controller);
    g_clear_weak_pointer (&context->key_controller);
  }

  /* STEP 4: Detach fallback context from client widget before clearing */
  if (context->simple)
    gtk_im_context_set_client_widget (context->simple, NULL);

  /* STEP 5: Clean up resources */
  g_clear_object (&context->client_surface);
  g_clear_object (&context->cursor_surface);
  g_clear_object (&context->im);
  g_clear_object (&context->simple);

  /* STEP 6: Chain up to parent */
  G_OBJECT_CLASS (nimfx_gtk4_im_context_parent_class)->dispose (object);
}

static void
nimfx_gtk4_im_context_class_init (NimfxGtk4IMContextClass *klass)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkIMContextClass *im_context_class = GTK_IM_CONTEXT_CLASS (klass);

  /* Object methods */
  object_class->dispose = nimfx_gtk4_im_context_dispose;

  /* IM Context methods */
  im_context_class->set_client_widget   = nimfx_gtk4_im_context_set_client_widget;
  im_context_class->get_preedit_string  = nimfx_gtk4_im_context_get_preedit_string;
  im_context_class->filter_keypress     = nimfx_gtk4_im_context_filter_keypress;
  im_context_class->focus_in            = nimfx_gtk4_im_context_focus_in;
  im_context_class->focus_out           = nimfx_gtk4_im_context_focus_out;
  im_context_class->reset               = nimfx_gtk4_im_context_reset;
  im_context_class->set_cursor_location = nimfx_gtk4_im_context_set_cursor_location;
  im_context_class->set_use_preedit     = nimfx_gtk4_im_context_set_use_preedit;
  im_context_class->set_surrounding     = nimfx_gtk4_im_context_set_surrounding;
  im_context_class->get_surrounding     = nimfx_gtk4_im_context_get_surrounding;
  im_context_class->set_surrounding_with_selection =
    nimfx_gtk4_im_context_set_surrounding_with_selection;
  im_context_class->get_surrounding_with_selection =
    nimfx_gtk4_im_context_get_surrounding_with_selection;
}

static void
nimfx_gtk4_im_context_class_finalize (G_GNUC_UNUSED NimfxGtk4IMContextClass *klass)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

/* Module entry points */
G_MODULE_EXPORT void
g_io_module_load (GIOModule *module)
{
  g_debug (G_STRLOC ": %s - Loading nimfx GTK4 IM module", G_STRFUNC);

  g_type_module_use (G_TYPE_MODULE (module));
  nimfx_gtk4_im_context_register_type (G_TYPE_MODULE (module));

  /* Implement GTK IM extension point */
  g_io_extension_point_implement ("gtk-im-module",
                                   NIMFX_GTK4_TYPE_IM_CONTEXT,
                                   "nimfx",
                                   10);

  g_debug ("nimfx GTK4 IM module loaded successfully");
}

G_MODULE_EXPORT void
g_io_module_unload (GIOModule *module)
{
  g_debug (G_STRLOC ": %s - Unloading nimfx GTK4 IM module", G_STRFUNC);
  g_type_module_unuse (G_TYPE_MODULE (module));
}

G_MODULE_EXPORT char **
g_io_module_query (void)
{
  g_debug (G_STRLOC ": %s - Querying nimfx GTK4 IM module", G_STRFUNC);
  
  char *eps[] = {
    "gtk-im-module",
    NULL
  };

  return g_strdupv (eps);
}
