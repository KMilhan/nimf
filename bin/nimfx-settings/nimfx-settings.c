/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-settings.c
 * This file is part of Nimfx.
 *
 * Copyright (C) 2016-2019 Hodong Kim <cogniti@gmail.com>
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

#include <gtk/gtk.h>
#include <glib/gi18n.h>
#include <xkbcommon/xkbregistry.h>
#include "config.h"
#include "nimfx.h"
#include "nimfx-enum-types-private.h"
#include "nimfx-utils-private.h"
#include "nimfx-xkb-private.h"
#include "nimfx-settings-helpers.h"
#include <glib.h>
#include <glib/gstdio.h>
#include <fcntl.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

#define EXPORT_ENVIRONMENT "export $(/usr/lib/systemd/user-environment-generators/30-systemd-environment-d-generator)"
#define INPUT_CONF         "50-input.conf"
/* Minimum width to prevent sidebar from collapsing on some GTK themes */
#define SIDEBAR_MIN_WIDTH  180

#define NIMFX_TYPE_SETTINGS             (nimfx_settings_get_type ())
#define NIMFX_SETTINGS(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), NIMFX_TYPE_SETTINGS, NimfxSettings))
#define NIMFX_SETTINGS_CLASS(klass)     (G_TYPE_CHECK_CLASS_CAST ((klass), NIMFX_TYPE_SETTINGS, NimfxSettingsClass))
#define NIMFX_IS_SETTINGS(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), NIMFX_TYPE_SETTINGS))
#define NIMFX_IS_SETTINGS_CLASS(klass)  (G_TYPE_CHECK_CLASS_TYPE ((klass), NIMFX_TYPE_SETTINGS))
#define NIMFX_SETTINGS_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), NIMFX_TYPE_SETTINGS, NimfxSettingsClass))

static inline void
nimfx_box_append_expand (GtkBox    *box,
                         GtkWidget *child,
                         gboolean   expand)
{
  if (expand)
  {
    if (gtk_orientable_get_orientation (GTK_ORIENTABLE (box)) == GTK_ORIENTATION_HORIZONTAL)
      gtk_widget_set_hexpand (child, TRUE);
    else
      gtk_widget_set_vexpand (child, TRUE);
  }
  gtk_box_append (box, child);
}

static void
nimfx_settings_launch_help (GtkWindow *window)
{
  const gchar *url = "https://github.com/KMilhan/nimfx#setup";

#if GTK_CHECK_VERSION (4, 10, 0)
  GtkUriLauncher *launcher = gtk_uri_launcher_new (url);
  gtk_uri_launcher_launch (launcher, window, NULL, NULL, NULL);
  g_object_unref (launcher);
#else
  gtk_show_uri (window, url, GDK_CURRENT_TIME);
#endif
}

typedef struct _NimfxXkb
{
  GtkWidget  *options_box;
  GtkWidget  *scrolled;
  GtkWidget  *vbox;
  gchar     **options;
  gint        options_len;
  GSList     *toggle_buttons;
  GtkWidget  *radio_group;
  GSList     *expanders;
} NimfxXkb;

typedef struct _NimfxSettings      NimfxSettings;
typedef struct _NimfxSettingsClass NimfxSettingsClass;

struct _NimfxSettings
{
  GObject parent_instance;

  GApplication *app;
  gboolean      show_about_on_activate;
};

struct _NimfxSettingsClass
{
  GObjectClass parent_class;
};

GType nimfx_settings_get_type (void) G_GNUC_CONST;

typedef struct _NimfxSettingsPage
{
  GSettings *gsettings;
  GtkWidget *box;
  GPtrArray *page_keys;
} NimfxSettingsPage;

typedef struct _NimfxSettingsPageKey
{
  GSettings *gsettings;
  gchar     *key;
  GtkWidget *label;
  GtkWidget *listbox;
} NimfxSettingsPageKey;

static GtkWidget *nimfx_settings_window = NULL;
static GtkWidget *nimfx_about_window = NULL;

G_DEFINE_TYPE (NimfxSettings, nimfx_settings, G_TYPE_OBJECT);

static gboolean on_active_engine_state_set (GtkSwitch            *widget,
                                            gboolean              state,
                                            NimfxSettingsPageKey *page_key);
static void     on_notify_active           (GtkSwitch            *widget,
                                            GParamSpec           *pspec,
                                            NimfxSettingsPageKey *page_key);
static void     on_dropdown_selected       (GtkDropDown          *dropdown,
                                            GParamSpec           *pspec,
                                            NimfxSettingsPageKey *page_key);

static gboolean
nimfx_dropdown_select_id (GtkDropDown *dropdown, const gchar *id)
{
  GPtrArray *ids = g_object_get_data (G_OBJECT (dropdown), "item-ids");

  if (ids == NULL || id == NULL)
    return FALSE;

  for (guint i = 0; i < ids->len; i++)
  {
    const gchar *candidate = g_ptr_array_index (ids, i);
    if (g_strcmp0 (candidate, id) == 0)
    {
      if (gtk_drop_down_get_selected (dropdown) != i)
      {
        g_signal_handlers_block_matched (dropdown, G_SIGNAL_MATCH_FUNC,
                                         0, 0, NULL,
                                         G_CALLBACK (on_dropdown_selected), NULL);
        gtk_drop_down_set_selected (dropdown, i);
        g_signal_handlers_unblock_matched (dropdown, G_SIGNAL_MATCH_FUNC,
                                           0, 0, NULL,
                                           G_CALLBACK (on_dropdown_selected), NULL);
      }
      return TRUE;
    }
  }

  return FALSE;
}

static void
nimfx_listbox_replace_strv (GtkListBox *listbox, gchar **vals)
{
  GtkWidget *child;

  while ((child = gtk_widget_get_first_child (GTK_WIDGET (listbox))) != NULL)
    gtk_list_box_remove (listbox, child);

  for (gint i = 0; vals != NULL && vals[i] != NULL; i++)
  {
    GtkWidget *row = gtk_list_box_row_new ();
    GtkWidget *label = gtk_label_new (vals[i]);
    gtk_widget_set_halign (label, GTK_ALIGN_START);
    gtk_widget_set_margin_start (label, 6);
    gtk_widget_set_margin_end (label, 6);
    gtk_widget_set_margin_top (label, 4);
    gtk_widget_set_margin_bottom (label, 4);
    g_object_set_data_full (G_OBJECT (row), "hotkey-value",
                            g_strdup (vals[i]), g_free);
    gtk_list_box_row_set_child (GTK_LIST_BOX_ROW (row), label);
    gtk_list_box_append (listbox, row);
  }
}

static void
on_gsettings_changed (GSettings *settings,
                      gchar     *key,
                      GtkWidget *widget)
{
  if (GTK_IS_SWITCH (widget))
  {
    gboolean active1 = g_settings_get_boolean (settings, key);
    gboolean active2 = gtk_switch_get_active (GTK_SWITCH (widget));

    if (active1 != active2)
    {
      g_signal_handlers_block_matched (widget, G_SIGNAL_MATCH_FUNC,
                                       0, 0, NULL,
                                       G_CALLBACK (on_notify_active), NULL);
      g_signal_handlers_block_matched (widget, G_SIGNAL_MATCH_FUNC,
                                       0, 0, NULL,
                                       G_CALLBACK (on_active_engine_state_set), NULL);
      gtk_switch_set_active (GTK_SWITCH (widget), active1);
      g_signal_handlers_unblock_matched (widget, G_SIGNAL_MATCH_FUNC,
                                         0, 0, NULL,
                                         G_CALLBACK (on_active_engine_state_set), NULL);
      g_signal_handlers_unblock_matched (widget, G_SIGNAL_MATCH_FUNC,
                                         0, 0, NULL,
                                         G_CALLBACK (on_notify_active), NULL);
    }
  }
  else if (GTK_IS_DROP_DOWN (widget))
  {
    gchar    *id = g_settings_get_string (settings, key);
    gboolean  found = nimfx_dropdown_select_id (GTK_DROP_DOWN (widget), id);

    if (!found && g_strcmp0 (key, "default-engine") == 0)
      g_settings_set_string (settings, key, "nimfx-system-keyboard");

    g_free (id);
  }
  else if (GTK_IS_LIST_BOX (widget))
  {
    gchar **vals = g_settings_get_strv (settings, key);
    nimfx_listbox_replace_strv (GTK_LIST_BOX (widget), vals);
    g_strfreev (vals);
  }
}

