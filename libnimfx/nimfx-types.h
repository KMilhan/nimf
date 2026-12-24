/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-types.h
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

#ifndef __NIMFX_TYPES_H__
#define __NIMFX_TYPES_H__

#include <glib-object.h>

G_BEGIN_DECLS

/* copied from GdkModifierType in gdktypes.h for compatibility */
/**
 * NimfxModifierType:
 * @NIMFX_SHIFT_MASK: the Shift key.
 * @NIMFX_LOCK_MASK: a Lock key (depending on the modifier mapping of the
 *  X server this may either be CapsLock or ShiftLock).
 * @NIMFX_CONTROL_MASK: the Control key.
 * @NIMFX_MOD1_MASK: the fourth modifier key (it depends on the modifier
 *  mapping of the X server which key is interpreted as this modifier, but
 *  normally it is the Alt key).
 * @NIMFX_MOD2_MASK: the fifth modifier key (it depends on the modifier
 *  mapping of the X server which key is interpreted as this modifier).
 * @NIMFX_MOD3_MASK: the sixth modifier key (it depends on the modifier
 *  mapping of the X server which key is interpreted as this modifier).
 * @NIMFX_MOD4_MASK: the seventh modifier key (it depends on the modifier
 *  mapping of the X server which key is interpreted as this modifier).
 * @NIMFX_MOD5_MASK: the eighth modifier key (it depends on the modifier
 *  mapping of the X server which key is interpreted as this modifier).
 * @NIMFX_BUTTON1_MASK: the first mouse button.
 * @NIMFX_BUTTON2_MASK: the second mouse button.
 * @NIMFX_BUTTON3_MASK: the third mouse button.
 * @NIMFX_BUTTON4_MASK: the fourth mouse button.
 * @NIMFX_BUTTON5_MASK: the fifth mouse button.
 * @NIMFX_MODIFIER_RESERVED_13_MASK: A reserved bit flag; do not use in your own code
 * @NIMFX_MODIFIER_RESERVED_14_MASK: A reserved bit flag; do not use in your own code
 * @NIMFX_MODIFIER_RESERVED_15_MASK: A reserved bit flag; do not use in your own code
 * @NIMFX_MODIFIER_RESERVED_16_MASK: A reserved bit flag; do not use in your own code
 * @NIMFX_MODIFIER_RESERVED_17_MASK: A reserved bit flag; do not use in your own code
 * @NIMFX_MODIFIER_RESERVED_18_MASK: A reserved bit flag; do not use in your own code
 * @NIMFX_MODIFIER_RESERVED_19_MASK: A reserved bit flag; do not use in your own code
 * @NIMFX_MODIFIER_RESERVED_20_MASK: A reserved bit flag; do not use in your own code
 * @NIMFX_MODIFIER_RESERVED_21_MASK: A reserved bit flag; do not use in your own code
 * @NIMFX_MODIFIER_RESERVED_22_MASK: A reserved bit flag; do not use in your own code
 * @NIMFX_MODIFIER_RESERVED_23_MASK: A reserved bit flag; do not use in your own code
 * @NIMFX_MODIFIER_RESERVED_24_MASK: A reserved bit flag; do not use in your own code
 * @NIMFX_MODIFIER_RESERVED_25_MASK: A reserved bit flag; do not use in your own code
 * @NIMFX_SUPER_MASK: the Super modifier.
 * @NIMFX_HYPER_MASK: the Hyper modifier.
 * @NIMFX_META_MASK: the Meta modifier.
 * @NIMFX_MODIFIER_RESERVED_29_MASK: A reserved bit flag; do not use in your own code
 * @NIMFX_RELEASE_MASK: exists because of compatibility.
 * @NIMFX_MODIFIER_MASK: a mask covering all modifier types.
 *
 * A set of bit-flags to indicate the state of modifier keys and mouse buttons
 * in various event types. Typical modifier keys are Shift, Control, Meta,
 * Super, Hyper, Alt, Compose, Apple, CapsLock or ShiftLock.
 */
