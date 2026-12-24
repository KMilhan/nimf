/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/******************************************************************

         Copyright 1994, 1995 by Sun Microsystems, Inc.
         Copyright 1993, 1994 by Hewlett-Packard Company

Permission to use, copy, modify, distribute, and sell this software
and its documentation for any purpose is hereby granted without fee,
provided that the above copyright notice appear in all copies and
that both that copyright notice and this permission notice appear
in supporting documentation, and that the name of Sun Microsystems, Inc.
and Hewlett-Packard not be used in advertising or publicity pertaining to
distribution of the software without specific, written prior permission.
Sun Microsystems, Inc. and Hewlett-Packard make no representations about
the suitability of this software for any purpose.  It is provided "as is"
without express or implied warranty.

SUN MICROSYSTEMS INC. AND HEWLETT-PACKARD COMPANY DISCLAIMS ALL
WARRANTIES WITH REGARD TO THIS SOFTWARE, INCLUDING ALL IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS, IN NO EVENT SHALL
SUN MICROSYSTEMS, INC. AND HEWLETT-PACKARD COMPANY BE LIABLE FOR ANY
SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES WHATSOEVER
RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION OF
CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR
IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.

  Author: Hidetoshi Tajima(tajima@Eng.Sun.COM) Sun Microsystems, Inc.

    This version tidied and debugged by Steve Underwood May 1999

******************************************************************/

#include <X11/Xlib.h>
#include "Xi18n.h"
#include "FrameMgr.h"
#include "XimFunc.h"
#include "nimfx-xim.h"

#define IC_SIZE 64

extern int
on_incoming_message (NimfxXim   *xim,
                     IMProtocol *data);

/* Set IC values */
static void SetCardAttribute (XICAttribute *value_ret,
                              char *p,
                              XICAttr *ic_attr,
                              int value_length,
                              int need_swap,
                              void **value_buf)
{
    FrameMgr fm;

    /*endif*/
    if (value_length == sizeof (CARD8))
    {
        memmove (*value_buf, p, value_length);
    }
    else if (value_length == sizeof (CARD16))
    {
        INT16 value;
        extern XimFrameRec short_fr[];

        fm = FrameMgrInit (short_fr, (char *) p, need_swap);
        /* get data */
        FrameMgrGetToken (fm, value);
        FrameMgrFree (fm);
        memmove (*value_buf, &value, value_length);
    }
    else if (value_length == sizeof(CARD32))
    {
        INT32 value;
        extern XimFrameRec long_fr[];

        fm = FrameMgrInit (long_fr, (char *) p, need_swap);
        /* get data */
        FrameMgrGetToken (fm, value);
        FrameMgrFree (fm);
        memmove (*value_buf, &value, value_length);
    }
    /*endif*/
    value_ret->attribute_id = ic_attr->attribute_id;
    value_ret->name = ic_attr->name;
    value_ret->name_length = ic_attr->length;
    value_ret->type = ic_attr->type;
    value_ret->value_length = value_length;
    value_ret->value = *value_buf;

    *value_buf += value_length;
}

static int SetFontAttribute (XICAttribute *value_ret,
                             char *p,
                             XICAttr *ic_attr,
                             int value_length,
                             int need_swap,
                             void **value_buf)
{
    char *base_name = NULL;
    CARD16 base_length = 0;
    FrameMgr fm;
    extern XimFrameRec fontset_fr[];

    if (value_length < (int) sizeof (CARD16))
        return 0;

    fm = FrameMgrInit (fontset_fr, (char *) p, need_swap);
    /* get data */
    FrameMgrGetToken (fm, base_length);
    if ((size_t) base_length > (size_t) value_length - sizeof (CARD16))
    {
        FrameMgrFree (fm);
        return 0;
    }
    FrameMgrSetSize (fm, base_length);

    /*endif*/
    FrameMgrGetToken (fm, base_name);
    FrameMgrFree(fm);
    if (base_length > 0 && base_name != NULL)
        strncpy ((char *) (*value_buf), base_name, base_length);
    ((char *) *value_buf)[base_length] = (char) 0;

    value_ret->attribute_id = ic_attr->attribute_id;
    value_ret->name = ic_attr->name;
    value_ret->name_length = ic_attr->length;
    value_ret->type = ic_attr->type;
    value_ret->value_length = value_length;
    value_ret->value = *value_buf;

    *value_buf += (base_length + 1);
    return 1;
}

static void SetPointAttribute (XICAttribute *value_ret,
                               char *p,
                               XICAttr *ic_attr,
                               int value_length,
                               int need_swap,
                               void **value_buf)
{
    XPoint *buf;
    FrameMgr fm;
    extern XimFrameRec xpoint_fr[];

    buf = (XPoint *) (*value_buf);

    fm = FrameMgrInit (xpoint_fr, (char *) p, need_swap);
    /* get data */
    FrameMgrGetToken (fm, buf->x);
    FrameMgrGetToken (fm, buf->y);
    FrameMgrFree (fm);

    value_ret->attribute_id = ic_attr->attribute_id;
    value_ret->name = ic_attr->name;
    value_ret->name_length = ic_attr->length;
    value_ret->type = ic_attr->type;
    value_ret->value_length = value_length;
    value_ret->value = (char *) buf;

    *value_buf += value_length;
}

