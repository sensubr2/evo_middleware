/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : Companion Device
*  Task/Module Name       : UMS Data Manager
*  File Name              : ums_dm_db_util.h
*  Author                 :
*  Originated             :
*
*  Description            : This file is internal header file to planner plugin
*
*
******************************************************************************/
#ifndef _UMS_DM_DB_UTIL_H
#define _UMS_DM_DB_UTIL_H

/* Callback registerd by clients to get the DB ready notification when
   PVR entry mode is received by XINIT component */
typedef STATUS (*UMS_DM_DB_UTIL_HANDLE_ENTRY_MODE)(void *params);

/* Structure used to store the client request details */
typedef struct _ums_dm_db_util_client
{
    UMS_DM_DB_UTIL_HANDLE_ENTRY_MODE callback_fn; /* Client callback registered with DB Util */
    void *params;                                 /* Function args to be passed in callback_fn */
    ULONG params_size;                            /* Size of the params */
    ULONG db_handle;                              /* DB handle acquired while registering with XINIT */
}UMS_DM_DB_UTIL_CLIENT;

/* Structure used to pass the request params in interface UMS_DM_DB_UTIL_RegisterForDBReady */
typedef struct _ums_dm_db_util_db_ready_params
{
    UBYTE *client_name;                         /* Client name to be used for registratio */
    UMS_DM_DB_UTIL_HANDLE_ENTRY_MODE callback;  /* Client callback to notify the mode change */
    void *params;                               /* Function args to be passed in callback */
    ULONG params_size;                          /* Size of the params */
}UMS_DM_DB_UTIL_DB_READY_PARAMS;

/* Interface wrapper used to register for XINIT notification */
STATUS UMS_DM_DB_UTIL_RegisterForDBReady(UMS_DM_DB_UTIL_DB_READY_PARAMS *req_params);


#endif /* _UMS_DM_DB_UTIL_H */
