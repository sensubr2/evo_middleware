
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

#include <string.h>
#include <stdlib.h>
#include <diag_log.h>
#include <memman.h>
#include <memman_api.h>
#include <systemstring.h>
#include <http_api.h>
#include <systemutil_thread.h>

#include "cmdc_hep_api.h"
#include "cmdc_hep_internal.h"
#include "cmdc_hep_communication.h"
#include "cmdc_hep_client_registration.h"
#include "cmdc_hep_filter_sort.h"
#include "cmdc_hep_parambag.h"
#include "cmdc_hep_rcm.h"
#include "cmdc_hep_response.h"
#include "cmdc_hep_req_perf.h"
#include "cmdc_hep_encoder.h"

#if 0
#define CMDC_HEP_PURCHASE_ID_MAX_SIZE        12


#define CMDC_HEP_FreeServerLocation()       do {if (CMDC_HEP_API_GET_SERVER_LOC()){\
                                                CMDC_HEP_FREE(CMDC_HEP_API_GET_SERVER_LOC()); \
                                                CMDC_HEP_API_SET_SERVER_LOC(NULL);}} while(0)

#define CMDC_HEP_FreeHouseHoldId()          do {if (CMDC_HEP_API_GET_HOUSEHOLD_ID()){\
                                                CMDC_HEP_FREE(CMDC_HEP_API_GET_HOUSEHOLD_ID());\
                                                CMDC_HEP_API_SET_HOUSEHOLD_ID(NULL);}} while(0)

#define CMDC_HEP_FreeDeviceId()             do {if (CMDC_HEP_API_GET_DEVICE_ID()){\
                                                CMDC_HEP_FREE(CMDC_HEP_API_GET_DEVICE_ID());\
                                                CMDC_HEP_API_SET_DEVICE_ID(NULL);}} while(0)

#define CMDC_HEP_IsInitialized()            ((CMDC_HEP_API_GET_INIT_COUNTER() > 0U) ? true : false)

#define CMDC_HEP_IsDeviceInfoSet()          (((NULL == CMDC_HEP_API_GET_HOUSEHOLD_ID()) && \
                                                (NULL == CMDC_HEP_API_GET_DEVICE_ID())) ? false : true)