static void SetRectAttribute (XICAttribute *value_ret,
                              char *p,
                              XICAttr *ic_attr,
                              int value_length,
                              int need_swap,
                              void **value_buf)
{
    XRectangle *buf;
    FrameMgr fm;
    extern XimFrameRec xrectangle_fr[];

    buf = (XRectangle *) (*value_buf);

    fm = FrameMgrInit (xrectangle_fr, (char *) p, need_swap);
    /* get data */
    FrameMgrGetToken (fm, buf->x);
    FrameMgrGetToken (fm, buf->y);
    FrameMgrGetToken (fm, buf->width);
    FrameMgrGetToken (fm, buf->height);
    FrameMgrFree (fm);

    value_ret->attribute_id = ic_attr->attribute_id;
    value_ret->name = ic_attr->name;
    value_ret->name_length = ic_attr->length;
    value_ret->type = ic_attr->type;
    value_ret->value_length = value_length;
    value_ret->value = (char *) buf;

    *value_buf += value_length;
}

/* get IC values */
static void GetAttrHeader (unsigned char *rec,
                           XICAttribute *list,
                           int need_swap)
{
    FrameMgr fm;
    extern XimFrameRec attr_head_fr[];

    fm = FrameMgrInit (attr_head_fr, (char *) rec, need_swap);
    /* put data */
    FrameMgrPutToken (fm, list->attribute_id);
    FrameMgrPutToken (fm, list->value_length);
    FrameMgrFree (fm);
}

static void GetCardAttribute (char *rec, XICAttribute *list, int need_swap)
{
    FrameMgr fm;
    unsigned char *recp = (unsigned char *) rec;

    GetAttrHeader (recp, list, need_swap);
    recp += sizeof (CARD16)*2;

    if (list->value_length == sizeof (CARD8))
    {
        memmove (recp, list->value, list->value_length);
    }
    else if (list->value_length == sizeof (CARD16))
    {
        INT16 *value = (INT16 *) list->value;
        extern XimFrameRec short_fr[];

        fm = FrameMgrInit (short_fr, (char *) recp, need_swap);
        /* put data */
        FrameMgrPutToken (fm, *value);
        FrameMgrFree (fm);
    }
    else if (list->value_length == sizeof (CARD32))
    {
        INT32 *value = (INT32 *) list->value;
        extern XimFrameRec long_fr[];

        fm = FrameMgrInit (long_fr, (char *) recp, need_swap);
        /* put data */
        FrameMgrPutToken (fm, *value);
        FrameMgrFree (fm);
    }
    /*endif*/
}

static void GetFontAttribute(char *rec, XICAttribute *list, int need_swap)
{
    FrameMgr fm;
    extern XimFrameRec fontset_fr[];
    char *base_name = (char *) list->value;
    unsigned char *recp = (unsigned char *) rec;

    GetAttrHeader (recp, list, need_swap);
    recp += sizeof (CARD16)*2;

    fm = FrameMgrInit (fontset_fr, (char *)recp, need_swap);
    /* put data */
    FrameMgrSetSize (fm, list->value_length);
    FrameMgrPutToken (fm, list->value_length);
    FrameMgrPutToken (fm, base_name);
    FrameMgrFree (fm);
}

static void GetRectAttribute (char *rec, XICAttribute *list, int need_swap)
{
    FrameMgr fm;
    extern XimFrameRec xrectangle_fr[];
    XRectangle *rect = (XRectangle *) list->value;
    unsigned char *recp = (unsigned char *) rec;

    GetAttrHeader (recp, list, need_swap);
    recp += sizeof(CARD16)*2;

    fm = FrameMgrInit (xrectangle_fr, (char *) recp, need_swap);
    /* put data */
    FrameMgrPutToken (fm, rect->x);
    FrameMgrPutToken (fm, rect->y);
    FrameMgrPutToken (fm, rect->width);
    FrameMgrPutToken (fm, rect->height);
    FrameMgrFree (fm);
}

static void GetPointAttribute (char *rec, XICAttribute *list, int need_swap)
{
    FrameMgr fm;
    extern XimFrameRec xpoint_fr[];
    XPoint *rect = (XPoint *) list->value;
    unsigned char *recp = (unsigned char *) rec;

    GetAttrHeader (recp, list, need_swap);
    recp += sizeof(CARD16)*2;

    fm = FrameMgrInit (xpoint_fr, (char *) recp, need_swap);
    /* put data */
    FrameMgrPutToken (fm, rect->x);
    FrameMgrPutToken (fm, rect->y);
    FrameMgrFree (fm);
}

