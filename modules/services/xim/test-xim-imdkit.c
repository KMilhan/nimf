/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * test-xim-imdkit.c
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

#include <stdlib.h>
#include <string.h>
#include <glib.h>

#include "IMdkit/i18nIc.c"

static int last_sent_opcode;
static int on_incoming_calls;
static int last_ic_attr_num;
static int last_preedit_attr_num;

int
_Xi18nNeedSwap (G_GNUC_UNUSED NimfxXim *xim,
                G_GNUC_UNUSED CARD16    connect_id)
{
  return 0;
}

void
_Xi18nSendMessage (G_GNUC_UNUSED NimfxXim      *xim,
                   G_GNUC_UNUSED CARD16         connect_id,
                   CARD8                        major_opcode,
                   G_GNUC_UNUSED CARD8          minor_opcode,
                   G_GNUC_UNUSED unsigned char *data,
                   G_GNUC_UNUSED long           length)
{
  last_sent_opcode = major_opcode;
}

void
_Xi18nSetEventMask (G_GNUC_UNUSED NimfxXim *xim,
                    G_GNUC_UNUSED CARD16    connect_id,
                    G_GNUC_UNUSED CARD16    im_id,
                    G_GNUC_UNUSED CARD16    ic_id,
                    G_GNUC_UNUSED CARD32    forward_mask,
                    G_GNUC_UNUSED CARD32    sync_mask)
{
}

int
on_incoming_message (G_GNUC_UNUSED NimfxXim *xim,
                     IMProtocol             *data)
{
  on_incoming_calls++;
  if (data->major_code == XIM_CREATE_IC || data->major_code == XIM_SET_IC_VALUES)
  {
    last_ic_attr_num = data->changeic.ic_attr_num;
    last_preedit_attr_num = data->changeic.preedit_attr_num;
    data->changeic.icid = 1;
  }
  else if (data->major_code == XIM_GET_IC_VALUES)
  {
    last_ic_attr_num = data->changeic.ic_attr_num;
    last_preedit_attr_num = data->changeic.preedit_attr_num;
    for (int i = 0; i < data->changeic.ic_attr_num; i++)
    {
      data->changeic.ic_attr[i].value_length = sizeof (CARD32);
      data->changeic.ic_attr[i].value = malloc (sizeof (CARD32));
      *(CARD32 *) data->changeic.ic_attr[i].value = 0;
    }
    for (int i = 0; i < data->changeic.preedit_attr_num; i++)
    {
      data->changeic.preedit_attr[i].value_length = sizeof (CARD32);
      data->changeic.preedit_attr[i].value = malloc (sizeof (CARD32));
      *(CARD32 *) data->changeic.preedit_attr[i].value = 0;
    }
  }
  return 1;
}

static CARD16
find_ic_attr_id (NimfxXim *xim, const char *name)
{
  for (int i = 0; i < xim->address.ic_attr_num; i++)
    if (strcmp (xim->address.xic_attr[i].name, name) == 0)
      return xim->address.xic_attr[i].attribute_id;
  g_assert_not_reached ();
  return 0;
}

static void
setup_xim (NimfxXim *xim)
{
  memset (xim, 0, sizeof (*xim));
  _Xi18nInitAttrList (xim);
  last_sent_opcode = 0;
  on_incoming_calls = 0;
  last_ic_attr_num = 0;
  last_preedit_attr_num = 0;
}

static void
teardown_xim (NimfxXim *xim)
{
  free (xim->address.xim_attr);
  free (xim->address.xic_attr);
  xim->address.xim_attr = NULL;
  xim->address.xic_attr = NULL;
}

