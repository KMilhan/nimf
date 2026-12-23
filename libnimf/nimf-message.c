/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimf-message.c
 * This file is part of Nimf.
 *
 * Copyright (C) 2015-2019 Hodong Kim <cogniti@gmail.com>
 *
 * Nimf is free software: you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as published
 * by the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Nimf is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program;  If not, see <http://www.gnu.org/licenses/>.
 */

#include "nimf-profile-private.h"
#include "nimf-message-private.h"
#include "nimf-types.h"
#include "nimf-message-enum-types-private.h"
#include <string.h>

/* Bound blocking I/O so a stalled peer cannot freeze the single-threaded server. */
#define NIMF_IO_TIMEOUT_US (2 * G_TIME_SPAN_SECOND)

NimfMessage *
nimf_message_new ()
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return nimf_message_new_full (NIMF_MESSAGE_NONE, 0, NULL, 0, NULL);
}

NimfMessage *
nimf_message_new_full (NimfMessageType type,
                       guint16         icid,
                       gpointer        data,
                       guint16         data_len,
                       GDestroyNotify  data_destroy_func)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfMessage *message;

  message                    = g_slice_new0 (NimfMessage);
  message->header.icid      = icid;
  message->header.type      = type;
  message->header.data_len  = data_len;
  message->data              = data;
  message->data_destroy_func = data_destroy_func;
  message->ref_count = 1;

  return message;
}

NimfMessage *
nimf_message_ref (NimfMessage *message)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (message != NULL, NULL);

  g_atomic_int_inc (&message->ref_count);

  return message;
}

void
nimf_message_unref (NimfMessage *message)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (G_UNLIKELY (message == NULL))
    return;

  if (g_atomic_int_dec_and_test (&message->ref_count))
  {
    if (message->data_destroy_func)
      message->data_destroy_func (message->data);

    g_slice_free (NimfMessage, message);
  }
}

const NimfMessageHeader *
nimf_message_get_header (NimfMessage *message)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return &message->header;
}

guint16
nimf_message_get_header_size ()
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return sizeof (NimfMessageHeader);
}

void
nimf_message_set_body (NimfMessage    *message,
                       gchar          *data,
                       guint16         data_len,
                       GDestroyNotify  data_destroy_func)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (message->data != data && message->data_destroy_func)
    message->data_destroy_func (message->data);

  message->data              = data;
  message->header.data_len  = data_len;
  message->data_destroy_func = data_destroy_func;
}

const gchar *
nimf_message_get_body (NimfMessage *message)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return message->data;
}

guint16
nimf_message_get_body_size (NimfMessage *message)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  return message->header.data_len;
}

const gchar *nimf_message_get_name (NimfMessage *message)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GEnumClass *enum_class = (GEnumClass *) g_type_class_ref (NIMF_TYPE_MESSAGE_TYPE);
  GEnumValue *enum_value = g_enum_get_value (enum_class, message->header.type);
  g_type_class_unref (enum_class);

  return enum_value ? enum_value->value_name : NULL;
}

const gchar *nimf_message_get_name_by_type (NimfMessageType type)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  GEnumClass *enum_class = (GEnumClass *) g_type_class_ref (NIMF_TYPE_MESSAGE_TYPE);
  GEnumValue *enum_value = g_enum_get_value (enum_class, type);
  g_type_class_unref (enum_class);

  return enum_value ? enum_value->value_name : NULL;
}

NimfResult *
nimf_result_new ()
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  NimfResult *result;

  result = g_slice_new0 (NimfResult);
  result->ref_count = 1;

  return result;
}

NimfResult *
nimf_result_ref (NimfResult *result)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (result != NULL, NULL);

  g_atomic_int_inc (&result->ref_count);

  return result;
}

void
nimf_result_unref (NimfResult *result)
{
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  if (G_UNLIKELY (result == NULL))
    return;

  if (g_atomic_int_dec_and_test (&result->ref_count))
  {
    NimfMessage *pending;

    if (result->reply)
      nimf_message_unref (result->reply);
    while ((pending = g_queue_pop_head (&result->pending_replies)) != NULL)
      nimf_message_unref (pending);

    g_slice_free (NimfResult, result);
  }
}

