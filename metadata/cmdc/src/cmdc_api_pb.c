/*

   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#include <stdio.h>
#include <string.h>
#include <diag_log.h>
#include <memman.h>
#include <memman_api.h>
#include <systemstring.h>
#include <http_api.h>
#include <systemutil_thread.h>

#include "cmdc_api_pb.h"
#include "cmdc_common_struct_pb.h"
#include "cmdc_internal.h"
#include "cmdc_stringtoval.h"
#include "cmdc_request.h"
#include "cmdc_communication.h"
#include "cmdc_clientRegistration.h"

#include "cmdc_request.h"
#include "cmdc_parambag.h"
#include "cmdc_rcm.h"
#include "cmdc_idman_pcm.h"
#include "cmdc_response_pb_buffer.h"
#include "cmdc_response_pb_helpers.h"
#include "cmdc_response_pb.h"
#include "cmdc_req_perf.h"
#include "cmdc_response_property.h"

/*!
 * @brief
 * this global variable should be used to configure status of CMDC availability
 */
CMDC_API_Context_t                  g_cmdcContext = {NULL,NULL,0U,0U,NULL,NULL,NULL,NULL};

Cmdc_Default_Media_Resolution_t g_default_media_resolution[CMDC_API_PB_MEDIA_TYPE_LAST];

extern MEMMAN_API_MemoryPoolHandle  *cmdcMemPoolHandle;
extern Initialize_Request           g_intializeReqArr[CMDC_API_RETRIEVAL_TYPE_LAST];
extern SYSTEMUTIL_CTX_Context       cmdcSysUtilCtx;
extern SYSTEMUTIL_THR_Mutex_t       g_cmdcGlobalVariableMutex;
void CMDC_getCurrentState(CMDC_API_AvailabilityStatus_t *value);
void CMDCHealthStatusResponseListnerCb(CMDC_API_Notify_Response_t *response);
CMDC_API_CMDCHealthStatusCb f_cmdcHealthStatusCb = NULL;

/********************************/
SYSTEM_STATUS CMDC_API_PB_Init(void)
{
    SYSTEM_STATUS           status          = CMDC_API_STATUS_OK;
    CMDC_INIT_Failures_t    initFailure     = CMDC_INIT_FAILURE_UNDEF;
    uint32_t                lInitCounter = 0U;

    CMDC_FN_ENTRY("CMDC_API_PB_Init");

#ifdef EVOLUTION_CMCF_MUTEX_INIT_USED
/* Run time initialization leads to multiple inits of this Mutex as this API can be called Multiple times */
/* So initialing them statically once using SYSTEMUTIL_THR_MUTEX_INITIALIZER at the time of declaration */
/* Note : This cannot be supported on HDI */
#if 0
    /* evolution: check whether mutex is initialized or not */
    if(cmdcInitMutex.os_event == 0)
    {
        SYSTEMUTIL_THR_MutexInit(&cmdcInitMutex, NULL, NULL);
    }
#endif
#endif
    /* Lock the Mutex */
    if (SYSTEMUTIL_THR_MutexLock(&cmdcInitMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock mutex"));
        status = CMDC_API_STATUS_FAILED;
    }
    else
    {
        CMDC_GetPbInitCounter( &lInitCounter );

        if( lInitCounter == 0U )
        {
            /* struct_pb_value = CMDC_GetStructOrPropertyBagValue(); */
            /* To secure that the CMDC_API_Init() called shouldn't be reinitializing the library */

            /* Checking if structure base as alreay intilazed - no need to initialize the system libraries */
            if(CMDC_IsInitialized() == false)
            {
                /* Initialize Diag */
                if (DIAG_LOG_Init() != DIAG_LOG_STATUS_SUCCESS)
                {
                    CMDC_LOG_ERROR(("DIAG_LOG_Init failed"));
                    status = CMDC_API_STATUS_FAILED;
                }
                else if (DIAG_LOG_RegisterTraceSegment("CMDC", (uint32_t)strlen((const char *)"CMDC"), NULL, &cmdcDiagSegId) != DIAG_LOG_STATUS_SUCCESS)
                {
                    CMDC_LOG_ERROR(("DIAG_LOG_RegisterTraceSegment failed"));
                    initFailure = CMDC_DIAG_REGISTER_FAILURE;
                    status = CMDC_API_STATUS_FAILED;
                }
                /* Initialize MemMan */
                else if (MEMMAN_API_Init() != MEMMAN_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("MEMMAN_API_Init failed"));
                    initFailure = CMDC_MEMMAN_INIT_FAILURE;
                    status = CMDC_API_STATUS_FAILED;
                }
                /* Initialize SystemString */
                else if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMSTRING_Init failed"));
                    initFailure = CMDC_SYSTEMSTRING_INIT_FAILURE;
                    status = CMDC_API_STATUS_FAILED;
                }
                /* Initialize SystemLocator */
                else if (SYSTEMLOCATOR_Init() != SYSTEMLOCATOR_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMLOCATOR_Init failed"));
                    initFailure = CMDC_SYSTEMLOCATOR_INIT_FAILURE;
                    status = CMDC_API_STATUS_FAILED;
                }
                /* Initialize CMDC memory pool */
                else if (Cmdc_MemoryPoolInit() != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("Cmdc_MemoryPoolInit failed"));
                    initFailure = CMDC_MEMORYPOOL_INIT_FAILURE;
                    status = CMDC_API_STATUS_FAILED;
                }
                /* Initialize CMDC internal structures */
                else if (Cmdc_DataStrucInit() != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("Cmdc_DataStrucInit failed"));
                    initFailure = CMDC_DATASTRUCTURE_INIT_FAILURE;
                    status = CMDC_API_STATUS_FAILED;
                }
                /* Initialize HTTP */
                else if (Cmdc_CommunicationInit() != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("Cmdc_CommunicationInit failed"));
                    initFailure = CMDC_COMMUNICATION_INIT_FAILURE;
                    status = CMDC_API_STATUS_FAILED;
                }
                else
                {
                    /* MISRA */
                    CMDC_LOG_INFO(("Initialization successful"));
                }
            }
            if(status != CMDC_API_STATUS_FAILED)
            {

                /* This is to make sure when CMDC_API_Init() is called - the libraies defined above mustn't be impacting */
               /* CMDC_SetStructOrPropertyBagValue( CMDC_INTERNAL_PROPERTY_BAG_ENABLED ); */
                if(CMDC_IDM_Init() != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("CMDC_IDM_Init failed"));
                    status = CMDC_API_STATUS_FAILED;
                }
                else if(CMDC_RCM_Init() != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("CMDC_RCM_Init failed"));
                    status = CMDC_API_STATUS_FAILED;
                }
                else if(CMDC_ResponseMgr_Init() != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("CMDC_ResponseMgr_Init failed"));
                    status = CMDC_API_STATUS_FAILED;
                }
                else if( true == CMDC_IsClientInfoSet() )
                {
                    CMDC_freeStbId();
                    CMDC_freeHouseHoldId();
                }
                else if(CMDC_InitEnumValStringFromConfigFile(CMDC_CONFIG_FILENAME) != CMDC_API_STATUS_OK )
                {
                    CMDC_LOG_ERROR(("CMDC_InitEnumValStringFromConfigFile()  FAILED"));
                }
#if defined (HEADEND_METADATA_CMDC_CMC) || defined (BSKYB_SUPPORT_HEP_WITH_OIG) 
                else if(CMDC_ReadConfigurationFile() != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("CMDC_Read_ConfigurationFile failed"));
                }
#endif
                else
                {
                    CMDC_API_SET_DEVICE_TYPE(NULL);
                    CMDC_API_SET_LOCATION_ID(NULL);
                    CMDC_API_SET_RANDOMIZE_MIN_TIME(0U);
                    CMDC_API_SET_RANDOMIZE_MAX_TIME(0U);
                    CMDC_freeRegionId();
                }
            }
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
#ifdef EVOLUTION_CMCF_MUTEX_INIT_USED
/* Run time initialization leads to multiple inits of this Mutex as this API can be called Multiple times */
/* So initialing them statically once using SYSTEMUTIL_THR_MUTEX_INITIALIZER at the time of declaration */
/* Note : This cannot be supported on HDI */
    #if 0
            /* evolution: check whether mutex is initialized or not */
            if(cmdcMonitorErrMutex.os_event == 0)
            {
                if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexInit(&cmdcMonitorErrMutex,NULL,cmdcSysUtilCtx))
                {
                    CMDC_LOG_ERROR(("Monitor Err Mutex creation Failed"));
                }
            }
    #endif
#else/*FUSION Case*/
            if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexInit(&cmdcMonitorErrMutex,NULL,cmdcSysUtilCtx))
            {
                CMDC_LOG_ERROR(("Monitor Err Mutex creation Failed"));
            }