static void
test_read_ic_value_bad_lengths (void)
{
  NimfxXim xim;
  XICAttribute attrs[4];
  unsigned char buf[16];
  unsigned char value_buf[64];
  void *value_ptr;
  CARD16 number = 0;
  CARD16 spot_id;
  CARD16 font_id;
  CARD16 rect_id;
  int count;

  setup_xim (&xim);
  spot_id = find_ic_attr_id (&xim, XNSpotLocation);
  font_id = find_ic_attr_id (&xim, XNFontSet);
  rect_id = find_ic_attr_id (&xim, XNArea);

  /* Nested attribute with length 0x8000 (negative if read as INT16). */
  memset (buf, 0, sizeof (buf));
  memset (attrs, 0, sizeof (attrs));
  memcpy (buf, &spot_id, sizeof (CARD16));
  CARD16 huge_len = 0x8000;
  memcpy (buf + 2, &huge_len, sizeof (CARD16));
  value_ptr = value_buf;
  count = ReadICValue (&xim, xim.address.preeditAttr_id, 8, buf,
                       attrs, 4, &number, 0, &value_ptr);
  g_assert_cmpint (count, ==, 0);
  g_assert_cmpuint (number, ==, 0);

  /* Nested attribute length larger than remaining value_length. */
  CARD16 too_big = 20;
  memcpy (buf + 2, &too_big, sizeof (CARD16));
  value_ptr = value_buf;
  count = ReadICValue (&xim, xim.address.preeditAttr_id, 8, buf,
                       attrs, 4, &number, 0, &value_ptr);
  g_assert_cmpint (count, ==, 0);
  g_assert_cmpuint (number, ==, 0);

  /* Unknown attribute ID and truncated XFontSet/XPoint/XRectangle. */
  value_ptr = value_buf;
  g_assert_cmpint (ReadICValue (&xim, 0xfff0, 4, buf, attrs, 4, &number, 0, &value_ptr), ==, 0);

  CARD16 base_len = 32;
  memcpy (buf, &base_len, sizeof (CARD16));
  value_ptr = value_buf;
  g_assert_cmpint (ReadICValue (&xim, font_id, 4, buf, attrs, 4, &number, 0, &value_ptr), ==, 0);
  value_ptr = value_buf;
  g_assert_cmpint (ReadICValue (&xim, spot_id, 2, buf, attrs, 4, &number, 0, &value_ptr), ==, 0);
  value_ptr = value_buf;
  g_assert_cmpint (ReadICValue (&xim, rect_id, 4, buf, attrs, 4, &number, 0, &value_ptr), ==, 0);

  teardown_xim (&xim);
}

static void
test_get_ic_value_unknown_ids (void)
{
  NimfxXim xim;
  XICAttribute attrs[8];
  CARD16 filter_id;
  CARD16 spot_id;
  int n;

  setup_xim (&xim);
  filter_id = find_ic_attr_id (&xim, XNFilterEvents);
  spot_id = find_ic_attr_id (&xim, XNSpotLocation);

  /* Unknown ID inside a nested list must terminate and still read valid IDs. */
  CARD16 nested_ids[] = {
    xim.address.preeditAttr_id,
    0xfff1,
    spot_id,
    0xfff2,
    xim.address.separatorAttr_id,
    filter_id
  };
  memset (attrs, 0, sizeof (attrs));
  n = GetICValue (&xim, attrs, 8, nested_ids, G_N_ELEMENTS (nested_ids));
  g_assert_cmpint (n, ==, 1);
  g_assert_cmpuint (attrs[0].attribute_id, ==, spot_id);
  free (attrs[0].name);

  /* Unknown top-level ID via _Xi18nGetIC must advance and terminate. */
  CARD16 req_ids[] = { 0xfff1, filter_id, xim.address.preeditAttr_id, 0xfff2, spot_id };
  CARD16 byte_len = sizeof (req_ids);
  CARD16 im_id = 1;
  CARD16 ic_id = 1;
  size_t pkt_size = 6 + byte_len + IMPAD (byte_len);
  unsigned char *pkt = g_malloc0 (pkt_size);
  memcpy (pkt, &im_id, 2);
  memcpy (pkt + 2, &ic_id, 2);
  memcpy (pkt + 4, &byte_len, 2);
  memcpy (pkt + 6, req_ids, byte_len);

  IMProtocol call_data;
  memset (&call_data, 0, sizeof (call_data));
  call_data.major_code = XIM_GET_IC_VALUES;
  call_data.any.connect_id = 1;
  _Xi18nGetIC (&xim, &call_data, pkt);
  g_assert_cmpint (on_incoming_calls, ==, 1);
  g_assert_cmpint (last_ic_attr_num, ==, 1);
  g_assert_cmpint (last_preedit_attr_num, ==, 1);
  g_assert_cmpint (last_sent_opcode, ==, XIM_GET_IC_VALUES_REPLY);

  g_free (pkt);
  teardown_xim (&xim);
}

