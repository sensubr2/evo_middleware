/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <jsb/idl_jsbinding_pagescriptowner.h>
#include <jsb/jsbinding_idl.h>

/* jsbFPageScriptOwner */

/* <jsb:DO_NOT_EDIT><!--jsbFPageScriptOwner.initialize._constructor--> */
sii_bool
jsbFPageScriptOwner__initialize__(jsbFPageScriptOwner *self)
/* </jsb:DO_NOT_EDIT><!--jsbFPageScriptOwner.initialize._constructor--> */
{
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFPageScriptOwner.finalize._constructor--> */
#if 0

        jsbFPageOrigin *fPageOrigin;

#endif
void
jsbFPageScriptOwner__finalize__(jsbFPageScriptOwner *self)
/* </jsb:DO_NOT_EDIT><!--jsbFPageScriptOwner.finalize._constructor--> */
{
    if (self->fPageOrigin != sii_nil) {
        jsbFPageOrigin_DelRef(self->fPageOrigin);
    }
}

/* <jsb:DO_NOT_EDIT><!--jsbFPageScriptOwner.enumRef2._embed--> */
sii_int
(jsbFPageScriptOwner__enumRef2)(jsbFPageScriptOwner *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFPageScriptOwner.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFPageScriptOwner.debugPrint._embed--> */
void
(jsbFPageScriptOwner__debugPrint)(jsbFPageScriptOwner *self)
/* </jsb:DO_NOT_EDIT><!--jsbFPageScriptOwner.debugPrint._embed--> */
{
    SII_ASSERT_MSG(sii_false, "jsbFPageScriptOwner__debugPrint is not yet implemented.");
}

/* <jsb:DO_NOT_EDIT><!--jsbFPageScriptOwner.setPageOrigin._native--> */
void
(jsbFPageScriptOwner__setPageOrigin)(jsbFPageScriptOwner *self, jsbFPageOrigin*in_pageorigin)
/* </jsb:DO_NOT_EDIT><!--jsbFPageScriptOwner.setPageOrigin._native--> */
{
    SII_ASSERT(self->fPageOrigin == sii_nil);

    jsbFPageOrigin_AddRef(in_pageorigin);
    self->fPageOrigin = in_pageorigin;
}

/* <jsb:DO_NOT_EDIT><!--jsbFPageScriptOwner.peekPageOrigin._native--> */
jsbFPageOrigin*
(jsbFPageScriptOwner__peekPageOrigin)(jsbFPageScriptOwner *self)
/* </jsb:DO_NOT_EDIT><!--jsbFPageScriptOwner.peekPageOrigin._native--> */
{
    return self->fPageOrigin;
}

