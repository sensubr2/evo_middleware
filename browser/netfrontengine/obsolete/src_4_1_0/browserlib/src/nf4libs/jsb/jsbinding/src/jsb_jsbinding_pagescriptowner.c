/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifdef SII_CONFIG_WIN32
#pragma warning(disable: 4100)
#endif
#include <jsb/idl_jsbinding_pagescriptowner.h>

/* jsbFPageScriptOwner */

/* <jsb:DO_NOT_EDIT><!--jsbFPageScriptOwner.initialize._constructor--> */
sii_bool
jsbFPageScriptOwner_Initialize(jsbFPageScriptOwner *self)
/* </jsb:DO_NOT_EDIT><!--jsbFPageScriptOwner.initialize._constructor--> */
{
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFPageScriptOwner.finalize._constructor--> */
#if 0

        jsbFPageOrigin *fPageOrigin;
    
#endif
void
jsbFPageScriptOwner_Finalize(jsbFPageScriptOwner *self)
/* </jsb:DO_NOT_EDIT><!--jsbFPageScriptOwner.finalize._constructor--> */
{
    if (self->fPageOrigin != sii_nil) {
        jsbFPageOrigin_Delete(self->fPageOrigin);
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

/* <jsb:DO_NOT_EDIT><!--jsbFPageScriptOwner.setOriginURI._native--> */
sii_int
(jsbFPageScriptOwner__setOriginURI)(jsbFPageScriptOwner *self, FURIString*in_uri)
/* </jsb:DO_NOT_EDIT><!--jsbFPageScriptOwner.setOriginURI._native--> */
{
    SII_ASSERT(self->fPageOrigin == sii_nil);

    self->fPageOrigin = jsbFPageOrigin_NewFromDocumentURI(jsbFPageScriptOwner_PeekBindContext(self), in_uri);
    if (self->fPageOrigin == sii_nil)
        return SII_E_NOMEM;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFPageScriptOwner.peekPageOrigin._native--> */
jsbFPageOrigin*
(jsbFPageScriptOwner__peekPageOrigin)(jsbFPageScriptOwner *self)
/* </jsb:DO_NOT_EDIT><!--jsbFPageScriptOwner.peekPageOrigin._native--> */
{
    return self->fPageOrigin;
}