#endif
            CMDC_IncrementPbInitCounter();
        }
        else
        {
            if (Cmdc_HandleInitFailure(initFailure) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_HandleInitFailure failed"));
                status = CMDC_API_STATUS_FAILED;
            }
        }

        /* Unlock the Mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&cmdcInitMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to unlock mutex"));
            status = CMDC_API_STATUS_FAILED;
        }
    }

    return status;
}

SYSTEM_STATUS CMDC_API_PB_Terminate(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_OK;
    uint32_t      lInitCounter = 0U;

    CMDC_FN_ENTRY("CMDC_API_PB_Terminate");

    /* Lock the Mutex */
    if (SYSTEMUTIL_THR_MutexLock(&cmdcInitMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock mutex"));
        status = CMDC_API_STATUS_FAILED;
    }
    else
    {

        status = CMDC_DecrementPbInitCounter( &lInitCounter );

        if( CMDC_API_STATUS_OK == status )
        {

            if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexDestroy(&cmdcMonitorErrMutex))
            {
                CMDC_LOG_ERROR(("Monitor Err Mutex destroy Failed"));
            }

            if( lInitCounter == 0U )
            {
                CMDC_FreeCmdcServerLocation();
                CMDC_FreeCmdcCookieList();
                CMDC_API_SET_DEVICE_TYPE(NULL);
                CMDC_API_SET_LOCATION_ID(NULL);
                g_cmdcContext.g_randomizeMinTime = 0U;
                g_cmdcContext.g_randomizeMaxTime = 0U;
                /*resetting the global variables*/
                CMDC_freeRegionId();
                CMDC_freeCatalogueId();
                CMDC_FreeOfferIdList();
                CMDC_resetCountryCode();
                CMDC_freeDeviceVersion();
                /* Terminating RCM */
                if (CMDC_RCM_Terminate() != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("CMDC_RCM_Terminate failed"));
                    status = CMDC_API_STATUS_FAILED;
                }

                if (CMDC_IDM_Terminate() != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("CMDC_IDM_Terminate failed"));
                    status = CMDC_API_STATUS_FAILED;
                }
                /* Terminating ResponseMgr */
                if(CMDC_ResponseMgr_Terminate() != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("CMDC_ResponseMgr_Terminate failed"));
                    status = CMDC_API_STATUS_FAILED;
                }
                /* Terminate HTTP */
                /* yat:Checking the structure base is available - if at all */
                if(CMDC_IsInitialized() == false)
                {
                    if (Cmdc_CommunicationTerm() != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Cmdc_CommunicationTerm failed"));
                        status = CMDC_API_STATUS_FAILED;
                    }
                    /* Terminate CMDC internal structures */
                    else if (Cmdc_DataStrucTerm() != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Cmdc_DataStrucTerm failed"));
                        status = CMDC_API_STATUS_FAILED;
                    }
                    /* Terminate CMDC memory pool */
                    else if (Cmdc_MemoryPoolDestroy() != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Cmdc_MemoryPoolDestroy failed"));
                        status = CMDC_API_STATUS_FAILED;
                    }
                    /* Terminate SystemLocator */
                    else if (SYSTEMLOCATOR_Term() != SYSTEMLOCATOR_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("SYSTEMLOCATOR_Term failed"));
                        status = CMDC_API_STATUS_FAILED;
                    }
                    /* Terminate SystemString */
                    else if (SYSTEMSTRING_Term() != SYSTEMSTRING_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("SYSTEMSTRING_Term failed"));
                        status = CMDC_API_STATUS_FAILED;
                    }
                    /* Terminate MemMan */
                    else if (MEMMAN_API_Term() != MEMMAN_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("MEMMAN_API_Term failed"));
                        status = CMDC_API_STATUS_FAILED;
                    }
                    /* Terminate Diag */
                    else if (DIAG_LOG_UnregisterTraceSegment(cmdcDiagSegId) != DIAG_LOG_STATUS_SUCCESS)
                    {
                        CMDC_LOG_ERROR(("DIAG_LOG_UnregisterTraceSegment failed"));
                        status = CMDC_API_STATUS_FAILED;
                    }
                    else if (DIAG_LOG_Term() != DIAG_LOG_STATUS_SUCCESS)
                    {
                        CMDC_LOG_ERROR(("DIAG_LOG_Term failed"));
                        status = CMDC_API_STATUS_FAILED;
                    }
                    else
                    {
                        status = CMDC_API_STATUS_OK;
                    }
                }
            }
        }
        else
        {
            CMDC_LOG_ERROR(("CMDC not initialised"));
            status = CMDC_API_STATUS_FAILED;
        }

        /* Unlock the Mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&cmdcInitMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to unlock mutex"));
            status = CMDC_API_STATUS_FAILED;
        }
    }

    return status;
}

SYSTEM_STATUS CMDC_API_PB_SetServerLocation(SYSTEMSTRING_Handle location)
{
    SYSTEM_STATUS   lStatus                = CMDC_API_STATUS_FAILED;
    uint8_t         *lCmdcServerLocation = NULL;

    CMDC_FN_ENTRY("CMDC_API_PB_SetServerLocation");

    if (location == SYSTEMSTRING_NULL_HANDLE)
    {
        CMDC_LOG_ERROR(("Invalid parameter passed"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if (Cmdc_GetStringFromHandle(location, &lCmdcServerLocation) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed"));
    }
    else
    {
        CMDC_LOG_INFO(("CMDC server location string before finding the security scheme = %s", lCmdcServerLocation));
        CMDC_setCmdcServerLocation(lCmdcServerLocation);
        CMDC_Reset_Host_Server_And_Security_Scheme();
        if(strstr((char *)lCmdcServerLocation, "securityscheme="))
        {
            cmdc_security_scheme_t  sec_scheme = CMDC_SECURITY_SCHEME_UNDEF;
            sec_scheme = CMDC_Get_Security_Scheme(lCmdcServerLocation);
            lStatus = CMDC_Update_Security_Scheme(sec_scheme);
            Cmdc_UpdateSecurityHeader();
        }
        else
        {
            CMDC_LOG_INFO(("Security scheme is not present "));
            lStatus = CMDC_API_STATUS_OK;
        }

        CMDC_FREE(lCmdcServerLocation);
    }
    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS CMDC_API_PB_SetLocalizationInformation(const CMDC_API_PB_Localization_Info_t *localization_info)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_OK;
    uint8_t         *lRegionId = NULL;
    uint32_t        lRegionIdLen = 0U;
    uint8_t         lCatalogueId[CATALOGUE_ID_MAX_LENGTH] = {0U};

    CMDC_FN_ENTRY("CMDC_API_PB_SetLocalizationInformation");

    if (localization_info == NULL)
    {
        CMDC_LOG_ERROR(("Invalid parameter passed"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    else
    {
        if(localization_info->regionID != NULL)
        {
            lRegionIdLen = strlen((char *)localization_info->regionID);

            if(lRegionIdLen > 0U)
            {
                lRegionId = CMDC_MALLOC((lRegionIdLen + 1));
                if(lRegionId != NULL)
                {
                    memset(lRegionId, 0, (size_t)(lRegionIdLen + 1));
                    strncpy((char *)lRegionId, (char *)localization_info->regionID, (size_t)lRegionIdLen);
                    lRegionId[lRegionIdLen] = (uint8_t)'\0';
                }
                else
                {
                    CMDC_LOG_ERROR(("Failed to allocate memory for region Id"));
                    lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                }
            }
            else
            {
                CMDC_LOG_WARN(("regionid seems to be empty string"));
            }
        }
        else
        {
            lRegionId = CMDC_MALLOC(CMDC_REGION_ID_MAX_LEN);
            if(lRegionId != NULL)
            {
                memset(lRegionId, 0, CMDC_REGION_ID_MAX_LEN);
                (void)snprintf((char *)lRegionId, (size_t)(CMDC_REGION_ID_MAX_LEN - 1), "%u~%u~%u~%u",
                                localization_info->country,
                                localization_info->province,
                                localization_info->city,
                                localization_info->network_id);
            }
            else
            {
                CMDC_LOG_ERROR(("Failed to allocate memory for region Id"));
                lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
            }
        }

        CMDC_setNetworkId((uint16_t)localization_info->network_id);

        if(lRegionId != NULL)
        {
            CMDC_LOG_INFO(("Region Id set is %s", lRegionId));
            CMDC_setRegionId(lRegionId);
            CMDC_FREE(lRegionId);
        }

        if(localization_info->catalogue_id != CMDC_API_CATALOG_ID_UNDEFINED)
        {
            (void)snprintf((char *) lCatalogueId, CATALOGUE_ID_MAX_LENGTH, "%u",localization_info->catalogue_id);
            CMDC_setCatalogueId(lCatalogueId);
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS CMDC_API_PB_SetClientInfo(SYSTEMSTRING_Handle stb_id, SYSTEMSTRING_Handle household_id)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    uint8_t       *lStr1  = NULL;
    uint8_t       *lStr2  = NULL;
    uint32_t       strSize = 0U;

    CMDC_FN_ENTRY("CMDC_API_PB_SetClientInfo");

    if(CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    else
    {
        if(stb_id != SYSTEMSTRING_NULL_HANDLE)
        {
            if(Cmdc_GetStringFromHandle(stb_id, &lStr1) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                strSize = strlen((char *)lStr1);
                if(CMDC_API_STATUS_OK != CMDC_EncodeUri((const char *)lStr1,
                                                        (char **)&lStr2))
                {
                    CMDC_LOG_ERROR(("CMDC_EncodeUri failed"));
                }
                else
                {
                    (void)CMDC_setStbId(lStr2);

                    HTTP_API_Free((char *)lStr2);
                }
                CMDC_FREE(lStr1);
            }
        }
        else
        {
            CMDC_LOG_ERROR(("stb_id == SYSTEMSTRING_NULL_HANDLE"));
            lStatus = CMDC_API_STATUS_FAILED;
        }

        if(household_id != SYSTEMSTRING_NULL_HANDLE)
        {
            if(Cmdc_GetStringFromHandle(household_id, &lStr1) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                strSize = strlen((char *)lStr1);
                if(CMDC_API_STATUS_OK != CMDC_EncodeUri((const char *)lStr1,
                                                        (char **)&lStr2))
                {
                    CMDC_LOG_ERROR(("CMDC_EncodeUri failed"));
                }
                else
                {
                    (void)CMDC_setHouseHoldId(lStr2);

                    HTTP_API_Free((char *)lStr2);
                }
                CMDC_FREE(lStr1);
            }
        }
        else
        {
            CMDC_LOG_ERROR(("household_id == SYSTEMSTRING_NULL_HANDLE"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}



/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is Registration of Client with  CMDC client library. Before making any CMDC request client must register.
 *  And the registered handle should be passed to all the CMDC request.
 *
 * @param[in]
 * component_name Name of the component: only used for debugging purposes
 *
 * @param[out]
 * clientHandle The registered Client handle will be returned from CMDC as output parameter
 *
 *
 * @retval CMDC_API_STATUS_OK     if CMDC_API_Register_Client() is successful.
 * @retval CMDC_API_STATUS_FAILED if CMDC_API_Register_Client() is Failed  */


