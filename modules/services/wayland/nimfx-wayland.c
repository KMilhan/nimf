/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-wayland.c
 * This file is part of Nimfx.
 *
 * Copyright (C) 2012 Intel Corporation
 * Copyright (C) 2017-2019 Hodong Kim <cogniti@gmail.com>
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

#include "config.h"
#include <unistd.h>
#include "nimfx-wayland-helpers.h"
#include "nimfx-wayland-ic.h"
#include "nimfx-wayland.h"
#include "nimfx-service.h"
#include "text-input-unstable-v1-client-protocol.h"

/* zwp_text_input_v3 values: change_cause for external client text changes,
 * content_hint and content_purpose. */
#define NIMFX_WAYLAND_CHANGE_CAUSE_OTHER 1
#define NIMFX_WAYLAND_HINT_HIDDEN_TEXT   0x40
#define NIMFX_WAYLAND_PURPOSE_PASSWORD   8
#define NIMFX_WAYLAND_PURPOSE_PIN        9

/* Used until the compositor announces its own values. KWin before 6.7 never
 * does. */
#define NIMFX_WAYLAND_REPEAT_RATE  25
#define NIMFX_WAYLAND_REPEAT_DELAY 600

/* WL_KEYBOARD_KEY_STATE_REPEATED, which needs libwayland 1.24. */
#define NIMFX_WAYLAND_KEY_STATE_REPEATED 2

G_DEFINE_DYNAMIC_TYPE (NimfxWayland, nimfx_wayland, NIMFX_TYPE_SERVICE);

typedef struct
{
  GSource       source;
  NimfxWayland *wayland;
  GPollFD       poll_fd;
  gboolean      reading;
  gboolean      fatal;
} NimfxWaylandEventSource;

static gboolean
nimfx_wayland_source_prepare (GSource *base,
                              gint    *timeout)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWaylandEventSource *source = (NimfxWaylandEventSource *) base;

  *timeout = -1;

  if (source->fatal)
    return TRUE;

  if (source->wayland == NULL || source->wayland->display == NULL)
    return FALSE;

  if (source->reading)
    return FALSE;

  if (wl_display_prepare_read (source->wayland->display) != 0)
    return TRUE;

  source->reading = TRUE;

  if (wl_display_flush (source->wayland->display) < 0)
  {
    if (errno == EAGAIN)
    {
      source->poll_fd.events |= G_IO_OUT;
    }
    else
    {
      source->poll_fd.events &= ~G_IO_OUT;
      wl_display_cancel_read (source->wayland->display);
      source->reading = FALSE;
      source->fatal = TRUE;
      g_critical (G_STRLOC ": %s: wl_display_flush() failed: %s", G_STRFUNC,
                  g_strerror (errno));
      return TRUE;
    }
  }
  else
  {
    source->poll_fd.events &= ~G_IO_OUT;
  }

  return FALSE;
}

static void
nimfx_wayland_stop_repeat (NimfxWayland *wayland)
{
  if (wayland->repeat_source_id != 0)
  {
    g_source_remove (wayland->repeat_source_id);
    wayland->repeat_source_id = 0;
  }

  wayland->repeat_key = 0;
}

/* Compositors drop the physical release of a key pressed during a grab once
 * the grab is gone, so the client would keep repeating it. */
static void
nimfx_wayland_release_forwarded_keys (NimfxWayland *wayland)
{
  GHashTableIter iter;
  gpointer       key, time;

  if (wayland->forwarded_keys == NULL)
    return;

  g_hash_table_iter_init (&iter, wayland->forwarded_keys);
  while (g_hash_table_iter_next (&iter, &key, &time))
  {
    if (wayland->virtual_keyboard != NULL)
      zwp_virtual_keyboard_v1_key (wayland->virtual_keyboard,
                                   GPOINTER_TO_UINT (time),
                                   GPOINTER_TO_UINT (key),
                                   WL_KEYBOARD_KEY_STATE_RELEASED);
    g_hash_table_iter_remove (&iter);
  }
}

static void
nimfx_wayland_reset_keymap (NimfxWayland *wayland)
{
  nimfx_wayland_stop_repeat (wayland);
  g_clear_pointer (&wayland->state, xkb_state_unref);
  g_clear_pointer (&wayland->keymap, xkb_keymap_unref);
  wayland->modifiers = 0;
  wayland->shift_mask = 0;
  wayland->lock_mask = 0;
  wayland->control_mask = 0;
  wayland->mod1_mask = 0;
  wayland->mod2_mask = 0;
  wayland->mod3_mask = 0;
  wayland->mod4_mask = 0;
  wayland->mod5_mask = 0;
  wayland->super_mask = 0;
  wayland->hyper_mask = 0;
  wayland->meta_mask = 0;
}

static void
nimfx_wayland_clear_pending_v2 (NimfxWayland *wayland)
{
  g_clear_pointer (&wayland->pending_surrounding_text, g_free);
  wayland->pending_surrounding_cursor = 0;
  wayland->pending_has_surrounding = FALSE;
  wayland->pending_change_cause = 0;
}

static void
nimfx_wayland_clear_context (NimfxWayland *wayland)
{
  nimfx_wayland_release_forwarded_keys (wayland);
  g_clear_pointer (&wayland->keyboard, wl_keyboard_destroy);
  g_clear_pointer (&wayland->context, zwp_input_method_context_v1_destroy);
  g_clear_pointer (&wayland->keyboard_grab_v2, zwp_input_method_keyboard_grab_v2_release);
  wayland->v2_active = FALSE;
  nimfx_wayland_reset_keymap (wayland);
  g_clear_pointer (&wayland->surrounding_text, g_free);
  wayland->surrounding_cursor = 0;
}

