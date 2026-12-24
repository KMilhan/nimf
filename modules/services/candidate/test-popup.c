/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * test-popup.c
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

/* Loads the real candidate and preedit-window modules, as the daemon does. */

#include "config.h"
#include <gtk/gtk.h>
#include <glib/gstdio.h>
#include <unistd.h>
#include "nimfx.h"
#include "nimfx-module-private.h"
#include "nimfx-server-private.h"
#if defined(GDK_WINDOWING_X11) && defined(HAVE_GTK4_X11)
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#endif

typedef struct
{
  NimfxServiceIC parent_instance;
} TestIC;

typedef struct
{
  NimfxServiceICClass parent_class;
} TestICClass;

static GType test_ic_get_type (void);
G_DEFINE_TYPE (TestIC, test_ic, NIMFX_TYPE_SERVICE_IC)

static const gchar *
test_ic_get_service_id (G_GNUC_UNUSED NimfxServiceIC *ic)
{
  return "test";
}

static void
test_ic_init (G_GNUC_UNUSED TestIC *ic)
{
}

static void
test_ic_class_init (TestICClass *klass)
{
  NIMFX_SERVICE_IC_CLASS (klass)->get_service_id = test_ic_get_service_id;
}

static gboolean
modules_are_built (void)
{
  return g_file_test (CANDIDATE_MODULE_PATH, G_FILE_TEST_EXISTS) &&
         g_file_test (PREEDIT_WINDOW_MODULE_PATH, G_FILE_TEST_EXISTS);
}

static NimfxService *
load_service (const gchar *path)
{
  NimfxModule *module = nimfx_module_new (path);

  g_assert_true (g_type_module_use (G_TYPE_MODULE (module)));
  return g_object_new (module->type, NULL);
}

/* The daemon starts both services in this order and drops each one that fails.
 * GTK4 reports success from the second initialization on, so the second service
 * used to create widgets without a display and crash. */
static void
test_no_display_subprocess (void)
{
  g_autofree gchar *runtime_dir = g_dir_make_tmp ("nimfx-popup-test-XXXXXX", NULL);

  g_assert_nonnull (runtime_dir);
  g_unsetenv ("DISPLAY");
  g_unsetenv ("WAYLAND_DISPLAY");
  g_unsetenv ("WAYLAND_SOCKET");
  g_unsetenv ("GDK_BACKEND");
  /* Keeps GDK from finding a default Wayland socket. */
  g_setenv ("XDG_RUNTIME_DIR", runtime_dir, TRUE);

  NimfxService *candidate = load_service (CANDIDATE_MODULE_PATH);
  NimfxService *preedit = load_service (PREEDIT_WINDOW_MODULE_PATH);

  g_assert_false (nimfx_service_start (candidate));
  g_assert_false (nimfx_service_start (preedit));
  g_assert_false (nimfx_service_start (candidate));

  g_object_unref (candidate);
  g_object_unref (preedit);
  g_rmdir (runtime_dir);
}

static void
test_no_display (void)
{
  if (!modules_are_built ())
  {
    g_test_skip ("modules are not built yet");
    return;
  }

  g_test_trap_subprocess ("/popup/no_display/subprocess", 0, 0);
  g_test_trap_assert_passed ();
}

#if defined(GDK_WINDOWING_X11) && defined(HAVE_GTK4_X11)
static void
pump (guint milliseconds)
{
  gint64 end = g_get_monotonic_time () + milliseconds * 1000;

  while (g_get_monotonic_time () < end)
  {
    while (g_main_context_iteration (NULL, FALSE))
      ;
    g_usleep (5000);
  }
}

/* Finds the only visible override-redirect window of this process. */
static gboolean
find_popup (Display *display, XWindowAttributes *found)
{
  Window       root, parent, *children = NULL;
  unsigned int n_children = 0;
  guint        n_found = 0;
  Atom         wm_pid = XInternAtom (display, "_NET_WM_PID", False);

  XQueryTree (display, DefaultRootWindow (display), &root, &parent,
              &children, &n_children);

  for (unsigned int i = 0; i < n_children; i++)
  {
    XWindowAttributes attrs;
    Atom              type;
    int               format;
    unsigned long     n_items, remaining;
    unsigned char    *data = NULL;

    if (!XGetWindowAttributes (display, children[i], &attrs) ||
        attrs.map_state != IsViewable || !attrs.override_redirect)
      continue;

    if (XGetWindowProperty (display, children[i], wm_pid, 0, 1, False,
                            XA_CARDINAL, &type, &format, &n_items, &remaining,
                            &data) == Success && data != NULL)
    {
      if (n_items == 1 && *(unsigned long *) data == (unsigned long) getpid ())
      {
        *found = attrs;
        n_found++;
      }
      XFree (data);
    }
  }

  if (children != NULL)
    XFree (children);

  return n_found == 1;
}

/* Clients report logical coordinates, so a popup must sit right below the
 * cursor and keep its full size at every scale factor. */
