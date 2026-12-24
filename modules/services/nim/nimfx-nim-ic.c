/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-nim-ic.c
 * This file is part of Nimfx.
 *
 * Copyright (C) 2015-2019 Hodong Kim <cogniti@gmail.com>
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
#include "nimfx-nim-ic.h"
#include <string.h>
#include "nimfx-connection.h"
#include "nimfx-message-private.h"

G_DEFINE_TYPE (NimfxNimIC, nimfx_nim_ic, NIMFX_TYPE_SERVICE_IC);

/* Hold the transport across nested dispatch, including peer disconnects. */
static gboolean
nimfx_nim_ic_request (NimfxNimIC *nic, NimfxMessageType type,
                      gpointer data, gsize size, GDestroyNotify destroy)
{
  NIMFX_PROFILE_SCOPE (NIMFX_PROFILE_SERVER_EMIT, type);
  g_autoptr(NimfxConnection) connection = nic->connection ?
    g_object_ref (nic->connection) : NULL;
  if (connection == NULL || connection->result->cancelled)
  {
    if (destroy)
      destroy (data);
    return FALSE;
  }

  if (!nimfx_send_message (connection->socket, nic->icid, type, data, size, destroy))
  {
    connection->result->cancelled = TRUE;
    return FALSE;
  }
  g_autoptr(NimfxMessage) reply =
    nimfx_result_wait_reply (connection->result, NULL, nic->icid, type + 1);
  if (connection->result->cancelled || reply == NULL)
    return FALSE;
  if (reply->header.data_len == sizeof (gboolean))
  {
    gboolean value;
    memcpy (&value, reply->data, sizeof value);
    return value;
  }
  return TRUE;
}

static gsize
utf8_chunk_length (const gchar *text,
                   gsize        remaining,
                   gsize        max_bytes)
{
  if (remaining <= max_bytes)
    return remaining;

  const gchar *limit = text + max_bytes;
  const gchar *end = g_utf8_find_prev_char (text, limit + 1);
  if (end == NULL || end == text)
  {
    /* Avoid stalling if malformed UTF-8 spans past max_bytes. */
    const gchar *next = g_utf8_find_next_char (text, text + remaining);
    if (next != NULL && (gsize) (next - text) <= max_bytes)
      return (gsize) (next - text);
    return max_bytes;
  }

  return (gsize) (end - text);
}

void
nimfx_nim_ic_emit_commit (NimfxServiceIC *ic, const gchar *text)
{
  g_return_if_fail (text != NULL);

  /* Keep each chunk within G_MAXUINT16 - 1 bytes including the NUL terminator. */
  const gsize max_text_bytes = G_MAXUINT16 - 2;
  gsize total_len = strlen (text);

  if (total_len <= max_text_bytes)
  {
    nimfx_nim_ic_request (NIMFX_NIM_IC (ic), NIMFX_MESSAGE_COMMIT,
                          (gpointer) text, total_len + 1, NULL);
    return;
  }

  gsize offset = 0;
  while (offset < total_len)
  {
    gsize chunk_len = utf8_chunk_length (text + offset,
                                         total_len - offset,
                                         max_text_bytes);
    gchar *chunk = g_malloc (chunk_len + 1);
    memcpy (chunk, text + offset, chunk_len);
    chunk[chunk_len] = '\0';
    if (!nimfx_nim_ic_request (NIMFX_NIM_IC (ic), NIMFX_MESSAGE_COMMIT,
                               chunk, chunk_len + 1, g_free))
      break;
    offset += chunk_len;
  }
}

void
nimfx_nim_ic_emit_preedit_start (NimfxServiceIC *ic)
{
  nimfx_nim_ic_request (NIMFX_NIM_IC (ic), NIMFX_MESSAGE_PREEDIT_START, NULL, 0, NULL);
}

