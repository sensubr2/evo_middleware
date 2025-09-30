/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : REF Client
*  File Name        : ref_client_api.c
*  Author           : Logeshkumar D
*  Originated       : 07/02/2017
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

#ifdef IP_REF_SI_CLIENT

#include <stdio.h>
#include <string.h>
#include <diag_log.h>
#include <memman.h>
#include <memman_api.h>
#include <systemstring.h>
#include <systemlocator.h>
#include <systemalarm.h>
#include <system_common.h>
#include <systemutil_thread.h>
#include <systemutil_dlist.h>
#include <systemutil_handle.h>
#include <http_api.h>
#include <http_api_async.h>

#include "ref_client_api.h"
#include "ref_client_statemachine.h"
#include "ref_client_internal.h"
#include "ref_client_req_resp.h"
#include "ref_client_http_comm.h"
#include "ref_client_registration.h"

SYSTEMUTIL_THR_Mutex_t       refInitMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
SYSTEMUTIL_THR_Mutex_t       refMonitorErrMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
DIAG_LOG_uiSegmentId_t       refDiagSegId = 0U;

SYSTEM_STATUS REF_API_Init(void)
{
    SYSTEM_STATUS           status = REF_API_STATUS_OK;
    REF_INIT_Failures_t    initFailure = REF_INIT_FAILURE_UNDEF;
    uint32_t                lInitCounter = 0U;

    REF_FN_ENTRY("REF_API_Init");

    /* Lock the Mutex */
    if (SYSTEMUTIL_THR_MutexLock(&refInitMutex) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("Failed to lock mutex"));
        status = REF_API_STATUS_FAILED;
    }
    else
    {
        REF_GetInitCounter( &lInitCounter );

        if( lInitCounter == 0U)
        {
            /* Initialize Diag */
            if (DIAG_LOG_Init() != DIAG_LOG_STATUS_SUCCESS)
            {
                REF_LOG_ERROR(("DIAG_LOG_Init failed"));
                status = REF_API_STATUS_FAILED;
            }
            else if (DIAG_LOG_RegisterTraceSegment("REFC", (uint32_t)strlen((const char *)"REFC"), NULL, &refDiagSegId) != DIAG_LOG_STATUS_SUCCESS)
            {
                REF_LOG_ERROR(("DIAG_LOG_RegisterTraceSegment failed"));
                initFailure = REF_DIAG_REGISTER_FAILURE;
                status = REF_API_STATUS_FAILED;
            }
            /* Initialize MemMan */
            else if (MEMMAN_API_Init() != MEMMAN_API_STATUS_OK)
            {
                REF_LOG_ERROR(("MEMMAN_API_Init failed"));
                initFailure = REF_MEMMAN_INIT_FAILURE;
                status = REF_API_STATUS_FAILED;
            }
            /* Initialize SystemString */
            else if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
            {
                REF_LOG_ERROR(("SYSTEMSTRING_Init failed"));
                initFailure = REF_SYSTEMSTRING_INIT_FAILURE;
                status = REF_API_STATUS_FAILED;
            }
            /* Initialize SystemLocator */
            else if (SYSTEMLOCATOR_Init() != SYSTEMLOCATOR_STATUS_OK)
            {
                REF_LOG_ERROR(("SYSTEMLOCATOR_Init failed"));
                initFailure = REF_SYSTEMLOCATOR_INIT_FAILURE;
                status = REF_API_STATUS_FAILED;
            }
            /* Initialize REF memory pool */
            else if (REF_MemoryPoolInit() != REF_API_STATUS_OK)
            {
                REF_LOG_ERROR(("REF_MemoryPoolInit failed"));
                initFailure = REF_MEMORYPOOL_INIT_FAILURE;
                status = REF_API_STATUS_FAILED;
            }
            /* Initialize REF internal structures */
            else if (REF_DataStrucInit() != REF_API_STATUS_OK)
            {
                REF_LOG_ERROR(("REF_DataStrucInit failed"));
                initFailure = REF_DATASTRUCTURE_INIT_FAILURE;
                status = REF_API_STATUS_FAILED;
            }
            /* Initialize HTTP */
            else if (REF_CommunicationInit() != REF_API_STATUS_OK)
            {
                REF_LOG_ERROR(("REF_CommunicationInit failed"));
                initFailure = REF_COMMUNICATION_INIT_FAILURE;
                status = REF_API_STATUS_FAILED;
            }
            else
            {
                /*To keep MISRA happy */
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexInit(&refMonitorErrMutex,NULL,refSysUtilCtx))
            {
                REF_LOG_ERROR(("Monitor Err Mutex creation Failed"));
            }
            REF_IncrementInitCounter();
        }
        else
        {
            if (REF_HandleInitFailure(initFailure) != REF_API_STATUS_OK)
            {
                REF_LOG_ERROR(("REF_HandleInitFailure failed"));
                status = REF_API_STATUS_FAILED;
            }
        }

        /* Unlock the Mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&refInitMutex) != SYSTEMUTIL_STATUS_OK)
        {
            REF_LOG_ERROR(("Failed to unlock mutex"));
            status = REF_API_STATUS_FAILED;
        }
    }

    return status;
}

SYSTEM_STATUS REF_API_Terminate(void)
{
    SYSTEM_STATUS status = REF_API_STATUS_OK;
    uint32_t      lInitCounter = 0U;

    REF_FN_ENTRY("REF_API_Terminate");

    /* Lock the Mutex */
    if (SYSTEMUTIL_THR_MutexLock(&refInitMutex) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("Failed to lock mutex"));
        status = REF_API_STATUS_FAILED;
    }
    else
    {
        status = REF_DecrementInitCounter( &lInitCounter );

        if( REF_API_STATUS_OK == status )
        {

            if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexDestroy(&refMonitorErrMutex))
            {
                REF_LOG_ERROR(("Monitor Err Mutex destroy Failed"));
            }

            if( lInitCounter == 0U )
            {
                /* Terminate HTTP */
                if (REF_CommunicationTerm() != REF_API_STATUS_OK)
                {
                    REF_LOG_ERROR(("REF_CommunicationTerm failed"));
                    status = REF_API_STATUS_FAILED;
                }
                /* Terminate REF internal structures */
                else if (REF_DataStrucTerm() != REF_API_STATUS_OK)
                {
                    REF_LOG_ERROR(("REF_DataStrucTerm failed"));
                    status = REF_API_STATUS_FAILED;
                }
                /* Terminate REF memory pool */
                else if (REF_MemoryPoolDestroy() != REF_API_STATUS_OK)
                {
                    REF_LOG_ERROR(("REF_MemoryPoolDestroy failed"));
                    status = REF_API_STATUS_FAILED;
                }
                /* Terminate SystemLocator */
                else if (SYSTEMLOCATOR_Term() != SYSTEMLOCATOR_STATUS_OK)
                {
                    REF_LOG_ERROR(("SYSTEMLOCATOR_Term failed"));
                    status = REF_API_STATUS_FAILED;
                }
                /* Terminate SystemString */
                else if (SYSTEMSTRING_Term() != SYSTEMSTRING_STATUS_OK)
                {
                    REF_LOG_ERROR(("SYSTEMSTRING_Term failed"));
                    status = REF_API_STATUS_FAILED;
                }
                /* Terminate MemMan */
                else if (MEMMAN_API_Term() != MEMMAN_API_STATUS_OK)
                {
                    REF_LOG_ERROR(("MEMMAN_API_Term failed"));
                    status = REF_API_STATUS_FAILED;
                }
                /* Terminate Diag */
                else if (DIAG_LOG_UnregisterTraceSegment(refDiagSegId) != DIAG_LOG_STATUS_SUCCESS)
                {
                    REF_LOG_ERROR(("DIAG_LOG_UnregisterTraceSegment failed"));
                    status = REF_API_STATUS_FAILED;
                }
                else if (DIAG_LOG_Term() != DIAG_LOG_STATUS_SUCCESS)
                {
                    REF_LOG_ERROR(("DIAG_LOG_Term failed"));
                    status = REF_API_STATUS_FAILED;
                }
                else
                {
                    REF_LOG_INFO(("REF_API_Terminate Success"));
                }
            }
        }
        else
        {
            REF_LOG_ERROR(("REF not initialised"));
            status = REF_API_STATUS_FAILED;
        }

        /* Unlock the Mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&refInitMutex) != SYSTEMUTIL_STATUS_OK)
        {
            REF_LOG_ERROR(("Failed to unlock mutex"));
            status = REF_API_STATUS_FAILED;
        }
    }

    return status;
}

SYSTEM_STATUS REF_API_Register_Client(char *component_name,
                                       REF_API_Client_Handle *client_handle)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_API_Register_Client");

    if ((component_name == NULL) || (client_handle == NULL))
    {
        REF_LOG_ERROR(("Invalid parameters passed"));
        status = REF_API_STATUS_INVALID_PARAMETER;
    }
    else if (REF_API_STATUS_OK != (status = REF_AddClient((uint8_t *)component_name, client_handle, 0U)))
    {
        REF_LOG_ERROR(("REF_AddClient failed"));
    }
    else
    {
        REF_LOG_INFO(("Client %s successfully registered; clientHandle = 0x%x", component_name, *client_handle));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS REF_API_UnRegister_Client(REF_API_Client_Handle clientHandle)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_API_UnRegister_Client");

    if (REF_IsClientRegistered(clientHandle) == false)
    {
        REF_LOG_ERROR(("Client is not registered"));
    }
    else if (REF_RemoveClient(clientHandle) != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("REF_RemoveClient failed"));
    }
    else
    {
        REF_LOG_INFO(("Client 0x%x successfully unregistered", clientHandle));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS REF_API_Create_RequestHandle(REF_API_Client_Handle client_handle,
                                            REF_API_Request_Handle *request_handle)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_API_Create_RequestHandle");

    if (request_handle == NULL)
    {
        REF_LOG_ERROR(("Invalid parameters passed"));
        status = REF_API_STATUS_INVALID_PARAMETER;
    }
    else if(REF_CreateRequestHandle(client_handle, request_handle) != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("REF_CreateRequestHandle failed"));
    }
    else
    {
        REF_LOG_INFO(("request_handle %0x successfully created", *request_handle));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS REF_API_Configure_Request(REF_API_Request_Handle request_handle,
                                         void * configPropValue)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;
    REF_FN_ENTRY("REF_API_Configure_Request");

    if (configPropValue == NULL)
    {
        REF_LOG_ERROR(("Invalid parameters passed"));
        status = REF_API_STATUS_INVALID_PARAMETER;
    }
    else if(REF_API_STATUS_OK != REF_ConfigureRequest(request_handle, configPropValue))
    {
        REF_LOG_ERROR(("REF_API_Configure_Request failed"));
    }
    else
    {
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;

}



SYSTEM_STATUS REF_API_Perform_Request(REF_API_Request_Handle request_handle)
{

    SYSTEM_STATUS                   status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_API_Perform_Request");

    if(REF_API_STATUS_OK != REF_Perform_Request(request_handle))
    {
        REF_LOG_ERROR(("REF_API_Perform_Request Failed"));
    }
    else
    {
        status = REF_API_STATUS_OK;
    }
    REF_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS REF_API_Destroy_Request(REF_API_Request_Handle request_handle)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;
    REF_STATE prevState = REF_STATE_INVALID;

    REF_FN_ENTRY("REF_API_Destroy_Request");

    if(REF_API_STATUS_OK == attempt_to_state_Change(request_handle,
                                                     NULL,
                                                     REF_EVENT_INITIATE_DESTROY,
                                                     &prevState))
    {

/* Here we also call HTTP Cancel, which produce the CANCEL_DOWNLOADED Event to AsyncV2
   where we will destroy the HTTP Chunks */
