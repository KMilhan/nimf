/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-preedit-window.c
 * This file is part of Nimfx.
 *
 * Copyright (C) 2017-2019 Hodong Kim <cogniti@gmail.com>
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
#include <glib/gi18n.h>
#include <gtk/gtk.h>
#if defined(GDK_WINDOWING_X11) && defined(HAVE_GTK4_X11)
#include <gdk/x11/gdkx.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <unistd.h>
#endif
#include "nimfx.h"
#include "nimfx-preedit-position.h"

#define NIMFX_TYPE_PREEDIT_WINDOW             (nimfx_preedit_window_get_type ())
#define NIMFX_PREEDIT_WINDOW(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), NIMFX_TYPE_PREEDIT_WINDOW, NimfxPreeditWindow))
#define NIMFX_PREEDIT_WINDOW_CLASS(klass)     (G_TYPE_CHECK_CLASS_CAST ((klass), NIMFX_TYPE_PREEDIT_WINDOW, NimfxPreeditWindowClass))
#define NIMFX_IS_PREEDIT_WINDOW(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), NIMFX_TYPE_PREEDIT_WINDOW))
#define NIMFX_IS_PREEDIT_WINDOW_CLASS(klass)  (G_TYPE_CHECK_CLASS_TYPE ((klass), NIMFX_TYPE_PREEDIT_WINDOW))
#define NIMFX_PREEDIT_WINDOW_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), NIMFX_TYPE_PREEDIT_WINDOW, NimfxPreeditWindowClass))

typedef struct _NimfxPreeditWindow      NimfxPreeditWindow;
typedef struct _NimfxPreeditWindowClass NimfxPreeditWindowClass;

struct _NimfxPreeditWindowClass
{
  NimfxServiceClass parent_class;
};

struct _NimfxPreeditWindow
{
  NimfxService parent_instance;

  gchar         *id;
  gboolean       active;

  GtkWidget      *window;
  GtkWidget      *entry;
  NimfxRectangle  cursor_area;
};

GType nimfx_preedit_window_get_type (void) G_GNUC_CONST;

static gboolean
nimfx_preedit_get_monitor_geometry (GtkWidget    *window,
                                    gint          x,
                                    gint          y,
                                    GdkRectangle *geometry)
{
  GdkDisplay *display = gtk_widget_get_display (window);
  GListModel *monitors;
  guint       n_monitors;
  GdkMonitor *fallback = NULL;

  if (display == NULL)
    return FALSE;

  monitors = gdk_display_get_monitors (display);
  n_monitors = g_list_model_get_n_items (monitors);

  for (guint i = 0; i < n_monitors; i++)
  {
    g_autoptr(GdkMonitor) monitor = g_list_model_get_item (monitors, i);
    GdkRectangle rect;

    if (monitor == NULL)
      continue;

    if (fallback == NULL)
      fallback = g_object_ref (monitor);

    gdk_monitor_get_geometry (monitor, &rect);
    if (x >= rect.x && x < rect.x + rect.width &&
        y >= rect.y && y < rect.y + rect.height)
    {
      *geometry = rect;
      g_clear_object (&fallback);
      return TRUE;
    }
  }

  if (fallback != NULL)
  {
    gdk_monitor_get_geometry (fallback, geometry);
    g_object_unref (fallback);
    return TRUE;
  }

  return FALSE;
}

#if defined(GDK_WINDOWING_X11) && defined(HAVE_GTK4_X11)
/* GTK 4.18 deprecated the X11 backend APIs, but X11 sessions still need
 * override-redirect positioning for floating preedit popups. */
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
static void
nimfx_preedit_configure_x11_popup (GtkWidget *window)
{
  GdkDisplay *display = gtk_widget_get_display (window);

  if (display == NULL || !GDK_IS_X11_DISPLAY (display))
    return;

  GdkSurface *surface = gtk_native_get_surface (GTK_NATIVE (window));
  if (surface == NULL || !GDK_IS_X11_SURFACE (surface))
    return;

  Display *xdisplay = gdk_x11_display_get_xdisplay (display);
  Window   xid      = gdk_x11_surface_get_xid (surface);

  XSetWindowAttributes attrs;
  attrs.override_redirect = True;
  XChangeWindowAttributes (xdisplay, xid, CWOverrideRedirect, &attrs);

  Atom wm_type = XInternAtom (xdisplay, "_NET_WM_WINDOW_TYPE", False);
  Atom popup_type = XInternAtom (xdisplay, "_NET_WM_WINDOW_TYPE_POPUP_MENU", False);
  XChangeProperty (xdisplay, xid, wm_type, XA_ATOM, 32, PropModeReplace,
                   (const unsigned char *) &popup_type, 1);

  Atom wm_pid = XInternAtom (xdisplay, "_NET_WM_PID", False);
  unsigned long pid = (unsigned long) getpid ();
  XChangeProperty (xdisplay, xid, wm_pid, XA_CARDINAL, 32, PropModeReplace,
                   (const unsigned char *) &pid, 1);

  XFlush (xdisplay);
}

