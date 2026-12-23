/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * test-wayland-ic.c
 * This file is part of Nimf.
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

#include <string.h>
#include "nimf-wayland-helpers.h"

#ifdef HAVE_WAYLAND_SERVER_TESTS
#include <fcntl.h>
#include <glib/gstdio.h>
#include <unistd.h>
#include <wayland-server.h>
#include "nimf-module-private.h"
#include "nimf-server.h"
#include "input-method-unstable-v2-server-protocol.h"
#include "virtual-keyboard-unstable-v1-server-protocol.h"
#endif

static void
test_byte_offset_uint (void)
{
  const gchar *text = "a한😀";
  glong n_chars = g_utf8_strlen (text, -1);
  guint total_bytes = (guint) strlen (text);

  g_assert_cmpint (n_chars, ==, 3);
  g_assert_cmpuint (total_bytes, ==, 8);
  g_assert_cmpuint (byte_offset_uint (text, n_chars, 0), ==, 0);
  g_assert_cmpuint (byte_offset_uint (text, n_chars, 1), ==, 1);
  g_assert_cmpuint (byte_offset_uint (text, n_chars, 2), ==, 4);
  g_assert_cmpuint (byte_offset_uint (text, n_chars, 3), ==, 8);
  g_assert_cmpuint (byte_offset_uint (text, n_chars, 100), ==, 8);
  g_assert_cmpuint (byte_offset_uint (text, n_chars, G_MAXUINT), ==, 8);
}

static void
test_byte_offset_int (void)
{
  const gchar *text = "a한😀";
  glong n_chars = g_utf8_strlen (text, -1);

  g_assert_cmpuint (byte_offset_int (text, n_chars, -100), ==, 0);
  g_assert_cmpuint (byte_offset_int (text, n_chars, G_MININT), ==, 0);
  g_assert_cmpuint (byte_offset_int (text, n_chars, 0), ==, 0);
  g_assert_cmpuint (byte_offset_int (text, n_chars, 1), ==, 1);
  g_assert_cmpuint (byte_offset_int (text, n_chars, 2), ==, 4);
  g_assert_cmpuint (byte_offset_int (text, n_chars, 3), ==, 8);
  g_assert_cmpuint (byte_offset_int (text, n_chars, 100), ==, 8);
  g_assert_cmpuint (byte_offset_int (text, n_chars, G_MAXINT), ==, 8);
}

static void
test_v2_surrounding_and_delete (void)
{
  const gchar *text = "a한😀b";
  uint32_t before = 0;
  uint32_t after = 0;

  /* Valid UTF-8 cursor boundaries: 0, 1, 4, 8, 9 */
  g_assert_true (nimf_wayland_surrounding_is_valid (text, 0));
  g_assert_true (nimf_wayland_surrounding_is_valid (text, 1));
  g_assert_true (nimf_wayland_surrounding_is_valid (text, 4));
  g_assert_true (nimf_wayland_surrounding_is_valid (text, 8));
  g_assert_true (nimf_wayland_surrounding_is_valid (text, 9));

  /* Mid-character byte offsets and out-of-bounds must be rejected. */
  g_assert_false (nimf_wayland_surrounding_is_valid (text, 2));
  g_assert_false (nimf_wayland_surrounding_is_valid (text, 5));
  g_assert_false (nimf_wayland_surrounding_is_valid (text, 10));
  g_assert_false (nimf_wayland_surrounding_is_valid (NULL, 0));

  /* Cursor at char 2 (byte 4, right after "a한"): delete 1 char before and 1 after. */
  g_assert_true (nimf_wayland_v2_delete_lengths (text, 4, -1, 2, &before, &after));
  g_assert_cmpuint (before, ==, 3);
  g_assert_cmpuint (after, ==, 4);

  /* Delete strictly before cursor (offset -2, n_chars 2 -> "a한" = 4 bytes). */
  g_assert_true (nimf_wayland_v2_delete_lengths (text, 4, -2, 2, &before, &after));
  g_assert_cmpuint (before, ==, 4);
  g_assert_cmpuint (after, ==, 0);

  /* Disjoint ranges that do not touch the cursor are rejected by v2 semantics. */
  g_assert_false (nimf_wayland_v2_delete_lengths (text, 4, 1, 1, &before, &after));
  g_assert_false (nimf_wayland_v2_delete_lengths (text, 4, -2, 1, &before, &after));
  g_assert_false (nimf_wayland_v2_delete_lengths (text, 4, -3, 3, &before, &after));
}

