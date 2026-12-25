/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-wayland.h
 * This file is part of Nimfx.
 *
 * Copyright (C) 2012 Intel Corporation
 * Copyright (C) 2017 Hodong Kim <cogniti@gmail.com>
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice (including the next
 * paragraph) shall be included in all copies or substantial portions of the
 * Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL
 * THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#ifndef __NIMFX_WAYLAND_H__
#define __NIMFX_WAYLAND_H__

#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <errno.h>
#include <wayland-client.h>
#include <xkbcommon/xkbcommon.h>
#include "input-method-unstable-v1-client-protocol.h"
#include "input-method-unstable-v2-client-protocol.h"
#include "virtual-keyboard-unstable-v1-client-protocol.h"

#define NIMFX_TYPE_WAYLAND             (nimfx_wayland_get_type ())
#define NIMFX_WAYLAND(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), NIMFX_TYPE_WAYLAND, NimfxWayland))
#define NIMFX_WAYLAND_CLASS(class)     (G_TYPE_CHECK_CLASS_CAST ((class), NIMFX_TYPE_WAYLAND, NimfxWaylandClass))
#define NIMFX_IS_WAYLAND(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), NIMFX_TYPE_WAYLAND))
#define NIMFX_IS_WAYLAND_CLASS(class)  (G_TYPE_CHECK_CLASS_TYPE ((class), NIMFX_TYPE_WAYLAND))
#define NIMFX_WAYLAND_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), NIMFX_TYPE_WAYLAND, NimfxWaylandClass))

#define NIMFX_WAYLAND_ID "nimfx-wayland"

typedef struct _NimfxWaylandIC  NimfxWaylandIC;

typedef struct _NimfxWayland      NimfxWayland;
typedef struct _NimfxWaylandClass NimfxWaylandClass;

struct _NimfxWaylandClass
{
  NimfxServiceClass parent_class;
};

struct _NimfxWayland
{
  NimfxService parent_instance;

  GSource        *event_source;
  gchar          *id;
  gboolean        active;
  NimfxWaylandIC *wic;

  struct wl_display  *display;
  struct wl_registry *registry;
  struct wl_seat     *seat;

  /* input-method-unstable-v2 (preferred) + virtual-keyboard-unstable-v1 */
  struct zwp_input_method_manager_v2       *im_manager_v2;
  struct zwp_input_method_v2               *input_method_v2;
  struct zwp_input_method_keyboard_grab_v2 *keyboard_grab_v2;
  struct zwp_virtual_keyboard_manager_v1   *vk_manager;
  struct zwp_virtual_keyboard_v1           *virtual_keyboard;
  gboolean                                  vk_has_keymap;
  gboolean                                  v2_active;
  gboolean                                  v2_suppress_send;

  /* Pending double-buffered v2 state until the next done event. */
  gboolean  pending_active;
  gboolean  pending_activate;
  gboolean  pending_password;
  gboolean  pending_has_surrounding;
  gchar    *pending_surrounding_text;
  guint     pending_surrounding_cursor;
  uint32_t  pending_change_cause;

  /* input-method-unstable-v1 (fallback) */
  struct zwp_input_method_v1         *input_method;
  struct zwp_input_method_context_v1 *context;
  struct wl_keyboard                 *keyboard;

  /* Keys handed back to the client as pressed and not released yet, with the
   * time of the press. */
  GHashTable *forwarded_keys;

  /* A keyboard grab gets no repeated keys, so consumed keys repeat here. */
  guint    repeat_source_id;
  uint32_t repeat_key;
  uint32_t repeat_time;
  uint32_t repeat_serial;
  int32_t  repeat_rate;  /* keys per second, 0 disables */
  int32_t  repeat_delay; /* milliseconds */

  struct xkb_context *xkb_context;

  NimfxModifierType modifiers;

  struct xkb_keymap *keymap;
  struct xkb_state  *state;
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

  uint32_t serial;

  /* Latest surrounding text from the client; cursor is a byte offset. */
  gchar   *surrounding_text;
  guint    surrounding_cursor;
};

GType nimfx_wayland_get_type (void) G_GNUC_CONST;

#endif /* __NIMFX_WAYLAND_H__ */