static NimfMessage *
pop_matching_reply (NimfResult      *result,
                    guint16          icid,
                    NimfMessageType  type)
{
  for (GList *l = result->pending_replies.head; l != NULL; l = l->next)
  {
    NimfMessage *message = l->data;

    if (message->header.type == type && message->header.icid == icid)
    {
      g_queue_delete_link (&result->pending_replies, l);
      return message;
    }
  }

  return NULL;
}

void
nimf_result_push_reply (NimfResult  *result,
                        NimfMessage *reply)
{
  g_return_if_fail (result != NULL);
  g_return_if_fail (reply != NULL);

  g_clear_pointer (&result->reply, nimf_message_unref);
  result->reply = nimf_message_ref (reply);
  result->is_dispatched = TRUE;
  g_queue_push_tail (&result->pending_replies, nimf_message_ref (reply));
}

NimfMessage *
nimf_result_wait_reply (NimfResult      *result,
                        GMainContext    *main_context,
                        guint16          icid,
                        NimfMessageType  type)
{
  NIMF_PROFILE_SCOPE (NIMF_PROFILE_WAIT, type);
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_return_val_if_fail (result != NULL, NULL);

  g_autoptr(NimfResult) retained = nimf_result_ref (result);
  g_autoptr(GMainContext) context = g_main_context_ref (main_context ?
                                     main_context : g_main_context_default ());
  NimfMessage *reply = NULL;

  while (!result->cancelled)
  {
    reply = pop_matching_reply (result, icid, type);
    if (reply != NULL)
      break;

    result->is_dispatched = FALSE;
    g_main_context_iteration (context, TRUE);

    reply = pop_matching_reply (result, icid, type);
    if (reply != NULL)
      break;

    if (result->is_dispatched && result->reply == NULL)
      break;
  }

  if (G_UNLIKELY (reply == NULL))
    g_debug (G_STRLOC ": %s: Can't receive %s",
             G_STRFUNC, nimf_message_get_name_by_type (type));

  result->is_dispatched = FALSE;
  return reply;
}

void
nimf_result_iteration_until (NimfResult      *result,
                             GMainContext    *main_context,
                             guint16          icid,
                             NimfMessageType  type)
{
  NimfMessage *reply = nimf_result_wait_reply (result, main_context, icid, type);
  g_clear_pointer (&result->reply, nimf_message_unref);
  result->reply = reply;
}

