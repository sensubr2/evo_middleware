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

#include "cmdc_api.h"
#include "cmdc_api_pb.h"

SYSTEM_STATUS CMDC_API_Init(void)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Terminate(void)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_PB_Init(void)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_PB_Terminate(void)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_RegisterClientComponent(uint8_t                       *component_name,
                                           CMDC_ClientRegister_Handle    *clientHandle,
                                           uint32_t                      number_of_config_data,
                                           CMDC_API_Client_Config_Data_t *configDataArr)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_UnRegisterClientComponent(CMDC_ClientRegister_Handle clientHandle)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Register_Client(char *component_name,
                                       CMDC_API_Client_Handle *client_handle)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_UnRegister_Client(CMDC_API_Client_Handle clientHandle)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_SetServerLocation(SYSTEMSTRING_Handle location)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_SetServerDetails(SYSTEMSTRING_Handle location, uint32_t timeout, uint8_t retries)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_SetLocalizationInformation(const CMDC_API_Localization_Info_t *localization_info)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_PB_SetServerLocation(SYSTEMSTRING_Handle location)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}
SYSTEM_STATUS CMDC_API_PB_SetLocalizationInformation(const CMDC_API_PB_Localization_Info_t *localization_info)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_SetClientInfo(SYSTEMSTRING_Handle stb_id, SYSTEMSTRING_Handle household_id)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_PB_SetClientInfo(SYSTEMSTRING_Handle stb_id, SYSTEMSTRING_Handle household_id)
{
     return CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Classification_Request(CMDC_API_Request_Handle             *handle,
                                              CMDC_ClientRegister_Handle          client_registered_handle,
                                              CMDC_API_RetrievalListenerCb        callback,
                                              CMDC_API_Classification_Request_t   *request,
                                              CMDC_API_UserTag                    user_tag)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_CancelRequest(CMDC_API_Request_Handle request_handle, CMDC_ClientRegister_Handle client_registered_handle)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Popular_Search_Request(CMDC_API_Request_Handle             *handle,
                                              CMDC_ClientRegister_Handle          client_registered_handle,
                                              CMDC_API_RetrievalListenerCb        callback,
                                              CMDC_API_Popular_Search_Request_t   *request,
                                              CMDC_API_UserTag                    user_tag)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Content_Recommendation_Request(CMDC_API_Request_Handle                     *handle,
                                                      CMDC_ClientRegister_Handle                  client_registered_handle,
                                                      CMDC_API_RetrievalListenerCb                callback,
                                                      CMDC_API_Content_Recommendation_Request_t   *request,
                                                      CMDC_API_UserTag                            user_tag)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Content_Request(CMDC_API_Request_Handle          *handle,
                                       CMDC_ClientRegister_Handle       client_registered_handle,
                                       CMDC_API_RetrievalListenerCb     callback,
                                       CMDC_API_Content_Request_t       *request,
                                       CMDC_API_UserTag                 user_tag)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Promotion_Request(CMDC_API_Request_Handle      *handle,
                                         CMDC_ClientRegister_Handle   client_registered_handle,
                                         CMDC_API_RetrievalListenerCb callback,
                                         CMDC_API_Promotion_Request_t *request,
                                         CMDC_API_UserTag             user_tag)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Product_Request(CMDC_API_Request_Handle      *handle,
                                    CMDC_ClientRegister_Handle   client_registered_handle,
                                    CMDC_API_RetrievalListenerCb callback,
                                    CMDC_API_Product_Request_t   *request,
                                    CMDC_API_UserTag             user_tag)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Constructor_Request_Object(CMDC_API_Retrieval_Type_t   retrieval_type,
                             void *object)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_SetErrorMonitorCallback(CMDC_API_MonitorErrorCallback monitorErrCallback)
{
       return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_UnsetErrorMonitorCallback(void)
{
        return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Create_PropertyId(const uint8_t *object_name,
                                         const uint8_t *property_name,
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
                                  CMDC_API_PB_Sort_Type_t *sort_params)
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
                                                   CMDC_API_PB_Sort_Type_t sort_criteria,
                                                   uint32_t *num_of_values)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}


SYSTEM_STATUS CMDC_API_Get_SortParam(CMDC_API_Request_Handle request_handle,
                                     CMDC_API_PB_Sort_Type_t sort_criteria,
                                     uint32_t index,
                                     CMDC_API_PB_Direction_t *sort_direction,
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

SYSTEM_STATUS CMDC_API_SetAvailability(CMDC_API_AvailabilityStatus_t  availableStatus)
{
    return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_RegisterAvailabilityListener(CMDC_API_Client_Handle clientHandle,
                                                    CMDC_API_AvailabilityChangeCb availabilityStatusNotifyCb,
                                                    CMDC_API_AvailabilityStatus_t  *currentStatus,
                                                    uint32_t userTag)

{
   return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_SetOfferCookie(const uint8_t *offerCookie)
{
   return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_SetOfferCookieListener(CMDC_API_OfferCookieListener offerCookieListener)
{
   return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_SetEntitledOfferIDList(uint32_t num_offer_ids,
                                              const uint32_t * entitled_offer_id_list)
{
   return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_ClearOfferCookie(void)
{
   return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_Set_CommunicationParams(CMDC_API_Request_Handle request_handle,
                                               uint32_t num_options,
                                               CMDC_API_Comm_Options_t *options)
{
   return CMDC_API_STATUS_NOT_SUPPORTED;
}

SYSTEM_STATUS CMDC_API_CMDCServerHealth(CMDC_API_Client_Handle clientHandle,
                                            CMDC_API_CMDCHealthStatusCb CMDCHealthStatusCallback,
                                            uint32_t userTag)
{
    return  CMDC_API_STATUS_NOT_SUPPORTED;
}