static gint
on_comparison (const char *a,
               const char *b)
{
  if (g_str_has_prefix (a, NIMFX_SETTINGS_ENGINE_SCHEMA_PREFIX) &&
      g_str_has_prefix (b, NIMFX_SETTINGS_ENGINE_SCHEMA_PREFIX))
  {
    GSettingsSchemaSource *source;
    GSettingsSchemaKey    *key_a,     *key_b;
    GSettingsSchema       *schema_a,  *schema_b;
    GVariant              *variant_a, *variant_b;
    gchar                 *value_a,   *value_b;
    gint                   retval;

    source = g_settings_schema_source_get_default ();
    schema_a = nimfx_settings_lookup_schema_with_fallback (source, a);

    if (schema_a == NULL)
    {
      g_warning (G_STRLOC ": %s: %s is not found.", G_STRFUNC, a);
      return g_strcmp0 (a, b);
    }

    schema_b = nimfx_settings_lookup_schema_with_fallback (source, b);

    if (schema_b == NULL)
    {
      g_warning (G_STRLOC ": %s: %s is not found.", G_STRFUNC, b);
      g_settings_schema_unref (schema_a);
      return g_strcmp0 (a, b);
    }

    key_a = g_settings_schema_get_key (schema_a, "hidden-schema-name");
    key_b = g_settings_schema_get_key (schema_b, "hidden-schema-name");
    variant_a = g_settings_schema_key_get_default_value (key_a);
    variant_b = g_settings_schema_key_get_default_value (key_b);
    value_a = g_strdup (g_variant_get_string (variant_a, NULL));
    value_b = g_strdup (g_variant_get_string (variant_b, NULL));

    retval = g_utf8_collate (value_a, value_b);

    g_free (value_a);
    g_free (value_b);
    g_variant_unref (variant_a);
    g_variant_unref (variant_b);
    g_settings_schema_key_unref (key_a);
    g_settings_schema_key_unref (key_b);
    g_settings_schema_unref (schema_a);
    g_settings_schema_unref (schema_b);

    return retval;
  }

  return g_strcmp0 (a, b);
}

static void
on_dropdown_selected (GtkDropDown         *dropdown,
                      G_GNUC_UNUSED GParamSpec *pspec,
                      NimfxSettingsPageKey *page_key)
{
  GPtrArray   *ids = g_object_get_data (G_OBJECT (dropdown), "item-ids");
  guint        pos = gtk_drop_down_get_selected (dropdown);
  const gchar *id1;
  gchar       *id2;

  if (ids == NULL || pos >= ids->len)
    return;

  id1 = g_ptr_array_index (ids, pos);
  id2 = g_settings_get_string (page_key->gsettings, page_key->key);

  if (id1 != NULL && g_strcmp0 (id1, id2) != 0)
    g_settings_set_string (page_key->gsettings, page_key->key, id1);

  g_free (id2);
}

static gboolean
on_active_engine_state_set (GtkSwitch            *widget,
                            gboolean              state,
                            NimfxSettingsPageKey *page_key)
{
  GSettingsSchema *schema = NULL;
  const gchar     *schema_id = NULL;
  const gchar     *engine_id;

  g_object_get (page_key->gsettings, "settings-schema", &schema, NULL);
  if (schema != NULL)
    schema_id = g_settings_schema_get_id (schema);

  engine_id = gtk_widget_get_name (GTK_WIDGET (widget));
  nimfx_settings_set_engine_active (schema_id, engine_id, state);

  if (schema != NULL)
    g_settings_schema_unref (schema);

  return FALSE;
}

static void
on_notify_active (GtkSwitch                *widget,
                  G_GNUC_UNUSED GParamSpec *pspec,
                  NimfxSettingsPageKey     *page_key)
{
  gboolean active1 = gtk_switch_get_active (widget);
  gboolean active2 = g_settings_get_boolean (page_key->gsettings, page_key->key);

  if (active1 != active2)
    g_settings_set_boolean (page_key->gsettings, page_key->key, active1);
}

static NimfxSettingsPageKey *
nimfx_settings_page_key_new (GSettings   *gsettings,
                             const gchar *key,
                             const gchar *summary,
                             const gchar *desc)
{
  NimfxSettingsPageKey *page_key;

  page_key            = g_new0 (NimfxSettingsPageKey, 1);
  page_key->gsettings = gsettings;
  page_key->key       = g_strdup (key);
  page_key->label     = gtk_label_new (summary);
  gtk_widget_set_halign (page_key->label, GTK_ALIGN_START);
  gtk_widget_set_tooltip_text (page_key->label, desc);

  return page_key;
}

static void
nimfx_settings_page_key_free (NimfxSettingsPageKey *page_key)
{
  g_free (page_key->key);
  g_free (page_key);
}

static GtkWidget *
nimfx_settings_page_key_build_boolean (NimfxSettingsPageKey *page_key,
                                       const gchar          *schema_id)
{
  GtkWidget *gswitch;
  GtkWidget *hbox;
  gchar     *detailed_signal;
  gboolean   is_active;

  gswitch = gtk_switch_new ();

  if (g_str_has_prefix (schema_id, NIMFX_SETTINGS_ENGINE_SCHEMA_PREFIX))
    gtk_widget_set_name (gswitch, schema_id + strlen (NIMFX_SETTINGS_ENGINE_SCHEMA_PREFIX));

  is_active = g_settings_get_boolean (page_key->gsettings, page_key->key);
  gtk_switch_set_active (GTK_SWITCH (gswitch), is_active);
  gtk_widget_set_halign (gswitch, GTK_ALIGN_END);
  detailed_signal = g_strdup_printf ("changed::%s", page_key->key);

  /* Connect only state-set for active-engine so notify::active cannot update
   * active-engine before hidden-active-engines is synced. */
  if (!g_strcmp0 (page_key->key, "active-engine"))
    g_signal_connect (gswitch, "state-set",
                      G_CALLBACK (on_active_engine_state_set), page_key);
  else
    g_signal_connect (gswitch, "notify::active",
                      G_CALLBACK (on_notify_active), page_key);
  g_signal_connect_object (page_key->gsettings, detailed_signal,
                           G_CALLBACK (on_gsettings_changed), gswitch, 0);

  g_free (detailed_signal);

  hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 15);
  gtk_widget_set_hexpand (page_key->label, TRUE);
  gtk_box_append (GTK_BOX (hbox), page_key->label);
  gtk_box_append (GTK_BOX (hbox), gswitch);

  return hbox;
}

