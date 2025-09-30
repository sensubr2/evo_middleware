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
*  Author           :
*  Originated       : 31/7/2012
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
/* Supress warnings from header file */
/*lint -e19 -e10*/
#include <stdint.h>
#include <stdio.h>
#include <string.h>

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
#include "cmdc_filter_sort.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "dp_common.h"

/*Intramodule Includes*/
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "cal_cmdc_request.h"

/*lint +e19 +e10*/

#if IP_CMDC_SI_CLIENT
/* CQ1266623 */
/*this doesnt have cmdc service id*/
#define CMDC_SI_PROPERTY_REQUEST {CMDC_API_PROPERTY_SERVICE_OBJECT,\
                                  CMDC_API_PROPERTY_SERVICE_S_ID,\
                                  CMDC_API_PROPERTY_SERVICE_S_NAME,\
                                  CMDC_API_PROPERTY_SERVICE_S_DESCRIPTION,\
                                  CMDC_API_PROPERTY_SERVICE_S_PROVIDER,\
                                  CMDC_API_PROPERTY_SERVICE_I_LOGICAL_CHANNEL_NUM,\
                                  CMDC_API_PROPERTY_SERVICE_SYSLOC_CHANNEL,\
                                  CMDC_API_PROPERTY_SERVICE_B_RUNNING_STATUS,\
                                  CMDC_API_PROPERTY_SERVICE_B_DRM_PROTECTED,\
                                  CMDC_API_PROPERTY_SERVICE_B_SCHEDULE_AVAILABLE,\
                                  CMDC_API_PROPERTY_SERVICE_B_NOW_NEXT_AVAILABLE,\
                                  CMDC_API_PROPERTY_SERVICE_B_HIDDEN,\
                                  CMDC_API_PROPERTY_SERVICE_I_RECORD_CONTROL,\
                                  CMDC_API_PROPERTY_SERVICE_I_REPLAY_CONTROL,\
                                  CMDC_API_PROPERTY_SERVICE_S_TYPE,\
                                  CMDC_API_PROPERTY_SERVICE_OBJECT_MEDIA,\
                                  CMDC_API_PROPERTY_SERVICE_OBJECT_SERVICE_DELIVERY,\
                                  CMDC_API_PROPERTY_SERVICE_S_LOCATOR,\
                                  CMDC_API_PROPERTY_SERVICE_S_SERVICE_EQUIVALENCE_KEY, \
                                  CMDC_API_PROPERTY_SERVICE_B_IS_TIMESHIFT_AVAILABLE \
                                  }

