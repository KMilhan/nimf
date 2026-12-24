/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-indicator.c
 * This file is part of Nimfx.
 *
 * Copyright (C) 2015-2020 Hodong Kim <cogniti@gmail.com>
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

#include "config.h"
#include <glib/gi18n.h>
#include <gio/gio.h>
#include "nimfx.h"
#include "nimfx-utils-private.h"
#include "nimfx-xkb-private.h"
#include "nimfx-indicator-menu.h"

#define NIMFX_TYPE_INDICATOR             (nimfx_indicator_get_type ())
#define NIMFX_INDICATOR(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), NIMFX_TYPE_INDICATOR, NimfxIndicator))
#define NIMFX_INDICATOR_CLASS(class)     (G_TYPE_CHECK_CLASS_CAST ((class), NIMFX_TYPE_INDICATOR, NimfxIndicatorClass))
#define NIMFX_IS_INDICATOR(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), NIMFX_TYPE_INDICATOR))
#define NIMFX_IS_INDICATOR_CLASS(class)  (G_TYPE_CHECK_CLASS_TYPE ((class), NIMFX_TYPE_INDICATOR))
#define NIMFX_INDICATOR_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), NIMFX_TYPE_INDICATOR, NimfxIndicatorClass))

#define SNI_OBJECT_PATH     "/StatusNotifierItem"
#define SNI_INTERFACE       "org.kde.StatusNotifierItem"
#define SNI_WATCHER_BUS     "org.kde.StatusNotifierWatcher"
#define SNI_WATCHER_PATH    "/StatusNotifierWatcher"
#define SNI_WATCHER_IFACE   "org.kde.StatusNotifierWatcher"
#define DBUSMENU_PATH       "/MenuBar"
#define DBUSMENU_IFACE      "com.canonical.dbusmenu"

static const gchar sni_introspection_xml[] =
  "<node>"
  "  <interface name='org.kde.StatusNotifierItem'>"
  "    <property name='Category' type='s' access='read'/>"
  "    <property name='Id' type='s' access='read'/>"
  "    <property name='Title' type='s' access='read'/>"
  "    <property name='Status' type='s' access='read'/>"
  "    <property name='WindowId' type='u' access='read'/>"
  "    <property name='IconName' type='s' access='read'/>"
  "    <property name='IconPixmap' type='a(iiay)' access='read'/>"
  "    <property name='OverlayIconName' type='s' access='read'/>"
  "    <property name='OverlayIconPixmap' type='a(iiay)' access='read'/>"
  "    <property name='AttentionIconName' type='s' access='read'/>"
  "    <property name='AttentionIconPixmap' type='a(iiay)' access='read'/>"
  "    <property name='AttentionMovieName' type='s' access='read'/>"
  "    <property name='ToolTip' type='(sa(iiay)ss)' access='read'/>"
  "    <property name='ItemIsMenu' type='b' access='read'/>"
  "    <property name='Menu' type='o' access='read'/>"
  "    <method name='ContextMenu'>"
  "      <arg name='x' type='i' direction='in'/>"
  "      <arg name='y' type='i' direction='in'/>"
  "    </method>"
  "    <method name='Activate'>"
  "      <arg name='x' type='i' direction='in'/>"
  "      <arg name='y' type='i' direction='in'/>"
  "    </method>"
  "    <method name='SecondaryActivate'>"
  "      <arg name='x' type='i' direction='in'/>"
  "      <arg name='y' type='i' direction='in'/>"
  "    </method>"
  "    <method name='Scroll'>"
  "      <arg name='delta' type='i' direction='in'/>"
  "      <arg name='orientation' type='s' direction='in'/>"
  "    </method>"
  "    <signal name='NewTitle'/>"
  "    <signal name='NewIcon'/>"
  "    <signal name='NewAttentionIcon'/>"
  "    <signal name='NewOverlayIcon'/>"
  "    <signal name='NewToolTip'/>"
  "    <signal name='NewStatus'>"
  "      <arg name='status' type='s'/>"
  "    </signal>"
  "  </interface>"
  "</node>";