SYSTEM_STATUS CMDC_API_Register_Client(char *component_name,
                                       CMDC_API_Client_Handle *client_handle)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Register_Client");

    if ((component_name == NULL) || (client_handle == NULL))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if (CMDC_API_STATUS_OK != (status = Cmdc_AddClient((uint8_t *)component_name, client_handle, 0U)))
    {
        CMDC_LOG_ERROR(("Cmdc_AddClient failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Client %s successfully registered; clientHandle = 0x%x", component_name, *client_handle));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is DeRegisteration of Client with  CMDC client library.
 *  This will eventually release all the resources associated to the
 *    request_handle, response_handle, propCollectionHandle
 *    - for the client.
 *
 * @param[in]
 *  clientHandle The registered Client handle will be passed as Input Parameter.
 *  @retval CMDC_API_STATUS_OK     if CMDC_API_UnRegisterClient is successful.
 *  @retval CMDC_API_STATUS_FAILED if CMDC_API_UnRegisterClient is Failed

 */

SYSTEM_STATUS CMDC_API_UnRegister_Client(CMDC_API_Client_Handle clientHandle)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_UnRegister_Client");

    if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if (Cmdc_IsClientRegistered(clientHandle) == false)
    {
        CMDC_LOG_ERROR(("Client is not registered"));
    }
    else if (Cmdc_RemoveClient(clientHandle) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_RemoveClient failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Client 0x%x successfully unregistered", clientHandle));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}


/** @cond PUBLIC_API */
/*!
 * @brief
 * This API shall be used when caller needs a property for which there is no ID in cmdc_property.h
 *
 * Given the name of the property and the name of the object that contains it, this function does the following:
 * a.   Where the property already exists, the function shall return the existing ID value.
 * b.   Where the property does not already exist, CMDC client shall create a new ID value and return it.
 *
 * Property ID for unknown property can be created
 * i) while creating the request - if client wants to give list set of (known + unknown) properties in the request
 * ii) while retrieving the response - if client chose to give the request using prop_set / group_id
 *
 *
 * Thus the "new" properties can also be retrieved by ID, like the existing ones.
 * Note that the property ID is not client-specific: any client requesting a given property shall receive
 * the same ID. This also means that the property ID’s are no longer “per client”,
 * so the client ID need not be a parameter to this.
 *
 * @param[in]
 * object_name - Name of the object at any level in the schema
 *               Required level or heirarchy should be given - if the same object is present across several objects.
 * property_name - Name of the property within the object.
 *               This can be NULL, if entire object is required in the response.
 *               Required level or heirarchy should be given - if the same property/object is present across several objects.
 *
 * @param[out]
 * prop_id   - Unique property ID generated for the given object_name and property_name across the schema. Not client specific.
 *        - If requested multiple times for the same object_name and property_name, same (pre-generated) / unique ID will be returned.
 *
 *
 * @retval CMDC_API_STATUS_OK -    if creation of Property Handle is successful.
 * @retval CMDC_API_STATUS_FAILED - if creation of Property Handle is failed - eg., object_name or prop_id is NULL.
 *
 */

SYSTEM_STATUS CMDC_API_Create_PropertyId(const uint8_t *object_name,
                                         const uint8_t *property_name,
                                         uint32_t *prop_id)
{

    CMDC_IDMAN_SchemaElement_t tElement = {0U};
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Create_PropertyId");

    if ((object_name == NULL) || (prop_id == NULL))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else
    {

        if(CMDC_IDM_GetInfoByName((char *)object_name,(char *)property_name,&tElement) == CMDC_API_STATUS_OK)
        {
            if(tElement.uiType == CMDC_IDM_ELEMENT_TYPE_OBJECT)
            {
                *prop_id = ((CMDC_IDMAN_SchemaObj_t *)(tElement.pElement))->uiObjId;
            }
            else if(tElement.uiType == CMDC_IDM_ELEMENT_TYPE_PROPERTY)
            {
                *prop_id = ((CMDC_IDMAN_ObjProperty_t *)(tElement.pElement))->uiPropId;
            }
            else
            {
                /* MISRA */
                CMDC_LOG_INFO(("Property not identified"));
            }

            status = CMDC_API_STATUS_OK;
        }
        else
        {
            CMDC_LOG_ERROR(("CMDC_API_Create_PropertyId failed"));
        }
    }

    CMDC_FN_EXIT(status);
    return status;
}

/** @cond PUBLIC_API */
/*!
 * @brief
 * Create a collection of properties. Each property in this collection can be
 * specified by providing the ID (uint32_t)
 * This could be used to configure and re-configure  per client.
 *
 * @param[in]
 * client_handle - Client's Handle registered with CMDC
 * numpropIDs - Number of Properties in the propIDList
 * propIDList - List of property IDs required in the response.
 *         - This list will contain the list of known and unknown (to CMDC-C) property IDs of the object(s).
 *
 * @param[out]
 * propCollectionHandle - Handle which has the collection of  propIDList
 * CMDC Client will return a valid handle even if properties are found in the pre-defined property_set (group).
 * CMDC Client will return CMDC_API_STATUS_FAILED - if propID does not exist.
 *
 * @retval CMDC_API_STATUS_OK -    if mapping of (atleast one of the properties in) propCollectionHandle  to CMDC Property Set is successful.
 * @retval CMDC_API_STATUS_FAILED - if none of the properties in propCollectionHandle is mapped to CMDC Property Set. */

SYSTEM_STATUS CMDC_API_Create_PropertyCollection(CMDC_API_Client_Handle client_handle,
                                                 uint32_t numpropIDs,
                                                 uint32_t * propIDList,
                                                 CMDC_API_PropertyCollection_Handle *propCollectionHandle )
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Create_PropertyCollection");

    propIDList = propIDList; /* MISRA */

    if ((propIDList == NULL) || (propCollectionHandle == NULL) || (0U == numpropIDs))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if(CMDC_PCM_CreatePropertyCollection(client_handle, numpropIDs, propIDList, propCollectionHandle) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_API_Create_PropertyCollection failed"));
    }
    else
    {
        CMDC_LOG_INFO(("PropertyCollection %x successfully created", *propCollectionHandle));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Destroy CMDC Client Propery Collection
 *
 * @param[in]
 * client_handle - Client's Handle registered with CMDC
 * propCollectionHandle - Property Collection Handle created using property names and property IDs
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_API_DestroyPropertyCollection() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_DestroyPropertyCollection() failed
 */
SYSTEM_STATUS CMDC_API_Destroy_PropertyCollection(CMDC_API_Client_Handle client_handle,
                                                  CMDC_API_PropertyCollection_Handle propCollectionHandle)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Destroy_PropertyCollection");

    if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if(CMDC_PCM_DestroyPropertyCollection(propCollectionHandle) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_API_Destroy_PropertyCollection failed"));
    }
    else
    {
        CMDC_LOG_INFO(("PropertyCollection %x successfully destroyed", propCollectionHandle));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

/** @cond PUBLIC_API */
/*!
 * @brief
 * The  request handle could be used for subsequent configuration or requests. For each request
 * we have to create the request_handle
 *
 * @param[in]
 * client_handle - Client's Handle registered with CMDC
 *
 * @param[out]
 * request_handle - Request handle to be used for performing the CMDC request further
 *
 *
 *
 * @retval CMDC_API_STATUS_OK -    if Creating the request handle is successful.
 * @retval CMDC_API_STATUS_UNAVAILABLE -    if CMDC is unavailable/disabled.
 * @retval CMDC_API_STATUS_FAILED - if Creating the request handle is failed. */

SYSTEM_STATUS CMDC_API_Create_RequestHandle(CMDC_API_Client_Handle client_handle,
                                            CMDC_API_Request_Handle *request_handle)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_API_AvailabilityStatus_t lCmdcCurrentState = CMDC_API_UNAVAILABLE;

    CMDC_FN_ENTRY("CMDC_API_Create_RequestHandle");

    CMDC_getCurrentState(&lCmdcCurrentState);

    if (request_handle == NULL)
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if(CMDC_API_UNAVAILABLE == lCmdcCurrentState)
    {
        CMDC_LOG_ERROR(("CMDC is Unavailable"));
        status = CMDC_API_STATUS_UNAVAILABLE;
    }
    else if(CMDC_RCM_Create_Request_Handle(client_handle, request_handle) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_API_Create_RequestHandle failed"));
    }
    else
    {
        CMDC_LOG_INFO(("request_handle %0x successfully created", *request_handle));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

/** @cond PUBLIC_API */
/*!
 * @brief
 * Configure the request by providing PropCollectionHandle and/or Property Set ID.
 * and Other Params eg., RetrievalType, Callback.
 *
 * 1) This API can be called multiple times for a single request - if caller wants to reuse the same request_handle.
 * 2) To update the config params, caller can query the params set for this request_handle using CMDC_API_Retrieve_Request_Params()
 *   and update only the params whatever caller wanted using this same API.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 * configPropName   - Please refer CMDC_API_Config_Parameter_Name_t.
 * configPropValue - Reference to the structure of CMDC_API_Request_Config_Params_t
 *
 * @param[out]
 *
 *
 *
 * @retval CMDC_API_STATUS_OK -    if configuring the request for the request_handle is successful.
 * @retval CMDC_API_STATUS_FAILED - if configuring is failed due to invalid/NULL values for request_handle or configPropName or configPropValue. */
SYSTEM_STATUS CMDC_API_Configure_Request(CMDC_API_Request_Handle request_handle,
                                         CMDC_API_Config_Parameter_Name_t configPropName,
                                         void * configPropValue)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_FN_ENTRY("CMDC_API_Configure_Request");

    if ((configPropValue == NULL) || (configPropName >= CMDC_API_CONFIG_PARAM_END))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if(CMDC_API_STATUS_OK != CMDC_Configure_Request(request_handle,configPropName,configPropValue))
    {
        CMDC_LOG_ERROR(("CMDC_API_Configure_Request failed"));
    }
    else
    {
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;

}



/** @cond PUBLIC_API */
/*!
 * @brief
 * Retrieve the request config params set by CMDC_API_Request_Configure()
 *
 * 1) If config params are not set, CMDC client will fill up all invalid values for each params
 *
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 * configPropName - currently possible value is CMDC_API_REQUEST_CONFIG_PARAMS.
 *
 * @param[in/out]
 * configPropValue - Reference to the structure of CMDC_API_Request_Config_Params_t
 *
 *
 *
 * @retval CMDC_API_STATUS_OK -    if configuring the request for the request_handle is successful.
 * @retval CMDC_API_STATUS_FAILED - if configuring is failed due to invalid/NULL values for request_handle or configPropName or configPropValue. */

SYSTEM_STATUS CMDC_API_Retrieve_Request_Params(CMDC_API_Request_Handle request_handle,
                                               CMDC_API_Config_Parameter_Name_t configPropName,
                                               void * configPropValue)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Retrieve_Request_Params");

    if ((configPropValue == NULL) || (configPropName >= CMDC_API_CONFIG_PARAM_END))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if(CMDC_RCM_Retrieve_Request_Params(request_handle, configPropName, configPropValue) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_API_Retrieve_Request_Params failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Info for request_handle %x successfully retrieved", request_handle));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

/** @cond PUBLIC_API */
/*!
 * @brief
 * Configure the filter parameters for the request handle.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 * num_filters - Number of filters passed in 'filter_info'
 * filter_info - List of filter params of the type 'CMDC_API_Filter_Params_t' & corresponding filter values
 *            - if the request_handle already holds the Filter_type & value and the same filter type is given again in the next API call:
 *              it'll be overwritten with the given latest value.
 *            - if one of the filter_param is invalid, CMDC Client will ignore and continue with other valid params
 *
 * @param[out]
 *
 *
 * @retval CMDC_API_STATUS_OK -    if Setting the filter parameters is successful.
 * @retval CMDC_API_STATUS_FAILED - if Setting the filter params is failed due to invalid / NULL values for request_handle, filter_params, filter_value, num_filters. */
SYSTEM_STATUS CMDC_API_Set_FilterParams(CMDC_API_Request_Handle request_handle,
                                        uint32_t num_filters,
                                        CMDC_API_Filter_Info_t *filter_info )
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_FN_ENTRY("CMDC_API_Set_FilterParams");

    if ((num_filters == 0U) || (filter_info == NULL))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if(CMDC_API_STATUS_OK != CMDC_Set_FilterParams(request_handle,num_filters,filter_info))
    {
        CMDC_LOG_ERROR(("CMDC_Set_FilterParams failed"));
    }
    else
    {
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

/** @cond PUBLIC_API */
/*!
 * @brief
 * Configure the sort parameters for the request handle.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 * num_sort_criteria - Number of sort parms passed in 'sort_params'
 * sort_info - List of sort params of the type 'CMDC_API_Sort_Parameters_t' & corresponding sort values.
 *            - if the request_handle already holds the Sort_Type & value and the same sort type is given again in the next API call:
 *              it'll be overwritten with the given latest value.
 *            - if one of the sort_param is invalid, CMDC Client will ignore and continue with other valid params
 *
 *
 * @param[out]
 *
 *
 * @retval CMDC_API_STATUS_OK -    if Setting the sort parameters is successful.
 * @retval CMDC_API_STATUS_FAILED - if Setting the sort params is failed due to invalid / NULL values for request_handle, sort_params, sort_value, num_sort_criteria. */


SYSTEM_STATUS CMDC_API_Set_SortParams(CMDC_API_Request_Handle request_handle,
                                      uint32_t num_sort_criteria,
                                      CMDC_API_Sort_Info_t *sort_info )
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Set_SortParams");
    if ((num_sort_criteria == 0U) || (sort_info == NULL))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if(CMDC_API_STATUS_OK != CMDC_Set_SortParams(request_handle,num_sort_criteria,sort_info))
    {
        CMDC_LOG_ERROR(("CMDC_API_Set_SortParams FAILED"));
    }
    else
    {
        status = CMDC_API_STATUS_OK;

    }
    CMDC_FN_EXIT(status);
    return status;
}


/** @cond PUBLIC_API */
/*!
 * @brief
 * Clear the filter parameters (few or All) for the request handle.
 * 1) Passing invalid request handle or request handle that is not present - CMDC_API_STATUS_FAILED.
 * 2) If Number of filter parameters passed to API is not 0 & Filter parameter list passed to API is NULL - CMDC_API_STATUS_INVALID_PARAMETER.
 * 3) Clearing a filter parameter that is not present/set in request's filter param-bag - CMDC_API_STATUS_OK.
 * 4) Failed to clear a filter parameter a.k.a deletion of resources like system-string/system-locator/param-bag that is present/set in request's filter parambag - CMDC_API_STATUS_FAILED.
 * 5) Even if one filter parameter clearing failed, CMDC-C tries for clearing other filter parameters that are requested by client.
 *
 * @param[in]
 * request_handle   - Client's request Handle registered with CMDC
 * @param[in]
 * num_filters      - Number of filters passed in 'filter_params'
 *                  - Deletes all filters set until now for this request if num_filters = 0
 * @param[in]
 * filter_params    - List of filter params of the type 'CMDC_API_Filter_Params_t'
 *
 *
 * @retval CMDC_API_STATUS_OK -    if Clearing all filter parameters is successful.
 * @retval CMDC_API_STATUS_FAILED - if Clearing atleast one filter params failed
 *
*/
SYSTEM_STATUS CMDC_API_Clear_Filter(CMDC_API_Request_Handle request_handle,
                                    uint32_t num_filters,
                                    CMDC_API_Filter_Params_t *filter_params)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Clear_Filter");

    /*
     * 1) If num_filters is 0, clear all
     * 2) If num_filters is Non-Zero, filter_params is NULL, it is parameter error
     * 3) If num_filters is Non-Zero, filter_params is NOT null, proceed
     */
    if((num_filters != 0U) && (filter_params == NULL))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if(CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if(CMDC_API_STATUS_OK != CMDC_Clear_Filter( request_handle,num_filters,filter_params))
    {
       CMDC_LOG_ERROR(("CMDC_API_Clear_Filter Failed"));
    }
    else
    {
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}


/** @cond PUBLIC_API */
/*!
 * @brief
 * Clear the sort parameters (few or All) for the request handle.
 *
 * @param[in]
 * request_handle       - Client's request Handle registered with CMDC
 * @param[in]
 * num_sort_criteria    - Number of sort parms passed in 'sort_params'
 *                      - Deletes all Sort set until now for this request if num_sort = 0
 * @param[in]
 * sort_params          - List of sort params of the type 'CMDC_API_Sort_Parameters_t'
 *
 *
 * @retval CMDC_API_STATUS_OK -    if Clearing all sort parameters is successful.
 * @retval CMDC_API_STATUS_FAILED - if Clearing atleast one sort params failed
 */
SYSTEM_STATUS CMDC_API_Clear_Sort(CMDC_API_Request_Handle request_handle,
                                  uint32_t num_sort_criteria,
                                  CMDC_API_PB_Sort_Type_t *sort_params)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Clear_Sort");

    /*
     * 1) If num_sort_criteria is 0, clear all
     * 2) If num_sort_criteria is Non-Zero, sort_params is NULL, it is parameter error
     * 3) If num_sort_criteria is Non-Zero, sort_params is NOT null, proceed
     */
    if ((num_sort_criteria != 0U) && (sort_params == NULL))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if(CMDC_API_STATUS_OK != CMDC_Clear_Sort(request_handle,num_sort_criteria,sort_params))
    {
        CMDC_LOG_ERROR(("CMDC_API_Clear_Sort FAILED"));
    }
    else
    {
        status = CMDC_API_STATUS_OK;
    }
    CMDC_FN_EXIT(status);
    return status;
}


/** @cond PUBLIC_API */
/*!
 * @brief
 * Cancels a created/performed request.
 *
 * 1) Canceling the request can be done - only if 'Perform' is failed.
 * 2) After CMDC Client notified of the response, Cancelling the request does not make any sense, so Cancel will be failed.
 * 3) Cancelling the performed 'In Progress' request_handle will eventually free up the response being received / processed in the CMDC Client.
 *  So, CMDC Client will not notify (CMDC_API_ResponseListenerCb) any response, if Cancel is done.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 *
 *
 * @retval CMDC_API_STATUS_OK - if request is cancelled successfully.
 * @retval CMDC_API_STATUS_FAILED - if cancellation is failed, because if the request is not yet performed
 *                                or if a request handle is invalid.
 */
SYSTEM_STATUS CMDC_API_Cancel_Request(CMDC_API_Request_Handle request_handle)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;


    CMDC_FN_ENTRY("CMDC_API_Cancel_Request");

    if(request_handle == 0U)
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if(CMDC_API_STATUS_OK != CMDC_Cancel_Request(request_handle))
    {
        CMDC_LOG_ERROR(("CMDC_Cancel_Request failed"));
    }
    else
    {
        status = CMDC_API_STATUS_OK;
    }
    CMDC_FN_EXIT(status);
    return status;

}




/** @cond PUBLIC_API */
/*!
 * @brief
 * 1) Destroys a created/performed/cancelled request.
 * 2) Releases all resources associted with the request_handle internally in CMDC.
 * 3) If the request is performed, but not cancelled yet:
 *   This API implicitly cancels the request and destroys the request
 * 4) request_handle and response_handle are dependant entities.
 *   i) So, to receive the response, Client should retain the request - until he gets callback from CMDC.
 *   ii) If Caller destroys the request - before he receives callback, then CMDC will cancel & destroy - both the request and response.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 *
 *
 * @retval CMDC_API_STATUS_OK - if request is destroyed successfully.
 * @retval CMDC_API_STATUS_FAILED - if destroy is failed, because if the request is already destroyed
 *                                or if a request handle is invalid.
 */
SYSTEM_STATUS CMDC_API_Destroy_Request(CMDC_API_Request_Handle request_handle)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Destroy_Request");

    if(request_handle == 0U)
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if(CMDC_API_STATUS_OK != CMDC_Destroy_Request(request_handle))
    {
        CMDC_LOG_ERROR(("CMDC_Destroy_Request failed"));
    }
    else
    {
        CMDC_LOG_INFO(("request handle %0x is succesfully destroyed or marked for deletion", request_handle));
        status = CMDC_API_STATUS_OK;
    }
    CMDC_FN_EXIT(status);
    return status;
}


/*!
 * @brief
 * Retrieval of response:
 *
 * STEP-01:
 * Once response is received, caller can retrieve properties of the top-level object
 * The functions for retrieval of a property are the same whether the object is the
 * top-level one or not.
 * For example, if the top-level object is a list of contents, it can be retrieved as
 * an array of properties having ID CONTENT_ID.
 *        If caller knows that a property is a "singleton" not an array, then there is no need
 *        to call CMDC_API_Get_PropertyCount().
 *        User can go to STEP-02.
 */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns number of elements for the given property in the object
 *
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                  (eg., Content, Classification, Offer, Content:Media, Content:Credit, Credit:Media)
 *
 * propID - One of the property in cmdc_property.h
 *
 * @param[out]
 * numElmts - Number of elements for the specified property in the object_handle
 *

 * @retval CMDC_API_STATUS_OK - if the count is retrieved successfully for the list_handle.
 * @retval CMDC_API_STATUS_FAILED - if invalid / NULL values for list_handle, numElmts.
 *
 */

SYSTEM_STATUS CMDC_API_Get_PropertyCount(CMDC_API_Object_Handle object_handle, uint32_t propID, uint32_t* numElmts)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Get_PropertyCount");

    if ((object_handle == 0U) || (numElmts == NULL))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if(Cmdc_Response_Get_PropertyCount(object_handle, propID, numElmts) != CMDC_API_STATUS_OK )
    {
        CMDC_LOG_ERROR(("Cmdc_Response_Get_PropertyCount failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Cmdc_Response_Get_PropertyCount of ObjHandle = %x successfully retrieved the count = %d", object_handle, *numElmts));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

/*!
 * @brief
 * Retrieval of response:
 *
 * STEP-02: Retrieve the values of the property using any one of the GetPropertyByType() APIs listed below.
 *
 */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of object handles of the Object Property listed in 'cmdc_property.h'
 *
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                  (eg., Content, Classification, Offer, Content:Media, Content:Credit, Credit:Media)
 * propID - One of the Object property ID in 'cmdc_property.h'
 * uiIndex - Index to begin within the list of values
 *
 *
 * @param[in & out]
 * numElmts  -[in] Number of values - which caller requests CMDC - to fill in 'values'
 *         - [out] Number of values - so far filled by CMDC-C
 *
 * @param[out]
 * values - single or array of object handles for the specified object property in the object_handle.
 *      - Must be allocated by caller.
 *
 *
 * @retval CMDC_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_API_Get_PropertyObject(CMDC_API_Object_Handle object_handle,
                                          uint32_t property_id,
                                          uint32_t uiIndex,
                                          uint32_t *numElmts,
                                          CMDC_API_Object_Handle* values)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Get_PropertyObject");

    if ((object_handle == 0U) || (numElmts == NULL) || (values == NULL) || (*numElmts == 0U))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if(Cmdc_Response_Get_PropertyObject(object_handle, property_id, uiIndex, numElmts, values) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_WARN(("Cmdc_Response_Get_PropertyObject failed"));
    }
    else
    {
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}


/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of bool values of the property listed in 'cmdc_property.h'
 *
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                  (eg., Content, Classification, Offer, Content:Media, Content:Credit, Credit:Media)
 *
 * propID - One of the property ID in '
 * uiIndex - Index to begin within the list of values
 *
 *
 * @param[in & out]
 * numElmts  -[in] Number of values - which caller requests CMDC - to fill in 'values'
 *         - [out] Number of values - so far filled by CMDC-C
 *
 * @param[out]
 * values - single or array of bool values for the specified property in the object_handle.
 *      - Must be allocated by caller.
 *
 *
 * @retval CMDC_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_API_Get_PropertyBool(CMDC_API_Object_Handle object_handle,
                                        uint32_t property_id,
                                        uint32_t uiIndex,
                                        uint32_t *numElmts,
                                        CMDC_API_Boolean_Type_t *values)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Get_PropertyBool");

    if ((object_handle == 0U) || (numElmts == NULL) || (values == NULL) || (*numElmts == 0U))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else
    {
        status = Cmdc_Response_Get_Property(object_handle, property_id,
                                            uiIndex, numElmts, values, CMDC_TYPE_BOOL);
    }

    CMDC_FN_EXIT(status);
    return status;
}


/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of SYSTEMSTRING_Handle of the property listed in #'cmdc_property.h'
 * CMDC-C will make a clone of SYSTEMSTRING_Handle (from the source SYSTEMSTRING_Handle of CMDC-C) and pass it to the caller.
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                  (eg., Content, Classification, Offer, Content:Media, Content:Credit, Credit:Media)
 *
 * propID - One of the String property ID in 'cmdc_property.h'
 * uiIndex - Index to begin within the list of values
 *
 *
 * @param[in & out]
 * numElmts  -[in] Number of values - which caller requests CMDC - to fill in 'values'
 *         - [out] Number of values - so far filled by CMDC-C
 *
 * @param[out]
 * values - single or array of SYSTEMSTRING_Handle for the specified property in the object_handle.
 *      - Must be allocated by caller.
 *
 *
 * @retval CMDC_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_API_Create_PropertyString(CMDC_API_Object_Handle object_handle,
                                             uint32_t property_id,
                                             uint32_t uiIndex,
                                             uint32_t *numElmts,
                                             SYSTEMSTRING_Handle *values)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Create_PropertyString");

    if ((object_handle == 0U) || (numElmts == NULL) || (values == NULL) || (*numElmts == 0U))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else
    {
        status = Cmdc_Response_Get_Property(object_handle, property_id, uiIndex,
                                            numElmts, values, CMDC_TYPE_SYSSTRING);
    }

    CMDC_FN_EXIT(status);
    return status;
}

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of SYSTEMLOCATOR_Handle of the property listed in 'cmdc_property.h'
 * CMDC-C will make a clone of SYSTEMLOCATOR_Handle (from the source SYSTEMLOCATOR_Handle of CMDC-C) and pass it to the caller.
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                  (eg., Content, Classification, Offer, Content:Media, Content:Credit, Credit:Media)
 *
 * propID - One of the String property ID in 'cmdc_property.h'
 * uiIndex - Index to begin within the list of values
 *
 *
 * @param[in & out]
 * numElmts  -[in] Number of values - which caller requests CMDC - to fill in 'values'
 *         - [out] Number of values - so far filled by CMDC-C
 *
 * @param[out]
 * values - single or array of SYSTEMLOCATOR_Handle for the specified property in the object_handle.
 *      - Must be allocated by caller.
 *
 *
 * @retval CMDC_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_API_Create_PropertyLocator(CMDC_API_Object_Handle object_handle,
                                              uint32_t property_id,
                                              uint32_t uiIndex,
                                              uint32_t *numElmts,
                                              SYSTEMLOCATOR_Handle* values)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Create_PropertyLocator");

    if ((object_handle == 0U) || (numElmts == NULL) || (values == NULL) || (*numElmts == 0U))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else
    {
        status = Cmdc_Response_Get_Property(object_handle, property_id, uiIndex,
                                            numElmts, values, CMDC_TYPE_SYSLOC);
    }

    CMDC_FN_EXIT(status);
    return status;
}

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of SYSTEMLANG_ISO639 of the property listed in 'cmdc_property.h'
 * CMDC-C will make a clone of SYSTEMLANG_ISO639 (from the source SYSTEMLANG_ISO639 of CMDC-C) and pass it to the caller.
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                  (eg., Content, Classification, Offer, Content:Media, Content:Credit, Credit:Media)
 *
 * propID - One of the String property ID in 'cmdc_property.h'
 * uiIndex - Index to begin within the list of values
 *
 *
 * @param[in & out]
 * numElmts  -[in] Number of values - which caller requests CMDC - to fill in 'values'
 *         - [out] Number of values - so far filled by CMDC-C
 *
 * @param[out]
 * values - single or array of SYSTEMLANG_ISO639 for the specified property in the object_handle.
 *      - Must be allocated by caller.
 *
 *
 * @retval CMDC_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_API_Create_PropertyLang(CMDC_API_Object_Handle object_handle,
                                           uint32_t property_id,
                                           uint32_t uiIndex,
                                           uint32_t *numElmts,
                                           SYSTEMLANG_ISO639 *values)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Create_PropertyLang");

    if ((object_handle == 0U) || (numElmts == NULL) || (values == NULL) || (*numElmts == 0U))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else
    {
        status = Cmdc_Response_Get_Property(object_handle, property_id, uiIndex,
                                            numElmts, values, CMDC_TYPE_SYSLANG);
    }

    CMDC_FN_EXIT(status);
    return status;
}

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of SYSTEMTIME_TIMEDATE of the property listed in 'cmdc_property.h'
 * CMDC-C will make a clone of SYSTEMTIME_TIMEDATE (from the source SYSTEMTIME_TIMEDATE of CMDC-C) and pass it to the caller.
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                  (eg., Content, Classification, Offer, Content:Media, Content:Credit, Credit:Media)
 *
 * propID - One of the String property ID in 'cmdc_property.h'
 * uiIndex - Index to begin within the list of values
 *
 *
 * @param[in & out]
 * numElmts  -[in] Number of values - which caller requests CMDC - to fill in 'values'
 *         - [out] Number of values - so far filled by CMDC-C
 *
 * @param[out]
 * values - single or array of SYSTEMTIME_TIMEDATE for the specified property in the object_handle.
 *      - Must be allocated by caller.
 *
 *
 * @retval CMDC_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_API_Create_PropertyTime(CMDC_API_Object_Handle object_handle,
                                           uint32_t property_id,
                                           uint32_t uiIndex,
                                           uint32_t *numElmts,
                                           SYSTEMTIME_TIMEDATE *values)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Create_PropertyTime");

    if ((object_handle == 0U) || (numElmts == NULL) || (values == NULL) || (*numElmts == 0U))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else
    {
        status = Cmdc_Response_Get_Property(object_handle, property_id, uiIndex,
                                            numElmts, values, CMDC_TYPE_SYSTIME);
    }

    CMDC_FN_EXIT(status);
    return status;
}


