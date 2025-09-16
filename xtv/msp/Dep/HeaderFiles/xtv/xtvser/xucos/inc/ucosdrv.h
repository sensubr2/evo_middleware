/*****************************************************************************
*  Copyright (c) 1992, Jean J. Labrosse, Plantation, FL, All Rights Reserved
*  Copyright (c) 1994 - 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : OS
*  File Name           : ucosdrv.h
*  Author              : Jean J. Labrosse, David Cox
*  Originated          :
*
*  Description         :                        uCOS
*                      : Microcomputer Real-Time Multitasking Operating System
*                      :                        KERNEL
*                      : Additional modifications (c) Digimedia Vision Ltd
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1 $$Author: Skroner $$Date: 4/13/04 7:55p $
*  $Log: /Tree/ENVIRONMENTS/DirecTV/PC_NDSCore_Phase3.1/XTVSer/XOSGLUE/inc/UCOSDRV.H $
 * 
 * 1     4/13/04 7:55p Skroner
 * 
 * 1     12/24/03 10:34p Skroner
 * 
 * 3     8/18/02 4:38p Ninbari
 * 
 * 1     12/26/01 5:16p Ninbari
 *
 *    Rev 1.0   01 Feb 1999 18:26:14   vbortz
 * Checked in from initial workfile by PVCS Version Manager Project Assistant.
*
******************************************************************************/

#ifndef UCOSDRV_INCLUDED
#define UCOSDRV_INCLUDED

#define OS_NO_ERR               (0)
#define OS_TIMEOUT              (10)
#define OS_NO_TIMEOUT		(0)
#define OS_MBOX_FULL            (20)
#define OS_Q_FULL               (30)
#define OS_PRIO_EXIST           (40)
#define OS_PRIO_ERR             (41)
#define OS_SEM_ERR              (50)
#define OS_SEM_OVF              (51)
#define OS_TASK_DEL_ERR         (60)
#define OS_TASK_DEL_IDLE        (61)
#define OS_NO_MORE_TCB          (70)
#define OS_NO_BUFFERS_AVAILABLE (80)
#define OS_LENGTH_INVALID       (81)

#define OS_COULD_NOT_POST       (82)

#define OS_MBOX_NOT_ALLOCATED   (128)

#define OS_FLAG_TYPE_INVALID    (129)

#define OS_POSTED               (0x00)
/*#define OS_FAILURE              (0xffff)*/

#define OS_MAX_PAYLOAD_SIZE     (0x40)


#define OS_FLAG_ANY 0
#define OS_FLAG_ALL 1


typedef struct os_payload {
        NDS_UBYTE buffer[OS_MAX_PAYLOAD_SIZE];
} OS_PAYLOAD;

typedef struct os_event {
    NDS_UBYTE OSEventGrp;          /* Group, tasks waiting for event to occur */
    NDS_UBYTE OSEventTbl[8];       /* List of tasks waiting for event to occur */
    NDS_ULONG OSEventCnt;          /* Count used when event is a semaphore */
    void  *OSEventPtr;         /* Pointer to message or queue structure */
} OS_EVENT;

typedef NDS_USHORT OS_STATUS;

extern OS_STATUS OSAddTask(void (*task)(void *pd), NDS_UBYTE priority,
                           NDS_ULONG *stack_start, NDS_USHORT stack_size);

extern NDS_UBYTE OSGetTaskID(void);

extern void OSIntEnter(void);
extern void OSIntExit(void);

extern void OSTimeTick(void);
extern void OSTimeDly(NDS_USHORT ticks);
extern NDS_ULONG OSTimeGet(void);

extern OS_EVENT *OSSemCreate(NDS_USHORT value);
extern OS_STATUS OSSemPost(OS_EVENT *pevent);
extern void OSSemPend(OS_EVENT *pevent, NDS_USHORT timeout, NDS_UBYTE *err);

extern OS_STATUS OSFlagPost (NDS_UBYTE task_prio, NDS_USHORT flag_mask);
extern OS_STATUS OSFlagPend (NDS_USHORT flag_mask, NDS_UBYTE flag_type, NDS_USHORT timeout, NDS_USHORT *actual_flag_mask);
extern void OSFlagClear (NDS_USHORT flag_mask, NDS_USHORT *actual_flag_mask);

extern OS_EVENT *OSQCreate(void **start, NDS_UBYTE size);
extern OS_STATUS OSQPostPayload(OS_EVENT *pevent, NDS_ULONG event, void *payload,
                                NDS_USHORT payload_size);
/*
extern OS_STATUS OSQPostToCore(NDS_ULONG event, void *payload,
                               NDS_USHORT payload_size);
defined (differently!) in HDICORE.H and implemented in COREHDI.C ???
*/

extern OS_STATUS OSQPendPayload(OS_EVENT *pevent, NDS_ULONG *event,
                                OS_PAYLOAD *payload, NDS_USHORT *payload_size,
                                NDS_USHORT timeout);

extern OS_EVENT *OSMboxCreate(void *msg);
extern OS_STATUS OSMboxAllocate(OS_EVENT **ppevent);
extern OS_STATUS OSMboxFree(OS_EVENT *pevent);

extern OS_STATUS OSMboxPostPayload(OS_EVENT *pevent, NDS_ULONG event, void *payload,
                                   NDS_USHORT payload_size);
extern OS_STATUS OSMboxPendPayload(OS_EVENT *pevent, NDS_ULONG *event,
                                   OS_PAYLOAD *payload, NDS_USHORT *payload_size,
                                   NDS_USHORT timeout);

#endif /* #ifndef UCOSDRV_INCLUDED */
