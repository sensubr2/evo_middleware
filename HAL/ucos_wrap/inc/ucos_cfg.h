/*****************************************************************************
*  Copyright (c) 1992, Jean J. Labrosse, Plantation, FL, All Rights Reserved
*  Copyright (c) 2000 - 2002 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : 
*  Task/Module Name : Kernel 2 (OS)
*  File Name        : ucos_cfg.h
*  Author           : Jean J. Labrosse, Neil Ottaway
*  Creation Date    : 13/11/2002
*
*  Description      :                        uCOS
*                   : Microcomputer Real-Time Multitasking Operating System
*                   :               CONFIGURATION DECLARATIONS
*                   : Additional modifications (c) NDS Ltd
*                   :
*                   : This file contains definitions necessary to configure
*                   : the uC/OS Kernel.
*                      
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   ravis  $$Date:   Jul 24 2006 14:17:12  $
*
******************************************************************************/
/* ULive00684977 - [Stuck] STB gets stuck on O-N channel change stress test.[Stress IEX] - v1.42 */
/* ULive01110941 - Extension of ucos wrap API's to support the requirements of Companion devices v1.50*/
/* ULive01477835 - CLONE of 1470715: [Astro Phase 5C DMT5] -  Semaphore outage crash v CI_0010 */
/*
CQ=>ULive01500725 - Multiple tasks created with same priority, whose priority is used as index in stack profiling and bootup profiling. CI_016
CQ=>ULive01505486- Removal of unused UCOS_WRAP resources for multi process evo stack CI_0020
CQ=>ULive01723610 - Semaphore outage crash with fast scrolling, thumbnail cache CI_0022
CQ=>ULive01742174 - CLONE of 1742173: increase the sem number (450)  CI_0027
CQ=>ULive01924395 - OSQ interfaces for priority queues( create, post, pend) in ucos wrapper CI_0043
CQ=>ULive02240042 - Increasing the semaphore count to support nSR CI_0047

*/

#ifndef UCOS_CFG_INCLUDED
#define UCOS_CFG_INCLUDED

/* Maximum number of tasks - DO NOT CHANGE */
#define OS_MAX_TASKS            (256)

#if defined(UCOS_INTERFACE_EXTENSION) || defined(ENABLE_STACK_PROFILING)
/* Made Project Configurable, if not defined, use default 256 + 64*/
#ifndef OS_MAX_TASKS_EXTN
	/* Only to extend the storage of task id list. Still max tasks */
	#define OS_MAX_TASKS_EXTN         ((OS_MAX_TASKS) + (64))
#endif
#endif/*UCOS_INTERFACE_EXTENSION||ENABLE_STACK_PROFILING*/

#ifdef  UCOS_WRAP_LITE
/* Maximum number of queue control blocks */
#define OS_MAX_QS               (0)

/* Maximum number of priority queue control blocks */
#define OS_MAX_PRIORITY_QS   (0)

/* Maximum number of static mailboxes */
#define OS_MAX_STATIC_MAILBOXES (0)   

/* Maximum number of semaphores */
#define OS_MAX_SEMAPHORES       (500)
/* Maximum number of synchronous mailboxes */
#define OS_MAX_SYNC_MAILBOXES   (0) 

#else  /* #ifdef  UCOS_WRAP_LITE */
/* Maximum number of queue control blocks */
#define OS_MAX_QS               (100)

/* Maximum number of priority queue control blocks */
#define OS_MAX_PRIORITY_QS   (3)

/* Maximum number of static mailboxes */
#define OS_MAX_STATIC_MAILBOXES (40)   

/* Maximum number of semaphores defined for highend boxes to avoid low profile boxes getting affected */
#ifdef UCOS_WRAP_MAX_SEMAPHORES
#define OS_MAX_SEMAPHORES       (800)
#else
#define OS_MAX_SEMAPHORES       (500)
#endif
	

/* Maximum number of synchronous mailboxes */
#define OS_MAX_SYNC_MAILBOXES   (20)    
#endif  /* #ifdef  UCOS_WRAP_LITE */

/* Maximum number of event control blocks */
/* Note: Dynamic mailboxes are not included in this calculation on purpose */
#define OS_MAX_EVENTS   (OS_MAX_QS + OS_MAX_PRIORITY_QS + OS_MAX_STATIC_MAILBOXES \
                         + OS_MAX_SEMAPHORES + OS_MAX_SYNC_MAILBOXES)

/* Maximum number of dynamic mailboxes */
#define OS_MAX_DYNAMIC_MAILBOXES (20)

/* Message buffer definitions */

/* They have been increased by 50% for Core4 (XTV) */
/* They cannot be bigger than 255 because this param has to fit into a UBYTE. 
   But for CDI projects, there's no dependency on UBYTE for this parameter. 
   Recommended to increase the small and large msg buffer size to 512 since 
   buffer pool is getting exhausted on stress testing on overnight scenarios.
*/

#ifdef  UCOS_WRAP_LITE
#define OS_MAX_SMALL_MSG        (0)   /* No of small msg buffers */
#define OS_MAX_LARGE_MSG        (0)   /* No of large msg buffers */
#else
#define OS_MAX_SMALL_MSG        (512)   /* No of small msg buffers */
#define OS_MAX_LARGE_MSG        (512)   /* No of large msg buffers */
#endif  /* #ifdef  UCOS_WRAP_LITE */
#define OS_SIZE_SMALL_MSG       (sizeof(ULONG))     /* Payload size of small msg buffer */

#define OS_SIZE_LARGE_MSG       (64* sizeof(ULONG))    /* Payload size of large msg buffer */
                                         /* Note: OS_MAX_PAYLOAD_SIZE, ucos.h
                                            must be the same size as this */

/* Maximum number of timers in system */
#define OS_MAX_TIMERS           (20)   

/* Internal function timeouts */
#define OS_DLY_LOOP_MIN_DELAY   (5)     /* OSQEasyPostDlyLoop min delay */
#define OS_SYNC_POST_TIMEOUT    (100)   /* OSQEasyPostSync timeout      */

#endif /* #ifndef UCOS_CFG_INCLUDED */
