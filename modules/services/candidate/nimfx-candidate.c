/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-candidate.c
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
#include "nimfx-candidate-position.h"

#define NIMFX_TYPE_CANDIDATE             (nimfx_candidate_get_type ())
#define NIMFX_CANDIDATE(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), NIMFX_TYPE_CANDIDATE, NimfxCandidate))
#define NIMFX_CANDIDATE_CLASS(klass)     (G_TYPE_CHECK_CLASS_CAST ((klass), NIMFX_TYPE_CANDIDATE, NimfxCandidateClass))
#define NIMFX_IS_CANDIDATE(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), NIMFX_TYPE_CANDIDATE))
#define NIMFX_IS_CANDIDATE_CLASS(klass)  (G_TYPE_CHECK_CLASS_TYPE ((klass), NIMFX_TYPE_CANDIDATE))
#define NIMFX_CANDIDATE_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), NIMFX_TYPE_CANDIDATE, NimfxCandidateClass))

#define NIMFX_CANDIDATE_ROW_HEIGHT 32

typedef struct _NimfxCandidate      NimfxCandidate;
typedef struct _NimfxCandidateClass NimfxCandidateClass;

struct _NimfxCandidateClass
{
  NimfxServiceClass parent_class;
};

struct _NimfxCandidate
{
  NimfxService parent_instance;

  gchar          *id;
  gboolean        active;

  NimfxServiceIC *target;
  GtkWidget      *window;
  GtkWidget      *entry;
  GtkWidget      *listbox;
  GtkWidget      *scrollbar;
  GtkAdjustment  *adjustment;
  GtkCssProvider *css_provider;
  gint            cell_height;
  gint            n_items;
  gboolean        updating_adjustment;
};

GType nimfx_candidate_get_type (void) G_GNUC_CONST;

static gboolean
nimfx_candidate_get_monitor_geometry (GtkWidget    *window,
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
 * override-redirect positioning for floating candidate popups. */
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
static void
nimfx_candidate_configure_x11_popup (GtkWidget *window)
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
nimfx_candidate_move_x11_popup (GtkWidget *window, gint x, gint y, gint w, gint h)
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
nimfx_candidate_show (NimfxCandidatable *candidatable,
                      NimfxServiceIC    *target,
                      gboolean           show_entry)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidate       *candidate = NIMFX_CANDIDATE (candidatable);
  int                   x, y;
  int                   w = 1, h = 1;
  GdkRectangle          geometry;
  gboolean              has_geometry;
  const NimfxRectangle *cursor_area;

  if (candidate->window == NULL)
    return;

  cursor_area = nimfx_service_ic_get_cursor_location (target);
  has_geometry = nimfx_candidate_get_monitor_geometry (candidate->window,
                                                       cursor_area->x,
                                                       cursor_area->y,
                                                       &geometry);

  g_set_weak_pointer (&candidate->target, target);
  gtk_widget_set_visible (candidate->entry, show_entry);

  gtk_widget_measure (candidate->window, GTK_ORIENTATION_HORIZONTAL, -1,
                      NULL, &w, NULL, NULL);
  gtk_widget_measure (candidate->window, GTK_ORIENTATION_VERTICAL, MAX (w, 1),
                      NULL, &h, NULL, NULL);
  w = MAX (w, 1);
  h = MAX (h, 1);

  if (has_geometry)
  {
    nimfx_candidate_compute_position (cursor_area,
                                      geometry.x, geometry.y,
                                      geometry.width, geometry.height,
                                      w, h, &x, &y);
  }
  else
  {
    x = cursor_area->x;
    y = cursor_area->y + cursor_area->height;
  }

  gtk_window_set_default_size (GTK_WINDOW (candidate->window), w, h);
#if defined(GDK_WINDOWING_X11) && defined(HAVE_GTK4_X11)
  nimfx_candidate_configure_x11_popup (candidate->window);
#endif
  gtk_widget_set_visible (candidate->window, TRUE);
#if defined(GDK_WINDOWING_X11) && defined(HAVE_GTK4_X11)
  nimfx_candidate_move_x11_popup (candidate->window, x, y, w, h);
#endif
}

static void
nimfx_candidate_hide (NimfxCandidatable *candidatable)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidate *candidate = NIMFX_CANDIDATE (candidatable);

  if (candidate->window != NULL)
    gtk_widget_set_visible (candidate->window, FALSE);
}

static gboolean
nimfx_candidate_is_visible (NimfxCandidatable *candidatable)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidate *candidate = NIMFX_CANDIDATE (candidatable);

  return candidate->window != NULL && gtk_widget_get_visible (candidate->window);
}

