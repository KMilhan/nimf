/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-service-ic.h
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

#ifndef __NIMFX_SERVICE_IC_H__
#define __NIMFX_SERVICE_IC_H__

#include <glib.h>
#include "nimfx-types.h"
#include "nimfx-events.h"
#include "nimfx-engine.h"

G_BEGIN_DECLS

#define NIMFX_TYPE_SERVICE_IC             (nimfx_service_ic_get_type ())
#define NIMFX_SERVICE_IC(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), NIMFX_TYPE_SERVICE_IC, NimfxServiceIC))
#define NIMFX_SERVICE_IC_CLASS(class)     (G_TYPE_CHECK_CLASS_CAST ((class), NIMFX_TYPE_SERVICE_IC, NimfxServiceICClass))
#define NIMFX_IS_SERVICE_IC(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), NIMFX_TYPE_SERVICE_IC))
#define NIMFX_SERVICE_IC_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), NIMFX_TYPE_SERVICE_IC, NimfxServiceICClass))

#ifndef __GTK_DOC_IGNORE__
typedef struct _NimfxEngine NimfxEngine;
#endif
typedef struct _NimfxServiceIC        NimfxServiceIC;
typedef struct _NimfxServiceICClass   NimfxServiceICClass;
typedef struct _NimfxServiceICPrivate NimfxServiceICPrivate;

struct _NimfxServiceICClass
{
  /*< private >*/
  GObjectClass parent_class;

  /*< public >*/
  /* Virtual functions */
  const gchar * (* get_service_id) (NimfxServiceIC *ic);

  void     (* emit_commit)               (NimfxServiceIC    *ic,
                                          const gchar       *text);
  void     (* emit_preedit_start)        (NimfxServiceIC    *ic);
  void     (* emit_preedit_changed)      (NimfxServiceIC    *ic,
                                          const gchar       *preedit_string,
                                          NimfxPreeditAttr **attrs,
                                          gint               cursor_pos);
  void     (* emit_preedit_end)          (NimfxServiceIC    *ic);
  gboolean (* emit_retrieve_surrounding) (NimfxServiceIC    *ic);
  gboolean (* emit_delete_surrounding)   (NimfxServiceIC    *ic,
                                          gint               offset,
                                          gint               n_chars);
  void     (* emit_beep)                 (NimfxServiceIC    *ic);
};

struct _NimfxServiceIC
{
  GObject parent_instance;
  NimfxServiceICPrivate *priv;
};

GType        nimfx_service_ic_get_type           (void) G_GNUC_CONST;
void         nimfx_service_ic_focus_in           (NimfxServiceIC *ic);
void         nimfx_service_ic_focus_out          (NimfxServiceIC *ic);
gboolean     nimfx_service_ic_filter_event       (NimfxServiceIC *ic,
                                                  NimfxEvent     *event);
void         nimfx_service_ic_set_surrounding     (NimfxServiceIC  *ic,
                                                   const char      *text,
                                                   gint             len,
                                                   gint             cursor_index);
void         nimfx_service_ic_set_use_preedit     (NimfxServiceIC  *ic,
                                                   gboolean         use_preedit);
gboolean     nimfx_service_ic_get_use_preedit     (NimfxServiceIC  *ic);
void         nimfx_service_ic_set_password_mode   (NimfxServiceIC  *ic,
                                                   gboolean         password_mode);
void         nimfx_service_ic_set_cursor_location (NimfxServiceIC  *ic,
                                                   const NimfxRectangle *area);
const NimfxRectangle *
             nimfx_service_ic_get_cursor_location (NimfxServiceIC  *ic);
void         nimfx_service_ic_reset               (NimfxServiceIC  *ic);
void         nimfx_service_ic_change_engine_by_id (NimfxServiceIC  *ic,
                                                   const gchar     *engine_id);
void         nimfx_service_ic_change_engine       (NimfxServiceIC  *ic,
                                                   const gchar     *engine_id,
                                                   const gchar     *method_id);
void         nimfx_service_ic_engine_changed      (NimfxServiceIC  *ic,
                                                   const gchar     *engine_id,
                                                   const gchar     *name);
NimfxEngine *nimfx_service_ic_get_engine          (NimfxServiceIC  *ic);
const gchar *nimfx_service_ic_get_service_id      (NimfxServiceIC  *ic);
/* signals */
void     nimfx_service_ic_emit_preedit_start        (NimfxServiceIC    *ic);
void     nimfx_service_ic_emit_preedit_changed      (NimfxServiceIC    *ic,
                                                     const gchar       *preedit_string,
                                                     NimfxPreeditAttr **attrs,
                                                     gint               cursor_pos);
void     nimfx_service_ic_emit_preedit_end          (NimfxServiceIC    *ic);
void     nimfx_service_ic_emit_commit               (NimfxServiceIC    *ic,
                                                     const gchar       *text);
gboolean nimfx_service_ic_emit_retrieve_surrounding (NimfxServiceIC    *ic);
gboolean nimfx_service_ic_emit_delete_surrounding   (NimfxServiceIC    *ic,
                                                     gint               offset,
                                                     gint               n_chars);
void     nimfx_service_ic_emit_beep                 (NimfxServiceIC    *ic);

G_END_DECLS

#endif /* __NIMFX_SERVICE_IC_H__ */
