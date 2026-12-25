/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * test-wayland-ic.c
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

#include <string.h>
#include "nimfx-wayland-helpers.h"

#ifdef HAVE_WAYLAND_SERVER_TESTS
#include <fcntl.h>
#include <glib/gstdio.h>
#include <unistd.h>
#include <wayland-server.h>
#include "nimfx-module-private.h"
#include "nimfx-server-private.h"
#include "input-method-unstable-v1-server-protocol.h"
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
  g_assert_true (nimfx_wayland_surrounding_is_valid (text, 0));
  g_assert_true (nimfx_wayland_surrounding_is_valid (text, 1));
  g_assert_true (nimfx_wayland_surrounding_is_valid (text, 4));
  g_assert_true (nimfx_wayland_surrounding_is_valid (text, 8));
  g_assert_true (nimfx_wayland_surrounding_is_valid (text, 9));

  /* Mid-character byte offsets and out-of-bounds must be rejected. */
  g_assert_false (nimfx_wayland_surrounding_is_valid (text, 2));
  g_assert_false (nimfx_wayland_surrounding_is_valid (text, 5));
  g_assert_false (nimfx_wayland_surrounding_is_valid (text, 10));
  g_assert_false (nimfx_wayland_surrounding_is_valid (NULL, 0));

  /* Cursor at char 2 (byte 4, right after "a한"): delete 1 char before and 1 after. */
  g_assert_true (nimfx_wayland_v2_delete_lengths (text, 4, -1, 2, &before, &after));
  g_assert_cmpuint (before, ==, 3);
  g_assert_cmpuint (after, ==, 4);

  /* Delete strictly before cursor (offset -2, n_chars 2 -> "a한" = 4 bytes). */
  g_assert_true (nimfx_wayland_v2_delete_lengths (text, 4, -2, 2, &before, &after));
  g_assert_cmpuint (before, ==, 4);
  g_assert_cmpuint (after, ==, 0);

  /* Disjoint ranges that do not touch the cursor are rejected by v2 semantics. */
  g_assert_false (nimfx_wayland_v2_delete_lengths (text, 4, 1, 1, &before, &after));
  g_assert_false (nimfx_wayland_v2_delete_lengths (text, 4, -2, 1, &before, &after));
  g_assert_false (nimfx_wayland_v2_delete_lengths (text, 4, -3, 3, &before, &after));
}

static void
test_xkb_locked_modifiers (void)
{
  struct xkb_context  *ctx;
  struct xkb_keymap   *keymap;
  struct xkb_state    *state;
  NimfxWaylandModMasks masks;
  xkb_mod_mask_t       locked;
  NimfxModifierType    mods;

  ctx = xkb_context_new (XKB_CONTEXT_NO_FLAGS);
  g_assert_nonnull (ctx);

  keymap = xkb_keymap_new_from_names (ctx, NULL, XKB_KEYMAP_COMPILE_NO_FLAGS);
  g_assert_nonnull (keymap);

  state = xkb_state_new (keymap);
  g_assert_nonnull (state);

  nimfx_wayland_mod_masks_init (&masks, keymap);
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
  mods = nimfx_wayland_modifiers_from_xkb_state (state, &masks);
  g_assert_true ((mods & NIMFX_SHIFT_MASK) != 0);
  g_assert_true ((mods & NIMFX_CONTROL_MASK) != 0);
  g_assert_true ((mods & NIMFX_LOCK_MASK) != 0);
  g_assert_true ((mods & NIMFX_MOD2_MASK) != 0);

  xkb_state_update_mask (state, 0, 0, masks.lock_mask, 0, 0, 0);
  mods = nimfx_wayland_modifiers_from_xkb_state (state, &masks);
  g_assert_cmpuint (mods, ==, NIMFX_LOCK_MASK);

  xkb_state_update_mask (state, 0, 0, masks.mod2_mask, 0, 0, 0);
  mods = nimfx_wayland_modifiers_from_xkb_state (state, &masks);
  g_assert_cmpuint (mods, ==, NIMFX_MOD2_MASK);

  xkb_state_unref (state);
  xkb_keymap_unref (keymap);
  xkb_context_unref (ctx);
}

#ifdef HAVE_WAYLAND_SERVER_TESTS
typedef struct
{
  struct wl_display  *display;
  struct wl_global   *im_global;
  struct wl_resource *im_resource;
  struct wl_resource *grab_resource;
  struct wl_resource *vk_resource;
  struct wl_resource *keyboard_resource;  /* of input-method-v1 */
  struct wl_resource *context_resource;   /* of input-method-v1 */
  gint                stop;
  gint                got_im;
  gint                got_grab;
  gint                got_vk;
  gint                got_vk_keymap;
  gint                got_keyboard;
  GAsyncQueue        *calls;  /* functions to run in the compositor thread */
  GMutex              lock;
  GPtrArray          *log;    /* requests from the input method, in order */
} MockV2Compositor;

typedef void (* MockCall) (MockV2Compositor *comp);

static void
mock_log (MockV2Compositor *comp, const gchar *format, ...)
{
  va_list args;

  va_start (args, format);
  g_mutex_lock (&comp->lock);
  g_ptr_array_add (comp->log, g_strdup_vprintf (format, args));
  g_mutex_unlock (&comp->lock);
  va_end (args);
}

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
             struct wl_resource               *resource,
             G_GNUC_UNUSED uint32_t            time,
             uint32_t                          key,
             uint32_t                          state)
{
  mock_log (wl_resource_get_user_data (resource), "key %u %s", key,
            state == WL_KEYBOARD_KEY_STATE_RELEASED ? "up" : "down");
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
  MockV2Compositor *comp = wl_resource_get_user_data (resource);

  mock_log (comp, "ungrab");
  comp->grab_resource = NULL;
  wl_resource_destroy (resource);
}

