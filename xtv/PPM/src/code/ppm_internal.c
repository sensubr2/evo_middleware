/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    : Internal interfaces Implementation
*  File Name           : ppm_internal.c
*  Author              : Dilip Kumar
*  Originated          :
*
*  Description         : Implementation of PPM Internal interfaces.
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/


#include <stddef.h>

/* cmcf, for logging */
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemalarm.h"
#include "diag_log.h"

/* API includes */
#include "apippm.h"

/* Internal Includes */
#include "ppm_internal.h"
#include "ppm_mem.h"
#include "ppm_task.h"
#include "ppm_util.h"
#include "ppm_timer.h"
#include "ppm_request.h"
#include "ppm_agents.h"
#include "ppm_log.h"

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

DIAG_LOG_uiSegmentId_t g_ppm_diag_segId = INVALID_COMP_ID;

/* Function Definitions */
/******************************************************************************
*  Function Name : PPM_Initialise
******************************************************************************/
/*!
*  \brief         This API Initialize PPM Component. This should be
*                 called before any call made to the PPM Component.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_API_STATUS_OK - successful
*                 PPM_API_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_API_STATUS PPM_Initialise(void)
{
    PPM_API_STATUS api_status = PPM_API_STATUS_NOT_OK;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sysutil_status;

    PPM_DECLARE_FUNCTION(("PPM_Initialise"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if (DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Init())
        {
            PPM_LOG_ERROR(("SYSTEMUTIL_THR_Init failed err_val = 0x%x",sysutil_status));
        }
        else if (DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_RegisterTraceSegment(PPM_DIAG_SEGMENT_NAME,
                                                                       PPM_DIAG_SEGMENT_NAME_LEN,
                                                                       NULL,
                                                                       &g_ppm_diag_segId))
        {
            PPM_LOG_ERROR(("SYSTEMUTIL_THR_Init failed err_val = 0x%x",sysutil_status));
        }


        /*SYSTEMUTIL THR init*/
        sysutil_status = SYSTEMUTIL_THR_Init();
        if (SYSTEMUTIL_STATUS_OK != sysutil_status)
        {
            PPM_LOG_ERROR(("SYSTEMUTIL_THR_Init failed err_val = 0x%x",sysutil_status));
            break;
        }

        /* Initialize memory manager */
        int_status = PPM_MemInit();
        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("PPM_MemInit failed"));
            api_status = PPM_API_STATUS_NOT_ENOUGH_MEMORY;
            break;
        }

        /* Reset PPM Clients and requests */
        PPM_ResetClients();
        PPM_ResetRequests();

        int_status = PPM_UTIL_CreateMutex();
        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Create Mutex failed"));
            break;
        }

        /* Create PPM Queue */
        int_status = PPM_CreateQueue();
        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Queue Creation failed"));
            api_status = PPM_API_STATUS_NOT_ENOUGH_MEMORY;
            break;
        }

        /* Start PPM Task */
        int_status = PPM_CreateTask();
        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Task Creation failed"));
            break;
        }

        api_status = PPM_API_STATUS_OK;

    }while(0);

    PPM_LOG_FN_EXIT(api_status);
    return api_status;
}

/******************************************************************************
*  Function Name : PPM_Initialise
******************************************************************************/
/*!
*  \brief         This API Initialize PPM Component. This should be
*                 called before any call made to the PPM Component.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_API_STATUS_OK - successful
*                 PPM_API_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_API_STATUS PPM_Terminate(void)
{
    PPM_API_STATUS api_status = PPM_API_STATUS_NOT_OK;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sysutil_status;

    PPM_DECLARE_FUNCTION(("PPM_Terminate"));
    PPM_LOG_FN_ENTRY();

    do
    {
        sysutil_status = DIAG_LOG_UnregisterTraceSegment(g_ppm_diag_segId);
        if (DIAG_LOG_STATUS_SUCCESS != sysutil_status)
        {
            break;
        }

        sysutil_status = DIAG_LOG_Term();
        if (DIAG_LOG_STATUS_SUCCESS != sysutil_status)
        {
            break;
        }

        /*SYSTEMUTIL THR init*/
        sysutil_status = SYSTEMUTIL_THR_Term();
        if (SYSTEMUTIL_STATUS_OK != sysutil_status)
        {
            PPM_LOG_ERROR(("SYSTEMUTIL_THR_Term failed Error = 0x%x",
                           sysutil_status));
            break;
        }

        /* Initialize memory manager */
        int_status = PPM_MemTerm();
        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("PPM_MemTerm failed"));
            api_status = PPM_API_STATUS_NOT_OK;
            break;
        }

        /* Reset PPM Clients and requests */
        PPM_ResetClients();
        PPM_ResetRequests();

        int_status = PPM_UTIL_DestroyMutex();
        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Destroy Mutex failed"));
            break;
        }

        /* Create PPM Queue */
        int_status = PPM_DestroyQueue();
        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("PPM Queue Destroy failed"));
            api_status = PPM_API_STATUS_NOT_OK;
            break;
        }

        /* Start PPM Task */
        int_status = PPM_DestroyTask();
        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("PPM Task Destroy failed"));
            break;
        }

        /* Initialise PPM internals */
        int_status = PPM_TerminateAgents();
        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Agent termination failed"));
            break;
        }

        api_status = PPM_API_STATUS_OK;

    }while(0);

    PPM_LOG_FN_EXIT(api_status);
    return api_status;

}