static GtkWidget *
nimfx_settings_page_key_build_string (NimfxSettingsPageKey *page_key,
                                      const gchar          *schema_id,
                                      G_GNUC_UNUSED GList  *key_list)
{
  GtkStringList *labels;
  GPtrArray     *ids;
  GtkWidget     *dropdown;
  GtkWidget     *hbox;
  gchar         *detailed_signal;

  labels = gtk_string_list_new (NULL);
  ids = g_ptr_array_new_with_free_func (g_free);

  if (!g_strcmp0 (schema_id, "org.nimfx.engines") &&
      !g_strcmp0 (page_key->key, "default-engine"))
  {
    GSettingsSchemaSource *schema_source;
    GList                 *schema_list = NULL;
    gchar                **schemas = NULL;
    gchar                 *id1;

    id1 = g_settings_get_string (page_key->gsettings, page_key->key);
    schema_source = g_settings_schema_source_get_default ();
    if (schema_source != NULL)
      g_settings_schema_source_list_schemas (schema_source, TRUE, &schemas, NULL);

    for (gint i = 0; schemas != NULL && schemas[i] != NULL; i++)
      if (g_str_has_prefix (schemas[i], NIMFX_SETTINGS_ENGINE_SCHEMA_PREFIX))
        schema_list = g_list_prepend (schema_list, schemas[i]);

    schema_list = g_list_sort (schema_list, (GCompareFunc) on_comparison);
    for (GList *item = schema_list; item != NULL; item = item->next)
    {
      GSettingsSchema *schema = NULL;
      GSettings       *gsettings;
      gchar           *name;
      const gchar     *id2;

      if (schema_source != NULL)
        schema = g_settings_schema_source_lookup (schema_source, item->data, TRUE);
      if (schema == NULL)
        schema = nimfx_settings_lookup_schema_with_fallback (schema_source, item->data);
      if (schema == NULL)
        continue;

      gsettings = g_settings_new_full (schema, NULL, NULL);
      name = g_settings_get_string (gsettings, "hidden-schema-name");
      id2 = (const gchar *) item->data + strlen (NIMFX_SETTINGS_ENGINE_SCHEMA_PREFIX);

      if (g_settings_schema_has_key (schema, "active-engine") == FALSE ||
          g_settings_get_boolean (gsettings, "active-engine"))
      {
        gtk_string_list_append (labels, name ? name : id2);
        g_ptr_array_add (ids, g_strdup (id2));
      }

      g_settings_schema_unref (schema);
      g_free (name);
      g_object_unref (gsettings);
    }

    dropdown = gtk_drop_down_new (G_LIST_MODEL (labels), NULL);
    g_object_set_data_full (G_OBJECT (dropdown), "item-ids", ids,
                            (GDestroyNotify) g_ptr_array_unref);

    if (!nimfx_dropdown_select_id (GTK_DROP_DOWN (dropdown), id1))
    {
      g_settings_set_string (page_key->gsettings, "default-engine",
                             "nimfx-system-keyboard");
      nimfx_dropdown_select_id (GTK_DROP_DOWN (dropdown), "nimfx-system-keyboard");
    }

    g_strfreev (schemas);
    g_list_free (schema_list);
    g_free (id1);
  }
  else
  {
    gchar *id1 = g_settings_get_string (page_key->gsettings, page_key->key);

    if (!g_str_has_prefix (page_key->key, "hidden-") &&
        g_str_has_prefix (page_key->key, "get-") &&
        g_str_has_prefix (schema_id, NIMFX_SETTINGS_ENGINE_SCHEMA_PREFIX))
    {
      const gchar *engine_id = schema_id + strlen (NIMFX_SETTINGS_ENGINE_SCHEMA_PREFIX);
      gchar       *module_file = g_strdup_printf ("lib%s.%s", engine_id, G_MODULE_SUFFIX);
      gchar       *path = g_build_filename (NIMFX_MODULE_DIR, module_file, NULL);
      GModule     *module;
      NimfxMethodInfo ** (* function) (void);

      g_free (module_file);
      module = g_module_open (path, G_MODULE_BIND_LAZY | G_MODULE_BIND_LOCAL);
      if (module != NULL)
      {
        gchar *symbol_name = g_strdup_printf ("%s_%s", engine_id, page_key->key);

        for (gchar *p = symbol_name; *p; p++)
          if (*p == '-')
            *p = '_';

        if (g_module_symbol (module, symbol_name, (gpointer *) &function))
        {
          NimfxMethodInfo **infos = function ();

          for (gint i = 0; infos != NULL && infos[i] != NULL; i++)
          {
            if (infos[i]->group != NULL && infos[i]->group[0] != '\0')
            {
              gchar *display = g_strdup_printf ("%s: %s", infos[i]->group,
                                                infos[i]->label);
              gtk_string_list_append (labels, display);
              g_free (display);
            }
            else
            {
              gtk_string_list_append (labels, infos[i]->label);
            }
            g_ptr_array_add (ids, g_strdup (infos[i]->method_id));
          }

          if (infos != NULL)
            nimfx_method_info_freev (infos);
        }
        else
        {
          g_warning (G_STRLOC ": %s", g_module_error ());
        }

        g_free (symbol_name);
        g_module_close (module);
      }
      else
      {
        g_warning (G_STRLOC ": %s", g_module_error ());
      }

      g_free (path);
    }

    dropdown = gtk_drop_down_new (G_LIST_MODEL (labels), NULL);
    g_object_set_data_full (G_OBJECT (dropdown), "item-ids", ids,
                            (GDestroyNotify) g_ptr_array_unref);
    nimfx_dropdown_select_id (GTK_DROP_DOWN (dropdown), id1);
    g_free (id1);
  }

  hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 15);
  gtk_widget_set_hexpand (page_key->label, TRUE);
  gtk_box_append (GTK_BOX (hbox), page_key->label);
  gtk_box_append (GTK_BOX (hbox), dropdown);

  detailed_signal = g_strdup_printf ("changed::%s", page_key->key);
  g_signal_connect (dropdown, "notify::selected",
                    G_CALLBACK (on_dropdown_selected), page_key);
  g_signal_connect_object (page_key->gsettings, detailed_signal,
                           G_CALLBACK (on_gsettings_changed), dropdown, 0);
  g_free (detailed_signal);

  return hbox;
}

typedef struct
{
  NimfxSettingsPageKey *page_key;
  GtkWidget            *window;
  GtkWidget            *entry;
  GtkWidget            *ok_button;
} AddHotkeyDialogData;

static gboolean
nimfx_settings_apply_key_event (AddHotkeyDialogData *data,
                                guint                keyval,
                                guint                state)
{
  const gchar *keystr;
  GString     *combination;
  GFlagsClass *flags_class; /* do not free */
  guint        mod;

  combination = g_string_new ("");
  mod = state & NIMFX_MODIFIER_MASK;
  flags_class = (GFlagsClass *) g_type_class_ref (NIMFX_TYPE_MODIFIER_TYPE);

  for (guint i = 0; i <= 12; i++)
  {
    GFlagsValue *flags_value = g_flags_get_first_value (flags_class,
                                                        mod & (1u << i));
    if (flags_value)
      g_string_append_printf (combination, "%s ", flags_value->value_nick);
  }
  {
    static const NimfxModifierType extra_mods[] = {
      NIMFX_SUPER_MASK, NIMFX_HYPER_MASK, NIMFX_META_MASK
    };
    for (gsize i = 0; i < G_N_ELEMENTS (extra_mods); i++)
    {
      GFlagsValue *flags_value = g_flags_get_first_value (flags_class,
                                                          mod & extra_mods[i]);
      if (flags_value)
        g_string_append_printf (combination, "%s ", flags_value->value_nick);
    }
  }

  g_type_class_unref (flags_class);

  keystr = nimfx_keyval_to_keysym_name (keyval);

  if (keystr == NULL)
  {
    gchar *text = g_strdup_printf (_("Please report a bug. (keyval: %d)"), keyval);

    g_string_free (combination, TRUE);
    gtk_widget_set_sensitive (data->ok_button, FALSE);
    gtk_editable_set_text (GTK_EDITABLE (data->entry), text);
    g_free (text);
    g_return_val_if_fail (keystr, TRUE);
  }

  g_string_append_printf (combination, "%s", keystr);
  gtk_editable_set_text (GTK_EDITABLE (data->entry), combination->str);
  gtk_editable_set_position (GTK_EDITABLE (data->entry), -1);
  gtk_widget_set_sensitive (data->ok_button, TRUE);
  g_string_free (combination, TRUE);

  return TRUE;
}

static gboolean
on_key_pressed_gtk4 (G_GNUC_UNUSED GtkEventControllerKey *controller,
                     guint                                keyval,
                     G_GNUC_UNUSED guint                  keycode,
                     GdkModifierType                      state,
                     gpointer                             user_data)
{
  return nimfx_settings_apply_key_event ((AddHotkeyDialogData *) user_data,
                                         keyval, state);
}

static void
nimfx_settings_page_key_update_gsettings_strv (NimfxSettingsPageKey *page_key,
                                               GtkListBox           *listbox)
{
  GPtrArray *vals = g_ptr_array_new_with_free_func (g_free);

  for (GtkWidget *child = gtk_widget_get_first_child (GTK_WIDGET (listbox));
       child != NULL;
       child = gtk_widget_get_next_sibling (child))
  {
    const gchar *val = g_object_get_data (G_OBJECT (child), "hotkey-value");
    if (val != NULL && *val != '\0')
      g_ptr_array_add (vals, g_strdup (val));
  }

  g_ptr_array_add (vals, NULL);
  g_settings_set_strv (page_key->gsettings, page_key->key,
                       (const gchar *const *) vals->pdata);
  g_ptr_array_unref (vals);
}

static void
on_add_hotkey_ok (G_GNUC_UNUSED GtkButton *button, gpointer user_data)
{
  AddHotkeyDialogData *data = (AddHotkeyDialogData *) user_data;
  const gchar         *text = gtk_editable_get_text (GTK_EDITABLE (data->entry));

  if (text != NULL && *text != '\0' &&
      data->page_key != NULL && data->page_key->listbox != NULL)
  {
    GtkWidget *row = gtk_list_box_row_new ();
    GtkWidget *label = gtk_label_new (text);
    gtk_widget_set_halign (label, GTK_ALIGN_START);
    gtk_widget_set_margin_start (label, 6);
    gtk_widget_set_margin_end (label, 6);
    gtk_widget_set_margin_top (label, 4);
    gtk_widget_set_margin_bottom (label, 4);
    g_object_set_data_full (G_OBJECT (row), "hotkey-value", g_strdup (text), g_free);
    gtk_list_box_row_set_child (GTK_LIST_BOX_ROW (row), label);
    gtk_list_box_append (GTK_LIST_BOX (data->page_key->listbox), row);
    nimfx_settings_page_key_update_gsettings_strv (data->page_key,
                                                   GTK_LIST_BOX (data->page_key->listbox));
  }

  gtk_window_destroy (GTK_WINDOW (data->window));
}

static void
on_window_close_clicked (G_GNUC_UNUSED GtkButton *button, gpointer user_data)
{
  gtk_window_destroy (GTK_WINDOW (user_data));
}