void
nimfx_nim_ic_emit_preedit_changed (NimfxServiceIC *ic,
                                   const gchar *preedit_string,
                                   NimfxPreeditAttr **attrs, gint cursor_pos)
{
  g_return_if_fail (preedit_string != NULL);

  const gsize max_text_bytes = G_MAXUINT16 - 1 - sizeof (gint);
  gsize str_len = strlen (preedit_string);
  gboolean truncated = FALSE;

  if (str_len > max_text_bytes)
  {
    str_len = utf8_chunk_length (preedit_string, str_len, max_text_bytes);
    truncated = TRUE;
  }

  glong char_len = g_utf8_strlen (preedit_string, (gssize) str_len);
  if (char_len < 0)
    char_len = 0;
  if (truncated && cursor_pos > char_len)
    cursor_pos = (gint) char_len;

  gsize fixed_size = str_len + 1 + sizeof (gint);
  gsize max_attrs = (G_MAXUINT16 - fixed_size) / sizeof (NimfxPreeditAttr);
  gsize n_attr = 0;

  if (attrs)
  {
    for (gsize i = 0; attrs[i] && n_attr < max_attrs; i++)
    {
      if (truncated && attrs[i]->start_index >= (guint) char_len)
        continue;
      n_attr++;
    }
  }

  gsize size = fixed_size + n_attr * sizeof (NimfxPreeditAttr);
  gchar *data = g_malloc (size);
  memcpy (data, preedit_string, str_len);
  data[str_len] = '\0';

  if (attrs)
  {
    gsize out = 0;
    for (gsize i = 0; attrs[i] && out < n_attr; i++)
    {
      if (truncated && attrs[i]->start_index >= (guint) char_len)
        continue;
      NimfxPreeditAttr attr = *attrs[i];
      if (truncated && attr.end_index > (guint) char_len)
        attr.end_index = (guint) char_len;
      memcpy (data + str_len + 1 + out * sizeof (NimfxPreeditAttr),
              &attr, sizeof (NimfxPreeditAttr));
      out++;
    }
  }

  memcpy (data + size - sizeof cursor_pos, &cursor_pos, sizeof cursor_pos);
  nimfx_nim_ic_request (NIMFX_NIM_IC (ic), NIMFX_MESSAGE_PREEDIT_CHANGED, data, size, g_free);
}

void
nimfx_nim_ic_emit_preedit_end (NimfxServiceIC *ic)
{
  nimfx_nim_ic_request (NIMFX_NIM_IC (ic), NIMFX_MESSAGE_PREEDIT_END, NULL, 0, NULL);
}

gboolean
nimfx_nim_ic_emit_retrieve_surrounding (NimfxServiceIC *ic)
{
  return nimfx_nim_ic_request (NIMFX_NIM_IC (ic), NIMFX_MESSAGE_RETRIEVE_SURROUNDING,
                               NULL, 0, NULL);
}

gboolean
nimfx_nim_ic_emit_delete_surrounding (NimfxServiceIC *ic, gint offset, gint n_chars)
{
  gint data[] = { offset, n_chars };
  return nimfx_nim_ic_request (NIMFX_NIM_IC (ic), NIMFX_MESSAGE_DELETE_SURROUNDING,
                               data, sizeof data, NULL);
}

void
nimfx_nim_ic_emit_beep (NimfxServiceIC *ic)
{
  nimfx_nim_ic_request (NIMFX_NIM_IC (ic), NIMFX_MESSAGE_BEEP, NULL, 0, NULL);
}

const gchar *
nimfx_nim_ic_get_service_id (G_GNUC_UNUSED NimfxServiceIC *ic)
{
  return "nimfx-nim";
}

NimfxNimIC *
nimfx_nim_ic_new (guint16          icid,
                  NimfxConnection *connection)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfxNimIC *nic = g_object_new (NIMFX_TYPE_NIM_IC, NULL);

  g_set_weak_pointer (&nic->connection, connection);
  nic->icid = icid;

  return nic;
}

static void
nimfx_nim_ic_init (G_GNUC_UNUSED NimfxNimIC *nic)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);
}

static void
nimfx_nim_ic_finalize (GObject *object)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_clear_weak_pointer (&NIMFX_NIM_IC (object)->connection);
  G_OBJECT_CLASS (nimfx_nim_ic_parent_class)->finalize (object);
}

static void
nimfx_nim_ic_class_init (NimfxNimICClass *class)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GObjectClass        *object_class     = G_OBJECT_CLASS (class);
  NimfxServiceICClass *service_im_class = NIMFX_SERVICE_IC_CLASS (class);

  object_class->finalize = nimfx_nim_ic_finalize;

  service_im_class->emit_commit          = nimfx_nim_ic_emit_commit;
  service_im_class->emit_preedit_start   = nimfx_nim_ic_emit_preedit_start;
  service_im_class->emit_preedit_changed = nimfx_nim_ic_emit_preedit_changed;
  service_im_class->emit_preedit_end     = nimfx_nim_ic_emit_preedit_end;
  service_im_class->emit_retrieve_surrounding = nimfx_nim_ic_emit_retrieve_surrounding;
  service_im_class->emit_delete_surrounding = nimfx_nim_ic_emit_delete_surrounding;
  service_im_class->emit_beep            = nimfx_nim_ic_emit_beep;
  service_im_class->get_service_id       = nimfx_nim_ic_get_service_id;
}
