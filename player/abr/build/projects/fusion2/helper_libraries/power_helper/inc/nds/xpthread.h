/*
Copyright ((c)) NDS Limited 2005-2012

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source CDI
Specification file in XML format.
*/
/*
FOS Utilities Helper Issue 11
*/

/*
CDI header file for the pthread object naming helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_XPTHREAD_H__
#define __NDS_CDI_XPTHREAD_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <pthread.h>
int32_t xpthread_setname(pthread_t * thread,
                         const char * threadName);

int32_t xpthread_mutex_setname(pthread_mutex_t * mutex,
                               const char * mutexName);

int32_t xpthread_cond_setname(pthread_cond_t * cond,
                              const char * condName);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_CDI_XPTHREAD_H__ */
/* End of File. */