static void
on_button_clicked_add (GtkButton            *button,
                       NimfxSettingsPageKey *page_key)
{
  GtkWidget           *dialog;
  GtkWidget           *header;
  GtkWidget           *cancel_btn;
  GtkWidget           *ok_btn;
  GtkWidget           *box;
  GtkWidget           *entry;
  GtkWidget           *parent_widget;
  GtkWindow           *parent = NULL;
  AddHotkeyDialogData *data;

  parent_widget = GTK_WIDGET (gtk_widget_get_root (GTK_WIDGET (button)));
  if (parent_widget != NULL && GTK_IS_WINDOW (parent_widget))
    parent = GTK_WINDOW (parent_widget);
  else if (nimfx_settings_window != NULL && GTK_IS_WINDOW (nimfx_settings_window))
    parent = GTK_WINDOW (nimfx_settings_window);

  dialog = gtk_window_new ();
  gtk_window_set_title (GTK_WINDOW (dialog), _("Press key combination"));
  if (parent != NULL)
    gtk_window_set_transient_for (GTK_WINDOW (dialog), parent);
  gtk_window_set_modal (GTK_WINDOW (dialog), TRUE);
  gtk_window_set_destroy_with_parent (GTK_WINDOW (dialog), TRUE);
  gtk_window_set_resizable (GTK_WINDOW (dialog), FALSE);
  gtk_widget_set_size_request (dialog, 400, -1);

  header = gtk_header_bar_new ();
  gtk_header_bar_set_show_title_buttons (GTK_HEADER_BAR (header), FALSE);
  cancel_btn = gtk_button_new_with_mnemonic (_("_Cancel"));
  ok_btn = gtk_button_new_with_mnemonic (_("_OK"));
  gtk_widget_set_sensitive (ok_btn, FALSE);
  gtk_header_bar_pack_start (GTK_HEADER_BAR (header), cancel_btn);
  gtk_header_bar_pack_end (GTK_HEADER_BAR (header), ok_btn);
  gtk_window_set_titlebar (GTK_WINDOW (dialog), header);

  box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 12);
  gtk_widget_set_margin_start (box, 12);
  gtk_widget_set_margin_end (box, 12);
  gtk_widget_set_margin_top (box, 12);
  gtk_widget_set_margin_bottom (box, 12);

  entry = gtk_entry_new ();
  gtk_entry_set_placeholder_text (GTK_ENTRY (entry),
                                  _("Click here and then press key combination"));
  gtk_box_append (GTK_BOX (box), entry);
  gtk_window_set_child (GTK_WINDOW (dialog), box);

  data = g_new0 (AddHotkeyDialogData, 1);
  data->page_key = page_key;
  data->window = dialog;
  data->entry = entry;
  data->ok_button = ok_btn;
  g_object_set_data_full (G_OBJECT (dialog), "add-hotkey-data", data, g_free);

  GtkEventController *key_controller = gtk_event_controller_key_new ();
  /* Capture before GtkEntry's internal GtkText consumes Space/Tab/Return/shortcuts. */
  gtk_event_controller_set_propagation_phase (key_controller, GTK_PHASE_CAPTURE);
  g_signal_connect (key_controller, "key-pressed",
                    G_CALLBACK (on_key_pressed_gtk4), data);
  gtk_widget_add_controller (entry, key_controller);

  g_signal_connect (cancel_btn, "clicked",
                    G_CALLBACK (on_window_close_clicked), dialog);
  g_signal_connect (ok_btn, "clicked",
                    G_CALLBACK (on_add_hotkey_ok), data);

  gtk_window_present (GTK_WINDOW (dialog));
}

static void
on_button_clicked_remove (G_GNUC_UNUSED GtkButton *button,
                          NimfxSettingsPageKey    *page_key)
{
  GtkListBox    *listbox = GTK_LIST_BOX (page_key->listbox);
  GtkListBoxRow *row = gtk_list_box_get_selected_row (listbox);

  if (row != NULL)
  {
    gtk_list_box_remove (listbox, GTK_WIDGET (row));
    nimfx_settings_page_key_update_gsettings_strv (page_key, listbox);
  }
}

static GtkWidget *
nimfx_settings_page_key_build_string_array (NimfxSettingsPageKey *page_key)
{
  GtkWidget  *listbox;
  GtkWidget  *scrolled_w;
  GtkWidget  *hbox;
  GtkWidget  *vbox;
  GtkWidget  *button1;
  GtkWidget  *button2;
  gchar     **strv;
  gchar      *detailed_signal;

  button1 = gtk_button_new_from_icon_name ("list-add");
  button2 = gtk_button_new_from_icon_name ("list-remove");

  hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 4);
  gtk_widget_set_margin_end (page_key->label, 15);
  gtk_widget_set_hexpand (page_key->label, TRUE);
  gtk_box_append (GTK_BOX (hbox), page_key->label);
  gtk_box_append (GTK_BOX (hbox), button1);
  gtk_box_append (GTK_BOX (hbox), button2);

  listbox = gtk_list_box_new ();
  gtk_list_box_set_selection_mode (GTK_LIST_BOX (listbox), GTK_SELECTION_SINGLE);
  strv = g_settings_get_strv (page_key->gsettings, page_key->key);
  nimfx_listbox_replace_strv (GTK_LIST_BOX (listbox), strv);
  g_strfreev (strv);

  scrolled_w = gtk_scrolled_window_new ();
  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (scrolled_w),
                                  GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
  gtk_scrolled_window_set_min_content_height (GTK_SCROLLED_WINDOW (scrolled_w), 110);
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scrolled_w), listbox);

  vbox = gtk_box_new (GTK_ORIENTATION_VERTICAL, 4);
  gtk_box_append (GTK_BOX (vbox), hbox);
  gtk_box_append (GTK_BOX (vbox), scrolled_w);

  page_key->listbox = listbox;
  detailed_signal = g_strdup_printf ("changed::%s", page_key->key);

  g_signal_connect (button1, "clicked", G_CALLBACK (on_button_clicked_add), page_key);
  g_signal_connect (button2, "clicked", G_CALLBACK (on_button_clicked_remove), page_key);
  g_signal_connect_object (page_key->gsettings, detailed_signal,
                           G_CALLBACK (on_gsettings_changed), page_key->listbox, 0);
  g_free (detailed_signal);

  return vbox;
}

static gboolean
xprofile_contains_generator (GFile *file)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GFileInputStream *fis;
  GDataInputStream *dis;
  gboolean          found = FALSE;

  if (!(fis = g_file_read (file, NULL, NULL)))
    return FALSE;

  dis = g_data_input_stream_new (G_INPUT_STREAM (fis));

  do {
    char *line = g_data_input_stream_read_line (dis, NULL, NULL, NULL);

    if (!line)
      break;

    g_strstrip (line);
    found = !g_strcmp0 (line, EXPORT_ENVIRONMENT);
    g_free (line);
  } while (found == FALSE);

  g_input_stream_close (G_INPUT_STREAM (dis), NULL, NULL);
  g_input_stream_close (G_INPUT_STREAM (fis), NULL, NULL);
  g_object_unref (dis);
  g_object_unref (fis);

  return found;
}

static void
on_setup_environment (GSettings              *settings,
                      gchar                  *key,
                      G_GNUC_UNUSED gpointer  user_data)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (g_settings_get_boolean (settings, key))
  {
    GFile   *file;
    gchar   *filename;
    gchar   *xprofile;
    gboolean success = TRUE;

    filename = g_build_filename (G_DIR_SEPARATOR_S, g_get_user_config_dir (),
                                 "environment.d", INPUT_CONF, NULL);
    g_autofree gchar *target = g_file_read_link (filename, NULL);

    /* nimf made the same link to its own file, which can stay after nimf is
     * removed. Replace that link too. */
    if (g_access (filename, F_OK) || !g_strcmp0 (target, "/etc/input.d/nimf.conf"))
    {
      gchar *path = g_build_filename (G_DIR_SEPARATOR_S, g_get_user_config_dir (),
                                      "environment.d", NULL);
      g_unlink (filename);
      success = !g_mkdir_with_parents (path, 0700) &&
                !symlink ("/etc/input.d/nimfx.conf", filename);
      g_free (path);
    }

    g_free (filename);

    if (!success)
    {
      g_settings_set_boolean (settings, key, FALSE);
      return;
    }

    xprofile = g_build_filename (G_DIR_SEPARATOR_S, g_get_home_dir (),
                                 ".xprofile", NULL);
    file = g_file_new_for_path (xprofile);

    if (xprofile_contains_generator (file) == FALSE)
    {
      if (!nimfx_settings_append_line_to_file (xprofile, EXPORT_ENVIRONMENT))
        g_settings_set_boolean (settings, key, FALSE);
    }

    g_object_unref (file);
    g_free (xprofile);
  }
  else
  {
    gchar *filename = g_build_filename (G_DIR_SEPARATOR_S, g_get_user_config_dir (),
                                        "environment.d", INPUT_CONF, NULL);
    nimfx_settings_remove_path_if_exists (filename);
    g_free (filename);
  }
}

static void
nimfx_settings_page_free (NimfxSettingsPage *page)
{
  g_object_unref (page->gsettings);
  g_ptr_array_free (page->page_keys, TRUE);
  g_free (page);
}