static const gchar dbusmenu_introspection_xml[] =
  "<node>"
  "  <interface name='com.canonical.dbusmenu'>"
  "    <property name='Version' type='u' access='read'/>"
  "    <property name='TextDirection' type='s' access='read'/>"
  "    <property name='Status' type='s' access='read'/>"
  "    <property name='IconThemePath' type='as' access='read'/>"
  "    <method name='GetLayout'>"
  "      <arg name='parentId' type='i' direction='in'/>"
  "      <arg name='recursionDepth' type='i' direction='in'/>"
  "      <arg name='propertyNames' type='as' direction='in'/>"
  "      <arg name='revision' type='u' direction='out'/>"
  "      <arg name='layout' type='(ia{sv}av)' direction='out'/>"
  "    </method>"
  "    <method name='GetGroupProperties'>"
  "      <arg name='ids' type='ai' direction='in'/>"
  "      <arg name='propertyNames' type='as' direction='in'/>"
  "      <arg name='properties' type='a(ia{sv})' direction='out'/>"
  "    </method>"
  "    <method name='GetProperty'>"
  "      <arg name='id' type='i' direction='in'/>"
  "      <arg name='name' type='s' direction='in'/>"
  "      <arg name='value' type='v' direction='out'/>"
  "    </method>"
  "    <method name='Event'>"
  "      <arg name='id' type='i' direction='in'/>"
  "      <arg name='eventId' type='s' direction='in'/>"
  "      <arg name='data' type='v' direction='in'/>"
  "      <arg name='timestamp' type='u' direction='in'/>"
  "    </method>"
  "    <method name='EventGroup'>"
  "      <arg name='events' type='a(isvu)' direction='in'/>"
  "      <arg name='idErrors' type='ai' direction='out'/>"
  "    </method>"
  "    <method name='AboutToShow'>"
  "      <arg name='id' type='i' direction='in'/>"
  "      <arg name='needUpdate' type='b' direction='out'/>"
  "    </method>"
  "    <method name='AboutToShowGroup'>"
  "      <arg name='ids' type='ai' direction='in'/>"
  "      <arg name='updatesNeeded' type='ai' direction='out'/>"
  "      <arg name='idErrors' type='ai' direction='out'/>"
  "    </method>"
  "    <signal name='ItemsPropertiesUpdated'>"
  "      <arg name='updatedProps' type='a(ia{sv})'/>"
  "      <arg name='removedProps' type='a(ias)'/>"
  "    </signal>"
  "    <signal name='LayoutUpdated'>"
  "      <arg name='revision' type='u'/>"
  "      <arg name='parent' type='i'/>"
  "    </signal>"
  "    <signal name='ItemActivationRequested'>"
  "      <arg name='id' type='i'/>"
  "      <arg name='timestamp' type='u'/>"
  "    </signal>"
  "  </interface>"
  "</node>";

typedef struct _NimfxIndicator      NimfxIndicator;
typedef struct _NimfxIndicatorClass NimfxIndicatorClass;

G_DEFINE_AUTOPTR_CLEANUP_FUNC (NimfxIndicator, g_object_unref)

struct _NimfxIndicatorClass
{
  NimfxServiceClass parent_class;
};

struct _NimfxIndicator
{
  NimfxService parent_instance;

  gchar             *id;
  gboolean           active;
  gchar             *engine_id;
  gchar             *icon_name;

  GDBusConnection   *bus;
  GCancellable      *cancellable;
  guint              bus_generation;
  GDBusNodeInfo     *sni_node_info;
  GDBusNodeInfo     *dbusmenu_node_info;
  guint              sni_reg_id;
  guint              dbusmenu_reg_id;
  guint              sni_watcher_id;
  guint              settings_watcher_id;
  guint              xkb_timeout_id;
  gboolean           signals_connected;

  GMenu              *menu;
  NimfxDbusMenuNode  *menu_tree;
  GHashTable         *menu_id_map;
  guint32             menu_revision;
};

GType nimfx_indicator_get_type (void) G_GNUC_CONST;

G_DEFINE_DYNAMIC_TYPE (NimfxIndicator, nimfx_indicator, NIMFX_TYPE_SERVICE);

static void
nimfx_indicator_activate_action (const gchar *action,
                                 const gchar *target)
{
  if (g_strcmp0 (action, "indicator.engine") == 0)
  {
    NimfxServer *server = nimfx_server_get_default ();
    gchar       *engine_id = NULL;
    gchar       *method_id = NULL;

    if (server == NULL ||
        !nimfx_indicator_parse_engine_method (target, &engine_id, &method_id))
      return;

    if (method_id == NULL)
      nimfx_server_change_engine_by_id (server, engine_id);
    else
      nimfx_server_change_engine (server, engine_id, method_id);

    g_free (engine_id);
    g_free (method_id);
  }
  else if (g_strcmp0 (action, "indicator.settings") == 0)
  {
    g_spawn_command_line_async ("nimfx-settings-wrapper", NULL);
  }
  else if (g_strcmp0 (action, "indicator.about") == 0)
  {
    g_spawn_command_line_async ("nimfx-settings-wrapper --about", NULL);
  }
}

static void
nimfx_indicator_set_icon (NimfxIndicator *indicator,
                          const gchar    *icon_name)
{
  const gchar *effective = (icon_name != NULL && icon_name[0] != '\0')
                             ? icon_name : "nimfx-focus-out";

  if (g_strcmp0 (indicator->icon_name, effective) == 0)
    return;

  g_free (indicator->icon_name);
  indicator->icon_name = g_strdup (effective);

  if (indicator->bus != NULL && indicator->sni_reg_id != 0)
  {
    g_dbus_connection_emit_signal (indicator->bus,
                                   NULL,
                                   SNI_OBJECT_PATH,
                                   SNI_INTERFACE,
                                   "NewIcon",
                                   NULL,
                                   NULL);
  }
}

