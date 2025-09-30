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

#include <http_api.h>
#include <http_api_async.h>

#include "cmdc_api_pb.h"
#include "cmdc_internal.h"

#include "cmdc_parambag.h"
#include "cmdc_rcm.h"
#include "cmdc_communication.h"
#include "cmdc_idman_pcm.h"

#include "cmdc_response_pb_buffer.h"
#include "cmdc_response_pb.h"

SYSTEM_STATUS CMDC_API_PB_Init(void)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_PB_Terminate(void)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_PB_SetServerLocation(SYSTEMSTRING_Handle location)
{
    location = location;
    return CMDC_API_STATUS_NOT_SUPPORTED;
}
SYSTEM_STATUS CMDC_API_PB_SetLocalizationInformation(const CMDC_API_PB_Localization_Info_t *localization_info)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_PB_SetClientInfo(SYSTEMSTRING_Handle stb_id, SYSTEMSTRING_Handle household_id)
{
    stb_id = stb_id;
    household_id = household_id;
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Register_Client(char *component_name,
                                       CMDC_API_Client_Handle *client_handle)

{
    component_name = component_name;
    client_handle = client_handle;
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_UnRegister_Client(CMDC_API_Client_Handle clientHandle)

{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Create_PropertyId(const uint8_t *object_name,
                                         const uint8_t *property_name,
                                         uint32_t *prop_id)
{
    prop_id = prop_id;
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Create_PropertyCollection(CMDC_API_Client_Handle client_handle,
                                                 uint32_t numpropIDs,
                                                 uint32_t *propIDList,
                                                 CMDC_API_PropertyCollection_Handle *propCollectionHandle)
{

    propIDList = propIDList;
    propCollectionHandle = propCollectionHandle;
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Destroy_PropertyCollection(CMDC_API_Client_Handle client_handle,
                                                            CMDC_API_PropertyCollection_Handle propCollectionHandle)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Create_RequestHandle( CMDC_API_Client_Handle client_handle,
                                                        CMDC_API_Request_Handle *request_handle)
{
    request_handle = request_handle;
     return  CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Configure_Request(CMDC_API_Request_Handle request_handle,
                                         CMDC_API_Config_Parameter_Name_t configPropName,
                                         void *configPropValue)
{
    configPropValue = configPropValue;
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Retrieve_Request_Params(CMDC_API_Request_Handle request_handle,
                                               CMDC_API_Config_Parameter_Name_t configPropName,
                                               void *configPropValue)
{
    configPropValue = configPropValue;
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}



SYSTEM_STATUS CMDC_API_Set_FilterParams(CMDC_API_Request_Handle request_handle,
                                        uint32_t num_filters,
                                        CMDC_API_Filter_Info_t *filter_info)
{
    filter_info = filter_info;
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Set_SortParams(CMDC_API_Request_Handle request_handle,
                                      uint32_t num_sort_criteria,
                                      CMDC_API_Sort_Info_t *sort_info)
{
    sort_info = sort_info;
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Clear_Filter(CMDC_API_Request_Handle request_handle,
                                    uint32_t num_filters,
                                    CMDC_API_Filter_Params_t *filter_params)
{
    filter_params = filter_params;
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Clear_Sort(CMDC_API_Request_Handle request_handle,
                                  uint32_t num_sort_criteria,
                                  CMDC_API_PB_Sort_Type_t *sort_params)
{
    sort_params = sort_params;
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Create_FilterSortParams(CMDC_API_Request_Handle request_handle,
                                              uint8_t *filter_sort_name,
                                              CMDC_API_Filter_Sort_Config_Values_t *filter_sort_config_info)
{
    filter_sort_name = filter_sort_name;
    filter_sort_config_info = filter_sort_config_info;
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Perform_Request(CMDC_API_Request_Handle request_handle)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;

}

SYSTEM_STATUS CMDC_API_Cancel_Request(CMDC_API_Request_Handle request_handle)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;

}

SYSTEM_STATUS CMDC_API_Destroy_Request(CMDC_API_Request_Handle request_handle)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;

}


SYSTEM_STATUS CMDC_API_Get_PropertyCount(CMDC_API_Object_Handle object_handle, uint32_t propID, uint32_t *numElmts)
{
    numElmts = numElmts;
    return CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Get_PropertyBool(CMDC_API_Object_Handle object_handle,
                                        uint32_t property_id,
                                        uint32_t lIndex,
                                        uint32_t *numElmts,
                                        CMDC_API_Boolean_Type_t *values)
{
    numElmts = numElmts;
    values = values;
    return CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Get_PropertyObject(CMDC_API_Object_Handle object_handle,
                                          uint32_t property_id,
                                          uint32_t lIndex,
                                          uint32_t *numElmts,
                                          CMDC_API_Object_Handle *values)
{
    numElmts = numElmts;
    values = values;
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Create_PropertyString(CMDC_API_Object_Handle object_handle,
                                             uint32_t property_id,
                                             uint32_t lIndex,
                                             uint32_t *numElmts,
                                             SYSTEMSTRING_Handle *values)
{
    numElmts = numElmts;
    values = values;
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Create_PropertyLocator(CMDC_API_Object_Handle object_handle,
                                              uint32_t property_id,
                                              uint32_t lIndex,
                                              uint32_t *numElmts,
                                              SYSTEMLOCATOR_Handle *values)
{
    numElmts = numElmts;
    values = values;
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Create_PropertyLang(CMDC_API_Object_Handle object_handle,
                                           uint32_t property_id,
                                           uint32_t lIndex,
                                           uint32_t *numElmts,
                                           SYSTEMLANG_ISO639 *values)
{
    numElmts = numElmts;
    values = values;
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}



SYSTEM_STATUS CMDC_API_Create_PropertyTime(CMDC_API_Object_Handle object_handle,
                                           uint32_t property_id,
                                           uint32_t lIndex,
                                           uint32_t *numElmts,
                                           SYSTEMTIME_TIMEDATE *values)
{
    numElmts = numElmts;
    values = values;
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Get_PropertyInt(CMDC_API_Object_Handle object_handle,
                                       uint32_t property_id,
                                       uint32_t lIndex,
                                       uint32_t *numElmts,
                                       uint32_t *values)
{
    numElmts = numElmts;
    values = values;
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Get_PropertyInt64(CMDC_API_Object_Handle object_handle,
                                         uint32_t property_id,
                                         uint32_t lIndex,
                                         uint32_t *numElmts,
                                         xuint64_t *values)
{
    numElmts = numElmts;
    values = values;
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Destroy_Response(CMDC_API_Client_Handle client_handle, CMDC_API_Object_Handle response_handle)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;

}


SYSTEM_STATUS CMDC_API_Clone_Request(CMDC_API_Request_Handle request_handle,
                                     CMDC_API_Request_Handle *cloned_request_handle)
{
    cloned_request_handle = cloned_request_handle;
    return CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Get_NumberOfFilterParamValues(CMDC_API_Request_Handle request_handle,
                                                     CMDC_API_Filter_Params_t filter_param_id,
                                                     uint32_t *num_of_values)

{
    num_of_values = num_of_values;
    return CMDC_API_STATUS_NOT_SUPPORTED;
}



SYSTEM_STATUS CMDC_API_Get_FilterParam(CMDC_API_Request_Handle request_handle,
                                       CMDC_API_Filter_Params_t filter_param_id,
                                       uint32_t lIndex,
                                       uint32_t num_of_values,
                                       CMDC_API_Filter_Sort_Value_t *values)
{
    values = values;
    return CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Get_NumberOfSortParamValues(CMDC_API_Request_Handle request_handle,
                                                   CMDC_API_PB_Sort_Type_t sort_criteria,
                                                   uint32_t *num_of_values)
{
    num_of_values = num_of_values;
    return CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Get_SortParam(CMDC_API_Request_Handle request_handle,
                                     CMDC_API_PB_Sort_Type_t sort_criteria,
                                     uint32_t lIndex,
                                     CMDC_API_PB_Direction_t *sort_direction,
                                     uint32_t num_of_values,
                                     CMDC_API_Filter_Sort_Value_t *values)
{
    values = values;
    sort_direction = sort_direction;
    return CMDC_API_STATUS_NOT_SUPPORTED;
}



SYSTEM_STATUS CMDC_API_Clone_Object(CMDC_API_Object_Handle object_handle,
                                    CMDC_API_Object_Handle *cloned_object_handle)
{
    cloned_object_handle  = cloned_object_handle;
    return CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Destroy_Object(CMDC_API_Client_Handle client_handle, CMDC_API_Object_Handle object_handle)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}


/* Internal function handling */



SYSTEM_STATUS CMDC_RCM_ClientRequestList_Destroy(CMDC_API_Client_Handle clientHdl)
{
    /* yathish: Need to change to modify the Cmdc_RemoveClient to V1 and V2 */
    return CMDC_API_STATUS_OK;
}


SYSTEM_STATUS CMDC_PCM_DestroyClientsPropertyCollection(CMDC_API_Client_Handle tClientHandle)
{
    /* yathish: Need to change to modify the Cmdc_RemoveClient to V1 and V2 */
    return CMDC_API_STATUS_OK;
}


SYSTEM_STATUS CMDC_ResponseMgr_ClientResponseList_Destroy(CMDC_API_Client_Handle clientHdl)
{
    /* yathish: Need to change to modify the Cmdc_RemoveClient to V1 and V2 */
    return CMDC_API_STATUS_OK;
}

SYSTEM_STATUS CMDC_RCM_GetRequestInfo(CMDC_API_Request_Handle request_handle,
                                      CMDC_Request_Data_Instance **request_data_info)
{
    request_data_info = request_data_info;
    printf("This should not happen when property bag is mocked DANGER DANGER DANGER CMDC_RCM_GetRequestInfo\n");
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS Cmdc_HandleResponseV2(CMDC_Request_Data_Instance *pReqDataInfo,
                                    uint8_t                    *buffer,
                                    CMDC_API_Notify_Response_t *pNotifyResponse,
                                    uint32_t                   http_code)
{
    buffer = buffer;
    pNotifyResponse = pNotifyResponse;
    pReqDataInfo = pReqDataInfo;
    printf("This should not happen when property bag is mocked DANGER DANGER DANGER Cmdc_HandleResponseV2\n");
    return CMDC_API_STATUS_NOT_SUPPORTED;

}

SYSTEM_STATUS CMDC_API_RegisterAvailabilityListener(CMDC_API_Client_Handle clientHandle,
                                                    CMDC_API_AvailabilityChangeCb availabilityStatusNotifyCb,
                                                    CMDC_API_AvailabilityStatus_t  *currentStatus,
                                                    uint32_t userTag)

{
   return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS attempt_to_state_Change(CMDC_API_Request_Handle request_handle,
                                      HTTP_API_Handle_t *httpSession_Handle,
                                      CMDC_EVENT event,
                                      CMDC_STATE *previous_state)
{
    /*  Included in V2*/
    httpSession_Handle = httpSession_Handle;
    previous_state = previous_state;
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS Cmdc_Rcm_GetRequestHandleByHttpHandle(HTTP_API_Handle_t *httpSessionHdl,
                                                    CMDC_API_Request_Handle *lReqHdl)

{
    httpSessionHdl = httpSessionHdl;
    lReqHdl = lReqHdl;
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_ResponseMgr_Response_Destroy(CMDC_API_Object_Handle response_handle)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_RCM_Request_Destroy(CMDC_API_Request_Handle request_handle)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS Cmdc_Rcm_ResetRequestHttpHandle(CMDC_API_Request_Handle request_handle, const HTTP_API_Handle_t *httpSessionHdl)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Get_DynamicSyslocKvPairs(CMDC_API_Object_Handle parentObjHandle,
                                                uint32_t dynamicKeyPropId,
                                                uint32_t dynamicValuePropId,
                                                uint32_t *numOfDynamicKVPair,
                                                uint32_t indx,
                                                SYSTEMLOCATOR_Handle *keyList,
                                                CMDC_API_Object_Handle *valList )
{
    numOfDynamicKVPair = numOfDynamicKVPair;
    keyList = keyList;
    valList = valList;
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_PB_SetDeviceInfo(uint32_t              num_config_params,
                                        const CMDC_API_DeviceInfo_t *cmdc_device_config_params)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Get_ExtendedErrorInfo(CMDC_API_Request_Handle requestHndl,
                                             CMDC_API_Extended_Error_Response_t **extndErrInfo)
{
    extndErrInfo = extndErrInfo;
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Free_ExtendedErrorInfo(CMDC_API_Extended_Error_Response_t *extndErrInfo)
{
    extndErrInfo = extndErrInfo;
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Set_CommunicationParams(CMDC_API_Request_Handle request_handle,
                                               uint32_t num_options,
                                               CMDC_API_Comm_Options_t *options)
{
    options = options;
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_SetEntitledOfferIDList(uint32_t num_offer_ids,
                                              const uint32_t * entitled_offer_id_list)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_SetOfferCookieListener(CMDC_API_OfferCookieListener offerCookieListener)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_SetOfferCookie(const uint8_t *offerCookie)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_ClearOfferCookie(void)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_CMDCServerHealth(CMDC_API_Client_Handle clientHandle,
                                            CMDC_API_CMDCHealthStatusCb CMDCHealthStatusCallback,
                                            uint32_t userTag)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}

