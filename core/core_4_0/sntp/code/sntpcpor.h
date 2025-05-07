/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core
*  Task/Module Name    : Simple Network Time Protocol Client
*  File Name           : sntpcpor.h
*  Author              : Felix J
*  Originated          : 21 January 2008
*
*  Description         : SNTPClient Porting Interface Header.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   felixj  $$Date:   Jan 21 2008 15:12:10  $
*
******************************************************************************/
#ifndef _SNTPC_POR_H
#define _SNTPC_POR_H

#include "coresal.h" /* Socket Abstraction Layer */

/*CQ1473876*/
#ifdef ENABLE_FAST_DEBUG_TRACES
#include "fdtlog.h" 
#endif /* ENABLE_FAST_DEBUG_TRACES */


/* level */
#define SNTPC_DBG

/* Change here according to your platform */
void sntpc_printf(const char *msg_str, ...);

#ifdef SNTPC_DBG /* SNTPC_DBG */

#ifdef SNTPC_DBG_LEVEL_0 /* Prints errors only */
#define SNTPC_ERR(a) sntpc_printf(":%d: ERROR!! ", __LINE__); \
                     sntpc_printf a
#define SNTPC_WARN(a)
#define SNTPC_MSG(a)

#elif defined SNTP_DBG_LEVEL_1 /* Prints errors & warnings */
#define SNTPC_ERR(a) sntpc_printf(":%d: ERROR!! ", __LINE__); \
                     sntpc_printf a
#define SNTPC_WARN(a) sntpc_printf(":%d: WARNING!! ", __LINE__); \
                      sntpc_printf a
#define SNTPC_MSG(a)

#else /* Default debug level is 2 */

#define SNTPC_ERR(a) sntpc_printf(":%d: ERROR!! ", __LINE__); \
                     sntpc_printf a
#define SNTPC_WARN(a) sntpc_printf(":%d: WARNING!! ", __LINE__); \
                      sntpc_printf a
#define SNTPC_MSG(a) sntpc_printf(":%d: INFORMATION!! ", __LINE__); \
                     sntpc_printf a
#endif

#else /* !SNTPC_DBG */

#define SNTPC_ERR(a)
#define SNTPC_WARN(a)
#define SNTPC_MSG(a)

#endif

int sntpc_create_task(void (*task)(void *pd));

void *sntpc_malloc(unsigned long num_bytes);

void sntpc_free(void *memory_ptr);

void *sntpc_set_alarm(int delay_in_ms, void (*alarm_callback_fn)(void *));

void sntpc_cancel_alarm(void *alarm_handle);

void *sntpc_create_sem(int value);

int sntpc_sem_post(void *sem);

void sntpc_sem_pend(void *sem, int timeout, int *err);

#endif /* _SNTPC_POR_H */


