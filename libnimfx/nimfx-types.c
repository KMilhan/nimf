/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-types.c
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

#include "nimfx-types.h"
#include "nimfx-enum-types-private.h"

/**
 * SECTION:nimfx-types
 * @title: Types
 * @section_id: nimfx-types
 */

/**
 * nimfx_key_new:
 *
 * Creates a new #NimfxKey. All fields are set to 0.
 *
 * Return: a new #NimfxKey, which should be freed with nimfx_key_free().
 */
NimfxKey *
nimfx_key_new ()
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return g_new0 (NimfxKey, 1);
}

/* g_enum_get_value_by_nick() ignores case since GLib 2.87. It returns J for j,
 * and no key press matches such a shortcut. */
static const GEnumValue *
nimfx_key_sym_from_nick (GEnumClass *enum_class, const gchar *nick)
{
  guint i;

  for (i = 0; i < enum_class->n_values; i++)
    if (g_str_equal (enum_class->values[i].value_nick, nick))
      return &enum_class->values[i];

  return NULL;
}

/**
 * nimfx_key_new_from_nicks:
 * @nicks: an array of gchar
 *
 * Return: a new #NimfxKey, which should be freed with nimfx_key_free().
 */
NimfxKey *
nimfx_key_new_from_nicks (const gchar **nicks)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxKey         *key = g_new0 (NimfxKey, 1);
  const GEnumValue *enum_value;  /* Do not free */
  GFlagsValue      *flags_value; /* Do not free */
  GFlagsClass      *flags_class = g_type_class_ref (NIMFX_TYPE_MODIFIER_TYPE);
  GEnumClass       *enum_class  = g_type_class_ref (NIMFX_TYPE_KEY_SYM);

  gint i;
  for (i = 0; nicks[i] != NULL; i++)
  {
    if (g_str_has_prefix (nicks[i], "<"))
    {
      flags_value = g_flags_get_value_by_nick (flags_class, nicks[i]);

      if (flags_value)
        key->state |= flags_value->value;
      else
        g_warning ("NimfxModifierType doesn't have a member with that nickname: %s", nicks[i]);
    }
    else
    {
      enum_value = nimfx_key_sym_from_nick (enum_class, nicks[i]);

      if (enum_value)
        key->keyval = enum_value->value;
      else
        g_warning ("NimfxKeySym doesn't have a member with that nickname: %s", nicks[i]);
    }
  }

  g_type_class_unref (flags_class);
  g_type_class_unref (enum_class);

  return key;
}

/**
 * nimfx_key_newv:
 * @keys: an array of gchar
 *
 * Creates a new array of #NimfxKey.
 *
 * Returns: a new array of #NimfxKey, which should be freed with
 *   nimfx_key_freev().
 */
NimfxKey **
nimfx_key_newv (const gchar **keys)
{
  NimfxKey **nimfx_keys = g_malloc0_n (1, sizeof (NimfxKey *));

  gint i;
  for (i = 0; keys[i] != NULL; i++)
  {
    gchar **nicks = g_strsplit (keys[i], " ", -1);
    NimfxKey *key = nimfx_key_new_from_nicks ((const gchar **) nicks);
    g_strfreev (nicks);

    nimfx_keys = g_realloc_n (nimfx_keys, i + 2, sizeof (NimfxKey *));
    nimfx_keys[i] = key;
    nimfx_keys[i + 1] = NULL;
  }

  return nimfx_keys;
}

/**
 * nimfx_key_freev:
 * @keys: an array of #NimfxKey
 *
 * Frees an array of @keys
 */
void
nimfx_key_freev (NimfxKey **keys)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (keys)
  {
    int i;
    for (i = 0; keys[i] != NULL; i++)
      nimfx_key_free (keys[i]);

    g_free (keys);
  }
}

/**
 * nimfx_key_free:
 * @key: a #NimfxKey
 *
 * Frees a @key
 */
void
nimfx_key_free (NimfxKey *key)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_if_fail (key != NULL);

  g_free (key);
}

/**
 * nimfx_preedit_attr_new:
 * @type: a #NimfxPreeditAttrType
 * @start_index: start index in characters
 * @end_index: end index in characters; The character at this index is not
 *   included.
 *
 * Returns: a new #NimfxPreeditAttr, which should be freed with
 *   nimfx_preedit_attr_free().
 */
NimfxPreeditAttr *
nimfx_preedit_attr_new (NimfxPreeditAttrType type,
                        guint                start_index,
                        guint                end_index)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxPreeditAttr *attr;

  attr = g_new (NimfxPreeditAttr, 1);
  attr->type        = type;
  attr->start_index = start_index;
  attr->end_index   = end_index;

  return attr;
}

/**
 * nimfx_preedit_attrs_copy:
 * @attrs: an array of #NimfxPreeditAttr
 *
 * Returns: a new array of #NimfxPreeditAttr, which should be freed with
 *   nimfx_preedit_attr_freev().
 */
NimfxPreeditAttr **
nimfx_preedit_attrs_copy (NimfxPreeditAttr **attrs)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxPreeditAttr **preedit_attrs;
  gint               i;

  g_return_val_if_fail (attrs, NULL);

  preedit_attrs = g_malloc0_n (1, sizeof (NimfxPreeditAttr *));

  for (i = 0; attrs[i] != NULL; i++)
  {
    preedit_attrs = g_realloc_n (preedit_attrs, 1 + i + 1, sizeof (NimfxPreeditAttr *));
    preedit_attrs[i] = g_memdup2 (attrs[i], sizeof (NimfxPreeditAttr));
    preedit_attrs[i + 1] = NULL;
  }

  return preedit_attrs;
}

/**
 * nimfx_preedit_attr_free:
 * @attr: a #NimfxPreeditAttr
 *
 * Frees a @attr
 */
void
nimfx_preedit_attr_free (NimfxPreeditAttr *attr)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_free (attr);
}

/**
 * nimfx_preedit_attr_freev:
 * @attrs: an array of #NimfxPreeditAttr
 *
 * Frees an array of @attrs
 */
void
nimfx_preedit_attr_freev (NimfxPreeditAttr **attrs)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (attrs)
  {
    int i;
    for (i = 0; attrs[i] != NULL; i++)
      nimfx_preedit_attr_free (attrs[i]);

    g_free (attrs);
  }
}

/**
 * nimfx_method_info_new:
 *
 * Returns: a new #NimfxMethodInfo, which should be freed with
 *   nimfx_method_info_free().
 */
NimfxMethodInfo *
nimfx_method_info_new ()
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return g_new0 (NimfxMethodInfo, 1);
}

/**
 * nimfx_method_info_free:
 * @info: a #NimfxMethodInfo
 *
 * Frees an @info.
 */
void
nimfx_method_info_free (NimfxMethodInfo *info)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (info)
  {
    g_free (info->method_id);
    g_free (info->label);
    g_free (info->group);
    g_free (info);
  }
}

/**
 * nimfx_method_info_freev:
 * @infos: an array of #NimfxMethodInfo
 *
 * Frees an array of @infos.
 */
void
nimfx_method_info_freev (NimfxMethodInfo **infos)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (infos)
  {
    int i;
    for (i = 0; infos[i]; i++)
      nimfx_method_info_free (infos[i]);

    g_free (infos);
  }
}
