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

#ifndef _XimFunc_h
#define _XimFunc_h

/* i18nAttr.c */
void _Xi18nInitAttrList (NimfxXim *xim);
void _Xi18nInitExtension(NimfxXim *xim);

/* i18nClbk.c */
int _Xi18nGeometryCallback (NimfxXim *xim, IMProtocol *call_data);
int _Xi18nPreeditStartCallback (NimfxXim *xim, IMProtocol *call_data);
int _Xi18nPreeditDrawCallback (NimfxXim *xim, IMProtocol *call_data);
int _Xi18nPreeditCaretCallback (NimfxXim *xim, IMProtocol *call_data);
int _Xi18nPreeditDoneCallback (NimfxXim *xim, IMProtocol *call_data);
int _Xi18nStatusStartCallback (NimfxXim *xim, IMProtocol *call_data);
int _Xi18nStatusDrawCallback (NimfxXim *xim, IMProtocol *call_data);
int _Xi18nStatusDoneCallback (NimfxXim *xim, IMProtocol *call_data);
int _Xi18nStringConversionCallback (NimfxXim *xim, IMProtocol *call_data);

/* i18nIc.c */
void _Xi18nChangeIC (NimfxXim *xim, IMProtocol *call_data, unsigned char *p,
                     int create_flag);
void _Xi18nGetIC (NimfxXim *xim, IMProtocol *call_data, unsigned char *p);

/* i18nUtil.c */
int _Xi18nNeedSwap (NimfxXim *xim, CARD16 connect_id);
Xi18nClient *_Xi18nNewClient(NimfxXim *xim);
Xi18nClient *_Xi18nFindClient (NimfxXim *xim, CARD16 connect_id);
void _Xi18nDeleteClient (NimfxXim *xim, CARD16 connect_id);
void _Xi18nSendMessage (NimfxXim *xim, CARD16 connect_id, CARD8 major_opcode,
                        CARD8 minor_opcode, unsigned char *data, long length);
void _Xi18nSetEventMask (NimfxXim *xim, CARD16 connect_id, CARD16 im_id,
                         CARD16 ic_id, CARD32 forward_mask, CARD32 sync_mask);

#endif