static void
nimfx_preedit_move_x11_popup (GtkWidget *window, gint x, gint y, gint w, gint h)
{
  GdkDisplay *display = gtk_widget_get_display (window);

  if (display == NULL || !GDK_IS_X11_DISPLAY (display))
    return;

  GdkSurface *surface = gtk_native_get_surface (GTK_NATIVE (window));
  if (surface == NULL || !GDK_IS_X11_SURFACE (surface))
    return;

  Display *xdisplay = gdk_x11_display_get_xdisplay (display);
  Window   xid      = gdk_x11_surface_get_xid (surface);

  /* The arguments are logical pixels, but Xlib takes device pixels. */
  gint scale = MAX (gdk_surface_get_scale_factor (surface), 1);

  XMoveResizeWindow (xdisplay, xid, x * scale, y * scale,
                     (unsigned int) (MAX (w, 1) * scale),
                     (unsigned int) (MAX (h, 1) * scale));
  XRaiseWindow (xdisplay, xid);
  XFlush (xdisplay);
}
G_GNUC_END_IGNORE_DEPRECATIONS
#endif

static void
nimfx_preedit_window_show (NimfxPreeditable *preeditable)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxPreeditWindow *preedit_window = NIMFX_PREEDIT_WINDOW (preeditable);
  int                 x, y;
  int                 w = 1, h = 1;
  GdkRectangle        geometry;
  gboolean            has_geometry;

  if (preedit_window->window == NULL)
    return;

  has_geometry = nimfx_preedit_get_monitor_geometry (preedit_window->window,
                                                     preedit_window->cursor_area.x,
                                                     preedit_window->cursor_area.y,
                                                     &geometry);

  gtk_widget_measure (preedit_window->window, GTK_ORIENTATION_HORIZONTAL, -1,
                      NULL, &w, NULL, NULL);
  gtk_widget_measure (preedit_window->window, GTK_ORIENTATION_VERTICAL, MAX (w, 1),
                      NULL, &h, NULL, NULL);
  w = MAX (w, 1);
  h = MAX (h, 1);

  if (has_geometry)
  {
    nimfx_preedit_compute_position (&preedit_window->cursor_area,
                                    geometry.x, geometry.y,
                                    geometry.width, geometry.height,
                                    w, h, &x, &y);
  }
  else
  {
    x = preedit_window->cursor_area.x;
    y = preedit_window->cursor_area.y + preedit_window->cursor_area.height;
  }

  gtk_window_set_default_size (GTK_WINDOW (preedit_window->window), w, h);
#if defined(GDK_WINDOWING_X11) && defined(HAVE_GTK4_X11)
  nimfx_preedit_configure_x11_popup (preedit_window->window);
#endif
  gtk_widget_set_visible (preedit_window->window, TRUE);
#if defined(GDK_WINDOWING_X11) && defined(HAVE_GTK4_X11)
  nimfx_preedit_move_x11_popup (preedit_window->window, x, y, w, h);
#endif
}

static void
nimfx_preedit_window_hide (NimfxPreeditable *preeditable)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxPreeditWindow *preedit_window = NIMFX_PREEDIT_WINDOW (preeditable);

  if (preedit_window->window != NULL)
    gtk_widget_set_visible (preedit_window->window, FALSE);
}

static gboolean
nimfx_preedit_window_is_visible (NimfxPreeditable *preeditable)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxPreeditWindow *preedit_window = NIMFX_PREEDIT_WINDOW (preeditable);

  return preedit_window->window != NULL &&
         gtk_widget_get_visible (preedit_window->window);
}

static void
nimfx_preedit_window_set_text (NimfxPreeditable *preeditable,
                               const gchar      *text,
                               gint              cursor_pos)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxPreeditWindow *preedit_window = NIMFX_PREEDIT_WINDOW (preeditable);
  if (preedit_window->entry == NULL)
    return;

  GtkEditable *editable = GTK_EDITABLE (preedit_window->entry);
  const gchar *safe_text = text ? text : "";

  gtk_editable_set_text (editable, safe_text);
  gtk_editable_set_position (editable, cursor_pos);
  gtk_editable_set_width_chars (editable, (gint) (g_utf8_strlen (safe_text, -1) * 2));
}

