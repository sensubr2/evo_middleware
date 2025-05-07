/*****************************************************************************
 *  Copyright (c) 2001  : NDS
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS . without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : XTV
 *  Task/Module Name    :
 *  File Name           : crievent.h
 *  Author              : NDS
 *  Creation Date       :
 *
 *  Description         : Contains events and structures for the CRID interface
 *                      : task.
 *
 ******************************************************************************
 *
 *  Modification History
 *  --------------------
 *
 *  $Revision:   1.1  $$Author:   pramodm  $$Date:   Nov 24 2005 15:16:04  $
 *
 ******************************************************************************/

#ifndef CRI_EVENT_H
#define CRI_EVENT_H

#define CRI_EV_OFFSET            (0x58000000UL)

#define CRI_EV_NONE               (CRI_EV_OFFSET + 1)

#define CRI_EV_ADD_CRID       (CRI_EV_OFFSET + 2)
typedef struct
{
    XCRID_HANDLE cridHandle;  /* Unique CRID handle */
    XULONG crid_id;             /* Series_Id*/
    CR_SEARCH_TYPE cridType;

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
   SERVICE_REF service;
   XULONG   start_time;
   XULONG   duration;
   XULONG   start_guard_duration;
   XULONG   end_guard_duration;
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
} CRI_PL_ADD_CRID;

#define CRI_EV_DELETE_CRID  (CRI_EV_OFFSET + 3)
typedef struct
{
    XCRID_HANDLE  cridHandle; /* Unique CRID handle */
} CRI_PL_DELETE_CRID;

#define CRI_EV_RELEASE_HNDL (CRI_EV_OFFSET + 4)
typedef struct
{
    XCRIDRES_HANDLE  cridResultHndl; /* Unique CRID result handle */
} CRI_PL_RELEASE_HNDL;

#define CRI_EV_MATCH_ID     (CRI_EV_OFFSET + 5)
typedef struct
{
    MEMORY_TAG  matchIdTag; /* Memory tag pointer to start of matched event list  */
    UBYTE       origTaskId; /* Task ID that originated the request */
} CRI_PL_MATCH_ID;

#define CRI_EV_SEARCH_INIT  (CRI_EV_OFFSET + 6)

#define CRI_EV_PUSH_CRID    (CRI_EV_OFFSET + 7)

typedef struct
{
    MEMORY_TAG pushCridTag; /* Memory tag pointer to a PUSH CRID string  */
    XUSHORT padding;
} CRI_PL_PUSH_CRID;

#define CRI_EV_POST_MATCHES (CRI_EV_OFFSET + 8)

#define CRI_EV_RELEASE_EVNT (CRI_EV_OFFSET + 9)

#define CRI_EV_NEXT_EVENT (CRI_EV_OFFSET + 10)
#define CRI_EV_DELETE_EVNT (CRI_EV_OFFSET + 11)
typedef struct
{
    XCRID_HANDLE cridHandle;  /* Unique CRID handle */
    CR_EVENT_DATA eventData;
} CRI_PL_RELEASE_EVNT;
#endif