static void
test_xkb_locked_modifiers (void)
{
  struct xkb_context *ctx;
  struct xkb_keymap  *keymap;
  struct xkb_state   *state;
  NimfWaylandModMasks masks;
  xkb_mod_mask_t      locked;
  NimfModifierType    mods;

  ctx = xkb_context_new (XKB_CONTEXT_NO_FLAGS);
  g_assert_nonnull (ctx);

  keymap = xkb_keymap_new_from_names (ctx, NULL, XKB_KEYMAP_COMPILE_NO_FLAGS);
  g_assert_nonnull (keymap);

  state = xkb_state_new (keymap);
  g_assert_nonnull (state);

  nimf_wayland_mod_masks_init (&masks, keymap);
  g_assert_cmpuint (masks.lock_mask, !=, 0);
  g_assert_cmpuint (masks.mod2_mask, !=, 0);

  /* Verify non-NUL-terminated buffer compilation matches the keymap helper. */
  gchar *keymap_str = xkb_keymap_get_as_string (keymap, XKB_KEYMAP_FORMAT_TEXT_V1);
  size_t keymap_len = strlen (keymap_str);
  gchar *raw_buf = g_malloc (keymap_len);
  memcpy (raw_buf, keymap_str, keymap_len);
  struct xkb_keymap *from_buf =
    xkb_keymap_new_from_buffer (ctx, raw_buf, strnlen (raw_buf, keymap_len),
                                XKB_KEYMAP_FORMAT_TEXT_V1,
                                XKB_KEYMAP_COMPILE_NO_FLAGS);
  g_assert_nonnull (from_buf);
  xkb_keymap_unref (from_buf);
  g_free (raw_buf);
  g_free (keymap_str);

  locked = masks.lock_mask | masks.mod2_mask;
  xkb_state_update_mask (state, masks.shift_mask, masks.control_mask, locked,
                         0, 0, 0);
  mods = nimf_wayland_modifiers_from_xkb_state (state, &masks);
  g_assert_true ((mods & NIMF_SHIFT_MASK) != 0);
  g_assert_true ((mods & NIMF_CONTROL_MASK) != 0);
  g_assert_true ((mods & NIMF_LOCK_MASK) != 0);
  g_assert_true ((mods & NIMF_MOD2_MASK) != 0);

  xkb_state_update_mask (state, 0, 0, masks.lock_mask, 0, 0, 0);
  mods = nimf_wayland_modifiers_from_xkb_state (state, &masks);
  g_assert_cmpuint (mods, ==, NIMF_LOCK_MASK);

  xkb_state_update_mask (state, 0, 0, masks.mod2_mask, 0, 0, 0);
  mods = nimf_wayland_modifiers_from_xkb_state (state, &masks);
  g_assert_cmpuint (mods, ==, NIMF_MOD2_MASK);

  xkb_state_unref (state);
  xkb_keymap_unref (keymap);
  xkb_context_unref (ctx);
}

#ifdef HAVE_WAYLAND_SERVER_TESTS
typedef struct
{
  struct wl_display  *display;
  struct wl_resource *im_resource;
  struct wl_resource *grab_resource;
  struct wl_resource *vk_resource;
  gint                stop;
  gint                got_im;
  gint                got_grab;
  gint                got_vk;
  gint                got_vk_keymap;
} MockV2Compositor;

static void
mock_vk_keymap (G_GNUC_UNUSED struct wl_client   *client,
                struct wl_resource               *resource,
                G_GNUC_UNUSED uint32_t            format,
                int32_t                           fd,
                G_GNUC_UNUSED uint32_t            size)
{
  MockV2Compositor *comp = wl_resource_get_user_data (resource);
  if (fd >= 0)
    close (fd);
  g_atomic_int_inc (&comp->got_vk_keymap);
}

static void
mock_vk_key (G_GNUC_UNUSED struct wl_client   *client,
             G_GNUC_UNUSED struct wl_resource *resource,
             G_GNUC_UNUSED uint32_t            time,
             G_GNUC_UNUSED uint32_t            key,
             G_GNUC_UNUSED uint32_t            state)
{
}

