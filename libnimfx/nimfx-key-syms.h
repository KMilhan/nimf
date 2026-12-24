/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-key-syms.h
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

#ifndef __NIMFX_KEY_SYMS_H__
#define __NIMFX_KEY_SYMS_H__

#if !defined (__NIMFX_H_INSIDE__) && !defined (NIMFX_COMPILATION)
#error "Only <nimfx.h> can be included directly."
#endif

#include <glib.h>

G_BEGIN_DECLS

/**
 * SECTION:nimfx-key-syms
 * @title: Key symbols
 * @section_id: nimfx-key-syms
 */

/**
 * NimfxKeySym:
 * @NIMFX_KEY_space: space
 * @NIMFX_KEY_exclam: exclam
 * @NIMFX_KEY_quotedbl: quotedbl
 * @NIMFX_KEY_numbersign: numbersign
 * @NIMFX_KEY_dollar: dollar
 * @NIMFX_KEY_percent: percent
 * @NIMFX_KEY_ampersand: ampersand
 * @NIMFX_KEY_apostrophe: apostrophe
 * @NIMFX_KEY_parenleft: parenleft
 * @NIMFX_KEY_parenright: parenright
 * @NIMFX_KEY_asterisk: asterisk
 * @NIMFX_KEY_plus: plus
 * @NIMFX_KEY_comma: comma
 * @NIMFX_KEY_minus: minus
 * @NIMFX_KEY_period: period
 * @NIMFX_KEY_slash: slash
 * @NIMFX_KEY_0: 0
 * @NIMFX_KEY_1: 1
 * @NIMFX_KEY_2: 2
 * @NIMFX_KEY_3: 3
 * @NIMFX_KEY_4: 4
 * @NIMFX_KEY_5: 5
 * @NIMFX_KEY_6: 6
 * @NIMFX_KEY_7: 7
 * @NIMFX_KEY_8: 8
 * @NIMFX_KEY_9: 9
 * @NIMFX_KEY_colon: colon
 * @NIMFX_KEY_semicolon: semicolon
 * @NIMFX_KEY_less: less
 * @NIMFX_KEY_equal: equal
 * @NIMFX_KEY_greater: greater
 * @NIMFX_KEY_question: question
 * @NIMFX_KEY_at: at
 * @NIMFX_KEY_A: A
 * @NIMFX_KEY_B: B
 * @NIMFX_KEY_C: C
 * @NIMFX_KEY_D: D
 * @NIMFX_KEY_E: E
 * @NIMFX_KEY_F: F
 * @NIMFX_KEY_G: G
 * @NIMFX_KEY_H: H
 * @NIMFX_KEY_I: I
 * @NIMFX_KEY_J: J
 * @NIMFX_KEY_K: K
 * @NIMFX_KEY_L: L
 * @NIMFX_KEY_M: M
 * @NIMFX_KEY_N: N
 * @NIMFX_KEY_O: O
 * @NIMFX_KEY_P: P
 * @NIMFX_KEY_Q: Q
 * @NIMFX_KEY_R: R
 * @NIMFX_KEY_S: S
 * @NIMFX_KEY_T: T
 * @NIMFX_KEY_U: U
 * @NIMFX_KEY_V: V
 * @NIMFX_KEY_W: W
 * @NIMFX_KEY_X: X
 * @NIMFX_KEY_Y: Y
 * @NIMFX_KEY_Z: Z
 * @NIMFX_KEY_bracketleft: bracketleft
 * @NIMFX_KEY_backslash: backslash
 * @NIMFX_KEY_bracketright: bracketright
 * @NIMFX_KEY_asciicircum: asciicircum
 * @NIMFX_KEY_underscore: underscore
 * @NIMFX_KEY_grave: grave
 * @NIMFX_KEY_a: a
 * @NIMFX_KEY_b: b
 * @NIMFX_KEY_c: c
 * @NIMFX_KEY_d: d
 * @NIMFX_KEY_e: e
 * @NIMFX_KEY_f: f
 * @NIMFX_KEY_g: g
 * @NIMFX_KEY_h: h
 * @NIMFX_KEY_i: i
 * @NIMFX_KEY_j: j
 * @NIMFX_KEY_k: k
 * @NIMFX_KEY_l: l
 * @NIMFX_KEY_m: m
 * @NIMFX_KEY_n: n
 * @NIMFX_KEY_o: o
 * @NIMFX_KEY_p: p
 * @NIMFX_KEY_q: q
 * @NIMFX_KEY_r: r
 * @NIMFX_KEY_s: s
 * @NIMFX_KEY_t: t
 * @NIMFX_KEY_u: u
 * @NIMFX_KEY_v: v
 * @NIMFX_KEY_w: w
 * @NIMFX_KEY_x: x
 * @NIMFX_KEY_y: y
 * @NIMFX_KEY_z: z
 * @NIMFX_KEY_braceleft: braceleft
 * @NIMFX_KEY_bar: bar
 * @NIMFX_KEY_braceright: braceright
 * @NIMFX_KEY_asciitilde: asciitilde
 * @NIMFX_KEY_ISO_Level3_Shift: ISO_Level3_Shift
 * @NIMFX_KEY_ISO_Left_Tab: ISO_Left_Tab
 * @NIMFX_KEY_BackSpace: BackSpace
 * @NIMFX_KEY_Tab: Tab
 * @NIMFX_KEY_Return: Return
 * @NIMFX_KEY_Pause: Pause
 * @NIMFX_KEY_Scroll_Lock: Scroll_Lock
 * @NIMFX_KEY_Sys_Req: Sys_Req
 * @NIMFX_KEY_Escape: Escape
 * @NIMFX_KEY_Multi_key: Multi_key
 * @NIMFX_KEY_Kanji: Kanji
 * @NIMFX_KEY_Kana_Shift: Kana_Shift
 * @NIMFX_KEY_Hangul: Hangul
 * @NIMFX_KEY_Hangul_Hanja: Hangul_Hanja
 * @NIMFX_KEY_Home: Home
 * @NIMFX_KEY_Left: Left
 * @NIMFX_KEY_Up: Up
 * @NIMFX_KEY_Right: Right
 * @NIMFX_KEY_Down: Down
 * @NIMFX_KEY_Page_Up: Page_Up
 * @NIMFX_KEY_Page_Down: Page_Down
 * @NIMFX_KEY_End: End
 * @NIMFX_KEY_Print: Print
 * @NIMFX_KEY_Execute: Execut
 * @NIMFX_KEY_Insert: Insert
 * @NIMFX_KEY_Menu: Menu
 * @NIMFX_KEY_Break: Break
 * @NIMFX_KEY_KP_Enter: KP_Enter
 * @NIMFX_KEY_KP_Left: KP_Left
 * @NIMFX_KEY_KP_Up: KP_Up
 * @NIMFX_KEY_KP_Right: KP_Right
 * @NIMFX_KEY_KP_Down: KP_Down
 * @NIMFX_KEY_KP_Page_Up: KP_Page_Up
 * @NIMFX_KEY_KP_Page_Down: KP_Page_Down
 * @NIMFX_KEY_KP_Delete: KP_Delete
 * @NIMFX_KEY_KP_Multiply: KP_Multiply
 * @NIMFX_KEY_KP_Add: KP_Add
 * @NIMFX_KEY_KP_Subtract: KP_Subtract
 * @NIMFX_KEY_KP_Decimal: KP_Decimal
 * @NIMFX_KEY_KP_Divide: KP_Divide
 * @NIMFX_KEY_KP_0: KP_0
 * @NIMFX_KEY_KP_1: KP_1
 * @NIMFX_KEY_KP_2: KP_2
 * @NIMFX_KEY_KP_3: KP_3
 * @NIMFX_KEY_KP_4: KP_4
 * @NIMFX_KEY_KP_5: KP_5
 * @NIMFX_KEY_KP_6: KP_6
 * @NIMFX_KEY_KP_7: KP_7
 * @NIMFX_KEY_KP_8: KP_8
 * @NIMFX_KEY_KP_9: KP_9
 * @NIMFX_KEY_F1: F1
 * @NIMFX_KEY_F2: F2
 * @NIMFX_KEY_F3: F3
 * @NIMFX_KEY_F4: F4
 * @NIMFX_KEY_F5: F5
 * @NIMFX_KEY_F6: F6
 * @NIMFX_KEY_F7: F7
 * @NIMFX_KEY_F8: F8
 * @NIMFX_KEY_F9: F9
 * @NIMFX_KEY_F10: F10
 * @NIMFX_KEY_F11: F11
 * @NIMFX_KEY_F12: F12
 * @NIMFX_KEY_Shift_L: Shift_L
 * @NIMFX_KEY_Shift_R: Shift_R
 * @NIMFX_KEY_Control_L: Control_L
 * @NIMFX_KEY_Control_R: Control_R
 * @NIMFX_KEY_Caps_Lock: Caps_Lock
 * @NIMFX_KEY_Shift_Lock: Shift_Lock
 * @NIMFX_KEY_Meta_L: Meta_L
 * @NIMFX_KEY_Meta_R: Meta_R
 * @NIMFX_KEY_Alt_L: Alt_L
 * @NIMFX_KEY_Alt_R: Alt_R
 * @NIMFX_KEY_Super_L: Super_L
 * @NIMFX_KEY_Super_R: Super_R
 * @NIMFX_KEY_Delete: Delete
 * @NIMFX_KEY_VoidSymbol: VoidSymbol
 * @NIMFX_KEY_WakeUp: WakeUp
 * @NIMFX_KEY_WebCam: WebCam
 * @NIMFX_KEY_WLAN: WLAN
 */
