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


#include "cmdc_api.h"
#include "cmdc_common_struct_pb.h"
#include "cmdc_internal.h"
#include "cmdc_request.h"
#include "cmdc_communication.h"
#include "cmdc_clientRegistration.h"

#include "cmdc_request.h"
#include "cmdc_cache.h"

extern MEMMAN_API_MemoryPoolHandle  *cmdcMemPoolHandle;
extern Initialize_Request           g_intializeReqArr[CMDC_API_RETRIEVAL_TYPE_LAST];
extern SYSTEMUTIL_CTX_Context       cmdcSysUtilCtx;
extern uint32_t                     g_cmdcInternalServerTimeout;
extern uint8_t                      g_cmdcInternalServerRetries;


SYSTEM_STATUS CMDC_API_Init(void)
{
    SYSTEM_STATUS           status = CMDC_API_STATUS_OK;
    CMDC_INIT_Failures_t    initFailure = CMDC_INIT_FAILURE_UNDEF;
    uint32_t                lInitCounter = 0U;

    CMDC_FN_ENTRY("CMDC_API_Init");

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
        CMDC_GetInitCounter( &lInitCounter );
    
        if( lInitCounter == 0U)
        {
            if(CMDC_IsPbInitialized() == false)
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
                else if (Cmdc_CacheInit() != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("Cmdc_CacheInit failed"));
                }
                /* Initialize HTTP */
                else if (Cmdc_CommunicationInit() != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("Cmdc_CommunicationInit failed"));
                    initFailure = CMDC_COMMUNICATION_INIT_FAILURE;
                    status = CMDC_API_STATUS_FAILED;
                }
                else if( true == CMDC_IsClientInfoSet() )
                {
                    CMDC_freeStbId();
                    CMDC_freeHouseHoldId();
                }
                else
                {
                    /*To keep MISRA happy */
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
            CMDC_IncrementInitCounter();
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

SYSTEM_STATUS CMDC_API_Terminate(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_OK;
    uint32_t      lInitCounter = 0U;

    CMDC_FN_ENTRY("CMDC_API_Terminate");

    /* Lock the Mutex */
    if (SYSTEMUTIL_THR_MutexLock(&cmdcInitMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock mutex"));
        status = CMDC_API_STATUS_FAILED;
    }
    else
    {
        status = CMDC_DecrementInitCounter( &lInitCounter );

        if( CMDC_API_STATUS_OK == status )
        {
            
            if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexDestroy(&cmdcMonitorErrMutex))
            {
                CMDC_LOG_ERROR(("Monitor Err Mutex destroy Failed"));
            }

            if( lInitCounter == 0U )
            {
                if(CMDC_IsPbInitialized() == false)
                {
                    CMDC_FreeCmdcServerLocation();
                    /* Terminating RCM */

                    /* Terminate HTTP */
                    if (Cmdc_CommunicationTerm() != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Cmdc_CommunicationTerm failed"));
                        status = CMDC_API_STATUS_FAILED;
                    }
                    else if (Cmdc_CacheTerm() != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Cmdc_CacheTerm failed"));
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
                        CMDC_LOG_INFO(("CMDC_API_Terminate Success"));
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

SYSTEM_STATUS CMDC_RegisterClientComponent(uint8_t                       *component_name,
                                           CMDC_ClientRegister_Handle    *clientHandle,
                                           uint32_t                      number_of_config_data,
                                           CMDC_API_Client_Config_Data_t *configDataArr)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_RegisterClientComponent");

    configDataArr = configDataArr; /* To keep Misra happy */
    if ((component_name == NULL) || (clientHandle == NULL) || ((number_of_config_data != 0U) && (configDataArr == NULL)))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if (Cmdc_AddClient(component_name, clientHandle, 0U) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_AddClient failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Client %s successfully registered; clientHandle = 0x%x", component_name, *clientHandle));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_UnRegisterClientComponent(CMDC_ClientRegister_Handle clientHandle)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_UnRegisterClientComponent");

    if (CMDC_IsInitialized() == false)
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


SYSTEM_STATUS CMDC_API_SetServerLocation(SYSTEMSTRING_Handle location)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_FAILED;
    uint8_t         lsecurityScheme = 0U ;
    uint8_t         *lServerLocation = NULL;

    CMDC_FN_ENTRY("CMDC_API_SetServerLocation");

    if (location == SYSTEMSTRING_NULL_HANDLE)
    {
        CMDC_LOG_ERROR(("Invalid parameter passed"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if (Cmdc_GetStringFromHandle(location, &lServerLocation) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed"));
    }
    else
    {
        if(lServerLocation)
        {
            /* The agreed upon string looks like this :http://host:port?securityscheme=DRM_SCHEME or
             http://host:port   */
            CMDC_LOG_INFO(("CMDC server location before stripping the security schem = %s", lServerLocation));
            CMDC_setCmdcServerLocation(lServerLocation);
            CMDC_Reset_Host_Server_And_Security_Scheme();
            if(strstr((char *)lServerLocation, "securityscheme="))
            {
                 /* g_securityScheme is used by the evolution to identify the security scheme(in communication) */
                 lsecurityScheme = (uint8_t)CMDC_Get_Security_Scheme(lServerLocation);
                 lStatus = CMDC_Update_Security_Scheme((cmdc_security_scheme_t)lsecurityScheme);
                 CMDC_LOG_INFO(("Upated the drm security scheme %d", lsecurityScheme));
                 Cmdc_UpdateSecurityHeader();
            }
            CMDC_FREE(lServerLocation);
            lStatus = CMDC_API_STATUS_OK;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS CMDC_API_SetServerDetails(SYSTEMSTRING_Handle location, uint32_t timeout, uint8_t retries)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_FAILED;
    uint8_t         lsecurityScheme = CMDC_SECURITY_SCHEME_UNDEF;
    uint8_t         *lServerLocation = NULL;

    CMDC_FN_ENTRY("CMDC_API_SetServerDetails");

    if (location == SYSTEMSTRING_NULL_HANDLE)
    {
        CMDC_LOG_ERROR(("Invalid parameter passed"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if (Cmdc_GetStringFromHandle(location, &lServerLocation) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed"));
    }
    else
    {
       if(lServerLocation)
        {
            /* The agreed upon string looks like this :http://host:port?securityscheme=DRM_SCHEME or
             http://host:port   */
            CMDC_LOG_INFO(("CMDC server location before stripping the security schem = %s", lServerLocation));
            CMDC_Reset_Host_Server_And_Security_Scheme();
            if(strstr((char *)lServerLocation, "securityscheme="))
            {
                 /* g_securityScheme is used by the evolution to identify the security scheme(in communication) */
                 lsecurityScheme = (uint8_t)CMDC_Get_Security_Scheme(lServerLocation);
                 lStatus = CMDC_Update_Security_Scheme((cmdc_security_scheme_t)lsecurityScheme);
                 CMDC_LOG_INFO(("Upated the dmc security scheme %d", lsecurityScheme));
                 Cmdc_UpdateSecurityHeader();
            }
                    
            g_cmdcInternalServerTimeout = timeout;
            g_cmdcInternalServerRetries = retries;

            CMDC_LOG_INFO(("CMDC server location = %s --- timeout = %d --- retries = %d", lServerLocation, g_cmdcInternalServerTimeout, g_cmdcInternalServerRetries));
            CMDC_FREE(lServerLocation);
            lStatus = CMDC_API_STATUS_OK;
        }

    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS CMDC_API_SetLocalizationInformation(const CMDC_API_Localization_Info_t *localization_info)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_FAILED;
    uint8_t         *lRegionId = NULL;
    uint8_t         *lCatalogueId = NULL;

    CMDC_FN_ENTRY("CMDC_API_SetLocalizationInformation");

    if (localization_info == NULL)
    {
        CMDC_LOG_ERROR(("Invalid parameter passed"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else
    {
        lRegionId = CMDC_MALLOC(CMDC_REGION_ID_MAX_LEN);
        if(NULL != lRegionId)
        {
            memset(lRegionId, 0, (size_t)CMDC_REGION_ID_MAX_LEN);
            sprintf((char *)lRegionId, "%d~%d~%d~%d", localization_info->country, localization_info->province, localization_info->city, localization_info->network_id);
            CMDC_LOG_INFO(("lRegionId = %s", lRegionId));
            CMDC_setRegionId(lRegionId);
            CMDC_FREE(lRegionId);
        }

        CMDC_setNetworkId((uint16_t) localization_info->network_id);

        lCatalogueId = CMDC_MALLOC(128);

        if(NULL != lCatalogueId)
        {
            memset(lCatalogueId, 0, (size_t)128);
            if(localization_info ->catalogue_id  !=  CMDC_API_CATALOG_ID_UNDEFINED)
            {
                sprintf((char *) lCatalogueId, "%d",(uint16_t)localization_info->catalogue_id);
            }
            else
            {
                memset((char *)lCatalogueId, '\0', sizeof(lCatalogueId));
            }
            CMDC_setCatalogueId(lCatalogueId);
            CMDC_FREE(lCatalogueId);
        }

        lStatus = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS CMDC_API_SetClientInfo(SYSTEMSTRING_Handle stb_id, SYSTEMSTRING_Handle household_id)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    uint8_t       *lStr1 = NULL;
    uint8_t       *lStr2 = NULL;
    uint32_t      strSize = 0U;

    CMDC_FN_ENTRY("CMDC_API_SetClientInfo");

    do
    {
        if(CMDC_IsInitialized() == false)
        {
            CMDC_LOG_ERROR(("CMDC is not initialized"));
            break;
        }

        if(Cmdc_GetStringFromHandle(stb_id, &lStr1) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed"));
            break;
        }
        
        strSize = strlen((char *)lStr1);
        lStr2 = (uint8_t *)HTTP_API_Escape((const char *)lStr1, (int)strSize);
        strSize = ((uint32_t)strlen((const char *)lStr2)) + 1U;

        lStatus = CMDC_setStbId(lStr2);

        HTTP_API_Free((char *)lStr2);

        CMDC_FREE(lStr1);
        
        if(CMDC_API_STATUS_OK != lStatus)
        {
            break;
        }
        
        if (Cmdc_GetStringFromHandle(household_id, &lStr1) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed"));
            break;
        }
        
        strSize = strlen((char *)lStr1);
        lStr2 = (uint8_t *)HTTP_API_Escape((const char *)lStr1, (int)strSize);
        strSize = ((uint32_t)strlen((const char *)lStr2)) + 1U;
        lStatus = CMDC_setHouseHoldId(lStr2);

        HTTP_API_Free((char *)lStr2);
        CMDC_FREE(lStr1);
        
        if(CMDC_API_STATUS_OK != lStatus)
        {
            break;
        }

        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS CMDC_API_ConfigureRandomizeTimeRange(uint32_t  randomize_min_val, uint32_t randomize_max_val)
{

    CMDC_FN_ENTRY("CMDC_API_ConfigureRandomizeTimeRange");

    g_randomize_min_val = randomize_min_val;
    g_randomize_max_val = randomize_max_val;

    CMDC_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}


SYSTEM_STATUS CMDC_API_Classification_Request(CMDC_API_Request_Handle             *handle,
                                              CMDC_ClientRegister_Handle          client_registered_handle,
                                              CMDC_API_RetrievalListenerCb        callback,
                                              CMDC_API_Classification_Request_t   *request,
                                              CMDC_API_UserTag                    user_tag)
{
    SYSTEM_STATUS           lStatus   = CMDC_API_STATUS_FAILED;
    void                    *lRequest = NULL;
    Cmdc_Request_Params_t   lRequestParams = {0U};
    CMDC_API_Response_t     *lResponse = NULL;
    CMDC_API_Boolean_Type_t defaultFilterRequest;

    CMDC_FN_ENTRY("CMDC_API_Classification_Request");

    if ((handle == NULL) || (callback == NULL) || (request == NULL))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if (CMDC_IsServerLocationSet() == false)
    {
        CMDC_LOG_ERROR(("CMDC server location is not set"));
    }
    else if (Cmdc_IsClientRegistered(client_registered_handle) == false)
    {
        CMDC_LOG_ERROR(("Client is not registered"));
    }
    else
    {
        switch (request->requestType)
        {
            case CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL:
                lRequest            = &request->request_tag.classificationDetail;
                lRequestParams.lang = request->request_tag.classificationDetail.lang;
                break;

            case CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY:
                lRequest            = &request->request_tag.classificationHierarchy;
                lRequestParams.lang = request->request_tag.classificationHierarchy.lang;
                if (request->request_tag.classificationHierarchy.parentClassificationId != SYSTEMLOCATOR_NULL_HANDLE)
                {
                    if (SYSTEMLOCATOR_GetType(request->request_tag.classificationHierarchy.parentClassificationId, &lRequestParams.locatorType) != SYSTEMLOCATOR_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetType failed"));
                    }
                }
                else
                {
                    lRequestParams.locatorType = SYSTEMLOCATOR_TYPE_VOD_ASSET;
                }
                break;

            case CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH:
                lRequest            = &request->request_tag.classificationSearchOnChannel;
                lRequestParams.lang = request->request_tag.classificationSearchOnChannel.lang;
                break;

            default:
                CMDC_LOG_ERROR(("Invalid classification request"));
                lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
                break;
        }

        if (lStatus == CMDC_API_STATUS_INVALID_PARAMETER)
        {
            CMDC_LOG_ERROR(("Classification request failed"));
        }
        else
        {
            if (CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY == request->requestType)
            {
                /*
                    if expand = 1, check if same command was sent and answer is in the cache
                            yes - send the response from cache
                            no - clear the cache(if present) and make a new request
                       expand = 0, check if the Classification id is in cache;
                            yes - retrieve the children classification 
                            no - clear the cache and make a new request 
                */

                CMDC_LOG_INFO(("Classification Hierarchy request; expanded = %d", request->request_tag.classificationHierarchy.expanded));
                if (1 == request->request_tag.classificationHierarchy.expanded)
                {
                    uint8_t *lRequestURL = NULL;
                    SYSTEM_STATUS    foundRequest = CMDC_API_STATUS_FAILED;

                    /* check if same command was sent and answer is in the cache (compare URL and response) */
                    if ((lRequestURL = CMDC_MALLOC(CMDC_MAX_URL_LEN)) == NULL)
                    {
                        CMDC_LOG_WARN(("Cannot allocate buffer for URL request"));
                    }
                    else if (Cmdc_FormRequestURL(request->requestType, lRequest, lRequestURL) != CMDC_API_STATUS_INVALID_PARAMETER)
                    {
                        foundRequest = Cmdc_CacheSearchByRequestURL(lRequestURL,
                                                                    &lResponse, 
                                                                    &defaultFilterRequest);
                    }
                    else
                    {
                        /*To keep misra happy */
                    }

                    if (lRequestURL != NULL)
                    {
                        CMDC_FREE(lRequestURL);
                    }

                    if (CMDC_API_STATUS_OK == foundRequest)
                    {
                        CMDC_LOG_INFO(("Previous request in cache. Send response"));

                        /* Send the response from cache */
                        Cmdc_CacheSendResponse(handle, lResponse, callback, user_tag);
                        lStatus = CMDC_API_STATUS_OK;
                    }
                    else
                    {
                        if (Cmdc_CacheClear() != CMDC_API_STATUS_OK)
                        {
                            CMDC_LOG_ERROR(("Cmdc_CacheClear failed"));
                        }
                    }
                }
                else if (0 == request->request_tag.classificationHierarchy.expanded)
                {
                    if (CMDC_API_STATUS_OK == Cmdc_CacheSearch(request->request_tag.classificationHierarchy.parentClassificationId, 
                                                               &lResponse, 
                                                               &defaultFilterRequest))
                    {
                        if (CMDC_API_BOOLEAN_TRUE == request->request_tag.classificationHierarchy.defaultFilter)
                        {
                            CMDC_LOG_INFO(("Current request is defaultFilter"));

                            if (CMDC_API_BOOLEAN_TRUE == defaultFilterRequest)
                            {
                                CMDC_LOG_INFO(("Previous request is defaultFilter. Send response"));

                                /* Response in cache comes from a defaultFilter.
                                 * Send the response from cache 
                                 */
                                Cmdc_CacheSendResponse(handle, lResponse, callback, user_tag);
                                lStatus = CMDC_API_STATUS_OK;
                            }
                            else
                            {
                                CMDC_LOG_INFO(("Previous request is not defaultFilter. filter data from cache and send response"));

                                /* Response in cache doesn't come from a defaultFilter.
                                 * Filter default content and send the response from cache 
                                 */
                                if (Cmdc_CacheClassificationHierarchyDefaultFilter(&lResponse) != CMDC_API_STATUS_OK)
                                {
                                    CMDC_LOG_WARN(("Cmdc_CacheClassificationHierarchyDefaultFilter failed"));
                                }
                                else
                                {
                                    /* Send the response from cache */
                                    Cmdc_CacheSendAndDeleteResponse(handle, lResponse, callback, user_tag);
                                }
                                lStatus = CMDC_API_STATUS_OK;
                            }
                        }
                        else
                        {
                            CMDC_LOG_INFO(("Current request is not defaultFilter"));

                            if (CMDC_API_BOOLEAN_TRUE == defaultFilterRequest)
                            {
                                CMDC_LOG_INFO(("Previous request is defaultFilter. flush cache and send request"));

                                /* Cache was made by a defaultFilter request, flush cache and re-send the request */
                                /* Send the response from cache */
                                if (Cmdc_CacheClear() != CMDC_API_STATUS_OK)
                                {
                                    CMDC_LOG_ERROR(("Cmdc_CacheClear failed"));
                                }
                            }
                            else
                            {
                                CMDC_LOG_INFO(("Previous request is not defaultFilter. Send response"));
                                Cmdc_CacheSendResponse(handle, lResponse, callback, user_tag);
                                lStatus = CMDC_API_STATUS_OK;
                            }
                        }
                    }
                    else
                    {
                        if (Cmdc_CacheClear() != CMDC_API_STATUS_OK)
                        {
                            CMDC_LOG_ERROR(("Cmdc_CacheClear failed"));
                        }
                    }
                }
                else
                {
                }
            }

            if (CMDC_API_STATUS_FAILED == lStatus)
            {
                if (Cmdc_AddClientRequest(handle, client_registered_handle, request->requestType,
                                          &lRequestParams, lRequest, callback, user_tag, false, 0U) != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("Cmdc_AddClientRequest failed"));
                }
                else
                {
                    CMDC_LOG_INFO(("Classification request of client 0x%x is successful; requestHandle = 0x%x", client_registered_handle, *handle));
                    lStatus = CMDC_API_STATUS_OK;
                }
            }
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS CMDC_API_CancelRequest(CMDC_API_Request_Handle request_handle, CMDC_ClientRegister_Handle client_registered_handle)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_CancelRequest");

    if (CMDC_IsInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if (CMDC_IsServerLocationSet() == false)
    {
        CMDC_LOG_ERROR(("CMDC server location is not set"));
    }
    else if (Cmdc_IsClientRegistered(client_registered_handle) == false)
    {
        CMDC_LOG_ERROR(("Client is not registered"));
    }
    else if (Cmdc_CancelClientRequest(request_handle, client_registered_handle) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_CancelClientRequest failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Request 0x%x of client 0x%x successfully canceled", request_handle, client_registered_handle));
        lStatus = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS CMDC_API_Popular_Search_Request(CMDC_API_Request_Handle             *handle,
                                              CMDC_ClientRegister_Handle          client_registered_handle,
                                              CMDC_API_RetrievalListenerCb        callback,
                                              CMDC_API_Popular_Search_Request_t   *request,
                                              CMDC_API_UserTag                    user_tag)
{
    SYSTEM_STATUS           lStatus = CMDC_API_STATUS_FAILED;
    Cmdc_Request_Params_t   lRequestParams = {0U};

    CMDC_FN_ENTRY("CMDC_API_Popular_Search_Request");

    request = request; /* To keep Misra happy */

    if ((handle == NULL) || (callback == NULL) || (request == NULL))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if (CMDC_IsServerLocationSet() == false)
    {
        CMDC_LOG_ERROR(("CMDC server location is not set"));
    }
    else if (Cmdc_IsClientRegistered(client_registered_handle) == false)
    {
        CMDC_LOG_ERROR(("Client is not registered"));
    }
    else
    {
        lRequestParams.lang = request->lang;
        if (Cmdc_AddClientRequest(handle, client_registered_handle, CMDC_API_RETRIEVAL_TYPE_POPULAR_SEARCHES, &lRequestParams, request, callback, user_tag,false,0U) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_AddClientRequest failed"));
        }
        else
        {
            CMDC_LOG_INFO(("Popular search request of client 0x%x is successful; requestHandle = 0x%x", client_registered_handle, *handle));
            lStatus = CMDC_API_STATUS_OK;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS CMDC_API_Content_Recommendation_Request(CMDC_API_Request_Handle                     *handle,
                                                      CMDC_ClientRegister_Handle                  client_registered_handle,
                                                      CMDC_API_RetrievalListenerCb                callback,
                                                      CMDC_API_Content_Recommendation_Request_t   *request,
                                                      CMDC_API_UserTag                            user_tag)
{
    SYSTEM_STATUS         lStatus = CMDC_API_STATUS_FAILED;
    void                  *lRequest = NULL;
    Cmdc_Request_Params_t lRequestParams = {0U};

    CMDC_FN_ENTRY("CMDC_API_Content_Recommendation_Request");

    if ((handle == NULL) || (callback == NULL) || (request == NULL))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if (CMDC_IsServerLocationSet() == false)
    {
        CMDC_LOG_ERROR(("CMDC server location is not set"));
    }
    else if (Cmdc_IsClientRegistered(client_registered_handle) == false)
    {
        CMDC_LOG_ERROR(("Client is not registered"));
    }
    else if (CMDC_IsClientInfoSet() == false)
    {
        CMDC_LOG_ERROR(("Client info is not set"));
    }
    else
    {
        switch (request->requestType)
        {
            case CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE:
                lRequest                    = &request->request_tag.contentRecommendedByPref;
                lRequestParams.lang         = request->request_tag.contentRecommendedByPref.lang;
                lRequestParams.contentSize  = request->request_tag.contentRecommendedByPref.contentSize;
                break;

            case CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_CONTEXT:
                lRequest                    = &request->request_tag.contentRecommendedByContext;
                lRequestParams.lang         = request->request_tag.contentRecommendedByContext.lang;
                lRequestParams.contentSize  = request->request_tag.contentRecommendedByContext.contentSize;
                break;

            case CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING:
                lRequest             = &request->request_tag.rateContent;
                lRequestParams.lang  = SYSTEMLANG_NONE;
                break;

            case CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING_POST:
                lRequest             = &request->request_tag.ratePostContent;
                lRequestParams.lang  = SYSTEMLANG_NONE;
                break;

            default:
                CMDC_LOG_ERROR(("Invalid content recommendation request"));
                lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
                break;
        }

        if (lStatus == CMDC_API_STATUS_INVALID_PARAMETER)
        {
            CMDC_LOG_ERROR(("Content recommendation request failed"));
        }
        else
        {
            if(lRequestParams.contentSize == CMDC_API_CONTENT_SIZE_UNDEF)
            {
                lRequestParams.contentSize = CMDC_API_CONTENT_SIZE_BASIC;
            }
            if(Cmdc_GetRecommendRequestParams(request, &lRequestParams) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_GetRecommendRequestParams failed"));
            }
            else
            {
                if (Cmdc_AddClientRequest(handle, client_registered_handle, request->requestType,
                                          &lRequestParams, lRequest, callback, user_tag,false,0U) != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("Cmdc_AddClientRequest failed"));
                }
                else
                {
                    CMDC_LOG_INFO(("Content recommendation request of client 0x%x is successful; requestHandle = 0x%x", client_registered_handle, *handle));
                    lStatus = CMDC_API_STATUS_OK;
                }
            }
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS CMDC_API_Content_Request(CMDC_API_Request_Handle          *handle,
                                       CMDC_ClientRegister_Handle       client_registered_handle,
                                       CMDC_API_RetrievalListenerCb     callback,
                                       CMDC_API_Content_Request_t       *request,
                                       CMDC_API_UserTag                 user_tag)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_FAILED;
    void                        *lRequest = NULL;
    Cmdc_Request_Params_t       lRequestParams = {0U};

    CMDC_FN_ENTRY("CMDC_API_Content_Request");

    if ((handle == NULL) || (callback == NULL) || (request == NULL))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if (CMDC_IsServerLocationSet() == false)
    {
        CMDC_LOG_ERROR(("CMDC server location is not set"));
    }
    else if (Cmdc_IsClientRegistered(client_registered_handle) == false)
    {
        CMDC_LOG_ERROR(("Client is not registered"));
    }
    else if ((request->requestType != CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION) &&
             (CMDC_IsClientInfoSet() == false))
    {
        CMDC_LOG_ERROR(("Client info is not set"));
    }
    else
    {
        switch (request->requestType)
        {
            case CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL:
                lRequest                = &request->request_tag.contentDetail;
                lRequestParams.lang     = request->request_tag.contentDetail.lang;
                lRequestParams.productRetrievalType = request->request_tag.contentDetail.productRetrievalType;
                lRequestParams.contentSize = request->request_tag.contentDetail.contentSize;
                if (SYSTEMLOCATOR_GetType(request->request_tag.contentDetail.contentInstanceIdList[0], &lRequestParams.locatorType) != SYSTEMLOCATOR_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetType failed"));
                }
                break;

            case CMDC_API_RETRIEVAL_TYPE_CONTENT_SEARCH:
                lRequest                = &request->request_tag.contentSearch;
                lRequestParams.lang     = request->request_tag.contentSearch.filterParameters.lang;
                lRequestParams.productRetrievalType = request->request_tag.contentSearch.filterParameters.productRetrievalType;
                lRequestParams.contentSize = request->request_tag.contentSearch.filterParameters.contentSize;
                lRequestParams.locatorType = SYSTEMLOCATOR_TYPE_INVALID;
                break;

            case CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION:
                lRequest            = &request->request_tag.contentSuggestion;
                lRequestParams.lang = request->request_tag.contentSuggestion.filterParameters.lang;
                break;

            case CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST:
                lRequest                    = &request->request_tag.contentList;
                lRequestParams.lang         = request->request_tag.contentList.filterParameters.lang;
                if (request->request_tag.contentList.filterParameters.contentSize != CMDC_API_CONTENT_SIZE_UNDEF)
                {
                    lRequestParams.contentSize = request->request_tag.contentList.filterParameters.contentSize;
                }
                else
                {
                    lRequestParams.contentSize = CMDC_API_CONTENT_SIZE_STANDARD;
                }

                if (request->request_tag.contentList.contentId != SYSTEMLOCATOR_NULL_HANDLE)
                {
                    if (SYSTEMLOCATOR_GetType(request->request_tag.contentList.contentId, &lRequestParams.locatorType) != SYSTEMLOCATOR_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetType failed"));
                    }
                }
                else if (request->request_tag.contentList.filterParameters.classificationId != SYSTEMLOCATOR_NULL_HANDLE)
                {
                    if (SYSTEMLOCATOR_GetType(request->request_tag.contentList.filterParameters.classificationId, &lRequestParams.locatorType) != SYSTEMLOCATOR_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetType failed"));
                    }
                }
                else
                {
                    lRequestParams.locatorType = SYSTEMLOCATOR_TYPE_INVALID;
                }
                break;


            case CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER:
                lRequest                = &request->request_tag.contentGroupMember;
                lRequestParams.lang     = request->request_tag.contentGroupMember.lang;
                lRequestParams.productRetrievalType = request->request_tag.contentGroupMember.productRetrievalType;
                lRequestParams.contentSize = request->request_tag.contentGroupMember.contentSize;
                lRequestParams.locatorType = SYSTEMLOCATOR_TYPE_INVALID;
                break;

            case CMDC_API_RETRIEVAL_TYPE_CONTENT_NEXT_GROUP_MEMBER:
                lRequest                    = &request->request_tag.contentNextGroupMember;
                lRequestParams.lang         = request->request_tag.contentNextGroupMember.lang;
                lRequestParams.productRetrievalType = request->request_tag.contentNextGroupMember.productRetrievalType;
                lRequestParams.contentSize = request->request_tag.contentNextGroupMember.contentSize;
                lRequestParams.locatorType = SYSTEMLOCATOR_TYPE_INVALID;
                break;

            case CMDC_API_RETRIEVAL_TYPE_PRODUCT_CONTENT_LIST:
                lRequest                    = &request->request_tag.productContentList;
                lRequestParams.lang         = request->request_tag.productContentList.lang;
                if (request->request_tag.productContentList.contentSize != CMDC_API_CONTENT_SIZE_UNDEF)
                {
                    lRequestParams.contentSize = request->request_tag.productContentList.contentSize;
                }
                else
                {
                    lRequestParams.contentSize = CMDC_API_CONTENT_SIZE_STANDARD;
                }
                break;

            case CMDC_API_RETRIEVAL_TYPE_CONTENT_BOOKMARK:
                lRequest            = &request->request_tag.contentBookMark;
                lRequestParams.lang = SYSTEMLANG_NONE;
                break;

            default:
                CMDC_LOG_ERROR(("Invalid content request type"));
                lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
                break;
        }

        if(lRequestParams.contentSize == CMDC_API_CONTENT_SIZE_UNDEF)
        {
            lRequestParams.contentSize = CMDC_API_CONTENT_SIZE_STANDARD;
        }

        if (lStatus == CMDC_API_STATUS_INVALID_PARAMETER)
        {
            CMDC_LOG_ERROR(("Content request failed"));
        }
        else
        {
            if (Cmdc_AddClientRequest(handle, client_registered_handle, request->requestType,
                                      &lRequestParams, lRequest, callback, user_tag,request->useRandom,request->randomPeriod) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_AddClientRequest failed"));
            }
            else
            {
                CMDC_LOG_INFO(("Content request of client 0x%x is successful; requestHandle = 0x%x", client_registered_handle, *handle));
                lStatus = CMDC_API_STATUS_OK;
            }
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS CMDC_API_Product_Request(CMDC_API_Request_Handle      *handle,
                                       CMDC_ClientRegister_Handle   client_registered_handle,
                                       CMDC_API_RetrievalListenerCb callback,
                                       CMDC_API_Product_Request_t   *request,
                                       CMDC_API_UserTag             user_tag)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_FAILED;
    void                        *lRequest = NULL;
    Cmdc_Request_Params_t       lRequestParams = {0U};

    CMDC_FN_ENTRY("CMDC_API_Product_Request");

    if ((handle == NULL) || (callback == NULL) || (request == NULL))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if (CMDC_IsServerLocationSet() == false)
    {
        CMDC_LOG_ERROR(("CMDC server location is not set"));
    }
    else if (Cmdc_IsClientRegistered(client_registered_handle) == false)
    {
        CMDC_LOG_ERROR(("Client is not registered"));
    }
    else if (CMDC_IsClientInfoSet() == false)
    {
        CMDC_LOG_ERROR(("Client info is not set"));
    }
    else
    {
        switch (request->requestType)
        {
            case CMDC_API_RETRIEVAL_TYPE_CONTENT_PRODUCT_LIST:
                lRequest = &request->request_tag.contentProductList;
                if(request->request_tag.contentProductList.contentInstanceIdList == NULL)
                {
                    lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
                }
                else if(SYSTEMLOCATOR_GetType(request->request_tag.contentProductList.contentInstanceIdList[0], &lRequestParams.locatorType) != SYSTEMLOCATOR_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetType failed"));
                    lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
                }
                else
                {
                    /*To Keep Misra Happy*/
                }
                lRequestParams.productRetrievalType = request->request_tag.contentProductList.productRetrievalType;
                break;

            case CMDC_API_RETRIEVAL_TYPE_PRODUCT_DETAIL:
                lRequest = &request->request_tag.productDetail;
                if(request->request_tag.productDetail.productIdList != NULL)
                {
                    if(SYSTEMLOCATOR_GetType(request->request_tag.productDetail.productIdList[0], &lRequestParams.locatorType) != SYSTEMLOCATOR_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetType failed"));
                    }
                }
                lRequestParams.lang = request->request_tag.productDetail.lang;
                break;

            case CMDC_API_RETRIEVAL_TYPE_PURCHASE_PRODUCT:
                lRequest = &request->request_tag.purchaseProduct;
                break;

            case CMDC_API_RETRIEVAL_TYPE_RESERVE_PRODUCT:
                lRequest = &request->request_tag.reserveProduct;
                break;

            default:
                CMDC_LOG_ERROR(("Invalid content recommendation request"));
                lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
                break;
        }

        if(lStatus != CMDC_API_STATUS_INVALID_PARAMETER)
        {
            if (Cmdc_AddClientRequest(handle, client_registered_handle, request->requestType,
                                      &lRequestParams, lRequest, callback, user_tag,false,0U) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_AddClientRequest failed"));
            }
            else
            {
                CMDC_LOG_INFO(("product request of client 0x%x is successful; requestHandle = 0x%x", client_registered_handle, *handle));
                lStatus = CMDC_API_STATUS_OK;
            }
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS CMDC_API_Constructor_Request_Object(CMDC_API_Retrieval_Type_t request_type,
                                                  void *object)
{
    SYSTEM_STATUS  lStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_API_Constructor_Request_Object");

    if ((request_type <= CMDC_API_RETRIEVAL_TYPE_UNDEF) || (request_type >= CMDC_API_RETRIEVAL_TYPE_LAST) || (object == NULL))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else
    {
        if(g_intializeReqArr[request_type] != NULL)
        {
            g_intializeReqArr[request_type](object);
        }
        lStatus = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS CMDC_API_Promotion_Request(CMDC_API_Request_Handle      *handle,
                                         CMDC_ClientRegister_Handle   client_registered_handle,
                                         CMDC_API_RetrievalListenerCb callback,
                                         CMDC_API_Promotion_Request_t *request,
                                         CMDC_API_UserTag             user_tag)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_FAILED;
    void                        *lRequest = NULL;
    Cmdc_Request_Params_t       lRequestParams = {0U};

    CMDC_FN_ENTRY("CMDC_API_Promotion_Request");

    if ((handle == NULL) || (callback == NULL) || (request == NULL))
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_IsInitialized() == false)
    {
        CMDC_LOG_ERROR(("CMDC is not initialized"));
    }
    else if (CMDC_IsServerLocationSet() == false)
    {
        CMDC_LOG_ERROR(("CMDC server location is not set"));
    }
    else if (Cmdc_IsClientRegistered(client_registered_handle) == false)
    {
        CMDC_LOG_ERROR(("Client is not registered"));
    }
    else
    {
        switch (request->requestType)
        {
            case CMDC_API_RETRIEVAL_TYPE_REDEEM_COUPON:
                lRequest        = &request->request_tag.redeemCoupon;
                break;

            case CMDC_API_RETRIEVAL_TYPE_BUNDLE_PROPOSAL:
                lStatus = CMDC_API_STATUS_NOT_SUPPORTED;
                break;

            case CMDC_API_RETRIEVAL_TYPE_GET_MESSAGE:
                lRequest        = &request->request_tag.getMessage;
                lRequestParams.lang = request->request_tag.getMessage.lang;
                if ((request->request_tag.getMessage.num_of_classifIds > 0U)
                            && (request->request_tag.getMessage.classificationIdList != NULL))
                {
                    if (SYSTEMLOCATOR_GetType(request->request_tag.getMessage.classificationIdList[0], &lRequestParams.locatorType) != SYSTEMLOCATOR_STATUS_OK)
                    {
                            CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetType failed"));
                    }
                }
                break;

            case CMDC_API_RETRIEVAL_TYPE_CLICK_MESSAGE:
                lStatus = CMDC_API_STATUS_NOT_SUPPORTED;
                break;

            case CMDC_API_RETRIEVAL_TYPE_PROMOTION_MESSAGE:
                lStatus = CMDC_API_STATUS_NOT_SUPPORTED;
                break;

            default:
                CMDC_LOG_ERROR(("Invalid Promotion Request type"));
                lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
                break;
        }

        if ((lStatus == CMDC_API_STATUS_INVALID_PARAMETER)
                    || (lStatus == CMDC_API_STATUS_NOT_SUPPORTED))
        {
            CMDC_LOG_ERROR(("Content request failed"));
        }
        else
        {
            if (Cmdc_AddClientRequest(handle,
                                      client_registered_handle,
                                      request->requestType,
                                      &lRequestParams,
                                      lRequest,
                                      callback,
                                      user_tag,false,0U) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_AddClientRequest failed"));
            }
            else
            {
                CMDC_LOG_INFO(("Content request of client 0x%x is successful; requestHandle = 0x%x",
                                                                                client_registered_handle, *handle));
                lStatus = CMDC_API_STATUS_OK;
            }
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


/*!
 * @brief
 *  This is called by CMDC's client to request for data retrieval from CMDC server
 *  It exposes only one functionality
 *  Service-list acquisition
 * @param[out]
 *  handle Unique identifier to track the request
 * @param[in]
 *  callback Registered by the CMDC's client for response retrieval
 * @param[in]
 *  request Pointer to CMDC_API_Service_Request_t containing the above mentioned request
 * @param[in]
 *  user_tag Client user tag
 * @retval  CMDC_API_STATUS_OK    If request succeeds
 * @retval  CMDC_API_STATUS_FAILED    If fails
 * @retval  CMDC_API_STATUS_INVALID_PARAMETER    If mandatory parameters are missing
 * @pre     CMDC_API_Init() & CMDC_RegisterClientComponent must have been called before.
 * @Sample Query   GET /cmdc/services?&lang=eng&filter=region~25331
 */
SYSTEM_STATUS CMDC_API_Service_Request(CMDC_API_Request_Handle      *handle,
                                       CMDC_ClientRegister_Handle   client_registered_handle,
                                       CMDC_API_RetrievalListenerCb callback,
                                       CMDC_API_Service_Request_t   *request,
                                       CMDC_API_UserTag             user_tag)
{
    SYSTEM_STATUS         lStatus = CMDC_API_STATUS_FAILED;
    Cmdc_Request_Params_t lRequestParams = {0U};

    CMDC_FN_ENTRY("CMDC_API_Service_Request");

    request = request;

    do
    {
        if((request == NULL) || (handle == NULL) || (callback == NULL))
        {
            CMDC_LOG_ERROR(("Invalid parameters passed for CMDC_API_Service_Request"));
            lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            break;
        }

        memset(&lRequestParams, 0, sizeof(Cmdc_Request_Params_t));
        lRequestParams.lang = request->lang;
        lRequestParams.locatorType = SYSTEMLOCATOR_TYPE_INVALID;

        if(CMDC_IsInitialized() == false)
        {
            CMDC_LOG_ERROR(("CMDC is not initialized"));
            break;
        }

        if(CMDC_IsServerLocationSet() == false)
        {
            CMDC_LOG_ERROR(("CMDC server location is not set"));
            break;
        }

        if(Cmdc_IsClientRegistered(client_registered_handle) == false)
        {
            CMDC_LOG_ERROR(("Client is not registered"));
            break;
        }

        if(Cmdc_AddClientRequest(handle,
                                 client_registered_handle,
                                 CMDC_API_RETRIEVAL_TYPE_SERVICE_LIST,
                                 &lRequestParams,
                                 request,
                                 callback,
                                 user_tag,false,0U) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_AddClientRequest failed for CMDC_API_Service_Request"));
            break;
        }

        CMDC_LOG_INFO(("CMDC_API_Service_Request is successful, client = 0x%X, requestHandle = 0x%X",
                       client_registered_handle,
                       *handle));
        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is called by CMDC's client to request for data retrieval from CMDC server
 *  It exposes only one functionality
 *  Schedule Info request for list of services or specific service or specific schedule instance
 * @param[out]
 *  handle Unique identifier to track the request
 * @param[in]
 *  callback Registered by the CMDC's client for response retrieval
 * @param[in]
 *  request Pointer to CMDC_API_Schedule_Request_t containing the above mentioned request
 * @param[in]
 *  user_tag Client user tag
 * @retval  CMDC_API_STATUS_OK    If request succeeds
 * @retval  CMDC_API_STATUS_FAILED    If fails
 * @retval  CMDC_API_STATUS_INVALID_PARAMETER    If mandatory parameters are missing
 * @pre     CMDC_API_Init() & CMDC_RegisterClientComponent  must have been called before.
 * @Sample Query   GET /cmdc/services/schedule/start-time~end-time?lang=eng
 */
SYSTEM_STATUS CMDC_API_Schedule_Request(CMDC_API_Request_Handle      *handle,
                                        CMDC_ClientRegister_Handle   client_registered_handle,
                                        CMDC_API_RetrievalListenerCb callback,
                                        CMDC_API_Schedule_Request_t  *request,
                                        CMDC_API_UserTag             user_tag)
{
    SYSTEM_STATUS         lStatus = CMDC_API_STATUS_FAILED;
    Cmdc_Request_Params_t lRequestParams = {0U};

    CMDC_FN_ENTRY("CMDC_API_Schedule_Request");

    request = request;

    do
    {
        if((request == NULL) || (handle == NULL) || (callback == NULL))
        {
            CMDC_LOG_ERROR(("Invalid parameters passed for CMDC_API_Service_Request"));
            lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            break;
        }

        memset(&lRequestParams, 0, sizeof(Cmdc_Request_Params_t));
        lRequestParams.lang = request->lang;
        lRequestParams.locatorType = SYSTEMLOCATOR_TYPE_INVALID;

        if(CMDC_IsInitialized() == false)
        {
            CMDC_LOG_ERROR(("CMDC is not initialized"));
            break;
        }

        if(CMDC_IsServerLocationSet() == false)
        {
            CMDC_LOG_ERROR(("CMDC server location is not set"));
            break;
        }

        if(Cmdc_IsClientRegistered(client_registered_handle) == false)
        {
            CMDC_LOG_ERROR(("Client is not registered"));
            break;
        }

        if(Cmdc_AddClientRequest(handle,
                                      client_registered_handle,
                                      CMDC_API_RETRIEVAL_TYPE_SCHEDULE_INFO,
                                      &lRequestParams,
                                      request,
                                      callback,
                                      user_tag,false,0U) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_AddClientRequest failed for CMDC_API_Schedule_Request"));
            break;
        }

        CMDC_LOG_INFO(("CMDC_API_Schedule_Request is successful, client = 0x%X, requestHandle = 0x%X",
                       client_registered_handle,
                       *handle));
        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is called by CMDC's client to request for data retrieval from CMDC server
 *  It exposes only one functionality
 *  Used to get detailed time information (utc-time, local timezone offset info)
 * @param[out]
 *  handle Unique identifier to track the request
 * @param[in]
 *  callback Registered by the CMDC's client for response retrieval
 * @param[in]
 *  request Pointer to CMDC_API_Time_Request_t containing the above mentioned request
 * @param[in]
 *  user_tag Client user tag
 * @retval  CMDC_API_STATUS_OK    If request succeeds
 * @retval  CMDC_API_STATUS_FAILED    If fails
 * @retval  CMDC_API_STATUS_INVALID_PARAMETER    If mandatory parameters are missing
 * @pre     CMDC_API_Init() & CMDC_RegisterClientComponent  must have been called before.
 * @Sample Query    GET /cmdc/utility/timeOffset/GBR
 */
SYSTEM_STATUS CMDC_API_Time_Request(CMDC_API_Request_Handle      *handle,
                                    CMDC_ClientRegister_Handle   client_registered_handle,
                                    CMDC_API_RetrievalListenerCb callback,
                                    CMDC_API_Time_Request_t      *request,
                                    CMDC_API_UserTag             user_tag)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    Cmdc_Request_Params_t lRequestParams = {0U};

    CMDC_FN_ENTRY("CMDC_API_Time_Request");

    request = request;

    do
    {
        if((request == NULL) || (handle == NULL) || (callback == NULL))
        {
            CMDC_LOG_ERROR(("Invalid parameters passed for CMDC_API_Service_Request"));
            lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            break;
        }

        memset(&lRequestParams, 0, sizeof(Cmdc_Request_Params_t));
        lRequestParams.lang = SYSTEMLANG_NONE;
        lRequestParams.locatorType = SYSTEMLOCATOR_TYPE_INVALID;

        if(CMDC_IsInitialized() == false)
        {
            CMDC_LOG_ERROR(("CMDC is not initialized"));
        }

        if(CMDC_IsServerLocationSet() == false)
        {
            CMDC_LOG_ERROR(("CMDC server location is not set"));
        }

        if(Cmdc_IsClientRegistered(client_registered_handle) == false)
        {
            CMDC_LOG_ERROR(("Client is not registered"));
        }

        if(Cmdc_AddClientRequest(handle,
                                  client_registered_handle,
                                  CMDC_API_RETRIEVAL_TYPE_TIME_DETAIL_INFO,
                                  &lRequestParams,
                                  request,
                                  callback,
                                  user_tag,false,0U) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_AddClientRequest failed for CMDC_API_Time_Request"));
        }


        CMDC_LOG_INFO(("CMDC_API_Time_Request is successful, client = 0x%X, requestHandle = 0x%X",
                       client_registered_handle,
                       *handle));
        lStatus = CMDC_API_STATUS_OK;

    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}
/** @endcond */

