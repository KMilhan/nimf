/* A GTK4 entry that logs what an input method does to it.
 *
 * Return moves the focus to a button while the key is still down, which turns
 * the text input off, as a search box or a chat window does.
 *
 * With PROBE_PASSWORD=purpose or PROBE_PASSWORD=hidden, the entry takes a
 * password and a plain entry follows it. "hidden" only hides the text, and F2
 * shows it. */
#include <gtk/gtk.h>
#include <stdio.h>

static GtkWidget *entry;
static GtkWidget *button;

static void
on_changed (GtkEditable *editable, gpointer data)
{
  (void) data;
  printf ("text %s\n", gtk_editable_get_text (editable));
}

static void
on_preedit_changed (GtkText *text, const char *preedit, gpointer data)
{
  (void) text;
  (void) data;
  printf ("preedit %s\n", preedit);
}

static gboolean
on_key_pressed (GtkEventControllerKey *controller, guint keyval, guint keycode,
                GdkModifierType state, gpointer data)
{
  (void) controller;
  (void) keycode;
  (void) state;
  (void) data;
  printf ("down %s\n", gdk_keyval_name (keyval));

  if (keyval == GDK_KEY_Return)
    gtk_widget_grab_focus (button);
  if (keyval == GDK_KEY_F2)
    gtk_entry_set_visibility (GTK_ENTRY (entry), TRUE);

  /* Nothing here may activate the button. */
  return keyval == GDK_KEY_Return;
}

static void
on_key_released (GtkEventControllerKey *controller, guint keyval, guint keycode,
                 GdkModifierType state, gpointer data)
{
  (void) controller;
  (void) keycode;
  (void) state;
  (void) data;
  printf ("up %s\n", gdk_keyval_name (keyval));
}

static void
on_focus_changed (GtkWindow *window, GParamSpec *pspec, gpointer data)
{
  GtkWidget *focus = gtk_window_get_focus (window);

  (void) pspec;
  (void) data;
  if (gtk_window_is_active (window) && focus != NULL)
    printf ("focus %s\n", gtk_widget_is_ancestor (focus, entry) ? "entry" : "button");
}

static void
log_entry (GtkWidget *widget)
{
  g_signal_connect (widget, "changed", G_CALLBACK (on_changed), NULL);
  g_signal_connect (gtk_editable_get_delegate (GTK_EDITABLE (widget)),
                    "preedit-changed", G_CALLBACK (on_preedit_changed), NULL);
}

static void
on_activate (GtkApplication *app, gpointer data)
{
  const char         *password = g_getenv ("PROBE_PASSWORD");
  GtkWidget          *window = gtk_application_window_new (app);
  GtkWidget          *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 20);
  GtkEventController *keys = gtk_event_controller_key_new ();

  (void) data;
  entry = gtk_entry_new ();
  button = gtk_button_new_with_label ("button");
  gtk_box_append (GTK_BOX (box), entry);
  if (password != NULL)
  {
    GtkWidget *plain = gtk_entry_new ();

    if (g_str_equal (password, "purpose"))
      gtk_entry_set_input_purpose (GTK_ENTRY (entry), GTK_INPUT_PURPOSE_PASSWORD);
    else
      gtk_entry_set_visibility (GTK_ENTRY (entry), FALSE);
    gtk_box_append (GTK_BOX (box), plain);
    log_entry (plain);
  }
  gtk_box_append (GTK_BOX (box), button);
  gtk_window_set_title (GTK_WINDOW (window), "nimfx-entry-probe");
  gtk_window_set_decorated (GTK_WINDOW (window), FALSE);
  gtk_window_fullscreen (GTK_WINDOW (window));
  gtk_window_set_child (GTK_WINDOW (window), box);

  gtk_event_controller_set_propagation_phase (keys, GTK_PHASE_CAPTURE);
  g_signal_connect (keys, "key-pressed", G_CALLBACK (on_key_pressed), NULL);
  g_signal_connect (keys, "key-released", G_CALLBACK (on_key_released), NULL);
  gtk_widget_add_controller (window, keys);

  log_entry (entry);
  g_signal_connect (window, "notify::is-active", G_CALLBACK (on_focus_changed), NULL);
  g_signal_connect (window, "notify::focus-widget", G_CALLBACK (on_focus_changed), NULL);

  gtk_window_present (GTK_WINDOW (window));
  gtk_widget_grab_focus (entry);
}

int
main (int argc, char **argv)
{
  GtkApplication *app = gtk_application_new ("org.nimfx.EntryProbe",
                                             G_APPLICATION_NON_UNIQUE);
  int             status;

  setvbuf (stdout, NULL, _IOLBF, 0);
  g_signal_connect (app, "activate", G_CALLBACK (on_activate), NULL);
  status = g_application_run (G_APPLICATION (app), argc, argv);
  g_object_unref (app);
  return status;
}