/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of integer values of the property listed in 'cmdc_property.h'
 *
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                  (eg., Content, Classification, Offer, Content:Media, Content:Credit, Credit:Media)
 *
 * propID - One of the property ID in 'cmdc_property.h'
 * uiIndex - Index to begin within the list of values
 *
 *
 * @param[in & out]
 * numElmts  -[in] Number of values - which caller requests CMDC - to fill in 'values'
 *         - [out] Number of values - so far filled by CMDC-C
 *
 * @param[out]
 * values - single or array of 32 bit unsigned integer values for the specified property in the object_handle.
 *      - Must be allocated by caller.
 *
 *
 * @retval CMDC_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_API_Get_PropertyInt(CMDC_API_Object_Handle object_handle,
                                       uint32_t property_id,
                                       uint32_t uiIndex,
                                       uint32_t *numElmts,
                                       uint32_t *values)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Get_PropertyInt");

    if ((object_handle == 0U) || (numElmts == NULL) || (values == NULL) || (*numElmts == 0U))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else
    {
        status = Cmdc_Response_Get_Property(object_handle, property_id, uiIndex,
                                            numElmts, values, CMDC_TYPE_INT);

    /* Hack for Event ID on Evolution. Remove later */
#ifdef CMDC_DVB_EVENT_ID_HACK
        if((CMDC_API_STATUS_OK != status) && (CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID == property_id))
        {
            values[0] = HackCmdc_GetEventIDForLTV((CMDC_Response_Data_t *)object_handle);
            *numElmts = 1U;
            status = CMDC_API_STATUS_OK;
        }
#endif

    }

    CMDC_FN_EXIT(status);
    return status;
}

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of integer values of the property listed in 'cmdc_property.h'
 *
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                  (eg., Content, Classification, Offer, Content:Media, Content:Credit, Credit:Media)
 *
 * propID - One of the property ID in 'cmdc_property.h'
 * uiIndex - Index to begin within the list of values
 *
 *
 * @param[in & out]
 * numElmts  -[in] Number of values - which caller requests CMDC - to fill in 'values'
 *         - [out] Number of values - so far filled by CMDC-C
 *
 * @param[out]
 * values - single or array of 64 bit integer values for the specified property in the object_handle.
 *      - Must be allocated by caller.
 *
 *
 * @retval CMDC_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_API_Get_PropertyInt64(CMDC_API_Object_Handle object_handle,
                                         uint32_t property_id,
                                         uint32_t uiIndex,
                                         uint32_t *numElmts,
                                         xuint64_t* values)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Get_PropertyInt64");

    if ((object_handle == 0U) || (numElmts == NULL) || (values == NULL) || (*numElmts == 0U))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else
    {
        status = Cmdc_Response_Get_Property(object_handle, property_id, uiIndex,
                                            numElmts, values, CMDC_TYPE_INT64);
    }

    CMDC_FN_EXIT(status);
    return status;
}

