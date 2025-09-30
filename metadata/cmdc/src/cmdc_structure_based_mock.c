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


#include "cmdc_api_pb.h"
#include "cmdc_request.h"
#include "cmdc_response.h"


extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;

SYSTEM_STATUS CMDC_API_Init(void)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Terminate(void)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_RegisterClientComponent(uint8_t                       *component_name,
                                           CMDC_ClientRegister_Handle    *clientHandle,
                                           uint32_t                      number_of_config_data,
                                           CMDC_API_Client_Config_Data_t *configDataArr)
{
    component_name = component_name; /* MISRA */
    clientHandle = clientHandle; /* MISRA */
    number_of_config_data = number_of_config_data; /* MISRA */
    configDataArr = configDataArr; /* MISRA */
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_UnRegisterClientComponent(CMDC_ClientRegister_Handle clientHandle)
{
    clientHandle = clientHandle; /* MISRA */
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_SetServerLocation(SYSTEMSTRING_Handle location)
{
    location = location; /* MISRA */
    return CMDC_API_STATUS_NOT_SUPPORTED;
}
SYSTEM_STATUS CMDC_API_SetLocalizationInformation(const CMDC_API_Localization_Info_t *localization_info)
{
    localization_info = localization_info; /* MISRA */
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_SetClientInfo(SYSTEMSTRING_Handle stb_id, SYSTEMSTRING_Handle household_id)
{
    stb_id = stb_id; /* MISRA */
    household_id = household_id; /* MISRA */
    return CMDC_API_STATUS_NOT_SUPPORTED;
}
SYSTEM_STATUS CMDC_API_ConfigureRandomizeTimeRange(uint32_t  randomize_min_val, uint32_t randomize_max_val)
{
    randomize_min_val = randomize_min_val;
    randomize_max_val = randomize_max_val;
    return CMDC_API_STATUS_NOT_SUPPORTED;
}
SYSTEM_STATUS CMDC_API_SetServerDetails(SYSTEMSTRING_Handle location, uint32_t timeout, uint8_t retries)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}
SYSTEM_STATUS CMDC_API_Classification_Request(CMDC_API_Request_Handle             *handle,
                                              CMDC_ClientRegister_Handle          client_registered_handle,
                                              CMDC_API_RetrievalListenerCb        callback,
                                              CMDC_API_Classification_Request_t   *request,
                                              CMDC_API_UserTag                    user_tag)
{
    handle = handle; /* MISRA */
    client_registered_handle = client_registered_handle; /* MISRA */
    callback = callback; /* MISRA */
    request = request; /* MISRA */
    user_tag = user_tag; /* MISRA */
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_CancelRequest(CMDC_API_Request_Handle request_handle, CMDC_ClientRegister_Handle client_registered_handle)
{
    request_handle = request_handle; /* MISRA */
    client_registered_handle = client_registered_handle; /* MISRA */
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Popular_Search_Request(CMDC_API_Request_Handle             *handle,
                                              CMDC_ClientRegister_Handle          client_registered_handle,
                                              CMDC_API_RetrievalListenerCb        callback,
                                              CMDC_API_Popular_Search_Request_t   *request,
                                              CMDC_API_UserTag                    user_tag)
{
    handle = handle; /* MISRA */
    client_registered_handle = client_registered_handle; /* MISRA */
    callback = callback; /* MISRA */
    request = request; /* MISRA */
    user_tag = user_tag; /* MISRA */
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Content_Recommendation_Request(CMDC_API_Request_Handle                     *handle,
                                                      CMDC_ClientRegister_Handle                  client_registered_handle,
                                                      CMDC_API_RetrievalListenerCb                callback,
                                                      CMDC_API_Content_Recommendation_Request_t   *request,
                                                      CMDC_API_UserTag                            user_tag)
{
    handle = handle; /* MISRA */
    client_registered_handle = client_registered_handle; /* MISRA */
    callback = callback; /* MISRA */
    request = request; /* MISRA */
    user_tag = user_tag; /* MISRA */
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Content_Request(CMDC_API_Request_Handle          *handle,
                                       CMDC_ClientRegister_Handle       client_registered_handle,
                                       CMDC_API_RetrievalListenerCb     callback,
                                       CMDC_API_Content_Request_t       *request,
                                       CMDC_API_UserTag                 user_tag)
{
    handle = handle; /* MISRA */
    client_registered_handle = client_registered_handle; /* MISRA */
    callback = callback; /* MISRA */
    request = request; /* MISRA */
    user_tag = user_tag; /* MISRA */
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Promotion_Request(CMDC_API_Request_Handle      *handle,
                                         CMDC_ClientRegister_Handle   client_registered_handle,
                                         CMDC_API_RetrievalListenerCb callback,
                                         CMDC_API_Promotion_Request_t *request,
                                         CMDC_API_UserTag             user_tag)
{
    handle = handle; /* MISRA */
    client_registered_handle = client_registered_handle; /* MISRA */
    callback = callback; /* MISRA */
    request = request; /* MISRA */
    user_tag = user_tag; /* MISRA */
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Product_Request(CMDC_API_Request_Handle      *handle,
                                    CMDC_ClientRegister_Handle   client_registered_handle,
                                    CMDC_API_RetrievalListenerCb callback,
                                    CMDC_API_Product_Request_t   *request,
                                    CMDC_API_UserTag             user_tag)
{
    handle = handle; /* MISRA */
    client_registered_handle = client_registered_handle; /* MISRA */
    callback = callback; /* MISRA */
    request = request; /* MISRA */
    user_tag = user_tag; /* MISRA */
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Service_Request(CMDC_API_Request_Handle     *handle,
                                       CMDC_ClientRegister_Handle   client_registered_handle,
                                       CMDC_API_RetrievalListenerCb callback,
                                       CMDC_API_Service_Request_t   *request,
                                       CMDC_API_UserTag             user_tag)
{
    handle = handle;/*To avoid MISRA warning*/
    request = request;/*To avoid MISRA warning*/
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Schedule_Request(CMDC_API_Request_Handle      *handle,
                                    CMDC_ClientRegister_Handle   client_registered_handle,
                                    CMDC_API_RetrievalListenerCb callback,
                                    CMDC_API_Schedule_Request_t   *request,
                                    CMDC_API_UserTag             user_tag)
{
    handle = handle;/*To avoid MISRA warning*/
    request = request;/*To avoid MISRA warning*/
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Time_Request(CMDC_API_Request_Handle      *handle,
                                    CMDC_ClientRegister_Handle   client_registered_handle,
                                    CMDC_API_RetrievalListenerCb callback,
                                    CMDC_API_Time_Request_t   *request,
                                    CMDC_API_UserTag             user_tag)
{
    handle = handle;/*To avoid MISRA warning*/
    request = request;/*To avoid MISRA warning*/
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Constructor_Request_Object(CMDC_API_Retrieval_Type_t   retrieval_type,
                             void *object)
{
    retrieval_type = retrieval_type; /* MISRA */
    object = object; /* MISRA */
    return CMDC_API_STATUS_NOT_SUPPORTED;
}


/* Adding few non public functions which must not be reaching */

SYSTEM_STATUS Cmdc_FormRequestURL(CMDC_API_Retrieval_Type_t requestType, const void *request, uint8_t *requestURL)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_NOT_SUPPORTED;

    CMDC_FN_ENTRY("Cmdc_FormRequestURL");

    requestType = requestType; /* MISRA */
    request = request; /* MISRA */
    requestURL = requestURL;
    CMDC_LOG_INFO(("STRUCTURE BASE is MOCKED for function: Cmdc_FormRequestURL() - Shouldn;t reach here at all at any case\n"));

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS Cmdc_HandleResponse(CMDC_API_Retrieval_Type_t     requestType,
                                  const Cmdc_Request_Params_t   *requestParams,
                                  const uint8_t                 *buffer,
                                  CMDC_API_Response_t           *response,
                                  uint32_t                      responseCode)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_NOT_SUPPORTED;

    CMDC_FN_ENTRY("Cmdc_HandleResponse");

    requestType = requestType; /* MISRA */
    requestParams = requestParams; /* MISRA */
    buffer = buffer; /* MISRA */
    response = response; /* MISRA */
    responseCode = responseCode; /* MISRA */
    CMDC_LOG_INFO(("STRUCTURE BASE is MOCKED for function: Cmdc_HandleResponse() - Shouldn;t reach here at all at any case\n"));

    CMDC_FN_EXIT(lStatus);
    return lStatus;

}

void CMDC_FreeResponse(CMDC_API_Response_t *cmdcResponse)
{
    CMDC_FN_ENTRY("CMDC_FreeResponse");

    cmdcResponse = cmdcResponse; /* MISRA */
    CMDC_LOG_INFO(("STRUCTURE BASE is MOCKED for function: CMDC_FreeResponse() - Shouldn;t reach here at all at any case\n"));

    CMDC_FN_EXIT(0U);
}

int32_t Cmdc_RequestListCompareHttpSessionHdl(const void *node, const void * value)
{
    node = node; /* MISRA */
    return 1;
}

SYSTEM_STATUS Cmdc_ClientRequestHandleDestroy(CMDC_API_Request_Handle requestHdl)
{
    requestHdl = requestHdl; /* MISRA */
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

#if 0

SYSTEM_STATUS CMDC_API_Create_PropertyId(uint8_t *object_name,
                                         uint8_t *property_name,
                                         uint32_t *prop_id)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Create_PropertyCollection(CMDC_API_Client_Handle client_handle,
                                                 uint32_t numpropIDs,
                                                 uint32_t *propIDList,
                                                 CMDC_API_PropertyCollection_Handle *propCollectionHandle)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Destroy_PropertyCollection(CMDC_API_Client_Handle client_handle, CMDC_API_PropertyCollection_Handle propCollectionHandle)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Create_RequestHandle( CMDC_API_Client_Handle client_handle, CMDC_API_Request_Handle *request_handle)
{
     return  CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Configure_Request(CMDC_API_Request_Handle request_handle,
                                         CMDC_API_Config_Parameter_Name_t configPropName,
                                         void *configPropValue)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Retrieve_Request_Params(CMDC_API_Request_Handle request_handle,
                                               CMDC_API_Config_Parameter_Name_t configPropName,
                                               void *configPropValue)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}



SYSTEM_STATUS CMDC_API_Set_FilterParams(CMDC_API_Request_Handle request_handle,
                                        uint32_t num_filters,
                                        CMDC_API_Filter_Info_t *filter_info)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Set_SortParams(CMDC_API_Request_Handle request_handle,
                                      uint32_t num_sort_criteria,
                                      CMDC_API_Sort_Info_t *sort_info)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Clear_Filter(CMDC_API_Request_Handle request_handle,
                                    uint32_t num_filters,
                                    CMDC_API_Filter_Params_t *filter_params)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Clear_Sort(CMDC_API_Request_Handle request_handle,
                                  uint32_t num_sort_criteria,
                                  CMDC_API_Sort_Type_t *sort_params)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Create_FilterSortParams(CMDC_API_Request_Handle request_handle,
                                              uint8_t *filter_sort_name,
                                              CMDC_API_Filter_Sort_Config_Values_t *filter_sort_config_info)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;

}


SYSTEM_STATUS CMDC_API_Perform_Request(CMDC_API_Request_Handle request_handle)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;

}

SYSTEM_STATUS CMDC_API_Cancel_Request(CMDC_API_Request_Handle request_handle)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;

}

SYSTEM_STATUS CMDC_API_Destroy_Request(CMDC_API_Request_Handle request_handle)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;

}


SYSTEM_STATUS CMDC_API_Get_PropertyCount(CMDC_API_Object_Handle object_handle, uint32_t propID, uint32_t *numElmts)
{
       return  CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Get_PropertyBool(CMDC_API_Object_Handle object_handle,
                                        uint32_t property_id,
                                        uint32_t index,
                                        uint32_t *numElmts,
                                        CMDC_API_Boolean_Type_t *values)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Get_PropertyObject(CMDC_API_Object_Handle object_handle,
                                          uint32_t property_id,
                                          uint32_t index,
                                          uint32_t *numElmts,
                                          CMDC_API_Object_Handle *values)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;

}

SYSTEM_STATUS CMDC_API_Create_PropertyString(CMDC_API_Object_Handle object_handle,
                                             uint32_t property_id,
                                             uint32_t index,
                                             uint32_t *numElmts,
                                             SYSTEMSTRING_Handle *values)
{

    return  CMDC_API_STATUS_NOT_SUPPORTED;

}


SYSTEM_STATUS CMDC_API_Create_PropertyLocator(CMDC_API_Object_Handle object_handle,
                                              uint32_t property_id,
                                              uint32_t index,
                                              uint32_t *numElmts,
                                              SYSTEMLOCATOR_Handle *values)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Create_PropertyLang(CMDC_API_Object_Handle object_handle,
                                           uint32_t property_id,
                                           uint32_t index,
                                           uint32_t *numElmts,
                                           SYSTEMLANG_ISO639 *values)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;

}



SYSTEM_STATUS CMDC_API_Create_PropertyTime(CMDC_API_Object_Handle object_handle,
                                           uint32_t property_id,
                                           uint32_t index,
                                           uint32_t *numElmts,
                                           SYSTEMTIME_TIMEDATE *values)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Get_PropertyInt(CMDC_API_Object_Handle object_handle,
                                       uint32_t property_id,
                                       uint32_t index,
                                       uint32_t *numElmts,
                                       uint32_t *values)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;

}


SYSTEM_STATUS CMDC_API_Get_PropertyInt64(CMDC_API_Object_Handle object_handle,
                                         uint32_t property_id,
                                         uint32_t index,
                                         uint32_t *numElmts,
                                         xuint64_t *values)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Destroy_Response(CMDC_API_Client_Handle client_handle, CMDC_API_Object_Handle response_handle)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;

}


SYSTEM_STATUS CMDC_API_Clone_Request(CMDC_API_Request_Handle request_handle,
                                     CMDC_API_Request_Handle *cloned_request_handle)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Get_NumberOfFilterParamValues(CMDC_API_Request_Handle request_handle,
                                                     CMDC_API_Filter_Params_t filter_param_id,
                                                     uint32_t *num_of_values)

{
    return CMDC_API_STATUS_NOT_SUPPORTED;

}



SYSTEM_STATUS CMDC_API_Get_FilterParam(CMDC_API_Request_Handle request_handle,
                                       CMDC_API_Filter_Params_t filter_param_id,
                                       uint32_t index,
                                       uint32_t num_of_values,
                                       CMDC_API_Filter_Sort_Value_t *values)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Get_NumberOfSortParamValues(CMDC_API_Request_Handle request_handle,
                                                   CMDC_API_Sort_Type_t sort_criteria,
                                                   uint32_t *num_of_values)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Get_SortParam(CMDC_API_Request_Handle request_handle,
                                     CMDC_API_Sort_Type_t sort_criteria,
                                     uint32_t index,
                                     CMDC_API_Direction_t *sort_direction,
                                     uint32_t num_of_values,
                                     CMDC_API_Filter_Sort_Value_t *values)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}



SYSTEM_STATUS CMDC_API_Clone_Object(CMDC_API_Object_Handle object_handle,
                                    CMDC_API_Object_Handle *cloned_object_handle)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;

}


SYSTEM_STATUS CMDC_API_Destroy_Object(CMDC_API_Client_Handle client_handle, CMDC_API_Object_Handle object_handle)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

#endif