static void
nimfx_candidate_set_page_values (NimfxCandidatable *candidatable,
                                 NimfxServiceIC    *target,
                                 gint               page_index,
                                 gint               n_pages,
                                 gint               page_size)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidate *candidate = NIMFX_CANDIDATE (candidatable);

  if (candidate->adjustment == NULL || candidate->listbox == NULL)
    return;

  g_set_weak_pointer (&candidate->target, target);

  candidate->updating_adjustment = TRUE;
  gtk_adjustment_configure (candidate->adjustment,
                            (gdouble) page_index,
                            1.0,
                            (gdouble) MAX (n_pages, 1) + 1.0,
                            1.0, 1.0, 1.0);
  candidate->updating_adjustment = FALSE;

  gtk_widget_set_size_request (candidate->listbox,
                               (gint) (candidate->cell_height * 10 / 1.6),
                               candidate->cell_height * page_size);
}

static void
nimfx_candidate_clear (NimfxCandidatable *candidatable,
                       NimfxServiceIC    *target)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidate *candidate = NIMFX_CANDIDATE (candidatable);
  GtkWidget      *child;

  if (candidate->listbox == NULL)
    return;

  while ((child = gtk_widget_get_first_child (candidate->listbox)) != NULL)
    gtk_list_box_remove (GTK_LIST_BOX (candidate->listbox), child);

  candidate->n_items = 0;
  nimfx_candidate_set_page_values (candidatable, target, 1, 1, 5);
}

static void
nimfx_candidate_append (NimfxCandidatable *candidatable,
                        const gchar       *text1,
                        const gchar       *text2)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidate *candidate = NIMFX_CANDIDATE (candidatable);
  GtkWidget      *row;
  GtkWidget      *box;
  GtkWidget      *index_label;
  GtkWidget      *main_label;
  gchar          *index_text;

  if (candidate->listbox == NULL)
    return;

  row = gtk_list_box_row_new ();
  gtk_widget_set_size_request (row, -1, candidate->cell_height);
  g_object_set_data_full (G_OBJECT (row), "main-text",
                          g_strdup (text1 != NULL ? text1 : ""), g_free);

  box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 8);
  gtk_widget_set_valign (box, GTK_ALIGN_CENTER);

  index_text = g_strdup_printf ("%d", (candidate->n_items + 1) % 10);
  index_label = gtk_label_new (index_text);
  g_free (index_text);
  gtk_widget_set_halign (index_label, GTK_ALIGN_START);
  gtk_box_append (GTK_BOX (box), index_label);

  main_label = gtk_label_new (text1 != NULL ? text1 : "");
  gtk_widget_set_halign (main_label, GTK_ALIGN_START);
  gtk_widget_set_hexpand (main_label, TRUE);
  gtk_box_append (GTK_BOX (box), main_label);

  if (text2 != NULL && *text2 != '\0')
  {
    GtkWidget *extra_label = gtk_label_new (text2);
    gtk_widget_set_halign (extra_label, GTK_ALIGN_END);
    gtk_box_append (GTK_BOX (box), extra_label);
  }

  gtk_list_box_row_set_child (GTK_LIST_BOX_ROW (row), box);
  gtk_list_box_append (GTK_LIST_BOX (candidate->listbox), row);
  candidate->n_items++;
}

static gint
nimfx_candidate_get_selected_index (NimfxCandidatable *candidatable)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidate *candidate = NIMFX_CANDIDATE (candidatable);
  GtkListBoxRow *row;

  if (candidate->listbox == NULL)
    return -1;

  row = gtk_list_box_get_selected_row (GTK_LIST_BOX (candidate->listbox));
  return row != NULL ? gtk_list_box_row_get_index (row) : -1;
}

static gchar *
nimfx_candidate_get_selected_text (NimfxCandidatable *candidatable)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidate *candidate = NIMFX_CANDIDATE (candidatable);
  GtkListBoxRow *row;
  const gchar   *text;

  if (candidate->listbox == NULL)
    return NULL;

  row = gtk_list_box_get_selected_row (GTK_LIST_BOX (candidate->listbox));
  if (row == NULL)
    return NULL;

  text = g_object_get_data (G_OBJECT (row), "main-text");
  return g_strdup (text);
}