/*!
 * @brief
 * Retrieve key-value Pairs from a dynamic object. Keys and Values are returned in separate
 * arrays provided by the client. Key and an index "i" corresponds to a value at the same index.
 * Keys are returned as sysloc's
 *
 * @param[in]
 * parentObjHandle :object handle of the parent.
 *
 * @param[in]
 * dynamicKeyPropId : property id of the key
 *
 * @param[in]
 * dynamicValuePropId : property id of the Value
 *
 * @param[in,out]
 * numOfDynamicKVPair : IN:   number of KV Pairs to retrieve
 *                     OUT:   number of KV Pairs retrieved
 *
 * @param[in]
 * indx : starting index to retrieve from
 *
 * @param[out]
 * keyList - SYSTEMLOCATOR Handles for the dynamic keys
 *
 * @param[out]
 * valList - Input Array provided by client to populate the
 *           object Handles for the dynamic values
 *
 * @retval CMDC_API_STATUS_OK - Success
 * @retval CMDC_API_STATUS_FAILED - Error
 *
 */

SYSTEM_STATUS CMDC_API_Get_DynamicSyslocKvPairs(CMDC_API_Object_Handle parentObjHandle,
                                                uint32_t dynamicKeyPropId,
                                                uint32_t dynamicValuePropId,
                                                uint32_t *numOfDynamicKVPair,
                                                uint32_t indx,
                                                SYSTEMLOCATOR_Handle *keyList,
                                                CMDC_API_Object_Handle *valList )
{

    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Get_DynamicSyslocKvPairs");

    if (    ( 0U   == parentObjHandle )
         || ( NULL == numOfDynamicKVPair )
         || ( NULL == keyList )
         || ( NULL == valList)
         || ( 0U   == *numOfDynamicKVPair ) )
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if( CMDC_API_STATUS_OK != CMDC_Response_Get_Dynamic_SYSLOC_KV_Pairs(parentObjHandle,
                                                                             dynamicKeyPropId,
                                                                             dynamicValuePropId,
                                                                             numOfDynamicKVPair,
                                                                             indx,
                                                                             keyList,
                                                                             valList) )
    {
        CMDC_LOG_ERROR(("CMDC_Response_Get_Dynamic_SYSLOC_KV_Pairs failed"));
    }
    else
    {
        CMDC_LOG_INFO(("CMDC_Response_Get_Dynamic_SYSLOC_KV_Pairs SUCCESS"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;


}

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Destroy Response associated to the CMDC Client's response handle given to the caller
 *
 * 1) Destroying the response will clean up the response alone. It does not impact anything related to the request.
 * 2) request_handle and response_handle are dependant entities.
 *   i) So, to receive the response, Client should retain the request - until he gets callback from CMDC.
 *   ii) If caller destroys the request - before he receives callback, then CMDC will cancel & destroy - both the request and response.
 *
 * @param[in]
 * client_handle - Client's Handle registered with CMDC
 * response_handle - Handle to the response given to the caller in the CMDC_API_ResponseListenerCb()
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_API_Destroy_Response() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_Destroy_Response() failed
 */
