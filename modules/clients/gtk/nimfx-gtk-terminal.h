/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-gtk-terminal.h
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

#ifndef __NIMFX_GTK_TERMINAL_H__
#define __NIMFX_GTK_TERMINAL_H__

#include <glib-object.h>
#include <stdio.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

static inline GArray *
nimfx_gtk_terminal_get_children (gint pid)
{
  GArray           *children = g_array_new (FALSE, FALSE, sizeof (gint));
  g_autofree gchar *path     = g_strdup_printf ("/proc/%d/task", pid);
  g_autoptr(GDir)   threads  = g_dir_open (path, 0, NULL);
  const gchar      *thread;

  while (threads && (thread = g_dir_read_name (threads)))
  {
    g_autofree gchar *file = g_build_filename (path, thread, "children", NULL);
    g_autofree gchar *list = NULL;

    if (!g_file_get_contents (file, &list, NULL, NULL))
      continue;

    g_auto(GStrv) pids = g_strsplit (g_strchomp (list), " ", -1);
    for (gchar **item = pids; *item; item++)
    {
      gint child = (gint) g_ascii_strtoll (*item, NULL, 10);
      if (child > 0)
        g_array_append_val (children, child);
    }
  }

  return children;
}

/* Looks at a process and all processes below it, because a script or a pipeline
 * can start sudo. While sudo runs its command, the command is its child. */
static inline gboolean
nimfx_gtk_terminal_sudo_waits (gint pid, gint foreground_group)
{
  g_autoptr(GArray) children = nimfx_gtk_terminal_get_children (pid);

  for (guint i = 0; i < children->len; i++)
    if (nimfx_gtk_terminal_sudo_waits (g_array_index (children, gint, i),
                                       foreground_group))
      return TRUE;

  if (children->len > 0)
    return FALSE;

  g_autofree gchar *path = g_strdup_printf ("/proc/%d/stat", pid);
  g_autofree gchar *stat = NULL;
  gchar             name[16];
  gchar             state;
  gint              group;

  /* A sudo that has ended stays in state Z until its parent asks for the
   * result. */
  return g_file_get_contents (path, &stat, NULL, NULL) &&
         sscanf (stat, "%*d (%15[^)]) %c %*d %d", name, &state, &group) == 3 &&
         group == foreground_group && state != 'Z' &&
         (strcmp (name, "sudo") == 0 || strcmp (name, "sudoedit") == 0);
}

/* Whether the program in a terminal reads a password. The terminal has no
 * signal for this. */
static inline gboolean
nimfx_gtk_terminal_fd_reads_password (gint fd)
{
  struct termios state;

  if (tcgetattr (fd, &state) != 0 || (state.c_lflag & ECHO))
    return FALSE;

  /* A shell turns ECHO off too, but it reads single keys and not lines. */
  if (state.c_lflag & ICANON)
    return TRUE;

  /* sudo reads single keys too when it shows a star for each. Without ISIG, a
   * program such as ssh, tmux or an editor has the terminal. */
  if (!(state.c_lflag & ISIG))
    return FALSE;

  gint session = tcgetsid (fd);
  gint group   = tcgetpgrp (fd);

  return session > 0 && group > 0 &&
         nimfx_gtk_terminal_sudo_waits (session, group);
}

/* Finds VTE by name, so that the module does not load it into each program. */
static inline gboolean
nimfx_gtk_terminal_reads_password (gpointer widget)
{
  GType type = g_type_from_name ("VteTerminal");
  gint  fd   = -1;

  if (type == G_TYPE_INVALID || !widget ||
      !g_type_check_instance_is_a (widget, type))
    return FALSE;

  g_autoptr(GObject) pty = NULL;
  g_object_get (widget, "pty", &pty, NULL);
  if (pty)
    g_object_get (pty, "fd", &fd, NULL);

  return fd >= 0 && nimfx_gtk_terminal_fd_reads_password (fd);
}

#endif /* __NIMFX_GTK_TERMINAL_H__ */
