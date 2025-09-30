/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD. All rights reserved.
 *
 */


#include "idl_mockdom_specialoperation.h"
#include <sii/unicode.h>

/* Common */

static sii_int
jsbFMockDOM_Common_SpecialCase_HasName(jsbFBindString *in_name)
{
    SII_ROM static sii_wchar s1[] = {SII_C('t'), SII_C('e'), SII_C('s'), SII_C('t'), SII_C('1'), SII_C('\0')}; /* "test1" */
    SII_ROM static sii_wchar s2[] = {SII_C('t'), SII_C('e'), SII_C('s'), SII_C('t'), SII_C('2'), SII_C('\0')}; /* "test2" */

    if (sii_uc_strncmp(sii_const_cast(sii_wchar *, s1), jsbFBindString_GetBuffer(in_name), jsbFBindString_Length(in_name)) == 0 ||
        sii_uc_strncmp(sii_const_cast(sii_wchar *, s2), jsbFBindString_GetBuffer(in_name), jsbFBindString_Length(in_name)) == 0) {
        return SII_E_OK;
    }
    return SII_E_NOTFOUND;
}

static sii_int
jsbFMockDOM_Common_SpecialCase_HasName_OverrideBuiltins(jsbFBindString *in_name)
{
    SII_ROM static sii_wchar s1[] = {SII_C('a'), SII_C('t'), SII_C('t'), SII_C('r'), SII_C('0'), SII_C('\0')}; /* "attr0" */
    SII_ROM static sii_wchar s2[] = {SII_C('m'), SII_C('e'), SII_C('t'), SII_C('h'), SII_C('o'), SII_C('d'), SII_C('1'), SII_C('\0')}; /* "method1" */

    if (jsbFMockDOM_Common_SpecialCase_HasName(in_name) == SII_E_OK ||
        sii_uc_strncmp(sii_const_cast(sii_wchar *, s1), jsbFBindString_GetBuffer(in_name), jsbFBindString_Length(in_name)) == 0 ||
        sii_uc_strncmp(sii_const_cast(sii_wchar *, s2), jsbFBindString_GetBuffer(in_name), jsbFBindString_Length(in_name)) == 0) {
        return SII_E_OK;
    }
    return SII_E_NOTFOUND;
}

static sii_int
jsbFMockDOM_Common_SpecialCase_HasIndex(sii_word in_index)
{
    if (in_index <= jsbFIMySpecialOperations_INDEX_GETTER_MAX) {
        return SII_E_OK;
    }
    return SII_E_NOTFOUND;
}

static sii_int
jsbFMockDOM_Common_SpecialCase_NameGetter(jsbFHostContext *in_hostcontext, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value)
{
    jsbFBindContext *bindcontext;
    jsbFMyString *value;

    bindcontext = nivFTask_PeekBindContext(in_task);
    value = jsbFMyString_New(bindcontext, in_hostcontext, in_name);
    if (value == sii_nil) {
        return SII_E_NOMEM;
    }
    *out_value = jsbFMyString_tojsbFIUnknown(value);
    return SII_E_OK;
}

static sii_int
jsbFMockDOM_Common_SpecialCase_IndexGetter(jsbFHostContext *in_hostcontext, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value)
{
    jsbFBindContext *bindcontext;
    jsbFMyInteger *value;

    bindcontext = nivFTask_PeekBindContext(in_task);
    value = jsbFMyInteger_New(bindcontext, in_hostcontext, in_index);
    if (value == sii_nil) {
        return SII_E_NOMEM;
    }
    *out_value = jsbFMyInteger_tojsbFIUnknown(value);
    return SII_E_OK;
}

/* jsbFMyInteger */

