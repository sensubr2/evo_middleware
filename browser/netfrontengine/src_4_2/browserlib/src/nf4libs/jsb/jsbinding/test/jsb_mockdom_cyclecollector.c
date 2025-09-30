/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include "idl_mockdom_cyclecollector.h"
#include <sii/unittest.h>
#include <sii/string.h>
#include <jsb/jsbinding.h>

/* jsbFMyNode */

/* <jsb:DO_NOT_EDIT><!--jsbFMyNode.initialize._constructor--> */
sii_bool
jsbFMyNode__initialize__(jsbFMyNode *self, jsbFHostContext*in_hostcontext, sii_int*inout_nest_level)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNode.initialize._constructor--> */
{
    jsbFMyNode *other;

    SII_DP(("jsbFMyNode__initialize__(%p)", self));
    self->fHostContext = in_hostcontext;
    if ((inout_nest_level == sii_nil) || (*inout_nest_level <= 0))
        return sii_true;
    (*inout_nest_level)--;

    other = jsbFMyNode_New(in_hostcontext->fBindContext, in_hostcontext, inout_nest_level);
    if (other == sii_nil)
        return sii_false;
    self->fNext = other;
    other->fPrev = self;
    jsbFMyNode_AddRef(self);
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNode.finalize._constructor--> */
#if 0

        jsbFHostContext *fHostContext;
        jsbFMyNode *fNext;/* jsbFCollectable */
        jsbFMyNode *fPrev;/* jsbFCollectable */

#endif
void
jsbFMyNode__finalize__(jsbFMyNode *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNode.finalize._constructor--> */
{
    SII_DP(("jsbFMyNode__finalize__(%p)", self));
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNode.enumRef2._embed--> */
sii_int
(jsbFMyNode__enumRef2)(jsbFMyNode *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNode.enumRef2._embed--> */
{
    SII_ASSERT(in_len >= 2);
    in_buf[0] = self->fNext;
    in_buf[1] = self->fPrev;
    return 2;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNode.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyNode__peekHostContext)(jsbFMyNode *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNode.peekHostContext._embed--> */
{
    return self->fHostContext;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNode.debugPrint._embed--> */
void
(jsbFMyNode__debugPrint)(jsbFMyNode *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNode.debugPrint._embed--> */
{
    SII_DP(("jsbFMyNode(%p): %p %p", self, self->fNext, self->fPrev));
}

/* jsbFMyFailNode */

/* <jsb:DO_NOT_EDIT><!--jsbFMyFailNode.initialize._constructor--> */
sii_bool
jsbFMyFailNode__initialize__(jsbFMyFailNode *self, jsbFHostContext*in_hostcontext, sii_int*inout_nest_level)
/* </jsb:DO_NOT_EDIT><!--jsbFMyFailNode.initialize._constructor--> */
{
    SII_DP(("jsbFMyFailNode__initialize__(%p)", self));
    /* always fails */
    return sii_false;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyFailNode.finalize._constructor--> */
void
jsbFMyFailNode__finalize__(jsbFMyFailNode *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyFailNode.finalize._constructor--> */
{
    SII_DP(("jsbFMyFailNode__finalize__(%p)", self));
    SII_UT_ASSERT(sii_false);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyFailNode.enumRef2._embed--> */
sii_int
(jsbFMyFailNode__enumRef2)(jsbFMyFailNode *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyFailNode.enumRef2._embed--> */
{
    SII_UT_ASSERT(sii_false);
    return 0;
}

/* jsbFMyNodeA1 */

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeA1.initialize._constructor--> */
sii_bool
jsbFMyNodeA1__initialize__(jsbFMyNodeA1 *self, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeA1.initialize._constructor--> */
{
    if (!(in_init_proc)(in_userdata))
        return sii_false;
    self->fString = FString_NewCSA(SII_T(""));
    if (self->fString == sii_nil)
        return sii_false;
    self->fUserData = in_userdata;
    self->fFinalizeProc = in_final_proc;
    SII_DP(("jsbFMyNodeA1__initialize__(%p)", self));
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeA1.finalize._constructor--> */
#if 0

        FString *fString;
        sii_opaque fUserData;
        sii_jsbtest_notify_finaize_proc fFinalizeProc;

#endif
void
jsbFMyNodeA1__finalize__(jsbFMyNodeA1 *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeA1.finalize._constructor--> */
{
    SII_DP(("jsbFMyNodeA1__finalize__(%p)", self));
    (*self->fFinalizeProc)(self->fUserData);
    FString_Delete(self->fString);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeA1.enumRef2._embed--> */
sii_int
(jsbFMyNodeA1__enumRef2)(jsbFMyNodeA1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeA1.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeA1.debugPrint._embed--> */
void
(jsbFMyNodeA1__debugPrint)(jsbFMyNodeA1 *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeA1.debugPrint._embed--> */
{
}

/* jsbFMyNodeA2 */

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeA2.initialize._constructor--> */
sii_bool
jsbFMyNodeA2__initialize__(jsbFMyNodeA2 *self, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeA2.initialize._constructor--> */
{
    if (!(in_init_proc)(in_userdata))
        return sii_false;
    self->fString = FString_NewCSA(SII_T(""));
    if (self->fString == sii_nil)
        return sii_false;
    self->fUserData = in_userdata;
    self->fFinalizeProc = in_final_proc;
    SII_DP(("jsbFMyNodeA2__initialize__(%p)", self));
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeA2.finalize._constructor--> */
#if 0

        FString *fString;
        sii_opaque fUserData;
        sii_jsbtest_notify_finaize_proc fFinalizeProc;

#endif
void
jsbFMyNodeA2__finalize__(jsbFMyNodeA2 *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeA2.finalize._constructor--> */
{
    SII_DP(("jsbFMyNodeA2__finalize__(%p)", self));
    (*self->fFinalizeProc)(self->fUserData);
    FString_Delete(self->fString);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeA2.enumRef2._embed--> */
sii_int
(jsbFMyNodeA2__enumRef2)(jsbFMyNodeA2 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeA2.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeA2.debugPrint._embed--> */
void
(jsbFMyNodeA2__debugPrint)(jsbFMyNodeA2 *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeA2.debugPrint._embed--> */
{
}

/* jsbFMyNodeA3 */

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeA3.initialize._constructor--> */
sii_bool
jsbFMyNodeA3__initialize__(jsbFMyNodeA3 *self, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeA3.initialize._constructor--> */
{
    if (!(in_init_proc)(in_userdata))
        return sii_false;
    self->fString = FString_NewCSA(SII_T(""));
    if (self->fString == sii_nil)
        return sii_false;
    self->fUserData = in_userdata;
    self->fFinalizeProc = in_final_proc;
    SII_DP(("jsbFMyNodeA3__initialize__(%p)", self));
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeA3.finalize._constructor--> */
#if 0

        FString *fString;
        sii_opaque fUserData;
        sii_jsbtest_notify_finaize_proc fFinalizeProc;

#endif
void
jsbFMyNodeA3__finalize__(jsbFMyNodeA3 *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeA3.finalize._constructor--> */
{
    SII_DP(("jsbFMyNodeA3__finalize__(%p)", self));
    (*self->fFinalizeProc)(self->fUserData);
    FString_Delete(self->fString);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeA3.enumRef2._embed--> */
sii_int
(jsbFMyNodeA3__enumRef2)(jsbFMyNodeA3 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeA3.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeA3.debugPrint._embed--> */
void
(jsbFMyNodeA3__debugPrint)(jsbFMyNodeA3 *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeA3.debugPrint._embed--> */
{
}

/* jsbFMyNodeA4 */

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeA4.initialize._constructor--> */
sii_bool
jsbFMyNodeA4__initialize__(jsbFMyNodeA4 *self, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeA4.initialize._constructor--> */
{
    if (!(in_init_proc)(in_userdata))
        return sii_false;
     self->fString = FString_NewCSA(SII_T(""));
    if (self->fString == sii_nil)
        return sii_false;
    self->fUserData = in_userdata;
    self->fFinalizeProc = in_final_proc;
    SII_DP(("jsbFMyNodeA4__initialize__(%p)", self));
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeA4.finalize._constructor--> */
#if 0

        FString *fString;
        sii_opaque fUserData;
        sii_jsbtest_notify_finaize_proc fFinalizeProc;

#endif
void
jsbFMyNodeA4__finalize__(jsbFMyNodeA4 *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeA4.finalize._constructor--> */
{
    SII_DP(("jsbFMyNodeA4__finalize__(%p)", self));
    (*self->fFinalizeProc)(self->fUserData);
    FString_Delete(self->fString);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeA4.enumRef2._embed--> */
sii_int
(jsbFMyNodeA4__enumRef2)(jsbFMyNodeA4 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeA4.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeA4.debugPrint._embed--> */
void
(jsbFMyNodeA4__debugPrint)(jsbFMyNodeA4 *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeA4.debugPrint._embed--> */
{
}

/* jsbFMyNodeB1 */

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeB1.initialize._constructor--> */
sii_bool
jsbFMyNodeB1__initialize__(jsbFMyNodeB1 *self, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeB1.initialize._constructor--> */
{
    if (!(in_init_proc)(in_userdata))
        return sii_false;
    self->fString = FString_NewCSA(SII_T(""));
    if (self->fString == sii_nil)
        return sii_false;
    self->fUserData = in_userdata;
    self->fFinalizeProc = in_final_proc;
    SII_DP(("jsbFMyNodeB1__initialize__(%p)", self));
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeB1.finalize._constructor--> */
#if 0

        FString *fString;
        sii_opaque fUserData;
        sii_jsbtest_notify_finaize_proc fFinalizeProc;

#endif
void
jsbFMyNodeB1__finalize__(jsbFMyNodeB1 *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeB1.finalize._constructor--> */
{
    SII_DP(("jsbFMyNodeB1__finalize__(%p)", self));
    (*self->fFinalizeProc)(self->fUserData);
    FString_Delete(self->fString);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeB1.enumRef2._embed--> */
sii_int
(jsbFMyNodeB1__enumRef2)(jsbFMyNodeB1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeB1.enumRef2._embed--> */
{
    return 0;
}

/* jsbFMyNodeB2 */

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeB2.initialize._constructor--> */
sii_bool
jsbFMyNodeB2__initialize__(jsbFMyNodeB2 *self, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeB2.initialize._constructor--> */
{
    if (!(in_init_proc)(in_userdata))
        return sii_false;
    self->fString = FString_NewCSA(SII_T(""));
    if (self->fString == sii_nil)
        return sii_false;
    self->fUserData = in_userdata;
    self->fFinalizeProc = in_final_proc;
    SII_DP(("jsbFMyNodeB2__initialize__(%p)", self));
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeB2.finalize._constructor--> */
#if 0

        FString *fString;
        sii_opaque fUserData;
        sii_jsbtest_notify_finaize_proc fFinalizeProc;

#endif
void
jsbFMyNodeB2__finalize__(jsbFMyNodeB2 *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeB2.finalize._constructor--> */
{
    SII_DP(("jsbFMyNodeB2__finalize__(%p)", self));
    (*self->fFinalizeProc)(self->fUserData);
    FString_Delete(self->fString);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeB2.enumRef2._embed--> */
sii_int
(jsbFMyNodeB2__enumRef2)(jsbFMyNodeB2 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeB2.enumRef2._embed--> */
{
    return 0;
}

/* jsbFMyNodeC1 */

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeC1.initialize._constructor--> */
sii_bool
jsbFMyNodeC1__initialize__(jsbFMyNodeC1 *self, jsbFHostContext*in_hostcontext, sii_opaque in_userdata, sii_jsbtest_query_initialize_proc in_init_proc, sii_jsbtest_notify_finaize_proc in_final_proc)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeC1.initialize._constructor--> */
{
    self->fHostContext = in_hostcontext;

    if (!(in_init_proc)(in_userdata))
        return sii_false;
    self->fString = FString_NewCSA(SII_T(""));
    if (self->fString == sii_nil)
        return sii_false;
    self->fUserData = in_userdata;
    self->fFinalizeProc = in_final_proc;
    SII_DP(("jsbFMyNodeC1__initialize__(%p)", self));
    return sii_true;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeC1.finalize._constructor--> */
#if 0

        jsbFHostContext *fHostContext;
        FString *fString;
        sii_opaque fUserData;
        sii_jsbtest_notify_finaize_proc fFinalizeProc;

#endif
void
jsbFMyNodeC1__finalize__(jsbFMyNodeC1 *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeC1.finalize._constructor--> */
{
    SII_DP(("jsbFMyNodeC1__finalize__(%p)", self));
    (*self->fFinalizeProc)(self->fUserData);
    FString_Delete(self->fString);
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeC1.enumRef2._embed--> */
sii_int
(jsbFMyNodeC1__enumRef2)(jsbFMyNodeC1 *self, jsbFEnumRefCookie *inout_cookie, jsbFEnumRefBuffer *in_buf, sii_int in_len)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeC1.enumRef2._embed--> */
{
    return 0;
}

/* <jsb:DO_NOT_EDIT><!--jsbFMyNodeC1.peekHostContext._embed--> */
jsbFHostContext *
(jsbFMyNodeC1__peekHostContext)(jsbFMyNodeC1 *self)
/* </jsb:DO_NOT_EDIT><!--jsbFMyNodeC1.peekHostContext._embed--> */
{
    return self->fHostContext;
}

