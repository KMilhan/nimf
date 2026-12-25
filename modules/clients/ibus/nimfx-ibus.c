#include <ibus.h>
#include <nimfx.h>
#include "nimfx-ibus-preedit.h"

typedef struct
{
  IBusEngine parent;
  NimfxIM *im;
} NimfxIBusEngine;

typedef IBusEngineClass NimfxIBusEngineClass;

G_DEFINE_TYPE (NimfxIBusEngine, nimfx_ibus_engine, IBUS_TYPE_ENGINE)

static void
commit (NimfxIM *im, const gchar *text, IBusEngine *engine)
{
  (void) im;
  ibus_engine_commit_text (engine, ibus_text_new_from_string (text));
}

static void
preedit_changed (NimfxIM *im, IBusEngine *engine)
{
  g_autofree gchar *text = NULL;
  NimfxPreeditAttr **attrs = NULL;
  gint cursor = 0;
  guint cursor_pos = 0;
  nimfx_im_get_preedit_string (im, &text, &attrs, &cursor);
  IBusText *preedit = nimfx_ibus_build_preedit_text (text, attrs, cursor,
                                                     &cursor_pos);
  ibus_engine_update_preedit_text (engine, preedit, cursor_pos,
                                   text != NULL && *text != '\0');
  nimfx_preedit_attr_freev (attrs);
}

static void
preedit_end (NimfxIM *im, IBusEngine *engine)
{
  (void) im;
  ibus_engine_hide_preedit_text (engine);
}

static gboolean
retrieve_surrounding (NimfxIM *im, IBusEngine *engine)
{
  if (!(engine->client_capabilities & IBUS_CAP_SURROUNDING_TEXT))
    return FALSE;

  IBusText *text = NULL;
  guint cursor = 0, anchor = 0;
  ibus_engine_get_surrounding_text (engine, &text, &cursor, &anchor);
  if (!text)
    return FALSE;

  nimfx_im_set_surrounding (im, ibus_text_get_text (text), -1, cursor);
  return TRUE;
}

static gboolean
delete_surrounding (NimfxIM *im, gint offset, gint count, IBusEngine *engine)
{
  (void) im;
  if (!(engine->client_capabilities & IBUS_CAP_SURROUNDING_TEXT) || count < 0)
    return FALSE;

  ibus_engine_delete_surrounding_text (engine, offset, count);
  return TRUE;
}

static gboolean
process_key_event (IBusEngine *engine, guint keyval, guint keycode, guint state)
{
  NimfxIBusEngine *self = (NimfxIBusEngine *) engine;
  NimfxEvent event = {
    .key = {
      .type = (state & IBUS_RELEASE_MASK) ? NIMFX_EVENT_KEY_RELEASE : NIMFX_EVENT_KEY_PRESS,
      .state = state & NIMFX_MODIFIER_MASK,
      .keyval = keyval,
      .hardware_keycode = keycode + 8
    }
  };
  return nimfx_im_filter_event (self->im, &event);
}

static void
enable (IBusEngine *engine)
{
  ibus_engine_get_surrounding_text (engine, NULL, NULL, NULL);
}

static void
focus_in (IBusEngine *engine)
{
  nimfx_im_focus_in (((NimfxIBusEngine *) engine)->im);
}

static void
focus_out (IBusEngine *engine)
{
  nimfx_im_focus_out (((NimfxIBusEngine *) engine)->im);
}

static void
reset (IBusEngine *engine)
{
  nimfx_im_reset (((NimfxIBusEngine *) engine)->im);
}

/* Mutter sends global stage coordinates, which Nimfx windows use as root
 * coordinates. Surface-relative locations cannot be placed, so the
 * set_cursor_location_relative vfunc stays unhandled. */
static void
set_cursor_location (IBusEngine *engine, gint x, gint y, gint w, gint h)
{
  NimfxRectangle area = { x, y, w, h };
  nimfx_im_set_cursor_location (((NimfxIBusEngine *) engine)->im, &area);
}

/* Without client preedit support, Nimfx shows its own preedit window. */
static void
set_capabilities (IBusEngine *engine, guint caps)
{
  nimfx_im_set_use_preedit (((NimfxIBusEngine *) engine)->im,
                            (caps & IBUS_CAP_PREEDIT_TEXT) != 0);
}

static void
set_content_type (IBusEngine *engine, guint purpose, guint hints)
{
  gboolean password = purpose == IBUS_INPUT_PURPOSE_PASSWORD ||
                      purpose == IBUS_INPUT_PURPOSE_PIN;
#if IBUS_CHECK_VERSION (1, 5, 34)
  password = password || (hints & IBUS_INPUT_HINT_HIDDEN_TEXT) != 0;
#else
  (void) hints;
#endif
  nimfx_im_set_password_mode (((NimfxIBusEngine *) engine)->im, password);
}

static void
dispose (GObject *object)
{
  NimfxIBusEngine *self = (NimfxIBusEngine *) object;
  nimfx_ibus_clear_im (&self->im, self);
  G_OBJECT_CLASS (nimfx_ibus_engine_parent_class)->dispose (object);
}

static void
nimfx_ibus_engine_class_init (NimfxIBusEngineClass *klass)
{
  G_OBJECT_CLASS (klass)->dispose = dispose;
  klass->process_key_event = process_key_event;
  klass->enable = enable;
  klass->focus_in = focus_in;
  klass->focus_out = focus_out;
  klass->reset = reset;
  klass->set_cursor_location = set_cursor_location;
  klass->set_capabilities = set_capabilities;
  klass->set_content_type = set_content_type;
}

static void
nimfx_ibus_engine_init (NimfxIBusEngine *self)
{
  self->im = nimfx_im_new ();
  g_signal_connect (self->im, "commit", G_CALLBACK (commit), self);
  g_signal_connect (self->im, "preedit-changed", G_CALLBACK (preedit_changed), self);
  g_signal_connect (self->im, "preedit-end", G_CALLBACK (preedit_end), self);
  g_signal_connect (self->im, "retrieve-surrounding", G_CALLBACK (retrieve_surrounding), self);
  g_signal_connect (self->im, "delete-surrounding", G_CALLBACK (delete_surrounding), self);
}

static void
bus_disconnected (IBusBus *bus, gpointer data)
{
  (void) bus;
  (void) data;
  ibus_quit ();
}

G_DEFINE_AUTOPTR_CLEANUP_FUNC (IBusBus, g_object_unref)
G_DEFINE_AUTOPTR_CLEANUP_FUNC (IBusFactory, g_object_unref)

int
main (void)
{
  ibus_init ();
  g_autoptr(IBusBus) bus = ibus_bus_new ();
  if (!ibus_bus_is_connected (bus))
    return 1;

  g_autoptr(IBusFactory) factory = ibus_factory_new (ibus_bus_get_connection (bus));
  ibus_factory_add_engine (factory, "nimfx", nimfx_ibus_engine_get_type ());
  if (ibus_bus_request_name (bus, "org.freedesktop.IBus.Nimfx", 0) != 1)
    return 1;

  g_signal_connect (bus, "disconnected", G_CALLBACK (bus_disconnected), NULL);
  ibus_main ();
  return 0;
}