static void
mock_vk_modifiers (G_GNUC_UNUSED struct wl_client   *client,
                   G_GNUC_UNUSED struct wl_resource *resource,
                   G_GNUC_UNUSED uint32_t            mods_depressed,
                   G_GNUC_UNUSED uint32_t            mods_latched,
                   G_GNUC_UNUSED uint32_t            mods_locked,
                   G_GNUC_UNUSED uint32_t            group)
{
}

static void
mock_vk_destroy (G_GNUC_UNUSED struct wl_client *client,
                 struct wl_resource             *resource)
{
  wl_resource_destroy (resource);
}

static const struct zwp_virtual_keyboard_v1_interface mock_vk_iface = {
  .keymap    = mock_vk_keymap,
  .key       = mock_vk_key,
  .modifiers = mock_vk_modifiers,
  .destroy   = mock_vk_destroy,
};

static void
mock_vk_manager_create (struct wl_client   *client,
                        struct wl_resource *resource,
                        G_GNUC_UNUSED struct wl_resource *seat,
                        uint32_t            id)
{
  MockV2Compositor *comp = wl_resource_get_user_data (resource);
  struct wl_resource *vk = wl_resource_create (client,
                                               &zwp_virtual_keyboard_v1_interface,
                                               1, id);
  wl_resource_set_implementation (vk, &mock_vk_iface, comp, NULL);
  comp->vk_resource = vk;
  g_atomic_int_inc (&comp->got_vk);
}

static const struct zwp_virtual_keyboard_manager_v1_interface mock_vk_manager_iface = {
  .create_virtual_keyboard = mock_vk_manager_create,
};

static void
mock_grab_release (G_GNUC_UNUSED struct wl_client *client,
                   struct wl_resource             *resource)
{
  wl_resource_destroy (resource);
}

static const struct zwp_input_method_keyboard_grab_v2_interface mock_grab_iface = {
  .release = mock_grab_release,
};

static void
mock_im_commit_string (G_GNUC_UNUSED struct wl_client   *client,
                       G_GNUC_UNUSED struct wl_resource *resource,
                       G_GNUC_UNUSED const char         *text)
{
}

static void
mock_im_set_preedit_string (G_GNUC_UNUSED struct wl_client   *client,
                            G_GNUC_UNUSED struct wl_resource *resource,
                            G_GNUC_UNUSED const char         *text,
                            G_GNUC_UNUSED int32_t             cursor_begin,
                            G_GNUC_UNUSED int32_t             cursor_end)
{
}

static void
mock_im_delete_surrounding (G_GNUC_UNUSED struct wl_client   *client,
                            G_GNUC_UNUSED struct wl_resource *resource,
                            G_GNUC_UNUSED uint32_t            before_length,
                            G_GNUC_UNUSED uint32_t            after_length)
{
}

static void
mock_im_commit (G_GNUC_UNUSED struct wl_client   *client,
                G_GNUC_UNUSED struct wl_resource *resource,
                G_GNUC_UNUSED uint32_t            serial)
{
}

static void
mock_im_get_popup (G_GNUC_UNUSED struct wl_client   *client,
                   G_GNUC_UNUSED struct wl_resource *resource,
                   G_GNUC_UNUSED uint32_t            id,
                   G_GNUC_UNUSED struct wl_resource *surface)
{
}

static void
mock_im_grab_keyboard (struct wl_client   *client,
                       struct wl_resource *resource,
                       uint32_t            keyboard_id)
{
  MockV2Compositor *comp = wl_resource_get_user_data (resource);
  struct wl_resource *grab = wl_resource_create (client,
                                                 &zwp_input_method_keyboard_grab_v2_interface,
                                                 1, keyboard_id);
  wl_resource_set_implementation (grab, &mock_grab_iface, comp, NULL);
  comp->grab_resource = grab;
  g_atomic_int_inc (&comp->got_grab);

  struct xkb_context *ctx = xkb_context_new (XKB_CONTEXT_NO_FLAGS);
  struct xkb_keymap  *keymap = xkb_keymap_new_from_names (ctx, NULL,
                                                          XKB_KEYMAP_COMPILE_NO_FLAGS);
  char *keymap_str = xkb_keymap_get_as_string (keymap, XKB_KEYMAP_FORMAT_TEXT_V1);
  size_t len = strlen (keymap_str) + 1;
  gchar *tmpl = g_build_filename (g_get_tmp_dir (), "nimf-wl-keymap-XXXXXX", NULL);
  int fd = g_mkstemp (tmpl);
  g_unlink (tmpl);
  g_free (tmpl);
  g_assert_cmpint (fd, >=, 0);
  g_assert_cmpint (write (fd, keymap_str, len), ==, (gssize) len);
  zwp_input_method_keyboard_grab_v2_send_keymap (grab,
                                                 WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1,
                                                 fd, (uint32_t) len);
  close (fd);
  free (keymap_str);
  xkb_keymap_unref (keymap);
  xkb_context_unref (ctx);
}