static const struct zwp_input_method_keyboard_grab_v2_interface mock_grab_iface = {
  .release = mock_grab_release,
};

static void
mock_im_commit_string (G_GNUC_UNUSED struct wl_client   *client,
                       struct wl_resource               *resource,
                       const char                       *text)
{
  mock_log (wl_resource_get_user_data (resource), "text %s", text);
}

static void
mock_im_set_preedit_string (G_GNUC_UNUSED struct wl_client   *client,
                            struct wl_resource               *resource,
                            const char                       *text,
                            G_GNUC_UNUSED int32_t             cursor_begin,
                            G_GNUC_UNUSED int32_t             cursor_end)
{
  mock_log (wl_resource_get_user_data (resource), "preedit %s", text);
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
                struct wl_resource               *resource,
                G_GNUC_UNUSED uint32_t            serial)
{
  mock_log (wl_resource_get_user_data (resource), "commit");
}

static void
mock_im_get_popup (G_GNUC_UNUSED struct wl_client   *client,
                   G_GNUC_UNUSED struct wl_resource *resource,
                   G_GNUC_UNUSED uint32_t            id,
                   G_GNUC_UNUSED struct wl_resource *surface)
{
}

static int
mock_open_keymap (uint32_t *size)
{
  struct xkb_context *ctx = xkb_context_new (XKB_CONTEXT_NO_FLAGS);
  struct xkb_keymap  *keymap = xkb_keymap_new_from_names (ctx, NULL,
                                                          XKB_KEYMAP_COMPILE_NO_FLAGS);
  char *keymap_str = xkb_keymap_get_as_string (keymap, XKB_KEYMAP_FORMAT_TEXT_V1);
  size_t len = strlen (keymap_str) + 1;
  gchar *tmpl = g_build_filename (g_get_tmp_dir (), "nimfx-wl-keymap-XXXXXX", NULL);
  int fd = g_mkstemp (tmpl);

  g_assert_cmpint (fd, >=, 0);
  g_unlink (tmpl);
  g_free (tmpl);
  g_assert_cmpint (write (fd, keymap_str, len), ==, (gssize) len);
  free (keymap_str);
  xkb_keymap_unref (keymap);
  xkb_context_unref (ctx);

  *size = (uint32_t) len;
  return fd;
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
  uint32_t size;
  int fd = mock_open_keymap (&size);

  wl_resource_set_implementation (grab, &mock_grab_iface, comp, NULL);
  comp->grab_resource = grab;
  g_atomic_int_inc (&comp->got_grab);

  zwp_input_method_keyboard_grab_v2_send_keymap (grab,
                                                 WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1,
                                                 fd, size);
  close (fd);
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

/* input-method-v1 as KWin implements it */
static void
mock_context_commit_string (G_GNUC_UNUSED struct wl_client   *client,
                            struct wl_resource               *resource,
                            G_GNUC_UNUSED uint32_t            serial,
                            const char                       *text)
{
  mock_log (wl_resource_get_user_data (resource), "text %s", text);
}

static void
mock_context_preedit_string (G_GNUC_UNUSED struct wl_client   *client,
                             struct wl_resource               *resource,
                             G_GNUC_UNUSED uint32_t            serial,
                             const char                       *text,
                             G_GNUC_UNUSED const char         *commit)
{
  mock_log (wl_resource_get_user_data (resource), "preedit %s", text);
}

static void
mock_context_preedit_styling (G_GNUC_UNUSED struct wl_client   *client,
                              G_GNUC_UNUSED struct wl_resource *resource,
                              G_GNUC_UNUSED uint32_t            index,
                              G_GNUC_UNUSED uint32_t            length,
                              G_GNUC_UNUSED uint32_t            style)
{
}

static void
mock_context_preedit_cursor (G_GNUC_UNUSED struct wl_client   *client,
                             G_GNUC_UNUSED struct wl_resource *resource,
                             G_GNUC_UNUSED int32_t             index)
{
}

static void
mock_keyboard_release (G_GNUC_UNUSED struct wl_client *client,
                       struct wl_resource             *resource)
{
  wl_resource_destroy (resource);
}

static const struct wl_keyboard_interface mock_keyboard_iface = {
  .release = mock_keyboard_release,
};

static void
mock_keyboard_destroyed (struct wl_resource *resource)
{
  MockV2Compositor *comp = wl_resource_get_user_data (resource);

  if (comp->keyboard_resource == resource)
    comp->keyboard_resource = NULL;
}

static void
mock_context_grab_keyboard (struct wl_client   *client,
                            struct wl_resource *resource,
                            uint32_t            id)
{
  MockV2Compositor *comp = wl_resource_get_user_data (resource);
  /* KWin ignores that the client expects version 1 here. */
  struct wl_resource *keyboard = wl_resource_create (client,
                                                     &wl_keyboard_interface,
                                                     10, id);
  uint32_t size;
  int fd = mock_open_keymap (&size);

  wl_resource_set_implementation (keyboard, &mock_keyboard_iface, comp,
                                  mock_keyboard_destroyed);
  comp->keyboard_resource = keyboard;
  wl_keyboard_send_repeat_info (keyboard, 0, 60);
  wl_keyboard_send_keymap (keyboard, WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1, fd, size);
  close (fd);
  g_atomic_int_inc (&comp->got_keyboard);
}

static void
mock_context_key (G_GNUC_UNUSED struct wl_client   *client,
                  struct wl_resource               *resource,
                  G_GNUC_UNUSED uint32_t            serial,
                  G_GNUC_UNUSED uint32_t            time,
                  uint32_t                          key,
                  uint32_t                          state)
{
  static const gchar *names[] = { "up", "down", "repeat" };

  g_assert_cmpuint (state, <, G_N_ELEMENTS (names));
  mock_log (wl_resource_get_user_data (resource), "key %u %s", key, names[state]);
}

static void
mock_context_destroy (G_GNUC_UNUSED struct wl_client *client,
                      struct wl_resource             *resource)
{
  wl_resource_destroy (resource);
}

static const struct zwp_input_method_context_v1_interface mock_context_iface = {
  .destroy         = mock_context_destroy,
  .commit_string   = mock_context_commit_string,
  .preedit_string  = mock_context_preedit_string,
  .preedit_styling = mock_context_preedit_styling,
  .preedit_cursor  = mock_context_preedit_cursor,
  .grab_keyboard   = mock_context_grab_keyboard,
  .key             = mock_context_key,
};

static void
bind_im_v1 (struct wl_client *client, void *data, G_GNUC_UNUSED uint32_t version, uint32_t id)
{
  struct wl_resource *im = wl_resource_create (client,
                                               &zwp_input_method_v1_interface,
                                               1, id);
  struct wl_resource *context = wl_resource_create (client,
                                                    &zwp_input_method_context_v1_interface,
                                                    1, 0);

  wl_resource_set_implementation (im, NULL, data, NULL);
  wl_resource_set_implementation (context, &mock_context_iface, data, NULL);
  ((MockV2Compositor *) data)->context_resource = context;
  zwp_input_method_v1_send_activate (im, context);
}

static void
switch_to_v1 (MockV2Compositor *comp)
{
  wl_global_destroy (comp->im_global);
  comp->im_global = wl_global_create (comp->display, &zwp_input_method_v1_interface,
                                      1, comp, bind_im_v1);
}

static gpointer
serve_v2 (gpointer data)
{
  MockV2Compositor *comp = data;
  struct wl_event_loop *loop = wl_display_get_event_loop (comp->display);

  while (!g_atomic_int_get (&comp->stop))
  {
    MockCall call;

    while ((call = (MockCall) g_async_queue_try_pop (comp->calls)) != NULL)
      call (comp);

    wl_display_flush_clients (comp->display);
    wl_event_loop_dispatch (loop, 5);
  }
  return NULL;
}

/* Composes one jamo per "z" like a Hangul engine and leaves other keys alone. */
typedef struct
{
  NimfxEngine parent_instance;
  const gchar *id;
  gboolean    composing;
  gboolean    consume_releases;
} TestEngine;

typedef struct
{
  NimfxEngineClass parent_class;
} TestEngineClass;

static GType test_engine_get_type (void);
G_DEFINE_TYPE (TestEngine, test_engine, NIMFX_TYPE_ENGINE)

#define TEST_KEY_BACKSPACE 14
#define TEST_KEY_ENTER     28
#define TEST_KEY_Z         44
#define TEST_KEY_F9        67
#define TEST_KEY_F10       68
#define TEST_KEY_HANGUL    122  /* a default hotkey */

static void
test_engine_set_composing (TestEngine     *self,
                           NimfxServiceIC *ic,
                           gboolean        composing)
{
  NimfxPreeditAttr *attrs[] = { NULL };

  self->composing = composing;
  nimfx_engine_emit_preedit_changed (NIMFX_ENGINE (self), ic,
                                     composing ? "ㅋ" : "", attrs,
                                     composing ? 1 : 0);
}

static void
test_engine_reset (NimfxEngine    *engine,
                   NimfxServiceIC *ic)
{
  TestEngine *self = (TestEngine *) engine;

  if (!self->composing)
    return;

  nimfx_engine_emit_commit (engine, ic, "ㅋ");
  test_engine_set_composing (self, ic, FALSE);
}

static gboolean
test_engine_filter_event (NimfxEngine    *engine,
                          NimfxServiceIC *ic,
                          NimfxEvent     *event)
{
  TestEngine *self = (TestEngine *) engine;

  if (event->key.type == NIMFX_EVENT_KEY_RELEASE)
    return self->consume_releases;

  if (event->key.hardware_keycode == TEST_KEY_Z + 8)
  {
    if (self->composing)
      nimfx_engine_emit_commit (engine, ic, "ㅋ");
    test_engine_set_composing (self, ic, TRUE);
    return TRUE;
  }

  if (event->key.hardware_keycode == TEST_KEY_BACKSPACE + 8 && self->composing)
  {
    test_engine_set_composing (self, ic, FALSE);
    return TRUE;
  }

  test_engine_reset (engine, ic);
  return FALSE;
}

static const gchar *
test_engine_get_id (NimfxEngine *engine)
{
  return ((TestEngine *) engine)->id;
}

static const gchar *
test_engine_get_icon_name (G_GNUC_UNUSED NimfxEngine *engine)
{
  return "test-icon";
}

static void
test_engine_init (TestEngine *self)
{
  /* The default value of the default-engine setting. */
  self->id = "nimfx-system-keyboard";
}

static void
test_engine_class_init (TestEngineClass *klass)
{
  NimfxEngineClass *engine_class = NIMFX_ENGINE_CLASS (klass);

  engine_class->filter_event  = test_engine_filter_event;
  engine_class->reset         = test_engine_reset;
  engine_class->get_id        = test_engine_get_id;
  engine_class->get_icon_name = test_engine_get_icon_name;
}

/* A context of another program */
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
  return "test-service";
}