static void
nimfx_candidate_select_item_by_index_in_page (NimfxCandidatable *candidatable,
                                              gint               index)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidate *candidate = NIMFX_CANDIDATE (candidatable);
  GtkListBoxRow *row;

  if (candidate->listbox == NULL)
    return;

  row = gtk_list_box_get_row_at_index (GTK_LIST_BOX (candidate->listbox), index);
  if (row != NULL)
    gtk_list_box_select_row (GTK_LIST_BOX (candidate->listbox), row);
}

static void
nimfx_candidate_select_first_item_in_page (NimfxCandidatable *candidatable)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimfx_candidate_select_item_by_index_in_page (candidatable, 0);
}

static void
nimfx_candidate_select_last_item_in_page (NimfxCandidatable *candidatable)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidate *candidate = NIMFX_CANDIDATE (candidatable);

  if (candidate->n_items > 0)
    nimfx_candidate_select_item_by_index_in_page (candidatable,
                                                  candidate->n_items - 1);
}

static void
nimfx_candidate_select_previous_item (NimfxCandidatable *candidatable)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidate *candidate = NIMFX_CANDIDATE (candidatable);
  gint            index = nimfx_candidate_get_selected_index (candidatable);

  if (index < 0)
  {
    nimfx_candidate_select_last_item_in_page (candidatable);
    return;
  }

  if (index > 0)
  {
    nimfx_candidate_select_item_by_index_in_page (candidatable, index - 1);
  }
  else
  {
    NimfxEngineClass *engine_class;
    NimfxEngine      *engine;

    if (candidate->target == NULL)
      return;
    g_autoptr(GObject) target = g_object_ref (G_OBJECT (candidate->target));
    engine = nimfx_service_ic_get_engine (candidate->target);
    if (engine == NULL)
      return;
    g_autoptr(GObject) retained = g_object_ref (G_OBJECT (engine));
    engine_class = NIMFX_ENGINE_GET_CLASS (engine);

    if (engine_class->candidate_page_up &&
        engine_class->candidate_page_up (engine, candidate->target))
      nimfx_candidate_select_last_item_in_page (candidatable);
  }
}

static void
nimfx_candidate_select_next_item (NimfxCandidatable *candidatable)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidate *candidate = NIMFX_CANDIDATE (candidatable);
  gint            index = nimfx_candidate_get_selected_index (candidatable);

  if (index < 0)
  {
    nimfx_candidate_select_first_item_in_page (candidatable);
    return;
  }

  if (index + 1 < candidate->n_items)
  {
    nimfx_candidate_select_item_by_index_in_page (candidatable, index + 1);
  }
  else
  {
    NimfxEngineClass *engine_class;
    NimfxEngine      *engine;

    if (candidate->target == NULL)
      return;
    g_autoptr(GObject) target = g_object_ref (G_OBJECT (candidate->target));
    engine = nimfx_service_ic_get_engine (candidate->target);
    if (engine == NULL)
      return;
    g_autoptr(GObject) retained = g_object_ref (G_OBJECT (engine));
    engine_class = NIMFX_ENGINE_GET_CLASS (engine);

    if (engine_class->candidate_page_down &&
        engine_class->candidate_page_down (engine, candidate->target))
      nimfx_candidate_select_first_item_in_page (candidatable);
  }
}

static void
nimfx_candidate_set_auxiliary_text (NimfxCandidatable *candidatable,
                                    const gchar       *text,
                                    gint               cursor_pos)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidate *candidate = NIMFX_CANDIDATE (candidatable);

  if (candidate->entry == NULL)
    return;

  gtk_editable_set_text (GTK_EDITABLE (candidate->entry), text ? text : "");
  gtk_editable_set_position (GTK_EDITABLE (candidate->entry), cursor_pos);
}

static void
nimfx_candidate_iface_init (NimfxCandidatableInterface *iface)
{
  iface->show                         = nimfx_candidate_show;
  iface->hide                         = nimfx_candidate_hide;
  iface->is_visible                   = nimfx_candidate_is_visible;
  iface->clear                        = nimfx_candidate_clear;
  iface->set_page_values              = nimfx_candidate_set_page_values;
  iface->append                       = nimfx_candidate_append;
  iface->get_selected_index           = nimfx_candidate_get_selected_index;
  iface->get_selected_text            = nimfx_candidate_get_selected_text;
  iface->select_first_item_in_page    = nimfx_candidate_select_first_item_in_page;
  iface->select_last_item_in_page     = nimfx_candidate_select_last_item_in_page;
  iface->select_item_by_index_in_page = nimfx_candidate_select_item_by_index_in_page;
  iface->select_previous_item         = nimfx_candidate_select_previous_item;
  iface->select_next_item             = nimfx_candidate_select_next_item;
  iface->set_auxiliary_text           = nimfx_candidate_set_auxiliary_text;
}