/* It may also happen that the HTTP Module has already given the FINAL Notification.
   Which still in our Response Queue and not processed yet, in which case the state will
   not have been moved to PROCESS_DATA although HTTP has completed. In this case, calling
   HTTP Cance below will fail and we need to ignore. We are also destroying the requestData below
   which could have caused a problem during parsing as we make references to reqDataInfo, but
   since we also make a state check there when actually processing the pending HTTP COMPLETE event
   we are safe. */

/* CAUTION : In all states below PROCESS_DATA, reference to request data
   should not be made when this is happening */
        if(prevState < REF_STATE_PROCESS_DATA)
        {
            if(REF_API_STATUS_OK != REF_DestroyRequest(request_handle))
            {
                REF_LOG_ERROR(("REF_DestroyRequest failed"));
            }
        }
        else
        {
/*  We still need to maintain a reference to this request as its data will probably
    be used from the REF respnse thread context while parsing */
/*  We will be destroying the request after parsing */
            REF_LOG_WARN(("not destroyed now, request in parsing state. will be deleted from REF thread"));
        }

        status = REF_API_STATUS_OK;
    }
    else
    {
/* This can never happen as State Machine will always allow Destroy no matter the current state */
        REF_LOG_ERROR(("Can not destroy. Unknown Error"));
        status = REF_API_STATUS_FAILED;
    }

    REF_FN_EXIT(status);
    return status;

}

#endif /* IP_REF_SI_CLIENT */

