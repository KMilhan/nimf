/* Injects input into a Wayland session and stays connected between commands.
 *
 * wlroots compositors take it through virtual-keyboard-v1 and
 * wlr-virtual-pointer-v1, and KWin takes it through its fake-input protocol.
 *
 * Commands on stdin, one per line, each answered with "ok":
 *   down CODE | up CODE | tap CODE...   evdev key codes
 *   click X Y WIDTH HEIGHT              left button, in output coordinates */
#define _GNU_SOURCE
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#include <wayland-client.h>
#include <xkbcommon/xkbcommon.h>
#include "fake-input-client-protocol.h"
#include "virtual-keyboard-unstable-v1-client-protocol.h"
#include "wlr-virtual-pointer-unstable-v1-client-protocol.h"

#define BTN_LEFT 0x110

static struct wl_display                        *display;
static struct wl_seat                           *seat;
static struct zwp_virtual_keyboard_manager_v1   *keyboard_manager;
static struct zwp_virtual_keyboard_v1           *keyboard;
static struct zwlr_virtual_pointer_manager_v1   *pointer_manager;
static struct zwlr_virtual_pointer_v1           *pointer;
static struct org_kde_kwin_fake_input           *fake_input;
static struct xkb_state                         *state;

static void
die (const char *message)
{
  fprintf (stderr, "nimfx-inject: %s\n", message);
  exit (1);
}

