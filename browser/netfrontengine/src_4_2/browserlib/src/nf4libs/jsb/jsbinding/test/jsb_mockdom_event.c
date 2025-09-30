/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include "idl_mockdom_event.h"

/* jsbFMyEvent */

/* <jsb:DO_NOT_EDIT><!--jsbFMyEvent.initialize._constructor--> */
sii_bool
jsbFMyEvent__initialize__(jsbFMyEvent *self, jsbFHostContext*in_hostcontext)
/* </jsb:DO_NOT_EDIT><!--jsbFMyEvent.initialize._constructor--> */
{
    self->fHostContext = in_hostcontext;
    self->fView = sii_nil;
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyEvent.finalize._constructor--> */
#if 0

        jsbFHostContext *fHostContext;
        jsbFIWindowProxy *fView;/* jsbFCollectable */

#endif
void
jsbFMyEvent__finalize__(jsbFMyEvent *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyEvent.finalize._constructor--> */
{
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyEvent.enumRef2._embed--> */
sii_int
(jsbFMyEvent__enumRef2)(jsbFMyEvent *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyEvent.enumRef2._embed--> */
{
    SII_ASSERT(in_len >= 1);

    in_buf[0] = self->fView;
    return 1;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyEvent.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyEvent__peekHostContext)(jsbFMyEvent *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyEvent.peekHostContext._embed--> */
{
    return self->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyEvent.debugPrint._embed--> */
void
(jsbFMyEvent__debugPrint)(jsbFMyEvent *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyEvent.debugPrint._embed--> */
{
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyEvent.view.get--> */
sii_int
(jsbFMyEvent__get__view)(jsbFMyEvent *self, nivFTask *in_task, jsbFIWindowProxy **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyEvent.view.get--> */
{
    if (self->fView != sii_nil) {
        jsbFIWindowProxy_AddRef(self->fView);
    }
    *out_value = self->fView;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyEvent.view.set--> */
sii_int
(jsbFMyEvent__set__view)(jsbFMyEvent *self, nivFTask *in_task, jsbFIWindowProxy *in_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyEvent.view.set--> */
{
    jsbFIWindowProxy *old_value;

    if (in_value != sii_nil) {
        jsbFIWindowProxy_AddRef(in_value);
    }
    old_value = self->fView;
    self->fView = in_value;
    if (old_value != sii_nil) {
        jsbFIWindowProxy_DelRef(old_value);
    }
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyEvent.initMyEvent.method--> */
sii_int
(jsbFMyEvent__method__initMyEvent)(jsbFMyEvent *self, nivFTask *in_task, jsbFIWindowProxy *in_view, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyEvent.initMyEvent.method--> */
{
    sii_int err;

    err = jsbFMyEvent_Set_View(self, in_task, in_view, out_exception);
    if (err != SII_E_OK)
        return err;
    return SII_E_OK;
}

