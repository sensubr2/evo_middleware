/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include "idl_mockdom.h"
#include <jsb/jsbinding_glue.h>

/* jsbFMyAny */

/* <jsb:DO_NOT_EDIT><!--jsbFMyAny.initialize._constructor--> */
sii_bool
jsbFMyAny__initialize__(jsbFMyAny *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyAny.initialize._constructor--> */
{
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyAny.finalize._constructor--> */
void
jsbFMyAny__finalize__(jsbFMyAny *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyAny.finalize._constructor--> */
{
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyAny.enumRef2._embed--> */
sii_int
(jsbFMyAny__enumRef2)(jsbFMyAny *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyAny.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyAny.debugPrint._embed--> */
void
(jsbFMyAny__debugPrint)(jsbFMyAny *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyAny.debugPrint._embed--> */
{
    SII_ASSERT_MSG(sii_false, "jsbFMyAny__debugPrint is not yet implemented.");
}

/* jsbFMyDocument */

/* <jsb:DO_NOT_EDIT><!--jsbFMyDocument.initialize._constructor--> */
sii_bool
jsbFMyDocument__initialize__(jsbFMyDocument *self, jsbFHostContext*in_hostcontext)
/* </jsb:DO_NOT_EDIT><!--jsbFMyDocument.initialize._constructor--> */
{
    self->fHostContext = in_hostcontext;
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyDocument.finalize._constructor--> */
#if 0

        jsbFHostContext *fHostContext;

#endif
void
jsbFMyDocument__finalize__(jsbFMyDocument *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyDocument.finalize._constructor--> */
{
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyDocument.enumRef2._embed--> */
sii_int
(jsbFMyDocument__enumRef2)(jsbFMyDocument *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyDocument.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyDocument.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyDocument__peekHostContext)(jsbFMyDocument *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyDocument.peekHostContext._embed--> */
{
    return self->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyDocument.createElement.method--> */
sii_int
(jsbFMyDocument__method__createElement)(jsbFMyDocument *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyDocument.createElement.method--> */
{
    jsbFMyElement *e;

    e = jsbFMyElement_New(nivFTask_PeekBindContext(in_task), self);
    *out_value = jsbFMyElement_tojsbFIMyElement(e);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyDocument.createCustomElement.method--> */
sii_int
(jsbFMyDocument__method__createCustomElement)(jsbFMyDocument *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyDocument.createCustomElement.method--> */
{
    jsbFMyElement *a;

    a = jsbFMyCustomElement_New(nivFTask_PeekBindContext(in_task), self);
    *out_value = jsbFMyElement_tojsbFIMyElement(a);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyDocument.createAttribute.method--> */
sii_int
(jsbFMyDocument__method__createAttribute)(jsbFMyDocument *self, nivFTask *in_task, jsbFIMyAttr **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyDocument.createAttribute.method--> */
{
    jsbFMyAttr *a;

    a = jsbFMyAttr_New(nivFTask_PeekBindContext(in_task), self);
    *out_value = jsbFMyAttr_tojsbFIMyAttr(a);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyDocument.createEvent.method--> */
sii_int
(jsbFMyDocument__method__createEvent)(jsbFMyDocument *self, nivFTask *in_task, jsbFIMyEvent **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyDocument.createEvent.method--> */
{
    jsbFMyEvent *ev;

    ev = jsbFMyEvent_New(nivFTask_PeekBindContext(in_task), self->fHostContext);
    if (ev == sii_nil)
        return SII_E_NOMEM;
    *out_value = jsbFMyEvent_tojsbFIMyEvent(ev);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyDocument.concat.method--> */
sii_int
(jsbFMyDocument__method__concat)(jsbFMyDocument *self, nivFTask *in_task, jsbFBindString **in_text, sii_int in_text_length, jsbFBindString **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyDocument.concat.method--> */
{
    jsbFBindString *value;
    jsbFBindContext *bindcontext;
    sii_int i;
    sii_bool ok;

    bindcontext = nivFTask_PeekBindContext(in_task);
    value = jsbFBindContext_NewBindString(bindcontext, 4096);
    if (value == sii_nil)
        return SII_E_NOMEM;
    for (i = 0; i < in_text_length; i++) {
        ok = jsbFBindString_AppendFBS(value, bindcontext, in_text[i]);
        if (!ok) {
            jsbFBindString_DelRef(value);
            return SII_E_NOMEM;
        }
    }
    jsbFBindString_TrimToLength(value, bindcontext);
    *out_value = value;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyDocument.concatProgressive.method--> */
sii_int
(jsbFMyDocument__method__concatProgressive)(jsbFMyDocument *self, nivFTask *in_task, jsbFBindString **in_text, sii_int in_text_length, sii_opaque in_userdata, jsbFIMyDocument_Method_ConcatProgressive_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyDocument.concatProgressive.method--> */
{
    sii_int err;
    jsbFBindString *value;
    jsbFException *exception;

    err = jsbFMyDocument_Method_Concat(self, in_task, in_text, in_text_length, &value, &exception);
    (*in_return_proc)(in_userdata, err, value, exception);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyDocument.add2.method--> */
sii_int
(jsbFMyDocument__method__add2)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_a, sii_int in_b, sii_int *out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyDocument.add2.method--> */
{
    *out_value = in_a + in_b;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyDocument.add.method--> */
sii_int
(jsbFMyDocument__method__add)(jsbFMyDocument *self, nivFTask *in_task, sii_int *in_n, sii_int in_n_length, sii_int *out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyDocument.add.method--> */
{
    sii_int value;
    sii_int i;

    value = 0;
    for (i = 0; i < in_n_length; i++) {
        value += in_n[i];
    }
    *out_value = value;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyDocument.getNthString.method--> */
sii_int
(jsbFMyDocument__method__getNthString)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_nth, jsbFBindString **in_args, sii_int in_args_length, jsbFBindString **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyDocument.getNthString.method--> */
{
    if (in_nth >= 0 && in_nth < in_args_length) {
        *out_value = in_args[in_nth];
        jsbFBindString_AddRef(*out_value);
        return SII_E_OK;
    } else {
        *out_value = sii_nil;
        return SII_E_OK;
    }
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyDocument.getNthUnsignedShort.method--> */
sii_int
(jsbFMyDocument__method__getNthUnsignedShort)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_nth, sii_half *in_args, sii_int in_args_length, sii_half *out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyDocument.getNthUnsignedShort.method--> */
{
    if (in_nth >= 0 && in_nth < in_args_length) {
        *out_value = in_args[in_nth];
        return SII_E_OK;
    } else {
        *out_value = 0;
        return SII_E_OK;
    }
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyDocument.getNthLong.method--> */
sii_int
(jsbFMyDocument__method__getNthLong)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_nth, sii_int *in_args, sii_int in_args_length, sii_int *out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyDocument.getNthLong.method--> */
{
    if (in_nth >= 0 && in_nth < in_args_length) {
        *out_value = in_args[in_nth];
        return SII_E_OK;
    } else {
        *out_value = 0;
        return SII_E_OK;
    }
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyDocument.getNthUnsignedLong.method--> */
sii_int
(jsbFMyDocument__method__getNthUnsignedLong)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_nth, sii_word *in_args, sii_int in_args_length, sii_word *out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyDocument.getNthUnsignedLong.method--> */
{
    if (in_nth >= 0 && in_nth < in_args_length) {
        *out_value = in_args[in_nth];
        return SII_E_OK;
    } else {
        *out_value = 0;
        return SII_E_OK;
    }
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyDocument.getNthDouble.method--> */
sii_int
(jsbFMyDocument__method__getNthDouble)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_nth, sii_double *in_args, sii_int in_args_length, sii_double *out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyDocument.getNthDouble.method--> */
{
    if (in_nth >= 0 && in_nth < in_args_length) {
        *out_value = in_args[in_nth];
        return SII_E_OK;
    } else {
        *out_value = 0;
        return SII_E_OK;
    }
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyDocument.getNthBoolean.method--> */
sii_int
(jsbFMyDocument__method__getNthBoolean)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_nth, sii_bool *in_args, sii_int in_args_length, sii_bool *out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyDocument.getNthBoolean.method--> */
{
    if (in_nth >= 0 && in_nth < in_args_length) {
        *out_value = in_args[in_nth];
        return SII_E_OK;
    } else {
        *out_value = sii_false;
        return SII_E_OK;
    }
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyDocument.getNthFunction.method--> */
sii_int
(jsbFMyDocument__method__getNthFunction)(jsbFMyDocument *self, nivFTask *in_task, sii_int in_nth, jsbFFunctionObject **in_args, sii_int in_args_length, jsbFFunctionObject **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyDocument.getNthFunction.method--> */
{
    if (in_nth >= 0 && in_nth < in_args_length) {
        *out_value = in_args[in_nth];
        return SII_E_OK;
    } else {
        *out_value = sii_nil;
        return SII_E_OK;
    }
}

/* jsbFMyElement */

/* <jsb:DO_NOT_EDIT><!--jsbFMyElement.initialize._constructor--> */
sii_bool
jsbFMyElement__initialize__(jsbFMyElement *self, jsbFMyDocument*in_owner_document)
/* </jsb:DO_NOT_EDIT><!--jsbFMyElement.initialize._constructor--> */
{
    jsbFMyDocument_AddRef(in_owner_document);
    self->fOwnerDocument = in_owner_document;
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyElement.finalize._constructor--> */
#if 0

        jsbFMyDocument *fOwnerDocument;/* jsbFCollectable */
        jsbFIMyElement *fPeerElement;/* jsbFCollectable */
        jsbFBindString *fID;

#endif
void
jsbFMyElement__finalize__(jsbFMyElement *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyElement.finalize._constructor--> */
{
    if (self->fID != sii_nil) {
        jsbFBindString_DelRef(self->fID);
    }
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyElement.enumRef2._embed--> */
sii_int
(jsbFMyElement__enumRef2)(jsbFMyElement *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyElement.enumRef2._embed--> */
{
    in_buf[0] = self->fOwnerDocument;
    in_buf[1] = self->fPeerElement;
    return 2;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyElement.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyElement__peekHostContext)(jsbFMyElement *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyElement.peekHostContext._embed--> */
{
    return self->fOwnerDocument->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyElement.setPeerElement.method--> */
sii_int
(jsbFMyElement__method__setPeerElement)(jsbFMyElement *self, nivFTask *in_task, jsbFIMyElement *in_e, jsbFIMyElement **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyElement.setPeerElement.method--> */
{
    jsbFIMyElement *old;

    old = self->fPeerElement;
    if (in_e)
        jsbFIMyElement_AddRef(in_e);
    self->fPeerElement = in_e;
    if (old)
        jsbFIMyElement_DelRef(old);

    if (in_e)
        jsbFIMyElement_AddRef(in_e);
    *out_value = in_e;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyElement.getPeerElement.method--> */
sii_int
(jsbFMyElement__method__getPeerElement)(jsbFMyElement *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyElement.getPeerElement.method--> */
{
    if (self->fPeerElement != sii_nil) {
        jsbFIMyElement_AddRef(self->fPeerElement);
        *out_value = self->fPeerElement;
    } else {
        *out_value = sii_nil;
    }
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyElement.peerElement.get--> */
sii_int
(jsbFMyElement__get__peerElement)(jsbFMyElement *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyElement.peerElement.get--> */
{
    return jsbFMyElement_Method_GetPeerElement(self, in_task, out_value, out_exception);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyElement.peerElement.set--> */
sii_int
(jsbFMyElement__set__peerElement)(jsbFMyElement *self, nivFTask *in_task, jsbFIMyElement *in_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyElement.peerElement.set--> */
{
    jsbFIMyElement *old_value;

    if (in_value)
        jsbFIMyElement_AddRef(in_value);
    old_value = self->fPeerElement;
    self->fPeerElement = in_value;
    if (old_value)
        jsbFIMyElement_DelRef(old_value);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyElement.id.get--> */
sii_int
(jsbFMyElement__get__id)(jsbFMyElement *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyElement.id.get--> */
{
    if (self->fID != sii_nil) {
        jsbFBindString_AddRef(self->fID);
#if 0
        SII_DP(("jsbFMyElement__get__id(%p): %.*w", self->fID, jsbFBindString_Length(self->fID), jsbFBindString_GetBuffer(self->fID)));
#endif
    }
    *out_value = self->fID;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyElement.id.set--> */
sii_int
(jsbFMyElement__set__id)(jsbFMyElement *self, nivFTask *in_task, jsbFBindString *in_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyElement.id.set--> */
{
    if (in_value != sii_nil) {
        jsbFBindString_AddRef(in_value);
    }
    if (self->fID != sii_nil) {
        jsbFBindString_DelRef(self->fID);
    }
    self->fID = in_value;
#if 0
    SII_DP(("jsbFMyElement__set__id(%p): %.*w", self->fID, jsbFBindString_Length(self->fID), jsbFBindString_GetBuffer(self->fID)));
#endif
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyCustomElement.initialize._constructor--> */
sii_bool
jsbFMyCustomElement__initialize__(jsbFMyCustomElement *self, jsbFMyDocument*in_owner_document)
/* </jsb:DO_NOT_EDIT><!--jsbFMyCustomElement.initialize._constructor--> */
{
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyCustomElement.finalize._constructor--> */
void
jsbFMyCustomElement__finalize__(jsbFMyCustomElement *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyCustomElement.finalize._constructor--> */
{
    SII_DP(("jsbFMyCustomElement_Finalize()"));
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyCustomElement.enumRef2._embed--> */
sii_int
(jsbFMyCustomElement__enumRef2)(jsbFMyCustomElement *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyCustomElement.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyAttr.initialize._constructor--> */
sii_bool
jsbFMyAttr__initialize__(jsbFMyAttr *self, jsbFMyDocument*in_owner_document)
/* </jsb:DO_NOT_EDIT><!--jsbFMyAttr.initialize._constructor--> */
{
    jsbFMyDocument_AddRef(in_owner_document);
    self->fOwnerDocument = in_owner_document;
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyAttr.finalize._constructor--> */
#if 0

        jsbFMyDocument *fOwnerDocument;/* jsbFCollectable */

#endif
void
jsbFMyAttr__finalize__(jsbFMyAttr *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyAttr.finalize._constructor--> */
{
    SII_DP(("jsbFMyAttr_Finalize()"));
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyAttr.enumRef2._embed--> */
sii_int
(jsbFMyAttr__enumRef2)(jsbFMyAttr *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyAttr.enumRef2._embed--> */
{
    in_buf[0] = self->fOwnerDocument;
    return 1;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyAttr.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyAttr__peekHostContext)(jsbFMyAttr *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyAttr.peekHostContext._embed--> */
{
    return self->fOwnerDocument->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyAttr.debugPrint._embed--> */
void
(jsbFMyAttr__debugPrint)(jsbFMyAttr *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyAttr.debugPrint._embed--> */
{
    SII_ASSERT_MSG(sii_false, "jsbFMyAttr__debugPrint is not yet implemented.");
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.initialize._constructor--> */
sii_bool
jsbFMyGlobalObject__initialize__(jsbFMyGlobalObject *self, jsbFHostContext*in_hostcontext, jsbFIWindowProxy*in_self_proxy, jsbFIWindowProxy*in_opener)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.initialize._constructor--> */
{
    self->fHostContext = in_hostcontext;
    if (in_self_proxy != sii_nil) {
        jsbFIWindowProxy_AddRef(in_self_proxy);
        self->fSelfProxy = in_self_proxy;
    }
    if (in_opener) {
        jsbFIWindowProxy_AddRef(in_opener);
        self->fOpener = in_opener;
    }
    self->fLocation = sii_nil;
    self->fLocation2 = sii_nil;
    self->fUnsecureLocation = sii_nil;
    self->fSpecialOperations = sii_nil;
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.finalize._constructor--> */
#if 0

        jsbFHostContext *fHostContext;
        jsbFIWindowProxy *fSelfProxy;/* jsbFCollectable */
        jsbFIWindowProxy *fOpener;/* jsbFCollectable */
        jsbFIWindowProxy *fChild;/* jsbFCollectable */
        jsbFMyDocument *fDocument;/* jsbFCollectable */
        jsbFMyLocation *fLocation;/* jsbFCollectable */
        jsbFMyLocation2 *fLocation2;/* jsbFCollectable */
        jsbFMyUnsecureLocation *fUnsecureLocation;/* jsbFCollectable */
        sii_int fGlobalCount;
        /* setter getter */
        sii_int fAttributeLong;
        jsbFBindString *fAttributeDOMString;
        /* progressive */
        sii_bool fProgressiveAttributeBoolean;
        sii_half fProgressiveAttributeUnsignedShort;
        sii_int fProgressiveAttributeLong;
        sii_int fProgressiveAttributeUnsignedLong;
        sii_double fProgressiveAttributeDouble;
        jsbFBindString *fProgressiveAttributeDOMString;
        /* Function */
        jsbFPageScript *fPageScript;
        /* Special Operations */
        jsbFMySpecialOperations *fSpecialOperations;/* jsbFCollectable */

#endif
void
jsbFMyGlobalObject__finalize__(jsbFMyGlobalObject *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.finalize._constructor--> */
{
    if (self->fPageScript != sii_nil) {
        jsbFPageScript_Delete(self->fPageScript);
    }
    if (self->fAttributeDOMString != sii_nil) {
        jsbFBindString_DelRef(self->fAttributeDOMString);
    }
    if (self->fProgressiveAttributeDOMString != sii_nil) {
        jsbFBindString_DelRef(self->fProgressiveAttributeDOMString);
    }
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.enumRef2._embed--> */
sii_int
(jsbFMyGlobalObject__enumRef2)(jsbFMyGlobalObject *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.enumRef2._embed--> */
{
    SII_ASSERT(in_len >= 6);

    in_buf[0] = self->fSelfProxy;
    in_buf[1] = self->fOpener;
    in_buf[2] = self->fChild;
    in_buf[3] = self->fDocument;
    in_buf[4] = self->fLocation;
    in_buf[5] = self->fLocation2;
    in_buf[6] = self->fUnsecureLocation;
    in_buf[7] = self->fSpecialOperations;
    return 8;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyGlobalObject__peekHostContext)(jsbFMyGlobalObject *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.peekHostContext._embed--> */
{
    return self->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.getBaseURI._native--> */
sii_int
(jsbFMyGlobalObject__getBaseURI)(jsbFMyGlobalObject *self, FURIString**out_uri)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.getBaseURI._native--> */
{
    *out_uri = sii_nil;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.self.get--> */
sii_int
(jsbFMyGlobalObject__get__self)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIWindowProxy **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.self.get--> */
{
    if (self->fSelfProxy != sii_nil) {
        jsbFIWindowProxy_AddRef(self->fSelfProxy);
        *out_value = self->fSelfProxy;
        return SII_E_OK;
    } else {
        *out_value = sii_nil;
        return SII_E_OK;
    }
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.opener.get--> */
sii_int
(jsbFMyGlobalObject__get__opener)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIWindowProxy **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.opener.get--> */
{
    if (self->fOpener != sii_nil) {
        jsbFIWindowProxy_AddRef(self->fOpener);
        *out_value = self->fOpener;
        return SII_E_OK;
    } else {
        *out_value = sii_nil;
        return SII_E_OK;
    }
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.child.get--> */
sii_int
(jsbFMyGlobalObject__get__child)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIWindowProxy **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.child.get--> */
{
    if (self->fChild != sii_nil) {
        jsbFIWindowProxy_AddRef(self->fChild);
    }
    *out_value = self->fChild;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.document.get--> */
sii_int
(jsbFMyGlobalObject__get__document)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyDocument **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.document.get--> */
{
    if (self->fDocument == sii_nil) {
        self->fDocument = jsbFMyDocument_New(nivFTask_PeekBindContext(in_task), self->fHostContext);
        if (self->fDocument == sii_nil)
            return SII_E_NOMEM;
    }
    jsbFMyDocument_AddRef(self->fDocument);
    *out_value = jsbFMyDocument_tojsbFIMyDocument(self->fDocument);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.createElement.method--> */
sii_int
(jsbFMyGlobalObject__method__createElement)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.createElement.method--> */
{
    jsbFIMyDocument *document;
    sii_int err;

    err = jsbFMyGlobalObject_Get_Document(self, in_task, &document, out_exception);
    if (err != SII_E_OK)
        return err;
    err = jsbFIMyDocument_Method_CreateElement(document, in_task, out_value, out_exception);
    jsbFIMyDocument_DelRef(document);
    return err;
}

struct jsbFMyEvalContext_ {
    nivFTaskLocalContext fBase;
    jsbFHostContext *fHostContext;
    nivFTask *fTask;
    jsbFBindString *fText;
    sii_opaque fUserData;
    jsbFPageScript_Execute_ReturnStringProc fReturnProc;
    /* */
    jsbFThread *fThread;
    jsbFProgram *fProgram;
    jsbFPageScript *fPageScript;
    sii_int fState;
    sii_int fErr;
    jsbFBindString *fEvaledString;
    jsbFException *fException;
};
typedef struct jsbFMyEvalContext_ jsbFMyEvalContext;

static void
jsbFMyEvalContext_HandleReturn(sii_opaque in_userdata, sii_int in_err, jsbFBindString *in_value, jsbFException *in_exception)
{
    jsbFMyEvalContext *context = sii_reint_cast(jsbFMyEvalContext *, in_userdata);

    context->fErr = in_err;
    context->fEvaledString = in_value;
    context->fException = in_exception;
}

static sii_int
jsbFMyEvalContext_Progress(nivFTaskLocalContext *in_context)
{
    jsbFMyEvalContext *context = sii_reint_cast(jsbFMyEvalContext *, in_context);
    jsbFProgram_EPoll parser_poll;
    jsbFFunctionObject *function_object;
    sii_int poll;

    switch (context->fState) {
    case 0:
        context->fThread = jsbFThread_New(context->fHostContext);
        context->fProgram = jsbFProgram_NewAsProgram(context->fThread);
        jsbFProgram_AppendText(context->fProgram, jsbFBindString_GetBuffer(context->fText), jsbFBindString_Length(context->fText));
        do {
            parser_poll = jsbFProgram_ParserProgress(context->fProgram);
        } while (parser_poll == jsbFProgram_POLL_CONTINUE);
        if (parser_poll != jsbFProgram_POLL_DONE) {
            if (parser_poll == jsbFProgram_POLL_ERROR_FATAL) {
                context->fErr = SII_E_NOMEM;
            } else {
                context->fErr = SII_E_OK;
            }
            (*context->fReturnProc)(context->fUserData, context->fErr, sii_nil, sii_nil);
            return SII_IDL_POLL_DONE;
        }
        function_object = jsbFThread_NewFunctionObject(context->fThread, context->fProgram, sii_nil);
        SII_ASSERT(function_object != sii_nil);
        context->fPageScript = jsbFPageScript_New(context->fHostContext, &context->fHostContext->fPageScriptList, context->fHostContext->fDefaultPageScriptOwner, function_object);
        SII_ASSERT(context->fPageScript != sii_nil);
        poll = nivFTask_ExecutePageScriptReturnString(context->fTask, context->fPageScript, sii_nil, sii_reint_cast(sii_opaque, context), jsbFMyEvalContext_HandleReturn);
        if (poll == SII_IDL_POLL_CONTINUE) {
            context->fState = 1;
            return SII_IDL_POLL_CONTINUE;
        }
        /* fall through */
    case 1:
        (*context->fReturnProc)(context->fUserData, context->fErr, context->fEvaledString, context->fException);
        context->fEvaledString = sii_nil;
        return SII_IDL_POLL_DONE;
    default:
        SII_ASSERT(sii_false);
        (*context->fReturnProc)(context->fUserData, SII_E_NOMEM, sii_nil, sii_nil);
        return SII_IDL_POLL_DONE;
    }
}

static void
jsbFMyEvalContext_Finalize(nivFTaskLocalContext *in_context)
{
    jsbFMyEvalContext *context = sii_reint_cast(jsbFMyEvalContext *, in_context);

    if (context->fPageScript != sii_nil) {
        jsbFPageScript_Delete(context->fPageScript);
    }
    if (context->fProgram != sii_nil) {
        SII_ASSERT(context->fThread);
        jsbFProgram_Delete(context->fProgram, context->fThread);
    }
    if (context->fThread != sii_nil) {
        jsbFThread_Delete(context->fThread);
    }
}

static sii_bool
jsbFMyEvalContext_QueryZap(nivFTaskLocalContext *in_context, jsbFHostContext *in_hostcontext)
{
    jsbFMyEvalContext *context = sii_reint_cast(jsbFMyEvalContext *, in_context);

    if (context->fHostContext == in_hostcontext)
        return sii_true;
    return sii_false;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.myEval.method--> */
sii_int
(jsbFMyGlobalObject__method__myEval)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_text, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_MyEval_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.myEval.method--> */
{
    jsbFMyEvalContext *context;

    context = nivFTask_NewLocalContext(in_task, sii_sizeof(jsbFMyEvalContext));
    if (context == sii_nil) {
        (*in_return_proc)(in_userdata, SII_E_NOMEM, 0, sii_nil);
        return SII_IDL_POLL_DONE;
    }
    nivFTaskLocalContext_Initialize(&context->fBase, jsbFMyEvalContext_Progress, jsbFMyEvalContext_Finalize);
    context->fBase.fQueryZapProc = jsbFMyEvalContext_QueryZap;
    context->fHostContext = jsbFMyGlobalObject_PeekHostContext(self);
    context->fTask = in_task;
    jsbFBindString_AddRef(in_text);
    context->fText = in_text;
    context->fUserData = in_userdata;
    context->fReturnProc = in_return_proc;
    /* */
    context->fPageScript = sii_nil;
    context->fState = 0;
    context->fErr = SII_E_OK;
    context->fEvaledString = sii_nil;
    context->fException = sii_nil;
    nivFTask_PushLocalContext(in_task, context);
    return SII_IDL_POLL_CONTINUE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.location.get--> */
sii_int
(jsbFMyGlobalObject__get__location)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyLocation **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.location.get--> */
{
    jsbFBindContext *bindcontext;

    (void)in_task;
    (void)out_exception;

    if (self->fLocation == sii_nil) {
        bindcontext = jsbFMyGlobalObject_PeekBindContext(self);
        self->fLocation = jsbFMyLocation_New(bindcontext, self->fHostContext);
        if (self->fLocation == sii_nil) {
            return SII_E_NOMEM;
        }
    }

    *out_value = jsbFMyLocation_tojsbFIMyLocation(self->fLocation);
    jsbFMyLocation_AddRef(self->fLocation);

    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.location.set--> */
sii_int
(jsbFMyGlobalObject__set__location)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.location.set--> */
{
    jsbFIMyLocation *location;
    sii_int err;

    err = jsbFMyGlobalObject_Get_Location(self, in_task, &location, out_exception);
    if (err == SII_E_OK && location) {
        err = jsbFIMyLocation_Set_Href(location, in_task, in_value, out_exception);
        jsbFIMyLocation_DelRef(location);
    }

    return err;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_location.get--> */
sii_int
(jsbFMyGlobalObject__get__progressive_location)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyLocation **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_location.get--> */
{
    return jsbFMyGlobalObject_Get_Location(self, in_task, out_value, out_exception);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_location.set--> */
sii_int
(jsbFMyGlobalObject__set__progressive_location)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_value, sii_opaque in_userdata, jsbFIMyLocation_Set_Progressive_location_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_location.set--> */
{
    jsbFIMyLocation *location;
    jsbFException *exception;
    sii_int err, poll;

    err = jsbFMyGlobalObject_Get_Location(self, in_task, &location, &exception);
    if (err != SII_E_OK) {
        (*in_return_proc)(in_userdata, err, exception);
        return SII_IDL_POLL_DONE;
    }

    poll = jsbFIMyLocation_Set_Progressive_href(location, in_task, in_value, in_userdata, in_return_proc);
    jsbFIMyLocation_DelRef(location);
    return poll;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.location2.get--> */
sii_int
(jsbFMyGlobalObject__get__location2)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyLocation2 **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.location2.get--> */
{
    jsbFBindContext *bindcontext;

    (void)in_task;
    (void)out_exception;

    if (self->fLocation2 == sii_nil) {
        bindcontext = jsbFMyGlobalObject_PeekBindContext(self);
        self->fLocation2 = jsbFMyLocation2_New(bindcontext, self->fHostContext);
        if (self->fLocation2 == sii_nil) {
            return SII_E_NOMEM;
        }
    }

    *out_value = jsbFMyLocation2_tojsbFIMyLocation2(self->fLocation2);
    jsbFMyLocation2_AddRef(self->fLocation2);

    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.unsecure_location.get--> */
sii_int
(jsbFMyGlobalObject__get__unsecure_location)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyUnsecureLocation **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.unsecure_location.get--> */
{
    jsbFBindContext *bindcontext;

    (void)in_task;
    (void)out_exception;

    if (self->fUnsecureLocation == sii_nil) {
        bindcontext = jsbFMyGlobalObject_PeekBindContext(self);
        self->fUnsecureLocation = jsbFMyUnsecureLocation_New(bindcontext, self->fHostContext);
        if (self->fUnsecureLocation == sii_nil) {
            return SII_E_NOMEM;
        }
    }

    *out_value = jsbFMyUnsecureLocation_tojsbFIMyUnsecureLocation(self->fUnsecureLocation);
    jsbFMyUnsecureLocation_AddRef(self->fUnsecureLocation);

    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.rw_attribute_long.get--> */
sii_int
(jsbFMyGlobalObject__get__rw_attribute_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.rw_attribute_long.get--> */
{
    *out_value = self->fAttributeLong;
    self->fGlobalCount++;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.rw_attribute_long.set--> */
sii_int
(jsbFMyGlobalObject__set__rw_attribute_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.rw_attribute_long.set--> */
{
    self->fAttributeLong = in_value;
    self->fGlobalCount++;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.rw_attribute_DOMString.get--> */
sii_int
(jsbFMyGlobalObject__get__rw_attribute_DOMString)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.rw_attribute_DOMString.get--> */
{
    if (self->fAttributeDOMString != sii_nil) {
        jsbFBindString_AddRef(self->fAttributeDOMString);
    }
    *out_value = self->fAttributeDOMString;
    self->fGlobalCount++;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.rw_attribute_DOMString.set--> */
sii_int
(jsbFMyGlobalObject__set__rw_attribute_DOMString)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.rw_attribute_DOMString.set--> */
{
    if (self->fAttributeDOMString != sii_nil) {
        jsbFBindString_DelRef(self->fAttributeDOMString);
    }
    if (in_value != sii_nil) {
        jsbFBindString_AddRef(in_value);
    }
    self->fAttributeDOMString = in_value;
    self->fGlobalCount++;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.ro_attribute_long.get--> */
sii_int
(jsbFMyGlobalObject__get__ro_attribute_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.ro_attribute_long.get--> */
{
    return jsbFMyGlobalObject_Get_Rw_attribute_long(self, in_task, out_value, out_exception);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.ro_attribute_DOMString.get--> */
sii_int
(jsbFMyGlobalObject__get__ro_attribute_DOMString)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.ro_attribute_DOMString.get--> */
{
    return jsbFMyGlobalObject_Get_Rw_attribute_DOMString(self, in_task, out_value, out_exception);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_boolean.get--> */
sii_int
(jsbFMyGlobalObject__get__progressive_rw_attribute_boolean)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_boolean_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_boolean.get--> */
{
    self->fGlobalCount++;
    (*in_return_proc)(in_userdata, SII_E_OK, self->fProgressiveAttributeBoolean, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_boolean.set--> */
sii_int
(jsbFMyGlobalObject__set__progressive_rw_attribute_boolean)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_bool in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_boolean_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_boolean.set--> */
{
    self->fGlobalCount++;
    self->fProgressiveAttributeBoolean = in_value;
    (*in_return_proc)(in_userdata, SII_E_OK, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_unsigned_short.get--> */
sii_int
(jsbFMyGlobalObject__get__progressive_rw_attribute_unsigned_short)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_unsigned_short_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_unsigned_short.get--> */
{
    self->fGlobalCount++;
    (*in_return_proc)(in_userdata, SII_E_OK, self->fProgressiveAttributeUnsignedShort, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_unsigned_short.set--> */
sii_int
(jsbFMyGlobalObject__set__progressive_rw_attribute_unsigned_short)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_half in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_unsigned_short_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_unsigned_short.set--> */
{
    self->fGlobalCount++;
    self->fProgressiveAttributeUnsignedShort = in_value;
    (*in_return_proc)(in_userdata, SII_E_OK, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_long.get--> */
sii_int
(jsbFMyGlobalObject__get__progressive_rw_attribute_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_long_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_long.get--> */
{
    self->fGlobalCount++;
    (*in_return_proc)(in_userdata, SII_E_OK, self->fProgressiveAttributeLong, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_long.set--> */
sii_int
(jsbFMyGlobalObject__set__progressive_rw_attribute_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_long_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_long.set--> */
{
    self->fGlobalCount++;
    self->fProgressiveAttributeLong = in_value;
    (*in_return_proc)(in_userdata, SII_E_OK, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_unsigned_long.get--> */
sii_int
(jsbFMyGlobalObject__get__progressive_rw_attribute_unsigned_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_unsigned_long_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_unsigned_long.get--> */
{
    self->fGlobalCount++;
    (*in_return_proc)(in_userdata, SII_E_OK, self->fProgressiveAttributeUnsignedLong, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_unsigned_long.set--> */
sii_int
(jsbFMyGlobalObject__set__progressive_rw_attribute_unsigned_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_word in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_unsigned_long_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_unsigned_long.set--> */
{
    self->fGlobalCount++;
    self->fProgressiveAttributeUnsignedLong = in_value;
    (*in_return_proc)(in_userdata, SII_E_OK, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_double.get--> */
sii_int
(jsbFMyGlobalObject__get__progressive_rw_attribute_double)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_double_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_double.get--> */
{
    self->fGlobalCount++;
    (*in_return_proc)(in_userdata, SII_E_OK, self->fProgressiveAttributeDouble, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_double.set--> */
sii_int
(jsbFMyGlobalObject__set__progressive_rw_attribute_double)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_double in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_double_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_double.set--> */
{
    self->fGlobalCount++;
    self->fProgressiveAttributeDouble = in_value;
    (*in_return_proc)(in_userdata, SII_E_OK, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_DOMString.get--> */
sii_int
(jsbFMyGlobalObject__get__progressive_rw_attribute_DOMString)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_rw_attribute_DOMString_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_DOMString.get--> */
{
    self->fGlobalCount++;
    if (self->fProgressiveAttributeDOMString != sii_nil) {
        jsbFBindString_AddRef(self->fProgressiveAttributeDOMString);
    }
    (*in_return_proc)(in_userdata, SII_E_OK, self->fProgressiveAttributeDOMString, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_DOMString.set--> */
sii_int
(jsbFMyGlobalObject__set__progressive_rw_attribute_DOMString)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_rw_attribute_DOMString_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_rw_attribute_DOMString.set--> */
{
    self->fGlobalCount++;
    if (in_value != sii_nil) {
        jsbFBindString_AddRef(in_value);
    }
    if (self->fProgressiveAttributeDOMString != sii_nil) {
        jsbFBindString_DelRef(self->fProgressiveAttributeDOMString);
    }
    self->fProgressiveAttributeDOMString = in_value;
    (*in_return_proc)(in_userdata, SII_E_OK, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_ro_attribute_boolean.get--> */
sii_int
(jsbFMyGlobalObject__get__progressive_ro_attribute_boolean)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_boolean_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_ro_attribute_boolean.get--> */
{
    return jsbFMyGlobalObject_Get_Progressive_rw_attribute_boolean(self, in_task, in_userdata, in_return_proc);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_ro_attribute_unsigned_short.get--> */
sii_int
(jsbFMyGlobalObject__get__progressive_ro_attribute_unsigned_short)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_unsigned_short_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_ro_attribute_unsigned_short.get--> */
{
    return jsbFMyGlobalObject_Get_Progressive_rw_attribute_unsigned_short(self, in_task, in_userdata, in_return_proc);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_ro_attribute_long.get--> */
sii_int
(jsbFMyGlobalObject__get__progressive_ro_attribute_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_long_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_ro_attribute_long.get--> */
{
    return jsbFMyGlobalObject_Get_Progressive_rw_attribute_long(self, in_task, in_userdata, in_return_proc);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_ro_attribute_unsigned_long.get--> */
sii_int
(jsbFMyGlobalObject__get__progressive_ro_attribute_unsigned_long)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_unsigned_long_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_ro_attribute_unsigned_long.get--> */
{
    return jsbFMyGlobalObject_Get_Progressive_rw_attribute_unsigned_long(self, in_task, in_userdata, in_return_proc);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_ro_attribute_double.get--> */
sii_int
(jsbFMyGlobalObject__get__progressive_ro_attribute_double)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_double_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_ro_attribute_double.get--> */
{
    return jsbFMyGlobalObject_Get_Progressive_rw_attribute_double(self, in_task, in_userdata, in_return_proc);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_ro_attribute_DOMString.get--> */
sii_int
(jsbFMyGlobalObject__get__progressive_ro_attribute_DOMString)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_ro_attribute_DOMString_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_ro_attribute_DOMString.get--> */
{
    return jsbFMyGlobalObject_Get_Progressive_rw_attribute_DOMString(self, in_task, in_userdata, in_return_proc);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.method_throw_exception.method--> */
sii_int
(jsbFMyGlobalObject__method__method_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.method_throw_exception.method--> */
{
    self->fGlobalCount++;
    *out_exception = jsbFInternalException_E_NOT_IMPLEMENTED;
    return SII_E_EXCEPTION;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.method_throw_nomem.method--> */
sii_int
(jsbFMyGlobalObject__method__method_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.method_throw_nomem.method--> */
{
    self->fGlobalCount++;
    return SII_E_NOMEM;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.method_MyAny_throw_exception.method--> */
sii_int
(jsbFMyGlobalObject__method__method_MyAny_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.method_MyAny_throw_exception.method--> */
{
    self->fGlobalCount++;
    *out_exception = jsbFInternalException_E_NOT_IMPLEMENTED;
    return SII_E_EXCEPTION;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.method_MyAny_throw_nomem.method--> */
sii_int
(jsbFMyGlobalObject__method__method_MyAny_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.method_MyAny_throw_nomem.method--> */
{
    self->fGlobalCount++;
    return SII_E_NOMEM;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.attribute_throw_exception.get--> */
sii_int
(jsbFMyGlobalObject__get__attribute_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.attribute_throw_exception.get--> */
{
    self->fGlobalCount++;
    *out_exception = jsbFInternalException_E_NOT_IMPLEMENTED;
    return SII_E_EXCEPTION;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.attribute_throw_exception.set--> */
sii_int
(jsbFMyGlobalObject__set__attribute_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.attribute_throw_exception.set--> */
{
    self->fGlobalCount++;
    *out_exception = jsbFInternalException_E_NOT_IMPLEMENTED;
    return SII_E_EXCEPTION;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.attribute_throw_nomem.get--> */
sii_int
(jsbFMyGlobalObject__get__attribute_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.attribute_throw_nomem.get--> */
{
    self->fGlobalCount++;
    return SII_E_NOMEM;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.attribute_throw_nomem.set--> */
sii_int
(jsbFMyGlobalObject__set__attribute_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.attribute_throw_nomem.set--> */
{
    self->fGlobalCount++;
    return SII_E_NOMEM;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.attribute_MyAny_throw_exception.get--> */
sii_int
(jsbFMyGlobalObject__get__attribute_MyAny_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.attribute_MyAny_throw_exception.get--> */
{
    self->fGlobalCount++;
    *out_exception = jsbFInternalException_E_NOT_IMPLEMENTED;
    return SII_E_EXCEPTION;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.attribute_MyAny_throw_exception.set--> */
sii_int
(jsbFMyGlobalObject__set__attribute_MyAny_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.attribute_MyAny_throw_exception.set--> */
{
    self->fGlobalCount++;
    *out_exception = jsbFInternalException_E_NOT_IMPLEMENTED;
    return SII_E_EXCEPTION;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.attribute_MyAny_throw_nomem.get--> */
sii_int
(jsbFMyGlobalObject__get__attribute_MyAny_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.attribute_MyAny_throw_nomem.get--> */
{
    self->fGlobalCount++;
    return SII_E_NOMEM;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.attribute_MyAny_throw_nomem.set--> */
sii_int
(jsbFMyGlobalObject__set__attribute_MyAny_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.attribute_MyAny_throw_nomem.set--> */
{
    self->fGlobalCount++;
    return SII_E_NOMEM;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_method_throw_exception.method--> */
sii_int
(jsbFMyGlobalObject__method__progressive_method_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_throw_exception_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_method_throw_exception.method--> */
{
    self->fGlobalCount++;
    (*in_return_proc)(in_userdata, SII_E_EXCEPTION, jsbFInternalException_E_NOT_IMPLEMENTED);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_method_throw_nomem.method--> */
sii_int
(jsbFMyGlobalObject__method__progressive_method_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_throw_nomem_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_method_throw_nomem.method--> */
{
    self->fGlobalCount++;
    (*in_return_proc)(in_userdata, SII_E_NOMEM, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_method_MyAny_throw_exception.method--> */
sii_int
(jsbFMyGlobalObject__method__progressive_method_MyAny_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_exception_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_method_MyAny_throw_exception.method--> */
{
    self->fGlobalCount++;
    (*in_return_proc)(in_userdata, SII_E_EXCEPTION, 0, jsbFInternalException_E_NOT_IMPLEMENTED);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_method_MyAny_throw_nomem.method--> */
sii_int
(jsbFMyGlobalObject__method__progressive_method_MyAny_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_nomem_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_method_MyAny_throw_nomem.method--> */
{
    self->fGlobalCount++;
    (*in_return_proc)(in_userdata, SII_E_NOMEM, sii_nil, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_throw_exception.get--> */
sii_int
(jsbFMyGlobalObject__get__progressive_attribute_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_throw_exception_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_throw_exception.get--> */
{
    self->fGlobalCount++;
    (*in_return_proc)(in_userdata, SII_E_EXCEPTION, 0, jsbFInternalException_E_NOT_IMPLEMENTED);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_throw_exception.set--> */
sii_int
(jsbFMyGlobalObject__set__progressive_attribute_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_throw_exception_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_throw_exception.set--> */
{
    self->fGlobalCount++;
    (*in_return_proc)(in_userdata, SII_E_EXCEPTION, jsbFInternalException_E_NOT_IMPLEMENTED);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_throw_nomem.get--> */
sii_int
(jsbFMyGlobalObject__get__progressive_attribute_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_throw_nomem_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_throw_nomem.get--> */
{
    self->fGlobalCount++;
    (*in_return_proc)(in_userdata, SII_E_NOMEM, 0, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_throw_nomem.set--> */
sii_int
(jsbFMyGlobalObject__set__progressive_attribute_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_throw_nomem_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_throw_nomem.set--> */
{
    self->fGlobalCount++;
    (*in_return_proc)(in_userdata, SII_E_NOMEM, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_MyAny_throw_exception.get--> */
sii_int
(jsbFMyGlobalObject__get__progressive_attribute_MyAny_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_exception_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_MyAny_throw_exception.get--> */
{
    self->fGlobalCount++;
    (*in_return_proc)(in_userdata, SII_E_EXCEPTION, sii_nil, jsbFInternalException_E_NOT_IMPLEMENTED);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_MyAny_throw_exception.set--> */
sii_int
(jsbFMyGlobalObject__set__progressive_attribute_MyAny_throw_exception)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_exception_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_MyAny_throw_exception.set--> */
{
    self->fGlobalCount++;
    (*in_return_proc)(in_userdata, SII_E_EXCEPTION, jsbFInternalException_E_NOT_IMPLEMENTED);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_MyAny_throw_nomem.get--> */
sii_int
(jsbFMyGlobalObject__get__progressive_attribute_MyAny_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_nomem_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_MyAny_throw_nomem.get--> */
{
    self->fGlobalCount++;
    (*in_return_proc)(in_userdata, SII_E_NOMEM, sii_nil, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_MyAny_throw_nomem.set--> */
sii_int
(jsbFMyGlobalObject__set__progressive_attribute_MyAny_throw_nomem)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_nomem_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_MyAny_throw_nomem.set--> */
{
    self->fGlobalCount++;
    (*in_return_proc)(in_userdata, SII_E_NOMEM, sii_nil);
    return SII_IDL_POLL_DONE;
}

struct jsbFThrowExceptionContext_ {
    nivFTaskLocalContext fBase;
    sii_opaque fUserData;
    jsbFIMyGlobalObject_Get_Progressive_attribute_throw_exception_2_ReturnProc fReturnIntProc;
    jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_exception_2_ReturnProc fReturnMyAnyProc;
    jsbFIMyGlobalObject_Set_Progressive_attribute_throw_exception_2_ReturnProc fReturnVoidProc;
};
typedef struct jsbFThrowExceptionContext_ jsbFThrowExceptionContext;

static sii_int
jsbFThrowExceptionContext_Progress(nivFTaskLocalContext *in_context)
{
    jsbFThrowExceptionContext *context = sii_reint_cast(jsbFThrowExceptionContext *, in_context);

    if (context->fReturnIntProc != sii_nil) {
        (*context->fReturnIntProc)(context->fUserData, SII_E_EXCEPTION, 0, jsbFInternalException_E_NOT_IMPLEMENTED);
    } else if (context->fReturnMyAnyProc != sii_nil) {
        (*context->fReturnMyAnyProc)(context->fUserData, SII_E_EXCEPTION, sii_nil, jsbFInternalException_E_NOT_IMPLEMENTED);
    } else {
        (*context->fReturnVoidProc)(context->fUserData, SII_E_EXCEPTION, jsbFInternalException_E_NOT_IMPLEMENTED);
    }
    return SII_IDL_POLL_DONE;
}

static void
jsbFThrowExceptionContext_Finalize(nivFTaskLocalContext *in_context)
{
}

static sii_int
jsbFMyGlobalObject_ThrowException(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata,
                                  jsbFIMyGlobalObject_Get_Progressive_attribute_throw_exception_2_ReturnProc in_sii_int_proc,
                                  jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_exception_2_ReturnProc in_myany_proc,
                                  jsbFIMyGlobalObject_Set_Progressive_attribute_throw_exception_2_ReturnProc in_void_proc)
{
    jsbFThrowExceptionContext *context;

    SII_ASSERT(in_sii_int_proc != sii_nil || in_myany_proc != sii_nil || in_void_proc != sii_nil);

    context = nivFTask_NewLocalContext(in_task, sii_sizeof(jsbFThrowExceptionContext));
    if (context == sii_nil) {
        if (in_sii_int_proc != sii_nil) {
            (*in_sii_int_proc)(in_userdata, SII_E_NOMEM, 0, sii_nil);
        } else {
            (*in_void_proc)(in_userdata, SII_E_NOMEM, sii_nil);
        }
        return SII_IDL_POLL_DONE;
    }
    nivFTaskLocalContext_Initialize(&context->fBase, jsbFThrowExceptionContext_Progress, jsbFThrowExceptionContext_Finalize);
    context->fUserData = in_userdata;
    context->fReturnIntProc = in_sii_int_proc;
    context->fReturnMyAnyProc = in_myany_proc;
    context->fReturnVoidProc = in_void_proc;
    nivFTask_PushLocalContext(in_task, context);
    return SII_IDL_POLL_CONTINUE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_method_throw_exception_2.method--> */
sii_int
(jsbFMyGlobalObject__method__progressive_method_throw_exception_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_throw_exception_2_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_method_throw_exception_2.method--> */
{
    self->fGlobalCount++;
    return jsbFMyGlobalObject_ThrowException(self, in_task, in_userdata, sii_nil, sii_nil, in_return_proc);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_method_throw_nomem_2.method--> */
sii_int
(jsbFMyGlobalObject__method__progressive_method_throw_nomem_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_throw_nomem_2_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_method_throw_nomem_2.method--> */
{
    SII_ASSERT_MSG(sii_false, "jsbFMyGlobalObject__method__progressive_method_throw_nomem_2 is not yet implemented.");
    (*in_return_proc)(in_userdata, SII_E_EXCEPTION, jsbFInternalException_E_NOT_IMPLEMENTED);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_method_MyAny_throw_exception_2.method--> */
sii_int
(jsbFMyGlobalObject__method__progressive_method_MyAny_throw_exception_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_exception_2_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_method_MyAny_throw_exception_2.method--> */
{
    self->fGlobalCount++;
    return jsbFMyGlobalObject_ThrowException(self, in_task, in_userdata, sii_nil, in_return_proc, sii_nil);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_method_MyAny_throw_nomem_2.method--> */
sii_int
(jsbFMyGlobalObject__method__progressive_method_MyAny_throw_nomem_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Progressive_method_MyAny_throw_nomem_2_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_method_MyAny_throw_nomem_2.method--> */
{
    SII_ASSERT_MSG(sii_false, "jsbFMyGlobalObject__method__progressive_method_MyAny_throw_nomem_2 is not yet implemented.");
    (*in_return_proc)(in_userdata, SII_E_EXCEPTION, 0, jsbFInternalException_E_NOT_IMPLEMENTED);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_throw_exception_2.get--> */
sii_int
(jsbFMyGlobalObject__get__progressive_attribute_throw_exception_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_throw_exception_2_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_throw_exception_2.get--> */
{
    self->fGlobalCount++;
    return jsbFMyGlobalObject_ThrowException(self, in_task, in_userdata, in_return_proc, sii_nil, sii_nil);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_throw_exception_2.set--> */
sii_int
(jsbFMyGlobalObject__set__progressive_attribute_throw_exception_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_throw_exception_2_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_throw_exception_2.set--> */
{
    self->fGlobalCount++;
    return jsbFMyGlobalObject_ThrowException(self, in_task, in_userdata, sii_nil, sii_nil, in_return_proc);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_throw_nomem_2.get--> */
sii_int
(jsbFMyGlobalObject__get__progressive_attribute_throw_nomem_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_throw_nomem_2_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_throw_nomem_2.get--> */
{
    SII_ASSERT_MSG(sii_false, "jsbFMyGlobalObject__get__progressive_attribute_throw_nomem_2 is not yet implemented.");
    (*in_return_proc)(in_userdata, SII_E_EXCEPTION, 0, jsbFInternalException_E_NOT_IMPLEMENTED);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_throw_nomem_2.set--> */
sii_int
(jsbFMyGlobalObject__set__progressive_attribute_throw_nomem_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_int in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_throw_nomem_2_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_throw_nomem_2.set--> */
{
    SII_ASSERT_MSG(sii_false, "jsbFMyGlobalObject__set__progressive_attribute_throw_nomem_2 is not yet implemented.");
    (*in_return_proc)(in_userdata, SII_E_EXCEPTION, jsbFInternalException_E_NOT_IMPLEMENTED);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_MyAny_throw_exception_2.get--> */
sii_int
(jsbFMyGlobalObject__get__progressive_attribute_MyAny_throw_exception_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_exception_2_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_MyAny_throw_exception_2.get--> */
{
    self->fGlobalCount++;
    return jsbFMyGlobalObject_ThrowException(self, in_task, in_userdata, sii_nil, in_return_proc, sii_nil);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_MyAny_throw_exception_2.set--> */
sii_int
(jsbFMyGlobalObject__set__progressive_attribute_MyAny_throw_exception_2)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_exception_2_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_MyAny_throw_exception_2.set--> */
{
    self->fGlobalCount++;
    return jsbFMyGlobalObject_ThrowException(self, in_task, in_userdata, sii_nil, sii_nil, in_return_proc);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_MyAny_throw_nomem_2.get--> */
sii_int
(jsbFMyGlobalObject__get__progressive_attribute_MyAny_throw_nomem_2)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Progressive_attribute_MyAny_throw_nomem_2_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_MyAny_throw_nomem_2.get--> */
{
    SII_ASSERT_MSG(sii_false, "jsbFMyGlobalObject__get__progressive_attribute_MyAny_throw_nomem_2 is not yet implemented.");
    (*in_return_proc)(in_userdata, SII_E_EXCEPTION, 0, jsbFInternalException_E_NOT_IMPLEMENTED);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_MyAny_throw_nomem_2.set--> */
sii_int
(jsbFMyGlobalObject__set__progressive_attribute_MyAny_throw_nomem_2)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyAny *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Progressive_attribute_MyAny_throw_nomem_2_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.progressive_attribute_MyAny_throw_nomem_2.set--> */
{
    SII_ASSERT_MSG(sii_false, "jsbFMyGlobalObject__set__progressive_attribute_MyAny_throw_nomem_2 is not yet implemented.");
    (*in_return_proc)(in_userdata, SII_E_EXCEPTION, jsbFInternalException_E_NOT_IMPLEMENTED);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.sameOrigin.method--> */
sii_int
(jsbFMyGlobalObject__method__sameOrigin)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.sameOrigin.method--> */
{
    self->fGlobalCount++;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.allAccess.method--> */
sii_int
(jsbFMyGlobalObject__method__allAccess)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.allAccess.method--> */
{
    self->fGlobalCount++;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.createSecureArray.method--> */
sii_int
(jsbFMyGlobalObject__method__createSecureArray)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_word in_length, jsbFIMySecureArray **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.createSecureArray.method--> */
{
    jsbFMySecureArray *ary;

    ary = jsbFMySecureArray_New(nivFTask_PeekBindContext(in_task), self->fHostContext, in_length);
    if (ary == sii_nil)
        return SII_E_NOMEM;
    *out_value = jsbFMySecureArray_tojsbFIMySecureArray(ary);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.createUnsecureArray.method--> */
sii_int
(jsbFMyGlobalObject__method__createUnsecureArray)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_word in_length, jsbFIMyUnsecureArray **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.createUnsecureArray.method--> */
{
    jsbFMyUnsecureArray *ary;

    ary = jsbFMyUnsecureArray_New(nivFTask_PeekBindContext(in_task), self->fHostContext, in_length);
    if (ary == sii_nil)
        return SII_E_NOMEM;
    *out_value = jsbFMyUnsecureArray_tojsbFIMyUnsecureArray(ary);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.onclick.get--> */
sii_int
(jsbFMyGlobalObject__get__onclick)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Get_Onclick_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.onclick.get--> */
{
    jsbFFunctionObject *functionobject;

    functionobject = (self->fPageScript != sii_nil) ? jsbFPageScript_PeekFunctionObject(self->fPageScript) : sii_nil;
    (*in_return_proc)(in_userdata, SII_E_OK, functionobject, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.onclick.set--> */
sii_int
(jsbFMyGlobalObject__set__onclick)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFFunctionObject *in_value, sii_opaque in_userdata, jsbFIMyGlobalObject_Set_Onclick_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.onclick.set--> */
{
    jsbFException *exception;
    sii_int err;

    err = jsbFMyGlobalObject_Method_AddClickListener(self, in_task, in_value, &exception);
    (*in_return_proc)(in_userdata, err, exception);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.addClickListener.method--> */
sii_int
(jsbFMyGlobalObject__method__addClickListener)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFFunctionObject *in_listener, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.addClickListener.method--> */
{
    if (self->fPageScript == sii_nil) {
        self->fPageScript = jsbFPageScript_New(self->fHostContext, &self->fHostContext->fPageScriptList, jsbFMyGlobalObject_tojsbFPageScriptOwner(self), in_listener);
        if (self->fPageScript == sii_nil) {
            return SII_E_NOMEM;
        }
    } else {
        jsbFPageScript_SetFunctionObject(self->fPageScript, in_listener);
    }
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.click.method--> */
sii_int
(jsbFMyGlobalObject__method__click)(jsbFMyGlobalObject *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyGlobalObject_Method_Click_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.click.method--> */
{
    if (self->fPageScript == sii_nil) {
        (*in_return_proc)(in_userdata, SII_E_OK, sii_nil);
        return SII_IDL_POLL_DONE;
    }
    return nivFTask_ExecutePageScript(in_task, self->fPageScript, jsbFMyGlobalObject_tojsbFIUnknown(self), in_userdata, in_return_proc);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.Image.method--> */
sii_int
(jsbFMyGlobalObject__method__Image)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMyElement **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.Image.method--> */
{
    return jsbFMyGlobalObject_Method_CreateElement(self, in_task, out_value, out_exception);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.constructor_with_argument.method--> */
sii_int
(jsbFMyGlobalObject__method__constructor_with_argument)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_text, sii_int in_index, jsbFIMyElement **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.constructor_with_argument.method--> */
{
    SII_DP(("constructor_with_argument: in_text = %.*w, in_index = %d", jsbFBindString_Length(in_text), jsbFBindString_GetBuffer(in_text), in_index));
    return jsbFMyGlobalObject_Method_CreateElement(self, in_task, out_value, out_exception);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.special_operations.get--> */
sii_int
(jsbFMyGlobalObject__get__special_operations)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFIMySpecialOperations **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.special_operations.get--> */
{
    jsbFBindContext *bindcontext;

    if (self->fSpecialOperations == sii_nil) {
        bindcontext = jsbFMyGlobalObject_PeekBindContext(self);
        self->fSpecialOperations = jsbFMySpecialOperations_New(bindcontext, self->fHostContext);
        if (self->fSpecialOperations == sii_nil) {
            return SII_E_NOMEM;
        }
    }
    jsbFMySpecialOperations_AddRef(self->fSpecialOperations);
    *out_value = jsbFMySpecialOperations_tojsbFIMySpecialOperations(self->fSpecialOperations);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.constructor_with_overload.method--> */
sii_int
(jsbFMyGlobalObject__method__constructor_with_overload)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_text, jsbFIMyElement **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.constructor_with_overload.method--> */
{
    SII_DP(("constructor_with_overload: in_text = %.*w", jsbFBindString_Length(in_text), jsbFBindString_GetBuffer(in_text)));
    return jsbFMyGlobalObject_Method_CreateElement(self, in_task, out_value, out_exception);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.constructor_with_overload2.method--> */
sii_int
(jsbFMyGlobalObject__method__constructor_with_overload2)(jsbFMyGlobalObject *self, nivFTask *in_task, jsbFBindString *in_text, sii_int in_index, jsbFIMyElement **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.constructor_with_overload2.method--> */
{
    SII_DP(("constructor_with_overload: in_text = %.*w, in_index = %d", jsbFBindString_Length(in_text), jsbFBindString_GetBuffer(in_text), in_index));
    return jsbFMyGlobalObject_Method_CreateElement(self, in_task, out_value, out_exception);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.setChild._native--> */
void
(jsbFMyGlobalObject__setChild)(jsbFMyGlobalObject *self, jsbFIWindowProxy*in_child)
/* </jsb:DO_NOT_EDIT><!--jsbFMyGlobalObject.setChild._native--> */
{
    jsbFIWindowProxy *old_value;

    if (in_child != sii_nil) {
        jsbFIWindowProxy_AddRef(in_child);
    }
    old_value = self->fChild;
    self->fChild = in_child;
    if (old_value != sii_nil) {
        jsbFIWindowProxy_DelRef(old_value);
    }
}

/* jsbFMyWindowProxy */

/* <jsb:DO_NOT_EDIT><!--jsbFMyWindowProxy.initialize._constructor--> */
sii_bool
jsbFMyWindowProxy__initialize__(jsbFMyWindowProxy *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyWindowProxy.initialize._constructor--> */
{
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyWindowProxy.finalize._constructor--> */
#if 0

        jsbFIUnknown *fRealUnknown;

#endif
void
jsbFMyWindowProxy__finalize__(jsbFMyWindowProxy *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyWindowProxy.finalize._constructor--> */
{
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyWindowProxy.enumRef2._embed--> */
sii_int
(jsbFMyWindowProxy__enumRef2)(jsbFMyWindowProxy *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyWindowProxy.enumRef2._embed--> */
{
    SII_ASSERT(in_len >= 1);
    in_buf[0] = self->fRealUnknown;
    return 1;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyWindowProxy.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyWindowProxy__peekHostContext)(jsbFMyWindowProxy *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyWindowProxy.peekHostContext._embed--> */
{
    return sii_nil;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyWindowProxy.debugPrint._embed--> */
void
(jsbFMyWindowProxy__debugPrint)(jsbFMyWindowProxy *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyWindowProxy.debugPrint._embed--> */
{
    SII_ASSERT_MSG(sii_false, "jsbFMyWindowProxy__debugPrint is not yet implemented.");
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyWindowProxy.peekRealWindow._native--> */
jsbFIUnknown*
(jsbFMyWindowProxy__peekRealWindow)(jsbFMyWindowProxy *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyWindowProxy.peekRealWindow._native--> */
{
    return self->fRealUnknown;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyWindowProxy.setRealUnknown._native--> */
void
(jsbFMyWindowProxy__setRealUnknown)(jsbFMyWindowProxy *self, jsbFIUnknown*in_unknown)
/* </jsb:DO_NOT_EDIT><!--jsbFMyWindowProxy.setRealUnknown._native--> */
{
    jsbFIUnknown *old;

    if (in_unknown != sii_nil) {
        jsbFIUnknown_AddRef(in_unknown);
    }
    old = self->fRealUnknown;
    self->fRealUnknown = in_unknown;
    if (old != sii_nil) {
        jsbFIUnknown_DelRef(old);
    }
}