static int ensure_ic_attr_capacity (XICAttribute **arr,
                                    size_t *cap,
                                    size_t needed)
{
    size_t new_cap;
    XICAttribute *tmp;

    if (needed <= *cap)
        return 1;

    new_cap = *cap ? *cap : IC_SIZE;
    while (new_cap < needed)
    {
        if (new_cap > (size_t) -1 / (2 * sizeof (XICAttribute)))
            return 0;
        new_cap *= 2;
    }

    tmp = (XICAttribute *) realloc (*arr, sizeof (XICAttribute) * new_cap);
    if (!tmp)
        return 0;

    memset (tmp + *cap, 0, sizeof (XICAttribute) * (new_cap - *cap));
    *arr = tmp;
    *cap = new_cap;
    return 1;
}

static int ReadICValue (NimfxXim *xim,
                        CARD16 icvalue_id,
                        int value_length,
                        void *p,
                        XICAttribute *value_ret,
                        int max_attrs,
                        CARD16 *number_ret,
                        int need_swap,
                        void **value_buf)
{
    XICAttr *ic_attr = xim->address.xic_attr;
    int i;

    *number_ret = (CARD16) 0;

    if (value_length < 0 || max_attrs <= 0 || p == NULL || value_ret == NULL)
        return 0;

    for (i = 0;  i < xim->address.ic_attr_num;  i++, ic_attr++)
    {
        if (ic_attr->attribute_id == icvalue_id)
            break;
        /*endif*/
    }
    /*endfor*/
    if (i >= xim->address.ic_attr_num)
        return 0;

    switch (ic_attr->type)
    {
    case XimType_NEST:
        {
            size_t total_length = 0;
            size_t header_size = sizeof (CARD16) * 2;
            CARD16 attribute_ID = 0;
            CARD16 attribute_length = 0;
            unsigned char *p1 = (unsigned char *) p;
            CARD16 ic_len = 0;
            CARD16 number = 0;
            FrameMgr fm;
            extern XimFrameRec attr_head_fr[];

            while (total_length < (size_t) value_length && (int) ic_len < max_attrs)
            {
                size_t remaining = (size_t) value_length - total_length;
                size_t attr_len;
                size_t pad;
                size_t step;

                if (remaining < header_size)
                    break;

                fm = FrameMgrInit (attr_head_fr, (char *) p1, need_swap);
                /* get data */
                FrameMgrGetToken (fm, attribute_ID);
                FrameMgrGetToken (fm, attribute_length);
                FrameMgrFree (fm);

                attr_len = (size_t) attribute_length;
                pad = IMPAD (attr_len);
                if (attr_len > remaining - header_size ||
                    pad > remaining - header_size - attr_len)
                    break;

                step = header_size + attr_len + pad;
                p1 += header_size;
                ReadICValue (xim,
                             attribute_ID,
                             (int) attr_len,
                             p1,
                             (value_ret + ic_len),
                             max_attrs - (int) ic_len,
                             &number,
                             need_swap,
                             value_buf);
                ic_len += number;
                *number_ret += number;
                p1 += attr_len + pad;
                total_length += step;
            }
	    /*endwhile*/
            return ic_len;
        }

    case XimType_CARD8:
    case XimType_CARD16:
    case XimType_CARD32:
    case XimType_Window:
        if (value_length != (int) sizeof (CARD8) &&
            value_length != (int) sizeof (CARD16) &&
            value_length != (int) sizeof (CARD32))
            return 0;
        SetCardAttribute (value_ret, p, ic_attr, value_length, need_swap, value_buf);
        *number_ret = (CARD16) 1;
        return *number_ret;

    case XimType_XFontSet:
        if (!SetFontAttribute (value_ret, p, ic_attr, value_length, need_swap, value_buf))
            return 0;
        *number_ret = (CARD16) 1;
        return *number_ret;

    case XimType_XRectangle:
        if (value_length < (int) (sizeof (CARD16) * 4))
            return 0;
        SetRectAttribute (value_ret, p, ic_attr, value_length, need_swap, value_buf);
        *number_ret = (CARD16) 1;
        return *number_ret;

    case XimType_XPoint:
        if (value_length < (int) (sizeof (CARD16) * 2))
            return 0;
        SetPointAttribute(value_ret, p, ic_attr, value_length, need_swap, value_buf);
        *number_ret = (CARD16) 1;
        return *number_ret;
    }
    /*endswitch*/
    return 0;
}