#endif
SYSTEM_STATUS CMDC_HEP_API_Init(void)
{
    SYSTEM_STATUS          status          = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_Init");

    /* Lock the Mutex */
    if (SYSTEMUTIL_THR_MutexLock(&CMDC_HEP_API_GET_INIT_MUTEX()) != SYSTEMUTIL_STATUS_OK)
    {
        /*we can not use diag log here before diag init*/
    }
    else
    {
        status = CMDC_HEP_Init();

        /* Unlock the Mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&CMDC_HEP_API_GET_INIT_MUTEX()) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("Failed to unlock mutex"));
            status = CMDC_HEP_API_STATUS_FAILED;
        }
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_HEP_API_Terminate(void)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_Terminate");

    /* Lock the Mutex */
    if (SYSTEMUTIL_THR_MutexLock(&CMDC_HEP_API_GET_INIT_MUTEX()) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("Failed to lock mutex"));
    }
    else
    {
        if (CMDC_HEP_API_GET_INIT_COUNTER() > 0U)
        {
            CMDC_HEP_API_DECREMENT_INIT_COUNTER();

            if (CMDC_HEP_API_GET_INIT_COUNTER() == 0U)
            {
                CMDC_HEP_FreeServerLocation();
                CMDC_HEP_FreeHouseHoldId();
                CMDC_HEP_FreeDeviceId();
                CMDC_HEP_FreeDeviceIdType();
                /* Termainate the request manager */
                if (CMDC_HEP_RCM_Terminate() != CMDC_HEP_API_STATUS_OK)
                {
                    CMDC_HEP_LOG_ERROR(("CMDC_HEP_RCM_Init failed"));
                }
                /* Termainate the response manager */
                else if (CMDC_HEP_ResponseMgr_Terminate()!= CMDC_HEP_API_STATUS_OK)
                {
                    CMDC_HEP_LOG_ERROR(("CMDC_HEP_ResponseMgr_Init failed"));
                }else if (CMDC_HEP_CommunicationTerm() != CMDC_HEP_API_STATUS_OK)                /* Terminate HTTP */
                {
                    CMDC_HEP_LOG_ERROR(("CMDC_HEP_CommunicationTerm failed"));
                }
                /* Terminate CMDC_HEP internal structures */
                else if (CMDC_HEP_DataStrucTerm() != CMDC_HEP_API_STATUS_OK)
                {
                    CMDC_HEP_LOG_ERROR(("CMDC_HEP_DataStrucTerm failed"));
                }
                /* Terminate CMDC_HEP memory pool */
                else if (CMDC_HEP_MemoryPoolDestroy() != CMDC_HEP_API_STATUS_OK)
                {
                    CMDC_HEP_LOG_ERROR(("CMDC_HEP_MemoryPoolDestroy failed"));
                }
                /* Terminate SystemLocator */
                else if (SYSTEMLOCATOR_Term() != SYSTEMLOCATOR_STATUS_OK)
                {
                    CMDC_HEP_LOG_ERROR(("SYSTEMLOCATOR_Term failed"));
                }
                /* Terminate SystemString */
                else if (SYSTEMSTRING_Term() != SYSTEMSTRING_STATUS_OK)
                {
                    CMDC_HEP_LOG_ERROR(("SYSTEMSTRING_Term failed"));
                }
                /* Terminate MemMan */
                else if (MEMMAN_API_Term() != MEMMAN_API_STATUS_OK)
                {
                    CMDC_HEP_LOG_ERROR(("MEMMAN_API_Term failed"));
                }
                /* Terminate Diag */
                else if (DIAG_LOG_UnregisterTraceSegment(CMDC_HEP_API_GET_DIAG_SEG_ID()) != DIAG_LOG_STATUS_SUCCESS)
                {
                    CMDC_HEP_LOG_ERROR(("DIAG_LOG_UnregisterTraceSegment failed"));
                }
                else if (DIAG_LOG_Term() != DIAG_LOG_STATUS_SUCCESS)
                {
                    CMDC_HEP_LOG_ERROR(("DIAG_LOG_Term failed"));
                }
                else
                {
                    status = CMDC_HEP_API_STATUS_OK;
                    CMDC_HEP_LOG_ERROR(("CMDC_HEP_API_Terminate passed"));
                }
            }
            else
            {
                status = CMDC_HEP_API_STATUS_OK;
            }
        }
        else
        {
            CMDC_HEP_LOG_ERROR(("CMDC_HEP not initialised"));
        }

        /* Unlock the Mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&CMDC_HEP_API_GET_INIT_MUTEX()) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("Failed to unlock mutex"));
            status = CMDC_HEP_API_STATUS_FAILED;
        }
    }

    return status;
}

SYSTEM_STATUS CMDC_HEP_API_SetServerLocation(SYSTEMSTRING_Handle location)
{
    SYSTEM_STATUS   lStatus = CMDC_HEP_API_STATUS_FAILED;
    uint8_t         *lHepInternalServerLocation = NULL;
    
    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_SetServerLocation");

    if (location == SYSTEMSTRING_NULL_HANDLE)
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameter passed"));
        lStatus = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_HEP_IsInitialized() == false)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP is not initialized"));
    }
    else if (CMDC_HEP_GetStringFromHandle(location, &lHepInternalServerLocation) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_GetStringFromHandle failed"));
    }
    else
    {
        CMDC_HEP_FreeServerLocation();
        CMDC_HEP_LOG_INFO(("CMDC server location string before finding the security scheme = %s", lHepInternalServerLocation));
        CMDC_HEP_Reset_Security_Scheme();
        if(strstr((char *)lHepInternalServerLocation, "securityscheme="))
        {
            cmdc_hep_security_scheme_t  sec_scheme = CMDC_HEP_SECURITY_SCHEME_UNDEF;
            sec_scheme = CMDC_HEP_Get_Security_Scheme(lHepInternalServerLocation);
            lStatus = CMDC_HEP_Update_Security_Scheme_And_Server_Location(sec_scheme,lHepInternalServerLocation);
        }
        else
        {
            CMDC_HEP_LOG_INFO(("Security scheme is not present"));
            lStatus = CMDC_HEP_API_STATUS_OK;
        }

        CMDC_HEP_API_SET_SERVER_LOC(lHepInternalServerLocation);
        CMDC_HEP_LOG_INFO(("CMDC_HEP server location is %s", CMDC_HEP_API_GET_SERVER_LOC()));
        lStatus = CMDC_HEP_API_STATUS_OK;
    }
    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS CMDC_HEP_API_RegisterClient( char *component_name,
                                       CMDC_HEP_API_ClientHandle_t *client_handle)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_RegisterClient");

    if ((component_name == NULL) || (client_handle == NULL))
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_HEP_IsInitialized() == false)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP is not initialized"));
    }
    else if (CMDC_HEP_AddClient((uint8_t *)component_name, client_handle) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_AddClient failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Client %s successfully registered; clientHandle = 0x%x", component_name, *client_handle));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_HEP_API_UnRegisterClient(CMDC_HEP_API_ClientHandle_t clientHandle)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_UnRegisterClient");

    if (clientHandle == (CMDC_HEP_API_ClientHandle_t)CMDC_HEP_API_INVALID_HANDLE)
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_HEP_IsInitialized() == false)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP is not initialized"));
    }
    else if (CMDC_HEP_IsClientRegistered(clientHandle) == false)
    {
        CMDC_HEP_LOG_ERROR(("Client is not registered"));
    }
    else
    {
        /* This api call wont fail because we are already checking whether the handle is valid or not */
        (void)CMDC_HEP_RemoveClient(clientHandle);
        
        CMDC_HEP_LOG_INFO(("Client 0x%x successfully unregistered", clientHandle));
        
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_HEP_API_SetDeviceInfo(uint32_t num_config_params,
                                    CMDC_HEP_API_DeviceInfo_t *device_config_params)
{
    SYSTEM_STATUS               status = CMDC_HEP_API_STATUS_FAILED;
    uint32_t                    loopCount;
    CMDC_HEP_API_DeviceInfo_t   *device_info = device_config_params;
    uint8_t                     *hepHouseHoldOrDeviceId = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_SetDeviceInfo");

    if ((num_config_params == 0U) || (device_config_params == NULL))
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
        CMDC_HEP_API_SET_HOUSEHOLD_ID(hepHouseHoldOrDeviceId);
        CMDC_HEP_API_SET_DEVICE_ID(hepHouseHoldOrDeviceId);
        CMDC_HEP_API_SET_DEVICE_ID_TYPE(hepHouseHoldOrDeviceId);
    }
    else if (CMDC_HEP_IsInitialized() == false)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP is not initialized"));
    }
    else
    {
        status = CMDC_HEP_API_STATUS_OK;
        
        /* Assume only one household id and device id would be set by the client otherwise we have to consider the pb */
        for (loopCount = 0U; loopCount < num_config_params; ++loopCount)
        {
            switch(device_info->device_property_id)
            {
                case CMDC_HEP_API_DEVICE_PROPERTY_S_HOUSEHOLD_ID:
                    if (CMDC_HEP_GetStringFromHandle(device_info->device_property_value.str_handles[0], &hepHouseHoldOrDeviceId) != CMDC_HEP_API_STATUS_OK)
                    {
                        CMDC_HEP_LOG_ERROR(("CMDC_HEP_GetStringFromHandle failed for household id"));
                        status = CMDC_HEP_API_STATUS_FAILED;
                    }
                    else
                    {
                        CMDC_HEP_FreeHouseHoldId();
                        CMDC_HEP_API_SET_HOUSEHOLD_ID(hepHouseHoldOrDeviceId);
                    }
                    break;

                case CMDC_HEP_API_DEVICE_PROPERTY_S_DEVICE_ID:
                    if (CMDC_HEP_GetStringFromHandle(device_info->device_property_value.str_handles[0], &hepHouseHoldOrDeviceId) != CMDC_HEP_API_STATUS_OK)
                    {
                        CMDC_HEP_LOG_ERROR(("CMDC_HEP_GetStringFromHandle failed for household id"));
                        status = CMDC_HEP_API_STATUS_FAILED;
                    }
                    else
                    {
                        CMDC_HEP_FreeDeviceId();
                        CMDC_HEP_API_SET_DEVICE_ID(hepHouseHoldOrDeviceId);
                    }
                    break;

                case CMDC_HEP_API_DEVICE_PROPERTY_I_DEVICE_ID_TYPE:

                    if (CMDC_HEP_GetStringFromDeviceIdType(device_info->device_property_value.int_values[0], &hepHouseHoldOrDeviceId) != CMDC_HEP_API_STATUS_OK)
                    {
                        CMDC_HEP_LOG_ERROR(("CMDC_HEP_GetStringFromDeviceIdType failed"));
                        status = CMDC_HEP_API_STATUS_FAILED;
                    }
                    else
                    {
                        CMDC_HEP_FreeDeviceIdType();
                        CMDC_HEP_API_SET_DEVICE_ID_TYPE(hepHouseHoldOrDeviceId);
                    }
                    break;

                default:
                    CMDC_HEP_LOG_ERROR(("Invalid device info filter"));
                    status = CMDC_HEP_API_STATUS_FAILED;
                    break;
            }
            ++device_info;
        }
    }

    if (status == CMDC_HEP_API_STATUS_FAILED)
    {
        CMDC_HEP_FreeHouseHoldId();
        CMDC_HEP_FreeDeviceId();
        CMDC_HEP_FreeDeviceIdType();
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

/*!
 * @brief
 * 1) Destroys a created/performed/cancelled request.
 * 2) Releases all resources associted with the request_handle internally in CMDC_HEP.
 * 3) If the request is performed, but not cancelled yet:
 *   This API implicitly cancels the request and destroys the request
 * 4) request_handle and response_handle are dependant entities.
 *   i) So, to receive the response, Client should retain the request - until he gets callback from CMDC_HEP.
 *   ii) If Caller destroys the request - before he receives callback, then CMDC_HEP will cancel & destroy - both the request and response.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC_HEP
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if request is destroyed successfully.
 * @retval CMDC_HEP_API_STATUS_FAILED - if destroy is failed, because if the request is already destroyed
 *                                or if a request handle is invalid.
 */
SYSTEM_STATUS CMDC_HEP_API_DestroyRequest(CMDC_HEP_API_RequestHandle_t request_handle)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_DestroyRequest");

    if (request_handle == (CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE)
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_HEP_IsInitialized() == false)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP is not initialized"));
    }
    else if (CMDC_HEP_RCM_Request_Destroy(request_handle) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_RCM_Request_Destroy failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("request_handle %x successfully destroyed", request_handle));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

/*!
 * @brief
 *  Destroy Response associated to the CMDC_HEP Client's response handle given to the caller
 *
 * 1) Destroying the response will clean up the response alone. It does not impact anything related to the request.
 * 2) request_handle and response_handle are dependant entities.
 *   i) So, to receive the response, Client should retain the request - until he gets callback from CMDC_HEP.
 *   ii) If caller destroys the request - before he receives callback, then CMDC_HEP will cancel & destroy - both the request and response.
 *
 * @param[in]
 * client_handle - Client's Handle registered with CMDC_HEP
 * @param[in]
 * response_handle - Handle to the response given to the caller in the CMDC_HEP_API_ResponseListenerCb()
 *
 * @retval  CMDC_HEP_API_STATUS_OK       CMDC_HEP_API_Destroy_Response() is successful
 * @retval  CMDC_HEP_API_STATUS_FAILED   CMDC_HEP_API_Destroy_Response() failed
 */
SYSTEM_STATUS CMDC_HEP_API_DestroyResponse( CMDC_HEP_API_ObjectHandle_t response_handle)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_DestroyResponse");

    if (response_handle == (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE)
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_HEP_IsInitialized() == false)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP is not initialized"));
    }
    else if (CMDC_HEP_ResponseMgr_Response_Destroy(response_handle) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_ResponseMgr_Response_Destroy failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("response_handle %x successfully destroyed", response_handle));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS  CMDC_HEP_API_GetPurchaseResponse(    CMDC_HEP_API_ObjectHandle_t  response_handle,
                                                    CMDC_HEP_API_PurchaseTransactionResponse_t     *purchase_response)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_GetPurchaseResponse");

    if ((response_handle == (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE) || (purchase_response == NULL))
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_HEP_IsInitialized() == false)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP is not initialized"));
    }
    else if (CMDC_HEP_ResponseMgr_GetPurchaseResponse(response_handle, purchase_response) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_ResponseMgr_GetPurchaseResponse failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("CMDC_HEP_ResponseMgr_GetPurchaseResponse is success"));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS  CMDC_HEP_API_CreatePurchaseRequest(  CMDC_HEP_API_ClientHandle_t                   client_handle,
                                                    const CMDC_HEP_API_RequestConfigParams_t   *config_param,
                                                    CMDC_HEP_API_RequestHandle_t                  *request_handle,
                                                    uint32_t                                cmdc_hep_purchase_offer_Id)
{
    SYSTEM_STATUS                status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestHandle_t lrequest_handle    = (CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE;
    CMDC_HEP_API_ObjectHandle_t  root_handle        = (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE,
                                 purchase_handle    = (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE,
                                 offer_handle       = (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE;
    SYSTEMSTRING_Handle          purchase_str_handle = SYSTEMSTRING_NULL_HANDLE;
    uint8_t                      purchase_id[CMDC_HEP_PURCHASE_ID_MAX_SIZE] = { 0U };

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_CreatePurchaseRequest");

    if ((config_param == NULL)  \
        || (request_handle == (CMDC_HEP_API_RequestHandle_t)NULL) \
        || ((CMDC_HEP_API_ClientHandle_t)CMDC_HEP_API_INVALID_HANDLE == client_handle))
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_RCM_Create_Request_Handle Invalid Params"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_HEP_IsInitialized() == false)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP is not initialized"));
    }
    else if (CMDC_HEP_IsClientRegistered(client_handle) == false)
    {
        CMDC_HEP_LOG_ERROR(("Client is not registered"));
    }
    else if (CMDC_HEP_IsDeviceInfoSet() == false)
    {
        CMDC_HEP_LOG_ERROR(("Device Info not set"));
    }
    else
    {
        /* Create the request handle */
        (void)CMDC_HEP_RCM_Create_Request_Handle(client_handle, &lrequest_handle);

        if ( CMDC_HEP_RCM_Request_Configure(lrequest_handle,
                                            CMDC_HEP_API_REQUEST_CONFIG_PARAMS,
                                            (void *)config_param) != CMDC_HEP_API_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("CMDC_HEP_RCM_Request_Configure failed"));
        }
        else
        {
            status = CMDC_HEP_CreateRootObj(lrequest_handle, &root_handle);

            if (status == CMDC_HEP_API_STATUS_OK)
            {
                (void)CMDC_HEP_AppendDeviceInfo(root_handle);

                (void)snprintf((char *)purchase_id,(size_t)CMDC_HEP_PURCHASE_ID_MAX_SIZE,"%u",cmdc_hep_purchase_offer_Id);

                if (CMDC_HEP_ConvertStringToHandle(purchase_id, &purchase_str_handle) != CMDC_HEP_API_STATUS_OK)
                {
                    CMDC_HEP_LOG_ERROR(("CMDC_HEP_ConvertStringToHandle failed"));
                }
                else
                {
                    status |= CMDC_HEP_CreateObject(root_handle,
                                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE,
                                                        1U,
                                                        &purchase_handle);

                    status |= CMDC_HEP_CreateObject(purchase_handle,
                                                        CMDC_HEP_API_ENCODE_PROPERTY_OFFER_OBJECT,
                                                        1U,
                                                        &offer_handle);
                    status |= CMDC_HEP_CreateString(offer_handle,
                                                        CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID,
                                                        1U,
                                                        &purchase_str_handle);
                    (void)SYSTEMSTRING_Destroy(purchase_str_handle);
                    *request_handle = lrequest_handle;
                }
            }
        }
        if ((status != CMDC_HEP_API_STATUS_OK) && (lrequest_handle != (CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE) && (request_handle != NULL))
        {
            CMDC_HEP_LOG_ERROR(("Purchase configure failed %d", lrequest_handle));
            (void)CMDC_HEP_RCM_Request_Destroy(lrequest_handle);
            *request_handle = (CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE;
        }
    }
    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS  CMDC_HEP_API_CreateViewedEventRequest(
                                            CMDC_HEP_API_ClientHandle_t           client_handle,
                                            const CMDC_HEP_API_RequestConfigParams_t *config_param,
                                            SYSTEMLOCATOR_Handle            cmdc_hep_purchase_id,
                                            CMDC_HEP_API_RequestHandle_t          *request_handle)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;
#ifndef ENABLE_HEP_PB

    CMDC_HEP_API_RequestHandle_t lrequest_handle = (CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_CreateViewedEventRequest");

    if ((config_param == NULL) || (request_handle == NULL)|| \
            ((CMDC_HEP_API_ClientHandle_t)CMDC_HEP_API_INVALID_HANDLE == client_handle) || (cmdc_hep_purchase_id == SYSTEMLOCATOR_ILLEGAL_HANDLE))
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_API_CreateViewedEventRequest Invalid Params"));
        status = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_HEP_IsInitialized() == false)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP is not initialized"));
    }
    else if (CMDC_HEP_IsClientRegistered(client_handle) == false)
    {
        CMDC_HEP_LOG_ERROR(("Client is not registered"));
    }
    else if (CMDC_HEP_IsDeviceInfoSet() == false)
    {
        CMDC_HEP_LOG_ERROR(("Device Info not set"));
    }
    else
    {
        /* Create the request handle */
        (void)CMDC_HEP_RCM_Create_Request_Handle(client_handle, &lrequest_handle);

        if ( CMDC_HEP_RCM_Request_Configure(lrequest_handle,
                                            CMDC_HEP_API_REQUEST_CONFIG_PARAMS,
                                            (void *)config_param) != CMDC_HEP_API_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("CMDC_HEP_RCM_Request_Configure failed"));
        }
        else
        {
            CMDC_HEP_API_ObjectHandle_t root_handle = (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE;

            uint8_t                    lTempLocStr[CMDC_HEP_MAX_SYSLOC_STRING_SIZE] = { 0U };

            /* Root Node creation */
            if ((status = CMDC_HEP_CreateRootObj(lrequest_handle, &root_handle)) ==  CMDC_HEP_API_STATUS_OK)
            {
                SYSTEMSTRING_Handle     purchase_id_str_handle = SYSTEMSTRING_NULL_HANDLE;

                status = CMDC_HEP_API_STATUS_FAILED;

                (void)CMDC_HEP_AppendDeviceInfo(root_handle);

                if (CMDC_HEP_GetSysLocString(cmdc_hep_purchase_id, SYSTEMLOCATOR_PROPID_S_PURCHASE_ID, lTempLocStr,CMDC_HEP_MAX_SYSLOC_STRING_SIZE) != CMDC_HEP_API_STATUS_OK)
                {
                    CMDC_HEP_LOG_ERROR(("CMDC_HEP_GetSysLocString failed"));
                }
                else if (CMDC_HEP_ConvertStringToHandle(lTempLocStr, &purchase_id_str_handle) != CMDC_HEP_API_STATUS_OK)
                {
                    CMDC_HEP_LOG_ERROR(("CMDC_HEP_ConvertStringToHandle failed"));
                }
                else
                {
                    status = CMDC_HEP_CreateString(root_handle,
                                                        CMDC_HEP_API_ENCODE_PROPERTY_SET_VIEWED_EVENT_S_PURCHASE_ID,
                                                        1U,
                                                        &purchase_id_str_handle);

                    CMDC_HEP_LOG_INFO(("request_handle %x successfully created", lrequest_handle));
                    (void)SYSTEMSTRING_Destroy(purchase_id_str_handle);
                    *request_handle = lrequest_handle;
                }
            }

            if ((status != CMDC_HEP_API_STATUS_OK) && (lrequest_handle != (CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE))
            {
                CMDC_HEP_LOG_ERROR(("Create Viewed Event Request Failed %d", lrequest_handle));
                (void)CMDC_HEP_RCM_Request_Destroy(lrequest_handle);
                *request_handle = (CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE;
            }
        }
    }

    CMDC_HEP_FN_EXIT(status);
#endif
    return status;
}

SYSTEM_STATUS CMDC_HEP_API_PerformRequest(CMDC_HEP_API_RequestHandle_t request_handle)
{
    SYSTEM_STATUS uiStatus = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_API_PerformRequest");

    if (request_handle == (CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE)
    {
        CMDC_HEP_LOG_ERROR(("Invalid parameters passed"));
        uiStatus = CMDC_HEP_API_STATUS_INVALID_PARAMETER;
    }
    else if (CMDC_HEP_IsInitialized() == false)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP is not initialized"));
    }
    else
    {
        uiStatus = CMDC_HEP_Request_Perfomer_Request_Perform(request_handle);
    }

    CMDC_HEP_FN_EXIT(uiStatus);
    return uiStatus;
}

SYSTEM_STATUS CMDC_HEP_ConvertStringToHandle(const uint8_t *string,
                                             SYSTEMSTRING_Handle *sysStrHandle)
{
    SYSTEM_STATUS           status = CMDC_HEP_API_STATUS_OK;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMLANG_ISO639       cmdc_hep_default_lang;
    CMDC_HEP_FN_ENTRY("CMDC_HEP_ConvertStringToHandle");

    if (SYSTEMLANG_MapIso639(lang_buf, &cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    if (SYSTEMSTRING_CreateLong(string, (uint16_t)strlen((char *)string), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, sysStrHandle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}