static void
test_ic_init (G_GNUC_UNUSED TestIC *self)
{
}

static void
test_ic_class_init (TestICClass *klass)
{
  NIMFX_SERVICE_IC_CLASS (klass)->get_service_id = test_ic_get_service_id;
}

/* One daemon session shared by the v2 tests, since the module can register its
 * type only once in a process. */
static struct
{
  gboolean          started;
  gchar            *runtime_dir;
  gchar            *schema_dir;
  NimfxServer      *server;
  NimfxService     *service;
  TestEngine       *engine;
  gchar            *tray_icon;
  guint             tray_changes;
  MockV2Compositor  comp;
  GThread          *thread;
} v2;

static void
pump (guint milliseconds)
{
  gint64 end = g_get_monotonic_time () + milliseconds * 1000;

  do
  {
    while (g_main_context_iteration (NULL, FALSE))
      ;
    g_usleep (2000);
  } while (g_get_monotonic_time () < end);
}

static void
on_compositor (MockCall call)
{
  g_async_queue_push (v2.comp.calls, (gpointer) call);
}

static guint
count_logged (const gchar *entry)
{
  guint count = 0;

  g_mutex_lock (&v2.comp.lock);
  for (guint i = 0; i < v2.comp.log->len; i++)
    count += g_str_equal (g_ptr_array_index (v2.comp.log, i), entry);
  g_mutex_unlock (&v2.comp.lock);

  return count;
}