static uint32_t
now (void)
{
  struct timespec ts;

  clock_gettime (CLOCK_MONOTONIC, &ts);
  return (uint32_t) (ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}

static void
settle (unsigned int milliseconds)
{
  if (wl_display_roundtrip (display) < 0)
    die ("lost the compositor");
  usleep (milliseconds * 1000);
}

static void
on_global (void *data, struct wl_registry *registry, uint32_t name,
           const char *interface, uint32_t version)
{
  (void) data;
  if (!strcmp (interface, wl_seat_interface.name) && seat == NULL)
    seat = wl_registry_bind (registry, name, &wl_seat_interface, 1);
  else if (!strcmp (interface, zwp_virtual_keyboard_manager_v1_interface.name))
    keyboard_manager = wl_registry_bind (registry, name,
                                         &zwp_virtual_keyboard_manager_v1_interface, 1);
  else if (!strcmp (interface, zwlr_virtual_pointer_manager_v1_interface.name))
    pointer_manager = wl_registry_bind (registry, name,
                                        &zwlr_virtual_pointer_manager_v1_interface, 1);
  else if (!strcmp (interface, org_kde_kwin_fake_input_interface.name) && version >= 4)
    fake_input = wl_registry_bind (registry, name,
                                   &org_kde_kwin_fake_input_interface, 4);
}

static void
on_global_remove (void *data, struct wl_registry *registry, uint32_t name)
{
  (void) data;
  (void) registry;
  (void) name;
}

static const struct wl_registry_listener registry_listener = {
  on_global, on_global_remove
};

static void
send_keymap (void)
{
  struct xkb_context *context = xkb_context_new (XKB_CONTEXT_NO_FLAGS);
  struct xkb_rule_names names = { .layout = "us" };
  struct xkb_keymap  *keymap = xkb_keymap_new_from_names (context, &names,
                                                          XKB_KEYMAP_COMPILE_NO_FLAGS);
  char   *text = xkb_keymap_get_as_string (keymap, XKB_KEYMAP_FORMAT_TEXT_V1);
  size_t  size = strlen (text) + 1;
  int     fd = memfd_create ("nimfx-inject-keymap", MFD_CLOEXEC);

  if (fd < 0 || write (fd, text, size) != (ssize_t) size)
    die ("cannot write the keymap");
  zwp_virtual_keyboard_v1_keymap (keyboard, WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1,
                                  fd, (uint32_t) size);
  wl_display_roundtrip (display);
  close (fd);
  free (text);
  state = xkb_state_new (keymap);
  xkb_keymap_unref (keymap);
  xkb_context_unref (context);
}

static void
send_key (uint32_t code, uint32_t pressed)
{
  if (fake_input != NULL)
  {
    org_kde_kwin_fake_input_keyboard_key (fake_input, code, pressed);
  }
  else
  {
    zwp_virtual_keyboard_v1_key (keyboard, now (), code, pressed);
    /* A virtual keyboard has to report its modifiers itself. */
    if (xkb_state_update_key (state, code + 8, pressed ? XKB_KEY_DOWN : XKB_KEY_UP))
      zwp_virtual_keyboard_v1_modifiers (
        keyboard,
        xkb_state_serialize_mods (state, XKB_STATE_MODS_DEPRESSED),
        xkb_state_serialize_mods (state, XKB_STATE_MODS_LATCHED),
        xkb_state_serialize_mods (state, XKB_STATE_MODS_LOCKED),
        xkb_state_serialize_layout (state, XKB_STATE_LAYOUT_EFFECTIVE));
  }
  settle (0);
}

static void
send_click (int x, int y, int width, int height)
{
  if (fake_input != NULL)
  {
    org_kde_kwin_fake_input_pointer_motion_absolute (fake_input, wl_fixed_from_int (x),
                                                     wl_fixed_from_int (y));
    settle (100);
    org_kde_kwin_fake_input_button (fake_input, BTN_LEFT, 1);
    settle (50);
    org_kde_kwin_fake_input_button (fake_input, BTN_LEFT, 0);
  }
  else
  {
    if (pointer == NULL)
      die ("no virtual pointer");
    zwlr_virtual_pointer_v1_motion_absolute (pointer, now (), (uint32_t) x, (uint32_t) y,
                                             (uint32_t) width, (uint32_t) height);
    zwlr_virtual_pointer_v1_frame (pointer);
    settle (100);
    zwlr_virtual_pointer_v1_button (pointer, now (), BTN_LEFT, 1);
    zwlr_virtual_pointer_v1_frame (pointer);
    settle (50);
    zwlr_virtual_pointer_v1_button (pointer, now (), BTN_LEFT, 0);
    zwlr_virtual_pointer_v1_frame (pointer);
  }
  settle (0);
}

int
main (void)
{
  char   *line = NULL;
  size_t  capacity = 0;

  display = wl_display_connect (NULL);
  if (display == NULL)
    die ("cannot connect to the compositor");

  wl_registry_add_listener (wl_display_get_registry (display), &registry_listener, NULL);
  wl_display_roundtrip (display);

  if (fake_input != NULL)
  {
    org_kde_kwin_fake_input_authenticate (fake_input, "nimfx", "regression test");
  }
  else if (keyboard_manager != NULL && seat != NULL)
  {
    keyboard = zwp_virtual_keyboard_manager_v1_create_virtual_keyboard (keyboard_manager, seat);
    send_keymap ();
    if (pointer_manager != NULL)
      pointer = zwlr_virtual_pointer_manager_v1_create_virtual_pointer (pointer_manager, seat);
  }
  else
  {
    die ("the compositor offers no input injection");
  }

  settle (0);
  puts ("ok");
  fflush (stdout);

  while (getline (&line, &capacity, stdin) > 0)
  {
    char *save = NULL;
    char *word = strtok_r (line, " \n", &save);
    int   x, y, width, height;

    if (word == NULL)
      continue;

    if (!strcmp (word, "click") &&
        sscanf (save, "%d %d %d %d", &x, &y, &width, &height) == 4)
    {
      send_click (x, y, width, height);
    }
    else if (!strcmp (word, "down") || !strcmp (word, "up") || !strcmp (word, "tap"))
    {
      const char *action = word;

      while ((word = strtok_r (NULL, " \n", &save)) != NULL)
      {
        uint32_t code = (uint32_t) strtoul (word, NULL, 10);

        if (strcmp (action, "up"))
          send_key (code, 1);
        if (!strcmp (action, "tap"))
          settle (30);
        if (strcmp (action, "down"))
          send_key (code, 0);
        if (!strcmp (action, "tap"))
          settle (60);
      }
    }
    else
    {
      die ("unknown command");
    }

    puts ("ok");
    fflush (stdout);
  }

  free (line);
  xkb_state_unref (state);
  wl_display_disconnect (display);
  return 0;
}
