/*
   Copyright (c) NDS Limited 2012

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#include "cmdc_hep_api.h"


SYSTEM_STATUS CMDC_HEP_API_Init(void)
{
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_Terminate(void)
{
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_SetServerLocation(SYSTEMSTRING_Handle location)
{
    location = location; /* To avoid MISRA */
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_SetDeviceInfo(uint32_t num_config_params,
                                    CMDC_HEP_API_DeviceInfo_t *device_config_params)
{
    num_config_params = num_config_params; /* To avoid MISRA */
    device_config_params = device_config_params; /* To avoid MISRA */

    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_RegisterClient(char *component_name,
                                      CMDC_HEP_API_ClientHandle_t *client_handle)
{
    component_name = component_name; /* To avoid MISRA */
    client_handle = client_handle; /* To avoid MISRA */

    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_UnRegisterClient(CMDC_HEP_API_ClientHandle_t clientHandle)
{
    clientHandle = clientHandle; /* To avoid MISRA */
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_PerformRequest(CMDC_HEP_API_RequestHandle_t request_handle)
{
    request_handle = request_handle; /* To avoid MISRA */

    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_DestroyRequest(CMDC_HEP_API_RequestHandle_t request_handle)
{
    request_handle = request_handle; /* To avoid MISRA */

    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_DestroyResponse(CMDC_HEP_API_ObjectHandle_t response_handle)
{
    response_handle = response_handle; /* To avoid MISRA */

    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_Set_FilterParam(CMDC_HEP_API_RequestHandle_t    request_handle,
                                           CMDC_HEP_API_Filter_Info_t*     filter_info)
{
    request_handle = request_handle;
    filter_info = filter_info;
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_Clear_Filter(CMDC_HEP_API_RequestHandle_t request_handle,
                                        CMDC_HEP_API_Filter_Params_t filter_param)
{
    request_handle = request_handle;
    filter_param = filter_param;
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_Set_SortParam(
                                        CMDC_HEP_API_RequestHandle_t request_handle,
                                        CMDC_HEP_API_Sort_Info_t *sort_info)
{
    request_handle = request_handle;
    sort_info = sort_info;
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_Clear_Sort(CMDC_HEP_API_RequestHandle_t request_handle,
                                      CMDC_HEP_API_Sort_Type_t    sort_param)
{
    request_handle = request_handle;
    sort_param = sort_param;
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS  CMDC_HEP_API_CreatePurchaseRequest(CMDC_HEP_API_ClientHandle_t                   client_handle,
                                                  const CMDC_HEP_API_RequestConfigParams_t      *config_param,
                                                  CMDC_HEP_API_RequestHandle_t                  *request_handle,
                                                  uint32_t                                      cmdc_hep_purchase_offer_Id)
{
    client_handle = client_handle; /* To avoid MISRA */
    config_param = config_param; /* To avoid MISRA */
    request_handle = request_handle; /* To avoid MISRA */
    cmdc_hep_purchase_offer_Id = cmdc_hep_purchase_offer_Id; /* To avoid MISRA */

    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS  CMDC_HEP_API_GetPurchaseResponse(CMDC_HEP_API_ObjectHandle_t                 response_handle,
                                                CMDC_HEP_API_PurchaseTransactionResponse_t  *purchase_response)
{
    response_handle = response_handle; /* To avoid MISRA */
    purchase_response = purchase_response; /* To avoid MISRA */

    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS  CMDC_HEP_API_CreateViewedEventRequest(CMDC_HEP_API_ClientHandle_t              client_handle,
                                                     const CMDC_HEP_API_RequestConfigParams_t *config_param,
                                                     SYSTEMLOCATOR_Handle                     cmdc_hep_purchase_id,
                                                     CMDC_HEP_API_RequestHandle_t             *request_handle)
{
    client_handle = client_handle; /* To avoid MISRA */
    config_param = config_param; /* To avoid MISRA */
    cmdc_hep_purchase_id = cmdc_hep_purchase_id; /* To avoid MISRA */
    request_handle = request_handle; /* To avoid MISRA */

    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_Create_Object(CMDC_HEP_API_RequestHandle_t   request_handle,
                                         CMDC_HEP_API_ObjectHandle_t      parentObj_handle,
                                         uint32_t                       prop_id,
                                         uint32_t                       num_objects,
                                         CMDC_HEP_API_ObjectHandle_t    *object_handle)
{
    request_handle = request_handle;/* To avoid MISRA */
    parentObj_handle = parentObj_handle;/* To avoid MISRA */
    prop_id = prop_id;/* To avoid MISRA */
    num_objects = num_objects;/* To avoid MISRA */
    object_handle = object_handle;/* To avoid MISRA */
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_Set_Integer( CMDC_HEP_API_ObjectHandle_t    parent_obj_handle,
                                         uint32_t                       prop_id,
                                         uint32_t                       num_elmts,
                                         const uint32_t                 *val)
{

    parent_obj_handle = parent_obj_handle;/* To avoid MISRA */
    prop_id = prop_id;/* To avoid MISRA */
    num_elmts = num_elmts;/* To avoid MISRA */
    val = val;/* To avoid MISRA */
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_Set_Integer64( CMDC_HEP_API_ObjectHandle_t    parent_obj_handle,
                                         uint32_t                       prop_id,
                                         uint32_t                       num_elmts,
                                         const xuint64_t                *val)
{
    parent_obj_handle = parent_obj_handle;/* To avoid MISRA */
    prop_id = prop_id;/* To avoid MISRA */
    num_elmts = num_elmts;/* To avoid MISRA */
    val = val;/* To avoid MISRA */
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_Set_String( CMDC_HEP_API_ObjectHandle_t    parent_obj_handle,
                                         uint32_t                       prop_id,
                                         uint32_t                       num_elmts,
                                         const SYSTEMSTRING_Handle      *str_handle)
{

    parent_obj_handle = parent_obj_handle;/* To avoid MISRA */
    prop_id = prop_id;/* To avoid MISRA */
    num_elmts = num_elmts;/* To avoid MISRA */
    str_handle = str_handle;/* To avoid MISRA */
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_Set_Boolean( CMDC_HEP_API_ObjectHandle_t      parent_handle,
                                        uint32_t                         prop_id,
                                        uint32_t                         num_elmts,
                                        const CMDC_HEP_API_BooleanType_t *bool_value)
{
    parent_handle = parent_handle;/* To avoid MISRA */
    prop_id = prop_id;/* To avoid MISRA */
    num_elmts = num_elmts;/* To avoid MISRA */
    bool_value = bool_value;/* To avoid MISRA */
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;

}

SYSTEM_STATUS CMDC_HEP_API_Configure_Request(CMDC_HEP_API_RequestHandle_t request_handle,
                                             CMDC_HEP_API_Config_Parameter_Name_t configPropName,
                                             const void *configPropValue)
{
    request_handle = request_handle;/* To avoid MISRA */
    configPropName =configPropName;/* To avoid MISRA */
    configPropValue = configPropValue;/* To avoid MISRA */
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_Create_RequestHandle(CMDC_HEP_API_ClientHandle_t client_handle,
                                                CMDC_HEP_API_RequestHandle_t *request_handle)

{
    client_handle = client_handle;/* To avoid MISRA */
    request_handle = request_handle;/* To avoid MISRA */
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;

}

SYSTEM_STATUS CMDC_HEP_API_Get_PropertyCount(CMDC_HEP_API_ObjectHandle_t object_handle, uint32_t propID, uint32_t *numElmts)
{
    object_handle = object_handle;
    propID = propID;
    numElmts = numElmts;
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_HEP_API_Get_PropertyBool(CMDC_HEP_API_ObjectHandle_t object_handle,
                                        uint32_t property_id,
                                        uint32_t uiIndex,
                                        uint32_t *numElmts,
                                        CMDC_HEP_API_BooleanType_t *values)
{
    object_handle = object_handle;
    property_id = property_id;
    uiIndex = uiIndex;
    numElmts = numElmts;
    values = values;
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_Get_PropertyObject(CMDC_HEP_API_ObjectHandle_t object_handle,
                                          uint32_t property_id,
                                          uint32_t uiIndex,
                                          uint32_t *numElmts,
                                          CMDC_HEP_API_ObjectHandle_t *values)
{
    object_handle = object_handle;
    property_id = property_id;
    uiIndex = uiIndex;
    numElmts = numElmts;
    values = values;
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_Create_PropertyString(CMDC_HEP_API_ObjectHandle_t object_handle,
                                             uint32_t property_id,
                                             uint32_t uiIndex,
                                             uint32_t *numElmts,
                                             SYSTEMSTRING_Handle *values)
{
    object_handle = object_handle;
    property_id = property_id;
    uiIndex = uiIndex;
    numElmts = numElmts;
    values = values;
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_Create_PropertyLocator(CMDC_HEP_API_ObjectHandle_t object_handle,
                                              uint32_t property_id,
                                              uint32_t uiIndex,
                                              uint32_t *numElmts,
                                              SYSTEMLOCATOR_Handle *values)
{
    object_handle = object_handle;
    property_id = property_id;
    uiIndex = uiIndex;
    numElmts = numElmts;
    values = values;
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_Create_PropertyLang(CMDC_HEP_API_ObjectHandle_t object_handle,
                                           uint32_t property_id,
                                           uint32_t uiIndex,
                                           uint32_t *numElmts,
                                           SYSTEMLANG_ISO639 *values)
{
    object_handle = object_handle;
    property_id = property_id;
    uiIndex = uiIndex;
    numElmts = numElmts;
    values = values;
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_Create_PropertyTime(CMDC_HEP_API_ObjectHandle_t object_handle,
                                           uint32_t property_id,
                                           uint32_t uiIndex,
                                           uint32_t *numElmts,
                                           SYSTEMTIME_TIMEDATE *values)
{
    object_handle = object_handle;
    property_id = property_id;
    uiIndex = uiIndex;
    numElmts = numElmts;
    values = values;
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_Get_PropertyInt(CMDC_HEP_API_ObjectHandle_t object_handle,
                                       uint32_t property_id,
                                       uint32_t uiIndex,
                                       uint32_t *numElmts,
                                       uint32_t *values)
{
    object_handle = object_handle;
    property_id = property_id;
    uiIndex = uiIndex;
    numElmts = numElmts;
    values = values;
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_HEP_API_Get_PropertyInt64(CMDC_HEP_API_ObjectHandle_t object_handle,
                                       uint32_t property_id,
                                       uint32_t uiIndex,
                                       uint32_t *numElmts,
                                       xuint64_t *values)
{
    object_handle = object_handle;
    property_id = property_id;
    uiIndex = uiIndex;
    numElmts = numElmts;
    values = values;
    return CMDC_HEP_API_STATUS_NOT_SUPPORTED;
}

