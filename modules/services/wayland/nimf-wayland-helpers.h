/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimf-wayland-helpers.h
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

#ifndef __NIMF_WAYLAND_HELPERS_H__
#define __NIMF_WAYLAND_HELPERS_H__

#include <xkbcommon/xkbcommon.h>
#include "nimf.h"

/* The protocol counts in bytes, Nimf in characters. */
static inline guint
byte_offset_uint (const gchar *text, glong n_chars, guint char_index)
{
  return g_utf8_offset_to_pointer (text, MIN (char_index, (guint) n_chars)) - text;
}

static inline guint
byte_offset_int (const gchar *text, glong n_chars, gint char_index)
{
  return g_utf8_offset_to_pointer (text, CLAMP (char_index, 0, n_chars)) - text;
}

typedef struct
{
  xkb_mod_mask_t shift_mask;
  xkb_mod_mask_t lock_mask;
  xkb_mod_mask_t control_mask;
  xkb_mod_mask_t mod1_mask;
  xkb_mod_mask_t mod2_mask;
  xkb_mod_mask_t mod3_mask;
  xkb_mod_mask_t mod4_mask;
  xkb_mod_mask_t mod5_mask;
  xkb_mod_mask_t super_mask;
  xkb_mod_mask_t hyper_mask;
  xkb_mod_mask_t meta_mask;
} NimfWaylandModMasks;

static inline xkb_mod_mask_t
nimf_wayland_modifier_mask (struct xkb_keymap *keymap, const char *name)
{
  xkb_mod_index_t index = xkb_keymap_mod_get_index (keymap, name);
  return index < sizeof (xkb_mod_mask_t) * 8 ? ((xkb_mod_mask_t) 1 << index) : 0;
}

static inline void
nimf_wayland_mod_masks_init (NimfWaylandModMasks *masks,
                             struct xkb_keymap   *keymap)
{
  *masks = (NimfWaylandModMasks) {0};
  if (keymap == NULL)
    return;

  masks->shift_mask   = nimf_wayland_modifier_mask (keymap, "Shift");
  masks->lock_mask    = nimf_wayland_modifier_mask (keymap, "Lock");
  masks->control_mask = nimf_wayland_modifier_mask (keymap, "Control");
  masks->mod1_mask    = nimf_wayland_modifier_mask (keymap, "Mod1");
  masks->mod2_mask    = nimf_wayland_modifier_mask (keymap, "Mod2");
  masks->mod3_mask    = nimf_wayland_modifier_mask (keymap, "Mod3");
  masks->mod4_mask    = nimf_wayland_modifier_mask (keymap, "Mod4");
  masks->mod5_mask    = nimf_wayland_modifier_mask (keymap, "Mod5");
  masks->super_mask   = nimf_wayland_modifier_mask (keymap, "Super");
  masks->hyper_mask   = nimf_wayland_modifier_mask (keymap, "Hyper");
  masks->meta_mask    = nimf_wayland_modifier_mask (keymap, "Meta");
}

static inline NimfModifierType
nimf_wayland_modifiers_from_xkb_state (struct xkb_state           *state,
                                       const NimfWaylandModMasks  *masks)
{
  xkb_mod_mask_t mask;
  NimfModifierType modifiers = 0;

  if (state == NULL || masks == NULL)
    return 0;

  /* Include locked modifiers so CapsLock and NumLock are preserved. */
  mask = xkb_state_serialize_mods (state,
                                   XKB_STATE_MODS_DEPRESSED |
                                   XKB_STATE_MODS_LATCHED |
                                   XKB_STATE_MODS_LOCKED);
  if (mask & masks->shift_mask)
    modifiers |= NIMF_SHIFT_MASK;
  if (mask & masks->lock_mask)
    modifiers |= NIMF_LOCK_MASK;
  if (mask & masks->control_mask)
    modifiers |= NIMF_CONTROL_MASK;
  if (mask & masks->mod1_mask)
    modifiers |= NIMF_MOD1_MASK;
  if (mask & masks->mod2_mask)
    modifiers |= NIMF_MOD2_MASK;
  if (mask & masks->mod3_mask)
    modifiers |= NIMF_MOD3_MASK;
  if (mask & masks->mod4_mask)
    modifiers |= NIMF_MOD4_MASK;
  if (mask & masks->mod5_mask)
    modifiers |= NIMF_MOD5_MASK;
  if (mask & masks->super_mask)
    modifiers |= NIMF_SUPER_MASK;
  if (mask & masks->hyper_mask)
    modifiers |= NIMF_HYPER_MASK;
  if (mask & masks->meta_mask)
    modifiers |= NIMF_META_MASK;

  return modifiers;
}

#endif /* __NIMF_WAYLAND_HELPERS_H__ */