static gboolean
send_exact (GSocket                 *socket,
            const NimfMessageHeader *header,
            const gchar             *data,
            gsize                    data_len,
            gsize                   *bytes_written,
            GError                 **error)
{
  GOutputVector vectors[2] = {
    { header, sizeof (*header) },
    { data,   data_len }
  };
  GOutputVector *current = vectors;
  gint num_vectors = data_len > 0 ? 2 : 1;
  gsize total_written = 0;
  gint64 deadline = g_get_monotonic_time () + NIMF_IO_TIMEOUT_US;

#if GLIB_CHECK_VERSION (2, 60, 0)
  /* GLib retries EINTR and handles non-blocking waits inside
   * send_message_with_timeout, but returns OK on partial writes. */
  while (num_vectors > 0)
  {
    g_autoptr(GError) local_error = NULL;
    gint64 remaining_us = deadline - g_get_monotonic_time ();
    gsize chunk_written = 0;
    GPollableReturn status;

    if (remaining_us <= 0)
    {
      g_set_error_literal (&local_error, G_IO_ERROR, G_IO_ERROR_TIMED_OUT,
                           "Socket send timed out");
      if (error)
        *error = g_steal_pointer (&local_error);
      if (bytes_written)
        *bytes_written = total_written;
      return FALSE;
    }

    status = g_socket_send_message_with_timeout (socket, NULL, current,
                                                 num_vectors, NULL, 0, 0,
                                                 remaining_us,
                                                 &chunk_written, NULL,
                                                 &local_error);
    total_written += chunk_written;
    if (status == G_POLLABLE_RETURN_OK)
    {
      gsize remaining = chunk_written;

      if (remaining == 0)
      {
        g_set_error_literal (&local_error, G_IO_ERROR, G_IO_ERROR_CLOSED,
                             "Socket send wrote zero bytes");
        if (error)
          *error = g_steal_pointer (&local_error);
        if (bytes_written)
          *bytes_written = total_written;
        return FALSE;
      }

      while (num_vectors > 0 && remaining >= current->size)
      {
        remaining -= current->size;
        current++;
        num_vectors--;
      }

      if (num_vectors > 0 && remaining > 0)
      {
        current->buffer = (const guint8 *) current->buffer + remaining;
        current->size -= remaining;
      }
      continue;
    }

    if (status == G_POLLABLE_RETURN_WOULD_BLOCK && !local_error)
      g_set_error_literal (&local_error, G_IO_ERROR, G_IO_ERROR_TIMED_OUT,
                           "Socket send timed out");

    if (error && local_error)
      *error = g_steal_pointer (&local_error);
    if (bytes_written)
      *bytes_written = total_written;
    return FALSE;
  }

  if (bytes_written)
    *bytes_written = total_written;
  return TRUE;
#else
  while (num_vectors > 0)
  {
    g_autoptr(GError) local_error = NULL;
    gssize n_written = g_socket_send_with_blocking (socket,
                                                    current->buffer,
                                                    current->size,
                                                    FALSE, NULL,
                                                    &local_error);
    if (n_written > 0)
    {
      gsize remaining = (gsize) n_written;
      total_written += remaining;
      if (remaining >= current->size)
      {
        current++;
        num_vectors--;
      }
      else
      {
        current->buffer = (const guint8 *) current->buffer + remaining;
        current->size -= remaining;
      }
      continue;
    }

    if (n_written < 0 &&
        g_error_matches (local_error, G_IO_ERROR, G_IO_ERROR_WOULD_BLOCK))
    {
      gint64 remaining_us = deadline - g_get_monotonic_time ();
      g_clear_error (&local_error);
      if (remaining_us <= 0)
      {
        g_set_error_literal (&local_error, G_IO_ERROR, G_IO_ERROR_TIMED_OUT,
                             "Socket send timed out");
        if (error)
          *error = g_steal_pointer (&local_error);
        if (bytes_written)
          *bytes_written = total_written;
        return FALSE;
      }
      if (!g_socket_condition_timed_wait (socket, G_IO_OUT,
                                          remaining_us, NULL,
                                          &local_error))
      {
        if (error && local_error)
          *error = g_steal_pointer (&local_error);
        if (bytes_written)
          *bytes_written = total_written;
        return FALSE;
      }
      continue;
    }

    if (error && local_error)
      *error = g_steal_pointer (&local_error);
    if (bytes_written)
      *bytes_written = total_written;
    return FALSE;
  }

  if (bytes_written)
    *bytes_written = total_written;
  return TRUE;
#endif
}

static gboolean
recv_exact (GSocket  *socket,
            gchar    *buffer,
            gsize     size,
            gsize    *bytes_read,
            GError  **error)
{
  gsize offset = 0;
  gint64 deadline = g_get_monotonic_time () + NIMF_IO_TIMEOUT_US;

  /* GLib retries EINTR inside g_socket_receive_with_blocking and timed wait. */
  while (offset < size)
  {
    g_autoptr(GError) local_error = NULL;
    gssize n_read = g_socket_receive_with_blocking (socket, buffer + offset,
                                                    size - offset, FALSE,
                                                    NULL, &local_error);
    if (n_read > 0)
    {
      offset += (gsize) n_read;
      continue;
    }

    if (n_read < 0 &&
        g_error_matches (local_error, G_IO_ERROR, G_IO_ERROR_WOULD_BLOCK))
    {
      gint64 remaining_us = deadline - g_get_monotonic_time ();
      g_clear_error (&local_error);
      if (remaining_us <= 0)
      {
        g_set_error_literal (&local_error, G_IO_ERROR, G_IO_ERROR_TIMED_OUT,
                             "Socket receive timed out");
        if (error)
          *error = g_steal_pointer (&local_error);
        if (bytes_read)
          *bytes_read = offset;
        return FALSE;
      }
      if (!g_socket_condition_timed_wait (socket, G_IO_IN,
                                          remaining_us, NULL,
                                          &local_error))
      {
        if (error && local_error)
          *error = g_steal_pointer (&local_error);
        if (bytes_read)
          *bytes_read = offset;
        return FALSE;
      }
      continue;
    }

    if (error && local_error)
      *error = g_steal_pointer (&local_error);
    if (bytes_read)
      *bytes_read = offset;
    return FALSE;
  }

  if (bytes_read)
    *bytes_read = offset;
  return TRUE;
}