static gboolean
wait_logged (const gchar *entry,
             guint        count)
{
  for (guint i = 0; i < 400 && count_logged (entry) < count; i++)
    pump (5);

  return count_logged (entry) >= count;
}

static gchar *
steal_log (void)
{
  gchar *joined;

  g_mutex_lock (&v2.comp.lock);
  g_ptr_array_add (v2.comp.log, NULL);
  joined = g_strjoinv (", ", (gchar **) v2.comp.log->pdata);
  g_ptr_array_set_size (v2.comp.log, 0);
  g_mutex_unlock (&v2.comp.lock);

  return joined;
}

static void
mock_send_key (MockV2Compositor *comp, uint32_t key, uint32_t state)
{
  static uint32_t serial = 100;

  serial++;
  if (comp->keyboard_resource != NULL)
  {
    wl_keyboard_send_key (comp->keyboard_resource, serial, serial * 10, key, state);
    return;
  }

  g_assert_nonnull (comp->grab_resource);
  zwp_input_method_keyboard_grab_v2_send_key (comp->grab_resource, serial,
                                              serial * 10, key, state);
}

static void press_z   (MockV2Compositor *comp) { mock_send_key (comp, TEST_KEY_Z, 1); }
static void release_z (MockV2Compositor *comp) { mock_send_key (comp, TEST_KEY_Z, 0); }
static void press_f9       (MockV2Compositor *comp) { mock_send_key (comp, TEST_KEY_F9, 1); }
static void release_f9     (MockV2Compositor *comp) { mock_send_key (comp, TEST_KEY_F9, 0); }
static void press_f10      (MockV2Compositor *comp) { mock_send_key (comp, TEST_KEY_F10, 1); }
static void release_f10    (MockV2Compositor *comp) { mock_send_key (comp, TEST_KEY_F10, 0); }
static void press_hangul   (MockV2Compositor *comp) { mock_send_key (comp, TEST_KEY_HANGUL, 1); }
static void release_hangul (MockV2Compositor *comp) { mock_send_key (comp, TEST_KEY_HANGUL, 0); }
static void press_enter       (MockV2Compositor *comp) { mock_send_key (comp, TEST_KEY_ENTER, 1); }
static void release_enter     (MockV2Compositor *comp) { mock_send_key (comp, TEST_KEY_ENTER, 0); }
static void press_backspace   (MockV2Compositor *comp) { mock_send_key (comp, TEST_KEY_BACKSPACE, 1); }
static void release_backspace (MockV2Compositor *comp) { mock_send_key (comp, TEST_KEY_BACKSPACE, 0); }
/* The "repeated" state of wl_keyboard version 10 */
static void repeat_z         (MockV2Compositor *comp) { mock_send_key (comp, TEST_KEY_Z, 2); }
static void repeat_enter     (MockV2Compositor *comp) { mock_send_key (comp, TEST_KEY_ENTER, 2); }
static void repeat_backspace (MockV2Compositor *comp) { mock_send_key (comp, TEST_KEY_BACKSPACE, 2); }

static void
fast_repeat (MockV2Compositor *comp)
{
  if (comp->keyboard_resource != NULL)
    wl_keyboard_send_repeat_info (comp->keyboard_resource, 50, 60);
  else
    zwp_input_method_keyboard_grab_v2_send_repeat_info (comp->grab_resource, 50, 60);
}

static void
no_repeat (MockV2Compositor *comp)
{
  zwp_input_method_keyboard_grab_v2_send_repeat_info (comp->grab_resource, 0, 60);
}

static void
activate (MockV2Compositor *comp)
{
  zwp_input_method_v2_send_activate (comp->im_resource);
  zwp_input_method_v2_send_done (comp->im_resource);
}

static void
deactivate (MockV2Compositor *comp)
{
  zwp_input_method_v2_send_deactivate (comp->im_resource);
  zwp_input_method_v2_send_done (comp->im_resource);
}