static void
nimfx_wayland_stop (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWayland *wayland = NIMFX_WAYLAND (service);

  if (wayland->event_source)
  {
    NimfxWaylandEventSource *source = (NimfxWaylandEventSource *) wayland->event_source;
    if (source->reading && wayland->display != NULL)
      wl_display_cancel_read (wayland->display);
    source->reading = FALSE;
    source->wayland = NULL;
    g_source_destroy (wayland->event_source);
    g_clear_pointer (&wayland->event_source, g_source_unref);
  }

  nimfx_wayland_clear_context (wayland);
  nimfx_wayland_clear_pending_v2 (wayland);
  wayland->pending_active = FALSE;
  wayland->pending_activate = FALSE;
  wayland->pending_password = FALSE;
  wayland->v2_suppress_send = FALSE;
  wayland->vk_has_keymap = FALSE;
  wayland->serial = 0;

  g_clear_object (&wayland->wic);
  g_clear_pointer (&wayland->xkb_context, xkb_context_unref);
  g_clear_pointer (&wayland->forwarded_keys, g_hash_table_unref);
  g_clear_pointer (&wayland->virtual_keyboard, zwp_virtual_keyboard_v1_destroy);
  g_clear_pointer (&wayland->input_method_v2, zwp_input_method_v2_destroy);
  g_clear_pointer (&wayland->im_manager_v2, zwp_input_method_manager_v2_destroy);
  g_clear_pointer (&wayland->vk_manager, zwp_virtual_keyboard_manager_v1_destroy);
  g_clear_pointer (&wayland->seat, wl_seat_destroy);
  g_clear_pointer (&wayland->input_method, zwp_input_method_v1_destroy);
  g_clear_pointer (&wayland->registry, wl_registry_destroy);
  g_clear_pointer (&wayland->display, wl_display_disconnect);
  wayland->active = FALSE;
}

static gboolean
nimfx_wayland_source_check (GSource *base)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWaylandEventSource *source = (NimfxWaylandEventSource *) base;
  gushort revents = source->poll_fd.revents;

  if (source->wayland == NULL || source->wayland->display == NULL)
  {
    source->reading = FALSE;
    source->poll_fd.revents = 0;
    return FALSE;
  }

  if (source->reading)
  {
    source->reading = FALSE;
    if (revents & G_IO_IN)
    {
      if (wl_display_read_events (source->wayland->display) < 0)
      {
        g_critical (G_STRLOC ": %s: wl_display_read_events() failed: %s",
                    G_STRFUNC, g_strerror (errno));
        nimfx_wayland_stop (NIMFX_SERVICE (source->wayland));
        return FALSE;
      }
    }
    else
    {
      wl_display_cancel_read (source->wayland->display);
    }
  }

  if ((revents & (G_IO_ERR | G_IO_HUP)) && !(revents & G_IO_IN))
  {
    source->fatal = TRUE;
    source->poll_fd.revents = 0;
    return TRUE;
  }

  if ((revents & G_IO_OUT) && !(revents & (G_IO_IN | G_IO_ERR | G_IO_HUP)))
  {
    /* Retry wl_display_flush() on the next prepare cycle. */
    source->poll_fd.revents = 0;
    return FALSE;
  }

  return (revents & (G_IO_IN | G_IO_ERR | G_IO_HUP)) != 0;
}

static gboolean
nimfx_wayland_source_dispatch (GSource                    *base,
                               G_GNUC_UNUSED GSourceFunc   callback,
                               G_GNUC_UNUSED gpointer      user_data)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWaylandEventSource *source = (NimfxWaylandEventSource *) base;

  if (source->wayland == NULL || source->wayland->display == NULL)
    return G_SOURCE_REMOVE;

  if (source->fatal)
  {
    nimfx_wayland_stop (NIMFX_SERVICE (source->wayland));
    return G_SOURCE_REMOVE;
  }

  if (wl_display_dispatch_pending (source->wayland->display) < 0)
  {
    g_critical (G_STRLOC ": %s: wl_display_dispatch_pending() failed: %s",
                G_STRFUNC, g_strerror (errno));
    nimfx_wayland_stop (NIMFX_SERVICE (source->wayland));
    return G_SOURCE_REMOVE;
  }

  if (source->fatal && source->wayland != NULL)
  {
    nimfx_wayland_stop (NIMFX_SERVICE (source->wayland));
    return G_SOURCE_REMOVE;
  }

  source->poll_fd.revents = 0;

  return TRUE;
}

static void
nimfx_wayland_source_finalize (GSource *base)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWaylandEventSource *source = (NimfxWaylandEventSource *) base;

  if (source->reading && source->wayland != NULL && source->wayland->display != NULL)
    wl_display_cancel_read (source->wayland->display);

  source->reading = FALSE;
}

static GSourceFuncs event_funcs = {
  .prepare  = nimfx_wayland_source_prepare,
  .check    = nimfx_wayland_source_check,
  .dispatch = nimfx_wayland_source_dispatch,
  .finalize = nimfx_wayland_source_finalize,
};

GSource *
nimfx_wayland_source_new (NimfxWayland *wayland)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GSource *source;
  NimfxWaylandEventSource *wl_source;

  source = g_source_new (&event_funcs, sizeof (NimfxWaylandEventSource));
  wl_source = (NimfxWaylandEventSource *) source;

  wl_source->wayland = wayland;
  wl_source->poll_fd.fd = wl_display_get_fd (wl_source->wayland->display);
  wl_source->poll_fd.events = G_IO_IN | G_IO_ERR | G_IO_HUP;
  g_source_add_poll (source, &wl_source->poll_fd);

  g_source_set_priority (source, G_PRIORITY_DEFAULT);
  g_source_set_can_recurse (source, TRUE);

  return source;
}