SYSTEM_STATUS CMDC_API_Destroy_Response(CMDC_API_Client_Handle client_handle, CMDC_API_Object_Handle response_handle)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Destroy_Response");

    if((client_handle == 0U) || (response_handle == 0U))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if(CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if(CMDC_ResponseMgr_Response_Destroy(response_handle) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_ResponseMgr_Response_Destroy failed"));
    }
    else
    {
#if CMDC_REQ_RESP_DBG
        if(client_handle != 0U)
        {
            CMDC_LOG_MIL(("MEMDBG:DELRSP: %0x %s", response_handle, Cmdc_GetClientName(client_handle)));
        }
#endif
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 *  Clones the request handle
 *
 * 1) Creates new request handle
 * 2) Copies all the filter, sort and configuration info from from the source request to destination request handle
 *
 * @param[in]
 * request_handle - Request which is already created and configured
 * @param[out]
 * cloned_request_handle - pointer to cloned request handle
 * @retval  CMDC_API_STATUS_OK   CMDC_API_Clone_Request() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_Clone_Request() failed
 */
SYSTEM_STATUS CMDC_API_Clone_Request(CMDC_API_Request_Handle request_handle,
                                     CMDC_API_Request_Handle *cloned_request_handle)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Clone_Request");

    if((cloned_request_handle == NULL) || (request_handle == 0U))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if(CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if(CMDC_RCM_Clone_Request(request_handle, cloned_request_handle) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_RCM_Clone_Request failed"));
    }
    else
    {
        CMDC_LOG_INFO(("CMDC_RCM_Clone_Request of cloned_request_handle = %x successfully cloned", *cloned_request_handle));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 *  Gets number of values for a filter param for a particular the request handle
 *
 * @param[in]
 * request_handle - Request handle associated filter parameter
 * filter_param_id - filter parameter, whose value count to be retireved
 * @param[out]
 * numOfValues - ponter to cloned request handle
 * @retval  CMDC_API_STATUS_OK   CMDC_API_Get_NumberOfFilterParamValues() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_Get_NumberOfFilterParamValues() failed
 */
SYSTEM_STATUS CMDC_API_Get_NumberOfFilterParamValues(CMDC_API_Request_Handle request_handle,
                                                     CMDC_API_Filter_Params_t filter_param_id,
                                                     uint32_t *num_of_values)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Get_NumberOfFilterParamValues");

    if((num_of_values == NULL) || (request_handle == 0U))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if(CMDC_RCM_Get_NumberOfFilterParamValues(request_handle, filter_param_id, num_of_values) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_RCM_Get_NumberOfFilterParamValues failed"));
    }
    else
    {
        CMDC_LOG_INFO(("CMDC_RCM_Get_NumberOfFilterParamValues of num_of_values = %d successfully retrieved", *num_of_values));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Gets all the values set for the filter param
 *
 * @param[in]
 * request_handle - Request handle associated filter parameter
 * filter_param_id - filter parameter, whose values to be retireved
 * uiIndex - indicates from which index the retrieval should start
 * num_of_values - number of values to be retrieved
 * @param[out]
 * values - pointer to array of values
 * @retval  CMDC_API_STATUS_OK   CMDC_API_Get_FilterParam() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_Get_FilterParam() failed
 */
SYSTEM_STATUS CMDC_API_Get_FilterParam(CMDC_API_Request_Handle request_handle,
                                       CMDC_API_Filter_Params_t filter_param_id,
                                       uint32_t uiIndex,
                                       uint32_t num_of_values,
                                       CMDC_API_Filter_Sort_Value_t *values)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Get_FilterParam");

    if((request_handle == 0U) || (num_of_values == 0U) ||(values == NULL))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if(CMDC_RCM_Get_FilterParam(request_handle, filter_param_id, uiIndex, num_of_values, values) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_RCM_Get_FilterParam failed"));
    }
    else
    {
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Gets number of values for a filter param for a particular the request handle
 *
 * @param[in]
 * request_handle - Request handle associated sort parameter
 * sort_criteria - sort criteria, whose value count to be retireved
 * @param[out]
 * numOfValues - ponter to cloned request handle
 * @retval  CMDC_API_STATUS_OK   CMDC_API_Get_NumberSortParamValues() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_Get_NumberSortParamValues() failed
 */
SYSTEM_STATUS CMDC_API_Get_NumberOfSortParamValues(CMDC_API_Request_Handle request_handle,
                                                   CMDC_API_PB_Sort_Type_t sort_criteria,
                                                   uint32_t *num_of_values)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Get_NumberOfSortParamValues");

    if((request_handle == 0U) || (sort_criteria == CMDC_API_PB_SORT_TYPE_UNDEF) ||(num_of_values == NULL))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if(CMDC_RCM_Get_NumberOfSortParamValues(request_handle, sort_criteria, num_of_values) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_API_Get_NumberOfSortParamValues failed"));
    }
    else
    {
        CMDC_LOG_INFO(("CMDC_API_Get_NumberOfSortParamValues of num_of_values = %d successfully retrieved", *num_of_values));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Gets all the values set for the sort parameter
 *
 * @param[in]
 * request_handle - Request handle associated filter parameter
 * sort_criteria - sort parameter, whose values to be retireved
 * uiIndex - indicates from which index the retrieval should start
 * num_of_values - number of values to be retrieved
 * @param[out]
 * sort_direction - sort direction is filled
 * values - pointer to array of values
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_API_Get_SortParam() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_Get_SortParam() failed
 */
SYSTEM_STATUS CMDC_API_Get_SortParam(CMDC_API_Request_Handle request_handle,
                                     CMDC_API_PB_Sort_Type_t sort_criteria,
                                     uint32_t uiIndex,
                                     CMDC_API_PB_Direction_t *sort_direction,
                                     uint32_t num_of_values,
                                     CMDC_API_Filter_Sort_Value_t *values)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Get_SortParam");

    if((request_handle == 0U) || (sort_direction == NULL) ||
       (sort_criteria == CMDC_API_PB_SORT_TYPE_UNDEF) || (num_of_values == 0U) || (values == NULL))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if(CMDC_RCM_Get_SortParam(request_handle, sort_criteria, uiIndex, sort_direction, num_of_values, values) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_RCM_Get_SortParam failed"));
    }
    else
    {
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Clones the object handle
 *
 * 1) Creates new object handle
 * 2) Copies all the data
 *
 * @param[in]
 * object_handle - object which is already returned
 * @param[out]
 * cloned_object_handle - pointer to cloned object handle
 * @retval  CMDC_API_STATUS_OK   CMDC_API_Clone_Object() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_Clone_Object() failed
 */
SYSTEM_STATUS CMDC_API_Clone_Object(CMDC_API_Object_Handle object_handle,
                                    CMDC_API_Object_Handle *cloned_object_handle)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Clone_Object");

    if((cloned_object_handle == NULL) || (object_handle == 0U))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if(CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if(CMDC_ResponseMgr_Clone_Object(object_handle, cloned_object_handle) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_ResponseMgr_Clone_Object failed"));
    }
    else
    {
#if CMDC_REQ_RESP_DBG
        CMDC_LOG_MIL(("MEMDBG:CRTOBJ: %0x", *cloned_object_handle));
#else
        CMDC_LOG_INFO(("object handle = %0x successfully cloned", *cloned_object_handle));
#endif
        status = CMDC_API_STATUS_OK;
    }

    if((CMDC_API_STATUS_OK != status) && ((NULL != cloned_object_handle)))
    {
        *cloned_object_handle = 0U;
    }

    CMDC_FN_EXIT(status);
    return status;
}

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  destroys the object handle
 *
 * 1) deletes all SYSTEM Handles
 * 2) frees allocated memory
 *
 * @param[in]
 * client_handle - The client handle to which the object handle belongs
 * object_handle - object which is already returned
 * @retval  CMDC_API_STATUS_OK   CMDC_API_Destroy_Object() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_Destroy_Object() failed
 */
SYSTEM_STATUS CMDC_API_Destroy_Object(CMDC_API_Client_Handle client_handle, CMDC_API_Object_Handle object_handle)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Destroy_Object");

    if(object_handle == 0U)
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if(CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if (Cmdc_IsClientRegistered(client_handle) == false)
    {
        CMDC_LOG_ERROR(("Client is not registered"));
    }
    else if(CMDC_ResponseMgr_Destroy_Object(client_handle, object_handle) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_ResponseMgr_Destroy_Object failed"));
    }
    else
    {
#if CMDC_REQ_RESP_DBG
        CMDC_LOG_MIL(("MEMDBG:DELOBJ: %0x %s", object_handle, Cmdc_GetClientName(client_handle)));
#else
        CMDC_LOG_INFO(("object_handle = %x successfully destroyed", object_handle));
#endif
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *
 * Creates & Associates the filter /sort parameters for the request handle.
 *
 * 1) If the same filter / sort paramters are given with 'filter_sort_name' and new set of 'filter_sort_config_info' values, new values will only be taken. i.e 'overwrite'.
 * 2) If 'filter_sort_name' is NULL, values in 'filter_sort_config_info' will be simply copied onto CMDC Client's request URI.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 * filter_sort_name - Name of the filter / sort field. This is the keyword of the filter word.
 *              - This is to simplify the job for caller - where caller can overwrite the values for same keyword later.
 *              - Can be NULL.
 * filter_sort_config_info - List of filter / sort params of the type 'CMDC_API_FILTER_SORT_CONFIG_DATA_TYPE_' & corresponding values. Mandatory Non NULL parameter.
 *
 * @param[out]
 *
 *
 * @retval CMDC_API_STATUS_OK -    if Setting the filter parameters is successful.
 * @retval CMDC_API_STATUS_FAILED - if Setting the filter params is failed due to invalid / NULL values for request_handle, filter_sort_config_info. */

SYSTEM_STATUS CMDC_API_Create_FilterSortParams(CMDC_API_Request_Handle request_handle,
                                               uint8_t *filter_sort_name,
                                               CMDC_API_Filter_Sort_Config_Values_t *filter_sort_config_info)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Destroy_Object");

    /*misra*/
    filter_sort_name = filter_sort_name;
    filter_sort_config_info = filter_sort_config_info;

    if(CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if((request_handle == 0U) || (filter_sort_name == NULL) || (filter_sort_config_info == NULL))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    /*TODO: Need to implement it */
    else
    {
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}


/** @endcond */

SYSTEM_STATUS CMDC_API_PB_SetDeviceInfo(uint32_t              num_config_params,
                                        const CMDC_API_DeviceInfo_t *cmdc_device_config_params)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;

    CMDC_FN_ENTRY("CMDC_API_PB_SetDeviceInfo");

    if((0U == num_config_params) || (NULL == cmdc_device_config_params))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if(false == CMDC_IsPbInitialized())
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    else if(CMDC_SetDeviceInfo(num_config_params, cmdc_device_config_params) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_SetDeviceInfo failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    else
    {
        CMDC_LOG_INFO(("Device Info set successfully"));
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


/** @cond PUBLIC_API */
/*!
 * @brief
 *  Given the request-handle, this function provides extended error information
 *
 * @param[in]
 * requestHndl - request handle of a particular request
 * @param[out]
 * extndErrInfo - extended error information
 *
 * It is expected that client calls CMDC_API_Free_ExtendedErrorInfo() to free-up
 * memory allocated during this call.
 *
 * @retval  CMDC_API_STATUS_OK    if able to provide the error information
 * @retval  !CMDC_API_STATUS_OK   Otherwise
 */
SYSTEM_STATUS CMDC_API_Get_ExtendedErrorInfo(CMDC_API_Request_Handle requestHndl,
                                             CMDC_API_Extended_Error_Response_t **extndErrInfo)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;
    CMDC_API_Extended_Error_Response_t *buffPtr = NULL;

    CMDC_FN_ENTRY("CMDC_API_Get_ExtendedErrorInfo");

    if(NULL == extndErrInfo)
    {
        CMDC_LOG_ERROR(("Invalid parameter passed"));
        retStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if(CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else
    {
        buffPtr = (CMDC_API_Extended_Error_Response_t *)CMDC_MALLOC(sizeof(CMDC_API_Extended_Error_Response_t));
        if(NULL != buffPtr)
        {
            retStatus = CMDC_RCM_Get_ExtendedErrorInfo(requestHndl, buffPtr);
        }
        else
        {
            CMDC_LOG_ERROR(("CMDC Memory allocation request failed"));
            retStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
        }
    }

    /* Free the allocated buffer incase of error */
    if(CMDC_API_STATUS_OK != retStatus)
    {
        if(NULL != buffPtr)
        {
            CMDC_FREE(buffPtr);
            buffPtr = NULL;
        }
    }
    else
    {
        *extndErrInfo = buffPtr;
    }

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * This function frees-up the memory allocated during CMDC_API_Get_ExtendedErrorInfo().
 * @param[in]
 * extndErrInfo - pointer returned during CMDC_API_Get_ExtendedErrorInfo() call
 *
 * @retval  CMDC_API_STATUS_OK    success
 * @retval  !CMDC_API_STATUS_OK   Otherwise
 */
SYSTEM_STATUS CMDC_API_Free_ExtendedErrorInfo(CMDC_API_Extended_Error_Response_t *extndErrInfo)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Free_ExtendedErrorInfo");

    if(NULL == extndErrInfo)
    {
        CMDC_LOG_ERROR(("Invalid parameter passed"));
        retStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        retStatus = CMDC_RCM_Free_ExtndErrorInfo(extndErrInfo);
    }

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}
/** @endcond */




/** @cond PUBLIC_API */
/*!
 * @brief
 * This is registering the  state notifier Listener(Enable/Disable), Whenevr CMDC-C changes the state(Enable/Disable) will be notified the state by this listener.
 * Before making this request , the client should have alreay called CMDC_API_PB_Init() and CMDC_API_Register_Client().
 *
 * @param[in]
 * clientHandle  Registered client handle.
 *
 * @param[in]
 * availabilityStatusNotifyCb The listener to be called by CMDC-C , whenever the state(Enable/Disable) of CMDC-C changes.
 *
 *@param[out]
 * currentStatus The current status of the CMDC-C will be filled in o/p param  #CMDC_API_AVAILABLE or #CMDC_API_UNAVAILABLE
 *
 *@param[in]
 * userTag The value will be stored and passed back in the availabilityStatusNotifyCb without any modification.
 *
 * @retval CMDC_API_STATUS_OK     if CMDC_API_RegisterAvailabilityListener() is successful.
 * @retval CMDC_API_STATUS_FAILED if CMDC_API_RegisterAvailabilityListener() is Failed  */


SYSTEM_STATUS CMDC_API_RegisterAvailabilityListener(CMDC_API_Client_Handle clientHandle,
                                                    CMDC_API_AvailabilityChangeCb availabilityStatusNotifyCb,
                                                    CMDC_API_AvailabilityStatus_t  *currentStatus,
                                                    uint32_t userTag)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_RegisterAvailabilityListener");

    if ((0U == clientHandle) || (NULL == availabilityStatusNotifyCb) || (NULL == currentStatus))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
    }
    else if (CMDC_IsPbInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if (Cmdc_IsClientRegistered(clientHandle)== false)
    {
        CMDC_LOG_ERROR(("CMDC client is not registered"));
    }
    else if(Cmdc_UpdateAvailabilityCallback(clientHandle, availabilityStatusNotifyCb, userTag) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_UpdateAvailabilityCallback is failed"));
    }
    else
    {
        CMDC_getCurrentState(currentStatus);
        CMDC_LOG_INFO(("AvailabilityListener is registered sucessfully for client of Handle = 0x%x", clientHandle));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}
/** @endcond */


/** @cond PUBLIC_API */
/*!
* @brief
* Configure CMDC-HTTP configuration related parameters for the request.
* IMPORTANT : This logic of completely using client supplied headers or to
* completely use the default headers(g_cmdcHttpHostHeader) stops us from
* allowing the clients to overried only selected fields and still retain
* other default header fields. This functionality is not required as of now
* as there no mutliple header fileds being used.
*
* @param[in]
* request_handle - Client's request handle registered with CMDC-C
* num_options - Number of options passed in 'options'
* options - List of options and corresponding values of the type 'CMDC_API_Comm_Options_t'
*
* @param[out]
*
* @retval CMDC_API_STATUS_OK - if setting is successful
* @retval CMDC_API_STATUS_INVALID_PARAMETER - if invalid parameter passed
* @retval CMDC_API_STATUS_FAILED - Otherwise
*/
/* ULive01505027 */
SYSTEM_STATUS CMDC_API_Set_CommunicationParams(CMDC_API_Request_Handle request_handle,
                                               uint32_t num_options,
                                               CMDC_API_Comm_Options_t *options)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Set_CommunicationParams");

    /*to avoid misra*/
    options = options;

    if((0U == num_options) || (NULL == options))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if(false == CMDC_IsPbInitialized())
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if(CMDC_API_STATUS_OK != CMDC_RCM_SetCommunicationParams(request_handle,
                                                                  num_options,
                                                                  options))
    {
        CMDC_LOG_ERROR(("CMDC_RCM_SetCommunicationParams failed"));
    }
    else
    {
        CMDC_LOG_INFO(("communication params are set succesfully for request_handle 0x%X", request_handle));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}
/** @cond PUBLIC_API */
/*!
* @brief
* This function is used to set entitled offer list array in CMDC client.
* The entitled offer list set here is used to determine the entitlement status of a content by
* CMDC_API_Util_GetContentEntitlementStatus.
*
* @param[in]
* num_offer_ids -  number of Entitled offer ids.
*
* @param[in]
* entitled_offer_id_list - List of Entitled offer ids.
*
*
* @retval CMDC_API_STATUS_INVALID_PARAMS - if any of the params are NULL or zero.
* @retval CMDC_API_STATUS_OK - if the list of entitled offer id's is set successfully.
* @retval CMDC_API_STATUS_FAILED - Otherwise
*/
SYSTEM_STATUS CMDC_API_SetEntitledOfferIDList(uint32_t num_offer_ids,
                                              const uint32_t * entitled_offer_id_list)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_SetEntitledOfferIDList");

    if((0U == num_offer_ids) || (NULL == entitled_offer_id_list))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if(false == CMDC_IsPbInitialized())
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if(CMDC_API_STATUS_OK != CMDC_SetOfferIdList(num_offer_ids,entitled_offer_id_list))
    {
        CMDC_LOG_ERROR(("CMDC_SetOfferIdList failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Offer Ids set successfully"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

/** @endcond */



SYSTEM_STATUS CMDC_API_SetOfferCookieListener(CMDC_API_OfferCookieListener offerCookieListener)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_SetOfferCookieListener");

    if( NULL == offerCookieListener)
    {
        CMDC_LOG_ERROR(("Invalid Parameter"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }/*listener is getting set for offer cookie only*/
    else if (CMDC_API_STATUS_OK != CMDC_SetCookieListener(CMDC_COOKIE_TYPE_OFFER, offerCookieListener))
    {
        CMDC_LOG_ERROR(("CMDC_SetCookieListener failed"));
    }
    else
    {
        status = CMDC_API_STATUS_OK;
    }
    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_API_SetOfferCookie(const uint8_t *offerCookie)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_SetOfferCookie");

    if(NULL == offerCookie)
    {
        CMDC_LOG_ERROR(("Invalid Parameter"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if(CMDC_API_STATUS_OK != (status = CMDC_SetCookie(CMDC_COOKIE_TYPE_OFFER, (uint8_t*)offerCookie)))
        {
            CMDC_LOG_ERROR(("CMDC_API_SetOfferCookie failed"));
        }
    }
    CMDC_FN_EXIT(status);
    return status;

}


SYSTEM_STATUS CMDC_API_ClearOfferCookie(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_ClearOfferCookie");

    if(CMDC_API_STATUS_OK != (status = CMDC_ClearCookie(CMDC_COOKIE_TYPE_OFFER)))
    {
        CMDC_LOG_ERROR(("clear offer Cookie failed"));
    }

    CMDC_FN_EXIT(status);
    return status;
}

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This API is used to check the availability of CMDC at run-time.
 * @param[in]
 *  clientHandle : The Client which wants the status of the CMDC
 * @param[in]
 *  CMDCHealthStatusCallback : The callback registered by the SPM to get the CMDC availability status
 * @param[in]
 *  userTag : The userTag
 * @retval CMDC_API_STATUS_OK     if CMDC_API_CMDCServerHealth is successful.
 * @retval CMDC_API_STATUS_FAILED if CMDC_API_CMDCServerHealth is Failed

 * @note : This API will work only for SPM client, this API will not work with 2clients
    We are just checking whether CMDC server is contactable or not hence not considering TWC/CMDC status.
    Any response is treated as CMDC is contactable

 */
SYSTEM_STATUS CMDC_API_CMDCServerHealth(CMDC_API_Client_Handle clientHandle,
                                        CMDC_API_CMDCHealthStatusCb CMDCHealthStatusCallback,
                                        uint32_t userTag)
{
    SYSTEM_STATUS                       retStatus = CMDC_API_STATUS_FAILED;
    CMDC_API_Request_Handle             request_handle = CMDC_API_INVALID_HANDLE;
    CMDC_API_Config_Parameter_Name_t    configPropName = CMDC_API_REQUEST_CONFIG_PARAMS;
    CMDC_API_Request_Config_Params_t    configPropValue;

    CMDC_FN_ENTRY("CMDC_API_CMDCServerHealth");

    configPropValue.reqId       =  CMDC_API_RETRIEVAL_TYPE_SERVER_STATUS;
    configPropValue.callback    =  CMDCHealthStatusResponseListnerCb;
    configPropValue.prop_set_id = NULL;
    configPropValue.prop_collection_handle = CMDC_API_INVALID_PROPERTY_COLLECTION_HANDLE;
    configPropValue.user_tag = userTag;

    if(NULL == CMDCHealthStatusCallback)
    {
        CMDC_LOG_ERROR(("Callback sent by the client is NULL"));
    }
    /*this request handle is created by client directly using CMDC_API_CreateRequestHandle(),
    this handle is created internally by CMDC-C, hence client_handle is passed as 0U*/
    else if(CMDC_RCM_Create_Request_Handle(0U, &request_handle) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_API_Create_RequestHandle failed"));
    }
    else if(CMDC_Configure_Request(request_handle, configPropName, &configPropValue) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_API_Configure_Request failed"));
    }
    else if(CMDC_Perform_Request(request_handle) !=  CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_Request_Perfomer_Request_Perform failed"));
    }
    else
    {
       retStatus = CMDC_API_STATUS_OK;
       f_cmdcHealthStatusCb = CMDCHealthStatusCallback;
    }

    if(CMDC_API_STATUS_OK != retStatus)
    {
        if(CMDC_Destroy_Request(request_handle) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_RCM_Request_Destroy failed"));
        }
    }

    CMDC_FN_EXIT(retStatus);
    return retStatus;

}

void CMDCHealthStatusResponseListnerCb(CMDC_API_Notify_Response_t *response)
{
    CMDC_FN_ENTRY("CMDCHealthStatusResponseListnerCb");

    response = response;

    if((response->responseType != CMDC_API_RETRIEVAL_TYPE_SERVER_STATUS) || (response->status != CMDC_API_STATUS_OK))
    {
        CMDC_LOG_ERROR(("Wrong retreival type and the status is wrong -> %d",response->status));
        f_cmdcHealthStatusCb(CMDC_SERVER_STATUS_ERROR, response->user_tag);
    }
    else
    {
        CMDC_LOG_INFO(("Response successfully received"));
        f_cmdcHealthStatusCb(CMDC_SERVER_STATUS_RUNNING, response->user_tag);
    }

    /* Destroying the request and response */
    if(CMDC_Destroy_Request(response->request_handle) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_RCM_Request_Destroy failed"));
    }

    if(response->response_handle != 0U)
    {
        if(CMDC_ResponseMgr_Response_Destroy(response->response_handle) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_ResponseMgr_Response_Destroy failed"));
        }
    }

    CMDC_FN_EXIT(0);
}