static void
on_engine_changed (G_GNUC_UNUSED NimfxServer *server,
                   const gchar               *engine_id,
                   const gchar               *icon_name,
                   NimfxIndicator            *indicator)
{
  g_debug (G_STRLOC ": %s: icon_name: %s", G_STRFUNC, icon_name);

  g_free (indicator->engine_id);
  indicator->engine_id = g_strdup (engine_id);
  nimfx_indicator_set_icon (indicator, icon_name);
}

static void
on_engine_status_changed (G_GNUC_UNUSED NimfxServer *server,
                          const gchar               *engine_id,
                          const gchar               *icon_name,
                          NimfxIndicator            *indicator)
{
  g_debug (G_STRLOC ": %s: icon_name: %s", G_STRFUNC, icon_name);

  if (g_strcmp0 (indicator->engine_id, engine_id) == 0)
    nimfx_indicator_set_icon (indicator, icon_name);
}

static GMenu *
nimfx_indicator_build_section1 (G_GNUC_UNUSED NimfxIndicator *indicator,
                                NimfxServer                  *server)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  gchar **engine_ids;
  guint   i;

  GMenu *section1 = g_menu_new ();
  if (server == NULL)
    return section1;

  engine_ids = nimfx_server_get_loaded_engine_ids (server);

  for (i = 0; engine_ids && engine_ids[i]; i++)
  {
    GMenuItem             *engine_menu = NULL;
    GSettingsSchemaSource *schema_source;
    GSettingsSchema       *schema;
    GSettings             *settings;
    gchar                 *schema_id;
    gchar                 *schema_name;
    GModule               *module;
    gchar                 *module_file;
    gchar                 *path;
    gchar                 *symbol_name;
    gchar                 *p;
    NimfxMethodInfo ** (* get_method_infos) (void);

    schema_id = g_strdup_printf ("org.nimfx.engines.%s", engine_ids[i]);
    schema_source = g_settings_schema_source_get_default ();
    schema = schema_source
               ? g_settings_schema_source_lookup (schema_source, schema_id, TRUE)
               : NULL;
    if (schema == NULL)
    {
      g_warning (G_STRLOC ": %s: missing GSettings schema %s",
                 G_STRFUNC, schema_id);
      g_free (schema_id);
      continue;
    }

    settings = g_settings_new_full (schema, NULL, NULL);
    if (g_settings_schema_has_key (schema, "hidden-schema-name"))
      schema_name = g_settings_get_string (settings, "hidden-schema-name");
    else
      schema_name = g_strdup (engine_ids[i]);
    g_settings_schema_unref (schema);

    module_file = g_strdup_printf ("lib%s.%s", engine_ids[i], G_MODULE_SUFFIX);
    path = g_build_filename (NIMFX_MODULE_DIR, module_file, NULL);
    g_free (module_file);
    module = g_module_open (path, G_MODULE_BIND_LAZY | G_MODULE_BIND_LOCAL);

    symbol_name = g_strdup_printf ("%s_get_method_infos", engine_ids[i]);
    for (p = symbol_name; *p; p++)
      if (*p == '-')
        *p = '_';

    if (module != NULL &&
        g_module_symbol (module, symbol_name, (gpointer *) &get_method_infos))
    {
      NimfxMethodInfo **infos = get_method_infos ();

      if (infos != NULL)
      {
        GMenu *submenu1 = g_menu_new ();
        engine_menu = g_menu_item_new (schema_name, "indicator.engine");
        g_menu_item_set_submenu (engine_menu, G_MENU_MODEL (submenu1));
        nimfx_indicator_populate_method_submenu (submenu1, engine_ids[i],
                                                 infos, gnome_is_running ());
        nimfx_method_info_freev (infos);
        g_object_unref (submenu1);
      }
    }

    if (engine_menu == NULL)
    {
      engine_menu = g_menu_item_new (schema_name, "indicator.engine");
      g_menu_item_set_attribute (engine_menu, G_MENU_ATTRIBUTE_TARGET,
                                 "s", engine_ids[i]);
    }

    g_menu_append_item (section1, engine_menu);

    g_object_unref (engine_menu);
    g_free (symbol_name);
    if (module != NULL)
      g_module_close (module);
    g_free (path);
    g_free (schema_name);
    g_free (schema_id);
    g_object_unref (settings);
  }

  g_strfreev (engine_ids);

  return section1;
}

