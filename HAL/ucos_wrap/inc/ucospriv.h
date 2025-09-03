/*****************************************************************************
*  Copyright (c) 1992, Jean J. Labrosse, Plantation, FL, All Rights Reserved
*  Copyright (c) 2000 - 2005 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : Fusion 1
*  Task/Module Name : ucos2posix
*  File Name        : ucospriv.h
*  Author           : Edd Beale
*  Creation Date    : 13/11/2002
*
*  Description      : Derived from Kernel2 version:
*                   :
*                   :                        uCOS
*                   : Microcomputer Real-Time Multitasking Operating System
*                   :                 SYSTEM DECLARATIONS
*                   : Additional modifications (c) NDS Ltd
*                   :
*                   : This file contains all the uC/OS elements that are
*                   : private to the Kernel.
*                      
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   ravis  $$Date:   Jul 24 2006 14:17:10  $
*
******************************************************************************/
/*
CQ=>ULive01924395 - OSQ interfaces for priority queues( create, post, pend) in ucos wrapper CI_0043
*/
/*
*********************************************************************************************************
*                                          uCOS CONFIGURATION
*********************************************************************************************************
*/

#ifndef UCOSPRIV_INCLUDED
#define UCOSPRIV_INCLUDED

#include "ucos_cfg.h"  /* Include configuration information */

/*
*********************************************************************************************************
*                                              CONSTANTS
*********************************************************************************************************
*/

/*
*********************************************************************************************************
*                                            LOCAL VARIABLES
*********************************************************************************************************
*/

/*
*********************************************************************************************************
*                                          MBOX CONTROL BLOCK
*********************************************************************************************************
*/

typedef struct os_mbox {
    struct os_mbox *OSMboxPtr;          /* Link to next mbox control block in list of free blocks      */
    OSMsg          *msg;                /* The mbox message pointer                                    */
    sem_t           mbSem;              /* Signals when a message enters the mbox (for ucos2posix)     */
} OS_Mbox;

/*
*********************************************************************************************************
*                                          QUEUE CONTROL BLOCK
*********************************************************************************************************
*/

typedef struct os_q {
    struct os_q  	*OSQPtr;               /* Link to next queue control block in list of free blocks     */
    void        	**OSQStart;             /* Pointer to start of queue data                              */
    void        	**OSQEnd;               /* Pointer to end   of queue data                              */
    void       		**OSQIn;                /* Pointer to where next message will be inserted  in   the Q  */
    void        	**OSQOut;               /* Pointer to where next message will be extracted from the Q  */
    UBYTE         	OSQSize;              /* Size of queue (maximum number of entries)                   */
    UBYTE         	OSQEntries;           /* Current number of entries in the queue                      */
    sem_t         	eventSem;             /* Signals when a message enters the queue (for ucos2posix)    */
	pthread_mutex_t	protMtx;    /* For processing events in Message Q */
	pthread_cond_t      condWt;
} OS_Q;

/*
*********************************************************************************************************
*                                          PRIORITY QUEUE CONTROL BLOCK
*********************************************************************************************************
*/

#ifndef UCOS_WRAP_LITE
typedef struct OSQ_P_t
{
    void *payload;
    struct OSQ_P_t *OSQNext;
}OSQ_P;

typedef struct OSPriorityQ
{
   OSQ_P 		     *OSQFreeQList;
    OSQ_P 		     *OSQListStart[OSQ_MAX_PRIORITY_LEVELS];
    OSQ_P 		     *OSQListEnd[OSQ_MAX_PRIORITY_LEVELS];     
    USHORT 			OSQEntries;
    USHORT 			OSQSize;
    pthread_mutex_t	protMtx;    
    pthread_cond_t  	condWt;
    struct OSPriorityQ  *OSPriorityQNext;
}OSPriorityQ;
#endif /* !UCOS_WRAP_LITE */

/*
*********************************************************************************************************
*                                         uCOS GLOBAL VARIABLES
*********************************************************************************************************
*/


/*
*********************************************************************************************************
*                                         GLOBAL VARIABLES for DEBUG
*********************************************************************************************************
*/

/*
*********************************************************************************************************
*                                         LOCAL FUNCTION PROTOTYPES
*********************************************************************************************************
*/

#endif /* #ifndef UCOSPRIV_INCLUDED */