/* Shared keymap loading and modifier tracking for v1 and v2. */
static gboolean
nimfx_wayland_load_keymap (NimfxWayland *wayland,
                           uint32_t      format,
                           int32_t       fd,
                           uint32_t      size)
{
  NimfxWaylandModMasks masks;
  char   *map_str;
  size_t  keymap_len;

  if (format != WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1 || size == 0)
  {
    nimfx_wayland_reset_keymap (wayland);
    return FALSE;
  }

  map_str = mmap (NULL, size, PROT_READ, MAP_SHARED, fd, 0);
  if (map_str == MAP_FAILED)
  {
    nimfx_wayland_reset_keymap (wayland);
    return FALSE;
  }

  nimfx_wayland_reset_keymap (wayland);
  /* Handle both NUL-terminated and un-terminated compositor keymap buffers. */
  keymap_len = strnlen (map_str, size);
  if (keymap_len > 0)
    wayland->keymap = xkb_keymap_new_from_buffer (wayland->xkb_context,
                                                  map_str,
                                                  keymap_len,
                                                  XKB_KEYMAP_FORMAT_TEXT_V1,
                                                  XKB_KEYMAP_COMPILE_NO_FLAGS);
  munmap (map_str, size);

  if (!wayland->keymap)
  {
    g_critical (G_STRLOC ": %s: xkb_keymap_new_from_buffer() failed",
                G_STRFUNC);
    return FALSE;
  }

  wayland->state = xkb_state_new (wayland->keymap);
  if (!wayland->state)
  {
    g_critical (G_STRLOC ": %s: xkb_state_new() failed", G_STRFUNC);
    nimfx_wayland_reset_keymap (wayland);
    return FALSE;
  }

  nimfx_wayland_mod_masks_init (&masks, wayland->keymap);
  wayland->shift_mask   = masks.shift_mask;
  wayland->lock_mask    = masks.lock_mask;
  wayland->control_mask = masks.control_mask;
  wayland->mod1_mask    = masks.mod1_mask;
  wayland->mod2_mask    = masks.mod2_mask;
  wayland->mod3_mask    = masks.mod3_mask;
  wayland->mod4_mask    = masks.mod4_mask;
  wayland->mod5_mask    = masks.mod5_mask;
  wayland->super_mask   = masks.super_mask;
  wayland->hyper_mask   = masks.hyper_mask;
  wayland->meta_mask    = masks.meta_mask;

  return TRUE;
}

static void
nimfx_wayland_update_modifiers (NimfxWayland *wayland,
                                uint32_t      mods_depressed,
                                uint32_t      mods_latched,
                                uint32_t      mods_locked,
                                uint32_t      group)
{
  NimfxWaylandModMasks masks;

  xkb_state_update_mask (wayland->state, mods_depressed,
                         mods_latched, mods_locked, 0, 0, group);
  masks = (NimfxWaylandModMasks) {
    .shift_mask   = wayland->shift_mask,
    .lock_mask    = wayland->lock_mask,
    .control_mask = wayland->control_mask,
    .mod1_mask    = wayland->mod1_mask,
    .mod2_mask    = wayland->mod2_mask,
    .mod3_mask    = wayland->mod3_mask,
    .mod4_mask    = wayland->mod4_mask,
    .mod5_mask    = wayland->mod5_mask,
    .super_mask   = wayland->super_mask,
    .hyper_mask   = wayland->hyper_mask,
    .meta_mask    = wayland->meta_mask,
  };
  wayland->modifiers = nimfx_wayland_modifiers_from_xkb_state (wayland->state,
                                                               &masks);
}

static gboolean
nimfx_wayland_filter_key (NimfxWayland *wayland,
                          uint32_t      key,
                          uint32_t      state_w)
{
  uint32_t                     code;
  xkb_keysym_t                 sym;
  enum wl_keyboard_key_state   state = state_w;
  guint32                      modifiers;
  NimfxEvent                  *event;
  gboolean                     handled;

  code = key + 8;
  /* Unlike xkb_state_key_get_syms(), this applies Caps Lock capitalization. */
  sym = xkb_state_key_get_one_sym (wayland->state, code);

  event = nimfx_event_new (NIMFX_EVENT_NOTHING);

  modifiers = wayland->modifiers;
  if (state == WL_KEYBOARD_KEY_STATE_RELEASED)
  {
    modifiers |= NIMFX_RELEASE_MASK;
    event->key.type = NIMFX_EVENT_KEY_RELEASE;
  }
  else
  {
    event->key.type = NIMFX_EVENT_KEY_PRESS;
  }

  event->key.state = modifiers;
  event->key.keyval = sym;
  event->key.hardware_keycode = code;

  handled = nimfx_service_ic_filter_event (NIMFX_SERVICE_IC (wayland->wic), event);
  nimfx_event_free (event);

  return handled;
}

static gboolean
nimfx_wayland_is_focused (NimfxWayland *wayland)
{
  return wayland->context != NULL || wayland->v2_active;
}

/* Hands a key back to the client. */
static void
nimfx_wayland_forward_key (NimfxWayland *wayland,
                           uint32_t      serial,
                           uint32_t      time,
                           uint32_t      key,
                           uint32_t      state)
{
  if (wayland->context == NULL &&
      (wayland->virtual_keyboard == NULL || !wayland->vk_has_keymap))
    return;

  if (state == WL_KEYBOARD_KEY_STATE_RELEASED)
    g_hash_table_remove (wayland->forwarded_keys, GUINT_TO_POINTER (key));
  else
    g_hash_table_insert (wayland->forwarded_keys, GUINT_TO_POINTER (key),
                         GUINT_TO_POINTER (time));

  if (wayland->context != NULL)
    zwp_input_method_context_v1_key (wayland->context, serial, time, key, state);
  else
    zwp_virtual_keyboard_v1_key (wayland->virtual_keyboard, time, key, state);
}