static NimfxSettingsPage *
nimfx_settings_page_new (const gchar *schema_id)
{
  NimfxSettingsPage *page;
  g_autoptr(GSettingsSchema) schema = NULL;
  GList            *key_list = NULL;
  gchar           **keys;

  if (schema_id == NULL || *schema_id == '\0')
  {
    g_warning ("Invalid schema_id provided to nimfx_settings_page_new");
    return NULL;
  }

  GSettingsSchemaSource *source = g_settings_schema_source_get_default ();
  schema = nimfx_settings_lookup_schema_with_fallback (source, schema_id);

  if (schema == NULL)
  {
    g_warning ("Schema '%s' is not installed, cannot create settings page", schema_id);
    return NULL;
  }

  page = g_new0 (NimfxSettingsPage, 1);
  page->gsettings = g_settings_new_full (schema, NULL, NULL);
  page->box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 15);
  page->page_keys = g_ptr_array_new_with_free_func ((GDestroyNotify) nimfx_settings_page_key_free);
  g_object_set_data_full (G_OBJECT (page->box), "free", page,
                          (GDestroyNotify) nimfx_settings_page_free);

  gtk_widget_set_margin_start  (page->box, 15);
  gtk_widget_set_margin_end    (page->box, 15);
  gtk_widget_set_margin_top    (page->box, 15);
  gtk_widget_set_margin_bottom (page->box, 15);

  keys = g_settings_schema_list_keys (schema);

  for (gint i = 0; keys[i] != NULL; i++)
    key_list = g_list_prepend (key_list, keys[i]);

  key_list = g_list_sort (key_list, (GCompareFunc) g_strcmp0);

  for (GList *l = key_list; l != NULL; l = l->next)
  {
    GSettingsSchemaKey   *schema_key;
    NimfxSettingsPageKey *page_key;
    const GVariantType   *type;
    const gchar          *key = l->data;
    const gchar          *summary;
    const gchar          *desc;

    if (g_str_has_prefix (key, "hidden-"))
      continue;

    schema_key = g_settings_schema_get_key (schema, key);
    type    = g_settings_schema_key_get_value_type (schema_key);
    summary = g_settings_schema_key_get_summary (schema_key);
    desc    = g_settings_schema_key_get_description (schema_key);

    page_key = nimfx_settings_page_key_new (page->gsettings, key, summary, desc);
    g_ptr_array_add (page->page_keys, page_key);

    if (g_variant_type_equal (type, G_VARIANT_TYPE_BOOLEAN))
    {
      GtkWidget *item = nimfx_settings_page_key_build_boolean (page_key, schema_id);
      nimfx_box_append_expand (GTK_BOX (page->box), item, FALSE);
    }
    else if (g_variant_type_equal (type, G_VARIANT_TYPE_STRING))
    {
      GtkWidget *item = nimfx_settings_page_key_build_string (page_key, schema_id, key_list);
      nimfx_box_append_expand (GTK_BOX (page->box), item, FALSE);
    }
    else if (g_variant_type_equal (type, G_VARIANT_TYPE_STRING_ARRAY))
    {
      GtkWidget *item = nimfx_settings_page_key_build_string_array (page_key);
      nimfx_box_append_expand (GTK_BOX (page->box), item, FALSE);
    }
    else
    {
      gchar *type_str = g_variant_type_dup_string (type);
      g_error (G_STRLOC ": %s: not supported variant type: \"%s\"",
               G_STRFUNC, type_str);
      g_free (type_str);
    }

    g_settings_schema_key_unref (schema_key);
  }

  if (!g_strcmp0 (schema_id, "org.nimfx"))
  {
    gchar *xprofile = g_build_filename (G_DIR_SEPARATOR_S, g_get_home_dir (),
                                        ".xprofile", NULL);
    GFile *file = g_file_new_for_path (xprofile);
    gchar *conf = g_build_filename (G_DIR_SEPARATOR_S, g_get_user_config_dir (),
                                    "environment.d", INPUT_CONF, NULL);
    g_settings_set_boolean (page->gsettings, "setup-environment-variables",
                            !g_access (conf, F_OK) &&
                            xprofile_contains_generator (file));
    g_signal_connect (page->gsettings, "changed::setup-environment-variables",
                      G_CALLBACK (on_setup_environment), NULL);

    g_object_unref (file);
    g_free (xprofile);
    g_free (conf);
  }

  g_strfreev (keys);
  g_list_free (key_list);

  return page;
}

static void
on_destroy (GtkWidget *widget, GApplication *app)
{
  if (nimfx_settings_window == widget)
  {
    g_object_remove_weak_pointer (G_OBJECT (widget),
                                  (gpointer *) &nimfx_settings_window);
    nimfx_settings_window = NULL;
  }

  if (nimfx_about_window == widget)
  {
    g_object_remove_weak_pointer (G_OBJECT (widget),
                                  (gpointer *) &nimfx_about_window);
    nimfx_about_window = NULL;
  }

  g_application_release (app);
}

static gboolean
xkb_button_is_radio (GtkWidget *button)
{
  return GPOINTER_TO_INT (g_object_get_data (G_OBJECT (button), "is-radio"));
}

static void
build_xkb_options (GtkWidget *button, NimfxXkb *xkb)
{
  if (gtk_check_button_get_active (GTK_CHECK_BUTTON (button)))
  {
    gchar *name = g_strdup (gtk_widget_get_name (button));
    xkb->options_len += 1;
    xkb->options = g_realloc_n (xkb->options,
                                xkb->options_len + 1,
                                sizeof (gchar *));
    xkb->options[xkb->options_len - 1] = name;
    xkb->options[xkb->options_len]     = NULL;
  }
}

static void
on_toggled (GtkWidget *button, NimfxXkb *xkb)
{
  if (xkb_button_is_radio (button) &&
      !gtk_check_button_get_active (GTK_CHECK_BUTTON (button)))
    return;

  if (xkb->options_len > 0)
  {
    g_strfreev (xkb->options);
    xkb->options = g_new0 (gchar *, 1);
    xkb->options_len = 0;
  }

  for (GSList *l = xkb->toggle_buttons; l != NULL; l = l->next)
    build_xkb_options (GTK_WIDGET (l->data), xkb);

  if (gnome_xkb_is_available () && gnome_is_running ())
  {
    GSettings *settings = g_settings_new ("org.gnome.desktop.input-sources");
    g_settings_set_strv (settings, "xkb-options",
                         (const gchar *const *) xkb->options);
    g_object_unref (settings);
  }
  else if (g_strcmp0 (g_getenv ("XDG_SESSION_TYPE"), "x11") == 0)
  {
    GSettingsSchemaSource *source;
    GSettingsSchema       *schema;

    nimfx_xkb_activate_options_x11 ((const gchar *const *) xkb->options);

    source = g_settings_schema_source_get_default ();
    schema = nimfx_settings_lookup_schema_with_fallback (source, "org.nimfx.settings");
    if (schema != NULL)
    {
      GSettings *settings = g_settings_new_full (schema, NULL, NULL);
      g_settings_set_strv (settings, "xkb-options",
                           (const gchar *const *) xkb->options);
      g_object_unref (settings);
      g_settings_schema_unref (schema);
    }
  }
}

static void
configure_xkb_button (GtkWidget *button, const gchar *name, NimfxXkb *xkb)
{
  gtk_widget_set_name (button, name);

  if (g_strv_contains ((const gchar *const *) xkb->options, name))
    gtk_check_button_set_active (GTK_CHECK_BUTTON (button), TRUE);

  g_signal_connect (button, "toggled", G_CALLBACK (on_toggled), xkb);
  xkb->toggle_buttons = g_slist_append (xkb->toggle_buttons, button);
  nimfx_box_append_expand (GTK_BOX (xkb->vbox), button, FALSE);
}

static void
on_xkb_expander_notify_expanded (GtkExpander              *expander,
                                 G_GNUC_UNUSED GParamSpec *pspec,
                                 gpointer                  user_data)
{
  NimfxXkb *xkb = (NimfxXkb *) user_data;

  if (!gtk_expander_get_expanded (expander))
    return;

  for (GSList *l = xkb->expanders; l != NULL; l = l->next)
  {
    if (l->data != expander)
      gtk_expander_set_expanded (GTK_EXPANDER (l->data), FALSE);
  }
}

static void
nimfx_xkb_free (NimfxXkb *xkb)
{
  g_strfreev (xkb->options);
  g_slist_free (xkb->toggle_buttons);
  g_slist_free (xkb->expanders);
  g_free (xkb);
}