static STATUS SI_REQUEST_Constructor(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS SI_REQUEST_requestor(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS SI_REQUEST_setFilterParams(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS SI_REQUEST_setSATFilterParams(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS SI_REQUEST_SetSortParams(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS SI_REQUEST_SetConfigParams(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS SI_REQUEST_PerformRequest(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS SI_REQUEST_setRequestParams(CAL_CMDC_REQUEST_CLASS *this_request);

static STATUS FilterParam_RegionID(CAL_CMDC_REQUEST_CLASS *filterParam);
static STATUS FilterParam_SATRegionID(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS FilterParam_Language(CAL_CMDC_REQUEST_CLASS *filterParam);
static STATUS FilterParam_Count(CAL_CMDC_REQUEST_CLASS *filterParam);
static STATUS FilterParam_Locator(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS FilterParam_SkipIndexCount(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS SI_REQUEST_AddFilterParams(CAL_CMDC_REQUEST_CLASS *this_request);

static USHORT GetNumServicesToAcquire(CAL_CMDC_REQUEST_CLASS *this_request);
static SYSTEMSTRING_Handle *GetLastServLocatorHandle(CAL_CMDC_REQUEST_CLASS *this_request);
STATUS PerformRepeatServiceListReq(CAL_CMDC_REQUEST_CLASS *this_request);
static void PopulateSICALRequest(CAL_CMDC_REQUEST_CLASS *cal_request, CAL_SESSION *cal_session);
static void GetSATBouquetIDAsSystemStringHandle(SYSTEMSTRING_Handle *boquet_handle);


/*Visitor chain sets various parameters for ip service list Request*/
static CMDC_REQUESTOR_CHAIN f_cmdc_si_request[] = {
                                                   SI_REQUEST_Constructor,
                                                   SI_REQUEST_requestor,
                                                   SI_REQUEST_setFilterParams,
                                                   SI_REQUEST_SetSortParams,
                                                   SI_REQUEST_setRequestParams,
                                                   SI_REQUEST_SetConfigParams,
                                                   SI_REQUEST_PerformRequest,
                                                   NULL
                                                  };

/*Visitor chain sets various parameters for sat service list Request*/
static CMDC_REQUESTOR_CHAIN f_cmdc_sat_si_request[] = {
                                                   SI_REQUEST_Constructor,
                                                   SI_REQUEST_requestor,
                                                   SI_REQUEST_setSATFilterParams,
                                                   SI_REQUEST_SetSortParams,
                                                   SI_REQUEST_setRequestParams,
                                                   SI_REQUEST_SetConfigParams,
                                                   SI_REQUEST_PerformRequest,
                                                   NULL
                                                  };



static CMDC_REQUESTOR_CHAIN f_cmdc_filter_request[] = {
                            FilterParam_RegionID,
                            FilterParam_Language,
                            FilterParam_Count,
                            NULL};

static CMDC_REQUESTOR_CHAIN f_cmdc_sat_filter_request[] = {
                            FilterParam_SATRegionID,
                            FilterParam_Language,
                            FilterParam_Count,
                            NULL};

static CMDC_REQUESTOR_CHAIN f_cmdc_si_request_repeat[] = {
                                                          SI_REQUEST_AddFilterParams,
                                                          SI_REQUEST_PerformRequest,
                                                          NULL
                                                         };

static CMDC_REQUESTOR_CHAIN f_cmdc_si_filter_add[] = {FilterParam_Count,
                                                      FilterParam_Locator,
                                                      FilterParam_SkipIndexCount,
                                                      NULL
                                                     };

/******************************************************************************
 *
 *	Function Name : SI_REQUEST_Constructor
 *	Description   : Initializes the handles
 *
 *	Returns 	  : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_REQUEST_Constructor(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS ret_status = OK;

    //this_request->client_handle = CMDC_API_INVALID_HANDLE;
    this_request->prop_coll_req_handle = 0;
    this_request->request_handle = CMDC_API_INVALID_HANDLE;

    return ret_status;
}


/******************************************************************************
 *
 *	Function Name : SI_REQUEST_requestor
 *	Description   : Creates Request Handle
 *
 *	Returns 	  : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_REQUEST_requestor(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = CMDC_API_Create_RequestHandle(this_request->client_handle,
                                                    &this_request->request_handle);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    return ret_status;
}

/******************************************************************************
 *
 *	Function Name : SI_REQUEST_setRequestParams
 *	Description   : Creates Property Collection Handle for all the properties set
 *
 *	Returns 	  : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS SI_REQUEST_setRequestParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    uint32_t property_collection[] = CMDC_SI_PROPERTY_REQUEST;

    cmdc_api_status = CMDC_API_Create_PropertyCollection(this_request->client_handle,
                                                    sizeof(property_collection)/sizeof(uint32_t),
                                                    property_collection,
                                                    &this_request->prop_coll_req_handle);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);


    return ret_status;

}

/******************************************************************************
 *
 *	Function Name : GetBouquetIDAsSystemStringHandle
 *	Description   : Retrieves Bouquet ID
 *
 *	Returns 	  : void
 *
 ******************************************************************************/
void GetBouquetIDAsSystemStringHandle(SYSTEMSTRING_Handle *boquet_handle)
{
    USHORT bouquet_id = 0;
    UBYTE boquet_string[10] = {0};
    ISO639   pref_lang;
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
    USHORT installation_mode = INVALID_MODE;
#endif

#if defined(FEATURE_UNIFIED_PROFILE_SUPPORT)
    if (OK == APIGetInstallationMode(&installation_mode))
    {
        if ((IP_MODE == installation_mode) || (SAT_OTT_MODE == installation_mode))
        {
            (void)GetBouquetIdBySourceType(IP_FRONTEND,&bouquet_id);
        }
        else if(IPMC_OTT_MODE == installation_mode)
        {
            bouquet_id = DBM_GetBouquetId();
            bouquet_id += CLIENT_GetBouquetOffsetForIPMCOTTMode();
        }
        else
        {
            bouquet_id = DBM_GetBouquetId();
        }
    }
#elif (defined(FEATURE_HYBRID_SERVICE_LIST)||defined(FEATURE_VOD_CATALOGUE_ID_FROM_UPM_SUPPORT))
    (void)GetBouquetIdBySourceType(IP_FRONTEND,&bouquet_id);
    /*ignoring the return status of this (above) function, as this is mandatory for this flow*/
#else
    bouquet_id = DBM_GetBouquetId();
#endif

    sprintf((char *)boquet_string,"%u",bouquet_id);

    GetPreferredLanguage(&pref_lang);

    Cal_CreateSystemStringLong((uint8_t *)boquet_string,
                                                      strlen((char *)boquet_string),
                                                      &pref_lang,
                                                      boquet_handle);



}

/******************************************************************************
 *
 *	Function Name : GetSATBouquetIDAsSystemStringHandle
 *	Description   : Retrieves SAT Bouquet ID
 *
 *	Returns 	  : void
 *
 ******************************************************************************/
static void GetSATBouquetIDAsSystemStringHandle(SYSTEMSTRING_Handle *boquet_handle)
{
    USHORT bouquet_id = 0;
    UBYTE boquet_string[10] = {0};
    ISO639   pref_lang;
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
    USHORT installation_mode = INVALID_MODE;
#endif


#if defined(FEATURE_UNIFIED_PROFILE_SUPPORT)
    if (OK == APIGetInstallationMode(&installation_mode))
    {
        if ((SATELLITE_MODE == installation_mode) || (SAT_OTT_MODE == installation_mode))
        {
            (void)GetBouquetIdBySourceType(SATELLITE_FRONTEND,&bouquet_id);
        }
        else
        {
            bouquet_id = DBM_GetBouquetId();
        }
    }
#elif (defined(FEATURE_HYBRID_SERVICE_LIST)||defined(FEATURE_VOD_CATALOGUE_ID_FROM_UPM_SUPPORT))
        (void)GetBouquetIdBySourceType(SATELLITE_FRONTEND,&bouquet_id);
        /*ignoring the return status of this (above) function, as this is mandatory for this flow*/
#else
        bouquet_id = DBM_GetBouquetId();
#endif

    sprintf((char *)boquet_string,"%u",bouquet_id);

    GetPreferredLanguage(&pref_lang);

    Cal_CreateSystemStringLong((uint8_t *)boquet_string,
                                                      strlen((char *)boquet_string),
                                                      &pref_lang,
                                                      boquet_handle);



}

/******************************************************************************
 *
 *	Function Name : FilterParam_RegionID
 *	Description   : Sets Region ID in the Filter Param
 *
 *	Returns 	  : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS FilterParam_RegionID(CAL_CMDC_REQUEST_CLASS *this_request)
{
    CMDC_API_Filter_Sort_Value_t sort_value = {0};
    SYSTEMSTRING_Handle boquet_handle = SYSTEMSTRING_NULL_HANDLE;
    uint32_t  num_filter_param = 1;
    CMDC_API_Filter_Info_t filterParam = {CMDC_API_FILTER_LAST, 0, {0}};
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

    filterParam.filter_param_id = CMDC_API_FILTER_S_REGION_ID;
    filterParam.num_of_values = 1;

    GetBouquetIDAsSystemStringHandle(&boquet_handle);
    sort_value.str_handle = &boquet_handle;

    filterParam.value = sort_value;

    cmdc_api_status = CMDC_API_Set_FilterParams(this_request->request_handle,
                                                             num_filter_param,
                                                                 &filterParam);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    Cal_SystemStringDestroy(boquet_handle);

     return ret_status;
}


/******************************************************************************
 *
 *	Function Name : FilterParam_RegionID
 *	Description   : Sets Region ID in the Filter Param
 *
 *	Returns 	  : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS FilterParam_SATRegionID(CAL_CMDC_REQUEST_CLASS *this_request)
{
    CMDC_API_Filter_Sort_Value_t sort_value = {0};
    SYSTEMSTRING_Handle boquet_handle = SYSTEMSTRING_NULL_HANDLE;
    uint32_t  num_filter_param = 1;
    CMDC_API_Filter_Info_t filterParam = {CMDC_API_FILTER_LAST, 0, {0}};
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

    filterParam.filter_param_id = CMDC_API_FILTER_S_REGION_ID;
    filterParam.num_of_values = 1;

    GetSATBouquetIDAsSystemStringHandle(&boquet_handle);
    sort_value.str_handle = &boquet_handle;

    filterParam.value = sort_value;

    cmdc_api_status = CMDC_API_Set_FilterParams(this_request->request_handle,
                                                             num_filter_param,
                                                                 &filterParam);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    Cal_SystemStringDestroy(boquet_handle);

     return ret_status;
}


/******************************************************************************
 *
 *	Function Name : FilterParam_Language
 *	Description   : Sets Language in the Filter Param
 *
 *	Returns 	  : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS FilterParam_Language(CAL_CMDC_REQUEST_CLASS *this_request)
{
    CMDC_API_Filter_Sort_Value_t sort_value = {0};
    SYSTEMLANG_ISO639 syslang_pref_lang = {0};
    ISO639 pref_lang;
    uint32_t  num_filter_param = 1;
    CMDC_API_Filter_Info_t filterParam = {CMDC_API_FILTER_LAST, 0, {0}};
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

    memset(&pref_lang,0,sizeof(ISO639));
    filterParam.filter_param_id = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterParam.num_of_values = 1;

    GetPreferredLanguage(&pref_lang);

    syslang_pref_lang = (SYSTEMLANG_ISO639)SYSTEMLANG_TO_NUMBER(pref_lang.lang[0],
                                                                pref_lang.lang[1],
                                                                pref_lang.lang[2]);
    sort_value.syslang_handle = &syslang_pref_lang;

    filterParam.value = sort_value;

    cmdc_api_status = CMDC_API_Set_FilterParams(this_request->request_handle,
                                                             num_filter_param,
                                                                 &filterParam);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

     return ret_status;
 }

/******************************************************************************
 *
 *	Function Name : FilterParam_Count
 *	Description   : Sets Count in the Filter Param
 *
 *	Returns 	  : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS FilterParam_Count(CAL_CMDC_REQUEST_CLASS *this_request)
{
    CMDC_API_Filter_Sort_Value_t filter_value = {0};
    uint32_t count = 0;
    uint32_t num_filter_param = 1;
    CMDC_API_Filter_Info_t filterParam = {CMDC_API_FILTER_LAST, 0, {0}};
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

    filterParam.filter_param_id = CMDC_API_FILTER_I_COUNT;
    filterParam.num_of_values = 1;

    /* count = CAL_MAX_NUMBER_OF_SERVICES;*/
    count = GetNumServicesToAcquire(this_request);
    filter_value.int_value = &count;

    filterParam.value = filter_value;

    cmdc_api_status = CMDC_API_Set_FilterParams(this_request->request_handle,
                                                             num_filter_param,
                                                                 &filterParam);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    return ret_status;
}

/****************************************************************************
*
*  Function Name : GetNumServicesToAcquire
*  Description   : Returns number of services more to be acquired
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *this_request
*  Returns       : USHORT number of services to acquired
*
*****************************************************************************/
static USHORT GetNumServicesToAcquire(CAL_CMDC_REQUEST_CLASS *this_request)
{
    CAL_SESSION *cal_session = NULL;

    GetCalSessionObjByReqId((USHORT)this_request->user_tag, &cal_session) ;

    return cal_session->cal_info_request.info_req.cmdc_req.get_service_list_req.num_services_request;
}

/****************************************************************************
*
*  Function Name : GetLastServLocatorHandle
*  Description   : If service list is being acquired in iterations, we gotta
*                  supply last service locator from the last iteration, in
*                  the next iteration
*  Parameters    : [In] CAL_CMDC_REQUEST_CLASS *this_request
*  Returns       : SYSTEMSTRING_Handle  *
*
*****************************************************************************/
static SYSTEMSTRING_Handle *GetLastServLocatorHandle(CAL_CMDC_REQUEST_CLASS *this_request)
{
    CAL_SESSION *cal_session = NULL;

    GetCalSessionObjByReqId((USHORT)this_request->user_tag, &cal_session) ;

    return &(cal_session->cal_info_request.info_req.cmdc_req.get_service_list_req.str_locator);

}

/******************************************************************************
*
*    Function Name : FilterParam_Locator
*    Description   : Sets Locator in the Filter Param
*                         This is required when making service list request in parts
*    Returns       : OK/NOT_OK
*
******************************************************************************/
static STATUS FilterParam_Locator(CAL_CMDC_REQUEST_CLASS *this_request)
{
    CMDC_API_Filter_Info_t filterParams = {CMDC_API_FILTER_LAST, 0, {0}};
    STATUS retStatus = NOT_OK ;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;

    memset((void *)&filterParams, 0, sizeof(CMDC_API_Filter_Info_t)) ;

    filterParams.filter_param_id = CMDC_API_FILTER_S_LOCATOR ;
    filterParams.num_of_values = 1 ;

    filterParams.value.str_handle = GetLastServLocatorHandle(this_request);

    cmdcApiStatus = CMDC_API_Set_FilterParams(this_request->request_handle,
                                              1,
                                              &filterParams);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);

    return retStatus;
}


/******************************************************************************
*
*    Function Name : FilterParam_SkipIndexCount
*    Description   : Sets SkipIndexCount in the Filter Param
*                         This is required when making service list request in parts
*    Returns       : OK/NOT_OK
*
******************************************************************************/
static STATUS FilterParam_SkipIndexCount(CAL_CMDC_REQUEST_CLASS *this_request)
{
    CMDC_API_Filter_Info_t filterParams = {CMDC_API_FILTER_LAST, 0, {0}};
    STATUS retStatus = NOT_OK ;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    uint32_t skip_index_count = 1;

    memset((void *)&filterParams, 0, sizeof(CMDC_API_Filter_Info_t)) ;

    filterParams.filter_param_id = CMDC_API_FILTER_I_SKIP_INDEX;
    filterParams.num_of_values = 1 ;
    filterParams.value.int_value = &skip_index_count ;

    cmdcApiStatus = CMDC_API_Set_FilterParams(this_request->request_handle,
                                              1,
                                              &filterParams);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);
    return retStatus ;
}

/******************************************************************************
*
*	Function Name : SI_REQUEST_setFilterParams
*	Description   : Calls Visitor Chain to set filter Param
*
*	Returns 	  : OK/NOT_OK
*
******************************************************************************/
static STATUS SI_REQUEST_setFilterParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS ret_status = OK;

    CMDC_REQUESTOR_CHAIN *filter_requestor = f_cmdc_filter_request;

    /* Using the visitor pattern to set all the filters */
    while ((*filter_requestor != NULL) && (ret_status == OK))
    {
        ret_status = (*filter_requestor++)(this_request);
    }

    return ret_status;
}

/******************************************************************************
*
*	Function Name : SI_REQUEST_setFilterParams
*	Description   : Calls Visitor Chain to set filter Param
*
*	Returns 	  : OK/NOT_OK
*
******************************************************************************/
static STATUS SI_REQUEST_setSATFilterParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS ret_status = OK;

    CMDC_REQUESTOR_CHAIN *filter_requestor = f_cmdc_sat_filter_request;

    /* Using the visitor pattern to set all the filters */
    while ((*filter_requestor != NULL) && (ret_status == OK))
    {
        ret_status = (*filter_requestor++)(this_request);
    }

    return ret_status;
}


/******************************************************************************
*
*  Function Name : SI_REQUEST_SetSortParams
*  Description	 : Sets Sort Params
*
*  Returns		 : OK/NOT_OK
*
******************************************************************************/
static STATUS SI_REQUEST_SetSortParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Sort_Info_t sortParams ;

    memset(&sortParams, 0, sizeof(CMDC_API_Sort_Info_t));

    sortParams.sort_criteria = CMDC_API_PB_SORT_TYPE_LOGICAL_CHANNEL_NUMBER;
    sortParams.sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
    sortParams.num_of_values = 0U;

    cmdc_api_status = CMDC_API_Set_SortParams(this_request->request_handle,
                                              1,
                                              &sortParams);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    return ret_status;
}

/******************************************************************************
*
*  Function Name : SI_REQUEST_SetConfigParams
*  Description	 : Configures the CMDC  Request
*
*  Returns		 : OK/NOT_OK
*
******************************************************************************/
static STATUS SI_REQUEST_SetConfigParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Request_Config_Params_t config_params ;

    memset(&config_params, 0, sizeof(CMDC_API_Request_Config_Params_t));

    config_params.callback = this_request->callback;
    config_params.prop_collection_handle = this_request->prop_coll_req_handle;
    config_params.prop_set_id = NULL;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_SERVICE_LIST;
    config_params.user_tag = this_request->user_tag;

    cmdc_api_status = CMDC_API_Configure_Request(this_request->request_handle,
                                                 CMDC_API_REQUEST_CONFIG_PARAMS,
                                                 (void *)&config_params);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);


    return ret_status;
}

/******************************************************************************
*
*  Function Name : SI_REQUEST_PerformRequest
*  Description	 : Performs the Request
*
*  Returns		 : OK/NOT_OK
*
******************************************************************************/
static STATUS SI_REQUEST_PerformRequest(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status=CMDC_API_Perform_Request(this_request->request_handle);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);


    return ret_status;
}

/******************************************************************************
*
*  Function Name : PerformServiceListRequest
*  Description	 : Invokes Visitor Chain to perform the Request
*
*  Returns		 : OK/NOT_OK
*
******************************************************************************/
STATUS PerformServiceListRequest(CAL_CMDC_REQUEST_CLASS *this_request)
{

    STATUS ret_status = OK;
    CMDC_REQUESTOR_CHAIN* siRequestChain = f_cmdc_si_request;
    BYTE indx = -1;

    while((*siRequestChain != NULL) && (ret_status == OK))
    {
        ret_status = (*siRequestChain++)(this_request);
        indx++;
    }

    if (ret_status != OK)
    {
        CAL_Release_Individual_Handles(this_request, indx);
    }

    return ret_status;
}

/******************************************************************************
 *
*  Function Name : PerformSATServiceListRequest
*  Description	 : Invokes Visitor Chain to perform the Request
*
*  Returns		 : OK/NOT_OK
*
******************************************************************************/
STATUS PerformSATServiceListRequest(CAL_CMDC_REQUEST_CLASS *this_request)
{

    STATUS ret_status = OK;
    CMDC_REQUESTOR_CHAIN* siRequestChain = f_cmdc_sat_si_request;
    BYTE indx = -1;

    while((*siRequestChain != NULL) && (ret_status == OK))
    {
        ret_status = (*siRequestChain++)(this_request);
        indx++;
    }

    if (ret_status != OK)
    {
        CAL_Release_Individual_Handles(this_request, indx);
    }

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : SI_REQUEST_AddFilterParams
 *  Description   : Adds the additional filter parameters for the next requests
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
/*ULive01466857*/
static STATUS SI_REQUEST_AddFilterParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS ret_status = OK;

    CMDC_REQUESTOR_CHAIN *filter_requestor = f_cmdc_si_filter_add;

    /* Using the visitor pattern to set additional filters */
    while((*filter_requestor != NULL) && (ret_status == OK))
    {
        ret_status = (*filter_requestor++)(this_request);
    }

    return ret_status;
}

/****************************************************************************
*
*  Function Name:  PopulateSICALRequest
*  Description   : Populates the fields of cal_request for service list
*  Parameters    : CAL_CMDC_REQUEST_CLASS *cal_request, CAL_SESSION *cal_session
*  Returns       : void
*
*****************************************************************************/
static void PopulateSICALRequest(CAL_CMDC_REQUEST_CLASS *cal_request, CAL_SESSION *cal_session)
{
    cal_request->client_handle = (uint32_t)GetCmdcClientRegisteredHandle();
    cal_request->user_tag = (CAL_REQ_ID)cal_session->cal_info_request.cal_req_id;
    cal_request->callback = cal_session->cal_info_request.callback;
    cal_request->request_handle = cal_session->cmdc_req_handle;
}

/******************************************************************************
 *
 *  Function Name : RepeatServiceListRequest
 *  Description   : Repeats the service list Request
 *
 *  Returns       : void
 *
 ******************************************************************************/
/*ULive01466857*/
STATUS RepeatServiceListRequest(CAL_CMDC_RESPONSE_OBJECT * current_response,CAL_SESSION *cal_session)
{
    CAL_CMDC_REQUEST_CLASS cal_request = {0};
    STATUS ret_status = OK;

    /* Destroy previous response handle */
    DestroyCMDCResponseHandle(current_response);

    PopulateSICALRequest(&cal_request,cal_session) ;

    ret_status = PerformRepeatServiceListReq(&cal_request) ;

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : PerformRepeatServiceListReq
 *  Description   : Performs the Service List Request
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
/*ULive01466857*/
STATUS PerformRepeatServiceListReq(CAL_CMDC_REQUEST_CLASS *this_request)
{

    CMDC_REQUESTOR_CHAIN* siRequestChain = f_cmdc_si_request_repeat;
    STATUS ret_status = OK;
    BYTE indx = -1 ;

    while((*siRequestChain != NULL) && (ret_status == OK))
    {
        ret_status = (*siRequestChain++)(this_request);
        indx++;
    }

    if (ret_status != OK)
    {
        CAL_Release_Individual_Handles(this_request, indx);
    }

    return ret_status ;
}

#endif /* IP_CMDC_SI_CLIENT */