G_DEFINE_DYNAMIC_TYPE_EXTENDED (NimfxCandidate,
                                nimfx_candidate,
                                NIMFX_TYPE_SERVICE,
                                0,
                                G_IMPLEMENT_INTERFACE_DYNAMIC (NIMFX_TYPE_CANDIDATABLE,
                                                               nimfx_candidate_iface_init));

static const gchar *
nimfx_candidate_get_id (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (NIMFX_IS_SERVICE (service), NULL);

  return NIMFX_CANDIDATE (service)->id;
}

static gboolean
nimfx_candidate_is_active (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return NIMFX_CANDIDATE (service)->active;
}

static void
on_list_box_row_activated (GtkListBox    *box,
                           GtkListBoxRow *row,
                           NimfxCandidate *candidate)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxEngineClass *engine_class;
  NimfxEngine      *engine;
  gint              index;
  gchar            *text;

  if (row == NULL || candidate->target == NULL)
    return;

  gtk_list_box_select_row (box, row);

  g_autoptr(GObject) target = g_object_ref (G_OBJECT (candidate->target));
  engine = nimfx_service_ic_get_engine (candidate->target);
  g_return_if_fail (candidate->target && NIMFX_IS_ENGINE (engine));
  g_autoptr(GObject) retained = g_object_ref (G_OBJECT (engine));

  engine_class = NIMFX_ENGINE_GET_CLASS (engine);
  index = gtk_list_box_row_get_index (row);
  if (index < 0)
    return;

  text = g_strdup (g_object_get_data (G_OBJECT (row), "main-text"));
  if (text == NULL)
    return;

  if (engine_class->candidate_clicked)
    engine_class->candidate_clicked (engine, candidate->target, text, index);
  g_free (text);
}

static void
on_adjustment_value_changed (GtkAdjustment *adjustment,
                             NimfxCandidate *candidate)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (candidate->updating_adjustment || candidate->target == NULL)
    return;

  g_autoptr(GObject) target = g_object_ref (G_OBJECT (candidate->target));
  NimfxEngine *engine = nimfx_service_ic_get_engine (candidate->target);
  g_return_if_fail (candidate->target && NIMFX_IS_ENGINE (engine));
  g_autoptr(GObject) retained = g_object_ref (G_OBJECT (engine));

  gdouble lower = gtk_adjustment_get_lower (adjustment);
  gdouble upper = gtk_adjustment_get_upper (adjustment);
  gdouble value = gtk_adjustment_get_value (adjustment);

  if (value < lower)
    value = lower;
  if (value > upper - 1.0)
    value = upper - 1.0;

  NimfxEngineClass *engine_class = NIMFX_ENGINE_GET_CLASS (engine);
  if (engine_class->candidate_scrolled)
    engine_class->candidate_scrolled (engine, candidate->target, value);
}