/* <jsb:DO_NOT_EDIT><!--jsbFMyInteger.initialize._constructor--> */
sii_bool
jsbFMyInteger__initialize__(jsbFMyInteger *self, jsbFHostContext*in_hostcontext, sii_word in_value)
/* </jsb:DO_NOT_EDIT><!--jsbFMyInteger.initialize._constructor--> */
{
    self->fHostContext = in_hostcontext;
    self->fValue = in_value;
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyInteger.finalize._constructor--> */
#if 0

        jsbFHostContext *fHostContext;
		sii_word fValue;

#endif
void
jsbFMyInteger__finalize__(jsbFMyInteger *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyInteger.finalize._constructor--> */
{
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyInteger.enumRef2._embed--> */
sii_int
(jsbFMyInteger__enumRef2)(jsbFMyInteger *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyInteger.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyInteger.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyInteger__peekHostContext)(jsbFMyInteger *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyInteger.peekHostContext._embed--> */
{
    return self->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyInteger.debugPrint._embed--> */
void
(jsbFMyInteger__debugPrint)(jsbFMyInteger *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyInteger.debugPrint._embed--> */
{
    SII_ASSERT_MSG(sii_false, "jsbFMyInteger__debugPrint is not yet implemented.");
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyInteger.value.get--> */
sii_int
(jsbFMyInteger__get__value)(jsbFMyInteger *self, nivFTask *in_task, sii_word *out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyInteger.value.get--> */
{
    *out_value = self->fValue;
    return SII_E_OK;
}

/* jsbFMyString */

/* <jsb:DO_NOT_EDIT><!--jsbFMyString.initialize._constructor--> */
sii_bool
jsbFMyString__initialize__(jsbFMyString *self, jsbFHostContext*in_hostcontext, jsbFBindString*in_value)
/* </jsb:DO_NOT_EDIT><!--jsbFMyString.initialize._constructor--> */
{
    self->fHostContext = in_hostcontext;
    self->fValue = in_value;
    jsbFBindString_AddRef(self->fValue);
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyString.finalize._constructor--> */
#if 0

        jsbFHostContext *fHostContext;
		jsbFBindString *fValue;

#endif
void
jsbFMyString__finalize__(jsbFMyString *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyString.finalize._constructor--> */
{
    jsbFBindString_DelRef(self->fValue);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyString.enumRef2._embed--> */
sii_int
(jsbFMyString__enumRef2)(jsbFMyString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyString.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyString.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyString__peekHostContext)(jsbFMyString *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyString.peekHostContext._embed--> */
{
    return self->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyString.debugPrint._embed--> */
void
(jsbFMyString__debugPrint)(jsbFMyString *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyString.debugPrint._embed--> */
{
    SII_ASSERT_MSG(sii_false, "jsbFMyString__debugPrint is not yet implemented.");
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyString.value.get--> */
sii_int
(jsbFMyString__get__value)(jsbFMyString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyString.value.get--> */
{
    jsbFBindString_AddRef(self->fValue);
    *out_value = self->fValue;
    return SII_E_OK;
}

/* jsbFMySpecialOperationBase */

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperationBase.initialize._constructor--> */
sii_bool
jsbFMySpecialOperationBase__initialize__(jsbFMySpecialOperationBase *self, jsbFHostContext*in_hostcontext)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperationBase.initialize._constructor--> */
{
    self->fHostContext = in_hostcontext;
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperationBase.finalize._constructor--> */
#if 0

        jsbFHostContext *fHostContext;

#endif
void
jsbFMySpecialOperationBase__finalize__(jsbFMySpecialOperationBase *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperationBase.finalize._constructor--> */
{

}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperationBase.enumRef2._embed--> */
sii_int
(jsbFMySpecialOperationBase__enumRef2)(jsbFMySpecialOperationBase *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperationBase.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperationBase.debugPrint._embed--> */
void
(jsbFMySpecialOperationBase__debugPrint)(jsbFMySpecialOperationBase *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperationBase.debugPrint._embed--> */
{

}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperationBase.method0.method--> */
sii_int
(jsbFMySpecialOperationBase__method__method0)(jsbFMySpecialOperationBase *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperationBase.method0.method--> */
{
    *out_value = nivFTask_NewBindStringCSA(in_task, SII_T("test_method0"));
    if (*out_value == sii_nil) {
        return SII_E_NOMEM;
    }
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperationBase.method1.method--> */
sii_int
(jsbFMySpecialOperationBase__method__method1)(jsbFMySpecialOperationBase *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Method_Method1_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperationBase.method1.method--> */
{
    jsbFBindString *value;

    value = nivFTask_NewBindStringCSA(in_task, SII_T("test_method1"));
    if (value == sii_nil) {
        (*in_return_proc)(in_userdata, SII_E_NOMEM, sii_nil, sii_nil);
    }
    (*in_return_proc)(in_userdata, SII_E_OK, value, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperationBase.attr0.get--> */
sii_int
(jsbFMySpecialOperationBase__get__attr0)(jsbFMySpecialOperationBase *self, nivFTask *in_task, sii_int *out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperationBase.attr0.get--> */
{
    *out_value = -10;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperationBase.attr1.get--> */
sii_int
(jsbFMySpecialOperationBase__get__attr1)(jsbFMySpecialOperationBase *self, nivFTask *in_task, sii_opaque in_userdata, jsbFIMySpecialOperationBase_Get_Attr1_ReturnProc in_return_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperationBase.attr1.get--> */
{
    (*in_return_proc)(in_userdata, SII_E_OK, -20, sii_nil);
    return SII_IDL_POLL_DONE;
}

/* jsbFMyNameGetter */

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetter.initialize._constructor--> */
sii_bool
jsbFMyNameGetter__initialize__(jsbFMyNameGetter *self, jsbFHostContext*in_hostcontext)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetter.initialize._constructor--> */
{
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetter.finalize._constructor--> */
void
jsbFMyNameGetter__finalize__(jsbFMyNameGetter *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetter.finalize._constructor--> */
{

}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetter.enumRef2._embed--> */
sii_int
(jsbFMyNameGetter__enumRef2)(jsbFMyNameGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetter.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetter.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyNameGetter__peekHostContext)(jsbFMyNameGetter *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetter.peekHostContext._embed--> */
{
    return jsbFMyNameGetter_tojsbFMySpecialOperationBase(self)->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetter.specialoperation__nameGetter._embed--> */
sii_int
(jsbFMyNameGetter__specialoperation__nameGetter)(jsbFMyNameGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetter.specialoperation__nameGetter._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_NameGetter(jsbFMyNameGetter_PeekHostContext(self), in_task, in_name, out_value);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetter.specialoperation__hasName._embed--> */
sii_int
(jsbFMyNameGetter__specialoperation__hasName)(jsbFMyNameGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetter.specialoperation__hasName._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_HasName(in_name);
}

/* jsbFMyIndexGetter */

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetter.initialize._constructor--> */
sii_bool
jsbFMyIndexGetter__initialize__(jsbFMyIndexGetter *self, jsbFHostContext*in_hostcontext)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetter.initialize._constructor--> */
{
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetter.finalize._constructor--> */
void
jsbFMyIndexGetter__finalize__(jsbFMyIndexGetter *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetter.finalize._constructor--> */
{

}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetter.enumRef2._embed--> */
sii_int
(jsbFMyIndexGetter__enumRef2)(jsbFMyIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetter.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetter.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyIndexGetter__peekHostContext)(jsbFMyIndexGetter *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetter.peekHostContext._embed--> */
{
    return jsbFMyIndexGetter_tojsbFMySpecialOperationBase(self)->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetter.specialoperation__indexGetter._embed--> */
sii_int
(jsbFMyIndexGetter__specialoperation__indexGetter)(jsbFMyIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetter.specialoperation__indexGetter._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_IndexGetter(jsbFMyIndexGetter_PeekHostContext(self), in_task, in_index, out_value);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetter.specialoperation__hasIndex._embed--> */
sii_int
(jsbFMyIndexGetter__specialoperation__hasIndex)(jsbFMyIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetter.specialoperation__hasIndex._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_HasIndex(in_index);
}

/* jsbFMyNameAndIndexGetter */

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetter.initialize._constructor--> */
sii_bool
jsbFMyNameAndIndexGetter__initialize__(jsbFMyNameAndIndexGetter *self, jsbFHostContext*in_hostcontext)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetter.initialize._constructor--> */
{
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetter.finalize._constructor--> */
void
jsbFMyNameAndIndexGetter__finalize__(jsbFMyNameAndIndexGetter *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetter.finalize._constructor--> */
{

}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetter.enumRef2._embed--> */
sii_int
(jsbFMyNameAndIndexGetter__enumRef2)(jsbFMyNameAndIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetter.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetter.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyNameAndIndexGetter__peekHostContext)(jsbFMyNameAndIndexGetter *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetter.peekHostContext._embed--> */
{
    return jsbFMyNameAndIndexGetter_tojsbFMySpecialOperationBase(self)->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetter.specialoperation__nameGetter._embed--> */
sii_int
(jsbFMyNameAndIndexGetter__specialoperation__nameGetter)(jsbFMyNameAndIndexGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetter.specialoperation__nameGetter._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_NameGetter(jsbFMyNameAndIndexGetter_PeekHostContext(self), in_task, in_name, out_value);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetter.specialoperation__indexGetter._embed--> */
sii_int
(jsbFMyNameAndIndexGetter__specialoperation__indexGetter)(jsbFMyNameAndIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetter.specialoperation__indexGetter._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_IndexGetter(jsbFMyNameAndIndexGetter_PeekHostContext(self), in_task, in_index, out_value);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetter.specialoperation__hasName._embed--> */
sii_int
(jsbFMyNameAndIndexGetter__specialoperation__hasName)(jsbFMyNameAndIndexGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetter.specialoperation__hasName._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_HasName(in_name);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetter.specialoperation__hasIndex._embed--> */
sii_int
(jsbFMyNameAndIndexGetter__specialoperation__hasIndex)(jsbFMyNameAndIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetter.specialoperation__hasIndex._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_HasIndex(in_index);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterString.initialize._constructor--> */
sii_bool
jsbFMyNameGetterString__initialize__(jsbFMyNameGetterString *self, jsbFHostContext*in_hostcontext)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterString.initialize._constructor--> */
{
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterString.finalize._constructor--> */
void
jsbFMyNameGetterString__finalize__(jsbFMyNameGetterString *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterString.finalize._constructor--> */
{
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterString.enumRef2._embed--> */
sii_int
(jsbFMyNameGetterString__enumRef2)(jsbFMyNameGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterString.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterString.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyNameGetterString__peekHostContext)(jsbFMyNameGetterString *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterString.peekHostContext._embed--> */
{
    return jsbFMyNameGetterString_tojsbFMySpecialOperationBase(self)->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterString.specialoperation__nameGetter._embed--> */
sii_int
(jsbFMyNameGetterString__specialoperation__nameGetter)(jsbFMyNameGetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFBindString **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterString.specialoperation__nameGetter._embed--> */
{
    *out_value = in_name;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterString.specialoperation__hasName._embed--> */
sii_int
(jsbFMyNameGetterString__specialoperation__hasName)(jsbFMyNameGetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterString.specialoperation__hasName._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_HasName(in_name);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterString.initialize._constructor--> */
sii_bool
jsbFMyIndexGetterString__initialize__(jsbFMyIndexGetterString *self, jsbFHostContext*in_hostcontext)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterString.initialize._constructor--> */
{
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterString.finalize._constructor--> */
void
jsbFMyIndexGetterString__finalize__(jsbFMyIndexGetterString *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterString.finalize._constructor--> */
{

}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterString.enumRef2._embed--> */
sii_int
(jsbFMyIndexGetterString__enumRef2)(jsbFMyIndexGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterString.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterString.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyIndexGetterString__peekHostContext)(jsbFMyIndexGetterString *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterString.peekHostContext._embed--> */
{
    return jsbFMyIndexGetterString_tojsbFMySpecialOperationBase(self)->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterString.specialoperation__indexGetter._embed--> */
sii_int
(jsbFMyIndexGetterString__specialoperation__indexGetter)(jsbFMyIndexGetterString *self, nivFTask *in_task, sii_word in_index, jsbFBindString **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterString.specialoperation__indexGetter._embed--> */
{
    *out_value = nivFTask_NewBindStringUN(in_task, in_index);
    if (*out_value == sii_nil) {
        return SII_E_NOMEM;
    }
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterString.specialoperation__hasIndex._embed--> */
sii_int
(jsbFMyIndexGetterString__specialoperation__hasIndex)(jsbFMyIndexGetterString *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterString.specialoperation__hasIndex._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_HasIndex(in_index);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterString.initialize._constructor--> */
sii_bool
jsbFMyNameAndIndexGetterString__initialize__(jsbFMyNameAndIndexGetterString *self, jsbFHostContext*in_hostcontext)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterString.initialize._constructor--> */
{
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterString.finalize._constructor--> */
void
jsbFMyNameAndIndexGetterString__finalize__(jsbFMyNameAndIndexGetterString *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterString.finalize._constructor--> */
{

}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterString.enumRef2._embed--> */
sii_int
(jsbFMyNameAndIndexGetterString__enumRef2)(jsbFMyNameAndIndexGetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterString.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterString.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyNameAndIndexGetterString__peekHostContext)(jsbFMyNameAndIndexGetterString *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterString.peekHostContext._embed--> */
{
    return jsbFMyNameAndIndexGetterString_tojsbFMySpecialOperationBase(self)->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterString.specialoperation__nameGetter._embed--> */
sii_int
(jsbFMyNameAndIndexGetterString__specialoperation__nameGetter)(jsbFMyNameAndIndexGetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFBindString **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterString.specialoperation__nameGetter._embed--> */
{
    *out_value = in_name;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterString.specialoperation__indexGetter._embed--> */
sii_int
(jsbFMyNameAndIndexGetterString__specialoperation__indexGetter)(jsbFMyNameAndIndexGetterString *self, nivFTask *in_task, sii_word in_index, jsbFBindString **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterString.specialoperation__indexGetter._embed--> */
{
    *out_value = nivFTask_NewBindStringUN(in_task, in_index);
    if (*out_value == sii_nil) {
        return SII_E_NOMEM;
    }
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterString.specialoperation__hasName._embed--> */
sii_int
(jsbFMyNameAndIndexGetterString__specialoperation__hasName)(jsbFMyNameAndIndexGetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterString.specialoperation__hasName._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_HasName(in_name);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterString.specialoperation__hasIndex._embed--> */
sii_int
(jsbFMyNameAndIndexGetterString__specialoperation__hasIndex)(jsbFMyNameAndIndexGetterString *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterString.specialoperation__hasIndex._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_HasIndex(in_index);
}

/* jsbFMyCallableNameGetter */

/* <jsb:DO_NOT_EDIT><!--jsbFMyCallableNameGetter.initialize._constructor--> */
sii_bool
jsbFMyCallableNameGetter__initialize__(jsbFMyCallableNameGetter *self, jsbFHostContext*in_hostcontext)
/* </jsb:DO_NOT_EDIT><!--jsbFMyCallableNameGetter.initialize._constructor--> */
{
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyCallableNameGetter.finalize._constructor--> */
void
jsbFMyCallableNameGetter__finalize__(jsbFMyCallableNameGetter *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyCallableNameGetter.finalize._constructor--> */
{

}

/* <jsb:DO_NOT_EDIT><!--jsbFMyCallableNameGetter.enumRef2._embed--> */
sii_int
(jsbFMyCallableNameGetter__enumRef2)(jsbFMyCallableNameGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyCallableNameGetter.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyCallableNameGetter.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyCallableNameGetter__peekHostContext)(jsbFMyCallableNameGetter *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyCallableNameGetter.peekHostContext._embed--> */
{
    return jsbFMyCallableNameGetter_tojsbFMySpecialOperationBase(self)->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyCallableNameGetter.specialoperation__nameGetter._embed--> */
sii_int
(jsbFMyCallableNameGetter__specialoperation__nameGetter)(jsbFMyCallableNameGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyCallableNameGetter.specialoperation__nameGetter._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_NameGetter(jsbFMyCallableNameGetter_PeekHostContext(self), in_task, in_name, out_value);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyCallableNameGetter.specialoperation__hasName._embed--> */
sii_int
(jsbFMyCallableNameGetter__specialoperation__hasName)(jsbFMyCallableNameGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyCallableNameGetter.specialoperation__hasName._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_HasName(in_name);
}

/* jsbFMyCallableIndexGetter */

/* <jsb:DO_NOT_EDIT><!--jsbFMyCallableIndexGetter.initialize._constructor--> */
sii_bool
jsbFMyCallableIndexGetter__initialize__(jsbFMyCallableIndexGetter *self, jsbFHostContext*in_hostcontext)
/* </jsb:DO_NOT_EDIT><!--jsbFMyCallableIndexGetter.initialize._constructor--> */
{
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyCallableIndexGetter.finalize._constructor--> */
void
jsbFMyCallableIndexGetter__finalize__(jsbFMyCallableIndexGetter *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyCallableIndexGetter.finalize._constructor--> */
{

}

/* <jsb:DO_NOT_EDIT><!--jsbFMyCallableIndexGetter.enumRef2._embed--> */
sii_int
(jsbFMyCallableIndexGetter__enumRef2)(jsbFMyCallableIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyCallableIndexGetter.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyCallableIndexGetter.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyCallableIndexGetter__peekHostContext)(jsbFMyCallableIndexGetter *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyCallableIndexGetter.peekHostContext._embed--> */
{
    return jsbFMyCallableNameGetter_tojsbFMySpecialOperationBase(self)->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyCallableIndexGetter.specialoperation__indexGetter._embed--> */
sii_int
(jsbFMyCallableIndexGetter__specialoperation__indexGetter)(jsbFMyCallableIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyCallableIndexGetter.specialoperation__indexGetter._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_IndexGetter(jsbFMyCallableIndexGetter_PeekHostContext(self), in_task, in_index, out_value);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyCallableIndexGetter.specialoperation__hasIndex._embed--> */
sii_int
(jsbFMyCallableIndexGetter__specialoperation__hasIndex)(jsbFMyCallableIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyCallableIndexGetter.specialoperation__hasIndex._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_HasIndex(in_index);
}

/* jsbFMyCallableNameAndIndexGetter */

/* <jsb:DO_NOT_EDIT><!--jsbFMyCallableNameAndIndexGetter.initialize._constructor--> */
sii_bool
jsbFMyCallableNameAndIndexGetter__initialize__(jsbFMyCallableNameAndIndexGetter *self, jsbFHostContext*in_hostcontext)
/* </jsb:DO_NOT_EDIT><!--jsbFMyCallableNameAndIndexGetter.initialize._constructor--> */
{
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyCallableNameAndIndexGetter.finalize._constructor--> */
void
jsbFMyCallableNameAndIndexGetter__finalize__(jsbFMyCallableNameAndIndexGetter *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyCallableNameAndIndexGetter.finalize._constructor--> */
{

}

/* <jsb:DO_NOT_EDIT><!--jsbFMyCallableNameAndIndexGetter.enumRef2._embed--> */
sii_int
(jsbFMyCallableNameAndIndexGetter__enumRef2)(jsbFMyCallableNameAndIndexGetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyCallableNameAndIndexGetter.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyCallableNameAndIndexGetter.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyCallableNameAndIndexGetter__peekHostContext)(jsbFMyCallableNameAndIndexGetter *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyCallableNameAndIndexGetter.peekHostContext._embed--> */
{
    return jsbFMyCallableNameAndIndexGetter_tojsbFMySpecialOperationBase(self)->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyCallableNameAndIndexGetter.specialoperation__nameGetter._embed--> */
sii_int
(jsbFMyCallableNameAndIndexGetter__specialoperation__nameGetter)(jsbFMyCallableNameAndIndexGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyCallableNameAndIndexGetter.specialoperation__nameGetter._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_NameGetter(jsbFMyCallableNameAndIndexGetter_PeekHostContext(self), in_task, in_name, out_value);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyCallableNameAndIndexGetter.specialoperation__indexGetter._embed--> */
sii_int
(jsbFMyCallableNameAndIndexGetter__specialoperation__indexGetter)(jsbFMyCallableNameAndIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyCallableNameAndIndexGetter.specialoperation__indexGetter._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_IndexGetter(jsbFMyCallableNameAndIndexGetter_PeekHostContext(self), in_task, in_index, out_value);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyCallableNameAndIndexGetter.specialoperation__hasName._embed--> */
sii_int
(jsbFMyCallableNameAndIndexGetter__specialoperation__hasName)(jsbFMyCallableNameAndIndexGetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyCallableNameAndIndexGetter.specialoperation__hasName._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_HasName(in_name);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyCallableNameAndIndexGetter.specialoperation__hasIndex._embed--> */
sii_int
(jsbFMyCallableNameAndIndexGetter__specialoperation__hasIndex)(jsbFMyCallableNameAndIndexGetter *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyCallableNameAndIndexGetter.specialoperation__hasIndex._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_HasIndex(in_index);
}

/* jsbFMyNameGetterOB */

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterOB.initialize._constructor--> */
sii_bool
jsbFMyNameGetterOB__initialize__(jsbFMyNameGetterOB *self, jsbFHostContext*in_hostcontext)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterOB.initialize._constructor--> */
{
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterOB.finalize._constructor--> */
void
jsbFMyNameGetterOB__finalize__(jsbFMyNameGetterOB *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterOB.finalize._constructor--> */
{

}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterOB.enumRef2._embed--> */
sii_int
(jsbFMyNameGetterOB__enumRef2)(jsbFMyNameGetterOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterOB.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterOB.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyNameGetterOB__peekHostContext)(jsbFMyNameGetterOB *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterOB.peekHostContext._embed--> */
{
    return jsbFMyNameGetterOB_tojsbFMySpecialOperationBase(self)->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterOB.specialoperation__nameGetter._embed--> */
sii_int
(jsbFMyNameGetterOB__specialoperation__nameGetter)(jsbFMyNameGetterOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterOB.specialoperation__nameGetter._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_NameGetter(jsbFMyNameGetterOB_PeekHostContext(self), in_task, in_name, out_value);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterOB.specialoperation__hasName._embed--> */
sii_int
(jsbFMyNameGetterOB__specialoperation__hasName)(jsbFMyNameGetterOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterOB.specialoperation__hasName._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_HasName_OverrideBuiltins(in_name);
}

/* jsbFMyNameAndIndexGetterOB */

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterOB.initialize._constructor--> */
sii_bool
jsbFMyNameAndIndexGetterOB__initialize__(jsbFMyNameAndIndexGetterOB *self, jsbFHostContext*in_hostcontext)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterOB.initialize._constructor--> */
{
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterOB.finalize._constructor--> */
void
jsbFMyNameAndIndexGetterOB__finalize__(jsbFMyNameAndIndexGetterOB *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterOB.finalize._constructor--> */
{

}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterOB.enumRef2._embed--> */
sii_int
(jsbFMyNameAndIndexGetterOB__enumRef2)(jsbFMyNameAndIndexGetterOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterOB.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterOB.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyNameAndIndexGetterOB__peekHostContext)(jsbFMyNameAndIndexGetterOB *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterOB.peekHostContext._embed--> */
{
    return jsbFMyNameAndIndexGetterOB_tojsbFMySpecialOperationBase(self)->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterOB.specialoperation__nameGetter._embed--> */
sii_int
(jsbFMyNameAndIndexGetterOB__specialoperation__nameGetter)(jsbFMyNameAndIndexGetterOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterOB.specialoperation__nameGetter._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_NameGetter(jsbFMyNameAndIndexGetterOB_PeekHostContext(self), in_task, in_name, out_value);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterOB.specialoperation__indexGetter._embed--> */
sii_int
(jsbFMyNameAndIndexGetterOB__specialoperation__indexGetter)(jsbFMyNameAndIndexGetterOB *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterOB.specialoperation__indexGetter._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_IndexGetter(jsbFMyNameAndIndexGetterOB_PeekHostContext(self), in_task, in_index, out_value);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterOB.specialoperation__hasName._embed--> */
sii_int
(jsbFMyNameAndIndexGetterOB__specialoperation__hasName)(jsbFMyNameAndIndexGetterOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterOB.specialoperation__hasName._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_HasName_OverrideBuiltins(in_name);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterOB.specialoperation__hasIndex._embed--> */
sii_int
(jsbFMyNameAndIndexGetterOB__specialoperation__hasIndex)(jsbFMyNameAndIndexGetterOB *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameAndIndexGetterOB.specialoperation__hasIndex._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_HasIndex(in_index);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterStringOB.initialize._constructor--> */
sii_bool
jsbFMyNameGetterStringOB__initialize__(jsbFMyNameGetterStringOB *self, jsbFHostContext*in_hostcontext)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterStringOB.initialize._constructor--> */
{
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterStringOB.finalize._constructor--> */
void
jsbFMyNameGetterStringOB__finalize__(jsbFMyNameGetterStringOB *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterStringOB.finalize._constructor--> */
{

}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterStringOB.enumRef2._embed--> */
sii_int
(jsbFMyNameGetterStringOB__enumRef2)(jsbFMyNameGetterStringOB *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterStringOB.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterStringOB.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyNameGetterStringOB__peekHostContext)(jsbFMyNameGetterStringOB *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterStringOB.peekHostContext._embed--> */
{
    return jsbFMyNameGetterStringOB_tojsbFMySpecialOperationBase(self)->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterStringOB.specialoperation__nameGetter._embed--> */
sii_int
(jsbFMyNameGetterStringOB__specialoperation__nameGetter)(jsbFMyNameGetterStringOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFBindString **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterStringOB.specialoperation__nameGetter._embed--> */
{
    *out_value = in_name;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterStringOB.specialoperation__hasName._embed--> */
sii_int
(jsbFMyNameGetterStringOB__specialoperation__hasName)(jsbFMyNameGetterStringOB *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterStringOB.specialoperation__hasName._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_HasName_OverrideBuiltins(in_name);
}

/* jsbFMyNameGetterSetter */

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetter.initialize._constructor--> */
sii_bool
jsbFMyNameGetterSetter__initialize__(jsbFMyNameGetterSetter *self, jsbFHostContext*in_hostcontext)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetter.initialize._constructor--> */
{
    self->fLastValue = sii_nil;
    self->fLastFound = sii_false;
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetter.finalize._constructor--> */
#if 0

		jsbFBindString *fLastValue;
		sii_bool fLastFound;

#endif
void
jsbFMyNameGetterSetter__finalize__(jsbFMyNameGetterSetter *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetter.finalize._constructor--> */
{
    if (self->fLastValue != sii_nil)
        jsbFBindString_DelRef(self->fLastValue);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetter.enumRef2._embed--> */
sii_int
(jsbFMyNameGetterSetter__enumRef2)(jsbFMyNameGetterSetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetter.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetter.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyNameGetterSetter__peekHostContext)(jsbFMyNameGetterSetter *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetter.peekHostContext._embed--> */
{
    return jsbFMyNameGetterSetter_tojsbFMySpecialOperationBase(self)->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetter.specialoperation__nameGetter._embed--> */
sii_int
(jsbFMyNameGetterSetter__specialoperation__nameGetter)(jsbFMyNameGetterSetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetter.specialoperation__nameGetter._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_NameGetter(jsbFMyNameGetterSetter_PeekHostContext(self), in_task, in_name, out_value);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetter.specialoperation__nameSetter._embed--> */
sii_int
(jsbFMyNameGetterSetter__specialoperation__nameSetter)(jsbFMyNameGetterSetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown *in_value, sii_bool in_found, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetter.specialoperation__nameSetter._embed--> */
{
    jsbFIMyString *obj;
    jsbFBindString *value;
    sii_int ret;

    if (in_value == sii_nil) {
        if (self->fLastValue != sii_nil)
            jsbFBindString_DelRef(self->fLastValue);
        self->fLastValue = sii_nil;
        self->fLastFound = in_found;
        return SII_E_OK;
    }
    obj = jsbFIUnknown_DynamicCast(in_value, SII_JSB_IID(MyString));
    if (obj == sii_nil) {
        return SII_E_OK;
    }
    ret = jsbFIMyString_Get_Value(obj, in_task, &value, out_exception);
    if (ret != SII_E_OK) {
        return ret;
    }
    if (self->fLastValue != sii_nil)
        jsbFBindString_DelRef(self->fLastValue);
    jsbFBindString_AddRef(value);
    self->fLastValue = value;
    self->fLastFound = in_found;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetter.specialoperation__hasName._embed--> */
sii_int
(jsbFMyNameGetterSetter__specialoperation__hasName)(jsbFMyNameGetterSetter *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetter.specialoperation__hasName._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_HasName(in_name);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetter.last_value.get--> */
sii_int
(jsbFMyNameGetterSetter__get__last_value)(jsbFMyNameGetterSetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetter.last_value.get--> */
{
    *out_value = self->fLastValue;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetter.last_found.get--> */
sii_int
(jsbFMyNameGetterSetter__get__last_found)(jsbFMyNameGetterSetter *self, nivFTask *in_task, sii_bool *out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetter.last_found.get--> */
{
    *out_value = self->fLastFound;
    return SII_E_OK;
}

/* jsbFMyIndexGetterSetter */

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetter.initialize._constructor--> */
sii_bool
jsbFMyIndexGetterSetter__initialize__(jsbFMyIndexGetterSetter *self, jsbFHostContext*in_hostcontext)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetter.initialize._constructor--> */
{
    self->fLastValue = sii_nil;
    self->fLastFound = sii_false;
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetter.finalize._constructor--> */
#if 0

		jsbFBindString *fLastValue;
		sii_bool fLastFound;

#endif
void
jsbFMyIndexGetterSetter__finalize__(jsbFMyIndexGetterSetter *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetter.finalize._constructor--> */
{
    if (self->fLastValue != sii_nil)
        jsbFBindString_DelRef(self->fLastValue);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetter.enumRef2._embed--> */
sii_int
(jsbFMyIndexGetterSetter__enumRef2)(jsbFMyIndexGetterSetter *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetter.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetter.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyIndexGetterSetter__peekHostContext)(jsbFMyIndexGetterSetter *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetter.peekHostContext._embed--> */
{
    return jsbFMyIndexGetterSetter_tojsbFMySpecialOperationBase(self)->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetter.specialoperation__indexGetter._embed--> */
sii_int
(jsbFMyIndexGetterSetter__specialoperation__indexGetter)(jsbFMyIndexGetterSetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetter.specialoperation__indexGetter._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_IndexGetter(jsbFMyIndexGetterSetter_PeekHostContext(self), in_task, in_index, out_value);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetter.specialoperation__indexSetter._embed--> */
sii_int
(jsbFMyIndexGetterSetter__specialoperation__indexSetter)(jsbFMyIndexGetterSetter *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown *in_value, sii_bool in_found, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetter.specialoperation__indexSetter._embed--> */
{
    jsbFIMyString *obj;
    jsbFBindString *value;
    sii_int ret;

    if (in_value == sii_nil) {
        if (self->fLastValue != sii_nil)
            jsbFBindString_DelRef(self->fLastValue);
        self->fLastValue = sii_nil;
        self->fLastFound = in_found;
        return SII_E_OK;
    }
    obj = jsbFIUnknown_DynamicCast(in_value, SII_JSB_IID(MyString));
    if (obj == sii_nil) {
        return SII_E_OK;
    }
    ret = jsbFIMyString_Get_Value(obj, in_task, &value, out_exception);
    if (ret != SII_E_OK) {
        return ret;
    }
    if (self->fLastValue != sii_nil)
        jsbFBindString_DelRef(self->fLastValue);
    jsbFBindString_AddRef(value);
    self->fLastValue = value;
    self->fLastFound = in_found;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetter.specialoperation__hasIndex._embed--> */
sii_int
(jsbFMyIndexGetterSetter__specialoperation__hasIndex)(jsbFMyIndexGetterSetter *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetter.specialoperation__hasIndex._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_HasIndex(in_index);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetter.last_value.get--> */
sii_int
(jsbFMyIndexGetterSetter__get__last_value)(jsbFMyIndexGetterSetter *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetter.last_value.get--> */
{
    *out_value = self->fLastValue;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetter.last_found.get--> */
sii_int
(jsbFMyIndexGetterSetter__get__last_found)(jsbFMyIndexGetterSetter *self, nivFTask *in_task, sii_bool *out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetter.last_found.get--> */
{
    *out_value = self->fLastFound;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetterString.initialize._constructor--> */
sii_bool
jsbFMyNameGetterSetterString__initialize__(jsbFMyNameGetterSetterString *self, jsbFHostContext*in_hostcontext)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetterString.initialize._constructor--> */
{
    self->fLastValue = sii_nil;
    self->fLastFound = sii_false;
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetterString.finalize._constructor--> */
#if 0

		jsbFBindString *fLastValue;
		sii_bool fLastFound;

#endif
void
jsbFMyNameGetterSetterString__finalize__(jsbFMyNameGetterSetterString *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetterString.finalize._constructor--> */
{
    if (self->fLastValue != sii_nil)
        jsbFBindString_DelRef(self->fLastValue);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetterString.enumRef2._embed--> */
sii_int
(jsbFMyNameGetterSetterString__enumRef2)(jsbFMyNameGetterSetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetterString.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetterString.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyNameGetterSetterString__peekHostContext)(jsbFMyNameGetterSetterString *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetterString.peekHostContext._embed--> */
{
    return jsbFMyNameGetterSetterString_tojsbFMySpecialOperationBase(self)->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetterString.specialoperation__nameGetter._embed--> */
sii_int
(jsbFMyNameGetterSetterString__specialoperation__nameGetter)(jsbFMyNameGetterSetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFIUnknown **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetterString.specialoperation__nameGetter._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_NameGetter(jsbFMyNameGetterSetterString_PeekHostContext(self), in_task, in_name, out_value);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetterString.specialoperation__nameSetter._embed--> */
sii_int
(jsbFMyNameGetterSetterString__specialoperation__nameSetter)(jsbFMyNameGetterSetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFBindString *in_value, sii_bool in_found, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetterString.specialoperation__nameSetter._embed--> */
{
    if (self->fLastValue != sii_nil)
        jsbFBindString_DelRef(self->fLastValue);
    jsbFBindString_AddRef(in_value);
    self->fLastValue = in_value;
    self->fLastFound = in_found;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetterString.specialoperation__hasName._embed--> */
sii_int
(jsbFMyNameGetterSetterString__specialoperation__hasName)(jsbFMyNameGetterSetterString *self, nivFTask *in_task, jsbFBindString *in_name, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetterString.specialoperation__hasName._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_HasName(in_name);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetterString.last_value.get--> */
sii_int
(jsbFMyNameGetterSetterString__get__last_value)(jsbFMyNameGetterSetterString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetterString.last_value.get--> */
{
    jsbFBindString_AddRef(self->fLastValue);
    *out_value = self->fLastValue;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetterString.last_found.get--> */
sii_int
(jsbFMyNameGetterSetterString__get__last_found)(jsbFMyNameGetterSetterString *self, nivFTask *in_task, sii_bool *out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNameGetterSetterString.last_found.get--> */
{
    *out_value = self->fLastFound;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetterString.initialize._constructor--> */
sii_bool
jsbFMyIndexGetterSetterString__initialize__(jsbFMyIndexGetterSetterString *self, jsbFHostContext*in_hostcontext)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetterString.initialize._constructor--> */
{
    self->fLastValue = sii_nil;
    self->fLastFound = sii_false;
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetterString.finalize._constructor--> */
#if 0

		jsbFBindString *fLastValue;
		sii_bool fLastFound;

#endif
void
jsbFMyIndexGetterSetterString__finalize__(jsbFMyIndexGetterSetterString *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetterString.finalize._constructor--> */
{
    if (self->fLastValue != sii_nil)
        jsbFBindString_DelRef(self->fLastValue);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetterString.enumRef2._embed--> */
sii_int
(jsbFMyIndexGetterSetterString__enumRef2)(jsbFMyIndexGetterSetterString *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetterString.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetterString.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyIndexGetterSetterString__peekHostContext)(jsbFMyIndexGetterSetterString *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetterString.peekHostContext._embed--> */
{
    return jsbFMyIndexGetterSetterString_tojsbFMySpecialOperationBase(self)->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetterString.specialoperation__indexGetter._embed--> */
sii_int
(jsbFMyIndexGetterSetterString__specialoperation__indexGetter)(jsbFMyIndexGetterSetterString *self, nivFTask *in_task, sii_word in_index, jsbFIUnknown **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetterString.specialoperation__indexGetter._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_IndexGetter(jsbFMyIndexGetterSetterString_PeekHostContext(self), in_task, in_index, out_value);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetterString.specialoperation__indexSetter._embed--> */
sii_int
(jsbFMyIndexGetterSetterString__specialoperation__indexSetter)(jsbFMyIndexGetterSetterString *self, nivFTask *in_task, sii_word in_index, jsbFBindString *in_value, sii_bool in_found, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetterString.specialoperation__indexSetter._embed--> */
{
    if (self->fLastValue != sii_nil)
        jsbFBindString_DelRef(self->fLastValue);
    jsbFBindString_AddRef(in_value);
    self->fLastValue = in_value;
    self->fLastFound = in_found;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetterString.specialoperation__hasIndex._embed--> */
sii_int
(jsbFMyIndexGetterSetterString__specialoperation__hasIndex)(jsbFMyIndexGetterSetterString *self, nivFTask *in_task, sii_word in_index, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetterString.specialoperation__hasIndex._embed--> */
{
    return jsbFMockDOM_Common_SpecialCase_HasIndex(in_index);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetterString.last_value.get--> */
sii_int
(jsbFMyIndexGetterSetterString__get__last_value)(jsbFMyIndexGetterSetterString *self, nivFTask *in_task, jsbFBindString **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetterString.last_value.get--> */
{
    jsbFBindString_AddRef(self->fLastValue);
    *out_value = self->fLastValue;
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetterString.last_found.get--> */
sii_int
(jsbFMyIndexGetterSetterString__get__last_found)(jsbFMyIndexGetterSetterString *self, nivFTask *in_task, sii_bool *out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMyIndexGetterSetterString.last_found.get--> */
{
    *out_value = self->fLastFound;
    return SII_E_OK;
}

/* jsbFMySpecialOperations */

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.initialize._constructor--> */
sii_bool
jsbFMySpecialOperations__initialize__(jsbFMySpecialOperations *self, jsbFHostContext*in_hostcontext)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.initialize._constructor--> */
{
    self->fHostContext = in_hostcontext;
    self->fNameGetter = sii_nil;
    self->fIndexGetter = sii_nil;
    self->fNameAndIndexGetter = sii_nil;
    self->fNameGetterString = sii_nil;
    self->fIndexGetterString = sii_nil;
    self->fNameAndIndexGetterString = sii_nil;
    self->fCallableNameGetter = sii_nil;
    self->fCallableIndexGetter = sii_nil;
    self->fCallableNameAndIndexGetter = sii_nil;
    self->fNameGetterOB = sii_nil;
    self->fNameAndIndexGetterOB = sii_nil;
    self->fNameGetterStringOB = sii_nil;
    self->fNameGetterSetter = sii_nil;
    self->fIndexGetterSetter = sii_nil;
    self->fNameGetterSetterString = sii_nil;
    self->fIndexGetterSetterString = sii_nil;
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.finalize._constructor--> */
#if 0

        jsbFHostContext *fHostContext;
        /* Special Operations */
        jsbFMySpecialOperationBase *fNameGetter;/* jsbFCollectable */
        jsbFMySpecialOperationBase *fIndexGetter;/* jsbFCollectable */
        jsbFMySpecialOperationBase *fNameAndIndexGetter;/* jsbFCollectable */
        jsbFMySpecialOperationBase *fNameGetterString;/* jsbFCollectable */
        jsbFMySpecialOperationBase *fIndexGetterString;/* jsbFCollectable */
        jsbFMySpecialOperationBase *fNameAndIndexGetterString;/* jsbFCollectable */
        jsbFMySpecialOperationBase *fCallableNameGetter;/* jsbFCollectable */
        jsbFMySpecialOperationBase *fCallableIndexGetter;/* jsbFCollectable */
        jsbFMySpecialOperationBase *fCallableNameAndIndexGetter;/* jsbFCollectable */
        jsbFMySpecialOperationBase *fNameGetterOB;/* jsbFCollectable */
        jsbFMySpecialOperationBase *fNameAndIndexGetterOB;/* jsbFCollectable */
        jsbFMySpecialOperationBase *fNameGetterStringOB;/* jsbFCollectable */
        jsbFMySpecialOperationBase *fNameGetterSetter;/* jsbFCollectable */
        jsbFMySpecialOperationBase *fIndexGetterSetter;/* jsbFCollectable */
        jsbFMySpecialOperationBase *fNameGetterSetterString;/* jsbFCollectable */
        jsbFMySpecialOperationBase *fIndexGetterSetterString;/* jsbFCollectable */

#endif
void
jsbFMySpecialOperations__finalize__(jsbFMySpecialOperations *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.finalize._constructor--> */
{

}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.enumRef2._embed--> */
sii_int
(jsbFMySpecialOperations__enumRef2)(jsbFMySpecialOperations *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.enumRef2._embed--> */
{
    SII_ASSERT(in_len >= 16);

    in_buf[0] = self->fNameGetter;
    in_buf[1] = self->fIndexGetter;
    in_buf[2] = self->fNameAndIndexGetter;
    in_buf[3] = self->fNameGetterString;
    in_buf[4] = self->fIndexGetterString;
    in_buf[5] = self->fNameAndIndexGetterString;
    in_buf[6] = self->fCallableNameGetter;
    in_buf[7] = self->fCallableIndexGetter;
    in_buf[8] = self->fCallableNameAndIndexGetter;
    in_buf[9] = self->fNameGetterOB;
    in_buf[10] = self->fNameAndIndexGetterOB;
    in_buf[11] = self->fNameGetterStringOB;
    in_buf[12] = self->fNameGetterSetter;
    in_buf[13] = self->fIndexGetterSetter;
    in_buf[14] = self->fNameGetterSetterString;
    in_buf[15] = self->fIndexGetterSetterString;
    return 16;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMySpecialOperations__peekHostContext)(jsbFMySpecialOperations *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.peekHostContext._embed--> */
{
    return self->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.debugPrint._embed--> */
void
(jsbFMySpecialOperations__debugPrint)(jsbFMySpecialOperations *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.debugPrint._embed--> */
{
    SII_ASSERT_MSG(sii_false, "jsbFMySpecialOperations__debugPrint is not yet implemented.");
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.name_getter.get--> */
sii_int
(jsbFMySpecialOperations__get__name_getter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.name_getter.get--> */
{
    jsbFBindContext *bindcontext;

    if (self->fNameGetter == sii_nil) {
        bindcontext = jsbFMySpecialOperations_PeekBindContext(self);
        self->fNameGetter = jsbFMyNameGetter_New(bindcontext, self->fHostContext);
        if (self->fNameGetter == sii_nil) {
            return SII_E_NOMEM;
        }
    }
    jsbFMySpecialOperationBase_AddRef(self->fNameGetter);
    *out_value = jsbFMySpecialOperationBase_tojsbFIMySpecialOperationBase(self->fNameGetter);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.index_getter.get--> */
sii_int
(jsbFMySpecialOperations__get__index_getter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.index_getter.get--> */
{
    jsbFBindContext *bindcontext;

    if (self->fIndexGetter == sii_nil) {
        bindcontext = jsbFMySpecialOperations_PeekBindContext(self);
        self->fIndexGetter = jsbFMyIndexGetter_New(bindcontext, self->fHostContext);
        if (self->fIndexGetter == sii_nil) {
            return SII_E_NOMEM;
        }
    }
    jsbFMySpecialOperationBase_AddRef(self->fIndexGetter);
    *out_value = jsbFMySpecialOperationBase_tojsbFIMySpecialOperationBase(self->fIndexGetter);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.name_and_index_getter.get--> */
sii_int
(jsbFMySpecialOperations__get__name_and_index_getter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.name_and_index_getter.get--> */
{
    jsbFBindContext *bindcontext;

    if (self->fNameAndIndexGetter == sii_nil) {
        bindcontext = jsbFMySpecialOperations_PeekBindContext(self);
        self->fNameAndIndexGetter = jsbFMyNameAndIndexGetter_New(bindcontext, self->fHostContext);
        if (self->fNameAndIndexGetter == sii_nil) {
            return SII_E_NOMEM;
        }
    }
    jsbFMySpecialOperationBase_AddRef(self->fNameAndIndexGetter);
    *out_value = jsbFMySpecialOperationBase_tojsbFIMySpecialOperationBase(self->fNameAndIndexGetter);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.name_getter_string.get--> */
sii_int
(jsbFMySpecialOperations__get__name_getter_string)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.name_getter_string.get--> */
{
    jsbFBindContext *bindcontext;

    if (self->fNameGetterString == sii_nil) {
        bindcontext = jsbFMySpecialOperations_PeekBindContext(self);
        self->fNameGetterString = jsbFMyNameGetterString_New(bindcontext, self->fHostContext);
        if (self->fNameGetterString == sii_nil) {
            return SII_E_NOMEM;
        }
    }
    jsbFMySpecialOperationBase_AddRef(self->fNameGetterString);
    *out_value = jsbFMySpecialOperationBase_tojsbFIMySpecialOperationBase(self->fNameGetterString);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.index_getter_string.get--> */
sii_int
(jsbFMySpecialOperations__get__index_getter_string)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.index_getter_string.get--> */
{
    jsbFBindContext *bindcontext;

    if (self->fIndexGetterString == sii_nil) {
        bindcontext = jsbFMySpecialOperations_PeekBindContext(self);
        self->fIndexGetterString = jsbFMyIndexGetterString_New(bindcontext, self->fHostContext);
        if (self->fIndexGetterString == sii_nil) {
            return SII_E_NOMEM;
        }
    }
    jsbFMySpecialOperationBase_AddRef(self->fIndexGetterString);
    *out_value = jsbFMySpecialOperationBase_tojsbFIMySpecialOperationBase(self->fIndexGetterString);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.name_and_index_getter_string.get--> */
sii_int
(jsbFMySpecialOperations__get__name_and_index_getter_string)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.name_and_index_getter_string.get--> */
{
    jsbFBindContext *bindcontext;

    if (self->fNameAndIndexGetterString == sii_nil) {
        bindcontext = jsbFMySpecialOperations_PeekBindContext(self);
        self->fNameAndIndexGetterString = jsbFMyNameAndIndexGetterString_New(bindcontext, self->fHostContext);
        if (self->fNameAndIndexGetterString == sii_nil) {
            return SII_E_NOMEM;
        }
    }
    jsbFMySpecialOperationBase_AddRef(self->fNameAndIndexGetterString);
    *out_value = jsbFMySpecialOperationBase_tojsbFIMySpecialOperationBase(self->fNameAndIndexGetterString);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.callable_name_getter.get--> */
sii_int
(jsbFMySpecialOperations__get__callable_name_getter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.callable_name_getter.get--> */
{
    jsbFBindContext *bindcontext;

    if (self->fCallableNameGetter == sii_nil) {
        bindcontext = jsbFMySpecialOperations_PeekBindContext(self);
        self->fCallableNameGetter = jsbFMyCallableNameGetter_New(bindcontext, self->fHostContext);
        if (self->fCallableNameGetter == sii_nil) {
            return SII_E_NOMEM;
        }
    }
    jsbFMySpecialOperationBase_AddRef(self->fCallableNameGetter);
    *out_value = jsbFMySpecialOperationBase_tojsbFIMySpecialOperationBase(self->fCallableNameGetter);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.callable_index_getter.get--> */
sii_int
(jsbFMySpecialOperations__get__callable_index_getter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.callable_index_getter.get--> */
{
    jsbFBindContext *bindcontext;

    if (self->fCallableIndexGetter == sii_nil) {
        bindcontext = jsbFMySpecialOperations_PeekBindContext(self);
        self->fCallableIndexGetter = jsbFMyCallableIndexGetter_New(bindcontext, self->fHostContext);
        if (self->fCallableIndexGetter == sii_nil) {
            return SII_E_NOMEM;
        }
    }
    jsbFMySpecialOperationBase_AddRef(self->fCallableIndexGetter);
    *out_value = jsbFMySpecialOperationBase_tojsbFIMySpecialOperationBase(self->fCallableIndexGetter);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.callable_name_and_index_getter.get--> */
sii_int
(jsbFMySpecialOperations__get__callable_name_and_index_getter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.callable_name_and_index_getter.get--> */
{
    jsbFBindContext *bindcontext;

    if (self->fCallableNameAndIndexGetter == sii_nil) {
        bindcontext = jsbFMySpecialOperations_PeekBindContext(self);
        self->fCallableNameAndIndexGetter = jsbFMyCallableNameAndIndexGetter_New(bindcontext, self->fHostContext);
        if (self->fCallableNameAndIndexGetter == sii_nil) {
            return SII_E_NOMEM;
        }
    }
    jsbFMySpecialOperationBase_AddRef(self->fCallableNameAndIndexGetter);
    *out_value = jsbFMySpecialOperationBase_tojsbFIMySpecialOperationBase(self->fCallableNameAndIndexGetter);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.name_getter_ob.get--> */
sii_int
(jsbFMySpecialOperations__get__name_getter_ob)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.name_getter_ob.get--> */
{
    jsbFBindContext *bindcontext;

    if (self->fNameGetterOB == sii_nil) {
        bindcontext = jsbFMySpecialOperations_PeekBindContext(self);
        self->fNameGetterOB = jsbFMyNameGetterOB_New(bindcontext, self->fHostContext);
        if (self->fNameGetterOB == sii_nil) {
            return SII_E_NOMEM;
        }
    }
    jsbFMySpecialOperationBase_AddRef(self->fNameGetterOB);
    *out_value = jsbFMySpecialOperationBase_tojsbFIMySpecialOperationBase(self->fNameGetterOB);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.name_and_index_getter_ob.get--> */
sii_int
(jsbFMySpecialOperations__get__name_and_index_getter_ob)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.name_and_index_getter_ob.get--> */
{
    jsbFBindContext *bindcontext;

    if (self->fNameAndIndexGetterOB == sii_nil) {
        bindcontext = jsbFMySpecialOperations_PeekBindContext(self);
        self->fNameAndIndexGetterOB = jsbFMyNameAndIndexGetterOB_New(bindcontext, self->fHostContext);
        if (self->fNameAndIndexGetterOB == sii_nil) {
            return SII_E_NOMEM;
        }
    }
    jsbFMySpecialOperationBase_AddRef(self->fNameAndIndexGetterOB);
    *out_value = jsbFMySpecialOperationBase_tojsbFIMySpecialOperationBase(self->fNameAndIndexGetterOB);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.name_getter_string_ob.get--> */
sii_int
(jsbFMySpecialOperations__get__name_getter_string_ob)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.name_getter_string_ob.get--> */
{
    jsbFBindContext *bindcontext;

    if (self->fNameGetterStringOB == sii_nil) {
        bindcontext = jsbFMySpecialOperations_PeekBindContext(self);
        self->fNameGetterStringOB = jsbFMyNameGetterStringOB_New(bindcontext, self->fHostContext);
        if (self->fNameGetterStringOB == sii_nil) {
            return SII_E_NOMEM;
        }
    }
    jsbFMySpecialOperationBase_AddRef(self->fNameGetterStringOB);
    *out_value = jsbFMySpecialOperationBase_tojsbFIMySpecialOperationBase(self->fNameGetterStringOB);
    return  SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.name_getter_setter.get--> */
sii_int
(jsbFMySpecialOperations__get__name_getter_setter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.name_getter_setter.get--> */
{
    jsbFBindContext *bindcontext;

    if (self->fNameGetterSetter == sii_nil) {
        bindcontext = jsbFMySpecialOperations_PeekBindContext(self);
        self->fNameGetterSetter = jsbFMyNameGetterSetter_New(bindcontext, self->fHostContext);
        if (self->fNameGetterSetter == sii_nil) {
            return SII_E_NOMEM;
        }
    }
    jsbFMySpecialOperationBase_AddRef(self->fNameGetterSetter);
    *out_value = jsbFMySpecialOperationBase_tojsbFIMySpecialOperationBase(self->fNameGetterSetter);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.index_getter_setter.get--> */
sii_int
(jsbFMySpecialOperations__get__index_getter_setter)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.index_getter_setter.get--> */
{
    jsbFBindContext *bindcontext;

    if (self->fIndexGetterSetter == sii_nil) {
        bindcontext = jsbFMySpecialOperations_PeekBindContext(self);
        self->fIndexGetterSetter = jsbFMyIndexGetterSetter_New(bindcontext, self->fHostContext);
        if (self->fIndexGetterSetter == sii_nil) {
            return SII_E_NOMEM;
        }
    }
    jsbFMySpecialOperationBase_AddRef(self->fIndexGetterSetter);
    *out_value = jsbFMySpecialOperationBase_tojsbFIMySpecialOperationBase(self->fIndexGetterSetter);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.name_getter_setter_string.get--> */
sii_int
(jsbFMySpecialOperations__get__name_getter_setter_string)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.name_getter_setter_string.get--> */
{
    jsbFBindContext *bindcontext;

    if (self->fNameGetterSetterString == sii_nil) {
        bindcontext = jsbFMySpecialOperations_PeekBindContext(self);
        self->fNameGetterSetterString = jsbFMyNameGetterSetterString_New(bindcontext, self->fHostContext);
        if (self->fNameGetterSetterString == sii_nil) {
            return SII_E_NOMEM;
        }
    }
    jsbFMySpecialOperationBase_AddRef(self->fNameGetterSetterString);
    *out_value = jsbFMySpecialOperationBase_tojsbFIMySpecialOperationBase(self->fNameGetterSetterString);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.index_getter_setter_string.get--> */
sii_int
(jsbFMySpecialOperations__get__index_getter_setter_string)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFIMySpecialOperationBase **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.index_getter_setter_string.get--> */
{
    jsbFBindContext *bindcontext;

    if (self->fIndexGetterSetterString == sii_nil) {
        bindcontext = jsbFMySpecialOperations_PeekBindContext(self);
        self->fIndexGetterSetterString = jsbFMyIndexGetterSetterString_New(bindcontext, self->fHostContext);
        if (self->fIndexGetterSetterString == sii_nil) {
            return SII_E_NOMEM;
        }
    }
    jsbFMySpecialOperationBase_AddRef(self->fIndexGetterSetterString);
    *out_value = jsbFMySpecialOperationBase_tojsbFIMySpecialOperationBase(self->fIndexGetterSetterString);
    return SII_E_OK;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.newMyString.method--> */
sii_int
(jsbFMySpecialOperations__method__newMyString)(jsbFMySpecialOperations *self, nivFTask *in_task, jsbFBindString *in_value, jsbFIMyString **out_value, jsbFException **out_exception)
/* </jsb:DO_NOT_EDIT><!--jsbFMySpecialOperations.newMyString.method--> */
{
    jsbFBindContext *bindcontext;
    jsbFMyString *value;

    bindcontext = jsbFMySpecialOperations_PeekBindContext(self);
    value = jsbFMyString_New(bindcontext, self->fHostContext, in_value);
    if (value == sii_nil) {
        return SII_E_NOMEM;
    }
    *out_value = jsbFMyString_tojsbFIMyString(value);
    return SII_E_OK;
}
