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
 * iscdhcp_abort.h contains the declaration of abort functions and macros that overrides the opensource abort functions.
 */

#ifndef ISCDHCP_ABORT_H_
#define ISCDHCP_ABORT_H_

void iscdhcp_abort (void);

#if defined (RELEASE)
#define iscdhcp_abort()
#else
#if defined (DHCP_TEST)
#define iscdhcp_abort()   \
        do { \
                printf("abort encountered in file: %s at line %d\n", __FILE__, __LINE__); fflush(stdout); \
        } while (0)
#else
typedef struct _JustForCoreAbort
{
        int NeverUsed;
} JustForCoreAbort;
#define iscdhcp_abort()   do { JustForCoreAbort *tmp=0; tmp->NeverUsed=10; } while (0)
#endif /* DHCP_TEST */
#endif /* RELEASE */

#endif /* ISCDHCP_ABORT_H_ */
