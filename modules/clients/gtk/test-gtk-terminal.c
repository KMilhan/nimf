/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * test-gtk-terminal.c
 * This file is part of Nimfx.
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

#include "nimfx-gtk-terminal.h"
#include <pty.h>
#include <signal.h>
#include <sys/prctl.h>
#include <sys/wait.h>

/* Stand-ins with the type names and properties of VTE */
typedef struct { GObject parent_instance; gint fd; } VtePty;
typedef struct { GObjectClass parent_class; } VtePtyClass;
static GType vte_pty_get_type (void);
G_DEFINE_TYPE (VtePty, vte_pty, G_TYPE_OBJECT)

typedef struct { GObject parent_instance; VtePty *pty; } VteTerminal;
typedef struct { GObjectClass parent_class; } VteTerminalClass;
static GType vte_terminal_get_type (void);
G_DEFINE_TYPE (VteTerminal, vte_terminal, G_TYPE_OBJECT)

static void
vte_pty_get_property (GObject *object, G_GNUC_UNUSED guint id, GValue *value,
                      G_GNUC_UNUSED GParamSpec *pspec)
{
  g_value_set_int (value, ((VtePty *) object)->fd);
}

static void
vte_pty_class_init (VtePtyClass *klass)
{
  G_OBJECT_CLASS (klass)->get_property = vte_pty_get_property;
  g_object_class_install_property (G_OBJECT_CLASS (klass), 1,
    g_param_spec_int ("fd", NULL, NULL, -1, G_MAXINT, -1, G_PARAM_READABLE));
}

static void
vte_pty_init (G_GNUC_UNUSED VtePty *self)
{
}

static void
vte_terminal_get_property (GObject *object, G_GNUC_UNUSED guint id,
                           GValue *value, G_GNUC_UNUSED GParamSpec *pspec)
{
  g_value_set_object (value, ((VteTerminal *) object)->pty);
}

static void
vte_terminal_class_init (VteTerminalClass *klass)
{
  G_OBJECT_CLASS (klass)->get_property = vte_terminal_get_property;
  g_object_class_install_property (G_OBJECT_CLASS (klass), 1,
    g_param_spec_object ("pty", NULL, NULL, vte_pty_get_type (),
                         G_PARAM_READABLE));
}

static void
vte_terminal_init (G_GNUC_UNUSED VteTerminal *self)
{
}

static void G_GNUC_NORETURN
run_programs (const gchar **names)
{
  gboolean background = names[0][0] == '&';

  prctl (PR_SET_NAME, names[0] + background);
  if (background)
    setpgid (0, 0);

  gboolean ends = names[1] != NULL && names[1][0] == '!';
  pid_t    pid  = names[1] != NULL ? fork () : -1;

  if (pid == 0 && ends)
  {
    prctl (PR_SET_NAME, names[1] + 1);
    _exit (0);
  }
  else if (pid == 0)
  {
    prctl (PR_SET_PDEATHSIG, SIGKILL);
    run_programs (names + 1);
  }

  /* WNOWAIT leaves the ended program in the process list. */
  siginfo_t info;
  if (ends && waitid (P_PID, pid, &info, WEXITED | WNOWAIT) != 0)
    _exit (1);

  /* The last program reports that all of them run. The terminal does not stop
   * output of a background program. */
  if ((names[1] == NULL || ends) && write (STDOUT_FILENO, "r", 1) != 1)
    _exit (1);

  for (;;)
    pause ();
}

/* Starts programs with these names in a new terminal. Each one starts the next.
 * "&" puts a program and those after it in a background job. "!" ends the last
 * program at once, and the one before does not ask for its result. */
static pid_t
start_programs (const gchar **names, gint *fd)
{
  pid_t pid = forkpty (fd, NULL, NULL, NULL);

  g_assert_cmpint (pid, >=, 0);
  if (pid == 0)
    run_programs (names);

  gchar ready;
  g_assert_cmpint (read (*fd, &ready, 1), ==, 1);
  return pid;
}