gboolean
nimf_send_message (GSocket         *socket,
                   guint16          icid,
                   NimfMessageType  type,
                   gpointer         data,
                   gsize            data_len,
                   GDestroyNotify   data_destroy_func)
{
  NIMF_PROFILE_SCOPE (NIMF_PROFILE_SEND, type);
  g_debug (G_STRLOC ": %s: fd = %d", G_STRFUNC, g_socket_get_fd (socket));

  g_autoptr(NimfMessage) message = NULL;
  g_autoptr(GError) error = NULL;
  gsize n_written = 0;

  if (data_len > G_MAXUINT16)
  {
    if (data_destroy_func)
      data_destroy_func (data);
    g_socket_close (socket, NULL);
    return FALSE;
  }

  message = nimf_message_new_full (type, icid,
                                   data, data_len, data_destroy_func);

  if (G_UNLIKELY (!send_exact (socket,
                               nimf_message_get_header (message),
                               message->data,
                               message->header.data_len,
                               &n_written,
                               &error)))
  {
    g_debug (G_STRLOC ": %s: n_written %"G_GSIZE_FORMAT" differs from %d",
             G_STRFUNC, n_written, nimf_message_get_header_size () + message->header.data_len);

    if (error)
    {
      g_debug (G_STRLOC ": %s: %s", G_STRFUNC, error->message);
    }

    g_socket_close (socket, NULL);
    return FALSE;
  }

  /* debug message */
  const gchar *name = nimf_message_get_name (message);
  if (name)
    g_debug ("send: %s, icid: %d, fd: %d", name, icid, g_socket_get_fd(socket));
  else
    g_error (G_STRLOC ": unknown message type");

  return TRUE;
}

static gboolean
message_header_is_valid (const NimfMessageHeader *header)
{
  gsize size = header->data_len;

  switch (header->type)
  {
    case NIMF_MESSAGE_FILTER_EVENT:
      return size == sizeof (NimfEvent);
    case NIMF_MESSAGE_SET_CURSOR_LOCATION:
      return size == sizeof (NimfRectangle);
    case NIMF_MESSAGE_SET_USE_PREEDIT:
    case NIMF_MESSAGE_FILTER_EVENT_REPLY:
    case NIMF_MESSAGE_RETRIEVE_SURROUNDING_REPLY:
    case NIMF_MESSAGE_DELETE_SURROUNDING_REPLY:
      return size == sizeof (gboolean);
    case NIMF_MESSAGE_DELETE_SURROUNDING:
      return size == 2 * sizeof (gint);
    case NIMF_MESSAGE_COMMIT:
      return size > 0;
    case NIMF_MESSAGE_SET_SURROUNDING:
      return size > 2 * sizeof (gint);
    case NIMF_MESSAGE_PREEDIT_CHANGED:
      return size > sizeof (gint);
    case NIMF_MESSAGE_CREATE_CONTEXT:
    case NIMF_MESSAGE_CREATE_CONTEXT_REPLY:
    case NIMF_MESSAGE_DESTROY_CONTEXT:
    case NIMF_MESSAGE_DESTROY_CONTEXT_REPLY:
    case NIMF_MESSAGE_RESET:
    case NIMF_MESSAGE_RESET_REPLY:
    case NIMF_MESSAGE_FOCUS_IN:
    case NIMF_MESSAGE_FOCUS_IN_REPLY:
    case NIMF_MESSAGE_FOCUS_OUT:
    case NIMF_MESSAGE_FOCUS_OUT_REPLY:
    case NIMF_MESSAGE_SET_SURROUNDING_REPLY:
    case NIMF_MESSAGE_SET_CURSOR_LOCATION_REPLY:
    case NIMF_MESSAGE_SET_USE_PREEDIT_REPLY:
    case NIMF_MESSAGE_PREEDIT_START:
    case NIMF_MESSAGE_PREEDIT_START_REPLY:
    case NIMF_MESSAGE_PREEDIT_CHANGED_REPLY:
    case NIMF_MESSAGE_PREEDIT_END:
    case NIMF_MESSAGE_PREEDIT_END_REPLY:
    case NIMF_MESSAGE_COMMIT_REPLY:
    case NIMF_MESSAGE_RETRIEVE_SURROUNDING:
    case NIMF_MESSAGE_BEEP:
    case NIMF_MESSAGE_BEEP_REPLY:
      return size == 0;
    default:
      return FALSE;
  }
}

