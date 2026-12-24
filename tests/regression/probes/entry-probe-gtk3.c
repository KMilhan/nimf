/* A GTK3 entry that logs what an input method does to it. */
#include <gtk/gtk.h>
#include <stdio.h>

static void
on_changed (GtkEditable *editable, gpointer data)
{
  (void) data;
  printf ("text %s\n", gtk_entry_get_text (GTK_ENTRY (editable)));
}

static void
on_preedit_changed (GtkEntry *entry, const char *preedit, gpointer data)
{
  (void) entry;
  (void) data;
  printf ("preedit %s\n", preedit);
}

static void
on_active_changed (GtkWindow *window, GParamSpec *pspec, gpointer data)
{
  (void) pspec;
  (void) data;
  if (gtk_window_is_active (window))
    printf ("focus entry\n");
}

int
main (int argc, char **argv)
{
  GtkWidget *window;
  GtkWidget *entry;

  gtk_init (&argc, &argv);
  setvbuf (stdout, NULL, _IOLBF, 0);

  window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
  entry = gtk_entry_new ();
  gtk_window_set_title (GTK_WINDOW (window), "nimfx-entry-probe");
  gtk_window_set_default_size (GTK_WINDOW (window), 400, 100);
  gtk_container_add (GTK_CONTAINER (window), entry);

  g_signal_connect (window, "destroy", G_CALLBACK (gtk_main_quit), NULL);
  g_signal_connect (window, "notify::is-active", G_CALLBACK (on_active_changed), NULL);
  g_signal_connect (entry, "changed", G_CALLBACK (on_changed), NULL);
  g_signal_connect (entry, "preedit-changed", G_CALLBACK (on_preedit_changed), NULL);

  gtk_widget_show_all (window);
  gtk_main ();
  return 0;
}