static void
nimfx_indicator_rebuild_menu_tree (NimfxIndicator *indicator)
{
  GMenu     *section1;
  GMenu     *section2;
  GMenuItem *settings_menu;
  GMenuItem *about_menu;
  GIcon     *settings_icon;
  GIcon     *about_icon;

  g_clear_object (&indicator->menu);
  indicator->menu = g_menu_new ();

  section1 = nimfx_indicator_build_section1 (indicator, nimfx_server_get_default ());
  section2 = g_menu_new ();

  settings_menu = g_menu_item_new (_("Settings"), "indicator.settings");
  about_menu    = g_menu_item_new (_("About"),    "indicator.about");
  settings_icon = g_themed_icon_new ("preferences-system");
  about_icon    = g_themed_icon_new ("help-about");

  g_menu_item_set_icon (settings_menu, settings_icon);
  g_menu_item_set_icon (about_menu, about_icon);
  g_menu_append_item (section2, settings_menu);
  g_menu_append_item (section2, about_menu);

  g_menu_append_section (indicator->menu, NULL, G_MENU_MODEL (section1));
  g_menu_append_section (indicator->menu, NULL, G_MENU_MODEL (section2));

  g_object_unref (section1);
  g_object_unref (section2);
  g_object_unref (settings_icon);
  g_object_unref (about_icon);
  g_object_unref (settings_menu);
  g_object_unref (about_menu);

  g_clear_pointer (&indicator->menu_id_map, g_hash_table_unref);
  g_clear_pointer (&indicator->menu_tree, nimfx_dbus_menu_node_free);
  indicator->menu_tree = nimfx_dbus_menu_build_tree (G_MENU_MODEL (indicator->menu),
                                                     &indicator->menu_id_map);
  indicator->menu_revision++;

  if (indicator->bus != NULL && indicator->dbusmenu_reg_id != 0)
  {
    g_dbus_connection_emit_signal (indicator->bus,
                                   NULL,
                                   DBUSMENU_PATH,
                                   DBUSMENU_IFACE,
                                   "LayoutUpdated",
                                   g_variant_new ("(ui)", indicator->menu_revision, 0),
                                   NULL);
  }
}

static void
nimfx_indicator_activate_xkb_options (void)
{
  GSettingsSchemaSource *schema_source;
  GSettingsSchema       *schema;
  GSettings             *settings;
  gchar                **options;

  if ((gnome_xkb_is_available () && gnome_is_running ()) ||
      g_strcmp0 (g_getenv ("XDG_SESSION_TYPE"), "x11") != 0)
    return;

  schema_source = g_settings_schema_source_get_default ();
  schema = schema_source
             ? g_settings_schema_source_lookup (schema_source,
                                                "org.nimfx.settings", TRUE)
             : NULL;
  if (schema == NULL)
    return;

  settings = g_settings_new_full (schema, NULL, NULL);
  g_settings_schema_unref (schema);

  options = g_settings_get_strv (settings, "xkb-options");
  nimfx_xkb_activate_options_x11 ((const gchar *const *) options);

  g_strfreev (options);
  g_object_unref (settings);
}

static void
sni_handle_method_call (G_GNUC_UNUSED GDBusConnection *connection,
                        G_GNUC_UNUSED const gchar     *sender,
                        G_GNUC_UNUSED const gchar     *object_path,
                        G_GNUC_UNUSED const gchar     *interface_name,
                        const gchar                   *method_name,
                        G_GNUC_UNUSED GVariant        *parameters,
                        GDBusMethodInvocation         *invocation,
                        G_GNUC_UNUSED gpointer         user_data)
{
  if (g_strcmp0 (method_name, "Activate") == 0)
    nimfx_indicator_activate_action ("indicator.settings", NULL);

  g_dbus_method_invocation_return_value (invocation, NULL);
}

static GVariant *
sni_handle_get_property (G_GNUC_UNUSED GDBusConnection *connection,
                         G_GNUC_UNUSED const gchar     *sender,
                         G_GNUC_UNUSED const gchar     *object_path,
                         G_GNUC_UNUSED const gchar     *interface_name,
                         const gchar                   *property_name,
                         G_GNUC_UNUSED GError         **error,
                         gpointer                       user_data)
{
  NimfxIndicator *indicator = user_data;

  if (g_strcmp0 (property_name, "Category") == 0)
    return g_variant_new_string ("ApplicationStatus");
  if (g_strcmp0 (property_name, "Id") == 0)
    return g_variant_new_string ("nimfx-indicator");
  if (g_strcmp0 (property_name, "Title") == 0)
    return g_variant_new_string (_("Nimfx"));
  if (g_strcmp0 (property_name, "Status") == 0)
    return g_variant_new_string ("Active");
  if (g_strcmp0 (property_name, "WindowId") == 0)
    return g_variant_new_uint32 (0);
  if (g_strcmp0 (property_name, "IconName") == 0)
    return g_variant_new_string (indicator->icon_name ? indicator->icon_name : "nimfx-focus-out");
  if (g_strcmp0 (property_name, "OverlayIconName") == 0 ||
      g_strcmp0 (property_name, "AttentionIconName") == 0 ||
      g_strcmp0 (property_name, "AttentionMovieName") == 0)
    return g_variant_new_string ("");
  if (g_strcmp0 (property_name, "IconPixmap") == 0 ||
      g_strcmp0 (property_name, "OverlayIconPixmap") == 0 ||
      g_strcmp0 (property_name, "AttentionIconPixmap") == 0)
    return g_variant_new ("a(iiay)", NULL);
  if (g_strcmp0 (property_name, "ToolTip") == 0)
    return g_variant_new ("(sa(iiay)ss)", "", NULL, _("Nimfx"), "");
  if (g_strcmp0 (property_name, "ItemIsMenu") == 0)
    return g_variant_new_boolean (TRUE);
  if (g_strcmp0 (property_name, "Menu") == 0)
    return g_variant_new_object_path (DBUSMENU_PATH);

  return NULL;
}

