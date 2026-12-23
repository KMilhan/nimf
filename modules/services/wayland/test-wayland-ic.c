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

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/wayland/ic/byte_offset_uint", test_byte_offset_uint);
  g_test_add_func ("/wayland/ic/byte_offset_int", test_byte_offset_int);
  g_test_add_func ("/wayland/ic/xkb_locked_modifiers", test_xkb_locked_modifiers);
  return g_test_run ();
}