static void
mock_im_destroy (G_GNUC_UNUSED struct wl_client *client,
                 struct wl_resource             *resource)
{
  wl_resource_destroy (resource);
}

static const struct zwp_input_method_v2_interface mock_im_iface = {
  .commit_string           = mock_im_commit_string,
  .set_preedit_string      = mock_im_set_preedit_string,
  .delete_surrounding_text = mock_im_delete_surrounding,
  .commit                  = mock_im_commit,
  .get_input_popup_surface = mock_im_get_popup,
  .grab_keyboard           = mock_im_grab_keyboard,
  .destroy                 = mock_im_destroy,
};

static void
mock_im_manager_get_im (struct wl_client   *client,
                        struct wl_resource *resource,
                        G_GNUC_UNUSED struct wl_resource *seat,
                        uint32_t            id)
{
  MockV2Compositor *comp = wl_resource_get_user_data (resource);
  struct wl_resource *im = wl_resource_create (client,
                                               &zwp_input_method_v2_interface,
                                               1, id);
  wl_resource_set_implementation (im, &mock_im_iface, comp, NULL);
  comp->im_resource = im;
  g_atomic_int_inc (&comp->got_im);

  zwp_input_method_v2_send_activate (im);
  zwp_input_method_v2_send_surrounding_text (im, "a한b", 4, 4);
  zwp_input_method_v2_send_done (im);
}

static void
mock_im_manager_destroy (G_GNUC_UNUSED struct wl_client *client,
                         struct wl_resource             *resource)
{
  wl_resource_destroy (resource);
}

static const struct zwp_input_method_manager_v2_interface mock_im_manager_iface = {
  .get_input_method = mock_im_manager_get_im,
  .destroy          = mock_im_manager_destroy,
};

static void
bind_seat (struct wl_client *client, void *data, uint32_t version, uint32_t id)
{
  struct wl_resource *res = wl_resource_create (client, &wl_seat_interface,
                                                MIN (version, 1), id);
  wl_resource_set_implementation (res, NULL, data, NULL);
}

static void
bind_im_manager_v2 (struct wl_client *client, void *data, uint32_t version, uint32_t id)
{
  struct wl_resource *res = wl_resource_create (client,
                                                &zwp_input_method_manager_v2_interface,
                                                MIN (version, 1), id);
  wl_resource_set_implementation (res, &mock_im_manager_iface, data, NULL);
}

static void
bind_vk_manager_v1 (struct wl_client *client, void *data, uint32_t version, uint32_t id)
{
  struct wl_resource *res = wl_resource_create (client,
                                                &zwp_virtual_keyboard_manager_v1_interface,
                                                MIN (version, 1), id);
  wl_resource_set_implementation (res, &mock_vk_manager_iface, data, NULL);
}

static gpointer
serve_v2 (gpointer data)
{
  MockV2Compositor *comp = data;
  struct wl_event_loop *loop = wl_display_get_event_loop (comp->display);

  while (!g_atomic_int_get (&comp->stop))
  {
    wl_event_loop_dispatch (loop, 10);
    wl_display_flush_clients (comp->display);
  }
  return NULL;
}

