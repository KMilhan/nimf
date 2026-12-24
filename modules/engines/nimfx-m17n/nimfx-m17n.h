/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-m17n.h
 * This file is part of Nimfx.
 *
 * Copyright (C) 2019 Hodong Kim <cogniti@gmail.com>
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

#ifndef __NIMFX_M17N_H__
#define __NIMFX_M17N_H__

#include <glib-object.h>
#include "nimfx-engine.h"
#include <gio/gio.h>
#include <m17n.h>

G_BEGIN_DECLS

#define NIMFX_TYPE_M17N              (nimfx_m17n_get_type ())
#define NIMFX_M17N(object)           (G_TYPE_CHECK_INSTANCE_CAST ((object), NIMFX_TYPE_M17N, NimfxM17n))
#define NIMFX_M17N_CLASS(class)      (G_TYPE_CHECK_CLASS_CAST ((class), NIMFX_TYPE_M17N, NimfxM17nClass))
#define NIMFX_IS_M17N(object)        (G_TYPE_CHECK_INSTANCE_TYPE ((object), NIMFX_TYPE_M17N))
#define NIMFX_IS_M17N_CLASS(class)   (G_TYPE_CHECK_CLASS_TYPE ((class), NIMFX_TYPE_M17N))
#define NIMFX_M17N_GET_CLASS(object) (G_TYPE_INSTANCE_GET_CLASS ((object), NIMFX_TYPE_M17N, NimfxM17nClass))

#define M17N_CHECK_VERSION(major,minor,micro) \
    (M17NLIB_MAJOR_VERSION > (major) || \
     (M17NLIB_MAJOR_VERSION == (major) && M17NLIB_MINOR_VERSION > (minor)) || \
     (M17NLIB_MAJOR_VERSION == (major) && M17NLIB_MINOR_VERSION == (minor) && \
      M17NLIB_PATCH_LEVEL >= (micro)))

typedef struct _NimfxM17n      NimfxM17n;
typedef struct _NimfxM17nClass NimfxM17nClass;

struct _NimfxM17n
{
  NimfxEngine parent_instance;

  NimfxCandidatable  *candidatable;
  gchar              *id;
  GSettings          *settings;
  gchar              *method;
  MInputMethod       *im;
  MInputContext      *ic;
  MConverter         *converter;
  gchar              *preedit;
  NimfxPreeditState   preedit_state;
  NimfxPreeditAttr  **preedit_attrs;
  gint                current_page;
  gint                n_pages;
};

struct _NimfxM17nClass
{
  /*< private >*/
  NimfxEngineClass parent_class;
};

GType            nimfx_m17n_get_type         (void) G_GNUC_CONST;
void             nimfx_m17n_open_im          (NimfxM17n     *m17n);
void             on_changed_method           (GSettings     *settings,
                                              gchar         *key,
                                              NimfxM17n     *m17n);

G_END_DECLS

#endif /* __NIMFX_M17N_H__ */