static gboolean
message_body_is_valid (const NimfMessage *message)
{
  gsize size = message->header.data_len;
  const gchar *data = message->data;

  if (!message_header_is_valid (&message->header))
    return FALSE;

  switch (message->header.type)
  {
    case NIMF_MESSAGE_COMMIT:
      return data[size - 1] == '\0' &&
             g_utf8_validate (data, size - 1, NULL);
    case NIMF_MESSAGE_SET_SURROUNDING:
      return data[size - 2 * sizeof (gint) - 1] == '\0' &&
             g_utf8_validate (data, size - 2 * sizeof (gint) - 1, NULL);
    case NIMF_MESSAGE_PREEDIT_CHANGED:
    {
      const gchar *end = memchr (data, '\0', size - sizeof (gint));
      return end != NULL && g_utf8_validate (data, end - data, NULL) &&
             (size - (end - data) - 1 - sizeof (gint)) % sizeof (NimfPreeditAttr) == 0;
    }
    default:
      return TRUE;
  }
}

NimfMessage *nimf_recv_message (GSocket *socket)
{
  NIMF_PROFILE_SCOPE (NIMF_PROFILE_RECEIVE, 0);
  g_debug (G_STRLOC ": %s", G_STRFUNC);

  g_autoptr(NimfMessage) message = nimf_message_new ();
  g_autoptr(GError) error = NULL;
  gsize n_read = 0;

  if (G_UNLIKELY (!recv_exact (socket,
                               (gchar *) &message->header,
                               nimf_message_get_header_size (),
                               &n_read, &error)))
  {
    g_debug (G_STRLOC ": %s: received %"G_GSIZE_FORMAT" less than %d",
             G_STRFUNC, n_read, nimf_message_get_header_size ());

    if (error)
    {
      g_debug (G_STRLOC ": %s: %s", G_STRFUNC, error->message);
    }

    return NULL;
  }

  /* Reject unknown types and invalid lengths before allocating the body. */
  if (!message_header_is_valid (&message->header))
  {
    g_debug ("Invalid message header: type=%d size=%u",
             message->header.type, message->header.data_len);
    return NULL;
  }

  if (message->header.data_len > 0)
  {
    nimf_message_set_body (message,
                           g_malloc0 (message->header.data_len),
                           message->header.data_len,
                           g_free);

    if (G_UNLIKELY (!recv_exact (socket,
                                 message->data,
                                 message->header.data_len,
                                 &n_read, &error)))
    {
      g_debug (G_STRLOC ": %s: received %"G_GSIZE_FORMAT" less than %d",
               G_STRFUNC, n_read, message->header.data_len);

      if (error)
      {
        g_debug (G_STRLOC ": %s: %s", G_STRFUNC, error->message);
      }

      return NULL;
    }
  }

  if (!message_body_is_valid (message))
  {
    g_debug ("Invalid message body: type=%d size=%u",
             message->header.type, message->header.data_len);
    return NULL;
  }

  /* debug message */
  const gchar *name = nimf_message_get_name (message);
  if (name)
    g_debug ("recv: %s, icid: %d, fd: %d", name, message->header.icid, g_socket_get_fd (socket));
  else
    g_error (G_STRLOC ": unknown message type");

  return g_steal_pointer (&message);
}