static gboolean
nimfx_wayland_is_forwarded (NimfxWayland *wayland,
                            uint32_t      key)
{
  return g_hash_table_contains (wayland->forwarded_keys, GUINT_TO_POINTER (key));
}

static gboolean
on_key_repeat (gpointer user_data)
{
  NimfxWayland *wayland = user_data;
  uint32_t      key = wayland->repeat_key;
  guint         interval;

  /* GLib removes this source on return. */
  wayland->repeat_source_id = 0;

  if (key == 0 || wayland->state == NULL || !nimfx_wayland_is_focused (wayland))
    return G_SOURCE_REMOVE;

  if (!nimfx_wayland_filter_key (wayland, key, WL_KEYBOARD_KEY_STATE_PRESSED) &&
      nimfx_wayland_is_focused (wayland))
  {
    /* The engine is done with the key, for example after Backspace emptied the
     * preedit. Send full strokes faster than the client's own repeat starts. */
    if (nimfx_wayland_is_forwarded (wayland, key))
      nimfx_wayland_forward_key (wayland, wayland->repeat_serial,
                                 wayland->repeat_time, key,
                                 WL_KEYBOARD_KEY_STATE_RELEASED);
    nimfx_wayland_forward_key (wayland, wayland->repeat_serial,
                               wayland->repeat_time, key,
                               WL_KEYBOARD_KEY_STATE_PRESSED);
  }

  /* Filtering may have stopped the repeat. */
  if (wayland->repeat_key != key || wayland->repeat_rate <= 0)
    return G_SOURCE_REMOVE;

  interval = MAX (1000 / wayland->repeat_rate, 1);
  wayland->repeat_time += interval;
  wayland->repeat_source_id = g_timeout_add_full (G_PRIORITY_LOW, interval,
                                                  on_key_repeat, wayland, NULL);
  return G_SOURCE_REMOVE;
}

static void
nimfx_wayland_start_repeat (NimfxWayland *wayland,
                            uint32_t      serial,
                            uint32_t      time,
                            uint32_t      key)
{
  guint delay = MAX (wayland->repeat_delay, 1);

  nimfx_wayland_stop_repeat (wayland);

  if (wayland->repeat_rate <= 0)
    return;

  wayland->repeat_key    = key;
  wayland->repeat_serial = serial;
  wayland->repeat_time   = time + delay;
  /* A low priority lets a pending release win over the timer. */
  wayland->repeat_source_id = g_timeout_add_full (G_PRIORITY_LOW, delay,
                                                  on_key_repeat, wayland, NULL);
}

static void
nimfx_wayland_process_key (NimfxWayland *wayland,
                           uint32_t      serial,
                           uint32_t      time,
                           uint32_t      key,
                           uint32_t      state)
{
  NimfxServiceIC *ic = NIMFX_SERVICE_IC (wayland->wic);
  NimfxEngine    *engine = nimfx_service_ic_get_engine (ic);
  gboolean        released = state == WL_KEYBOARD_KEY_STATE_RELEASED;
  gboolean        repeats = state == WL_KEYBOARD_KEY_STATE_PRESSED &&
                            xkb_keymap_key_repeats (wayland->keymap, key + 8);
  gboolean        handled;

  if (repeats || key == wayland->repeat_key)
    nimfx_wayland_stop_repeat (wayland);

  /* The compositor repeats keys itself, as KWin does since 6.6. */
  if (state == NIMFX_WAYLAND_KEY_STATE_REPEATED)
    wayland->repeat_rate = 0;

  handled = nimfx_wayland_filter_key (wayland, key, state);

  if (!nimfx_wayland_is_focused (wayland))
    return;

  /* The engine consumed the press, so the client has nothing to repeat yet. */
  if (state == NIMFX_WAYLAND_KEY_STATE_REPEATED &&
      !nimfx_wayland_is_forwarded (wayland, key))
    state = WL_KEYBOARD_KEY_STATE_PRESSED;

  /* The client must see the release of every key it saw pressed. */
  if (!handled || (released && nimfx_wayland_is_forwarded (wayland, key)))
    nimfx_wayland_forward_key (wayland, serial, time, key, state);
  /* The client repeats forwarded keys. Do not repeat engine hotkeys. */
  else if (repeats && engine == nimfx_service_ic_get_engine (ic))
    nimfx_wayland_start_repeat (wayland, serial, time, key);
}

static void
nimfx_wayland_set_repeat_info (NimfxWayland *wayland,
                               int32_t       rate,
                               int32_t       delay)
{
  if (rate < 0 || delay < 0)
    return;

  wayland->repeat_rate  = rate;
  wayland->repeat_delay = delay;

  if (rate == 0)
    nimfx_wayland_stop_repeat (wayland);
}

/* *************************************************************************
 * input-method-unstable-v2 + virtual-keyboard-unstable-v1
 * *************************************************************************/

static void
v2_keyboard_keymap (void *data,
                    G_GNUC_UNUSED struct zwp_input_method_keyboard_grab_v2 *grab,
                    uint32_t format,
                    int32_t  fd,
                    uint32_t size)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWayland *wayland = data;

  if (nimfx_wayland_load_keymap (wayland, format, fd, size))
  {
    if (wayland->virtual_keyboard != NULL)
    {
      zwp_virtual_keyboard_v1_keymap (wayland->virtual_keyboard,
                                      format, fd, size);
      wayland->vk_has_keymap = TRUE;
    }
  }

  if (fd >= 0)
    close (fd);
}

static void
v2_keyboard_key (void *data,
                 G_GNUC_UNUSED struct zwp_input_method_keyboard_grab_v2 *grab,
                 uint32_t serial,
                 uint32_t time,
                 uint32_t key,
                 uint32_t state)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWayland *wayland = data;

  if (!wayland->state || !wayland->v2_active)
    return;

  nimfx_wayland_process_key (wayland, serial, time, key, state);
}

