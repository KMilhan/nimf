/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-m17n-t.c
 * This file is part of Nimfx.
 *
 * Copyright (C) 2019,2020 Hodong Kim <cogniti@gmail.com>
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

#include "nimfx-m17n.h"

#define NIMFX_TYPE_M17N_T              (nimfx_m17n_t_get_type ())
#define NIMFX_M17N_T(object)           (G_TYPE_CHECK_INSTANCE_CAST ((object), NIMFX_TYPE_M17N_T, NimfxM17nT))
#define NIMFX_M17N_T_CLASS(class)      (G_TYPE_CHECK_CLASS_CAST ((class), NIMFX_TYPE_M17N_T, NimfxM17nTClass))
#define NIMFX_IS_M17N_T(object)        (G_TYPE_CHECK_INSTANCE_TYPE ((object), NIMFX_TYPE_M17N_T))
#define NIMFX_IS_M17N_T_CLASS(class)   (G_TYPE_CHECK_CLASS_TYPE ((class), NIMFX_TYPE_M17N_T))
#define NIMFX_M17N_T_GET_CLASS(object) (G_TYPE_INSTANCE_GET_CLASS ((object), NIMFX_TYPE_M17N_T, NimfxM17nTClass))

typedef struct _NimfxM17nT      NimfxM17nT;
typedef struct _NimfxM17nTClass NimfxM17nTClass;

struct _NimfxM17nT
{
  NimfxM17n parent_instance;
};

struct _NimfxM17nTClass
{
  /*< private >*/
  NimfxM17nClass parent_class;
};

G_DEFINE_DYNAMIC_TYPE (NimfxM17nT, nimfx_m17n_t, NIMFX_TYPE_M17N);

static void
nimfx_m17n_t_init (NimfxM17nT *t)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxM17n *m17n = NIMFX_M17N (t);

  m17n->id       = g_strdup ("nimfx-m17n-t");
  m17n->settings = g_settings_new ("org.nimfx.engines.nimfx-m17n-t");
  m17n->method   = g_settings_get_string (m17n->settings, "get-method-infos");
  m17n->preedit_attrs = g_malloc_n (2, sizeof (NimfxPreeditAttr *));

  nimfx_m17n_open_im (m17n);

  g_signal_connect_data (m17n->settings, "changed::get-method-infos",
                  G_CALLBACK (on_changed_method), m17n, NULL, G_CONNECT_AFTER);
}

static void
nimfx_m17n_t_class_init (NimfxM17nTClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

static void
nimfx_m17n_t_class_finalize (NimfxM17nTClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

NimfxMethodInfo **
nimfx_m17n_t_get_method_infos ()
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxMethodInfo *info;
  GPtrArray       *array;
  gchar           *methods[] = {"math-latex", "rfc1345", "latn-post", "unicode",
                                "latn-pre", "latn1-pre", "syrc-phonetic",
                                "lsymbol", "ssymbol", NULL};
  gint             i;

  array = g_ptr_array_new ();

  for (i = 0; methods[i]; i++)
  {
    info = nimfx_method_info_new ();
    info->method_id = g_strdup_printf ("t:%s", methods[i]);
    info->label     = g_strdup (methods[i]);
    g_ptr_array_add (array, info);
  }

  g_ptr_array_add (array, NULL);

  return (NimfxMethodInfo **) g_ptr_array_free (array, FALSE);
}

void module_register_type (GTypeModule *type_module)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimfx_m17n_t_register_type (type_module);
}

GType module_get_type ()
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return nimfx_m17n_t_get_type ();
}
