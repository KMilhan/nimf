#include <nimfx.h>
#include <gio/gio.h>
#include <gmodule.h>
#include <unistd.h>
#include <signal.h>

static gboolean peer_stopped;

static void
stop_peer_on_commit (NimfxIM *im, const char *text, gpointer data)
{
  g_assert_true (text[0] != '\0');
  pid_t peer = g_ascii_strtoll (g_getenv ("NIMFX_TEST_SERVER_PID"), NULL, 10);
  g_assert_cmpint (peer, >, 1);
  g_assert_cmpint (kill (peer, SIGKILL), ==, 0);
  /* Let the peer close before dispatch sends its COMMIT_REPLY. */
  g_usleep (100000);
  peer_stopped = TRUE;
}

static void
send_key (NimfxIM *im, guint keyval)
{
  NimfxEvent event = { .key = { .type = NIMFX_EVENT_KEY_PRESS,
                              .keyval = keyval } };
  nimfx_im_filter_event (im, &event);
}

static void
compose (NimfxIM *im)
{
  nimfx_im_focus_in (im);
  for (const char *key = "nihongo"; *key; key++)
    send_key (im, *key);
}

static void
release_on_commit (NimfxIM *im, const char *text, NimfxIM **owner)
{
  g_assert_true (im == *owner);
  g_assert_true (text[0] != '\0');
  g_clear_object (owner);
}

static void
drain_settings (void)
{
  g_settings_sync ();
  gint64 until = g_get_monotonic_time () + 250 * G_TIME_SPAN_MILLISECOND;
  do
  {
    while (g_main_context_iteration (NULL, FALSE));
    g_usleep (1000);
  } while (g_get_monotonic_time () < until);
}

static void
check_method_infos (const char *directory)
{
  g_autofree char *path = g_build_filename (directory, "libnimfx-libhangul.so", NULL);
  GModule *module = g_module_open (path, G_MODULE_BIND_LAZY);
  g_assert_nonnull (module);
  NimfxMethodInfo **(*get_infos) (void) = NULL;
  g_assert_true (g_module_symbol (module, "nimfx_libhangul_get_method_infos",
                                  (gpointer *) &get_infos));
  for (guint i = 0; i < 20; i++)
  {
    NimfxMethodInfo **infos = get_infos ();
    g_assert_nonnull (infos[0]);
    for (guint j = 0; infos[j]; j++)
      nimfx_method_info_free (infos[j]);
    g_free (infos);
  }
  g_module_close (module);
}

static gpointer
cycle_contexts (gpointer data)
{
  for (guint i = 0; i < 10; i++)
  {
    NimfxIM *im = nimfx_im_new ();
    nimfx_im_focus_in (im);
    nimfx_im_reset (im);
    nimfx_im_focus_out (im);
    g_object_unref (im);
  }
  g_atomic_int_inc ((gint *) data);
  return NULL;
}

int
main (int argc, char **argv)
{
  g_assert_cmpint (argc, >=, 2);
  if (g_str_equal (argv[1], "methods"))
  {
    g_assert_cmpint (argc, ==, 3);
    check_method_infos (argv[2]);
  }
  else if (g_str_equal (argv[1], "repeat"))
  {
    for (guint i = 0; i < 20; i++)
    {
      NimfxIM *first = nimfx_im_new ();
      NimfxIM *second = nimfx_im_new ();
      compose (first);
      nimfx_im_reset (first);
      g_object_unref (first);
      compose (second);
      nimfx_im_reset (second);
      g_object_unref (second);
    }
  }
  else if (g_str_equal (argv[1], "preedit-toggle"))
  {
    NimfxIM *im = nimfx_im_new ();
    compose (im);
    g_autofree gchar *before = NULL;
    g_autofree gchar *after = NULL;
    nimfx_im_get_preedit_string (im, &before, NULL, NULL);
    g_assert_true (before[0] != '\0');
    nimfx_im_set_use_preedit (im, FALSE);
    nimfx_im_set_use_preedit (im, TRUE);
    nimfx_im_get_preedit_string (im, &after, NULL, NULL);
    g_assert_cmpstr (before, ==, after);
    nimfx_im_reset (im);
    g_object_unref (im);
  }
  else if (g_str_equal (argv[1], "threads"))
  {
    gint finished = 0;
    GThread *workers[3];
    for (guint i = 0; i < G_N_ELEMENTS (workers); i++)
      workers[i] = g_thread_new ("input-context", cycle_contexts, &finished);
    while (g_atomic_int_get (&finished) != G_N_ELEMENTS (workers))
    {
      g_main_context_iteration (NULL, FALSE);
      g_usleep (1000);
    }
    for (guint i = 0; i < G_N_ELEMENTS (workers); i++)
      g_thread_join (workers[i]);
  }
  else if (g_str_equal (argv[1], "reentrant"))
  {
    NimfxIM *owner = nimfx_im_new ();
    g_signal_connect (owner, "commit", G_CALLBACK (release_on_commit), &owner);
    compose (owner);
    send_key (owner, NIMFX_KEY_Return);
    g_assert_null (owner);
  }
  else if (g_str_equal (argv[1], "disconnect"))
  {
    compose (nimfx_im_new ());
    /* Deliberately abandon a live composition to exercise server cancellation. */
    _exit (0);
  }
  else if (g_str_equal (argv[1], "server-disconnect"))
  {
    NimfxIM *im = nimfx_im_new ();
    g_signal_connect (im, "commit", G_CALLBACK (stop_peer_on_commit), NULL);
    compose (im);
    send_key (im, NIMFX_KEY_Return);
    g_assert_true (peer_stopped);
    g_object_unref (im);
    while (g_main_context_iteration (NULL, FALSE));
  }
  else if (g_str_equal (argv[1], "unload"))
  {
    g_autoptr(GSettings) general = g_settings_new ("org.nimfx");
    g_autoptr(GSettings) engine = g_settings_new ("org.nimfx.engines.nimfx-mozc");
    g_autoptr(GSettings) engines = g_settings_new ("org.nimfx.engines");
    for (guint i = 0; i < 2; i++)
    {
      g_settings_set_boolean (general, "use-singleton", FALSE);
      g_settings_set_boolean (engine, "active-engine", TRUE);
      const char *active[] = { "nimfx-system-keyboard", "nimfx-mozc", NULL };
      g_settings_set_strv (general, "hidden-active-engines", active);
      g_settings_set_string (engines, "default-engine", "nimfx-mozc");
      drain_settings ();
      NimfxIM *im = nimfx_im_new ();
      compose (im);
      if (i == 1)
        g_settings_set_boolean (general, "use-singleton", TRUE);
      drain_settings ();
      g_settings_set_boolean (engine, "active-engine", FALSE);
      const char *inactive[] = { "nimfx-system-keyboard", NULL };
      g_settings_set_strv (general, "hidden-active-engines", inactive);
      drain_settings ();
      nimfx_im_reset (im);
      send_key (im, 'a');
      g_object_unref (im);
    }
  }
  else
    g_error ("Unknown lifecycle scenario: %s", argv[1]);
  g_print ("PASS lifecycle %s\n", argv[1]);
  return 0;
}