static void
v2_keyboard_modifiers (void *data,
                       G_GNUC_UNUSED struct zwp_input_method_keyboard_grab_v2 *grab,
                       G_GNUC_UNUSED uint32_t serial,
                       uint32_t mods_depressed,
                       uint32_t mods_latched,
                       uint32_t mods_locked,
                       uint32_t group)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWayland *wayland = data;

  if (wayland->state == NULL || !wayland->v2_active)
    return;

  nimfx_wayland_update_modifiers (wayland, mods_depressed, mods_latched,
                                  mods_locked, group);

  if (wayland->virtual_keyboard != NULL && wayland->vk_has_keymap)
  {
    zwp_virtual_keyboard_v1_modifiers (wayland->virtual_keyboard,
                                       mods_depressed, mods_latched,
                                       mods_locked, group);
  }
}

static void
v2_keyboard_repeat_info (void *data,
                         G_GNUC_UNUSED struct zwp_input_method_keyboard_grab_v2 *grab,
                         int32_t rate,
                         int32_t delay)
{
  g_debug (G_STRLOC ": %s: rate: %d, delay: %d", G_STRFUNC, rate, delay);

  nimfx_wayland_set_repeat_info (data, rate, delay);
}

static const struct zwp_input_method_keyboard_grab_v2_listener v2_keyboard_listener = {
  .keymap      = v2_keyboard_keymap,
  .key         = v2_keyboard_key,
  .modifiers   = v2_keyboard_modifiers,
  .repeat_info = v2_keyboard_repeat_info,
};

static void
v2_handle_activate (void *data,
                    G_GNUC_UNUSED struct zwp_input_method_v2 *im)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWayland *wayland = data;

  wayland->pending_active = TRUE;
  wayland->pending_activate = TRUE;
  /* Unlike the state below, the content type stays valid after "done". */
  wayland->pending_password = FALSE;
  nimfx_wayland_clear_pending_v2 (wayland);
}

static void
v2_handle_deactivate (void *data,
                      G_GNUC_UNUSED struct zwp_input_method_v2 *im)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWayland *wayland = data;

  wayland->pending_active = FALSE;
}

static void
v2_handle_surrounding_text (void *data,
                            G_GNUC_UNUSED struct zwp_input_method_v2 *im,
                            const char *text,
                            uint32_t    cursor,
                            G_GNUC_UNUSED uint32_t anchor)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWayland *wayland = data;

  g_clear_pointer (&wayland->pending_surrounding_text, g_free);
  wayland->pending_surrounding_cursor = 0;
  wayland->pending_has_surrounding = TRUE;

  if (!nimfx_wayland_surrounding_is_valid (text, cursor))
    return;

  wayland->pending_surrounding_text = g_strdup (text);
  wayland->pending_surrounding_cursor = cursor;
}

static void
v2_handle_text_change_cause (void *data,
                             G_GNUC_UNUSED struct zwp_input_method_v2 *im,
                             uint32_t cause)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWayland *wayland = data;

  wayland->pending_change_cause = cause;
}

static void
v2_handle_content_type (void *data,
                        G_GNUC_UNUSED struct zwp_input_method_v2 *im,
                        uint32_t hint,
                        uint32_t purpose)
{
  g_debug (G_STRLOC ": %s: hint: %u, purpose: %u", G_STRFUNC, hint, purpose);

  NimfxWayland *wayland = data;

  wayland->pending_password = purpose == NIMFX_WAYLAND_PURPOSE_PASSWORD ||
                              purpose == NIMFX_WAYLAND_PURPOSE_PIN ||
                              (hint & NIMFX_WAYLAND_HINT_HIDDEN_TEXT) != 0;
}

static void
v2_deactivate_now (NimfxWayland *wayland)
{
  if (!wayland->v2_active)
    return;

  /* Do not send stale commits or preedits after the text input deactivated. */
  wayland->v2_suppress_send = TRUE;
  nimfx_service_ic_reset (NIMFX_SERVICE_IC (wayland->wic));
  nimfx_service_ic_focus_out (NIMFX_SERVICE_IC (wayland->wic));
  wayland->v2_suppress_send = FALSE;

  nimfx_wayland_clear_context (wayland);
}

static void
v2_handle_done (void *data,
                G_GNUC_UNUSED struct zwp_input_method_v2 *im)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWayland *wayland = data;
  gboolean      want_active = wayland->pending_active;
  gboolean      saw_activate = wayland->pending_activate;
  gboolean      has_surrounding = wayland->pending_has_surrounding;
  gchar        *surrounding = g_steal_pointer (&wayland->pending_surrounding_text);
  guint         surrounding_cursor = wayland->pending_surrounding_cursor;
  uint32_t      change_cause = wayland->pending_change_cause;

  wayland->pending_activate = FALSE;
  nimfx_wayland_clear_pending_v2 (wayland);
  wayland->serial++;

  if (want_active && wayland->v2_active && saw_activate)
    v2_deactivate_now (wayland);

  if (want_active && !wayland->v2_active)
  {
    g_clear_pointer (&wayland->surrounding_text, g_free);
    wayland->surrounding_text = g_steal_pointer (&surrounding);
    wayland->surrounding_cursor = surrounding_cursor;
    wayland->v2_active = TRUE;

    if (wayland->vk_manager != NULL && wayland->seat != NULL)
    {
      if (wayland->virtual_keyboard == NULL)
      {
        wayland->virtual_keyboard =
          zwp_virtual_keyboard_manager_v1_create_virtual_keyboard (wayland->vk_manager,
                                                                   wayland->seat);
        wayland->vk_has_keymap = FALSE;
      }

      wayland->keyboard_grab_v2 =
        zwp_input_method_v2_grab_keyboard (wayland->input_method_v2);
      zwp_input_method_keyboard_grab_v2_add_listener (wayland->keyboard_grab_v2,
                                                      &v2_keyboard_listener,
                                                      wayland);
    }
    nimfx_service_ic_set_password_mode (NIMFX_SERVICE_IC (wayland->wic),
                                        wayland->pending_password);
    nimfx_service_ic_focus_in (NIMFX_SERVICE_IC (wayland->wic));
  }
  else if (want_active && wayland->v2_active)
  {
    if (has_surrounding)
    {
      g_clear_pointer (&wayland->surrounding_text, g_free);
      wayland->surrounding_text = g_steal_pointer (&surrounding);
      wayland->surrounding_cursor = surrounding_cursor;
    }

    /* The client keeps showing the preedit until the input method replaces it,
     * so let the engine commit its text and clear the preedit. */
    if (change_cause == NIMFX_WAYLAND_CHANGE_CAUSE_OTHER)
      nimfx_service_ic_reset (NIMFX_SERVICE_IC (wayland->wic));

    nimfx_service_ic_set_password_mode (NIMFX_SERVICE_IC (wayland->wic),
                                        wayland->pending_password);
  }
  else if (!want_active && wayland->v2_active)
  {
    v2_deactivate_now (wayland);
  }

  g_free (surrounding);
}