/******************************************************************************
*
*  Function Name : PPM_GetAPIStatus
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK         - Success
*                 PPM_INT_STATUS_NOT_OK     - Failure
*
******************************************************************************/
PPM_API_STATUS PPM_GetAPIStatus(PPM_INT_STATUS int_status)
{
    PPM_API_STATUS api_status = PPM_API_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_GetAPIStatus"));
    PPM_LOG_FN_ENTRY();

    PPM_LOG_INFO(("int_status = [%d]", int_status));


    switch (int_status)
    {
        case PPM_INT_STATUS_OK:
            api_status = PPM_API_STATUS_OK;
     break;


        case PPM_INT_STATUS_NOT_OK:
            api_status = PPM_API_STATUS_NOT_OK;
        break;

        case PPM_INT_STATUS_INVALID_PARAMETER:
            api_status = PPM_API_STATUS_INVALID_PARAMETER;
        break;

        case PPM_INT_STATUS_FEATURE_NOT_SUPPORTED:
            api_status = PPM_API_STATUS_FEATURE_NOT_SUPPORTED;
        break;

        case PPM_INT_STATUS_INVALID_HANDLE:
            api_status = PPM_API_STATUS_INVALID_HANDLE;
        break;

        case PPM_INT_STATUS_LISTENER_IS_NOT_REGISTERED:
            api_status = PPM_API_STATUS_LISTENER_IS_NOT_REGISTERED;
        break;

        case PPM_INT_STATUS_RESOURCE_CREATION_FAILED:
            api_status = PPM_API_STATUS_RESOURCE_CREATION_FAILED;
        break;

        case PPM_INT_STATUS_NOT_ALLOWED_DURING_EXECUTION:
            api_status = PPM_API_STATUS_NOT_ALLOWED_DURING_EXECUTION;
        break;

        case PPM_INT_STATUS_EXCEEDING_MAX_NUMBER_OF_CLIENTS:
            api_status = PPM_API_STATUS_EXCEEDING_MAX_NUMBER_OF_CLIENTS;
        break;

        case PPM_INT_STATUS_UNINTIALIZED:
            api_status = PPM_API_STATUS_UNINTIALIZED;
        break;

        case PPM_INT_STATUS_ALREADY_INTIALIZED:
            api_status = PPM_API_STATUS_ALREADY_INTIALIZED;
        break;

        case PPM_INT_STATUS_NOT_ENOUGH_MEMORY:
            api_status = PPM_API_STATUS_NOT_ENOUGH_MEMORY;
        break;

        case PPM_INT_STATUS_BOOKING_FAILED:
            api_status = PPM_API_STATUS_NOT_OK;
        break;

        case PPM_INT_STATUS_ALREADY_BOOKED:
            api_status = PPM_API_REQUEST_STATUS_ALREADY_BOOKED;
        break;

        case PPM_INT_STATUS_MAXIMUM_BOOKINGS:
            api_status = PPM_API_REQUEST_STATUS_MAXIMUM_BOOKINGS;
        break;

        case PPM_INT_STATUS_MAXIMUM_COLLECTION_BOOKINGS:
            api_status = PPM_API_REQUEST_STATUS_MAXIMUM_COLLECTION_BOOKINGS;
        break;

        case PPM_INT_STATUS_SYSTEM_TIME_NOT_AVAILABLE:
            api_status = PPM_API_REQUEST_STATUS_SYSTEM_TIME_NOT_AVAILABLE;
        break;

        case PPM_INT_STATUS_NO_PVR_SUBSCRIPTION:
            api_status = PPM_API_REQUEST_STATUS_NO_PVR_SUBSCRIPTION;
        break;

        case PPM_INT_STATUS_PVR_NOT_READY:
            api_status = PPM_API_REQUEST_STATUS_PVR_NOT_READY;
        break;

        case PPM_INT_STATUS_CARD_NOT_PRESENT:
            api_status = PPM_API_REQUEST_STATUS_CARD_NOT_PRESENT;
        break;

        case PPM_INT_STATUS_CARD_NOT_PAIRED:
            api_status = PPM_API_REQUEST_STATUS_CARD_NOT_PAIRED;
        break;

        case PPM_INT_STATUS_RESOURCE_CONFLICT:
            api_status = PPM_API_REQUEST_STATUS_RESOURCE_CONFLICT;
        break;

        case PPM_INT_STATUS_CHANNEL_NOT_AUTHORIZED:
            api_status = PPM_API_REQUEST_STATUS_CHANNEL_NOT_AUTHORIZED;
        break;

        case PPM_INT_STATUS_RECORDING_NOT_AUTHORIZED:
            api_status = PPM_API_REQUEST_STATUS_RECORDING_NOT_AUTHORIZED;
        break;

        case PPM_INT_STATUS_NO_SERVICE_SUBSCRIPTION:
            api_status = PPM_API_REQUEST_STATUS_NO_SERVICE_SUBSCRIPTION;
        break;

        case PPM_INT_STATUS_INVALID_TARGET:
                api_status = PPM_API_STATUS_NOT_OK;
        break;

        case PPM_INT_STATUS_INVALID_REQUEST_PARAMETER:
            api_status = PPM_API_REQUEST_STATUS_INVALID_REQUEST_PARAMETER;
        break;

        case PPM_INT_STATUS_MAXIMUM_SESSIONS:
            api_status = PPM_API_REQUEST_STATUS_MAXIMUM_SESSIONS;
         break;

        case PPM_INT_STATUS_COMMUNICATION_ERROR:
            api_status = PPM_API_REQUEST_STATUS_COMMUNICATION_ERROR;
        break;

        case PPM_INT_STATUS_INTERNAL_SERVER_ERROR:
            api_status = PPM_API_REQUEST_STATUS_INTERNAL_SERVER_ERROR;
        break;

        case PPM_INT_STATUS_NOT_IMPLEMENTED:
            api_status = PPM_API_REQUEST_STATUS_NOT_IMPLEMENTED;
        break;

        case PPM_INT_STATUS_SERVICE_UNAVAILABLE:
            api_status = PPM_API_REQUEST_STATUS_SERVICE_UNAVAILABLE;
        break;

        case PPM_INT_STATUS_NOT_AUTHORIZED:
            api_status = PPM_API_REQUEST_STATUS_NOT_AUTHORIZED;
        break;

        case PPM_INT_STATUS_BOOKING_NOT_AUTHORIZED:
            api_status = PPM_API_REQUEST_STATUS_BOOKING_NOT_AUTHORIZED;
        break;

        case PPM_INT_STATUS_DISK_SPACE_CONFLICT_DETECTED:
            api_status = PPM_API_REQUEST_STATUS_DISK_SPACE_CONFLICT_DETECTED;
        break;

        case PPM_INT_STATUS_TUNER_CONFLICT_DETECTED:
            api_status = PPM_API_REQUEST_STATUS_TUNER_CONFLICT_DETECTED;
        break;

        case PPM_INT_STATUS_PVR_CONFLICTS:
            api_status = PPM_API_REQUEST_STATUS_PVR_CONFLICTS;
        break;

        case PPM_INT_STATUS_PRIVACY_CHECK_FAILED:
            api_status = PPM_API_REQUEST_STATUS_PRIVACY_CHECK_FAILED;
        break;

        case PPM_INT_STATUS_FORBIDDEN:
            api_status = PPM_API_REQUEST_STATUS_FORBIDDEN;
        break;

        case PPM_INT_STATUS_OBJECT_ID_DOES_NOT_EXIST:
            api_status = PPM_API_REQUEST_STATUS_OBJECT_ID_DOES_NOT_EXIST;
        break;

        case PPM_INT_STATUS_RESOURCE_DOES_NOT_EXIST:
            api_status = PPM_API_REQUEST_STATUS_RESOURCE_DOES_NOT_EXIST;
        break;

        case PPM_INT_STATUS_INVALID_HEADER:
            api_status = PPM_API_REQUEST_STATUS_INVALID_HEADER;
        break;

        case PPM_INT_STATUS_TRANSACTION_TIMEOUT:
            api_status = PPM_API_REQUEST_STATUS_TRANSACTION_TIMEOUT;
        break;

        case PPM_INT_STATUS_METADATA_MISSING:
            api_status = PPM_API_REQUEST_STATUS_METADATA_MISSING;
        break;

        case PPM_INT_STATUS_BAD_REQUEST:
            api_status = PPM_API_REQUEST_STATUS_BAD_REQUEST;
        break;

        case PPM_INT_STATUS_INVALID_CONTENT:
            api_status = PPM_API_REQUEST_STATUS_INVALID_CONTENT;
        break;

        /* This is an PPM Internal status, should not be mapped to PPM API status */
        case PPM_INT_STATUS_DEFER_EXEC_RESPONSE:
            api_status = PPM_API_STATUS_NOT_OK;
        break;

        default:
            api_status = PPM_API_STATUS_NOT_OK;
        break;
     break;

    }

    PPM_LOG_RETURN(("api_status = [%d]", api_status));
    return (api_status);
}

