/*
Copyright (c) NDS Limited 2012

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
 */
/*
 * iscdhcp_assert.h contains the declaration of assert functions and macros that overrides the opensource assert functions.
 */

#ifndef ISCDHCP_ASSERT_H_
#define ISCDHCP_ASSERT_H_

void iscdhcp_assert (int exp);

#if defined (RELEASE)
#define iscdhcp_assert(exp)
#else
#if defined (DHCP_TEST)
#define iscdhcp_assert(exp)   \
        do { \
            if(!exp) { \
                ISCDHCP_DIAG_LOG_ERROR(("assert failed in file: %s at line %d", __FILE__, __LINE__));\
            } \
        } while (0)
#else
typedef struct _JustForCore
{
        int NeverUsed;
} JustForCore;
#define iscdhcp_assert(exp)   do { if(!(exp)){JustForCore *tmp=0; tmp->NeverUsed=10;} } while (0)
#endif /* DHCP_TEST */
#endif /* RELEASE */

#endif /* ISCDHCP_ASSERT_H_ */