static void
check_scale (gint scale)
{
  const NimfxRectangle  cursor = { 200, 150, 2, 20 };
  XWindowAttributes     popup;
  Display              *display;
  g_autofree gchar     *scale_env = g_strdup_printf ("%d", scale);
  g_autofree gchar     *schema_dir = g_dir_make_tmp ("nimfx-popup-test-XXXXXX", NULL);
  g_autofree gchar     *compiled = g_build_filename (schema_dir, "gschemas.compiled", NULL);
  gchar                *argv[] = { "glib-compile-schemas", "--targetdir", schema_dir,
                                   LIBNIMFX_SCHEMA_SRCDIR, NULL };

  g_assert_true (g_spawn_sync (NULL, argv, NULL, G_SPAWN_SEARCH_PATH, NULL,
                               NULL, NULL, NULL, NULL, NULL));
  g_setenv ("GSETTINGS_SCHEMA_DIR", schema_dir, TRUE);
  g_setenv ("GSETTINGS_BACKEND", "memory", TRUE);
  g_setenv ("GDK_BACKEND", "x11", TRUE);
  g_setenv ("GDK_SCALE", scale_env, TRUE);
  g_setenv ("GSK_RENDERER", "cairo", TRUE);
  g_setenv ("GTK_A11Y", "none", TRUE);
  g_setenv ("GTK_IM_MODULE", "gtk-im-context-simple", TRUE);

  NimfxServer    *server = g_object_new (NIMFX_TYPE_SERVER, NULL);
  NimfxService   *candidate = load_service (CANDIDATE_MODULE_PATH);
  NimfxService   *preedit = load_service (PREEDIT_WINDOW_MODULE_PATH);
  NimfxServiceIC *ic = g_object_new (test_ic_get_type (), NULL);

  g_assert_true (nimfx_service_start (candidate));
  g_assert_true (nimfx_service_start (preedit));
  nimfx_service_ic_set_cursor_location (ic, &cursor);

  display = XOpenDisplay (NULL);
  g_assert_nonnull (display);

  NimfxCandidatable *candidatable = NIMFX_CANDIDATABLE (candidate);
  nimfx_candidatable_clear (candidatable, ic);
  for (gint i = 0; i < 5; i++)
    nimfx_candidatable_append (candidatable, "漢字", "extra");
  nimfx_candidatable_set_page_values (candidatable, ic, 1, 1, 5);
  nimfx_candidatable_show (candidatable, ic, FALSE);
  pump (500);

  g_assert_true (find_popup (display, &popup));
  g_assert_cmpint (popup.x, ==, cursor.x * scale);
  g_assert_cmpint (popup.y, ==, (cursor.y + cursor.height) * scale);
  /* Five rows of 32 logical pixels, and 200 logical pixels of width. */
  g_assert_cmpint (popup.height, >=, 5 * 32 * scale);
  g_assert_cmpint (popup.width, >=, 200 * scale);
  nimfx_candidatable_hide (candidatable);
  pump (100);

  NimfxPreeditable *preeditable = NIMFX_PREEDITABLE (preedit);
  nimfx_preeditable_set_text (preeditable, "한글", 2);
  nimfx_preeditable_set_cursor_location (preeditable, &cursor);
  nimfx_preeditable_show (preeditable);
  pump (500);

  g_assert_true (find_popup (display, &popup));
  g_assert_cmpint (popup.x, ==, cursor.x * scale);
  g_assert_cmpint (popup.y, ==, (cursor.y + cursor.height) * scale);
  g_assert_cmpint (popup.height, >=, 16 * scale);
  nimfx_preeditable_hide (preeditable);
  pump (100);

  XCloseDisplay (display);
  g_object_unref (ic);
  g_object_unref (preedit);
  g_object_unref (candidate);
  g_object_unref (server);
  g_unlink (compiled);
  g_rmdir (schema_dir);
}

static void test_scale_1_subprocess (void) { check_scale (1); }
static void test_scale_2_subprocess (void) { check_scale (2); }

static void
test_scale (gconstpointer path)
{
  Display *display = XOpenDisplay (NULL);

  if (display == NULL)
  {
    g_test_skip ("no X11 display");
    return;
  }
  XCloseDisplay (display);

  if (!modules_are_built ())
  {
    g_test_skip ("modules are not built yet");
    return;
  }

  g_test_trap_subprocess (path, 0, 0);
  g_test_trap_assert_passed ();
}
#endif

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/popup/no_display", test_no_display);
  g_test_add_func ("/popup/no_display/subprocess", test_no_display_subprocess);
#if defined(GDK_WINDOWING_X11) && defined(HAVE_GTK4_X11)
  g_test_add_data_func ("/popup/scale_1", "/popup/scale_1/subprocess", test_scale);
  g_test_add_func ("/popup/scale_1/subprocess", test_scale_1_subprocess);
  g_test_add_data_func ("/popup/scale_2", "/popup/scale_2/subprocess", test_scale);
  g_test_add_func ("/popup/scale_2/subprocess", test_scale_2_subprocess);
#endif
  return g_test_run ();
}
