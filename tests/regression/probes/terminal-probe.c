/* A window with a VTE terminal, for GTK3 and GTK4. It runs the program that the
 * arguments name and logs when the window gets the focus. */
#include <stdio.h>
#include <vte/vte.h>

static void
on_active_changed (GtkWindow *window, GParamSpec *pspec, gpointer data)
{
  (void) pspec;
  (void) data;
  if (gtk_window_is_active (window))
    printf ("focus entry\n");
}

static void
on_spawned (VteTerminal *terminal, GPid pid, GError *error, gpointer data)
{
  (void) terminal;
  (void) pid;
  (void) data;
  if (error != NULL)
    printf ("cannot start the program: %s\n", error->message);
}

int
main (int argc, char **argv)
{
  GtkWidget *window;
  GtkWidget *terminal;

  setvbuf (stdout, NULL, _IOLBF, 0);
  if (argc < 2)
    return 2;

#if GTK_CHECK_VERSION (4, 0, 0)
  gtk_init ();
  window = gtk_window_new ();
#else
  gtk_init (NULL, NULL);
  window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
#endif
  terminal = vte_terminal_new ();
  gtk_window_set_title (GTK_WINDOW (window), "nimfx-entry-probe");
  gtk_window_set_default_size (GTK_WINDOW (window), 400, 200);
  g_signal_connect (window, "notify::is-active", G_CALLBACK (on_active_changed), NULL);
  vte_terminal_spawn_async (VTE_TERMINAL (terminal), VTE_PTY_DEFAULT, NULL,
                            argv + 1, NULL, G_SPAWN_DEFAULT, NULL, NULL, NULL,
                            -1, NULL, on_spawned, NULL);

#if GTK_CHECK_VERSION (4, 0, 0)
  gtk_window_set_child (GTK_WINDOW (window), terminal);
  gtk_window_present (GTK_WINDOW (window));
#else
  gtk_container_add (GTK_CONTAINER (window), terminal);
  gtk_widget_show_all (window);
#endif
  gtk_widget_grab_focus (terminal);

  g_main_loop_run (g_main_loop_new (NULL, FALSE));
  return 0;
}