static gboolean
nimfx_candidate_start (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidate *candidate = NIMFX_CANDIDATE (service);

  if (candidate->active)
    return TRUE;

  /* GTK4 on Wayland cannot place arbitrary floating windows, so prefer
   * Xwayland when available and fall back to Wayland. */
  if (!gtk_is_initialized ())
    gdk_set_allowed_backends ("x11,wayland");
  /* GTK4 returns TRUE from the second call on, even without a display. */
  if (!gtk_init_check () || gdk_display_get_default () == NULL)
    return FALSE;

  candidate->cell_height = NIMFX_CANDIDATE_ROW_HEIGHT;

  candidate->css_provider = gtk_css_provider_new ();
  const gchar *css =
    "window.nimfx-candidate { border: 1px solid @borders; }"
    "list.nimfx-candidate-list row { min-height: 32px; padding: 0 6px; font-family: Sans; font-size: 14pt; }";
#if GTK_CHECK_VERSION (4, 12, 0)
  gtk_css_provider_load_from_string (candidate->css_provider, css);
#else
  gtk_css_provider_load_from_data (candidate->css_provider, css, -1);
#endif
  gtk_style_context_add_provider_for_display (gdk_display_get_default (),
                                              GTK_STYLE_PROVIDER (candidate->css_provider),
                                              GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

  candidate->entry = gtk_entry_new ();
  gtk_editable_set_editable (GTK_EDITABLE (candidate->entry), FALSE);
  gtk_widget_set_visible (candidate->entry, FALSE);

  candidate->listbox = gtk_list_box_new ();
  gtk_widget_add_css_class (candidate->listbox, "nimfx-candidate-list");
  gtk_list_box_set_selection_mode (GTK_LIST_BOX (candidate->listbox),
                                   GTK_SELECTION_SINGLE);
  gtk_list_box_set_activate_on_single_click (GTK_LIST_BOX (candidate->listbox),
                                             TRUE);
  gtk_widget_set_hexpand (candidate->listbox, TRUE);
  gtk_widget_set_vexpand (candidate->listbox, TRUE);
  gtk_widget_set_size_request (candidate->listbox,
                               (gint) (candidate->cell_height * 10 / 1.6),
                               candidate->cell_height * 5);
  g_signal_connect (candidate->listbox, "row-activated",
                    G_CALLBACK (on_list_box_row_activated), candidate);

  candidate->adjustment = gtk_adjustment_new (1.0, 1.0, 2.0, 1.0, 1.0, 1.0);
  candidate->scrollbar = gtk_scrollbar_new (GTK_ORIENTATION_VERTICAL,
                                            candidate->adjustment);
  g_signal_connect (candidate->adjustment, "value-changed",
                    G_CALLBACK (on_adjustment_value_changed), candidate);

  GtkWidget *vbox = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  GtkWidget *hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);

  gtk_box_append (GTK_BOX (hbox), candidate->listbox);
  gtk_box_append (GTK_BOX (hbox), candidate->scrollbar);
  gtk_box_append (GTK_BOX (vbox), candidate->entry);
  gtk_box_append (GTK_BOX (vbox), hbox);

  candidate->window = gtk_window_new ();
  gtk_widget_add_css_class (candidate->window, "nimfx-candidate");
  gtk_window_set_decorated (GTK_WINDOW (candidate->window), FALSE);
  gtk_window_set_resizable (GTK_WINDOW (candidate->window), FALSE);
  gtk_widget_set_focusable (candidate->window, FALSE);
  gtk_window_set_child (GTK_WINDOW (candidate->window), vbox);
  gtk_widget_realize (candidate->window);
#if defined(GDK_WINDOWING_X11) && defined(HAVE_GTK4_X11)
  nimfx_candidate_configure_x11_popup (candidate->window);
#endif

  candidate->active = TRUE;

  return TRUE;
}

static void
nimfx_candidate_stop (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidate *candidate = NIMFX_CANDIDATE (service);

  if (!candidate->active)
    return;

  candidate->active = FALSE;
  g_clear_weak_pointer (&candidate->target);

  if (candidate->css_provider != NULL)
  {
    GdkDisplay *display = gdk_display_get_default ();
    if (display != NULL)
      gtk_style_context_remove_provider_for_display (display,
                                                     GTK_STYLE_PROVIDER (candidate->css_provider));
    g_clear_object (&candidate->css_provider);
  }

  if (candidate->window != NULL)
  {
    gtk_window_destroy (GTK_WINDOW (candidate->window));
    candidate->window = NULL;
  }

  candidate->entry = NULL;
  candidate->listbox = NULL;
  candidate->scrollbar = NULL;
  candidate->adjustment = NULL;
  candidate->n_items = 0;
}

static void
nimfx_candidate_init (NimfxCandidate *candidate)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  candidate->id = g_strdup ("nimfx-candidate");
}

static void
nimfx_candidate_finalize (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxCandidate *candidate = NIMFX_CANDIDATE (object);

  if (candidate->active)
    nimfx_candidate_stop (NIMFX_SERVICE (candidate));

  g_clear_weak_pointer (&candidate->target);
  g_free (candidate->id);

  G_OBJECT_CLASS (nimfx_candidate_parent_class)->finalize (object);
}

static void
nimfx_candidate_class_init (NimfxCandidateClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GObjectClass      *object_class  = G_OBJECT_CLASS (class);
  NimfxServiceClass *service_class = NIMFX_SERVICE_CLASS (class);

  service_class->get_id    = nimfx_candidate_get_id;
  service_class->start     = nimfx_candidate_start;
  service_class->stop      = nimfx_candidate_stop;
  service_class->is_active = nimfx_candidate_is_active;

  object_class->finalize = nimfx_candidate_finalize;
}

static void
nimfx_candidate_class_finalize (G_GNUC_UNUSED NimfxCandidateClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

void
module_register_type (GTypeModule *type_module)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimfx_candidate_register_type (type_module);
}

GType
module_get_type ()
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return nimfx_candidate_get_type ();
}
