/*****************************************************************************
*  Copyright (c) 2010  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  CDI Device Broker
*  File Name           :  cdidb_priv.h
*  Author              :  Karthik S
*  Originated          :  19/11/2010
*
*  Description         :  Private defines for CDI Device Broker
******************************************************************************/

#ifndef __CDIDB_PRIV_H__
#define __CDIDB_PRIV_H__

#include <cdidb.h>


#define STRING_MATCHED         0
#define CDIDB_TIMEOUT_INFINITE 0

struct CDIDB_DeviceObject; 

typedef struct  CDIDB_Session
{
    struct CDIDB_DeviceObject* cdi_device_object; /* Pointer to the corresponding CDI device object */
    uint32_t session_id; /* Session ID, Unique number for a session */
    uint32_t acquisition_count;
}CDIDB_Session_t;

typedef struct  CDIDB_SessionList
{
    CDIDB_Session_t  session; /* A CDI Open session */
    struct  CDIDB_SessionList *next_session; /* Pointer to the next session */
}CDIDB_SessionList_t;

typedef struct CDIDB_DeviceObject
{
    char*                device_name; /* CDI device name */
    int32_t              device_fd; /* Device file descriptor returned by the CDI device open  */
    OS_EVENT*            resource_sem; /* Mutex variable used in acquiring and releasing access to the CDI device */
    CDIDeviceState       device_state; /* Pointer to the device state structure,Which will be used  to keep track of the device states while relinquishing the resource */
    uint32_t             device_state_size; /* Size of the device state structure. */
    CDIDB_SessionList_t* device_session_list; /* List of all the sessions associated with a particular CDI device */
    uint32_t             user_count; /* nb of sessions actively opened for this CDI Device */
    CDIDB_Session_t*     current_session; /* Pointer to the current session */
    uint32_t             max_session;  /* number of sessions opened for this CDI device till now */
    OS_EVENT*            access_sem; /* Mutex variable used in serialising access to the CDI device */
}CDIDB_DeviceObject_t;


typedef struct CDIDB_DeviceObjectList
{
    CDIDB_DeviceObject_t cdidb_dev_object; /* A CDIDB Device Object */ 
    struct CDIDB_DeviceObjectList *next_device;  /*  pointer to the next device */
}CDIDB_DeviceObjectList_t;



#endif