static XICAttribute *CreateNestedList (CARD16 attr_id,
                                       XICAttribute *list,
                                       int number,
                                       int need_swap)
{
    XICAttribute *nest_list = NULL;
    register int i;
    char *values = NULL;
    char *valuesp;
    int value_length = 0;

    if (number == 0)
        return NULL;
    /*endif*/
    for (i = 0;  i < number;  i++)
    {
        value_length += sizeof (CARD16)*2;
        value_length += list[i].value_length;
        value_length += IMPAD (list[i].value_length);
    }
    /*endfor*/
    if ((values = (char *) malloc (value_length)) == NULL)
        return NULL;
    /*endif*/
    memset (values, 0, value_length);

    valuesp = values;
    for (i = 0;  i < number;  i++)
    {
        switch (list[i].type)
        {
        case XimType_CARD8:
        case XimType_CARD16:
        case XimType_CARD32:
        case XimType_Window:
            GetCardAttribute (valuesp, &list[i], need_swap);
            break;

        case XimType_XFontSet:
            GetFontAttribute (valuesp, &list[i], need_swap);
            break;

        case XimType_XRectangle:
            GetRectAttribute (valuesp, &list[i], need_swap);
            break;

        case XimType_XPoint:
            GetPointAttribute (valuesp, &list[i], need_swap);
            break;

#if 0
        case XimType_XIMHotKeyTriggers:
            GetHotKeyAttribute (valuesp, &list[i], need_swap);
            break;
#endif
        }
        /*endswitch*/
        valuesp += sizeof (CARD16)*2;
        valuesp += list[i].value_length;
        valuesp += IMPAD(list[i].value_length);
    }
    /*endfor*/

    nest_list = g_new0 (XICAttribute, 1);
    /*endif*/
    memset (nest_list, 0, sizeof (XICAttribute));
    nest_list->value = g_malloc0 (value_length);
    /*endif*/
    memset (nest_list->value, 0, value_length);

    nest_list->attribute_id = attr_id;
    nest_list->value_length = value_length;
    memmove (nest_list->value, values, value_length);

    XFree (values);
    return nest_list;
}

static Bool IsNestedList (NimfxXim *xim, CARD16 icvalue_id)
{
    XICAttr *ic_attr = xim->address.xic_attr;
    int i;

    for (i = 0;  i < xim->address.ic_attr_num;  i++, ic_attr++)
    {
        if (ic_attr->attribute_id == icvalue_id)
        {
            if (ic_attr->type == XimType_NEST)
                return True;
            /*endif*/
            return False;
        }
        /*endif*/
    }
    /*endfor*/
    return False;
}

static Bool IsSeparator (NimfxXim *xim, CARD16 icvalue_id)
{
    return (xim->address.separatorAttr_id == icvalue_id);
}

static int GetICValue (NimfxXim *xim,
                       XICAttribute *attr_ret,
                       int max_attrs,
                       CARD16 *id_list,
                       int list_num)
{
    XICAttr *xic_attr = xim->address.xic_attr;
    register int i;
    register int j;
    register int n;

    i =
    n = 0;
    if (list_num <= 0 || max_attrs <= 0 || id_list == NULL || attr_ret == NULL)
        return 0;

    if (IsNestedList (xim, id_list[i]))
    {
        i++;
        while (i < list_num  &&  !IsSeparator (xim, id_list[i]))
        {
            if (n < max_attrs)
            {
                for (j = 0;  j < xim->address.ic_attr_num;  j++)
                {
                    if (xic_attr[j].attribute_id == id_list[i])
                    {
                        attr_ret[n].attribute_id = xic_attr[j].attribute_id;
                        attr_ret[n].name_length = xic_attr[j].length;
                        attr_ret[n].name = malloc (xic_attr[j].length + 1);
                        if (attr_ret[n].name != NULL)
                        {
                            strcpy (attr_ret[n].name, xic_attr[j].name);
                            attr_ret[n].type = xic_attr[j].type;
                            n++;
                        }
                        break;
                    }
                    /*endif*/
                }
                /*endfor*/
            }
            /* Always advance past unknown or unallocated IDs. */
            i++;
        }
        /*endwhile*/
    }
    else
    {
        for (j = 0;  j < xim->address.ic_attr_num;  j++)
        {
            if (xic_attr[j].attribute_id == id_list[i])
            {
                attr_ret[n].attribute_id = xic_attr[j].attribute_id;
                attr_ret[n].name_length = xic_attr[j].length;
                attr_ret[n].name = malloc (xic_attr[j].length + 1);
                if (attr_ret[n].name != NULL)
                {
                    strcpy (attr_ret[n].name, xic_attr[j].name);
                    attr_ret[n].type = xic_attr[j].type;
                    n++;
                }
                break;
            }
            /*endif*/
        }
        /*endfor*/
    }
    /*endif*/
    return n;
}