static const GDBusInterfaceVTable sni_vtable = {
  .method_call  = sni_handle_method_call,
  .get_property = sni_handle_get_property,
  .set_property = NULL,
};

static void
dbusmenu_handle_method_call (G_GNUC_UNUSED GDBusConnection *connection,
                             G_GNUC_UNUSED const gchar     *sender,
                             G_GNUC_UNUSED const gchar     *object_path,
                             G_GNUC_UNUSED const gchar     *interface_name,
                             const gchar                   *method_name,
                             GVariant                      *parameters,
                             GDBusMethodInvocation         *invocation,
                             gpointer                       user_data)
{
  NimfxIndicator *indicator = user_data;

  if (indicator->menu_tree == NULL)
    nimfx_indicator_rebuild_menu_tree (indicator);

  if (g_strcmp0 (method_name, "GetLayout") == 0)
  {
    gint32        parent_id = 0;
    gint32        recursion_depth = -1;
    const gchar **prop_names = NULL;
    NimfxDbusMenuNode *node;

    g_variant_get (parameters, "(ii^a&s)", &parent_id, &recursion_depth, &prop_names);
    node = g_hash_table_lookup (indicator->menu_id_map, GINT_TO_POINTER (parent_id));
    if (node == NULL)
    {
      g_free (prop_names);
      g_dbus_method_invocation_return_error (invocation, G_DBUS_ERROR,
                                             G_DBUS_ERROR_INVALID_ARGS,
                                             "Unknown menu item %d", parent_id);
      return;
    }

    GVariant *layout = nimfx_dbus_menu_node_layout_variant (node, recursion_depth,
                                                            (const gchar *const *) prop_names);
    g_free (prop_names);
    g_dbus_method_invocation_return_value (invocation,
                                           g_variant_new ("(u@(ia{sv}av))",
                                                          indicator->menu_revision,
                                                          layout));
  }
  else if (g_strcmp0 (method_name, "GetGroupProperties") == 0)
  {
    GVariantIter  *ids_iter = NULL;
    const gchar  **prop_names = NULL;
    gint32         id;
    GVariantBuilder out;

    g_variant_get (parameters, "(ai^a&s)", &ids_iter, &prop_names);
    g_variant_builder_init (&out, G_VARIANT_TYPE ("a(ia{sv})"));
    while (g_variant_iter_loop (ids_iter, "i", &id))
    {
      NimfxDbusMenuNode *node = g_hash_table_lookup (indicator->menu_id_map,
                                                     GINT_TO_POINTER (id));
      if (node != NULL)
        g_variant_builder_add (&out, "(i@a{sv})", id,
                               nimfx_dbus_menu_node_props_variant (node,
                                                                   (const gchar *const *) prop_names));
    }
    g_variant_iter_free (ids_iter);
    g_free (prop_names);
    g_dbus_method_invocation_return_value (invocation,
                                           g_variant_new ("(@a(ia{sv}))",
                                                          g_variant_builder_end (&out)));
  }
  else if (g_strcmp0 (method_name, "GetProperty") == 0)
  {
    gint32       id = 0;
    const gchar *name = NULL;
    NimfxDbusMenuNode *node;
    const gchar *only[] = { NULL, NULL };

    g_variant_get (parameters, "(i&s)", &id, &name);
    node = g_hash_table_lookup (indicator->menu_id_map, GINT_TO_POINTER (id));
    only[0] = name;
    if (node != NULL)
    {
      g_autoptr(GVariant) dict = g_variant_ref_sink (
        nimfx_dbus_menu_node_props_variant (node, only));
      g_autoptr(GVariant) val = g_variant_lookup_value (dict, name, NULL);
      if (val != NULL)
      {
        g_dbus_method_invocation_return_value (invocation,
                                               g_variant_new ("(v)", val));
        return;
      }
    }
    g_dbus_method_invocation_return_error (invocation, G_DBUS_ERROR,
                                           G_DBUS_ERROR_INVALID_ARGS,
                                           "Unknown property '%s' on item %d",
                                           name ? name : "", id);
  }
  else if (g_strcmp0 (method_name, "Event") == 0)
  {
    gint32       id = 0;
    const gchar *event_id = NULL;
    g_autoptr(GVariant) data = NULL;
    guint32      timestamp = 0;

    g_variant_get (parameters, "(i&svu)", &id, &event_id, &data, &timestamp);
    if (g_strcmp0 (event_id, "clicked") == 0)
    {
      NimfxDbusMenuNode *node = g_hash_table_lookup (indicator->menu_id_map,
                                                     GINT_TO_POINTER (id));
      if (node != NULL && node->action != NULL)
        nimfx_indicator_activate_action (node->action, node->target);
    }
    g_dbus_method_invocation_return_value (invocation, NULL);
  }
  else if (g_strcmp0 (method_name, "EventGroup") == 0)
  {
    typedef struct { gchar *action; gchar *target; } QueuedAction;
    GVariantIter *iter = NULL;
    gint32        id;
    const gchar  *event_id;
    GVariant     *data;
    guint32       timestamp;
    GVariantBuilder errors;
    GPtrArray    *queued = g_ptr_array_new ();

    g_variant_get (parameters, "(a(isvu))", &iter);
    g_variant_builder_init (&errors, G_VARIANT_TYPE ("ai"));
    /* Resolve every event before running actions, which may rebuild menu_id_map. */
    while (g_variant_iter_loop (iter, "(i&svu)", &id, &event_id, &data, &timestamp))
    {
      NimfxDbusMenuNode *node = g_hash_table_lookup (indicator->menu_id_map,
                                                     GINT_TO_POINTER (id));
      if (node == NULL)
      {
        g_variant_builder_add (&errors, "i", id);
      }
      else if (g_strcmp0 (event_id, "clicked") == 0 && node->action != NULL)
      {
        QueuedAction *qa = g_new0 (QueuedAction, 1);
        qa->action = g_strdup (node->action);
        qa->target = g_strdup (node->target);
        g_ptr_array_add (queued, qa);
      }
    }
    g_variant_iter_free (iter);

    for (guint i = 0; i < queued->len; i++)
    {
      QueuedAction *qa = g_ptr_array_index (queued, i);
      nimfx_indicator_activate_action (qa->action, qa->target);
      g_free (qa->action);
      g_free (qa->target);
      g_free (qa);
    }
    g_ptr_array_unref (queued);

    g_dbus_method_invocation_return_value (invocation,
                                           g_variant_new ("(@ai)",
                                                          g_variant_builder_end (&errors)));
  }
  else if (g_strcmp0 (method_name, "AboutToShow") == 0)
  {
    g_dbus_method_invocation_return_value (invocation, g_variant_new ("(b)", FALSE));
  }
  else if (g_strcmp0 (method_name, "AboutToShowGroup") == 0)
  {
    g_dbus_method_invocation_return_value (invocation,
                                           g_variant_new ("(aiai)", NULL, NULL));
  }
  else
  {
    g_dbus_method_invocation_return_value (invocation, NULL);
  }
}