static void
change_text (MockV2Compositor *comp)
{
  zwp_input_method_v2_send_surrounding_text (comp->im_resource, "ab", 0, 0);
  zwp_input_method_v2_send_text_change_cause (comp->im_resource, 1 /* other */);
  zwp_input_method_v2_send_done (comp->im_resource);
}

static void
send_content_type (MockV2Compositor *comp, uint32_t hint, uint32_t purpose)
{
  if (comp->context_resource != NULL)
  {
    zwp_input_method_context_v1_send_content_type (comp->context_resource,
                                                   hint, purpose);
    return;
  }

  zwp_input_method_v2_send_content_type (comp->im_resource, hint, purpose);
  zwp_input_method_v2_send_done (comp->im_resource);
}

static void normal_field   (MockV2Compositor *comp) { send_content_type (comp, 0x0, 0); }
static void password_field (MockV2Compositor *comp) { send_content_type (comp, 0x0, 8); }
static void hidden_field   (MockV2Compositor *comp) { send_content_type (comp, 0x40, 0); }
/* A PIN in text-input-v3, a date in text-input-v1 */
static void purpose_9      (MockV2Compositor *comp) { send_content_type (comp, 0x0, 9); }

static void
on_engine_changed (G_GNUC_UNUSED NimfxServer *server,
                   G_GNUC_UNUSED const gchar *engine_id,
                   const gchar               *icon_name,
                   G_GNUC_UNUSED gpointer     user_data)
{
  g_free (v2.tray_icon);
  v2.tray_icon = g_strdup (icon_name);
  v2.tray_changes++;
}

static gboolean
v2_session_start (void)
{
  if (v2.started)
    return TRUE;

  if (!g_file_test (NIMFX_WAYLAND_MODULE_PATH, G_FILE_TEST_EXISTS))
  {
    g_test_skip ("libnimfx-wayland.so not built yet");
    return FALSE;
  }

  v2.started = TRUE;
  v2.runtime_dir = g_dir_make_tmp ("nimfx-wl-v2-test-XXXXXX", NULL);
  g_assert_nonnull (v2.runtime_dir);
  v2.schema_dir = g_build_filename (v2.runtime_dir, "schemas", NULL);
  g_assert_cmpint (g_mkdir_with_parents (v2.schema_dir, 0700), ==, 0);

  gchar *compile_argv[] = {
    "glib-compile-schemas",
    "--targetdir", v2.schema_dir,
    LIBNIMFX_SCHEMA_SRCDIR,
    NULL
  };
  gint exit_status = 0;
  g_assert_true (g_spawn_sync (NULL, compile_argv, NULL, G_SPAWN_SEARCH_PATH,
                               NULL, NULL, NULL, NULL, &exit_status, NULL));
  g_assert_cmpint (exit_status, ==, 0);

  g_setenv ("GSETTINGS_SCHEMA_DIR", v2.schema_dir, TRUE);
  g_setenv ("GSETTINGS_BACKEND", "memory", TRUE);
  g_setenv ("XDG_RUNTIME_DIR", v2.runtime_dir, TRUE);
  g_setenv ("XDG_SESSION_TYPE", "wayland", TRUE);

  v2.server = g_object_new (NIMFX_TYPE_SERVER, NULL);
  g_assert_nonnull (v2.server);
  v2.engine = g_object_new (test_engine_get_type (), NULL);
  v2.server->priv->engines = g_list_append (v2.server->priv->engines, v2.engine);
  g_signal_connect (v2.server, "engine-changed", G_CALLBACK (on_engine_changed), NULL);

  v2.comp.display = wl_display_create ();
  g_assert_nonnull (v2.comp.display);
  v2.comp.calls = g_async_queue_new ();
  v2.comp.log = g_ptr_array_new_with_free_func (g_free);
  g_mutex_init (&v2.comp.lock);
  wl_global_create (v2.comp.display, &wl_seat_interface, 1, &v2.comp, bind_seat);
  v2.comp.im_global = wl_global_create (v2.comp.display,
                                        &zwp_input_method_manager_v2_interface,
                                        1, &v2.comp, bind_im_manager_v2);
  wl_global_create (v2.comp.display, &zwp_virtual_keyboard_manager_v1_interface, 1,
                    &v2.comp, bind_vk_manager_v1);

  const char *socket_name = wl_display_add_socket_auto (v2.comp.display);
  g_assert_nonnull (socket_name);
  g_setenv ("WAYLAND_DISPLAY", socket_name, TRUE);

  v2.thread = g_thread_new ("mock-wl-v2", serve_v2, &v2.comp);

  NimfxModule *module = nimfx_module_new (NIMFX_WAYLAND_MODULE_PATH);
  g_assert_true (g_type_module_use (G_TYPE_MODULE (module)));

  v2.service = g_object_new (module->type, NULL);
  g_assert_true (nimfx_service_start (v2.service));
  g_assert_true (nimfx_service_is_active (v2.service));

  return TRUE;
}

