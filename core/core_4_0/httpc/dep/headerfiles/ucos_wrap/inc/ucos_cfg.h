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

#ifndef UCOS_CFG_INCLUDED
#define UCOS_CFG_INCLUDED

/* Maximum number of tasks - DO NOT CHANGE */
#define OS_MAX_TASKS            (256)

#ifdef UCOS_INTERFACE_EXTENSION
/* Only to extend the storage of task id list. Still max tasks */
#define OS_MAX_TASKS_EXTN         ((OS_MAX_TASKS) + (64))
#endif/*UCOS_INTERFACE_EXTENSION*/

/* Maximum number of queue control blocks */
#define OS_MAX_QS               (100)

/* Maximum number of static mailboxes */
#define OS_MAX_STATIC_MAILBOXES (40)   

/* Maximum number of semaphores */
#define OS_MAX_SEMAPHORES       (350)

/* Maximum number of synchronous mailboxes */
#define OS_MAX_SYNC_MAILBOXES   (20)    

/* Maximum number of event control blocks */
/* Note: Dynamic mailboxes are not included in this calculation on purpose */
#define OS_MAX_EVENTS   (OS_MAX_QS + OS_MAX_STATIC_MAILBOXES \
                         + OS_MAX_SEMAPHORES + OS_MAX_SYNC_MAILBOXES)
#if OS_MAX_EVENTS > 512
#error Too many events
#endif

/* Maximum number of dynamic mailboxes */
#define OS_MAX_DYNAMIC_MAILBOXES (20)

/* Message buffer definitions */

/* They have been increased by 50% for Core4 (XTV) */
/* They cannot be bigger than 255 because this param has to fit into a UBYTE. 
   But for CDI projects, there's no dependency on UBYTE for this parameter. 
   Recommended to increase the small and large msg buffer size to 512 since 
   buffer pool is getting exhausted on stress testing on overnight scenarios.
*/
#define OS_MAX_SMALL_MSG        (512)   /* No of small msg buffers */
#define OS_MAX_LARGE_MSG        (512)   /* No of large msg buffers */

#define OS_SIZE_SMALL_MSG       (4)     /* Payload size of small msg buffer */

#define OS_SIZE_LARGE_MSG       (256)    /* Payload size of large msg buffer */
                                         /* Note: OS_MAX_PAYLOAD_SIZE, ucos.h
                                            must be the same size as this */

/* Maximum number of timers in system */
#define OS_MAX_TIMERS           (20)   

/* Internal function timeouts */
#define OS_DLY_LOOP_MIN_DELAY   (5)     /* OSQEasyPostDlyLoop min delay */
#define OS_SYNC_POST_TIMEOUT    (100)   /* OSQEasyPostSync timeout      */

#endif /* #ifndef UCOS_CFG_INCLUDED */
