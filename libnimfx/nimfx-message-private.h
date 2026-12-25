/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-message-private.h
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

#ifndef __NIMFX_MESSAGE_H__
#define __NIMFX_MESSAGE_H__

#include <glib-object.h>
#include "nimfx-events.h"
#include <gio/gio.h>

G_BEGIN_DECLS

typedef struct _NimfxMessage       NimfxMessage;
typedef struct _NimfxMessageHeader NimfxMessageHeader;

typedef enum
{
  NIMFX_MESSAGE_NONE = 0,
  /* im methods */
  NIMFX_MESSAGE_CREATE_CONTEXT,
  NIMFX_MESSAGE_CREATE_CONTEXT_REPLY,
  NIMFX_MESSAGE_DESTROY_CONTEXT,
  NIMFX_MESSAGE_DESTROY_CONTEXT_REPLY,
  NIMFX_MESSAGE_FILTER_EVENT,
  NIMFX_MESSAGE_FILTER_EVENT_REPLY,
  NIMFX_MESSAGE_RESET,
  NIMFX_MESSAGE_RESET_REPLY,
  NIMFX_MESSAGE_FOCUS_IN,
  NIMFX_MESSAGE_FOCUS_IN_REPLY,
  NIMFX_MESSAGE_FOCUS_OUT,
  NIMFX_MESSAGE_FOCUS_OUT_REPLY,
  NIMFX_MESSAGE_SET_SURROUNDING,
  NIMFX_MESSAGE_SET_SURROUNDING_REPLY,
  NIMFX_MESSAGE_SET_CURSOR_LOCATION,
  NIMFX_MESSAGE_SET_CURSOR_LOCATION_REPLY,
  NIMFX_MESSAGE_SET_USE_PREEDIT,
  NIMFX_MESSAGE_SET_USE_PREEDIT_REPLY,
  /* context signals */
  NIMFX_MESSAGE_PREEDIT_START,
  NIMFX_MESSAGE_PREEDIT_START_REPLY,
  NIMFX_MESSAGE_PREEDIT_END,
  NIMFX_MESSAGE_PREEDIT_END_REPLY,
  NIMFX_MESSAGE_PREEDIT_CHANGED,
  NIMFX_MESSAGE_PREEDIT_CHANGED_REPLY,
  NIMFX_MESSAGE_COMMIT,
  NIMFX_MESSAGE_COMMIT_REPLY,
  NIMFX_MESSAGE_RETRIEVE_SURROUNDING,
  NIMFX_MESSAGE_RETRIEVE_SURROUNDING_REPLY,
  NIMFX_MESSAGE_DELETE_SURROUNDING,
  NIMFX_MESSAGE_DELETE_SURROUNDING_REPLY,
  /* misc */
  NIMFX_MESSAGE_BEEP,
  NIMFX_MESSAGE_BEEP_REPLY,
  /* Add new types here. Programs that run during an upgrade keep the old
   * library, so the numbers above must not change. */
  NIMFX_MESSAGE_SET_PASSWORD_MODE,
  NIMFX_MESSAGE_SET_PASSWORD_MODE_REPLY,
} NimfxMessageType;

struct _NimfxMessageHeader
{
  guint16          icid;
  NimfxMessageType type;
  guint16          data_len;
};

struct _NimfxMessage
{
  NimfxMessageHeader  header;
  gchar              *data;
  GDestroyNotify      data_destroy_func;
  gint                ref_count;
};

typedef struct _NimfxResult NimfxResult;

struct _NimfxResult
{
  gboolean      is_dispatched;
  gboolean      cancelled;
  NimfxMessage *reply;
  GQueue        pending_replies;
  gint          ref_count;
};

NimfxMessage  *nimfx_message_new              (void);
NimfxMessage  *nimfx_message_new_full         (NimfxMessageType  type,
                                               guint16           im_id,
                                               gpointer          data,
                                               guint16           data_len,
                                               GDestroyNotify    data_destroy_func);
NimfxMessage  *nimfx_message_ref              (NimfxMessage     *message);
void           nimfx_message_unref            (NimfxMessage     *message);
const NimfxMessageHeader *
              nimfx_message_get_header       (NimfxMessage     *message);
guint16       nimfx_message_get_header_size  (void);
void          nimfx_message_set_body         (NimfxMessage     *message,
                                              gchar            *data,
                                              guint16           data_len,
                                              GDestroyNotify    data_destroy_func);
const gchar  *nimfx_message_get_body         (NimfxMessage     *message);
guint16       nimfx_message_get_body_size    (NimfxMessage     *message);
const gchar  *nimfx_message_get_name         (NimfxMessage     *message);
const gchar  *nimfx_message_get_name_by_type (NimfxMessageType  type);

NimfxResult  *nimfx_result_new             (void);
NimfxResult  *nimfx_result_ref             (NimfxResult *result);
void          nimfx_result_unref           (NimfxResult *result);
void          nimfx_result_push_reply      (NimfxResult      *result,
                                            NimfxMessage     *reply);
NimfxMessage *nimfx_result_wait_reply      (NimfxResult      *result,
                                            GMainContext     *main_context,
                                            guint16           icid,
                                            NimfxMessageType  type);
void          nimfx_result_iteration_until (NimfxResult      *result,
                                            GMainContext     *main_context,
                                            guint16           icid,
                                            NimfxMessageType  type);
gboolean      nimfx_send_message           (GSocket          *socket,
                                            guint16           im_id,
                                            NimfxMessageType  type,
                                            gpointer          data,
                                            gsize             data_len,
                                            GDestroyNotify    data_destroy_func);
NimfxMessage *nimfx_recv_message           (GSocket          *socket);


G_DEFINE_AUTOPTR_CLEANUP_FUNC (NimfxMessage, nimfx_message_unref)
G_DEFINE_AUTOPTR_CLEANUP_FUNC (NimfxResult, nimfx_result_unref)

G_END_DECLS

#endif /* __NIMFX_MESSAGE_H__ */