static void
nimfx_preedit_window_set_cursor_location (NimfxPreeditable     *preeditable,
                                          const NimfxRectangle *area)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxPreeditWindow *preedit_window = NIMFX_PREEDIT_WINDOW (preeditable);
  preedit_window->cursor_area = *area;
}

static void
nimfx_preedit_window_iface_init (NimfxPreeditableInterface *iface)
{
  iface->show                = nimfx_preedit_window_show;
  iface->hide                = nimfx_preedit_window_hide;
  iface->is_visible          = nimfx_preedit_window_is_visible;
  iface->set_text            = nimfx_preedit_window_set_text;
  iface->set_cursor_location = nimfx_preedit_window_set_cursor_location;
}

G_DEFINE_DYNAMIC_TYPE_EXTENDED (NimfxPreeditWindow,
                                nimfx_preedit_window,
                                NIMFX_TYPE_SERVICE,
                                0,
                                G_IMPLEMENT_INTERFACE_DYNAMIC (NIMFX_TYPE_PREEDITABLE,
                                                               nimfx_preedit_window_iface_init));

const gchar *
nimfx_preedit_window_get_id (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (NIMFX_IS_SERVICE (service), NULL);

  return NIMFX_PREEDIT_WINDOW (service)->id;
}

static gboolean
nimfx_preedit_window_is_active (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return NIMFX_PREEDIT_WINDOW (service)->active;
}

static gboolean
nimfx_preedit_window_start (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxPreeditWindow *preedit_window = NIMFX_PREEDIT_WINDOW (service);

  if (preedit_window->active)
    return TRUE;

  /* Same backend preference as nimfx-candidate.c. */
  if (!gtk_is_initialized ())
    gdk_set_allowed_backends ("x11,wayland");
  /* GTK4 returns TRUE from the second call on, even without a display. */
  if (!gtk_init_check () || gdk_display_get_default () == NULL)
    return FALSE;

  preedit_window->entry = gtk_entry_new ();
  gtk_editable_set_editable (GTK_EDITABLE (preedit_window->entry), FALSE);

  preedit_window->window = gtk_window_new ();
  gtk_window_set_decorated (GTK_WINDOW (preedit_window->window), FALSE);
  gtk_window_set_resizable (GTK_WINDOW (preedit_window->window), FALSE);
  gtk_widget_set_focusable (preedit_window->window, FALSE);
  gtk_window_set_child (GTK_WINDOW (preedit_window->window), preedit_window->entry);
  gtk_widget_realize (preedit_window->window);
#if defined(GDK_WINDOWING_X11) && defined(HAVE_GTK4_X11)
  nimfx_preedit_configure_x11_popup (preedit_window->window);
#endif

  preedit_window->active = TRUE;

  return TRUE;
}

static void
nimfx_preedit_window_stop (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxPreeditWindow *preedit_window = NIMFX_PREEDIT_WINDOW (service);

  if (!preedit_window->active)
    return;

  preedit_window->active = FALSE;

  if (preedit_window->window != NULL)
  {
    gtk_window_destroy (GTK_WINDOW (preedit_window->window));
    preedit_window->window = NULL;
  }

  preedit_window->entry = NULL;
}

static void
nimfx_preedit_window_init (NimfxPreeditWindow *preedit_window)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  preedit_window->id = g_strdup ("nimfx-preedit-window");
}

static void
nimfx_preedit_window_finalize (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxPreeditWindow *preedit_window = NIMFX_PREEDIT_WINDOW (object);

  if (preedit_window->active)
    nimfx_preedit_window_stop (NIMFX_SERVICE (preedit_window));

  g_free (preedit_window->id);

  G_OBJECT_CLASS (nimfx_preedit_window_parent_class)->finalize (object);
}

static void
nimfx_preedit_window_class_init (NimfxPreeditWindowClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GObjectClass      *object_class  = G_OBJECT_CLASS (class);
  NimfxServiceClass *service_class = NIMFX_SERVICE_CLASS (class);

  service_class->get_id    = nimfx_preedit_window_get_id;
  service_class->start     = nimfx_preedit_window_start;
  service_class->stop      = nimfx_preedit_window_stop;
  service_class->is_active = nimfx_preedit_window_is_active;

  object_class->finalize = nimfx_preedit_window_finalize;
}

static void
nimfx_preedit_window_class_finalize (G_GNUC_UNUSED NimfxPreeditWindowClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

void
module_register_type (GTypeModule *type_module)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimfx_preedit_window_register_type (type_module);
}

GType
module_get_type ()
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return nimfx_preedit_window_get_type ();
}
