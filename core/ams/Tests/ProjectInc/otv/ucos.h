/*
*********************************************************************************************************
*                                                 uCOS
*                        Microcomputer Real-time Multitasking Operating System
*                                          SYSTEM DECLARATIONS
*
*                           (c) Copyright 1992, Jean J. Labrosse, Plantation, FL
*                                          All Rights Reserved
*
*
* File : UCOS.H
* By   : Jean J. Labrosse
*********************************************************************************************************
*/

/*
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 *	08.01.96 - v1.0		Initial version.
 *
 *  $Revision: 1 $$Author: Skroner $$Date: 4/13/04 7:55p $
 *  $Log: /Tree/ENVIRONMENTS/DirecTV/PC_NDSCore_Phase3.1/XTVSer/XOSGLUE/inc/UCOS.H $
 * 
 * 1     4/13/04 7:55p Skroner
 * 
 * 1     12/24/03 10:34p Skroner
 * 
 * 1     12/26/01 5:16p Ninbari
 *
 *    Rev 1.0   01 Feb 1999 18:26:14   vbortz
 * Checked in from initial workfile by PVCS Version Manager Project Assistant.
 *
 ******************************************************************************/

/*
*********************************************************************************************************
*                                          uCOS CONFIGURATION
*********************************************************************************************************
*/

#ifndef UCOS_INCLUDED
#define UCOS_INCLUDED

#include "ndstypes.h"
#include "type.h"
#ifndef UCOSDRV_INCLUDED
#include "ucosdrv.h"
#endif /* #ifndef UCOSDRV_INCLUDED */

#ifndef OKAY
#define OKAY 0
#endif /* #ifndef OKAY */

#ifndef NULL
    #define NULL    0x00
#endif

/*
*********************************************************************************************************
*                                          OS MESSAGE STRUCTURE
*********************************************************************************************************
*/

typedef struct osmsg
{
    struct osmsg *next_msg;  /* Used for linking of messages */
    enum         msg_size {SMALL, BIG} buff_size; /* used to identify buffer size */
    NDS_UBYTE        source_id;  /* Sending task or ISR id */
    NDS_UBYTE        dest_id;    /* Destination task id */
    NDS_ULONG        msg_ev;     /* Identifies individual message */
    OS_EVENT     *mailbox;   /* used to allow synchronous messages */
    NDS_USHORT       mb_count;   /* the 'unique' id that should be in the mailbox */
    NDS_USHORT       msg_len;    /* Size of payload */
    void         *msg_pl;    /* Payload pointer */
    void         *msg_pl2;   /* Payload pointer used to recover from */
                             /* Payload pointer corruption */
} OSMsg ;

/* typedef NDS_USHORT OS_STATUS;  */ /* defined in ucosdrv.h */

/*
*********************************************************************************************************
*                                       uCOS FUNCTION PROTOTYPES
*********************************************************************************************************
*/

void      OSInit(void);
void      OSStart(void);
void      OSStartHighRdy(void);
void      OSSched(void);
void      OSSchedLock(void);
void      OSSchedUnlock(void);
NDS_USHORT     OSTCBInit(NDS_UBYTE p, void *stk);

void      OSIntCtxSw(void);
void      OSCtxSw(void);

NDS_USHORT     OSTaskCreate(void (*task)(void *pd), void *pdata, void *pstk_sup, void *pstk_usr, NDS_UBYTE prio);
NDS_USHORT     OSTaskDel(NDS_UBYTE p);
NDS_USHORT     OSTaskChangePrio(NDS_UBYTE oldp, NDS_UBYTE newp);

void OSTimeSet(NDS_ULONG ticks);

NDS_USHORT     OSMboxPost(OS_EVENT *pevent, void *msg, NDS_UBYTE source_id,
                    NDS_UBYTE dest_id, NDS_ULONG message_id);
void     *OSMboxPend(OS_EVENT *pevent, NDS_USHORT timeout, NDS_UBYTE *err);

NDS_USHORT     OSQPost(OS_EVENT *pevent, void *msg, NDS_UBYTE source_id,
                    NDS_UBYTE dest_id, NDS_ULONG message_id);
NDS_USHORT     OSQPostDly(OS_EVENT *pevent, void *msg, NDS_UBYTE source_id,
        NDS_UBYTE dest_id, NDS_ULONG message_id, NDS_USHORT delay);
void     *OSQPend(OS_EVENT *pevent, NDS_USHORT timeout, NDS_UBYTE *err);

OSMsg   *OSGetMsgBuffer (NDS_USHORT length, NDS_UBYTE *err);
void    OSFreeMsgBuffer (OSMsg *msg);

NDS_UBYTE OSGetTaskID (void);

NDS_STATUS OSQEasyPost (void *payload, NDS_UBYTE payload_size, OS_EVENT *pevent, NDS_UBYTE source_id,
                     NDS_UBYTE dest_id, NDS_ULONG msg_ev); /* added 17.1.96 FRANKSA */

NDS_STATUS OSQEasyPostDlyLoop(void *payload, NDS_UBYTE payload_size,
                                 OS_EVENT *pevent,
                                 NDS_UBYTE source_id, NDS_UBYTE dest_id, NDS_ULONG msg_ev,
                                 NDS_USHORT delay, NDS_USHORT attempts);

NDS_STATUS OSSyncResponse(void *payload, NDS_UBYTE payload_size, OS_EVENT *pevent, NDS_UBYTE source_id,
                    NDS_UBYTE dest_id, NDS_ULONG msg_ev, NDS_USHORT mb_count);

NDS_STATUS OSQEasyPostSync(void *payload, NDS_UBYTE payload_size, OS_EVENT *pevent, NDS_UBYTE source_id,
                    NDS_UBYTE dest_id, NDS_ULONG msg_ev, NDS_ULONG *ret_ev, void *ret_pl, NDS_UBYTE ret_pl_sz);


/* processor specific includes follow added 31.1.96 HALLD */
/*#ifdef _MCC68K

#include "ucos68k.h"

#elif _M_I86

#include "i186l.h"

#else

#endif*/

#endif /* #ifndef UCOS_INCLUDED */
