/*******************************************************************************
 *           Copyright (c) 2009       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file sdbm_init.c
 *  \brief Service Database Manager Initialisation module.
 *
 *  This module is resposible for initialising and managing sdbm's client,
 *  initialising sdbm module during task creation
 *
 *  \author RavichandranR
 */


/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/

#include <string.h>

#include "type.h"
#include "device.h"
#include "apitype.h"

/* XTV specific headers */
#include "xtv1_037.h"

#include "apievent.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apigui.h"
#include "ucos.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "memcfg.h"
#include "locator.h"

#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "sdbm_util.h"
#include "sdbm.h"
#include "sdbm_common.h"
#include "sdbm_core.h"
#include "sdbm_batdb.h"
#include "sdbm_onsdb.h"
#include "sdbm_debug.h"
#include "sdbm_init.h"


/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

/** Macro used for locking/unlocking clintDB **/
#define LOCK_CLIENTDB SDBMINIT_GetClientDBLock()
#define UNLOCK_CLIENTDB SDBMINIT_ReleaseClientDBLock()


/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/

static SDBM_CLIENT_PARAMS f_sdbm_client_list[SDBM_MAX_NUM_CLIENT] = { {{0}}, };
static SDBM_MUTEX_HANDLE f_sdbm_mutex_lock = NULL;
static SDBM_MUTEX_HANDLE f_sdbm_shadowdb_lock = NULL;
static SDBM_MUTEX_HANDLE f_sdbm_client_mutex_lock = NULL;

/*******************************************************************************
 *                        Local Function Prototypes                            *
 ******************************************************************************/

static BOOLEAN IsClientRegistered (SDBM_CLIENT_PARAMS *client_params);
static void InitialiseClientList (void);
static void InitialiseMutex (void);


/*******************************************************************************
 *                  Public Function Definitions (Intra module)                 *
 ******************************************************************************/
STATUS SDBMINIT_AddClient (SDBM_CLIENT_PARAMS *client_params,
        SDBM_CLIENT_HANDLE *handle)
{
    STATUS status = ERROR;
    USHORT client_index  = 1;

    LOCK_CLIENTDB;

    if ((client_params == NULL) || (handle == NULL))
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "SDBMINIT_AddClient: ", "Invalid Parameter"));
        return status;
    }

    if (!IsClientRegistered(client_params))
    {
        /* Get free client_index from list */
        while ((f_sdbm_client_list[client_index].callback != NULL) &&
               (client_index < SDBM_MAX_NUM_CLIENT))
        {
            client_index++;
        }

        /* Register the client */
        if (client_index < SDBM_MAX_NUM_CLIENT)
        {
            f_sdbm_client_list[client_index].callback = client_params->callback;
            APIStrCpy (f_sdbm_client_list[client_index].name,
                client_params->name);
            f_sdbm_client_list[client_index].task_id = OSGetTaskID ();

            *((int*)handle) = client_index;

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "SDBMINIT_AddClient: ", "Client is registered"));
            status = OK;
        }
        else
        {
            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "SDBMINIT_AddClient: ", "ERROR: Max client is registered"));
        }
    }
    else
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMINIT_AddClient: ", "Client is Already registered"));
    }

    UNLOCK_CLIENTDB;

    return status;
}

STATUS SDBMINIT_RemoveClient (SDBM_CLIENT_HANDLE handle)
{
    STATUS status = ERROR;
    USHORT client_index = (USHORT)handle;   /* Typecasting to USHORT because we are storing the value in pointer during adding of the client */

    LOCK_CLIENTDB;

    if ((client_index < SDBM_MAX_NUM_CLIENT))
    {
        f_sdbm_client_list[client_index].callback = NULL;
        memset(f_sdbm_client_list[client_index].name, 0 ,MAX_CLIENT_NAME_LENGTH);
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMINIT_RemoveClient: ",
            "Client is unregistered client_index at[%d]",client_index));
        status = OK;
    }

    UNLOCK_CLIENTDB;

    return status;
}

