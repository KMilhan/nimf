/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-mozc-helper.c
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

#include "nimfx-profile-private.h"
#include "nimfx-mozc-helper.h"
#include <gio/gio.h>
#include <gio/gunixinputstream.h>
#include <glib/gstdio.h>
#include <signal.h>
#include <string.h>

#define NIMFX_MOZC_READ_SIZE 4096
#define NIMFX_MOZC_POLL_MS   50

struct _NimfxMozcHelper
{
  gchar         *program;
  gint           timeout_ms;
  gint           retry_delay_ms;
  GSubprocess   *process;
  GOutputStream *input;
  GInputStream  *output;
  GString       *buffer;
  guint          session_id;
  guint          event_id;
  gint64         retry_time;
  GError        *failure;
};

G_DEFINE_QUARK (nimfx-mozc-helper-error-quark, nimfx_mozc_helper_error)

static void
helper_stop (NimfxMozcHelper *helper)
{
  if (helper->process)
    g_subprocess_force_exit (helper->process);

  g_clear_object (&helper->process);
  helper->input  = NULL;
  helper->output = NULL;
  g_string_truncate (helper->buffer, 0);
}

/* A failure that costs time must not repeat on every key press. It can block
 * the server for timeout_ms each time. The failure stays set until a session
 * starts, so callers can tell why Japanese input is off. */
static void
helper_delay_retry (NimfxMozcHelper     *helper,
                    NimfxMozcHelperError code,
                    const gchar         *reason)
{
  helper->retry_time = g_get_monotonic_time () +
                       (gint64) helper->retry_delay_ms * G_TIME_SPAN_MILLISECOND;
  g_clear_error (&helper->failure);
  g_set_error_literal (&helper->failure, NIMFX_MOZC_HELPER_ERROR, code, reason);
}

/* The next key press restarts the helper at once. Japanese input stays
 * available, and an exit is cheap to detect. */
static void
helper_lost (NimfxMozcHelper *helper, const gchar *reason)
{
  g_warning ("nimfx-mozc: %s: %s", helper->program, reason);

  helper_stop (helper);
}

static void
helper_fail (NimfxMozcHelper *helper, const gchar *reason)
{
  helper_lost (helper, reason);
  helper_delay_retry (helper, NIMFX_MOZC_HELPER_ERROR_FAILED, reason);
}

static gchar *
buffer_take_line (GString *buffer)
{
  gchar *newline = memchr (buffer->str, '\n', buffer->len);
  gchar *line;

  if (newline == NULL)
    return NULL;

  line = g_strndup (buffer->str, newline - buffer->str);
  g_string_erase (buffer, 0, newline - buffer->str + 1);

  return line;
}

static gboolean
helper_poll (NimfxMozcHelper *helper, gint timeout_ms)
{
  GPollFD poll_fd;

  poll_fd.fd      = g_unix_input_stream_get_fd (G_UNIX_INPUT_STREAM (helper->output));
  poll_fd.events  = G_IO_IN | G_IO_HUP | G_IO_ERR;
  poll_fd.revents = 0;

  return g_poll (&poll_fd, 1, timeout_ms) > 0;
}

