/* SPDX-License-Identifier: LGPL-3.0-or-later */
#ifndef NIMFX_MOZC_PROTOCOL_H
#define NIMFX_MOZC_PROTOCOL_H

#include "nimfx-mozc-sexp.h"

static inline const NimfxMozcSexp *
nimfx_mozc_get_candidate_window (const NimfxMozcSexp *output)
{
  const NimfxMozcSexp *window = nimfx_mozc_sexp_lookup (output, "candidate-window");

  /* Older helpers expose the same window as "candidates". */
  return window ? window : nimfx_mozc_sexp_lookup (output, "candidates");
}

#endif
