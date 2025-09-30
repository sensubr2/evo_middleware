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
*  Task/Module Name : CAL
*  File Name        :
*  Author           : Deepika Kini
*  Originated       : 8/5/2012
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
#ifdef CAL_CONFIG_DOC_SUPPORT
#include <stdint.h>
#include <stdio.h>
/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"
#include "device.h"

/*API Includes*/
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apirtc.h"

/*Intermodule Includes*/
#include "cmi_cmm.h"
#include "coredbg.h"
#include "database.h"
#include "systemlocator.h"
#include "systemstring.h"
#include "cmdc_property.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "system_common.h"
#include "cmdc_api_common.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"

/*Intramodule Includes*/
#include "cal_cmdc_common_pb.h"
#include "cal.h"

#ifdef IP_CMDC_SI_CLIENT
/* CQ1266623 */
#define CMDC_CONFIG_DOC_PROPERTY_COLLECTION {CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT,\
                                                  CMDC_API_PROPERTY_OOB_TUNNEL_I_USAGE,\
                                                  CMDC_API_PROPERTY_OOB_TUNNEL_I_MODE,\
                                                  CMDC_API_PROPERTY_OOB_TUNNEL_I_CA_SYSTEM_ID,\
                                                  CMDC_API_PROPERTY_OOB_TUNNEL_I_HARDWARE_ID,\
                                                  CMDC_API_PROPERTY_OOB_TUNNEL_I_MANUFACTURER_ID,\
                                                  CMDC_API_PROPERTY_OOB_TUNNEL_I_MODEL_ID,\
                                                  CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT_DSTADDRESS\
                                                  }

static STATUS ConfigDoc_REQUEST_Constructor(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS ConfigDoc_REQUEST_requestor(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS ConfigDoc_REQUEST_SetFilterParams(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS ConfigDoc_REQUEST_SetSortParams(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS ConfigDoc_REQUEST_SetRequestParams(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS ConfigDoc_REQUEST_SetConfigParams(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS ConfigDoc_REQUEST_PerformRequest(CAL_CMDC_REQUEST_CLASS *this_request);

static CMDC_REQUESTOR_CHAIN f_cmdc_configdoc_request[]={
                                                       ConfigDoc_REQUEST_Constructor,
                                                       ConfigDoc_REQUEST_requestor,
                                                       ConfigDoc_REQUEST_SetFilterParams,
                                                       ConfigDoc_REQUEST_SetSortParams,
                                                       ConfigDoc_REQUEST_SetRequestParams,
                                                       ConfigDoc_REQUEST_SetConfigParams,
                                                       ConfigDoc_REQUEST_PerformRequest,
                                                       NULL
                                                     };

static STATUS ConfigDoc_REQUEST_Constructor(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS ret_status = OK;

    this_request->prop_coll_req_handle = 0;
    this_request->request_handle = CMDC_API_INVALID_HANDLE;

    return ret_status;
}

static STATUS ConfigDoc_REQUEST_requestor(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = CMDC_API_Create_RequestHandle(this_request->client_handle, &this_request->request_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}

void GetBouquetIDAsSystemStringHandlePrivate(SYSTEMSTRING_Handle *boquet_handle)
{
    USHORT bouquet_id = 0;
    UBYTE boquet_string[10] = {0};
    ISO639   pref_lang;

    bouquet_id  = Cal_GetBouquetID();

    /*ignoring the return status of this (above) function, as this is mandatory for this flow*/

    sprintf((char *)boquet_string,"%u",bouquet_id);

    GetPreferredLanguage(&pref_lang);

    Cal_CreateSystemStringLong((uint8_t *)boquet_string,
                                                      strlen((char *)boquet_string),
                                                      &pref_lang,
                                                      boquet_handle);

}

static STATUS ConfigDoc_REQUEST_SetFilterParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t filter_params = {0};
    SYSTEMSTRING_Handle boquet_handle = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Filter_Sort_Value_t filter_value = {0};

    GetBouquetIDAsSystemStringHandlePrivate(&boquet_handle);

    filter_value.str_handle = &boquet_handle;
    filter_params.value = filter_value;
    filter_params.filter_param_id = CMDC_API_FILTER_S_LOCATION_ID;
    filter_params.num_of_values = 1;

    cmdc_api_status = CMDC_API_Set_FilterParams(this_request->request_handle, 1, &filter_params);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    Cal_SystemStringDestroy(boquet_handle);

    return ret_status;
}

static STATUS ConfigDoc_REQUEST_SetSortParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    return OK;
}

static STATUS ConfigDoc_REQUEST_SetRequestParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    uint32_t property_collection[] = CMDC_CONFIG_DOC_PROPERTY_COLLECTION;

    cmdc_api_status = CMDC_API_Create_PropertyCollection(this_request->client_handle,
                                                    sizeof(property_collection) /sizeof(uint32_t),
                                                    property_collection,
                                                    &this_request->prop_coll_req_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}

static STATUS ConfigDoc_REQUEST_SetConfigParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Request_Config_Params_t config_params = {0};

    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_OOB_TUNNEL;
    config_params.prop_collection_handle = this_request->prop_coll_req_handle;
    config_params.prop_set_id = NULL;
    config_params.user_tag = this_request->user_tag;
    config_params.callback = this_request->callback;
    /*Check the Callback*/

    cmdc_api_status = CMDC_API_Configure_Request(this_request->request_handle,
                                                CMDC_API_REQUEST_CONFIG_PARAMS,
                                                (void *)&config_params);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}

static STATUS ConfigDoc_REQUEST_PerformRequest(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = CMDC_API_Perform_Request(this_request->request_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    return ret_status;
}

STATUS Perform_ConfigDocRequest(CAL_CMDC_REQUEST_CLASS *this_request)
{
    CMDC_REQUESTOR_CHAIN *requestor_chain = f_cmdc_configdoc_request;
    STATUS ret_status = OK;
    while ((*requestor_chain != NULL) && (ret_status == OK))
    {
        ret_status = (*requestor_chain++)(this_request);
    }
    return ret_status;
}
#endif/*IP_CMDC_SI_CLIENT*/

#endif /*CAL_CONFIG_DOC_SUPPORT*/