static void
test_change_and_get_ic_over_ic_size (void)
{
  NimfxXim xim;
  setup_xim (&xim);

  const int count = IC_SIZE + 5;
  CARD16 style_id = find_ic_attr_id (&xim, XNInputStyle);
  CARD16 filter_id = find_ic_attr_id (&xim, XNFilterEvents);
  CARD16 attr_len = sizeof (CARD32);
  CARD32 val = 1;
  CARD16 attr_bytes = (CARD16) (count * 8);
  unsigned char *pkt = g_malloc0 (4 + attr_bytes);
  CARD16 im_id = 1;

  memcpy (pkt, &im_id, 2);
  memcpy (pkt + 2, &attr_bytes, 2);
  for (int i = 0; i < count; i++)
  {
    unsigned char *entry = pkt + 4 + i * 8;
    memcpy (entry, &style_id, 2);
    memcpy (entry + 2, &attr_len, 2);
    memcpy (entry + 4, &val, 4);
  }

  IMProtocol call_data;
  memset (&call_data, 0, sizeof (call_data));
  call_data.major_code = XIM_CREATE_IC;
  call_data.any.connect_id = 1;
  _Xi18nChangeIC (&xim, &call_data, pkt, True);
  g_assert_cmpint (on_incoming_calls, ==, 1);
  g_assert_cmpint (last_ic_attr_num, ==, count);
  g_assert_cmpint (last_sent_opcode, ==, XIM_CREATE_IC_REPLY);
  g_free (pkt);

  /* _Xi18nGetIC with IC_SIZE + 5 attribute IDs. */
  on_incoming_calls = 0;
  last_ic_attr_num = 0;
  last_sent_opcode = 0;
  CARD16 ic_id = 1;
  CARD16 id_bytes = (CARD16) (count * sizeof (CARD16));
  pkt = g_malloc0 (6 + id_bytes + IMPAD (id_bytes));
  memcpy (pkt, &im_id, 2);
  memcpy (pkt + 2, &ic_id, 2);
  memcpy (pkt + 4, &id_bytes, 2);
  for (int i = 0; i < count; i++)
    memcpy (pkt + 6 + i * 2, &filter_id, 2);

  memset (&call_data, 0, sizeof (call_data));
  call_data.major_code = XIM_GET_IC_VALUES;
  call_data.any.connect_id = 1;
  _Xi18nGetIC (&xim, &call_data, pkt);
  g_assert_cmpint (on_incoming_calls, ==, 1);
  g_assert_cmpint (last_ic_attr_num, ==, count);
  g_assert_cmpint (last_sent_opcode, ==, XIM_GET_IC_VALUES_REPLY);
  g_free (pkt);

  teardown_xim (&xim);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/xim/imdkit/read_ic_value_bad_lengths", test_read_ic_value_bad_lengths);
  g_test_add_func ("/xim/imdkit/get_ic_value_unknown_ids", test_get_ic_value_unknown_ids);
  g_test_add_func ("/xim/imdkit/change_and_get_ic_over_ic_size", test_change_and_get_ic_over_ic_size);
  return g_test_run ();
}