static GVariant *
dbusmenu_handle_get_property (G_GNUC_UNUSED GDBusConnection *connection,
                              G_GNUC_UNUSED const gchar     *sender,
                              G_GNUC_UNUSED const gchar     *object_path,
                              G_GNUC_UNUSED const gchar     *interface_name,
                              const gchar                   *property_name,
                              G_GNUC_UNUSED GError         **error,
                              G_GNUC_UNUSED gpointer         user_data)
{
  if (g_strcmp0 (property_name, "Version") == 0)
    return g_variant_new_uint32 (3);
  if (g_strcmp0 (property_name, "TextDirection") == 0)
    return g_variant_new_string ("ltr");
  if (g_strcmp0 (property_name, "Status") == 0)
    return g_variant_new_string ("normal");
  if (g_strcmp0 (property_name, "IconThemePath") == 0)
    return g_variant_new ("as", NULL);

  return NULL;
}

static const GDBusInterfaceVTable dbusmenu_vtable = {
  .method_call  = dbusmenu_handle_method_call,
  .get_property = dbusmenu_handle_get_property,
  .set_property = NULL,
};

static void
on_sni_watcher_appeared (GDBusConnection          *connection,
                         G_GNUC_UNUSED const gchar *name,
                         G_GNUC_UNUSED const gchar *name_owner,
                         gpointer                   user_data)
{
  NimfxIndicator *indicator = user_data;
  const gchar    *unique_name = g_dbus_connection_get_unique_name (connection);

  if (unique_name == NULL)
    return;

  g_dbus_connection_call (connection,
                          SNI_WATCHER_BUS,
                          SNI_WATCHER_PATH,
                          SNI_WATCHER_IFACE,
                          "RegisterStatusNotifierItem",
                          g_variant_new ("(s)", unique_name),
                          NULL,
                          G_DBUS_CALL_FLAGS_NONE,
                          -1,
                          indicator->cancellable,
                          NULL,
                          NULL);
}