static void
test_v2_compositor_handshake (void)
{
  if (!g_file_test (NIMF_WAYLAND_MODULE_PATH, G_FILE_TEST_EXISTS))
  {
    g_test_skip ("libnimf-wayland.so not built yet");
    return;
  }

  g_autofree gchar *runtime_dir = g_dir_make_tmp ("nimf-wl-v2-test-XXXXXX", NULL);
  g_assert_nonnull (runtime_dir);
  g_autofree gchar *schema_dir = g_build_filename (runtime_dir, "schemas", NULL);
  g_assert_cmpint (g_mkdir_with_parents (schema_dir, 0700), ==, 0);

  gchar *compile_argv[] = {
    "glib-compile-schemas",
    "--targetdir", schema_dir,
    LIBNIMF_SCHEMA_SRCDIR,
    NULL
  };
  gint exit_status = 0;
  g_assert_true (g_spawn_sync (NULL, compile_argv, NULL, G_SPAWN_SEARCH_PATH,
                               NULL, NULL, NULL, NULL, &exit_status, NULL));
  g_assert_cmpint (exit_status, ==, 0);

  g_setenv ("GSETTINGS_SCHEMA_DIR", schema_dir, TRUE);
  g_setenv ("GSETTINGS_BACKEND", "memory", TRUE);
  g_setenv ("XDG_RUNTIME_DIR", runtime_dir, TRUE);
  g_setenv ("XDG_SESSION_TYPE", "wayland", TRUE);

  NimfServer *server = g_object_new (NIMF_TYPE_SERVER, NULL);
  g_assert_nonnull (server);

  MockV2Compositor comp = { .display = wl_display_create () };
  g_assert_nonnull (comp.display);
  wl_global_create (comp.display, &wl_seat_interface, 1, &comp, bind_seat);
  wl_global_create (comp.display, &zwp_input_method_manager_v2_interface, 1,
                    &comp, bind_im_manager_v2);
  wl_global_create (comp.display, &zwp_virtual_keyboard_manager_v1_interface, 1,
                    &comp, bind_vk_manager_v1);

  const char *socket_name = wl_display_add_socket_auto (comp.display);
  g_assert_nonnull (socket_name);
  g_setenv ("WAYLAND_DISPLAY", socket_name, TRUE);

  GThread *thread = g_thread_new ("mock-wl-v2", serve_v2, &comp);

  NimfModule *module = nimf_module_new (NIMF_WAYLAND_MODULE_PATH);
  g_assert_true (g_type_module_use (G_TYPE_MODULE (module)));

  NimfService *service = g_object_new (module->type, NULL);
  g_assert_true (nimf_service_start (service));
  g_assert_true (nimf_service_is_active (service));

  /* Pump the default main context until activate -> done -> grab -> keymap completes. */
  for (gint i = 0; i < 200 && g_atomic_int_get (&comp.got_vk_keymap) == 0; i++)
  {
    while (g_main_context_iteration (NULL, FALSE))
      ;
    g_usleep (5000);
  }

  g_assert_cmpint (g_atomic_int_get (&comp.got_im), ==, 1);
  g_assert_cmpint (g_atomic_int_get (&comp.got_grab), ==, 1);
  g_assert_cmpint (g_atomic_int_get (&comp.got_vk), ==, 1);
  g_assert_cmpint (g_atomic_int_get (&comp.got_vk_keymap), ==, 1);

  nimf_service_stop (service);
  g_assert_false (nimf_service_is_active (service));
  g_object_unref (service);
  g_object_unref (server);

  g_atomic_int_set (&comp.stop, 1);
  g_thread_join (thread);
  wl_display_destroy_clients (comp.display);
  wl_display_destroy (comp.display);

  g_autofree gchar *compiled = g_build_filename (schema_dir, "gschemas.compiled", NULL);
  g_unlink (compiled);
  g_rmdir (schema_dir);
  g_rmdir (runtime_dir);
}
#endif

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/wayland/ic/byte_offset_uint", test_byte_offset_uint);
  g_test_add_func ("/wayland/ic/byte_offset_int", test_byte_offset_int);
  g_test_add_func ("/wayland/ic/v2_surrounding_and_delete", test_v2_surrounding_and_delete);
  g_test_add_func ("/wayland/ic/xkb_locked_modifiers", test_xkb_locked_modifiers);
#ifdef HAVE_WAYLAND_SERVER_TESTS
  g_test_add_func ("/wayland/v2/compositor_handshake", test_v2_compositor_handshake);
#endif
  return g_test_run ();
}
