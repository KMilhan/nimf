/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*-  */
/*
 * nimfx-events.h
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

#ifndef __NIMFX_EVENTS_H__
#define __NIMFX_EVENTS_H__

#include <glib-object.h>
#include "nimfx-types.h"

G_BEGIN_DECLS

typedef struct _NimfxEventKey NimfxEventKey;
typedef union  _NimfxEvent    NimfxEvent;

/**
 * NimfxEventType:
 * @NIMFX_EVENT_NOTHING: a special code to indicate a null event.
 * @NIMFX_EVENT_KEY_PRESS: a key has been pressed.
 * @NIMFX_EVENT_KEY_RELEASE: a key has been released.
 */
typedef enum
{
  NIMFX_EVENT_NOTHING     = -1,
  NIMFX_EVENT_KEY_PRESS   =  0,
  NIMFX_EVENT_KEY_RELEASE =  1,
} NimfxEventType;

/**
 * NimfxEventKey:
 * @type: the type of the event (%NIMFX_EVENT_KEY_PRESS or
 *   %NIMFX_EVENT_KEY_RELEASE).
 * @state: (type NimfxModifierType): a bit-mask representing the state of
 *   the modifier keys (e.g. Control, Shift and Alt) and the pointer
 *   buttons. See #NimfxModifierType.
 * @keyval: the key that was pressed or released. See the
 *   `nimfx-key-syms.h` header file for a complete list of Nimfx key codes.
 * @hardware_keycode: the raw code of the key that was pressed or released.
 *
 * Describes a key press or key release event.
 */
struct _NimfxEventKey
{
  NimfxEventType type;
  guint32        state;
  guint32        keyval;
  guint32        hardware_keycode;
};

/**
 * NimfxEvent:
 * @type: a #NimfxEventType
 * @key: a #NimfxEventKey
 *
 * A #NimfxEvent contains a union.
 */
union _NimfxEvent
{
  NimfxEventType type;
  NimfxEventKey  key;
};

NimfxEvent *nimfx_event_new                      (NimfxEventType     type);
void        nimfx_event_free                     (NimfxEvent        *event);
gboolean    nimfx_event_matches                  (NimfxEvent        *event,
                                                  const NimfxKey   **keys);
guint       nimfx_event_keycode_to_qwerty_keyval (const NimfxEvent  *event);

G_END_DECLS

#endif /* __NIMFX_EVENTS_H__ */