static void
v2_handle_unavailable (void *data,
                       G_GNUC_UNUSED struct zwp_input_method_v2 *im)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWayland *wayland = data;

  wayland->pending_active = FALSE;
  wayland->pending_activate = FALSE;
  nimfx_wayland_clear_pending_v2 (wayland);
  v2_deactivate_now (wayland);
  g_clear_pointer (&wayland->input_method_v2, zwp_input_method_v2_destroy);

  /* Defer full stop until wl_display_dispatch_pending() unwinds. */
  if (wayland->event_source != NULL)
    ((NimfxWaylandEventSource *) wayland->event_source)->fatal = TRUE;
}

static const struct zwp_input_method_v2_listener v2_input_method_listener = {
  .activate          = v2_handle_activate,
  .deactivate        = v2_handle_deactivate,
  .surrounding_text  = v2_handle_surrounding_text,
  .text_change_cause = v2_handle_text_change_cause,
  .content_type      = v2_handle_content_type,
  .done              = v2_handle_done,
  .unavailable       = v2_handle_unavailable,
};

/* *************************************************************************
 * input-method-unstable-v1 (fallback)
 * *************************************************************************/

static void
handle_surrounding_text (void *data,
                         G_GNUC_UNUSED struct zwp_input_method_context_v1 *context,
                         const char *text,
                         uint32_t    cursor,
                         G_GNUC_UNUSED uint32_t anchor)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWayland *wayland = data;

  g_clear_pointer (&wayland->surrounding_text, g_free);
  wayland->surrounding_cursor = 0;

  /* Keep only text whose cursor sits on a character boundary. */
  if (!nimfx_wayland_surrounding_is_valid (text, cursor))
    return;

  wayland->surrounding_text   = g_strdup (text);
  wayland->surrounding_cursor = cursor;
}

static void
handle_reset (void *data,
              G_GNUC_UNUSED struct zwp_input_method_context_v1 *context)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWayland *wayland = data;
  struct zwp_input_method_context_v1 *active = wayland->context;

  /* The client already replaced the preedit with its commit text, so drop
   * the engine state without sending a commit or preedit. */
  wayland->context = NULL;
  nimfx_service_ic_reset (NIMFX_SERVICE_IC (wayland->wic));
  wayland->context = active;
}

static void
handle_content_type (void *data,
                     G_GNUC_UNUSED struct zwp_input_method_context_v1 *context,
                     uint32_t hint,
                     uint32_t purpose)
{
  g_debug (G_STRLOC ": %s: hint: %u, purpose: %u", G_STRFUNC, hint, purpose);

  NimfxWayland *wayland = data;

  nimfx_service_ic_set_password_mode (NIMFX_SERVICE_IC (wayland->wic),
    purpose == ZWP_TEXT_INPUT_V1_CONTENT_PURPOSE_PASSWORD ||
    (hint & ZWP_TEXT_INPUT_V1_CONTENT_HINT_HIDDEN_TEXT) != 0);
}

static void
handle_invoke_action (G_GNUC_UNUSED void *data,
                      G_GNUC_UNUSED struct zwp_input_method_context_v1 *context,
                      G_GNUC_UNUSED uint32_t button,
                      G_GNUC_UNUSED uint32_t index)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

static void
handle_commit_state (void *data,
                     G_GNUC_UNUSED struct zwp_input_method_context_v1 *context,
                     uint32_t serial)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWayland *wayland = data;

  wayland->serial = serial;
}

static void
handle_preferred_language (G_GNUC_UNUSED void *data,
                           G_GNUC_UNUSED struct zwp_input_method_context_v1 *context,
                           G_GNUC_UNUSED const char *language)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

static const struct zwp_input_method_context_v1_listener input_method_context_listener = {
  handle_surrounding_text,
  handle_reset,
  handle_content_type,
  handle_invoke_action,
  handle_commit_state,
  handle_preferred_language
};

static void
input_method_keyboard_keymap (void               *data,
                              G_GNUC_UNUSED struct wl_keyboard *wl_keyboard,
                              uint32_t            format,
                              int32_t             fd,
                              uint32_t            size)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWayland *wayland = data;

  nimfx_wayland_load_keymap (wayland, format, fd, size);
  if (fd >= 0)
    close (fd);
}