static void SwapAttributes (XICAttribute *list,
			   int number){
    FrameMgr fm;
    CARD16 c16;
    extern XimFrameRec short_fr[];
    CARD32 c32;
    extern XimFrameRec long_fr[];
    XPoint xpoint;
    extern XimFrameRec xpoint_fr[];
    XRectangle xrect;
    extern XimFrameRec xrectangle_fr[];
    int i;

    for (i = 0; i < number; ++i, ++list) {
	if (list->value == NULL)
	    continue;
	switch (list->type) {
	case XimType_CARD16:
	    fm = FrameMgrInit (short_fr, (char *)list->value, 1);
	    FrameMgrGetToken (fm, c16);
	    memmove(list->value, &c16, sizeof(CARD16));
	    FrameMgrFree (fm);
	    break;
	case XimType_CARD32:
	case XimType_Window:
	    fm = FrameMgrInit (long_fr, (char *)list->value, 1);
	    FrameMgrGetToken (fm, c32);
	    memmove(list->value, &c32, sizeof(CARD32));
	    FrameMgrFree (fm);
	    break;
	case XimType_XRectangle:
	    fm = FrameMgrInit (xrectangle_fr, (char *)list->value, 1);
	    FrameMgrGetToken (fm, xrect);
	    memmove(list->value, &xrect, sizeof(XRectangle));
	    FrameMgrFree (fm);
	    break;
	case XimType_XPoint:
	    fm = FrameMgrInit (xpoint_fr, (char *)list->value, 1);
	    FrameMgrGetToken (fm, xpoint);
	    memmove(list->value, &xpoint, sizeof(XPoint));
	    FrameMgrFree (fm);
	    break;
	default:
	    break;
	}
    }
}

