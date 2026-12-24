/* Optional benchmark instrumentation, not part of the installed API. */
#ifndef NIMFX_PROFILE_PRIVATE_H
#define NIMFX_PROFILE_PRIVATE_H

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#ifdef NIMFX_ENABLE_PROFILING
#include <glib.h>

typedef enum
{
  NIMFX_PROFILE_CLIENT_FILTER,
  NIMFX_PROFILE_CLIENT_LOCK,
  NIMFX_PROFILE_CLIENT_REQUEST,
  NIMFX_PROFILE_CLIENT_DISPATCH,
  NIMFX_PROFILE_SERVER_FILTER,
  NIMFX_PROFILE_ENGINE_FILTER,
  NIMFX_PROFILE_SERVER_EMIT,
  NIMFX_PROFILE_SEND,
  NIMFX_PROFILE_RECEIVE,
  NIMFX_PROFILE_WAIT,
  NIMFX_PROFILE_HANGUL_PROCESS,
  NIMFX_PROFILE_MOZC_KEY,
  NIMFX_PROFILE_MOZC_START,
  NIMFX_PROFILE_MOZC_REQUEST,
  NIMFX_PROFILE_MOZC_READ,
  NIMFX_PROFILE_MOZC_PARSE,
  NIMFX_PROFILE_CLIENT_STATE,
  NIMFX_PROFILE_CLIENT_SIGNAL,
  NIMFX_PROFILE_GTK_PREEDIT,
  NIMFX_PROFILE_GTK_CURSOR,
  NIMFX_PROFILE_N_POINTS
} NimfxProfilePoint;

typedef struct
{
  gpointer state;
  guint index;
} NimfxProfileScope;

void nimfx_profile_begin (NimfxProfileScope *scope, NimfxProfilePoint point, gint detail);
void nimfx_profile_end   (NimfxProfileScope *scope);
void nimfx_profile_flush (void);

G_DEFINE_AUTO_CLEANUP_CLEAR_FUNC (NimfxProfileScope, nimfx_profile_end)

#define NIMFX_PROFILE_SCOPE_(point, detail, line) \
  g_auto(NimfxProfileScope) G_PASTE (nimfx_profile_scope_, line) = { 0 }; \
  nimfx_profile_begin (&G_PASTE (nimfx_profile_scope_, line), point, detail)
#define NIMFX_PROFILE_SCOPE(point, detail) NIMFX_PROFILE_SCOPE_ (point, detail, __LINE__)
#else
#define NIMFX_PROFILE_SCOPE(point, detail) ((void) 0)
#endif

#endif