static void
input_method_keyboard_key (void *data,
                           G_GNUC_UNUSED struct wl_keyboard *wl_keyboard,
                           uint32_t serial,
                           uint32_t time,
                           uint32_t key,
                           uint32_t state_w)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWayland *wayland = data;

  if (!wayland->state || !wayland->context)
    return;

  nimfx_wayland_process_key (wayland, serial, time, key, state_w);
}

static void
input_method_keyboard_modifiers (void *data,
                                 G_GNUC_UNUSED struct wl_keyboard *wl_keyboard,
                                 uint32_t serial,
                                 uint32_t mods_depressed,
                                 uint32_t mods_latched,
                                 uint32_t mods_locked,
                                 uint32_t group)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWayland *wayland = data;
  struct zwp_input_method_context_v1 *context = wayland->context;

  if (wayland->state == NULL || context == NULL)
    return;

  nimfx_wayland_update_modifiers (wayland, mods_depressed, mods_latched,
                                  mods_locked, group);

  zwp_input_method_context_v1_modifiers (context, serial,
                                         mods_depressed, mods_latched,
                                         mods_locked, group);
}

static void
input_method_keyboard_enter (G_GNUC_UNUSED void *data,
                             G_GNUC_UNUSED struct wl_keyboard *wl_keyboard,
                             G_GNUC_UNUSED uint32_t serial,
                             G_GNUC_UNUSED struct wl_surface *surface,
                             G_GNUC_UNUSED struct wl_array *keys)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

static void
input_method_keyboard_leave (G_GNUC_UNUSED void *data,
                             G_GNUC_UNUSED struct wl_keyboard *wl_keyboard,
                             G_GNUC_UNUSED uint32_t serial,
                             G_GNUC_UNUSED struct wl_surface *surface)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

static void
input_method_keyboard_repeat_info (void *data,
                                   G_GNUC_UNUSED struct wl_keyboard *wl_keyboard,
                                   int32_t rate,
                                   int32_t delay)
{
  g_debug (G_STRLOC ": %s: rate: %d, delay: %d", G_STRFUNC, rate, delay);

  nimfx_wayland_set_repeat_info (data, rate, delay);
}

/* libwayland aborts on an event without a handler, whatever the version of the
 * object is. KWin sends repeat_info since 6.7. */
static const struct wl_keyboard_listener input_method_keyboard_listener = {
  .keymap      = input_method_keyboard_keymap,
  .enter       = input_method_keyboard_enter,
  .leave       = input_method_keyboard_leave,
  .key         = input_method_keyboard_key,
  .modifiers   = input_method_keyboard_modifiers,
  .repeat_info = input_method_keyboard_repeat_info,
};

static void
input_method_activate (void *data,
                       struct zwp_input_method_v1 *input_method,
                       struct zwp_input_method_context_v1 *context)
{
  g_debug (G_STRLOC ": %s: %p, %p", G_STRFUNC, input_method, context);

  NimfxWayland *wayland = data;

  if (wayland->context != NULL)
  {
    nimfx_service_ic_reset (NIMFX_SERVICE_IC (wayland->wic));
    nimfx_service_ic_focus_out (NIMFX_SERVICE_IC (wayland->wic));
  }

  nimfx_wayland_clear_context (wayland);

  wayland->serial = 0;
  wayland->context = context;
  zwp_input_method_context_v1_add_listener (context,
                                            &input_method_context_listener,
                                            wayland);
  wayland->keyboard = zwp_input_method_context_v1_grab_keyboard (context);
  wl_keyboard_add_listener (wayland->keyboard,
                            &input_method_keyboard_listener,
                            wayland);
  /* The compositor sends the content type of the new context after this. */
  nimfx_service_ic_set_password_mode (NIMFX_SERVICE_IC (wayland->wic), FALSE);
  /* Lets the tray and hotkeys target this context. */
  nimfx_service_ic_focus_in (NIMFX_SERVICE_IC (wayland->wic));
}

static void
input_method_deactivate (void *data,
                         struct zwp_input_method_v1 *input_method,
                         struct zwp_input_method_context_v1 *context)
{
  g_debug (G_STRLOC ": %s: %p, %p", G_STRFUNC, input_method, context);

  NimfxWayland *wayland = data;

  if (!wayland->context || context != wayland->context)
    return;

  nimfx_service_ic_reset (NIMFX_SERVICE_IC (wayland->wic));
  nimfx_service_ic_focus_out (NIMFX_SERVICE_IC (wayland->wic));
  nimfx_wayland_clear_context (wayland);
}

static const struct zwp_input_method_v1_listener input_method_listener = {
  input_method_activate,
  input_method_deactivate
};

static void
registry_handle_global (void               *data,
                        struct wl_registry *registry,
                        uint32_t            name,
                        const char         *interface,
                        G_GNUC_UNUSED uint32_t version)
{
  g_debug (G_STRLOC ": %s: %s", G_STRFUNC, interface);

  NimfxWayland *wayland = data;

  if (!g_strcmp0 (interface, wl_seat_interface.name) && wayland->seat == NULL)
  {
    wayland->seat = wl_registry_bind (registry, name, &wl_seat_interface, 1);
  }
  else if (!g_strcmp0 (interface, zwp_input_method_manager_v2_interface.name) &&
           wayland->im_manager_v2 == NULL)
  {
    wayland->im_manager_v2 =
      wl_registry_bind (registry, name, &zwp_input_method_manager_v2_interface, 1);
  }
  else if (!g_strcmp0 (interface, zwp_virtual_keyboard_manager_v1_interface.name) &&
           wayland->vk_manager == NULL)
  {
    wayland->vk_manager =
      wl_registry_bind (registry, name, &zwp_virtual_keyboard_manager_v1_interface, 1);
  }
  else if (!g_strcmp0 (interface, zwp_input_method_v1_interface.name) &&
           wayland->input_method == NULL)
  {
    wayland->input_method =
      wl_registry_bind (registry, name, &zwp_input_method_v1_interface, 1);
  }
}