/* called from CreateICMessageProc and SetICValueMessageProc */
void _Xi18nChangeIC (NimfxXim *xim,
                     IMProtocol *call_data,
                     unsigned char *p,
                     int create_flag)
{
    FrameMgr fm;
    FmStatus status;
    CARD16 byte_length = 0;
    size_t remaining;
    register int total_size;
    unsigned char *reply = NULL;
    register int i;
    int attrib_num = 0;
    size_t attrib_cap = IC_SIZE;
    XICAttribute *attrib_list = NULL;
    XICAttribute *pre_attr = NULL;
    XICAttribute *sts_attr = NULL;
    XICAttribute *ic_attr = NULL;
    size_t pre_cap = 0;
    size_t sts_cap = 0;
    size_t ic_cap = 0;
    CARD16 preedit_ic_num = 0;
    CARD16 status_ic_num = 0;
    CARD16 ic_num = 0;
    CARD16 connect_id = call_data->any.connect_id;
    IMChangeICStruct *changeic = (IMChangeICStruct *) &call_data->changeic;
    extern XimFrameRec create_ic_fr[];
    extern XimFrameRec create_ic_reply_fr[];
    extern XimFrameRec set_ic_values_fr[];
    extern XimFrameRec set_ic_values_reply_fr[];
    CARD16 input_method_ID;

    void *value_buf = NULL;
    void *value_buf_ptr;

    size_t total_value_length = 0;

    if (create_flag == True)
    {
        fm = FrameMgrInit (create_ic_fr,
                           (char *) p,
                           _Xi18nNeedSwap (xim, connect_id));
        /* get data */
        FrameMgrGetToken (fm, input_method_ID);
        FrameMgrGetToken (fm, byte_length);
    }
    else
    {
        fm = FrameMgrInit (set_ic_values_fr,
                           (char *) p,
                           _Xi18nNeedSwap (xim, connect_id));
        /* get data */
        FrameMgrGetToken (fm, input_method_ID);
        FrameMgrGetToken (fm, changeic->icid);
        FrameMgrGetToken (fm, byte_length);
    }
    /*endif*/
    remaining = byte_length;
    attrib_list = (XICAttribute *) calloc (attrib_cap, sizeof (XICAttribute));
    if (!attrib_list)
    {
        FrameMgrFree (fm);
        _Xi18nSendMessage (xim, connect_id, XIM_ERROR, 0, 0, 0);
        return;
    }
    /*endif*/

    while (FrameMgrIsIterLoopEnd (fm, &status) == False)
    {
        void *value = NULL;
        CARD16 attr_id = 0;
        CARD16 value_length = 0;
        size_t pad;

        if (remaining < sizeof (CARD16) * 2)
            goto error;
        if (FrameMgrGetToken (fm, attr_id) != FmSuccess ||
            FrameMgrGetToken (fm, value_length) != FmSuccess)
            goto error;
        remaining -= sizeof (CARD16) * 2;
        pad = IMPAD (value_length);
        if ((size_t) value_length > remaining ||
            pad > remaining - (size_t) value_length)
            goto error;
        remaining -= (size_t) value_length + pad;

        if (!ensure_ic_attr_capacity (&attrib_list, &attrib_cap,
                                      (size_t) attrib_num + 1))
            goto error;

        FrameMgrSetSize (fm, value_length);
        attrib_list[attrib_num].attribute_id = attr_id;
        attrib_list[attrib_num].value_length = value_length;
        if (FrameMgrGetToken (fm, value) != FmSuccess)
            goto error;
        attrib_list[attrib_num].value = (void *) malloc ((size_t) value_length + 1);
        if (!attrib_list[attrib_num].value)
            goto error;
        if (value_length > 0 && value != NULL)
            memmove (attrib_list[attrib_num].value, value, value_length);
        ((char *) attrib_list[attrib_num].value)[value_length] = '\0';
        attrib_num++;
        total_value_length += (size_t) value_length + 1;
    }
    /*endwhile*/

    value_buf = (void *) malloc (total_value_length > 0 ? total_value_length : 1);
    value_buf_ptr = value_buf;

    if (!value_buf)
        goto error;

    for (i = 0;  i < attrib_num;  i++)
    {
        CARD16 number = 0;

        if (IsNestedList (xim, attrib_list[i].attribute_id))
        {
            size_t max_nested = (size_t) attrib_list[i].value_length /
                                (sizeof (CARD16) * 2);

            if (max_nested == 0)
                continue;

            if (attrib_list[i].attribute_id
                == xim->address.preeditAttr_id)
            {
                if (!ensure_ic_attr_capacity (&pre_attr, &pre_cap,
                                              (size_t) preedit_ic_num + max_nested))
                    goto error;
                ReadICValue (xim,
                             attrib_list[i].attribute_id,
                             attrib_list[i].value_length,
                             attrib_list[i].value,
                             &pre_attr[preedit_ic_num],
                             (int) max_nested,
                             &number,
                             _Xi18nNeedSwap (xim, connect_id),
                             &value_buf_ptr);
                preedit_ic_num += number;
            }
            else if (attrib_list[i].attribute_id == xim->address.statusAttr_id)
            {
                if (!ensure_ic_attr_capacity (&sts_attr, &sts_cap,
                                              (size_t) status_ic_num + max_nested))
                    goto error;
                ReadICValue (xim,
                             attrib_list[i].attribute_id,
                             attrib_list[i].value_length,
                             attrib_list[i].value,
                             &sts_attr[status_ic_num],
                             (int) max_nested,
                             &number,
                             _Xi18nNeedSwap (xim, connect_id),
                             &value_buf_ptr);
                status_ic_num += number;
            }
            else
            {
                /* another nested list.. possible? */
            }
            /*endif*/
        }
        else
        {
            if (!ensure_ic_attr_capacity (&ic_attr, &ic_cap,
                                          (size_t) ic_num + 1))
                goto error;
            ReadICValue (xim,
                         attrib_list[i].attribute_id,
                         attrib_list[i].value_length,
                         attrib_list[i].value,
                         &ic_attr[ic_num],
                         1,
                         &number,
                         _Xi18nNeedSwap (xim, connect_id),
                         &value_buf_ptr);
            ic_num += number;
        }
        /*endif*/
    }
    /*endfor*/
    for (i = 0;  i < attrib_num;  i++)
        XFree (attrib_list[i].value);
    /*endfor*/
    XFree (attrib_list);
    attrib_list = NULL;

    FrameMgrFree (fm);
    fm = NULL;

    changeic->preedit_attr_num = preedit_ic_num;
    changeic->status_attr_num = status_ic_num;
    changeic->ic_attr_num = ic_num;
    changeic->preedit_attr = pre_attr;
    changeic->status_attr = sts_attr;
    changeic->ic_attr = ic_attr;

    if (!on_incoming_message (xim, call_data))
    {
        XFree (value_buf);
        XFree (pre_attr);
        XFree (sts_attr);
        XFree (ic_attr);
        _Xi18nSendMessage (xim, connect_id, XIM_ERROR, 0, 0, 0);
        return;
    }

    XFree (value_buf);
    XFree (pre_attr);
    XFree (sts_attr);
    XFree (ic_attr);
    value_buf = NULL;
    pre_attr = NULL;
    sts_attr = NULL;
    ic_attr = NULL;

    /*endif*/
    if (create_flag == True)
    {
        fm = FrameMgrInit (create_ic_reply_fr,
                           NULL,
                           _Xi18nNeedSwap (xim, connect_id));
    }
    else
    {
        fm = FrameMgrInit (set_ic_values_reply_fr,
                           NULL,
                           _Xi18nNeedSwap (xim, connect_id));
    }
    /*endif*/
    total_size = FrameMgrGetTotalSize (fm);
    reply = (unsigned char *) malloc (total_size);

    if (!reply)
    {
        FrameMgrFree (fm);
        _Xi18nSendMessage (xim, connect_id, XIM_ERROR, 0, 0, 0);
        return;
    }
    /*endif*/
    memset (reply, 0, total_size);
    FrameMgrSetBuffer (fm, reply);

    FrameMgrPutToken (fm, input_method_ID);
    FrameMgrPutToken (fm, changeic->icid);

    if (create_flag == True)
    {
        _Xi18nSendMessage (xim,
                           connect_id,
                           XIM_CREATE_IC_REPLY,
                           0,
                           reply,
                           total_size);
    }
    else
    {
        _Xi18nSendMessage (xim,
                           connect_id,
                           XIM_SET_IC_VALUES_REPLY,
                           0,
                           reply,
                           total_size);
    }
    /*endif*/
    if (create_flag == True)
    {
	/* static event flow is default */
	_Xi18nSetEventMask (xim,
			    connect_id,
			    input_method_ID,
			    changeic->icid,
			    xim->im_event_mask,
			    ~xim->im_event_mask);
    }
    /*endif*/
    FrameMgrFree (fm);
    XFree(reply);
    return;

error:
    if (fm)
        FrameMgrFree (fm);
    if (attrib_list)
    {
        for (i = 0;  i < attrib_num;  i++)
            XFree (attrib_list[i].value);
        XFree (attrib_list);
    }
    XFree (value_buf);
    XFree (pre_attr);
    XFree (sts_attr);
    XFree (ic_attr);
    _Xi18nSendMessage (xim, connect_id, XIM_ERROR, 0, 0, 0);
}