static GtkWidget *
nimfx_settings_build_xkb_options_ui (void)
{
  struct rxkb_context      *ctx;
  struct rxkb_option_group *group;
  NimfxXkb                 *xkb;
  GSettings                *settings;

  if (gnome_xkb_is_available () && gnome_is_running ())
  {
    settings = g_settings_new ("org.gnome.desktop.input-sources");
  }
  else if (g_strcmp0 (g_getenv ("XDG_SESSION_TYPE"), "x11") == 0)
  {
    GSettingsSchemaSource *source = g_settings_schema_source_get_default ();
    GSettingsSchema       *schema = nimfx_settings_lookup_schema_with_fallback (source,
                                                                                "org.nimfx.settings");
    if (schema == NULL)
      return NULL;

    settings = g_settings_new_full (schema, NULL, NULL);
    g_settings_schema_unref (schema);
  }
  else
  {
    return NULL;
  }

  ctx = rxkb_context_new (RXKB_CONTEXT_LOAD_EXOTIC_RULES);
  if (ctx == NULL || !rxkb_context_parse_default_ruleset (ctx))
  {
    g_clear_pointer (&ctx, rxkb_context_unref);
    g_object_unref (settings);
    return NULL;
  }

  xkb = g_new0 (NimfxXkb, 1);
  xkb->options = g_settings_get_strv (settings, "xkb-options");
  xkb->options_len = (gint) g_strv_length (xkb->options);
  g_object_unref (settings);

  xkb->options_box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 6);
  g_object_set_data_full (G_OBJECT (xkb->options_box), "xkb", xkb,
                          (GDestroyNotify) nimfx_xkb_free);
  gtk_widget_set_margin_start  (xkb->options_box, 15);
  gtk_widget_set_margin_end    (xkb->options_box, 15);
  gtk_widget_set_margin_top    (xkb->options_box, 15);
  gtk_widget_set_margin_bottom (xkb->options_box, 15);

  for (group = rxkb_option_group_first (ctx);
       group != NULL;
       group = rxkb_option_group_next (group))
  {
    const char         *group_desc = rxkb_option_group_get_description (group);
    const char         *group_name = rxkb_option_group_get_name (group);
    bool                allows_multi = rxkb_option_group_allows_multiple (group);
    struct rxkb_option *opt;

    if (rxkb_option_first (group) == NULL)
      continue;

    xkb->radio_group = NULL;
    GtkWidget *expander = gtk_expander_new (nimfx_settings_xkb_label (group_desc,
                                                                      group_name));
    xkb->vbox = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_margin_start (xkb->vbox, 15);
    gtk_expander_set_child (GTK_EXPANDER (expander), xkb->vbox);
    nimfx_box_append_expand (GTK_BOX (xkb->options_box), expander, FALSE);

    xkb->expanders = g_slist_append (xkb->expanders, expander);
    g_signal_connect (expander, "notify::expanded",
                      G_CALLBACK (on_xkb_expander_notify_expanded), xkb);

    if (!allows_multi)
    {
      GtkWidget *default_btn = gtk_check_button_new_with_label (_("Default"));
      g_object_set_data (G_OBJECT (default_btn), "is-radio", GINT_TO_POINTER (TRUE));
      gtk_check_button_set_active (GTK_CHECK_BUTTON (default_btn), TRUE);
      xkb->radio_group = default_btn;
      g_signal_connect (default_btn, "toggled", G_CALLBACK (on_toggled), xkb);
      nimfx_box_append_expand (GTK_BOX (xkb->vbox), default_btn, FALSE);
    }

    for (opt = rxkb_option_first (group);
         opt != NULL;
         opt = rxkb_option_next (opt))
    {
      const char *opt_name = rxkb_option_get_name (opt);
      const char *opt_desc = rxkb_option_get_description (opt);
      GtkWidget  *btn;

      if (opt_name == NULL)
        continue;

      btn = gtk_check_button_new_with_label (nimfx_settings_xkb_label (opt_desc,
                                                                       opt_name));
      if (!allows_multi)
      {
        g_object_set_data (G_OBJECT (btn), "is-radio", GINT_TO_POINTER (TRUE));
        if (xkb->radio_group != NULL)
          gtk_check_button_set_group (GTK_CHECK_BUTTON (btn),
                                      GTK_CHECK_BUTTON (xkb->radio_group));
        else
          xkb->radio_group = btn;
      }
      configure_xkb_button (btn, opt_name, xkb);
    }
  }

  rxkb_context_unref (ctx);

  if (xkb->expanders == NULL)
  {
    g_object_ref_sink (xkb->options_box);
    g_object_unref (xkb->options_box);
    return NULL;
  }

  GtkWidget *scrolled = gtk_scrolled_window_new ();
  xkb->scrolled = scrolled;
  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (scrolled),
                                  GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
  gtk_scrolled_window_set_min_content_height (GTK_SCROLLED_WINDOW (scrolled), 220);
  gtk_widget_set_size_request (scrolled, -1, 260);
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scrolled), xkb->options_box);

  return scrolled;
}

static GtkWidget *
build_group_title (const gchar *title)
{
  GtkWidget *label = gtk_label_new (NULL);
  gchar     *markup = nimfx_settings_format_group_title_markup (title);

  gtk_label_set_markup (GTK_LABEL (label), markup);
  gtk_widget_set_halign (label, GTK_ALIGN_START);
  gtk_widget_set_margin_top (label, 10);
  gtk_widget_set_margin_bottom (label, 6);
  g_free (markup);
  return label;
}

static GtkWidget *
nimfx_settings_build_keyboard_page (void)
{
  GtkWidget *page = gtk_box_new (GTK_ORIENTATION_VERTICAL, 15);
  GtkWidget *section;

  gtk_widget_set_margin_start  (page, 15);
  gtk_widget_set_margin_end    (page, 15);
  gtk_widget_set_margin_top    (page, 15);
  gtk_widget_set_margin_bottom (page, 15);

  section = build_group_title (_("General Settings"));
  nimfx_box_append_expand (GTK_BOX (page), section, FALSE);
  {
    NimfxSettingsPage *general = nimfx_settings_page_new ("org.nimfx");
    if (general && general->box)
      nimfx_box_append_expand (GTK_BOX (page), general->box, FALSE);
  }

  section = build_group_title (_("Default Engine"));
  nimfx_box_append_expand (GTK_BOX (page), section, FALSE);
  {
    NimfxSettingsPage *engines_root = nimfx_settings_page_new ("org.nimfx.engines");
    if (engines_root && engines_root->box)
      nimfx_box_append_expand (GTK_BOX (page), engines_root->box, FALSE);
  }

  {
    GtkWidget *xkb = nimfx_settings_build_xkb_options_ui ();
    if (xkb != NULL)
    {
      section = build_group_title (_("XKB Options"));
      nimfx_box_append_expand (GTK_BOX (page), section, FALSE);
      nimfx_box_append_expand (GTK_BOX (page), xkb, FALSE);
    }
  }

  return page;
}

typedef struct
{
  gchar *schema_id;
} EngineDialogData;

static void
engine_dialog_data_free (gpointer data, G_GNUC_UNUSED GClosure *closure)
{
  EngineDialogData *dialog_data = (EngineDialogData *) data;

  if (dialog_data == NULL)
    return;

  g_free (dialog_data->schema_id);
  g_free (dialog_data);
}

static void
on_engine_settings_clicked (G_GNUC_UNUSED GtkButton *button, gpointer user_data)
{
  EngineDialogData *data = (EngineDialogData *) user_data;
  NimfxSettingsPage *page;
  GtkWidget         *dialog;
  GtkWidget         *header;
  GtkWidget         *close_btn;

  if (!nimfx_settings_window || !GTK_IS_WINDOW (nimfx_settings_window))
  {
    g_warning ("Parent settings window is no longer valid");
    return;
  }

  page = nimfx_settings_page_new (data->schema_id);
  if (!page || !page->box)
  {
    if (page)
      nimfx_settings_page_free (page);
    g_warning ("Cannot open settings dialog for schema '%s'", data->schema_id);
    return;
  }

  dialog = gtk_window_new ();
  gtk_window_set_title (GTK_WINDOW (dialog), _("Engine Settings"));
  gtk_window_set_transient_for (GTK_WINDOW (dialog), GTK_WINDOW (nimfx_settings_window));
  gtk_window_set_modal (GTK_WINDOW (dialog), TRUE);
  gtk_window_set_destroy_with_parent (GTK_WINDOW (dialog), TRUE);
  gtk_widget_set_size_request (dialog, 560, 420);

  header = gtk_header_bar_new ();
  gtk_header_bar_set_show_title_buttons (GTK_HEADER_BAR (header), FALSE);
  close_btn = gtk_button_new_with_mnemonic (_("_Close"));
  gtk_header_bar_pack_end (GTK_HEADER_BAR (header), close_btn);
  gtk_window_set_titlebar (GTK_WINDOW (dialog), header);

  GtkWidget *scrolled = gtk_scrolled_window_new ();
  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (scrolled),
                                  GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scrolled), page->box);
  gtk_window_set_child (GTK_WINDOW (dialog), scrolled);

  g_signal_connect (close_btn, "clicked",
                    G_CALLBACK (on_window_close_clicked), dialog);

  gtk_window_present (GTK_WINDOW (dialog));
}

