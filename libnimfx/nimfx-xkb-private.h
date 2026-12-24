/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-xkb-private.h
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

#ifndef __NIMFX_XKB_PRIVATE_H__
#define __NIMFX_XKB_PRIVATE_H__

#include <glib.h>

#ifdef HAVE_X11_XKB
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/XKBlib.h>
#include <X11/extensions/XKBrules.h>
#endif

G_BEGIN_DECLS

static inline gchar *
nimfx_xkb_join_options (const gchar *const *options)
{
  GString *joined = g_string_new ("");

  if (options != NULL)
  {
    for (gsize i = 0; options[i] != NULL; i++)
    {
      if (options[i][0] == '\0')
        continue;

      if (joined->len > 0)
        g_string_append_c (joined, ',');

      g_string_append (joined, options[i]);
    }
  }

  return g_string_free (joined, FALSE);
}

#ifdef HAVE_X11_XKB
static inline gboolean
nimfx_xkb_activate_options_x11 (const gchar *const *options)
{
  Display             *dpy;
  char                *rules_name = NULL;
  XkbRF_VarDefsRec     var_defs;
  XkbRF_RulesPtr       rules = NULL;
  XkbComponentNamesRec names;
  XkbDescPtr           xkb = NULL;
  gchar               *joined = NULL;
  gchar               *rules_path = NULL;
  const gchar         *xkb_root;
  const char          *effective_rules;
  char                *new_options = NULL;
  gboolean             ok = FALSE;

  dpy = XOpenDisplay (NULL);
  if (dpy == NULL)
    return FALSE;

  memset (&var_defs, 0, sizeof (var_defs));
  memset (&names, 0, sizeof (names));

  if (!XkbRF_GetNamesProp (dpy, &rules_name, &var_defs))
    goto out;

  effective_rules = (rules_name != NULL && rules_name[0] != '\0') ? rules_name : "evdev";

  joined = nimfx_xkb_join_options (options);
  /* XkbRF_GetNamesProp() allocates var_defs fields with libc malloc(). */
  new_options = strdup (joined);
  g_free (joined);
  if (new_options == NULL)
    goto out;

  free (var_defs.options);
  var_defs.options = new_options;

  if (effective_rules[0] == '/')
  {
    rules_path = g_strdup (effective_rules);
  }
  else
  {
    xkb_root = g_getenv ("XKB_CONFIG_ROOT");
    if (xkb_root == NULL || xkb_root[0] == '\0')
      xkb_root = "/usr/share/X11/xkb";
    rules_path = g_build_filename (xkb_root, "rules", effective_rules, NULL);
  }

  rules = XkbRF_Load (rules_path, NULL, False, True);
  if (rules == NULL)
    goto out;

  if (!XkbRF_GetComponents (rules, &var_defs, &names))
    goto out;

  xkb = XkbGetKeyboardByName (dpy,
                              XkbUseCoreKbd,
                              &names,
                              XkbGBN_AllComponentsMask,
                              XkbGBN_AllComponentsMask & (~XkbGBN_GeometryMask),
                              True);
  if (xkb != NULL)
  {
    ok = XkbRF_SetNamesProp (dpy, (char *) effective_rules, &var_defs) != False;
    XkbFreeKeyboard (xkb, XkbAllComponentsMask, True);
  }

out:
  free (names.keymap);
  free (names.keycodes);
  free (names.types);
  free (names.compat);
  free (names.symbols);
  free (names.geometry);
  if (rules != NULL)
    XkbRF_Free (rules, True);
  free (var_defs.model);
  free (var_defs.layout);
  free (var_defs.variant);
  free (var_defs.options);
  free (rules_name);
  g_free (rules_path);
  XCloseDisplay (dpy);
  return ok;
}
#else
static inline gboolean
nimfx_xkb_activate_options_x11 (G_GNUC_UNUSED const gchar *const *options)
{
  return FALSE;
}
#endif

G_END_DECLS

#endif /* __NIMFX_XKB_PRIVATE_H__ */
