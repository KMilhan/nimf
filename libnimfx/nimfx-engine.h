/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-engine.h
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

#ifndef __NIMFX_ENGINE_H__
#define __NIMFX_ENGINE_H__

#include <glib-object.h>
#include "nimfx-events.h"
#include "nimfx-service-ic.h"
#include "nimfx-candidatable.h"

G_BEGIN_DECLS

#define NIMFX_TYPE_ENGINE            (nimfx_engine_get_type ())
#define NIMFX_ENGINE(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), NIMFX_TYPE_ENGINE, NimfxEngine))
#define NIMFX_ENGINE_CLASS(class)    (G_TYPE_CHECK_CLASS_CAST ((class), NIMFX_TYPE_ENGINE, NimfxEngineClass))
#define NIMFX_IS_ENGINE(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), NIMFX_TYPE_ENGINE))
#define NIMFX_ENGINE_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), NIMFX_TYPE_ENGINE, NimfxEngineClass))

#ifndef __GTK_DOC_IGNORE__
typedef struct _NimfxServiceIC    NimfxServiceIC;
typedef struct _NimfxCandidatable NimfxCandidatable;
#endif
typedef struct _NimfxEngine        NimfxEngine;
typedef struct _NimfxEngineClass   NimfxEngineClass;
typedef struct _NimfxEnginePrivate NimfxEnginePrivate;

struct _NimfxEngine
{
  GObject parent_instance;
  NimfxEnginePrivate *priv;
};

/**
 * NimfxEngineClass:
 * @filter_event: If the language engine consumes the event, returns %TRUE.
 * @reset: Resets the language engine.
 * @focus_in: Called via nimfx_im_focus_in() when the caller has gained focus.
 * @focus_out: Called via nimfx_im_focus_out() when the caller has lost focus.
 * @set_method: Sets the method in the language engine.
 * @candidate_page_up: handler when candidate page up
 * @candidate_page_down: handler when candidate page down
 * @candidate_clicked: handler when candidate clicked
 * @candidate_scrolled: handler when candidate scrolled
 * @get_id: Gets the language engine id.
 * @get_icon_name: Gets the language engine name.
 */
struct _NimfxEngineClass
{
  /*< private >*/
  GObjectClass parent_class;

  /*< public >*/
  /* Virtual functions */
  gboolean (* filter_event)       (NimfxEngine          *engine,
                                   NimfxServiceIC       *ic,
                                   NimfxEvent           *event);
  void     (* reset)              (NimfxEngine          *engine,
                                   NimfxServiceIC       *ic);
  void     (* focus_in)           (NimfxEngine          *engine,
                                   NimfxServiceIC       *ic);
  void     (* focus_out)          (NimfxEngine          *engine,
                                   NimfxServiceIC       *ic);
  void     (* set_method)         (NimfxEngine          *engine,
                                   const gchar          *method_id);
  /* candidate */
  gboolean (* candidate_page_up)   (NimfxEngine         *engine,
                                    NimfxServiceIC      *ic);
  gboolean (* candidate_page_down) (NimfxEngine         *engine,
                                    NimfxServiceIC      *ic);
  void     (* candidate_clicked)   (NimfxEngine         *engine,
                                    NimfxServiceIC      *ic,
                                    gchar               *text,
                                    gint                 index);
  void     (* candidate_scrolled)  (NimfxEngine         *engine,
                                    NimfxServiceIC      *ic,
                                    gdouble              value);
  /* info */
  const gchar * (* get_id)        (NimfxEngine          *engine);
  const gchar * (* get_icon_name) (NimfxEngine          *engine);
};

GType    nimfx_engine_get_type                  (void) G_GNUC_CONST;
gboolean nimfx_engine_filter_event              (NimfxEngine          *engine,
                                                 NimfxServiceIC       *ic,
                                                 NimfxEvent           *event);
void     nimfx_engine_reset                     (NimfxEngine          *engine,
                                                 NimfxServiceIC       *ic);
void     nimfx_engine_focus_in                  (NimfxEngine          *engine,
                                                 NimfxServiceIC       *ic);
void     nimfx_engine_focus_out                 (NimfxEngine          *engine,
                                                 NimfxServiceIC       *ic);
void     nimfx_engine_set_surrounding           (NimfxEngine          *engine,
                                                 const char           *text,
                                                 gint                  len,
                                                 gint                  cursor_index);
gboolean nimfx_engine_get_surrounding           (NimfxEngine          *engine,
                                                 NimfxServiceIC       *ic,
                                                 gchar               **text,
                                                 gint                 *cursor_index);
void     nimfx_engine_status_changed            (NimfxEngine          *engine);
void     nimfx_engine_set_method                (NimfxEngine          *engine,
                                                 const gchar          *method_id);
/* signals */
void     nimfx_engine_emit_preedit_start        (NimfxEngine       *engine,
                                                 NimfxServiceIC    *ic);
void     nimfx_engine_emit_preedit_changed      (NimfxEngine       *engine,
                                                 NimfxServiceIC    *ic,
                                                 const gchar       *preedit_string,
                                                 NimfxPreeditAttr **attrs,
                                                 gint               cursor_pos);
void     nimfx_engine_emit_preedit_end          (NimfxEngine       *engine,
                                                 NimfxServiceIC    *ic);
void     nimfx_engine_emit_commit               (NimfxEngine       *engine,
                                                 NimfxServiceIC    *ic,
                                                 gchar const       *text);
gboolean nimfx_engine_emit_retrieve_surrounding (NimfxEngine       *engine,
                                                 NimfxServiceIC    *ic);
gboolean nimfx_engine_emit_delete_surrounding   (NimfxEngine       *engine,
                                                 NimfxServiceIC    *ic,
                                                 gint               offset,
                                                 gint               n_chars);
void     nimfx_engine_emit_beep                 (NimfxEngine       *engine,
                                                 NimfxServiceIC    *ic);
/* info */
const gchar      *nimfx_engine_get_id           (NimfxEngine *engine);
const gchar      *nimfx_engine_get_icon_name    (NimfxEngine *engine);
/* candidate */
NimfxCandidatable *nimfx_engine_get_candidatable (NimfxEngine *engine);

G_END_DECLS

#endif /* __NIMFX_ENGINE_H__ */
