/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-mozc-helper.h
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

#ifndef __NIMFX_MOZC_HELPER_H__
#define __NIMFX_MOZC_HELPER_H__

#include <glib.h>
#include "nimfx-mozc-sexp.h"

G_BEGIN_DECLS

#define NIMFX_MOZC_HELPER_ERROR (nimfx_mozc_helper_error_quark ())

/**
 * NimfxMozcHelperError:
 * @NIMFX_MOZC_HELPER_ERROR_NOT_FOUND: the helper program is not installed
 * @NIMFX_MOZC_HELPER_ERROR_FAILED: the helper failed; a restart waits for the
 *   retry delay, so Japanese input stays off until then
 * @NIMFX_MOZC_HELPER_ERROR_LOST: the helper exited; the next call restarts it
 */
typedef enum
{
  NIMFX_MOZC_HELPER_ERROR_NOT_FOUND,
  NIMFX_MOZC_HELPER_ERROR_FAILED,
  NIMFX_MOZC_HELPER_ERROR_LOST
} NimfxMozcHelperError;

/* Owns one mozc_emacs_helper child process and its mozc session. */
typedef struct _NimfxMozcHelper NimfxMozcHelper;

GQuark           nimfx_mozc_helper_error_quark (void);
NimfxMozcHelper *nimfx_mozc_helper_new      (const gchar     *program,
                                             gint             timeout_ms,
                                             gint             retry_delay_ms);
void             nimfx_mozc_helper_free     (NimfxMozcHelper *helper);
NimfxMozcSexp   *nimfx_mozc_helper_send_key (NimfxMozcHelper *helper,
                                             const gchar     *tokens,
                                             GError         **error);

G_END_DECLS

#endif /* __NIMFX_MOZC_HELPER_H__ */