static void
v2_session_stop (void)
{
  if (!v2.started)
    return;

  nimfx_service_stop (v2.service);
  g_assert_false (nimfx_service_is_active (v2.service));
  g_object_unref (v2.service);
  g_object_unref (v2.server);

  g_atomic_int_set (&v2.comp.stop, 1);
  g_thread_join (v2.thread);
  wl_display_destroy_clients (v2.comp.display);
  wl_display_destroy (v2.comp.display);
  g_async_queue_unref (v2.comp.calls);
  g_ptr_array_unref (v2.comp.log);
  g_mutex_clear (&v2.comp.lock);

  g_autofree gchar *compiled = g_build_filename (v2.schema_dir, "gschemas.compiled", NULL);
  g_unlink (compiled);
  g_rmdir (v2.schema_dir);
  g_rmdir (v2.runtime_dir);
  g_free (v2.schema_dir);
  g_free (v2.runtime_dir);
  g_free (v2.tray_icon);
}

/* Leaves an active, idle input method with an empty log. */
static gboolean
v2_test_begin (void)
{
  if (!v2_session_start ())
    return FALSE;

  for (gint i = 0; i < 400 && g_atomic_int_get (&v2.comp.got_vk_keymap) == 0; i++)
    pump (5);
  g_assert_cmpint (g_atomic_int_get (&v2.comp.got_vk_keymap), >=, 1);

  v2.engine->composing = FALSE;
  v2.engine->consume_releases = FALSE;
  on_compositor (fast_repeat);
  pump (50);
  g_free (steal_log ());

  return TRUE;
}

static void
v2_reactivate (void)
{
  gint grabs = g_atomic_int_get (&v2.comp.got_vk_keymap);

  on_compositor (activate);
  for (gint i = 0; i < 400 && g_atomic_int_get (&v2.comp.got_vk_keymap) == grabs; i++)
    pump (5);
  g_assert_cmpint (g_atomic_int_get (&v2.comp.got_vk_keymap), >, grabs);
}

static void
test_v2_compositor_handshake (void)
{
  if (!v2_test_begin ())
    return;

  g_assert_cmpint (g_atomic_int_get (&v2.comp.got_im), ==, 1);
  g_assert_cmpint (g_atomic_int_get (&v2.comp.got_grab), ==, 1);
  g_assert_cmpint (g_atomic_int_get (&v2.comp.got_vk), ==, 1);
  g_assert_cmpint (g_atomic_int_get (&v2.comp.got_vk_keymap), ==, 1);
}

/* Enter closes the entry while the key is still down. */
static void
test_v2_deactivate_releases_keys (void)
{
  if (!v2_test_begin ())
    return;

  on_compositor (press_enter);
  g_assert_true (wait_logged ("key 28 down", 1));
  on_compositor (deactivate);
  g_assert_true (wait_logged ("ungrab", 1));

  g_autofree gchar *log = steal_log ();
  g_assert_cmpstr (log, ==, "key 28 down, key 28 up, ungrab");

  v2_reactivate ();
}

static void
test_v2_consumed_release_reaches_client (void)
{
  if (!v2_test_begin ())
    return;

  on_compositor (press_enter);
  g_assert_true (wait_logged ("key 28 down", 1));
  v2.engine->consume_releases = TRUE;
  on_compositor (release_enter);
  g_assert_true (wait_logged ("key 28 up", 1));

  /* A key that the engine consumed never reached the client. */
  on_compositor (press_z);
  on_compositor (release_z);
  pump (50);
  g_assert_cmpuint (count_logged ("key 44 down"), ==, 0);
  g_assert_cmpuint (count_logged ("key 44 up"), ==, 0);
}

/* The user clicks elsewhere in the text while composing. */
static void
test_v2_external_change_keeps_text (void)
{
  if (!v2_test_begin ())
    return;

  on_compositor (press_z);
  on_compositor (release_z);
  g_assert_true (wait_logged ("preedit ㅋ", 1));
  pump (30);
  g_free (steal_log ());

  on_compositor (change_text);
  g_assert_true (wait_logged ("text ㅋ", 1));
  pump (30);

  /* A commit without a preedit clears the one that the client shows. */
  g_autofree gchar *log = steal_log ();
  g_assert_true (g_str_has_prefix (log, "text ㅋ, commit"));
  g_assert_null (strstr (log, "preedit"));
  g_assert_false (v2.engine->composing);
}

static void
test_v2_repeat_consumed_key (void)
{
  if (!v2_test_begin ())
    return;

  on_compositor (press_z);
  g_assert_true (wait_logged ("text ㅋ", 4));
  on_compositor (release_z);
  pump (150);

  guint count = count_logged ("text ㅋ");
  pump (200);
  g_assert_cmpuint (count_logged ("text ㅋ"), ==, count);
  g_assert_cmpuint (count_logged ("key 44 down"), ==, 0);
}

/* Backspace first empties the preedit, then deletes the client's own text. */
static void
test_v2_repeat_falls_through (void)
{
  if (!v2_test_begin ())
    return;

  on_compositor (press_z);
  on_compositor (release_z);
  g_assert_true (wait_logged ("preedit ㅋ", 1));

  on_compositor (press_backspace);
  g_assert_true (wait_logged ("key 14 down", 3));
  on_compositor (release_backspace);
  pump (150);

  guint count = count_logged ("key 14 down");
  g_assert_cmpuint (count_logged ("key 14 up"), ==, count);
  pump (200);
  g_assert_cmpuint (count_logged ("key 14 down"), ==, count);
}

/* The client repeats the keys that it receives. */
static void
test_v2_no_repeat_for_forwarded_key (void)
{
  if (!v2_test_begin ())
    return;

  on_compositor (press_enter);
  pump (250);
  on_compositor (release_enter);
  g_assert_true (wait_logged ("key 28 up", 1));
  g_assert_cmpuint (count_logged ("key 28 down"), ==, 1);
}