typedef struct
{
  NimfxIndicator *indicator;
  guint           generation;
} BusGetRequest;

static void
on_bus_ready (G_GNUC_UNUSED GObject *source_object,
              GAsyncResult          *res,
              gpointer               user_data)
{
  BusGetRequest            *req = user_data;
  g_autoptr(NimfxIndicator) indicator = req->indicator;
  guint                     generation = req->generation;
  g_autoptr(GError)         error = NULL;
  GDBusConnection          *bus;

  g_free (req);
  bus = g_bus_get_finish (res, &error);

  if (bus == NULL)
  {
    if (!g_error_matches (error, G_IO_ERROR, G_IO_ERROR_CANCELLED))
      g_debug (G_STRLOC ": %s: session bus unavailable: %s", G_STRFUNC,
               error ? error->message : "unknown");
    return;
  }

  if (!indicator->active || generation != indicator->bus_generation ||
      indicator->bus != NULL)
  {
    g_object_unref (bus);
    return;
  }

  indicator->bus = bus;
  indicator->sni_node_info = g_dbus_node_info_new_for_xml (sni_introspection_xml, NULL);
  indicator->dbusmenu_node_info = g_dbus_node_info_new_for_xml (dbusmenu_introspection_xml, NULL);

  nimfx_indicator_rebuild_menu_tree (indicator);

  indicator->sni_reg_id = g_dbus_connection_register_object (
    indicator->bus,
    SNI_OBJECT_PATH,
    indicator->sni_node_info->interfaces[0],
    &sni_vtable,
    indicator,
    NULL,
    &error);
  if (error != NULL)
  {
    g_warning (G_STRLOC ": %s: failed to register SNI: %s", G_STRFUNC, error->message);
    g_clear_error (&error);
  }

  indicator->dbusmenu_reg_id = g_dbus_connection_register_object (
    indicator->bus,
    DBUSMENU_PATH,
    indicator->dbusmenu_node_info->interfaces[0],
    &dbusmenu_vtable,
    indicator,
    NULL,
    &error);
  if (error != NULL)
  {
    g_warning (G_STRLOC ": %s: failed to register dbusmenu: %s", G_STRFUNC, error->message);
    g_clear_error (&error);
  }

  indicator->sni_watcher_id = g_bus_watch_name_on_connection (
    indicator->bus,
    SNI_WATCHER_BUS,
    G_BUS_NAME_WATCHER_FLAGS_NONE,
    on_sni_watcher_appeared,
    NULL,
    indicator,
    NULL);
}

static void
on_settings_name_appeared (G_GNUC_UNUSED GDBusConnection *connection,
                           G_GNUC_UNUSED const gchar     *name,
                           G_GNUC_UNUSED const gchar     *name_owner,
                           gpointer                       user_data)
{
  NimfxIndicator *indicator = user_data;

  if (indicator->xkb_timeout_id != 0)
  {
    g_source_remove (indicator->xkb_timeout_id);
    indicator->xkb_timeout_id = 0;
  }

  if (indicator->settings_watcher_id != 0)
  {
    g_bus_unwatch_name (indicator->settings_watcher_id);
    indicator->settings_watcher_id = 0;
  }

  nimfx_indicator_activate_xkb_options ();
}

static gboolean
on_xkb_timeout (gpointer user_data)
{
  NimfxIndicator *indicator = user_data;

  if (indicator->settings_watcher_id != 0)
  {
    g_bus_unwatch_name (indicator->settings_watcher_id);
    indicator->settings_watcher_id = 0;
  }

  indicator->xkb_timeout_id = 0;
  nimfx_indicator_activate_xkb_options ();

  return G_SOURCE_REMOVE;
}

const gchar *
nimfx_indicator_get_id (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (NIMFX_IS_SERVICE (service), NULL);

  return NIMFX_INDICATOR (service)->id;
}

static gboolean
nimfx_indicator_is_active (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return NIMFX_INDICATOR (service)->active;
}

static void
on_engine_list_changed (G_GNUC_UNUSED NimfxServer *server,
                        G_GNUC_UNUSED const gchar *engine_id,
                        NimfxIndicator            *indicator)
{
  nimfx_indicator_rebuild_menu_tree (indicator);
}