static void
free_string_notify (gpointer data, G_GNUC_UNUSED GClosure *closure)
{
  g_free (data);
}

static void
on_engine_active_toggled (GtkSwitch                *sw,
                          G_GNUC_UNUSED GParamSpec *pspec,
                          gpointer                  user_data)
{
  const gchar *schema_id = (const gchar *) user_data;
  const gchar *engine_id = NULL;
  gboolean     active = gtk_switch_get_active (sw);

  if (g_str_has_prefix (schema_id, NIMFX_SETTINGS_ENGINE_SCHEMA_PREFIX))
    engine_id = schema_id + strlen (NIMFX_SETTINGS_ENGINE_SCHEMA_PREFIX);

  nimfx_settings_set_engine_active (schema_id, engine_id, active);
}

static void
on_engine_active_gsettings_changed (GSettings *settings,
                                    gchar     *key,
                                    GtkSwitch *sw)
{
  gboolean active1 = g_settings_get_boolean (settings, key);
  gboolean active2 = gtk_switch_get_active (sw);

  if (active1 != active2)
  {
    g_signal_handlers_block_matched (sw, G_SIGNAL_MATCH_FUNC,
                                     0, 0, NULL,
                                     G_CALLBACK (on_engine_active_toggled), NULL);
    gtk_switch_set_active (sw, active1);
    g_signal_handlers_unblock_matched (sw, G_SIGNAL_MATCH_FUNC,
                                       0, 0, NULL,
                                       G_CALLBACK (on_engine_active_toggled), NULL);
  }
}

static GtkWidget *
nimfx_settings_build_engines_page (void)
{
  GtkWidget *outer = gtk_box_new (GTK_ORIENTATION_VERTICAL, 10);

  gtk_widget_set_margin_start  (outer, 15);
  gtk_widget_set_margin_end    (outer, 15);
  gtk_widget_set_margin_top    (outer, 15);
  gtk_widget_set_margin_bottom (outer, 15);

  GtkWidget *title = build_group_title (_("Language Engines"));
  nimfx_box_append_expand (GTK_BOX (outer), title, FALSE);

  GtkWidget *scrolled = gtk_scrolled_window_new ();
  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (scrolled),
                                  GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
  GtkWidget *list = gtk_list_box_new ();
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scrolled), list);
  nimfx_box_append_expand (GTK_BOX (outer), scrolled, TRUE);

  GSettingsSchemaSource *source = g_settings_schema_source_get_default ();
  gchar **schemas = NULL;
  if (source != NULL)
    g_settings_schema_source_list_schemas (source, TRUE, &schemas, NULL);

  for (gint i = 0; schemas != NULL && schemas[i] != NULL; i++)
  {
    const gchar *schema_id = schemas[i];
    if (!g_str_has_prefix (schema_id, NIMFX_SETTINGS_ENGINE_SCHEMA_PREFIX))
      continue;

    GSettingsSchema *schema = nimfx_settings_lookup_schema_with_fallback (source, schema_id);
    if (schema == NULL)
      continue;

    GSettings *gs = g_settings_new_full (schema, NULL, NULL);
    gchar *name = g_settings_get_string (gs, "hidden-schema-name");

    GtkWidget *row = gtk_list_box_row_new ();
    GtkWidget *hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 10);
    GtkWidget *label = gtk_label_new (name ? name : schema_id);
    gtk_widget_set_halign (label, GTK_ALIGN_START);
    gtk_widget_set_hexpand (label, TRUE);

    GtkWidget *settings_btn = gtk_button_new_with_label (_("Settings..."));
    EngineDialogData *data = g_new0 (EngineDialogData, 1);
    data->schema_id = g_strdup (schema_id);
    g_signal_connect_data (settings_btn, "clicked",
                           G_CALLBACK (on_engine_settings_clicked), data,
                           (GClosureNotify) engine_dialog_data_free, 0);

    GtkWidget *active_sw = NULL;
    if (g_settings_schema_has_key (schema, "active-engine"))
    {
      active_sw = gtk_switch_new ();
      gtk_switch_set_active (GTK_SWITCH (active_sw),
                             g_settings_get_boolean (gs, "active-engine"));
      gchar *schema_id_copy = g_strdup (schema_id);
      g_signal_connect_data (active_sw, "notify::active",
                             G_CALLBACK (on_engine_active_toggled), schema_id_copy,
                             free_string_notify, 0);
      g_object_set_data_full (G_OBJECT (active_sw), "gsettings",
                              g_object_ref (gs), g_object_unref);
      g_signal_connect_object (gs, "changed::active-engine",
                               G_CALLBACK (on_engine_active_gsettings_changed),
                               active_sw, 0);
    }

    gtk_box_append (GTK_BOX (hbox), label);
    if (active_sw != NULL)
      gtk_box_append (GTK_BOX (hbox), active_sw);
    gtk_box_append (GTK_BOX (hbox), settings_btn);
    gtk_list_box_row_set_child (GTK_LIST_BOX_ROW (row), hbox);
    gtk_list_box_insert (GTK_LIST_BOX (list), row, -1);

    g_free (name);
    g_object_unref (gs);
    g_settings_schema_unref (schema);
  }
  g_strfreev (schemas);

  return outer;
}

static GtkWidget *
nimfx_settings_build_clients_page (void)
{
  GtkWidget *page = gtk_box_new (GTK_ORIENTATION_VERTICAL, 15);

  gtk_widget_set_margin_start  (page, 15);
  gtk_widget_set_margin_end    (page, 15);
  gtk_widget_set_margin_top    (page, 15);
  gtk_widget_set_margin_bottom (page, 15);

  struct { const gchar *schema; const gchar *title; } sections[] = {
    { "org.nimfx.clients.gtk", _("GTK+") },
    { "org.nimfx.clients.qt5", _("Qt5") },
    { "org.nimfx.clients.qt6", _("Qt6") },
  };

  for (guint i = 0; i < G_N_ELEMENTS (sections); i++)
  {
    NimfxSettingsPage *sec = nimfx_settings_page_new (sections[i].schema);
    if (sec == NULL || sec->box == NULL)
    {
      if (sec != NULL)
        nimfx_settings_page_free (sec);
      continue;
    }
    GtkWidget *title = build_group_title (sections[i].title);
    nimfx_box_append_expand (GTK_BOX (page), title, FALSE);
    nimfx_box_append_expand (GTK_BOX (page), sec->box, FALSE);
  }

  return page;
}

static void
nimfx_settings_show_about (NimfxSettings *nsettings)
{
  g_application_hold (nsettings->app);

  if (nimfx_about_window != NULL)
  {
    gtk_window_present (GTK_WINDOW (nimfx_about_window));
    g_application_release (nsettings->app);
    return;
  }

  const gchar *artists[]     = { _("Hodong Kim <cogniti@gmail.com>"), NULL };
  const gchar *authors[]     = { _("Hodong Kim <cogniti@gmail.com>"), NULL };
  const gchar *documenters[] = { _("Hodong Kim <cogniti@gmail.com>"),
                                 _("Bumsik Kim <k.bumsik@gmail.com>"), NULL };

  nimfx_about_window = gtk_about_dialog_new ();
  g_object_add_weak_pointer (G_OBJECT (nimfx_about_window),
                             (gpointer *) &nimfx_about_window);
  if (nimfx_settings_window != NULL)
    gtk_window_set_transient_for (GTK_WINDOW (nimfx_about_window),
                                  GTK_WINDOW (nimfx_settings_window));

  g_object_set (nimfx_about_window,
    "artists",            artists,
    "authors",            authors,
    "comments",           _("Nimfx is an input method framework"),
    "copyright",          _("Copyright (c) 2015-2019 Hodong Kim\n2019-2026 HamoniKR"),
    "documenters",        documenters,
    "license-type",       GTK_LICENSE_LGPL_3_0,
    "logo-icon-name",     "nimfx-logo",
    "program-name",       _("Nimfx"),
    "translator-credits", _("Hodong Kim, Max Neupert"),
    "version",            VERSION,
    "website",            "https://github.com/KMilhan/nimfx",
    "website-label",      _("Website"),
    NULL);

  g_signal_connect (nimfx_about_window, "destroy",
                    G_CALLBACK (on_destroy), nsettings->app);
  gtk_window_present (GTK_WINDOW (nimfx_about_window));
}