static void
registry_handle_global_remove (G_GNUC_UNUSED void *data,
                               G_GNUC_UNUSED struct wl_registry *registry,
                               G_GNUC_UNUSED uint32_t name)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

static const struct wl_registry_listener registry_listener = {
  registry_handle_global,
  registry_handle_global_remove
};

static gboolean
nimfx_wayland_is_active (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return NIMFX_WAYLAND (service)->active;
}

static gboolean
nimfx_wayland_start (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWayland *wayland = NIMFX_WAYLAND (service);
  const gchar *type;

  if (wayland->active)
    return TRUE;

  type = g_getenv ("XDG_SESSION_TYPE");

  if (type && g_strcmp0 (type, "wayland"))
    return FALSE;

  wayland->display = wl_display_connect (NULL);
  if (wayland->display == NULL)
  {
    g_warning (G_STRLOC ": %s: wl_display_connect() failed", G_STRFUNC);
    return FALSE;
  }

  wayland->registry = wl_display_get_registry (wayland->display);
  wl_registry_add_listener (wayland->registry, &registry_listener, wayland);
  wl_display_roundtrip (wayland->display);

  if (wayland->im_manager_v2 != NULL && wayland->seat != NULL &&
      wayland->vk_manager != NULL)
  {
    /* Prefer input-method-unstable-v2 (requires virtual-keyboard-v1 to forward
     * unhandled keys); drop unused v1 binding if present. */
    g_clear_pointer (&wayland->input_method, zwp_input_method_v1_destroy);
    wayland->input_method_v2 =
      zwp_input_method_manager_v2_get_input_method (wayland->im_manager_v2,
                                                    wayland->seat);
    zwp_input_method_v2_add_listener (wayland->input_method_v2,
                                      &v2_input_method_listener,
                                      wayland);
    wl_display_flush (wayland->display);
  }
  else if (wayland->input_method != NULL)
  {
    /* Fall back to input-method-unstable-v1 for legacy compositors. */
    g_clear_pointer (&wayland->im_manager_v2, zwp_input_method_manager_v2_destroy);
    g_clear_pointer (&wayland->vk_manager, zwp_virtual_keyboard_manager_v1_destroy);
    g_clear_pointer (&wayland->seat, wl_seat_destroy);
    zwp_input_method_v1_add_listener (wayland->input_method,
                                      &input_method_listener,
                                      wayland);
  }
  else
  {
    g_critical (G_STRLOC ": %s: No input_method global", G_STRFUNC);
    nimfx_wayland_stop (service);
    return FALSE;
  }

  wayland->xkb_context = xkb_context_new (XKB_CONTEXT_NO_FLAGS);
  if (wayland->xkb_context == NULL)
  {
    g_critical (G_STRLOC ": %s: xkb_context_new() failed", G_STRFUNC);
    nimfx_wayland_stop (service);
    return FALSE;
  }

  wayland->forwarded_keys = g_hash_table_new (NULL, NULL);
  wayland->repeat_rate  = NIMFX_WAYLAND_REPEAT_RATE;
  wayland->repeat_delay = NIMFX_WAYLAND_REPEAT_DELAY;
  wayland->wic = nimfx_wayland_ic_new (wayland);
  wayland->context = NULL;
  wayland->event_source = nimfx_wayland_source_new (wayland);
  g_source_attach (wayland->event_source, NULL);

  wayland->active = TRUE;

  return TRUE;
}

static void
nimfx_wayland_change_engine_by_id (NimfxService *service,
                                   const gchar *engine_id)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWayland *wayland = NIMFX_WAYLAND (service);

  if (wayland->wic)
    nimfx_service_ic_change_engine_by_id (NIMFX_SERVICE_IC (wayland->wic),
                                          engine_id);
}

static void
nimfx_wayland_change_engine (NimfxService *service,
                             const gchar *engine_id,
                             const gchar *method_id)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWayland *wayland = NIMFX_WAYLAND (service);

  if (wayland->wic)
    nimfx_service_ic_change_engine (NIMFX_SERVICE_IC (wayland->wic),
                                    engine_id, method_id);
}

static const gchar *
nimfx_wayland_get_id (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (NIMFX_IS_SERVICE (service), NULL);

  return NIMFX_WAYLAND (service)->id;
}

static void
nimfx_wayland_init (NimfxWayland *wayland)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  wayland->id = g_strdup (NIMFX_WAYLAND_ID);
}

static void
nimfx_wayland_finalize (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxWayland *wayland = NIMFX_WAYLAND (object);

  nimfx_wayland_stop (NIMFX_SERVICE (wayland));

  g_free (wayland->id);

  G_OBJECT_CLASS (nimfx_wayland_parent_class)->finalize (object);
}

static void
nimfx_wayland_class_init (NimfxWaylandClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GObjectClass      *object_class  = G_OBJECT_CLASS (class);
  NimfxServiceClass *service_class = NIMFX_SERVICE_CLASS (class);

  service_class->get_id    = nimfx_wayland_get_id;
  service_class->start     = nimfx_wayland_start;
  service_class->stop      = nimfx_wayland_stop;
  service_class->is_active = nimfx_wayland_is_active;
  service_class->change_engine       = nimfx_wayland_change_engine;
  service_class->change_engine_by_id = nimfx_wayland_change_engine_by_id;

  object_class->finalize = nimfx_wayland_finalize;
}

static void
nimfx_wayland_class_finalize (G_GNUC_UNUSED NimfxWaylandClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

void
module_register_type (GTypeModule *type_module)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimfx_wayland_register_type (type_module);
}

GType
module_get_type ()
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return nimfx_wayland_get_type ();
}