static gboolean
nimfx_indicator_start (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxIndicator *indicator = NIMFX_INDICATOR (service);
  NimfxServer    *server = nimfx_server_get_default ();

  if (indicator->active)
    return TRUE;

  indicator->active = TRUE;
  indicator->bus_generation++;
  indicator->cancellable = g_cancellable_new ();

  if (server != NULL && !indicator->signals_connected)
  {
    g_signal_connect (server, "engine-changed",
                      G_CALLBACK (on_engine_changed), indicator);
    g_signal_connect (server, "engine-status-changed",
                      G_CALLBACK (on_engine_status_changed), indicator);
    g_signal_connect (server, "engine-loaded",
                      G_CALLBACK (on_engine_list_changed), indicator);
    g_signal_connect (server, "engine-unloaded",
                      G_CALLBACK (on_engine_list_changed), indicator);
    indicator->signals_connected = TRUE;
  }

  BusGetRequest *req = g_new0 (BusGetRequest, 1);
  req->indicator = g_object_ref (indicator);
  req->generation = indicator->bus_generation;
  g_bus_get (G_BUS_TYPE_SESSION, indicator->cancellable, on_bus_ready, req);

  indicator->settings_watcher_id = g_bus_watch_name (G_BUS_TYPE_SESSION,
                                                     "org.nimfx.settings",
                                                     G_BUS_NAME_WATCHER_FLAGS_NONE,
                                                     on_settings_name_appeared, NULL,
                                                     indicator, NULL);
  indicator->xkb_timeout_id = g_timeout_add_seconds (3, on_xkb_timeout, indicator);

  return TRUE;
}

static void
nimfx_indicator_stop (NimfxService *service)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxIndicator *indicator = NIMFX_INDICATOR (service);
  NimfxServer    *server = nimfx_server_get_default ();

  if (!indicator->active)
    return;

  indicator->active = FALSE;
  indicator->bus_generation++;

  if (indicator->cancellable != NULL)
  {
    g_cancellable_cancel (indicator->cancellable);
    g_clear_object (&indicator->cancellable);
  }

  if (indicator->settings_watcher_id != 0)
  {
    g_bus_unwatch_name (indicator->settings_watcher_id);
    indicator->settings_watcher_id = 0;
  }

  if (indicator->xkb_timeout_id != 0)
  {
    g_source_remove (indicator->xkb_timeout_id);
    indicator->xkb_timeout_id = 0;
  }

  if (indicator->sni_watcher_id != 0)
  {
    g_bus_unwatch_name (indicator->sni_watcher_id);
    indicator->sni_watcher_id = 0;
  }

  if (indicator->signals_connected && server != NULL)
  {
    g_signal_handlers_disconnect_by_data (server, indicator);
    indicator->signals_connected = FALSE;
  }

  if (indicator->bus != NULL)
  {
    if (indicator->sni_reg_id != 0)
    {
      g_dbus_connection_unregister_object (indicator->bus, indicator->sni_reg_id);
      indicator->sni_reg_id = 0;
    }
    if (indicator->dbusmenu_reg_id != 0)
    {
      g_dbus_connection_unregister_object (indicator->bus, indicator->dbusmenu_reg_id);
      indicator->dbusmenu_reg_id = 0;
    }
    g_clear_object (&indicator->bus);
  }

  g_clear_pointer (&indicator->sni_node_info, g_dbus_node_info_unref);
  g_clear_pointer (&indicator->dbusmenu_node_info, g_dbus_node_info_unref);
  g_clear_pointer (&indicator->menu_id_map, g_hash_table_unref);
  g_clear_pointer (&indicator->menu_tree, nimfx_dbus_menu_node_free);
  g_clear_object (&indicator->menu);
}

static void
nimfx_indicator_init (NimfxIndicator *indicator)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  indicator->id = g_strdup ("nimfx-indicator");
  indicator->icon_name = g_strdup ("nimfx-focus-out");
}

static void
nimfx_indicator_finalize (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxIndicator *indicator = NIMFX_INDICATOR (object);

  if (indicator->active)
    nimfx_indicator_stop (NIMFX_SERVICE (indicator));

  g_free (indicator->engine_id);
  g_free (indicator->icon_name);
  g_free (indicator->id);

  G_OBJECT_CLASS (nimfx_indicator_parent_class)->finalize (object);
}

static void
nimfx_indicator_class_init (NimfxIndicatorClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GObjectClass      *object_class  = G_OBJECT_CLASS (class);
  NimfxServiceClass *service_class = NIMFX_SERVICE_CLASS (class);

  service_class->get_id    = nimfx_indicator_get_id;
  service_class->start     = nimfx_indicator_start;
  service_class->stop      = nimfx_indicator_stop;
  service_class->is_active = nimfx_indicator_is_active;

  object_class->finalize = nimfx_indicator_finalize;
}

static void
nimfx_indicator_class_finalize (G_GNUC_UNUSED NimfxIndicatorClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

void
module_register_type (GTypeModule *type_module)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  nimfx_indicator_register_type (type_module);
}

GType
module_get_type ()
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return nimfx_indicator_get_type ();
}