static GtkWidget *
nimfx_settings_build_main_window (NimfxSettings *nsettings)
{
  GtkWidget *window = gtk_window_new ();
  GtkWidget *sidebar;
  GtkWidget *stack;
  GtkWidget *container;

  gtk_window_set_default_size (GTK_WINDOW (window), 880, 520);
  gtk_window_set_title        (GTK_WINDOW (window), _("Nimfx Settings"));

  stack = gtk_stack_new ();
  gtk_stack_set_transition_type (GTK_STACK (stack),
                                 GTK_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT);
  GtkWidget *sidebar_widget = gtk_stack_sidebar_new ();
  gtk_stack_sidebar_set_stack (GTK_STACK_SIDEBAR (sidebar_widget), GTK_STACK (stack));

  GtkWidget *page_keyboard = nimfx_settings_build_keyboard_page ();
  GtkWidget *page_clients  = nimfx_settings_build_clients_page ();
  GtkWidget *page_engines  = nimfx_settings_build_engines_page ();

  gtk_stack_add_titled (GTK_STACK (stack), page_keyboard, "keyboard", _("Keyboard"));
  gtk_stack_add_titled (GTK_STACK (stack), page_clients,  "clients",  _("Clients"));
  gtk_stack_add_titled (GTK_STACK (stack), page_engines,  "engines",  _("Language Engines"));

  sidebar = gtk_scrolled_window_new ();
  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (sidebar),
                                  GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (sidebar), sidebar_widget);

  container = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_widget_set_size_request (sidebar, SIDEBAR_MIN_WIDTH, -1);
  nimfx_box_append_expand (GTK_BOX (container), sidebar, FALSE);
  nimfx_box_append_expand (GTK_BOX (container), stack, TRUE);
  gtk_widget_set_vexpand (stack, TRUE);
  gtk_window_set_child (GTK_WINDOW (window), container);

  g_signal_connect (window, "destroy", G_CALLBACK (on_destroy), nsettings->app);

  return window;
}

static gboolean
nimfx_settings_open_help_gtk4 (G_GNUC_UNUSED GtkWidget *widget,
                               G_GNUC_UNUSED GVariant  *args,
                               gpointer                 user_data)
{
  nimfx_settings_launch_help (GTK_WINDOW (user_data));
  return TRUE;
}

static void
nimfx_settings_accel_init (G_GNUC_UNUSED NimfxSettings *nsettings)
{
  GtkWindow          *window = GTK_WINDOW (nimfx_settings_window);
  GtkEventController *controller = gtk_shortcut_controller_new ();
  GtkShortcutTrigger *trigger = gtk_keyval_trigger_new (GDK_KEY_F1, 0);
  GtkShortcutAction  *action = gtk_callback_action_new (nimfx_settings_open_help_gtk4,
                                                        window, NULL);
  GtkShortcut        *shortcut = gtk_shortcut_new (trigger, action);

  gtk_shortcut_controller_add_shortcut (GTK_SHORTCUT_CONTROLLER (controller), shortcut);
  gtk_widget_add_controller (GTK_WIDGET (window), controller);
}

static void
on_action_about (G_GNUC_UNUSED GSimpleAction *action,
                 G_GNUC_UNUSED GVariant      *parameter,
                 gpointer                     user_data)
{
  nimfx_settings_show_about (NIMFX_SETTINGS (user_data));
}

static gint
on_handle_local_options (GApplication *app,
                         GVariantDict *options,
                         gpointer      user_data)
{
  NimfxSettings *nsettings = NIMFX_SETTINGS (user_data);

  if (g_variant_dict_contains (options, "about"))
  {
    g_autoptr(GError) error = NULL;
    if (!g_application_register (app, NULL, &error))
    {
      g_warning ("Failed to register application: %s",
                 error ? error->message : "unknown");
      return 1;
    }

    if (g_application_get_is_remote (app))
    {
      g_action_group_activate_action (G_ACTION_GROUP (app), "about", NULL);
      return 0;
    }

    nsettings->show_about_on_activate = TRUE;
  }

  return -1;
}

static void
on_activate (GApplication *app, NimfxSettings *nsettings)
{
  if (nsettings->show_about_on_activate)
  {
    nsettings->show_about_on_activate = FALSE;
    nimfx_settings_show_about (nsettings);
    return;
  }

  g_application_hold (app);

  if (nimfx_settings_window != NULL)
  {
    gtk_window_present (GTK_WINDOW (nimfx_settings_window));
    g_application_release (app);
    return;
  }

  nimfx_settings_window = nimfx_settings_build_main_window (nsettings);
  g_object_add_weak_pointer (G_OBJECT (nimfx_settings_window),
                             (gpointer *) &nimfx_settings_window);
  nimfx_settings_accel_init (nsettings);
  gtk_window_present (GTK_WINDOW (nimfx_settings_window));
}

static int
nimfx_settings_run (NimfxSettings  *nsettings,
                    int             argc,
                    char          **argv)
{
  return g_application_run (G_APPLICATION (nsettings->app), argc, argv);
}

static NimfxSettings *
nimfx_settings_new (void)
{
  return g_object_new (NIMFX_TYPE_SETTINGS, NULL);
}

static void
nimfx_settings_init (NimfxSettings *nsettings)
{
  static const GOptionEntry cli_options[] = {
    { "about", 0, 0, G_OPTION_ARG_NONE, NULL, N_("Show about dialog"), NULL },
    { NULL }
  };
  static const GActionEntry app_actions[] = {
    { "about", on_action_about, NULL, NULL, NULL, { 0 } }
  };

  nsettings->app = g_application_new ("org.nimfx.settings",
#if GLIB_CHECK_VERSION (2, 74, 0)
                                      G_APPLICATION_DEFAULT_FLAGS);
#else
                                      G_APPLICATION_FLAGS_NONE);
#endif
  g_application_add_main_option_entries (nsettings->app, cli_options);
  g_action_map_add_action_entries (G_ACTION_MAP (nsettings->app),
                                   app_actions, G_N_ELEMENTS (app_actions),
                                   nsettings);
  g_signal_connect (nsettings->app, "handle-local-options",
                    G_CALLBACK (on_handle_local_options), nsettings);
  g_signal_connect (nsettings->app, "activate",
                    G_CALLBACK (on_activate), nsettings);
}

static void
nimfx_settings_finalize (GObject *object)
{
  g_object_unref (NIMFX_SETTINGS (object)->app);

  G_OBJECT_CLASS (nimfx_settings_parent_class)->finalize (object);
}

static void
nimfx_settings_class_init (NimfxSettingsClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->finalize = nimfx_settings_finalize;
}

/**
 * SECTION:nimfx-settings
 * @title: nimfx-settings
 * @section_id: nimfx-settings
 */

/**
 * PROGRAM:nimfx-settings
 * @short_description: Tool for setting up Nimfx
 * @synopsis: nimfx-settings [*OPTIONS*...]
 * @see_also: nimfx(1)
 * @-h, --help: Show help messages
 * @--about: Show about dialog
 * @--help-all: Show all options
 * @--help-gapplication: Show GApplication options
 * @--gapplication-service: Enter GApplication service mode. Currently this
 *                          option is used to trigger the nimfx indicator.
 *
 * nimfx-settings is a GUI tool for configuring nimfx.
 *
 * Returns: 0 on success, non-zero on failure
 */
int
main (int argc, char **argv)
{
  NimfxSettings *nsettings;
  int            status;

  g_setenv ("GTK_IM_MODULE", "gtk-im-context-simple", TRUE);

  const gchar *display_name = g_getenv ("DISPLAY");
  const gchar *wayland_display = g_getenv ("WAYLAND_DISPLAY");

  if (display_name && !wayland_display)
    g_setenv ("GDK_BACKEND", "x11", TRUE);

  /* Ensure GLib can find compiled schemas even when XDG_DATA_DIRS is misconfigured,
   * without overriding /usr/local or user schema directories when org.nimfx is already found. */
  if (g_getenv ("GSETTINGS_SCHEMA_DIR") == NULL &&
      !nimfx_settings_default_dirs_have_schema ("org.nimfx"))
  {
    const gchar *system_schema_dir = "/usr/share/glib-2.0/schemas";
    gchar       *compiled = g_build_filename (system_schema_dir,
                                              "gschemas.compiled",
                                              NULL);
    if (g_file_test (compiled, G_FILE_TEST_EXISTS))
      g_setenv ("GSETTINGS_SCHEMA_DIR", system_schema_dir, TRUE);
    g_free (compiled);
  }

#ifdef ENABLE_NLS
  bindtextdomain (GETTEXT_PACKAGE, NIMFX_LOCALE_DIR);
  bind_textdomain_codeset (GETTEXT_PACKAGE, "UTF-8");
  textdomain (GETTEXT_PACKAGE);
  bind_textdomain_codeset (NIMFX_SETTINGS_XKB_DOMAIN, "UTF-8");
#endif

  gtk_init ();

  nsettings = nimfx_settings_new ();
  status = nimfx_settings_run (nsettings, argc, argv);

  g_object_unref (nsettings);

  return status;
}