STATUS SDBMINIT_NotifyClient(SDBM_CLIENT_HANDLE handle, ULONG event,
    void *payload)
{
    USHORT client_index = 0;

    if (event == 0)
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMINIT_NotifyClient: ", "invalid param"));
        return ERROR;
    }

    LOCK_CLIENTDB;

    for (client_index= 0; client_index < SDBM_MAX_NUM_CLIENT; client_index++)
    {
        /*All Client will be notified with payload and handle, so the active client
         * can ignore the updates if that client really don't want */
        if (f_sdbm_client_list[client_index].callback != NULL)
        {
            (*f_sdbm_client_list[client_index].callback)(handle, event, payload);
        }
        else
        {
            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "SDBMINIT_NotifyClient: ", "invalid entry[%d]",client_index));
        }
    }

    UNLOCK_CLIENTDB;

    return OK;
}

void SDBMINIT_GetSdbmLock(void)
{
    SDBMCORE_LockMutex (f_sdbm_mutex_lock);
}

void SDBMINIT_ReleaseSdbmLock(void)
{
    SDBMCORE_UnLockMutex (f_sdbm_mutex_lock);
}

void SDBMINIT_GetShadowDbLock(void)
{
    SDBMCORE_LockMutex (f_sdbm_shadowdb_lock);
}

void SDBMINIT_ReleaseShadowDbLock(void)
{
    SDBMCORE_UnLockMutex (f_sdbm_shadowdb_lock);
}

void SDBMINIT_GetClientDBLock(void)
{
    SDBMCORE_LockMutex (f_sdbm_client_mutex_lock);
}

void SDBMINIT_ReleaseClientDBLock(void)
{
    SDBMCORE_UnLockMutex (f_sdbm_client_mutex_lock);
}

STATUS SDBMINIT_Initialise (void)
{
    STATUS status = OK;

    InitialiseMutex();  /* Initialise all Semaphores    */

    LOCK_SDBM;

    SDBMBATDB_InitGlobals (); /* Initialise the SDBM globals  */
    SDBMONSDB_InitGlobals ();

    UNLOCK_SDBM;

    InitialiseClientList (); /* Initialise the client list       */

    return status;
}


/*******************************************************************************
 *                          Local Function Definitions                         *
 ******************************************************************************/

static BOOLEAN IsClientRegistered (SDBM_CLIENT_PARAMS *client_params)
{
    BOOLEAN is_registered = FALSE;
    USHORT  client_index = 0;

    for (client_index = 0; client_index < SDBM_MAX_NUM_CLIENT; client_index++ )
    {
        if (f_sdbm_client_list[client_index].callback == client_params->callback)
        {
            is_registered = TRUE;
        }
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "IsClientRegistered: ", "handle is_registered:[%d]",is_registered));

    return is_registered;
}

static void InitialiseClientList (void)
{
    USHORT  client_index = 0; /* client_client_index*/

    for (client_index = 0; client_index < SDBM_MAX_NUM_CLIENT; client_index++)
    {
        f_sdbm_client_list[client_index].callback = NULL;
        memset((void*)&f_sdbm_client_list[client_index].name, 0, MAX_CLIENT_NAME_LENGTH);
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "InitialiseClientList: ", "ResetClientList"));
}

static void InitialiseMutex (void)
{
    STATUS status = ERROR;

    /*Initializing the batdb lock */
    status = SDBMCORE_CreateMutexLock (&f_sdbm_client_mutex_lock);
    /* Initializing the clientdb lock */
    status |= SDBMCORE_CreateMutexLock (&f_sdbm_mutex_lock);
    /* Initializing the shadowdb lock */
    status |= SDBMCORE_CreateMutexLock (&f_sdbm_shadowdb_lock);

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "InitialiseMutex: ", "status[%d]",status));
}