static void
test_v2_repeat_stops (void)
{
  if (!v2_test_begin ())
    return;

  /* The compositor disables repeating. */
  on_compositor (no_repeat);
  on_compositor (press_z);
  pump (250);
  g_assert_cmpuint (count_logged ("preedit ㅋ"), ==, 1);
  on_compositor (release_z);

  /* The text input goes away while the key is down. */
  on_compositor (fast_repeat);
  on_compositor (press_z);
  g_assert_true (wait_logged ("text ㅋ", 2));
  on_compositor (deactivate);
  g_assert_true (wait_logged ("ungrab", 1));

  g_free (steal_log ());
  pump (200);
  g_autofree gchar *log = steal_log ();
  g_assert_cmpstr (log, ==, "");

  v2_reactivate ();
}

/* Types "z" and returns what the compositor saw. */
static gchar *
type_z (void)
{
  pump (30);
  g_free (steal_log ());
  on_compositor (press_z);
  on_compositor (release_z);
  pump (50);
  return steal_log ();
}

static void
assert_composes (void)
{
  g_autofree gchar *log = type_z ();
  g_assert_nonnull (strstr (log, "preedit ㅋ"));
  g_assert_null (strstr (log, "key 44 down"));
  g_assert_cmpstr (v2.tray_icon, ==, "test-icon");
}

static void
assert_types_as_system_keyboard (void)
{
  g_autofree gchar *log = type_z ();
  g_assert_cmpstr (log, ==, "key 44 down, key 44 up");
  g_assert_cmpstr (v2.tray_icon, ==, "nimfx-system-keyboard");
}

/* The text input can turn into a password field and back while it has the
 * focus, as a dialog with several fields does. */
static void
check_password_fields (void)
{
  assert_composes ();
  g_assert_true (v2.engine->composing);

  /* The composed text stays in the field. */
  on_compositor (password_field);
  g_assert_true (wait_logged ("text ㅋ", 1));
  assert_types_as_system_keyboard ();

  on_compositor (normal_field);
  assert_composes ();

  on_compositor (hidden_field);
  assert_types_as_system_keyboard ();

  /* A hotkey neither selects a language nor reaches the client. */
  guint changes = v2.tray_changes;
  on_compositor (press_hangul);
  on_compositor (release_hangul);
  pump (50);
  g_autofree gchar *log = steal_log ();
  g_assert_cmpstr (log, ==, "");
  g_assert_cmpuint (v2.tray_changes, ==, changes);
  assert_types_as_system_keyboard ();

  on_compositor (normal_field);
  assert_composes ();
}

static void
test_v2_password_fields (void)
{
  if (!v2_test_begin ())
    return;

  check_password_fields ();

  on_compositor (purpose_9);
  assert_types_as_system_keyboard ();

  /* Other changes of the text input keep the content type. */
  on_compositor (change_text);
  assert_types_as_system_keyboard ();

  /* A new text input starts without one. */
  on_compositor (deactivate);
  g_assert_true (wait_logged ("ungrab", 1));
  v2_reactivate ();
  assert_composes ();
}

/* F9 selects a language and F10 leaves it, so that no key does both. */
static void
test_v2_language_keys_in_password_fields (void)
{
  if (!v2_test_begin ())
    return;

  NimfxServerPrivate *priv = v2.server->priv;
  NimfxServiceIC     *ic   = priv->last_focused_im;
  TestEngine         *language = g_object_new (test_engine_get_type (), NULL);
  const gchar        *to_lang[] = { "F9", NULL };
  const gchar        *to_sys[]  = { "F10", NULL };
  NimfxShortcut       shortcut  = { NULL, nimfx_key_newv (to_lang),
                                    nimfx_key_newv (to_sys) };

  language->id = "test-language";
  priv->engines = g_list_append (priv->engines, language);
  GHashTable *shortcuts = priv->shortcuts;
  priv->shortcuts = g_hash_table_new (g_str_hash, g_str_equal);
  g_hash_table_insert (priv->shortcuts, (gpointer) language->id, &shortcut);

  on_compositor (press_f9);
  on_compositor (release_f9);
  pump (50);
  g_assert_true (nimfx_service_ic_get_engine (ic) == NIMFX_ENGINE (language));

  on_compositor (password_field);
  pump (30);
  g_free (steal_log ());
  on_compositor (press_f9);
  on_compositor (release_f9);
  on_compositor (press_f10);
  on_compositor (release_f10);
  pump (50);
  g_autofree gchar *log = steal_log ();
  g_assert_cmpstr (log, ==, "");
  g_assert_true (nimfx_service_ic_get_engine (ic) == NIMFX_ENGINE (language));

  on_compositor (normal_field);
  on_compositor (press_f10);
  on_compositor (release_f10);
  pump (50);
  g_assert_true (nimfx_service_ic_get_engine (ic) == NIMFX_ENGINE (v2.engine));

  g_hash_table_unref (priv->shortcuts);
  priv->shortcuts = shortcuts;
  priv->engines = g_list_remove (priv->engines, language);
  g_object_unref (language);
  nimfx_key_freev (shortcut.to_lang);
  nimfx_key_freev (shortcut.to_sys);
}