static void
stop_programs (pid_t pid, gint fd)
{
  kill (pid, SIGKILL);
  waitpid (pid, NULL, 0);
  close (fd);
}

static void
set_flags (gint fd, tcflag_t flags)
{
  struct termios state;

  g_assert_cmpint (tcgetattr (fd, &state), ==, 0);
  state.c_lflag = (state.c_lflag & ~(tcflag_t) (ECHO | ICANON | ISIG)) | flags;
  g_assert_cmpint (tcsetattr (fd, TCSANOW, &state), ==, 0);
}

/* The states come from measurements with bash, su, getpass() and sudo. */
static void
test_terminal_states (void)
{
  const gchar *shell[] = { "bash", NULL };
  gint         fd;
  pid_t        pid = start_programs (shell, &fd);

  set_flags (fd, ECHO | ICANON | ISIG);
  g_assert_false (nimfx_gtk_terminal_fd_reads_password (fd));
  set_flags (fd, ICANON | ISIG);
  g_assert_true (nimfx_gtk_terminal_fd_reads_password (fd));
  set_flags (fd, ISIG);
  g_assert_false (nimfx_gtk_terminal_fd_reads_password (fd));
  stop_programs (pid, fd);
}

/* sudo that shows a star for each letter */
static void
test_sudo_with_stars (void)
{
  const struct
  {
    const gchar *names[4];
    gboolean     reads_password;
  } cases[] = {
    { { "sudo", NULL }, TRUE },
    { { "sudoedit", NULL }, TRUE },
    { { "bash", "sudo", NULL }, TRUE },
    { { "bash", "make", "sudo", NULL }, TRUE },
    /* The command of sudo has the terminal. */
    { { "bash", "sudo", "mysql", NULL }, FALSE },
    /* The user stopped sudo and is back in the shell. */
    { { "bash", "&sudo", NULL }, FALSE },
    { { "bash", "less", NULL }, FALSE },
    { { "bash", "installer", "!sudo", NULL }, FALSE },
  };

  for (guint i = 0; i < G_N_ELEMENTS (cases); i++)
  {
    gint  fd;
    pid_t pid = start_programs ((const gchar **) cases[i].names, &fd);

    set_flags (fd, ISIG);
    g_assert_cmpint (nimfx_gtk_terminal_fd_reads_password (fd), ==,
                     cases[i].reads_password);
    set_flags (fd, 0);
    g_assert_false (nimfx_gtk_terminal_fd_reads_password (fd));
    stop_programs (pid, fd);
  }
}

static void
test_widgets (void)
{
  g_autoptr(GObject) other = g_object_new (G_TYPE_OBJECT, NULL);

  /* Most programs never register the type of VTE. */
  g_assert_false (nimfx_gtk_terminal_reads_password (other));

  VteTerminal *terminal = g_object_new (vte_terminal_get_type (), NULL);
  g_assert_false (nimfx_gtk_terminal_reads_password (NULL));
  g_assert_false (nimfx_gtk_terminal_reads_password (other));
  g_assert_false (nimfx_gtk_terminal_reads_password (terminal));

  const gchar *names[] = { "su", NULL };
  gint         fd;
  pid_t        pid = start_programs (names, &fd);
  terminal->pty = g_object_new (vte_pty_get_type (), NULL);
  terminal->pty->fd = fd;
  g_assert_false (nimfx_gtk_terminal_reads_password (terminal));
  set_flags (fd, ICANON | ISIG);
  g_assert_true (nimfx_gtk_terminal_reads_password (terminal));

  terminal->pty->fd = -1;
  g_assert_false (nimfx_gtk_terminal_reads_password (terminal));

  stop_programs (pid, fd);
  g_object_unref (terminal->pty);
  g_object_unref (terminal);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/gtk/terminal/states", test_terminal_states);
  g_test_add_func ("/gtk/terminal/sudo-with-stars", test_sudo_with_stars);
  g_test_add_func ("/gtk/terminal/widgets", test_widgets);
  return g_test_run ();
}