static gchar *
helper_read_line (NimfxMozcHelper *helper)
{
  NIMFX_PROFILE_SCOPE (NIMFX_PROFILE_MOZC_READ, 0);
  GPollableInputStream *stream = G_POLLABLE_INPUT_STREAM (helper->output);
  gint64 deadline = g_get_monotonic_time () +
                    (gint64) helper->timeout_ms * G_TIME_SPAN_MILLISECOND;
  gchar  chunk[NIMFX_MOZC_READ_SIZE];

  while (TRUE)
  {
    gchar *line = buffer_take_line (helper->buffer);
    gint64 remaining_ms;
    gssize n_read;

    if (line)
      return line;

    remaining_ms = (deadline - g_get_monotonic_time ()) / G_TIME_SPAN_MILLISECOND;

    if (remaining_ms <= 0)
    {
      helper_fail (helper, "timed out waiting for a reply");
      return NULL;
    }

    /* mozc_server inherits this pipe, so a dead helper gives no EOF while the
     * server runs. Check the process itself between short polls. */
    if (!helper_poll (helper, MIN (remaining_ms, NIMFX_MOZC_POLL_MS)))
    {
      if (g_subprocess_get_identifier (helper->process) == NULL)
      {
        helper_lost (helper, "the process exited");
        return NULL;
      }

      continue;
    }

    g_autoptr(GError) error = NULL;

    n_read = g_pollable_input_stream_read_nonblocking (stream, chunk,
                                                       sizeof (chunk),
                                                       NULL, &error);
    if (n_read < 0)
    {
      if (g_error_matches (error, G_IO_ERROR, G_IO_ERROR_WOULD_BLOCK))
        continue;

      helper_lost (helper, error ? error->message : "read failed");
      return NULL;
    }

    if (n_read == 0)
    {
      helper_lost (helper, "the process exited");
      return NULL;
    }

    g_string_append_len (helper->buffer, chunk, n_read);
  }
}

static NimfxMozcSexp *
helper_read_reply (NimfxMozcHelper *helper)
{
  g_autofree gchar *line = helper_read_line (helper);
  NimfxMozcSexp *reply;

  if (line == NULL)
    return NULL;

  reply = nimfx_mozc_sexp_parse (line);

  if (reply == NULL)
    helper_fail (helper, "malformed reply");

  return reply;
}

static NimfxMozcSexp *
helper_request (NimfxMozcHelper *helper, const gchar *command)
{
  NIMFX_PROFILE_SCOPE (NIMFX_PROFILE_MOZC_REQUEST, 0);
  g_autofree gchar *line = NULL;
  gboolean       written;
  NimfxMozcSexp *reply;

  helper->event_id++;
  line = g_strdup_printf ("(%u %s)\n", helper->event_id, command);
  written = g_output_stream_write_all (helper->input, line, strlen (line),
                                       NULL, NULL, NULL);

  if (!written)
  {
    helper_lost (helper, "the process closed its input");
    return NULL;
  }

  reply = helper_read_reply (helper);

  if (reply == NULL)
    return NULL;

  if (nimfx_mozc_sexp_lookup (reply, "error") ||
      nimfx_mozc_sexp_get_int (reply, "emacs-event-id", -1) != (gint) helper->event_id)
  {
    nimfx_mozc_sexp_free (reply);
    helper_fail (helper, "error reply");
    return NULL;
  }

  return reply;
}

static gboolean
helper_read_greeting (NimfxMozcHelper *helper)
{
  g_autoptr(NimfxMozcSexp) greeting = helper_read_reply (helper);
  gboolean      is_valid;

  if (greeting == NULL)
    return FALSE;

  is_valid = nimfx_mozc_sexp_lookup (greeting, "mozc-emacs-helper") != NULL;

  if (!is_valid)
    helper_fail (helper, "unexpected greeting");

  return is_valid;
}

static gboolean
helper_create_session (NimfxMozcHelper *helper)
{
  g_autoptr(NimfxMozcSexp) reply = helper_request (helper, "CreateSession");

  if (reply == NULL)
    return FALSE;

  helper->session_id = nimfx_mozc_sexp_get_int (reply, "emacs-session-id", 0);

  return TRUE;
}

