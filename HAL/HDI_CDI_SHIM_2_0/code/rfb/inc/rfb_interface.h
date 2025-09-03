
/*****************************************************************************
*  Copyright (c) 2011       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name                : Evolution
*  Task/Module Name            : RFB Server
*  File Name                   : rfb_interface.h
*  Author                      : Karthik S & Sivakumar A
*  Originated                  : 16/09/2011
*
*  Description                 : Provides the interface declarations between RFB Server 
*                             Task and RFB API's
******************************************************************************/
#ifndef __RFB_INTERFACE_H__
#define __RFB_INTERFACE_H__


#include "rfb_if.h"

#define RFB_EVENT_SERVER_INIT                   (0xC000)  /* No parameters */
#define RFB_EVENT_SERVER_START                  (0xC001)  /* No parameters */
#define RFB_EVENT_SERVER_STOP                   (0xC002)  /* No params */
#define RFB_EVENT_GET_SERVER_STATUS             (0xC003)  /* pointer to type RFB_IF_SERVER_STATUS */
#define RFB_EVENT_GET_SESSION_STATUS            (0xC004)  /*  Pointer to type  RFB_IF_SessionID */
#define RFB_EVENT_SERVER_TERMINATE              (0xC005)  /* No Params */
#define RFB_EVENT_SCREEN_INFO_UPDATE            (0xC006)  /* Pointer to type RFB_IF_ScreenInfo */
#define RFB_EVENT_SEND_BELL_MSG                 (0xC007)  /* Pointer to RFB_IF_SessionID */
#define RFB_EVENT_FB_UPDATE_COMPLETE            (0xC009)  /* Pointer to the type RFB_FBUpdateStatus */
#define RFB_EVENT_SERVER_CUT_TEXT               (0xC00A)  /* Char * to the string */


/* Sempool structure */
typedef struct RFB_SemPool_t
{
    bool    isFree;  /* Indicates if the semaphore is in use or its available */
    sem_t   sem;     /* Semaphore variable */
}RFB_Sempool;


/* Event data which is the data type used in the ITC mechanism between RFB API and RFB Server Task */
typedef struct RFB_EventData_t
{
    void        *event_data; /* Base pointer of the event data */
    uint32_t    no_events; /* Nb of events available in event_data */
    sem_t       *event_sem; /* Event sem shall be NULL if the server need not wakeup the caller */
}RFB_EventData;

/* Acquire the semaphore from pool */
sem_t *rfb_get_pool_sem(void);

/* release the semaphore back to the pool */
void rfb_release_pool_sem (sem_t *sem);


#endif