/* The next program can get the focus before the last one loses it. */
static void
test_v2_password_mode_of_the_last_program (void)
{
  if (!v2_test_begin ())
    return;

  NimfxServiceIC *ic    = v2.server->priv->last_focused_im;
  NimfxServiceIC *other = g_object_new (test_ic_get_type (), NULL);

  nimfx_service_ic_focus_in (other);
  nimfx_service_ic_focus_in (ic);
  assert_composes ();

  guint changes = v2.tray_changes;
  nimfx_service_ic_set_password_mode (other, TRUE);
  g_assert_true (v2.engine->composing);
  g_assert_cmpuint (v2.tray_changes, ==, changes);
  nimfx_service_ic_focus_out (other);
  g_assert_cmpuint (v2.tray_changes, ==, changes);

  nimfx_service_ic_focus_in (other);
  g_assert_cmpstr (v2.tray_icon, ==, "nimfx-system-keyboard");
  nimfx_service_ic_focus_in (ic);
  g_assert_cmpstr (v2.tray_icon, ==, "test-icon");
  g_object_unref (other);
}

/* Restarts the service against a compositor that has only input-method-v1.
 * The v2 tests cannot run after this. */
static gboolean
v1_test_begin (void)
{
  if (!v2_session_start ())
    return FALSE;

  if (g_atomic_int_get (&v2.comp.got_keyboard) == 0)
  {
    nimfx_service_stop (v2.service);
    on_compositor (switch_to_v1);
    pump (50);
    g_assert_true (nimfx_service_start (v2.service));
    for (gint i = 0; i < 400 && g_atomic_int_get (&v2.comp.got_keyboard) == 0; i++)
      pump (5);
  }
  g_assert_cmpint (g_atomic_int_get (&v2.comp.got_keyboard), ==, 1);

  v2.engine->composing = FALSE;
  v2.engine->consume_releases = FALSE;
  pump (50);
  g_free (steal_log ());

  return TRUE;
}

/* KWin sends repeat_info since 6.7 and the repeats themselves since 6.6. */
static void
test_v1_compositor_repeats (void)
{
  if (!v1_test_begin ())
    return;

  on_compositor (press_z);
  on_compositor (repeat_z);
  on_compositor (repeat_z);
  on_compositor (release_z);
  g_assert_true (wait_logged ("text ㅋ", 2));
  g_assert_cmpuint (count_logged ("preedit ㅋ"), ==, 3);

  /* No second repeat of ours, although KWin 6.6 does not announce a rate. */
  on_compositor (fast_repeat);
  on_compositor (press_z);
  on_compositor (repeat_z);
  on_compositor (repeat_z);
  pump (250);
  g_assert_cmpuint (count_logged ("text ㅋ"), ==, 5);
  on_compositor (release_z);
  pump (30);
  g_assert_cmpuint (count_logged ("key 44 down"), ==, 0);
  g_assert_cmpuint (count_logged ("key 44 repeat"), ==, 0);
  g_free (steal_log ());

  /* The client never saw Backspace pressed, so its first repeat is a press. */
  on_compositor (press_backspace);
  on_compositor (repeat_backspace);
  on_compositor (repeat_backspace);
  on_compositor (release_backspace);
  g_assert_true (wait_logged ("key 14 up", 1));
  g_autofree gchar *log = steal_log ();
  g_assert_true (g_str_has_suffix (log, "key 14 down, key 14 repeat, key 14 up"));

  on_compositor (press_enter);
  on_compositor (repeat_enter);
  on_compositor (release_enter);
  g_assert_true (wait_logged ("key 28 up", 1));
  g_autofree gchar *enter_log = steal_log ();
  g_assert_cmpstr (enter_log, ==, "key 28 down, key 28 repeat, key 28 up");
}

/* KWin leaves the repeat to the input method for clients that repeat keys. */
static void
test_v1_own_repeats (void)
{
  if (!v1_test_begin ())
    return;

  on_compositor (fast_repeat);
  on_compositor (press_z);
  g_assert_true (wait_logged ("text ㅋ", 4));
  on_compositor (release_z);
  pump (150);

  guint count = count_logged ("text ㅋ");
  pump (200);
  g_assert_cmpuint (count_logged ("text ㅋ"), ==, count);
}

static void
test_v1_password_fields (void)
{
  if (!v1_test_begin ())
    return;

  check_password_fields ();

  on_compositor (purpose_9);
  assert_composes ();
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
  g_test_add_func ("/wayland/v2/deactivate_releases_keys", test_v2_deactivate_releases_keys);
  g_test_add_func ("/wayland/v2/consumed_release_reaches_client", test_v2_consumed_release_reaches_client);
  g_test_add_func ("/wayland/v2/external_change_keeps_text", test_v2_external_change_keeps_text);
  g_test_add_func ("/wayland/v2/repeat_consumed_key", test_v2_repeat_consumed_key);
  g_test_add_func ("/wayland/v2/repeat_falls_through", test_v2_repeat_falls_through);
  g_test_add_func ("/wayland/v2/no_repeat_for_forwarded_key", test_v2_no_repeat_for_forwarded_key);
  g_test_add_func ("/wayland/v2/repeat_stops", test_v2_repeat_stops);
  g_test_add_func ("/wayland/v2/password_fields", test_v2_password_fields);
  g_test_add_func ("/wayland/v2/language_keys_in_password_fields",
                   test_v2_language_keys_in_password_fields);
  g_test_add_func ("/wayland/v2/password_mode_of_the_last_program",
                   test_v2_password_mode_of_the_last_program);
  g_test_add_func ("/wayland/v1/compositor_repeats", test_v1_compositor_repeats);
  g_test_add_func ("/wayland/v1/own_repeats", test_v1_own_repeats);
  g_test_add_func ("/wayland/v1/password_fields", test_v1_password_fields);

  gint status = g_test_run ();
  v2_session_stop ();
  return status;
#else
  return g_test_run ();
#endif
}