typedef enum
{
  NIMFX_SHIFT_MASK    = 1 << 0, /*< nick=<Shift> >*/
  NIMFX_LOCK_MASK     = 1 << 1, /*< nick=<Lock> >*/
  NIMFX_CONTROL_MASK  = 1 << 2, /*< nick=<Control> >*/
  NIMFX_MOD1_MASK     = 1 << 3, /*< nick=<Mod1> >*/
  NIMFX_MOD2_MASK     = 1 << 4, /*< nick=<Mod2> >*/
  NIMFX_MOD3_MASK     = 1 << 5, /*< nick=<Mod3> >*/
  NIMFX_MOD4_MASK     = 1 << 6, /*< nick=<Mod4> >*/
  NIMFX_MOD5_MASK     = 1 << 7, /*< nick=<Mod5> >*/
  NIMFX_BUTTON1_MASK  = 1 << 8, /*< nick=<Button1> >*/
  NIMFX_BUTTON2_MASK  = 1 << 9, /*< nick=<Button2> >*/
  NIMFX_BUTTON3_MASK  = 1 << 10, /*< nick=<Button3> >*/
  NIMFX_BUTTON4_MASK  = 1 << 11, /*< nick=<Button4> >*/
  NIMFX_BUTTON5_MASK  = 1 << 12, /*< nick=<Button5> >*/

  NIMFX_MODIFIER_RESERVED_13_MASK  = 1 << 13,
  NIMFX_MODIFIER_RESERVED_14_MASK  = 1 << 14,
  NIMFX_MODIFIER_RESERVED_15_MASK  = 1 << 15,
  NIMFX_MODIFIER_RESERVED_16_MASK  = 1 << 16,
  NIMFX_MODIFIER_RESERVED_17_MASK  = 1 << 17,
  NIMFX_MODIFIER_RESERVED_18_MASK  = 1 << 18,
  NIMFX_MODIFIER_RESERVED_19_MASK  = 1 << 19,
  NIMFX_MODIFIER_RESERVED_20_MASK  = 1 << 20,
  NIMFX_MODIFIER_RESERVED_21_MASK  = 1 << 21,
  NIMFX_MODIFIER_RESERVED_22_MASK  = 1 << 22,
  NIMFX_MODIFIER_RESERVED_23_MASK  = 1 << 23,
  NIMFX_MODIFIER_RESERVED_24_MASK  = 1 << 24,
  NIMFX_MODIFIER_RESERVED_25_MASK  = 1 << 25,

  NIMFX_SUPER_MASK    = 1 << 26, /*< nick=<Super> >*/
  NIMFX_HYPER_MASK    = 1 << 27, /*< nick=<Hyper> >*/
  NIMFX_META_MASK     = 1 << 28, /*< nick=<Meta> >*/

  NIMFX_MODIFIER_RESERVED_29_MASK  = 1 << 29,

  NIMFX_RELEASE_MASK  = 1 << 30, /*< nick=<Release> >*/

  /* Combination of NIMFX_SHIFT_MASK..NIMFX_BUTTON5_MASK + NIMFX_SUPER_MASK
     + NIMFX_HYPER_MASK + NIMFX_META_MASK + NIMFX_RELEASE_MASK */
  NIMFX_MODIFIER_MASK = 0x5c001fff
} NimfxModifierType;

/**
 * NimfxRectangle:
 * @x: x
 * @y: y
 * @width: width
 * @height: height
 *
 * Defines the position and size of a rectangle.
 */
typedef struct {
  int x, y;
  int width, height;
} NimfxRectangle;

/**
 * NimfxKey:
 * @state: a bit-mask representing the state of the modifier keys
 * @keyval: the key that was pressed or released.
 */
typedef struct {
  guint32 state;
  guint32 keyval;
} NimfxKey;

/**
 * NimfxPreeditState:
 * @NIMFX_PREEDIT_STATE_START: presents preedit-start state.
 * @NIMFX_PREEDIT_STATE_END: presents preedit-end state.
 */
typedef enum
{
  NIMFX_PREEDIT_STATE_START = 1,
  NIMFX_PREEDIT_STATE_END   = 0
} NimfxPreeditState;

/**
 * NimfxPreeditAttrType:
 * @NIMFX_PREEDIT_ATTR_UNDERLINE: whether the text has an underline
 * @NIMFX_PREEDIT_ATTR_HIGHLIGHT: whether the text has a highlight
 */
typedef enum
{
  NIMFX_PREEDIT_ATTR_UNDERLINE,
  NIMFX_PREEDIT_ATTR_HIGHLIGHT
} NimfxPreeditAttrType;

/**
 * NimfxPreeditAttr:
 * @type: a #NimfxPreeditAttrType
 * @start_index: the start index of the range (in characters).
 * @end_index: end index of the range (in characters). The character at this
 *   index is not included in the range.
 */
typedef struct {
  NimfxPreeditAttrType type;
  guint start_index; /* in characters */
  guint end_index; /* in characters. The character at this index is not included */
} NimfxPreeditAttr;

/**
 * NimfxMethodInfo:
 * @method_id: method id of the engine
 * @label: human readable label
 * @group: human readable group name
 */
typedef struct
{
  gchar *method_id; /* method id */
  gchar *label;     /* Human readable label */
  gchar *group;     /* Human readable group name */
} NimfxMethodInfo;

NimfxKey  *nimfx_key_new            (void);
NimfxKey  *nimfx_key_new_from_nicks (const gchar **nicks);
void       nimfx_key_free           (NimfxKey     *key);
NimfxKey **nimfx_key_newv           (const gchar **keys);
void       nimfx_key_freev          (NimfxKey    **keys);

NimfxPreeditAttr  *nimfx_preedit_attr_new   (NimfxPreeditAttrType type,
                                             guint                start_index,
                                             guint                end_index);
NimfxPreeditAttr **nimfx_preedit_attrs_copy (NimfxPreeditAttr   **attrs);
void               nimfx_preedit_attr_free  (NimfxPreeditAttr    *attr);
void               nimfx_preedit_attr_freev (NimfxPreeditAttr   **attrs);

NimfxMethodInfo *nimfx_method_info_new      (void);
void             nimfx_method_info_free     (NimfxMethodInfo  *info);
void             nimfx_method_info_freev    (NimfxMethodInfo **infos);

G_END_DECLS

#endif /* __NIMFX_TYPES_H__ */
