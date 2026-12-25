/* A GTK3 entry that logs what an input method does to it.
 *
 * With PROBE_PASSWORD=purpose or PROBE_PASSWORD=hidden, the entry takes a
 * password and a plain entry follows it. "hidden" only hides the text, and F2
 * shows it. */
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

static gboolean
on_key_pressed (GtkWidget *entry, GdkEventKey *event, gpointer data)
{
  (void) data;
  if (event->keyval == GDK_KEY_F2)
    gtk_entry_set_visibility (GTK_ENTRY (entry), TRUE);
  return FALSE;
}

static GtkWidget *
add_entry (GtkWidget *box)
{
  GtkWidget *entry = gtk_entry_new ();

  gtk_container_add (GTK_CONTAINER (box), entry);
  g_signal_connect (entry, "changed", G_CALLBACK (on_changed), NULL);
  g_signal_connect (entry, "preedit-changed", G_CALLBACK (on_preedit_changed), NULL);
  g_signal_connect (entry, "key-press-event", G_CALLBACK (on_key_pressed), NULL);
  return entry;
}

int
main (int argc, char **argv)
{
  const char *password = g_getenv ("PROBE_PASSWORD");
  GtkWidget  *window;
  GtkWidget  *box;
  GtkWidget  *entry;

  gtk_init (&argc, &argv);
  setvbuf (stdout, NULL, _IOLBF, 0);

  window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
  box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  entry = add_entry (box);
  if (password != NULL)
  {
    if (g_str_equal (password, "purpose"))
      gtk_entry_set_input_purpose (GTK_ENTRY (entry), GTK_INPUT_PURPOSE_PASSWORD);
    else
      gtk_entry_set_visibility (GTK_ENTRY (entry), FALSE);
    add_entry (box);
  }
  gtk_window_set_title (GTK_WINDOW (window), "nimfx-entry-probe");
  gtk_window_set_default_size (GTK_WINDOW (window), 400, 100);
  gtk_container_add (GTK_CONTAINER (window), box);

  g_signal_connect (window, "destroy", G_CALLBACK (gtk_main_quit), NULL);
  g_signal_connect (window, "notify::is-active", G_CALLBACK (on_active_changed), NULL);

  gtk_widget_show_all (window);
  gtk_main ();
  return 0;
}