/* called from GetICValueMessageProc */
void _Xi18nGetIC (NimfxXim *xim, IMProtocol *call_data, unsigned char *p)
{
    FrameMgr fm;
    FmStatus status;
    extern XimFrameRec get_ic_values_fr[];
    extern XimFrameRec get_ic_values_reply_fr[];
    CARD16 byte_length = 0;
    register int total_size;
    unsigned char *reply = NULL;
    XICAttribute *preedit_ret = NULL;
    XICAttribute *status_ret = NULL;
    register int i;
    register int number;
    int max_ids;
    int iter_count;
    CARD16 *attrID_list = NULL;
    XICAttribute *pre_attr = NULL;
    XICAttribute *sts_attr = NULL;
    XICAttribute *ic_attr = NULL;
    CARD16 pre_count = 0;
    CARD16 sts_count = 0;
    CARD16 ic_count = 0;
    IMChangeICStruct *getic = (IMChangeICStruct *) &call_data->changeic;
    CARD16 connect_id = call_data->any.connect_id;
    CARD16 input_method_ID;

    fm = FrameMgrInit (get_ic_values_fr,
                       (char *) p,
                       _Xi18nNeedSwap (xim, connect_id));

    /* get data */
    FrameMgrGetToken (fm, input_method_ID);
    FrameMgrGetToken (fm, getic->icid);
    FrameMgrGetToken (fm, byte_length);

    max_ids = byte_length / (int) sizeof (CARD16);
    if (max_ids > 0)
    {
        attrID_list = (CARD16 *) calloc ((size_t) max_ids, sizeof (CARD16));
        pre_attr = (XICAttribute *) calloc ((size_t) max_ids, sizeof (XICAttribute));
        sts_attr = (XICAttribute *) calloc ((size_t) max_ids, sizeof (XICAttribute));
        ic_attr = (XICAttribute *) calloc ((size_t) max_ids, sizeof (XICAttribute));
        if (!attrID_list || !pre_attr || !sts_attr || !ic_attr)
        {
            XFree (attrID_list);
            XFree (pre_attr);
            XFree (sts_attr);
            XFree (ic_attr);
            FrameMgrFree (fm);
            _Xi18nSendMessage (xim, connect_id, XIM_ERROR, 0, 0, 0);
            return;
        }
    }

    number = 0;
    while (number < max_ids && FrameMgrIsIterLoopEnd (fm, &status) == False)
    {
        if (FrameMgrGetToken (fm, attrID_list[number]) != FmSuccess)
            break;
        number++;
    }
    /*endwhile*/
    FrameMgrFree (fm);

    i = 0;
    while (i < number)
    {
        int read_number;

        if (IsNestedList (xim, attrID_list[i]))
        {
            if (attrID_list[i] == xim->address.preeditAttr_id)
            {
                read_number = GetICValue (xim,
                                          &pre_attr[pre_count],
                                          max_ids - (int) pre_count,
                                          &attrID_list[i],
                                          number - i);
                pre_count += read_number;
            }
            else if (attrID_list[i] == xim->address.statusAttr_id)
            {
                read_number = GetICValue (xim,
                                          &sts_attr[sts_count],
                                          max_ids - (int) sts_count,
                                          &attrID_list[i],
                                          number - i);
                sts_count += read_number;
            }
            else
            {
                i++;
                continue;
            }
            /*endif*/
            i++;
            while (i < number && !IsSeparator (xim, attrID_list[i]))
                i++;
            if (i < number)
                i++;
        }
        else
        {
            read_number = GetICValue (xim,
                                      &ic_attr[ic_count],
                                      max_ids - (int) ic_count,
                                      &attrID_list[i],
                                      number - i);
            i++;
            ic_count += read_number;
        }
        /*endif*/
    }
    /*endwhile*/
    getic->preedit_attr_num = pre_count;
    getic->status_attr_num = sts_count;
    getic->ic_attr_num = ic_count;
    getic->preedit_attr = pre_attr;
    getic->status_attr = sts_attr;
    getic->ic_attr = ic_attr;

    fm = NULL;
    if (!on_incoming_message (xim, call_data))
    {
        _Xi18nSendMessage (xim, connect_id, XIM_ERROR, 0, 0, 0);
        goto cleanup;
    }

    if (!ic_attr)
        getic->ic_attr_num = 0;
    if (!pre_attr)
        getic->preedit_attr_num = 0;
    if (!sts_attr)
        getic->status_attr_num = 0;

    /*endif*/
    if (_Xi18nNeedSwap (xim, connect_id))
      SwapAttributes(getic->ic_attr, getic->ic_attr_num);

    iter_count = getic->ic_attr_num;

    preedit_ret = CreateNestedList (xim->address.preeditAttr_id,
                                    getic->preedit_attr,
                                    getic->preedit_attr_num,
                                    _Xi18nNeedSwap (xim, connect_id));
    if (preedit_ret)
        iter_count++;
    /*endif*/
    status_ret = CreateNestedList (xim->address.statusAttr_id,
                                   getic->status_attr,
                                   getic->status_attr_num,
                                   _Xi18nNeedSwap (xim, connect_id));
    if (status_ret)
        iter_count++;
    /*endif*/

    fm = FrameMgrInit (get_ic_values_reply_fr,
                       NULL,
                       _Xi18nNeedSwap (xim, connect_id));

    /* set iteration count for list of ic_attribute */
    FrameMgrSetIterCount (fm, iter_count);

    /* set length of BARRAY item in xicattribute_fr */
    for (i = 0;  ic_attr != NULL && i < (int) getic->ic_attr_num;  i++)
        FrameMgrSetSize (fm, ic_attr[i].value_length);
    /*endfor*/

    if (preedit_ret)
        FrameMgrSetSize (fm, preedit_ret->value_length);
    /*endif*/
    if (status_ret)
        FrameMgrSetSize (fm, status_ret->value_length);
    /*endif*/
    total_size = FrameMgrGetTotalSize (fm);
    reply = (unsigned char *) malloc (total_size);
    if (reply == NULL)
    {
        _Xi18nSendMessage (xim, connect_id, XIM_ERROR, 0, 0, 0);
        goto cleanup;
    }
    /*endif*/
    memset (reply, 0, total_size);
    FrameMgrSetBuffer (fm, reply);

    FrameMgrPutToken (fm, input_method_ID);
    FrameMgrPutToken (fm, getic->icid);

    for (i = 0;  ic_attr != NULL && i < (int) getic->ic_attr_num;  i++)
    {
        FrameMgrPutToken (fm, ic_attr[i].attribute_id);
        FrameMgrPutToken (fm, ic_attr[i].value_length);
        FrameMgrPutToken (fm, ic_attr[i].value);
    }
    /*endfor*/
    if (preedit_ret)
    {
        FrameMgrPutToken (fm, preedit_ret->attribute_id);
        FrameMgrPutToken (fm, preedit_ret->value_length);
        FrameMgrPutToken (fm, preedit_ret->value);
    }
    /*endif*/
    if (status_ret)
    {
        FrameMgrPutToken (fm, status_ret->attribute_id);
        FrameMgrPutToken (fm, status_ret->value_length);
        FrameMgrPutToken (fm, status_ret->value);
    }
    /*endif*/
    _Xi18nSendMessage (xim,
                       connect_id,
                       XIM_GET_IC_VALUES_REPLY,
                       0,
                       reply,
                       total_size);
    XFree (reply);

cleanup:
    XFree (attrID_list);

    for (i = 0;  i < (int) getic->ic_attr_num;  i++)
    {
	if (getic->ic_attr[i].name)
	    XFree (getic->ic_attr[i].name);
	/*endif*/
        if (getic->ic_attr[i].value)
            XFree (getic->ic_attr[i].value);
        /*endif*/
    }
    /*endfor*/
    for (i = 0;  i < (int) getic->preedit_attr_num;  i++)
    {
	if (getic->preedit_attr[i].name)
	    XFree (getic->preedit_attr[i].name);
	/*endif*/
	if (getic->preedit_attr[i].value)
	    XFree (getic->preedit_attr[i].value);
	/*endif*/
    }
    /*endfor*/
    for (i = 0;  i < (int) getic->status_attr_num;  i++)
    {
	if (getic->status_attr[i].name)
	    XFree (getic->status_attr[i].name);
	/*endif*/
	if (getic->status_attr[i].value)
	    XFree (getic->status_attr[i].value);
	/*endif*/
    }
    /*endfor*/

    XFree (pre_attr);
    XFree (sts_attr);
    XFree (ic_attr);

    if (preedit_ret)
    {
        XFree (preedit_ret->value);
        XFree (preedit_ret);
    }
    /*endif*/
    if (status_ret)
    {
        XFree (status_ret->value);
        XFree (status_ret);
    }
    /*endif*/
    if (fm)
        FrameMgrFree (fm);
}