typedef enum
{
  NIMFX_KEY_space            = 0x020, /*< nick=space >*/
  NIMFX_KEY_exclam           = 0x021, /*< nick=exclam >*/
  NIMFX_KEY_quotedbl         = 0x022, /*< nick=quotedbl >*/
  NIMFX_KEY_numbersign       = 0x023, /*< nick=numbersign >*/
  NIMFX_KEY_dollar           = 0x024, /*< nick=dollar >*/
  NIMFX_KEY_percent          = 0x025, /*< nick=percent >*/
  NIMFX_KEY_ampersand        = 0x026, /*< nick=ampersand >*/
  NIMFX_KEY_apostrophe       = 0x027, /*< nick=apostrophe >*/
  NIMFX_KEY_parenleft        = 0x028, /*< nick=parenleft >*/
  NIMFX_KEY_parenright       = 0x029, /*< nick=parenright >*/
  NIMFX_KEY_asterisk         = 0x02a, /*< nick=asterisk >*/
  NIMFX_KEY_plus             = 0x02b, /*< nick=plus >*/
  NIMFX_KEY_comma            = 0x02c, /*< nick=comma >*/
  NIMFX_KEY_minus            = 0x02d, /*< nick=minus >*/
  NIMFX_KEY_period           = 0x02e, /*< nick=period >*/
  NIMFX_KEY_slash            = 0x02f, /*< nick=slash >*/
  NIMFX_KEY_0                = 0x030, /*< nick=0 >*/
  NIMFX_KEY_1                = 0x031, /*< nick=1 >*/
  NIMFX_KEY_2                = 0x032, /*< nick=2 >*/
  NIMFX_KEY_3                = 0x033, /*< nick=3 >*/
  NIMFX_KEY_4                = 0x034, /*< nick=4 >*/
  NIMFX_KEY_5                = 0x035, /*< nick=5 >*/
  NIMFX_KEY_6                = 0x036, /*< nick=6 >*/
  NIMFX_KEY_7                = 0x037, /*< nick=7 >*/
  NIMFX_KEY_8                = 0x038, /*< nick=8 >*/
  NIMFX_KEY_9                = 0x039, /*< nick=9 >*/
  NIMFX_KEY_colon            = 0x03a, /*< nick=colon >*/
  NIMFX_KEY_semicolon        = 0x03b, /*< nick=semicolon >*/
  NIMFX_KEY_less             = 0x03c, /*< nick=less >*/
  NIMFX_KEY_equal            = 0x03d, /*< nick=equal >*/
  NIMFX_KEY_greater          = 0x03e, /*< nick=greater >*/
  NIMFX_KEY_question         = 0x03f, /*< nick=question >*/
  NIMFX_KEY_at               = 0x040, /*< nick=at >*/
  NIMFX_KEY_A                = 0x041, /*< nick=A >*/
  NIMFX_KEY_B                = 0x042, /*< nick=B >*/
  NIMFX_KEY_C                = 0x043, /*< nick=C >*/
  NIMFX_KEY_D                = 0x044, /*< nick=D >*/
  NIMFX_KEY_E                = 0x045, /*< nick=E >*/
  NIMFX_KEY_F                = 0x046, /*< nick=F >*/
  NIMFX_KEY_G                = 0x047, /*< nick=G >*/
  NIMFX_KEY_H                = 0x048, /*< nick=H >*/
  NIMFX_KEY_I                = 0x049, /*< nick=I >*/
  NIMFX_KEY_J                = 0x04a, /*< nick=J >*/
  NIMFX_KEY_K                = 0x04b, /*< nick=K >*/
  NIMFX_KEY_L                = 0x04c, /*< nick=L >*/
  NIMFX_KEY_M                = 0x04d, /*< nick=M >*/
  NIMFX_KEY_N                = 0x04e, /*< nick=N >*/
  NIMFX_KEY_O                = 0x04f, /*< nick=O >*/
  NIMFX_KEY_P                = 0x050, /*< nick=P >*/
  NIMFX_KEY_Q                = 0x051, /*< nick=Q >*/
  NIMFX_KEY_R                = 0x052, /*< nick=R >*/
  NIMFX_KEY_S                = 0x053, /*< nick=S >*/
  NIMFX_KEY_T                = 0x054, /*< nick=T >*/
  NIMFX_KEY_U                = 0x055, /*< nick=U >*/
  NIMFX_KEY_V                = 0x056, /*< nick=V >*/
  NIMFX_KEY_W                = 0x057, /*< nick=W >*/
  NIMFX_KEY_X                = 0x058, /*< nick=X >*/
  NIMFX_KEY_Y                = 0x059, /*< nick=Y >*/
  NIMFX_KEY_Z                = 0x05a, /*< nick=Z >*/
  NIMFX_KEY_bracketleft      = 0x05b, /*< nick=bracketleft >*/
  NIMFX_KEY_backslash        = 0x05c, /*< nick=backslash >*/
  NIMFX_KEY_bracketright     = 0x05d, /*< nick=bracketright >*/
  NIMFX_KEY_asciicircum      = 0x05e, /*< nick=asciicircum >*/
  NIMFX_KEY_underscore       = 0x05f, /*< nick=underscore >*/
  NIMFX_KEY_grave            = 0x060, /*< nick=grave >*/
  NIMFX_KEY_a                = 0x061, /*< nick=a >*/
  NIMFX_KEY_b                = 0x062, /*< nick=b >*/
  NIMFX_KEY_c                = 0x063, /*< nick=c >*/
  NIMFX_KEY_d                = 0x064, /*< nick=d >*/
  NIMFX_KEY_e                = 0x065, /*< nick=e >*/
  NIMFX_KEY_f                = 0x066, /*< nick=f >*/
  NIMFX_KEY_g                = 0x067, /*< nick=g >*/
  NIMFX_KEY_h                = 0x068, /*< nick=h >*/
  NIMFX_KEY_i                = 0x069, /*< nick=i >*/
  NIMFX_KEY_j                = 0x06a, /*< nick=j >*/
  NIMFX_KEY_k                = 0x06b, /*< nick=k >*/
  NIMFX_KEY_l                = 0x06c, /*< nick=l >*/
  NIMFX_KEY_m                = 0x06d, /*< nick=m >*/
  NIMFX_KEY_n                = 0x06e, /*< nick=n >*/
  NIMFX_KEY_o                = 0x06f, /*< nick=o >*/
  NIMFX_KEY_p                = 0x070, /*< nick=p >*/
  NIMFX_KEY_q                = 0x071, /*< nick=q >*/
  NIMFX_KEY_r                = 0x072, /*< nick=r >*/
  NIMFX_KEY_s                = 0x073, /*< nick=s >*/
  NIMFX_KEY_t                = 0x074, /*< nick=t >*/
  NIMFX_KEY_u                = 0x075, /*< nick=u >*/
  NIMFX_KEY_v                = 0x076, /*< nick=v >*/
  NIMFX_KEY_w                = 0x077, /*< nick=w >*/
  NIMFX_KEY_x                = 0x078, /*< nick=x >*/
  NIMFX_KEY_y                = 0x079, /*< nick=y >*/
  NIMFX_KEY_z                = 0x07a, /*< nick=z >*/
  NIMFX_KEY_braceleft        = 0x07b, /*< nick=braceleft >*/
  NIMFX_KEY_bar              = 0x07c, /*< nick=bar >*/
  NIMFX_KEY_braceright       = 0x07d, /*< nick=braceright >*/
  NIMFX_KEY_asciitilde       = 0x07e, /*< nick=asciitilde >*/

  NIMFX_KEY_ISO_Level3_Shift = 0xfe03, /*< nick=ISO_Level3_Shift >*/
  NIMFX_KEY_ISO_Left_Tab     = 0xfe20, /*< nick=ISO_Left_Tab >*/

  NIMFX_KEY_BackSpace        = 0xff08, /*< nick=BackSpace >*/
  NIMFX_KEY_Tab              = 0xff09, /*< nick=Tab >*/

  NIMFX_KEY_Return           = 0xff0d, /*< nick=Return >*/

  NIMFX_KEY_Pause            = 0xff13, /*< nick=Pause >*/
  NIMFX_KEY_Scroll_Lock      = 0xff14, /*< nick=Scroll_Lock >*/
  NIMFX_KEY_Sys_Req          = 0xff15, /*< nick=Sys_Req >*/

  NIMFX_KEY_Escape           = 0xff1b, /*< nick=Escape >*/

  NIMFX_KEY_Multi_key        = 0xff20, /*< nick=Multi_key >*/
  NIMFX_KEY_Kanji            = 0xff21, /*< nick=Kanji >*/

  NIMFX_KEY_Kana_Shift       = 0xff2e, /*< nick=Kana_Shift >*/

  NIMFX_KEY_Hangul           = 0xff31, /*< nick=Hangul >*/

  NIMFX_KEY_Hangul_Hanja     = 0xff34, /*< nick=Hangul_Hanja >*/

  NIMFX_KEY_Home             = 0xff50, /*< nick=Home >*/
  NIMFX_KEY_Left             = 0xff51, /*< nick=Left >*/
  NIMFX_KEY_Up               = 0xff52, /*< nick=Up >*/
  NIMFX_KEY_Right            = 0xff53, /*< nick=Right >*/
  NIMFX_KEY_Down             = 0xff54, /*< nick=Down >*/
  NIMFX_KEY_Page_Up          = 0xff55, /*< nick=Page_Up >*/
  NIMFX_KEY_Page_Down        = 0xff56, /*< nick=Page_Down >*/
  NIMFX_KEY_End              = 0xff57, /*< nick=End >*/

  NIMFX_KEY_Print            = 0xff61, /*< nick=Print >*/
  NIMFX_KEY_Execute          = 0xff62, /*< nick=Execut >*/
  NIMFX_KEY_Insert           = 0xff63, /*< nick=Insert >*/

  NIMFX_KEY_Menu             = 0xff67, /*< nick=Menu >*/

  NIMFX_KEY_Break            = 0xff6b, /*< nick=Break >*/

  NIMFX_KEY_KP_Enter         = 0xff8d, /*< nick=KP_Enter >*/

  NIMFX_KEY_KP_Left          = 0xff96, /*< nick=KP_Left >*/
  NIMFX_KEY_KP_Up            = 0xff97, /*< nick=KP_Up >*/
  NIMFX_KEY_KP_Right         = 0xff98, /*< nick=KP_Right >*/
  NIMFX_KEY_KP_Down          = 0xff99, /*< nick=KP_Down >*/
  NIMFX_KEY_KP_Page_Up       = 0xff9a, /*< nick=KP_Page_Up >*/
  NIMFX_KEY_KP_Page_Down     = 0xff9b, /*< nick=KP_Page_Down >*/

  NIMFX_KEY_KP_Delete        = 0xff9f, /*< nick=KP_Delete >*/

  NIMFX_KEY_KP_Multiply      = 0xffaa, /*< nick=KP_Multiply >*/
  NIMFX_KEY_KP_Add           = 0xffab, /*< nick=KP_Add >*/

  NIMFX_KEY_KP_Subtract      = 0xffad, /*< nick=KP_Subtract >*/
  NIMFX_KEY_KP_Decimal       = 0xffae, /*< nick=KP_Decimal >*/
  NIMFX_KEY_KP_Divide        = 0xffaf, /*< nick=KP_Divide >*/
  NIMFX_KEY_KP_0             = 0xffb0, /*< nick=KP_0 >*/
  NIMFX_KEY_KP_1             = 0xffb1, /*< nick=KP_1 >*/
  NIMFX_KEY_KP_2             = 0xffb2, /*< nick=KP_2 >*/
  NIMFX_KEY_KP_3             = 0xffb3, /*< nick=KP_3 >*/
  NIMFX_KEY_KP_4             = 0xffb4, /*< nick=KP_4 >*/
  NIMFX_KEY_KP_5             = 0xffb5, /*< nick=KP_5 >*/
  NIMFX_KEY_KP_6             = 0xffb6, /*< nick=KP_6 >*/
  NIMFX_KEY_KP_7             = 0xffb7, /*< nick=KP_7 >*/
  NIMFX_KEY_KP_8             = 0xffb8, /*< nick=KP_8 >*/
  NIMFX_KEY_KP_9             = 0xffb9, /*< nick=KP_9 >*/

  NIMFX_KEY_F1               = 0xffbe, /*< nick=F1 >*/
  NIMFX_KEY_F2               = 0xffbf, /*< nick=F2 >*/
  NIMFX_KEY_F3               = 0xffc0, /*< nick=F3 >*/
  NIMFX_KEY_F4               = 0xffc1, /*< nick=F4 >*/
  NIMFX_KEY_F5               = 0xffc2, /*< nick=F5 >*/
  NIMFX_KEY_F6               = 0xffc3, /*< nick=F6 >*/
  NIMFX_KEY_F7               = 0xffc4, /*< nick=F7 >*/
  NIMFX_KEY_F8               = 0xffc5, /*< nick=F8 >*/
  NIMFX_KEY_F9               = 0xffc6, /*< nick=F9 >*/
  NIMFX_KEY_F10              = 0xffc7, /*< nick=F10 >*/
  NIMFX_KEY_F11              = 0xffc8, /*< nick=F11 >*/
  NIMFX_KEY_F12              = 0xffc9, /*< nick=F12 >*/

  NIMFX_KEY_Shift_L          = 0xffe1, /*< nick=Shift_L >*/
  NIMFX_KEY_Shift_R          = 0xffe2, /*< nick=Shift_R >*/
  NIMFX_KEY_Control_L        = 0xffe3, /*< nick=Control_L >*/
  NIMFX_KEY_Control_R        = 0xffe4, /*< nick=Control_R >*/
  NIMFX_KEY_Caps_Lock        = 0xffe5, /*< nick=Caps_Lock >*/
  NIMFX_KEY_Shift_Lock       = 0xffe6, /*< nick=Shift_Lock >*/
  NIMFX_KEY_Meta_L           = 0xffe7, /*< nick=Meta_L >*/
  NIMFX_KEY_Meta_R           = 0xffe8, /*< nick=Meta_R >*/
  NIMFX_KEY_Alt_L            = 0xffe9, /*< nick=Alt_L >*/
  NIMFX_KEY_Alt_R            = 0xffea, /*< nick=Alt_R >*/
  NIMFX_KEY_Super_L          = 0xffeb, /*< nick=Super_L >*/
  NIMFX_KEY_Super_R          = 0xffec, /*< nick=Super_R >*/

  NIMFX_KEY_Delete           = 0xffff, /*< nick=Delete >*/

  NIMFX_KEY_VoidSymbol       = 0xffffff, /*< nick=VoidSymbol >*/
  NIMFX_KEY_WakeUp           = 0x1008ff2b, /*< nick=WakeUp >*/
  NIMFX_KEY_WebCam           = 0x1008ff8f, /*< nick=WebCam >*/
  NIMFX_KEY_WLAN             = 0x1008ff95 /*< nick=WLAN >*/
} NimfxKeySym;

G_END_DECLS

#endif /* __NIMFX_KEY_SYMS_H__ */
