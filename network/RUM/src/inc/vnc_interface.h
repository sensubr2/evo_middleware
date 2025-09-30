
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
*  Project Name        		: Evolution
*  Task/Module Name    	    : VNC Server
*  File Name           		: vnc_interface.h
*  Author              		: Karthik S & Sivakumar A
*  Originated          		: 16/09/2011
*
*  Description         		: Provides the interface declarations between VNC Server 
*                             Task and VNC API's
******************************************************************************/
#ifndef __VNC_INTERFACE_H__
#define __VNC_INTERFACE_H__


#define VNC_EVENT_SERVER_INIT                   (0xC000)  /* No parameters */
#define VNC_EVENT_SERVER_START                  (0xC001)  /* No parameters */
#define VNC_EVENT_SERVER_STOP                   (0xC002)  /* No params */
#define VNC_EVENT_GET_SERVER_STATUS             (0xC003)  /* pointer to type VNC_IF_SERVER_STATUS */
#define VNC_EVENT_GET_SESSION_STATUS            (0xC004)  /*  Pointer to type  VNC_IF_SessionID */
#define VNC_EVENT_SERVER_TERMINATE              (0xC005)  /* No Params */
#define VNC_EVENT_SCREEN_INFO_UPDATE            (0xC006)  /* Pointer to type VNC_IF_ScreenInfo */
#define VNC_EVENT_SEND_BELL_MSG                 (0xC007)  /* Pointer to VNC_IF_SessionID */
#define VNC_EVENT_DIRTY_RECT_UPDATE             (0xC008)  /* Pointer to the dirty rectangle of type VNC_IF_Rectangle */
#define VNC_EVENT_FB_UPDATE_COMPLETE            (0xC009)  /* Pointer to the type VNC_FBUpdateStatus */
#define VNC_EVENT_SERVER_CUT_TEXT               (0xC00A)  /* Char * to the string */


/* Sempool structure */
typedef struct VNC_SemPool_t
{
    bool    isFree;  /* Indicates if the semaphore is in use or its available */
    sem_t   sem;     /* Semaphore variable */
}VNC_Sempool;


/* Event data which is the data type used in the ITC mechanism between VNC API and VNC Server Task */
typedef struct VNC_EventData_t
{
    void        *event_data; /* Base pointer of the event data */
    uint32_t    no_events; /* Nb of events available in event_data */
    sem_t       *event_sem; /* Event sem shall be NULL if the server need not wakeup the caller */
}VNC_EventData;

/* Acquire the semaphore from pool */
sem_t *vnc_get_pool_sem(void);

/* release the semaphore back to the pool */
void vnc_release_pool_sem (sem_t *sem);


#endif