static gboolean
helper_start (NimfxMozcHelper *helper)
{
  NIMFX_PROFILE_SCOPE (NIMFX_PROFILE_MOZC_START, 0);
  g_autoptr(GError) error = NULL;

  if (helper->process)
    return TRUE;

  if (g_get_monotonic_time () < helper->retry_time)
    return FALSE;

  /* mozc_server creates only the last path level of its profile directory.
   * Without this parent it exits silently and SendKey fails 40 seconds later. */
  g_mkdir_with_parents (g_get_user_config_dir (), 0700);

  helper->process = g_subprocess_new (G_SUBPROCESS_FLAGS_STDIN_PIPE |
                                      G_SUBPROCESS_FLAGS_STDOUT_PIPE |
                                      G_SUBPROCESS_FLAGS_STDERR_SILENCE,
                                      &error, helper->program, NULL);
  if (helper->process == NULL)
  {
    helper_lost (helper, error->message);
    helper_delay_retry (helper,
                        g_error_matches (error, G_SPAWN_ERROR, G_SPAWN_ERROR_NOENT) ?
                          NIMFX_MOZC_HELPER_ERROR_NOT_FOUND :
                          NIMFX_MOZC_HELPER_ERROR_FAILED,
                        error->message);
    return FALSE;
  }

  helper->input  = g_subprocess_get_stdin_pipe  (helper->process);
  helper->output = g_subprocess_get_stdout_pipe (helper->process);

  if (helper_read_greeting (helper) && helper_create_session (helper))
  {
    g_clear_error (&helper->failure);
    return TRUE;
  }

  /* The exact cause is already logged. */
  helper_delay_retry (helper, NIMFX_MOZC_HELPER_ERROR_FAILED,
                      "the helper did not start a session");

  return FALSE;
}

/**
 * nimfx_mozc_helper_new:
 * @program: the helper executable, searched in PATH
 * @timeout_ms: how long one reply may take
 * @retry_delay_ms: how long to wait before restarting after a failure
 *
 * The process starts on the first nimfx_mozc_helper_send_key() call.
 *
 * Returns: a new #NimfxMozcHelper
 */
NimfxMozcHelper *
nimfx_mozc_helper_new (const gchar *program,
                       gint         timeout_ms,
                       gint         retry_delay_ms)
{
  NimfxMozcHelper *helper = g_new0 (NimfxMozcHelper, 1);

  /* A write to a dead helper must fail, not kill the nimfx server. */
  signal (SIGPIPE, SIG_IGN);

  helper->program        = g_strdup (program);
  helper->timeout_ms     = timeout_ms;
  helper->retry_delay_ms = retry_delay_ms;
  helper->buffer         = g_string_new (NULL);

  return helper;
}

void
nimfx_mozc_helper_free (NimfxMozcHelper *helper)
{
  helper_stop (helper);
  g_clear_error (&helper->failure);
  g_string_free (helper->buffer, TRUE);
  g_free (helper->program);
  g_free (helper);
}

/**
 * nimfx_mozc_helper_send_key:
 * @helper: a #NimfxMozcHelper
 * @tokens: the SendKey arguments
 * @error: return location for a #NimfxMozcHelperError
 *
 * Returns: (nullable): the full reply, or %NULL when the helper is unavailable.
 *   mozc state is lost in that case, so the caller must drop its composition.
 */
NimfxMozcSexp *
nimfx_mozc_helper_send_key (NimfxMozcHelper *helper,
                            const gchar     *tokens,
                            GError         **error)
{
  NIMFX_PROFILE_SCOPE (NIMFX_PROFILE_MOZC_KEY, 0);
  g_autofree gchar *command = NULL;
  NimfxMozcSexp *reply;

  if (!helper_start (helper))
  {
    g_propagate_error (error, g_error_copy (helper->failure));
    return NULL;
  }

  command = g_strdup_printf ("SendKey %u %s", helper->session_id, tokens);
  reply   = helper_request (helper, command);

  if (reply == NULL)
  {
    if (helper->failure)
      g_propagate_error (error, g_error_copy (helper->failure));
    else
      g_set_error_literal (error, NIMFX_MOZC_HELPER_ERROR,
                           NIMFX_MOZC_HELPER_ERROR_LOST, "the helper exited");
  }

  return reply;
}
