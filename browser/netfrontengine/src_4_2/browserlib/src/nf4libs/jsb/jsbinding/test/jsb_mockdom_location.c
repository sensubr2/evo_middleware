/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include "idl_mockdom_location.h"

/* jsbFMyLocation */

/* <jsb:DO_NOT_EDIT><!--jsbFMyLocation.initialize._constructor--> */
sii_bool
jsbFMyLocation__initialize__(jsbFMyLocation *self, jsbFHostContext*in_hostcontext)
/* </jsb:DO_NOT_EDIT><!--jsbFMyLocation.initialize._constructor--> */
{
    self->fHostContext = in_hostcontext;
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyLocation.finalize._constructor--> */
#if 0

        jsbFHostContext *fHostContext;
        jsbFBindString *fHref;

#endif
void
jsbFMyLocation__finalize__(jsbFMyLocation *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyLocation.finalize._constructor--> */
{
    if (self->fHref != sii_nil) {
        jsbFBindString_DelRef(self->fHref);
    }
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyLocation.enumRef2._embed--> */
sii_int
(jsbFMyLocation__enumRef2)(jsbFMyLocation *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyLocation.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyLocation.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyLocation__peekHostContext)(jsbFMyLocation *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyLocation.peekHostContext._embed--> */
{
    return self->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyLocation.debugPrint._embed--> */
void
(jsbFMyLocation__debugPrint)(jsbFMyLocation *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyLocation.debugPrint._embed--> */
{
    SII_ASSERT_MSG(sii_false, "jsbFMyLocation__debugPrint is not yet implemented.");
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyLocation.href.get--> */
sii_int
(jsbFMyLocation__get__href)(jsbFMyLocation *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyLocation.href.get--> */
{
    if (self->fHref != sii_nil) {
        jsbFBindString_AddRef(self->fHref);
    }
    *out_value = self->fHref;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyLocation.href.set--> */
sii_int
(jsbFMyLocation__set__href)(jsbFMyLocation *self, nivFTask *in_task, jsbFBindString *in_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyLocation.href.set--> */
{
    SII_ASSERT(in_value);

    if (in_value != sii_nil) {
        jsbFBindString_AddRef(in_value);
    }
    if (self->fHref != sii_nil) {
        jsbFBindString_DelRef(self->fHref);
    }
    self->fHref = in_value;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyLocation.progressive_href.get--> */
sii_int
(jsbFMyLocation__get__progressive_href)(jsbFMyLocation *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyLocation_Get_Progressive_href_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyLocation.progressive_href.get--> */
{
    jsbFBindString *value;

    if (self->fHref != sii_nil) {
        jsbFBindString_AddRef(self->fHref);
    }
    value = self->fHref;
    (*in_return_proc)(in_userdata, SII_E_OK, value, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyLocation.progressive_href.set--> */
sii_int
(jsbFMyLocation__set__progressive_href)(jsbFMyLocation *self, nivFTask *in_task, jsbFBindString *in_value, sii_opaque in_userdata, jsbFIMyLocation_Set_Progressive_href_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyLocation.progressive_href.set--> */
{
    if (in_value != sii_nil) {
        jsbFBindString_AddRef(in_value);
    }
    if (self->fHref != sii_nil) {
        jsbFBindString_DelRef(self->fHref);
    }
    self->fHref = in_value;
    (*in_return_proc)(in_userdata, SII_E_OK, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyLocation.assign.method--> */
sii_int
(jsbFMyLocation__method__assign)(jsbFMyLocation *self, nivFTask *in_task, jsbFBindString *in_url, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyLocation.assign.method--> */
{
    return jsbFMyLocation_Set_Href(self, in_task, in_url, out_exception);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyLocation.replace.method--> */
sii_int
(jsbFMyLocation__method__replace)(jsbFMyLocation *self, nivFTask *in_task, jsbFBindString *in_url, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyLocation.replace.method--> */
{
    return jsbFMyLocation_Set_Href(self, in_task, in_url, out_exception);
}

/* jsbFMySecureArray */

/* <jsb:DO_NOT_EDIT><!--jsbFMySecureArray.initialize._constructor--> */
sii_bool
jsbFMySecureArray__initialize__(jsbFMySecureArray *self, jsbFHostContext*in_hostcontext, sii_word in_length)
/* </jsb:DO_NOT_EDIT><!--jsbFMySecureArray.initialize._constructor--> */
{
    self->fHostContext = in_hostcontext;
    self->fLength = in_length;
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySecureArray.finalize._constructor--> */
#if 0

        jsbFHostContext *fHostContext;
        sii_word fLength;

#endif
void
jsbFMySecureArray__finalize__(jsbFMySecureArray *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMySecureArray.finalize._constructor--> */
{
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySecureArray.enumRef2._embed--> */
sii_int
(jsbFMySecureArray__enumRef2)(jsbFMySecureArray *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMySecureArray.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySecureArray.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMySecureArray__peekHostContext)(jsbFMySecureArray *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMySecureArray.peekHostContext._embed--> */
{
    return self->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySecureArray.debugPrint._embed--> */
void
(jsbFMySecureArray__debugPrint)(jsbFMySecureArray *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMySecureArray.debugPrint._embed--> */
{
    SII_ASSERT_MSG(sii_false, "jsbFMySecureArray__debugPrint is not yet implemented.");
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySecureArray.specialoperation__nameGetter._embed--> */
sii_int
(jsbFMySecureArray__specialoperation__nameGetter)(jsbFMySecureArray *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySecureArray.specialoperation__nameGetter._embed--> */
{
    *out_value = sii_nil;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySecureArray.specialoperation__indexGetter._embed--> */
sii_int
(jsbFMySecureArray__specialoperation__indexGetter)(jsbFMySecureArray *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySecureArray.specialoperation__indexGetter._embed--> */
{
    *out_value = sii_nil;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySecureArray.specialoperation__hasName._embed--> */
sii_int
(jsbFMySecureArray__specialoperation__hasName)(jsbFMySecureArray *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySecureArray.specialoperation__hasName._embed--> */
{
    return SII_E_NOTFOUND;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySecureArray.specialoperation__hasIndex._embed--> */
sii_int
(jsbFMySecureArray__specialoperation__hasIndex)(jsbFMySecureArray *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySecureArray.specialoperation__hasIndex._embed--> */
{
    if (in_index < self->fLength) {
        return SII_E_OK;
    }
    return SII_E_NOTFOUND;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySecureArray.length.get--> */
sii_int
(jsbFMySecureArray__get__length)(jsbFMySecureArray *self, nivFTask *in_task, sii_word *out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySecureArray.length.get--> */
{
    *out_value = self->fLength;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySecureArray.length.set--> */
sii_int
(jsbFMySecureArray__set__length)(jsbFMySecureArray *self, nivFTask *in_task, sii_word in_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySecureArray.length.set--> */
{
    self->fLength = in_value;
    return SII_E_OK;
}

/* jsbFMyUnsecureArray */

/* <jsb:DO_NOT_EDIT><!--jsbFMyUnsecureArray.initialize._constructor--> */
sii_bool
jsbFMyUnsecureArray__initialize__(jsbFMyUnsecureArray *self, jsbFHostContext*in_hostcontext, sii_word in_length)
/* </jsb:DO_NOT_EDIT><!--jsbFMyUnsecureArray.initialize._constructor--> */
{
    self->fHostContext = in_hostcontext;
    self->fLength = in_length;
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyUnsecureArray.finalize._constructor--> */
#if 0

        jsbFHostContext *fHostContext;
        sii_word fLength;

#endif
void
jsbFMyUnsecureArray__finalize__(jsbFMyUnsecureArray *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyUnsecureArray.finalize._constructor--> */
{
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyUnsecureArray.enumRef2._embed--> */
sii_int
(jsbFMyUnsecureArray__enumRef2)(jsbFMyUnsecureArray *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyUnsecureArray.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyUnsecureArray.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyUnsecureArray__peekHostContext)(jsbFMyUnsecureArray *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyUnsecureArray.peekHostContext._embed--> */
{
    return self->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyUnsecureArray.debugPrint._embed--> */
void
(jsbFMyUnsecureArray__debugPrint)(jsbFMyUnsecureArray *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyUnsecureArray.debugPrint._embed--> */
{
    SII_ASSERT_MSG(sii_false, "jsbFMyUnsecureArray__debugPrint is not yet implemented.");
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyUnsecureArray.specialoperation__nameGetter._embed--> */
sii_int
(jsbFMyUnsecureArray__specialoperation__nameGetter)(jsbFMyUnsecureArray *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyUnsecureArray.specialoperation__nameGetter._embed--> */
{
    *out_value = sii_nil;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyUnsecureArray.specialoperation__indexGetter._embed--> */
sii_int
(jsbFMyUnsecureArray__specialoperation__indexGetter)(jsbFMyUnsecureArray *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyUnsecureArray.specialoperation__indexGetter._embed--> */
{
    *out_value = sii_nil;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyUnsecureArray.specialoperation__hasName._embed--> */
sii_int
(jsbFMyUnsecureArray__specialoperation__hasName)(jsbFMyUnsecureArray *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyUnsecureArray.specialoperation__hasName._embed--> */
{
    return SII_E_NOTFOUND;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyUnsecureArray.specialoperation__hasIndex._embed--> */
sii_int
(jsbFMyUnsecureArray__specialoperation__hasIndex)(jsbFMyUnsecureArray *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyUnsecureArray.specialoperation__hasIndex._embed--> */
{
    if (in_index < self->fLength) {
        return SII_E_OK;
    }
    return SII_E_NOTFOUND;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyUnsecureArray.length.get--> */
sii_int
(jsbFMyUnsecureArray__get__length)(jsbFMyUnsecureArray *self, nivFTask *in_task, sii_word *out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyUnsecureArray.length.get--> */
{
    *out_value = self->fLength;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyUnsecureArray.length.set--> */
sii_int
(jsbFMyUnsecureArray__set__length)(jsbFMyUnsecureArray *self, nivFTask *in_task, sii_word in_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyUnsecureArray.length.set--> */
{
    self->fLength = in_value;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyLocation2.initialize._constructor--> */
sii_bool
jsbFMyLocation2__initialize__(jsbFMyLocation2 *self, jsbFHostContext*in_hostcontext)
/* </jsb:DO_NOT_EDIT><!--jsbFMyLocation2.initialize._constructor--> */
{
    self->fHostContext = in_hostcontext;
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyLocation2.finalize._constructor--> */
#if 0

        jsbFHostContext *fHostContext;
        jsbFBindString *fHref;

#endif
void
jsbFMyLocation2__finalize__(jsbFMyLocation2 *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyLocation2.finalize._constructor--> */
{
    if (self->fHref != sii_nil) {
        jsbFBindString_DelRef(self->fHref);
    }
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyLocation2.enumRef2._embed--> */
sii_int
(jsbFMyLocation2__enumRef2)(jsbFMyLocation2 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyLocation2.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyLocation2.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyLocation2__peekHostContext)(jsbFMyLocation2 *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyLocation2.peekHostContext._embed--> */
{
    return self->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyLocation2.debugPrint._embed--> */
void
(jsbFMyLocation2__debugPrint)(jsbFMyLocation2 *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyLocation2.debugPrint._embed--> */
{
    SII_ASSERT_MSG(sii_false, "jsbFMyLocation2__debugPrint is not yet implemented.");
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyLocation2.href.get--> */
sii_int
(jsbFMyLocation2__get__href)(jsbFMyLocation2 *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMyLocation2_Get_Href_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyLocation2.href.get--> */
{
    jsbFBindString *value;

    if (self->fHref != sii_nil) {
        jsbFBindString_AddRef(self->fHref);
    }
    value = self->fHref;
    (*in_return_proc)(in_userdata, SII_E_OK, value, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyLocation2.href.set--> */
sii_int
(jsbFMyLocation2__set__href)(jsbFMyLocation2 *self, nivFTask *in_task, jsbFBindString *in_value, sii_opaque in_userdata, jsbFIMyLocation2_Set_Href_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyLocation2.href.set--> */
{
    if (in_value != sii_nil) {
        jsbFBindString_AddRef(in_value);
    }
    if (self->fHref != sii_nil) {
        jsbFBindString_DelRef(self->fHref);
    }
    self->fHref = in_value;
    (*in_return_proc)(in_userdata, SII_E_OK, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyUnsecureLocation.initialize._constructor--> */
sii_bool
jsbFMyUnsecureLocation__initialize__(jsbFMyUnsecureLocation *self, jsbFHostContext*in_hostcontext)
/* </jsb:DO_NOT_EDIT><!--jsbFMyUnsecureLocation.initialize._constructor--> */
{
    self->fHostContext = in_hostcontext;
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyUnsecureLocation.finalize._constructor--> */
#if 0

        jsbFHostContext *fHostContext;
        jsbFBindString *fHref;

#endif
void
jsbFMyUnsecureLocation__finalize__(jsbFMyUnsecureLocation *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyUnsecureLocation.finalize._constructor--> */
{
    if (self->fHref != sii_nil) {
        jsbFBindString_DelRef(self->fHref);
    }
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyUnsecureLocation.enumRef2._embed--> */
sii_int
(jsbFMyUnsecureLocation__enumRef2)(jsbFMyUnsecureLocation *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyUnsecureLocation.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyUnsecureLocation.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyUnsecureLocation__peekHostContext)(jsbFMyUnsecureLocation *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyUnsecureLocation.peekHostContext._embed--> */
{
    return self->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyUnsecureLocation.debugPrint._embed--> */
void
(jsbFMyUnsecureLocation__debugPrint)(jsbFMyUnsecureLocation *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyUnsecureLocation.debugPrint._embed--> */
{
    SII_ASSERT_MSG(sii_false, "jsbFMyUnsecureLocation__debugPrint is not yet implemented.");
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyUnsecureLocation.href.get--> */
sii_int
(jsbFMyUnsecureLocation__get__href)(jsbFMyUnsecureLocation *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyUnsecureLocation.href.get--> */
{
    if (self->fHref != sii_nil) {
        jsbFBindString_AddRef(self->fHref);
    }
    *out_value = self->fHref;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyUnsecureLocation.href.set--> */
sii_int
(jsbFMyUnsecureLocation__set__href)(jsbFMyUnsecureLocation *self, nivFTask *in_task, jsbFBindString *in_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyUnsecureLocation.href.set--> */
{
    SII_ASSERT(in_value);

    if (in_value != sii_nil) {
        jsbFBindString_AddRef(in_value);
    }
    if (self->fHref != sii_nil) {
        jsbFBindString_DelRef(self->fHref);
    }
    self->fHref = in_value;
    return SII_E_OK;
}
