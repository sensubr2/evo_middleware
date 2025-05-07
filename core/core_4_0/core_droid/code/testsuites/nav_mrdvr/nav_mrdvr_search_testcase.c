/****************************Copyright (c) 2010  : NDS*******************
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
**************************************************************************
*
*  Project Name         : NDS Core-Droid
*  Task/Module Name     : Navigator Core-Droid testcases
*  File Name            : nav_mrdvr_search_testcase.c
*  Author               : Manjunath B
*  Originated           : 17/04/2012
*
*  Description          : Testcases for MRDVR Navigator search
*
**************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "ucos.h"
#include "type.h"
#include "xtvtypes.h"
#include "device.h"

/* HDI includes */
/* NONE */

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "navitypes.h"
#include "naviapi.h"
#include "navigator_internal.h"
#include "navigator_port.h"
#include "systemutil_xml.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "navt_port.h"
#include "navtools.h"

/* Intramodule includes */
#include "nav_mrdvr_testcase.h"
#include "testsuite.h"


/* MACRO DECLERATIONS */
#define TEST_NAVMRDVR_SRCH_LANG_ENG         ("eng")         /* To select Lang as "ENGLISH" */
#define TEST_NAVMRDVR_SRCH_STRING           ("s")           /* Search string */
#define TEST_NAVMRDVR_SRCH_MAX_RSLTS        (5)             /* Value for max results */
#define TEST_NAVMRDVR_SRCH_TIMEOUT          (20*100)        /* Timeout value to get search callback */
#define TEST_NAVMRDVR_SRCH_INVALID_VALUE    (0xFF)          /* Some invalid value */
#define TEST_NAVMRDVR_SRCH_TOTAL_CNT        (10)             /* Serach count */
#define TEST_NAVMRDVR_MAX_SESSIONS          (NAV_MAX_SEARCH_SESSIONS - 1) /* able to create max sessions by testcase */

/* ENUMS DECLERATIONS */
/* NONE */


/* STRUCTURE & UNION DECLERATIONS */
typedef struct test_navmrdvr_search_config
{
    NAV_BOOL        set_status;             /* To enable/disable this struct to parambag */
    NAV_UBYTE       *object_id;             /* Object-id */
    NAV_ULONG       max_results_req;        /* Required results */
    NAV_ULONG       time_out_limit;         /* Timeour value */
    NAV_LANGUAGE    search_lang;            /* sraech lang */

}TEST_NAVMRDVR_SEARCH_CONFIG;


typedef struct test_navmrdvr_srch_partial_info
{
    NAV_BOOL                  set_status;           /* To enable/disable this struct to parambag */
    NAV_PARTIAL_DEVICE_INFO   partial_device_info;  /* To hold device information  */

}TEST_NAVMRDVR_SRCH_PARTIAL_INFO;


typedef struct test_navmrdvr_srch_filter_criteria
{
    NAV_BOOL                  set_status;                                    /* To enable/disable this struct to parambag */
    NAV_UBYTE                 no_of_values;                                  /* num of filters to set */
    NAV_PARAM_FILTER_TYPE     filter_type[TEST_NAVMRDVR_SRCH_MAX_RSLTS];     /* filter type */  

}TEST_NAVMRDVR_SRCH_FILTER_CRITERIA;


typedef struct test_navmrdvr_srch_asset_type
{
    NAV_BOOL                  set_status;                                     /* To enable/disable this struct to parambag */
    NAV_UBYTE                 no_of_values;                                   /* num of asset types */
    NAV_OBJECT_TYPE           asset_type[TEST_NAVMRDVR_SRCH_MAX_RSLTS];       /* asset value */
    NAV_LOGICAL_OPERATOR      logical_operator[TEST_NAVMRDVR_SRCH_MAX_RSLTS]; /* operator for next asset value */   

}TEST_NAVMRDVR_SRCH_ASSET_TYPE;


typedef struct test_navmrdvr_srch_criteria
{
    NAV_BOOL                  set_status;                                     /* To enable/disable this struct to parambag */
    NAV_UBYTE                 no_of_values;                                   /* Num of search criteria to set */
    NAV_UBYTE                 group_count[TEST_NAVMRDVR_SRCH_MAX_RSLTS];      /* Group count */
    NAV_PARAM_SEARCH_CRITERIA search_by[TEST_NAVMRDVR_SRCH_MAX_RSLTS];        /* search criteria */
    NAV_OPERATOR              operator[TEST_NAVMRDVR_SRCH_MAX_RSLTS];         /* operator for next search criteria */
    NAV_UBYTE                 *value[TEST_NAVMRDVR_SRCH_MAX_RSLTS];           /* value for search */
    NAV_LOGICAL_OPERATOR      logical_operator[TEST_NAVMRDVR_SRCH_MAX_RSLTS]; /* operator for next group */

}TEST_NAVMRDVR_SRCH_CRITERIA;


typedef struct test_navmrdvr_srch_sort_criteria
{
    NAV_BOOL                  set_status;                               /* To enable/disable this struct to parambag */
    NAV_UBYTE                 no_of_values;                             /* number of sort criteria */
    NAV_PARAM_SORT_TYPE       sort_by[TEST_NAVMRDVR_SRCH_MAX_RSLTS];    /* sort content */
    NAV_PARAM_SORT_ORDER      sort_order[TEST_NAVMRDVR_SRCH_MAX_RSLTS]; /* sort order */

}TEST_NAVMRDVR_SRCH_SORT_CRITERIA;


typedef struct test_navmrdvr_srch_dev_type
{
    NAV_BOOL    set_status;     /* To enable/disable this struct to parambag */
    NAV_USHORT  type_of_dev;    /* device type */

}TEST_NAVMRDVR_SRCH_DEV_TYPE;


typedef struct test_navmrdvr_srch_lang
{
    NAV_BOOL   set_status;                  /* To enable/disable this struct to parambag */
    NAV_UBYTE  language[NAV_MAX_STR_LEN];   /* Language to set */

}TEST_NAVMRDVR_SRCH_LANG;


typedef struct test_navmrdvr_srch_parambag
{
    TEST_NAVMRDVR_SEARCH_CONFIG          search_configuration;  /* serach configuration */
    TEST_NAVMRDVR_SRCH_PARTIAL_INFO      device_info;           /* Device information */
    TEST_NAVMRDVR_SRCH_FILTER_CRITERIA   filter_criteria;       /* filter criteria */
    //TEST_NAVMRDVR_SRCH_ASSET_TYPE      reqd_asset_type;
    TEST_NAVMRDVR_SRCH_CRITERIA          search_criteria;       /* search criteria */
    TEST_NAVMRDVR_SRCH_SORT_CRITERIA     sort_criteria;         /* sort criteria */
    TEST_NAVMRDVR_SRCH_DEV_TYPE          navigator_type;        /* Navigator type */
    TEST_NAVMRDVR_SRCH_LANG              set_language;          /* To set lang */

}TEST_NAVMRDVR_SRCH_PARAMBAG;


typedef struct test_navmrdvr_srch_usr_ctx
{
    NAV_OPERATION_HANDLE      srch_handle;  /* search handle */
    NAV_SEARCH_NOTIFY_TYPE    ntfy_type;    /* notify type from callback */
    NAV_API_TYPE              api_type;     /* API type */

}TEST_NAVMRDVR_SRCH_USER_CTX;


typedef struct test_navmrdvr_srch_reqt
{
    NAV_SEARCH_REQUEST            search_request;   /* Search request */
    TEST_NAVMRDVR_SRCH_USER_CTX   usr_ctx;          /* user ctx value */

}TEST_NAVMRDVR_SRCH_REQT;


typedef struct test_navmrdvr_srch_navtool_param
{
    NAVT_REQ_PROPERTY_TYPE      prop_type[TEST_NAVMRDVR_SRCH_MAX_RSLTS];     /* property type */
    NAVT_REQ_PROPERTY_DATA_TYPE prop_dataType[TEST_NAVMRDVR_SRCH_MAX_RSLTS]; /* corresponding prop datatype */

}TEST_NAVMRDVR_SRCH_NAVTOOL_PARAM;


typedef struct test_navmrdvr_srch_filter_type
{
    NAV_UBYTE                   no_of_values;                                /* num of filter type values */
    NAV_PARAM_FILTER_TYPE       filter_type[TEST_NAVMRDVR_SRCH_MAX_RSLTS];   /* Filter type */
    NAVT_REQ_PROPERTY_TYPE      prop_type[TEST_NAVMRDVR_SRCH_MAX_RSLTS];     /* Property type */
    NAVT_REQ_PROPERTY_DATA_TYPE prop_dataType[TEST_NAVMRDVR_SRCH_MAX_RSLTS]; /* corresponding prop datatype */

}TEST_NAVMRDVR_SRCH_FILTER_TYPE;


/* GLOBAL VARIABLE DECLERATIONS */
/* NONE */


/* STATIC VARIABLE DECLERATIONS */

static NAV_BOOL                 f_test_navmrdvr_deviceinfo_status = NAV_FALSE;          /* Device info status */    

static NAV_API_STATUS           f_test_navmrdvr_srch_cb_status    = NAV_STATUS_NOT_OK;  /* Callback func status */

static NAV_OPERATION_HANDLE     f_test_navmrdvr_discovery_handle  = NAV_INVALID_HANDLE; /* Discovery handle */

static NAV_SEARCH_RESPONSE      f_test_navmrdvr_srch_response;                          /* To store search resp from callback */

static NAV_PARTIAL_DEVICE_INFO  f_test_navmrdvr_device_info;                            /* To hold device information */

static NAV_UBYTE                f_test_navmrdvr_pvr_obj_id[NAV_MAX_STR_LEN];            /* PVR obj-id */

static NAV_UBYTE                f_test_navmrdvr_epg_obj_id[NAV_MAX_STR_LEN];            /* EPG obj-id */

static NAV_UBYTE                f_test_navmrdvr_item_obj_id[NAV_MAX_STR_LEN];           /* Video item obj-id */

static NAV_UBYTE                f_test_navmrdvr_item_ch_num[NAV_MAX_STR_LEN];           /* Video item ch num */

static NAV_UBYTE                f_test_navmrdvr_low_ch_num[NAV_MAX_STR_LEN];            /* Less value for item ch num */

static NAV_UBYTE                f_test_navmrdvr_high_ch_num[NAV_MAX_STR_LEN];           /* High value for item ch num */


/* STATIC FUNCTION DECLERATIONS */

static NAV_API_STATUS Test_NAVMRDVR_SrchCallBack(
                                NAV_OPERATION_HANDLE    search_session_handle,
                                void                    *search_response,
                                NAV_SEARCH_NOTIFY_TYPE  ntfy_type,
                                NAV_API_TYPE            api_type,
                                NAV_INT32               upnp_error_code,
                                NAV_USER_COOKIE         user_ctx);

static PARAMBAG_API_STATUS Test_NAVMRDVR_SrchSetParambag(
                                PARAMBAG_PARAMETER_BAG      *param_bag, 
                                TEST_NAVMRDVR_SRCH_PARAMBAG *param_values);

static NAV_API_STATUS Test_NAVMRDVR_SrchReqContent(
                                PARAMBAG_PARAMETER_BAG  param_bag, 
                                NAV_OPERATION_HANDLE    *session_handle,
                                TEST_NAVMRDVR_SRCH_REQT *srch_data);

static PARAMBAG_API_STATUS Test_NAVMRDVR_SrchGetDefaultParamValues(TEST_NAVMRDVR_SRCH_PARAMBAG *param_values);

static PARAMBAG_API_STATUS Test_NAVMRDVR_SrchGetFilterCriteriaParams(
                                TEST_NAVMRDVR_SRCH_PARAMBAG      *param_values, 
                                NAV_ULONG                        testcase_id,
                                TEST_NAVMRDVR_SRCH_NAVTOOL_PARAM *navtool_param);

static PARAMBAG_API_STATUS Test_NAVMRDVR_SrchGetSortCriteriaParams(
                                TEST_NAVMRDVR_SRCH_PARAMBAG *param_values, 
                                NAV_ULONG                  testcase_id,
                                TEST_NAVMRDVR_SRCH_REQT    *srch_data);

static PARAMBAG_API_STATUS Test_NAVMRDVR_SrchGetSerchCriteriaParams(
                                TEST_NAVMRDVR_SRCH_PARAMBAG *param_values, 
                                NAV_ULONG                   testcase_id,
                                TEST_NAVMRDVR_SRCH_REQT     *srch_data);

static void Test_NAVMRDVR_SrchTestcaseExitDebug(
                                NAV_UBYTE  *func_name, 
                                STATUS     ret_status);

static STATUS Test_NAVMRDVR_SrchDestroyHandles(
                                PARAMBAG_PARAMETER_BAG param_bag,
                                NAV_OPERATION_HANDLE   session_handle,
                                NAV_ULONG              resp_handle);

static STATUS Test_NAVMRDVR_SrchResultValidation(
                                NAVT_REQ_PROPERTY_DATA_TYPE resp_data_type,
                                NAV_ULONG                   prop_cnt,
                                NAVT_REQUESTED_DATA_TYPES   *data,
                                NAVT_REQ_PROPERTY_TYPE      property);

static STATUS Test_NAVMRDVR_SrchGetAndValidateResults(
                                NAVT_ULONG                  resp_handle,
                                NAVT_ULONG                  index,
                                NAVT_REQ_PROPERTY_TYPE      property,
                                NAVT_REQ_PROPERTY_DATA_TYPE resp_data_type);

static STATUS Test_NAVMRDVR_SrchGetGlobalValues(void);

static STATUS Test_NAVMRDVR_SrchGetResponseCount(NAV_ULONG resp_handle);

static PARAMBAG_API_STATUS Test_NAVMRDVR_SrchSetNullParambag(
                                PARAMBAG_PARAMETER_BAG      *param_bag, 
                                TEST_NAVMRDVR_SRCH_PARAMBAG *param_values,
                                NAV_ULONG                   testcase_id);


/* GLOBAL FUNCTION DECLERATIONS */
/* NONE */


/* STATIC FUNCTION IMPLEMENTATION */
/*lint -e717*/ /* This comment is to eliminate the 'do-while(0)' PCLint warning */
/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_SrchCallBack
*
*  Description     : Search Callback function
*
*  Parameters      : [OUT] NAV_OPERATION_HANDLE    search_session_handle,
*                    [OUT] void                    *search_response,
*                    [OUT] NAV_SEARCH_NOTIFY_TYPE  ntfy_type,
*                    [OUT]  NAV_API_TYPE           api_type,
*                    [OUT] NAV_INT32               upnp_error_code,
*                    [OUT] NAV_USER_COOKIE         user_ctx
*
*  Returns         : NAV_STATUS_OK
*
*******************************************************************************/
 static NAV_API_STATUS Test_NAVMRDVR_SrchCallBack(
                                NAV_OPERATION_HANDLE    search_session_handle,
                                void                    *search_response,
                                NAV_SEARCH_NOTIFY_TYPE  ntfy_type,
                                NAV_API_TYPE            api_type,
                                NAV_INT32               upnp_error_code,
                                NAV_USER_COOKIE         user_ctx)
{
    TEST_NAVMRDVR_SRCH_USER_CTX  *tmp_ctx = NULL;
    f_test_navmrdvr_srch_cb_status = NAV_STATUS_NOT_OK;
    f_test_navmrdvr_srch_response.mrdvr_resp_handle = NAVT_INVALID_NUM;

    memcpy(&f_test_navmrdvr_srch_response, 
           (NAV_SEARCH_RESPONSE *)search_response, sizeof(NAV_SEARCH_RESPONSE));

    printf("\n<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< SEARCH CALLBACK >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n");
    printf("search_session_handle   = [%u] \n", search_session_handle);
    printf("ntfy_type               = [%u] \n", ntfy_type);
    printf("api_type                = [%u] \n", api_type);
    printf("upnp_error_code         = [%u] \n", upnp_error_code);
    printf("\n");
    printf("Resp_handle             = [%u] \n", f_test_navmrdvr_srch_response.mrdvr_resp_handle);
    printf("SearchResponseType      = [%u] \n", f_test_navmrdvr_srch_response.type);
    printf("Total_count             = [%lu]\n", f_test_navmrdvr_srch_response.total_count);
    printf("Display_count           = [%lu]\n", f_test_navmrdvr_srch_response.number_returned);
    printf("containers              = [%u] \n", f_test_navmrdvr_srch_response.containers_returned);
    printf("items                   = [%u] \n", f_test_navmrdvr_srch_response.items_returned);
    
    
    if(0 == user_ctx)
    {
        f_test_navmrdvr_srch_cb_status = NAV_STATUS_OK;
    }
    else
    {
        tmp_ctx = (TEST_NAVMRDVR_SRCH_USER_CTX  *)user_ctx;
        
        if((search_session_handle == tmp_ctx->srch_handle) &&
           (ntfy_type             == tmp_ctx->ntfy_type)   &&
           (api_type              == tmp_ctx->api_type))
        {
            f_test_navmrdvr_srch_cb_status = NAV_STATUS_OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_SrchCallBack",
                "!!!!! Act:Exp ===> api_type=[%u]:[%u], ntfy_type=[%u]:[%u], session_handle=[%u]:[%u]",
                api_type, tmp_ctx->api_type, ntfy_type, tmp_ctx->ntfy_type,
                search_session_handle, tmp_ctx->srch_handle));

			NAVTOOLS_API_DestroyRespHandle(f_test_navmrdvr_srch_response.mrdvr_resp_handle);
        	f_test_navmrdvr_srch_response.mrdvr_resp_handle = NAVT_INVALID_NUM;
        }
    }

    if((ntfy_type == NAV_SEARCH_OK) || (ntfy_type == NAV_SEARCH_EMPTY))
    {
        if(f_test_navmrdvr_srch_response.type != NAV_MRDVR_RESPONSE)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_SrchCallBack",
                "!!!!! NAV_RESPONSE_TYPE is FAILED from CallBack ,[NAV_MRDVR_RESPONSE != %u]",
                f_test_navmrdvr_srch_response.type));

            f_test_navmrdvr_srch_cb_status = NAV_STATUS_NOT_OK;

			NAVTOOLS_API_DestroyRespHandle(f_test_navmrdvr_srch_response.mrdvr_resp_handle);
        	f_test_navmrdvr_srch_response.mrdvr_resp_handle = NAVT_INVALID_NUM;
        }
    }
    else
    {
    	NAVTOOLS_API_DestroyRespHandle(f_test_navmrdvr_srch_response.mrdvr_resp_handle);
        f_test_navmrdvr_srch_response.mrdvr_resp_handle = NAVT_INVALID_NUM;
    }

    printf(">>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n");

    CoreDroidSemPost();
    return(NAV_STATUS_OK);   /* This line for eliminate PCLint-553 warning */
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_SrchSetParambag
*
*  Description     : Function to set parameters to parambag for Navigator search
*
*  Parameters      : [OUT] PARAMBAG_PARAMETER_BAG      *param_bag
*                    [IN]  TEST_NAVMRDVR_SRCH_PARAMBAG *param_values
*
*  Returns         : PARAMBAG_STATUS_OK / PARAMBAG_STATUS_NOT_OK
*
*******************************************************************************/
static PARAMBAG_API_STATUS Test_NAVMRDVR_SrchSetParambag(
                                        PARAMBAG_PARAMETER_BAG      *param_bag, 
                                        TEST_NAVMRDVR_SRCH_PARAMBAG *param_values)
{
    NAV_SEARCH_SORT_CRITERIA    sort_criteria        = {0};
    NAV_SEARCH_REQD_FILTERS     filter_criteria      = {0};
    NAV_SEARCH_SEARCH_CRITERIA  search_criteria      = {0};
    static NAV_SEARCH_CONFIGURATION search_configuration = {0};
    PARAMBAG_BAG_PARAMETER      set_param[8]         = {0};
    PARAMBAG_API_STATUS         parambag_status      = PARAMBAG_STATUS_NOT_OK;
    NAV_USHORT                  indx                 = 0;
    NAV_USHORT                  count                = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_NAVMRDVR_SrchSetParambag", "ENTRY"));

    do
    {
        if((NULL == param_bag) || (NULL == param_values))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_SrchSetParambag", 
                "!!!!!NULL param_bag (or) param_values"));
            break;
        }

        /*************** NAV_PARAM_TYPE_SEARCH_CONFIGURATION ******************/
        if(param_values->search_configuration.set_status == NAV_TRUE)
        {
            strcpy(search_configuration.object_id, param_values->search_configuration.object_id);
            search_configuration.max_results_req    = param_values->search_configuration.max_results_req;
            search_configuration.time_out_limit     = param_values->search_configuration.time_out_limit;
            search_configuration.search_lang        = param_values->search_configuration.search_lang;

            set_param[indx].type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_CONFIGURATION;
            set_param[indx].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
            set_param[indx].data.aggr_data.data     = (void *) &search_configuration;
            set_param[indx].data.aggr_data.data_len = sizeof(NAV_SEARCH_CONFIGURATION);
            indx++;
        }

        /************* NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO ***************/
        if(param_values->device_info.set_status == NAV_TRUE)
        {
            set_param[indx].type                        = NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO;
            set_param[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
            set_param[indx].data.aggr_data.data         = &param_values->device_info.partial_device_info; 
            set_param[indx].data.aggr_data.data_len     = sizeof(NAV_PARTIAL_DEVICE_INFO);
            indx++;
        }

        /****************** NAV_PARAM_TYPE_SEARCH_FILTERS *********************/
        if(param_values->filter_criteria.set_status == NAV_TRUE)
        {
            filter_criteria.no_of_values = param_values->filter_criteria.no_of_values;
            filter_criteria.filter_type  = param_values->filter_criteria.filter_type;

            for(count = 0; count < filter_criteria.no_of_values; count++)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "Test_NAVMRDVR_SrchSetParambag", 
                    "FilterCriteriaParams==> NoOfValues:%u, FilterType:%u",
                    filter_criteria.no_of_values, 
                    filter_criteria.filter_type[count]));
            }

            set_param[indx].type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_FILTERS;
            set_param[indx].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
            set_param[indx].data.aggr_data.data     = (void *) &filter_criteria;
            set_param[indx].data.aggr_data.data_len = sizeof(NAV_SEARCH_REQD_FILTERS);     
            indx++;
        }

        /*************** NAV_PARAM_TYPE_SEARCH_REQD_ASSET_TYPE ****************/
/*      if(param_values->reqd_asset_type.set_status == NAV_TRUE)
        {
            reqd_asset_type.no_of_values     = param_values->reqd_asset_type.no_of_values;
            reqd_asset_type.reqd_asset_type  = param_values->reqd_asset_type.asset_type;
            reqd_asset_type.logical_operator = param_values->reqd_asset_type.logical_operator;
        
            set_param[indx].type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_REQD_ASSET_TYPE;
            set_param[indx].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
            set_param[indx].data.aggr_data.data     = (void *) &reqd_asset_type;
            set_param[indx].data.aggr_data.data_len = sizeof(NAV_SEARCH_REQD_ASSET_TYPE);
            indx++;
        }
*/
        /*************** NAV_PARAM_TYPE_SEARCH_SEARCH_CRITERIA ****************/
        if(param_values->search_criteria.set_status == NAV_TRUE)
        {
            search_criteria.no_of_values     = param_values->search_criteria.no_of_values;
            search_criteria.group_count      = param_values->search_criteria.group_count;
            search_criteria.search_by        = param_values->search_criteria.search_by;
            search_criteria.operator         = param_values->search_criteria.operator;
            search_criteria.logical_operator = param_values->search_criteria.logical_operator;
            search_criteria.value            = param_values->search_criteria.value;

            set_param[indx].type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_SEARCH_CRITERIA;
            set_param[indx].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
            set_param[indx].data.aggr_data.data     = (void *) &search_criteria;
            set_param[indx].data.aggr_data.data_len = sizeof(NAV_SEARCH_SEARCH_CRITERIA);
            indx++;
        }

        /*************** NAV_PARAM_TYPE_SEARCH_SORT_CRITERIA ******************/
        if(param_values->sort_criteria.set_status == NAV_TRUE)
        {
            sort_criteria.no_of_values = param_values->sort_criteria.no_of_values;
            sort_criteria.sort_by      = param_values->sort_criteria.sort_by;
            sort_criteria.sort_order   = param_values->sort_criteria.sort_order;
            
            set_param[indx].type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_SORT_CRITERIA;
            set_param[indx].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
            set_param[indx].data.aggr_data.data     = (void *) &sort_criteria;
            set_param[indx].data.aggr_data.data_len = sizeof(NAV_SEARCH_SORT_CRITERIA);    
            indx++;
        }

        /*************** NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE ****************/
        if(param_values->navigator_type.set_status == NAV_TRUE)
        {
            set_param[indx].type             =     NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
            set_param[indx].data_type        =     PARAMBAG_PARAM_DATATYPE_INT;
            set_param[indx].data.int_value   =     param_values->navigator_type.type_of_dev;
            indx++;
        }

        /************** NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE ***************/
        if(param_values->set_language.set_status == NAV_TRUE)
        {
            set_param[indx].type                        =     NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
            set_param[indx].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING;
            set_param[indx].data.string_data.string     =     (PARAMBAG_UBYTE *)param_values->set_language.language;
            set_param[indx].data.string_data.string_len =     NAV_MAX_STR_LEN;
            indx++;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMRDVR_SrchSetParambag", "PARAMBAG_API_Create() Called"));

        /* API to create parambag */
        parambag_status = PARAMBAG_API_Create(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_SrchSetParambag", 
                "!!!!!!PARAMBAG_API_Create() Failed, parambag_status=[%u]",
                parambag_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMRDVR_SrchSetParambag", 
            "PARAMBAG_API_SetParameter() called, param_bag=[%u], indx=[%u]",
            param_bag, indx));

        /* API to set parambag values */
        parambag_status = PARAMBAG_API_SetParameter(*param_bag, &set_param, indx);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_SrchSetParambag", 
                "!!!!!!PARAMBAG_API_SetParameter() Failed, parambag_status=[%u]",
                parambag_status));
            break;
        }
        
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
            "Test_NAVMRDVR_SrchSetParambag",
            "EXIT, parambag_status=[%u]", parambag_status));

    return(parambag_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_SrchReqContent
*
*  Description     : Function to start Navigator search
*
*  Parameters      : [IN]  PARAMBAG_PARAMETER_BAG  param_bag, 
*                    [OUT] NAV_OPERATION_HANDLE    *session_handle,
*                    [IN]  TEST_NAVMRDVR_SRCH_REQT *srch_data
*
*  Returns         : NAV_STATUS_OK / NAV_STATUS_NOT_OK
*
*******************************************************************************/
static NAV_API_STATUS Test_NAVMRDVR_SrchReqContent(
                                            PARAMBAG_PARAMETER_BAG  param_bag, 
                                            NAV_OPERATION_HANDLE    *session_handle,
                                            TEST_NAVMRDVR_SRCH_REQT *srch_data)
{
    NAV_API_STATUS      navigator_status  =  NAV_STATUS_NOT_OK;
    NAV_SEARCH_REQUEST  search_request;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_NAVMRDVR_SrchReqContent", "ENTRY"));

    do
    {
        if((NULL == session_handle) || (NULL == srch_data))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_SrchReqContent", 
                "!!!!!!Null session_handle (or) srch_data"));
            break;
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMRDVR_SrchReqContent", 
            "NAVIGATOR_API_CreateSearchSession() Called"));

        /* API to create search session */
        navigator_status = NAVIGATOR_API_CreateSearchSession(session_handle, 
                                                             param_bag, 
                                                             Test_NAVMRDVR_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_SrchReqContent", 
                "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        srch_data->search_request.application_mem.allocated_memory = NULL;
        srch_data->search_request.application_mem.allocate_size    = 0;
        srch_data->usr_ctx.srch_handle = *session_handle;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMRDVR_SrchReqContent", "NAVIGATOR_API_Search() Called"));

        /* API to start Naviator search */
        navigator_status = NAVIGATOR_API_Search(*session_handle, param_bag, 
                                                &srch_data->search_request, 
                                                (NAV_USER_COOKIE)&srch_data->usr_ctx);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_SrchReqContent", 
                "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        CoreDroidSemPend(TEST_NAVMRDVR_SRCH_TIMEOUT);
        OSTimeDly(50);

        if(NAV_STATUS_OK != f_test_navmrdvr_srch_cb_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_SrchReqContent",
                "!!!!! Callback status is failed, cb_status=[%u]",
                f_test_navmrdvr_srch_cb_status));
			
            navigator_status = NAV_STATUS_INVALID_PARAMS;
            break;
        }

        navigator_status = NAV_STATUS_OK;
        
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMRDVR_SrchReqContent",
        "EXIT, navigator_status=[%u]", navigator_status));

    return(navigator_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_SrchGetDefaultParamValues
*
*  Description     : Function to assign default values for Navigator search
*
*  Parameters      : [IN] TEST_NAVMRDVR_SRCH_PARAMBAG *param_values
*
*  Returns         : PARAMBAG_STATUS_OK / PARAMBAG_STATUS_NOT_OK
*
*******************************************************************************/
static PARAMBAG_API_STATUS Test_NAVMRDVR_SrchGetDefaultParamValues(TEST_NAVMRDVR_SRCH_PARAMBAG *param_values)
{
    PARAMBAG_API_STATUS parambag_status = PARAMBAG_STATUS_NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_NAVMRDVR_SrchGetDefaultParamValues", "Entry"));
    
    if(NULL != param_values)
    {
        if(param_values->search_configuration.set_status == NAV_TRUE)
        {
            param_values->search_configuration.object_id       =  &f_test_navmrdvr_pvr_obj_id;
            param_values->search_configuration.max_results_req = TEST_NAVMRDVR_SRCH_MAX_RSLTS;
            param_values->search_configuration.time_out_limit  = 0;
            param_values->search_configuration.search_lang     = NAV_LANGUAGE_ENGLISH;
        }

        if(param_values->device_info.set_status == NAV_TRUE)
        {
            memcpy(&(param_values->device_info.partial_device_info),
                   &f_test_navmrdvr_device_info, 
                   sizeof(NAV_PARTIAL_DEVICE_INFO));
        }

        if(param_values->filter_criteria.set_status == NAV_TRUE)
        {
            param_values->filter_criteria.no_of_values   = 1;
            param_values->filter_criteria.filter_type[0] = NAV_FILTER_ALL;
        }

/*      if(param_values->reqd_asset_type.set_status == NAV_TRUE)
        {
            param_values->reqd_asset_type.no_of_values        = 1;
            param_values->reqd_asset_type.asset_type[0]       = CDS_VIDEO_ITEM;
            param_values->reqd_asset_type.logical_operator[0] = NAV_LOGICAL_OP_NONE;
        }
*/
        if(param_values->search_criteria.set_status == NAV_TRUE)
        {
            param_values->search_criteria.no_of_values        = 1; 
            param_values->search_criteria.group_count[0]      = 1;
            param_values->search_criteria.search_by[0]        = NAV_SEARCH_ALL;             
            param_values->search_criteria.operator[0]         = NAV_OPERATOR_NONE;              
            param_values->search_criteria.value[0]            = TEST_NAVMRDVR_SRCH_STRING;
            param_values->search_criteria.logical_operator[0] = NAV_LOGICAL_OP_NONE;      
        }

        if(param_values->sort_criteria.set_status == NAV_TRUE)
        {
            param_values->sort_criteria.no_of_values  = 1;
            param_values->sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
            param_values->sort_criteria.sort_order[0] = NAV_SORT_ASCENDING;
        }

        if(param_values->navigator_type.set_status == NAV_TRUE)
        {
            param_values->navigator_type.type_of_dev = DLNA_DMP;
        }

        if(param_values->set_language.set_status == NAV_TRUE)
        {   
            strcpy((PARAMBAG_UBYTE *)param_values->set_language.language, 
                   (PARAMBAG_UBYTE *)TEST_NAVMRDVR_SRCH_LANG_ENG);
        }
        
        parambag_status = PARAMBAG_STATUS_OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMRDVR_SrchGetDefaultParamValues", 
            "!!!!!!NULL param_values, parambag_status=[%u]", parambag_status));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMRDVR_SrchGetDefaultParamValues", "Exit, parambag_status:%u",
        parambag_status));

    return(parambag_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_SrchGetFilterCriteriaParams
*
*  Description     : Function to assign different filter criteria values
*
*  Parameters      : [OUT] TEST_NAVMRDVR_SRCH_PARAMBAG      *param_values, 
*                    [IN]  NAV_ULONG                        testcase_id,
*                    [OUT] TEST_NAVMRDVR_SRCH_NAVTOOL_PARAM *navtool_param
*
*  Returns         : PARAMBAG_STATUS_OK /PARAMBAG_STATUS_NOT_OK
*
*******************************************************************************/
static PARAMBAG_API_STATUS Test_NAVMRDVR_SrchGetFilterCriteriaParams(
                                  TEST_NAVMRDVR_SRCH_PARAMBAG      *param_values, 
                                  NAV_ULONG                        testcase_id,
                                  TEST_NAVMRDVR_SRCH_NAVTOOL_PARAM *navtool_param)
{
    PARAMBAG_API_STATUS parambag_status = PARAMBAG_STATUS_NOT_OK;
    NAV_UBYTE           loop_cnt        = 0;
    NAV_UBYTE           indx            = testcase_id % NAVMRDVR_TESTCASE_311;

    TEST_NAVMRDVR_SRCH_FILTER_TYPE filter_criteria[] =
    {
        { 1, {NAV_FILTER_RESTRICTED},             {PARAM_TYPE_RESTRICTED},              {DATATYPE_BOOL}},
        { 1, {NAV_FILTER_OBJECT_ID},              {PARAM_TYPE_OBJECT_ID},               {DATATYPE_SYSTEM_STRING}},
        { 1, {NAV_FILTER_PARENT_ID},              {PARAM_TYPE_PARENT_ID},               {DATATYPE_SYSTEM_STRING}},
        { 1, {NAV_FILTER_TITLE},                  {PARAM_TYPE_TITLE},                   {DATATYPE_SYSTEM_STRING}},
        { 1, {NAV_FILTER_CLASS},                  {PARAM_TYPE_CLASS},                   {DATATYPE_SYSTEM_STRING}},
        { 1, {NAV_FILTER_CHANNEL_ID},             {PARAM_TYPE_CHANNEL_ID},              {DATATYPE_SYSTEM_LOCATOR_SERVICE}},
        { 1, {NAV_FILTER_PROGRAM_ID},             {PARAM_TYPE_PROGRAM_ID},              {DATATYPE_SYSTEM_LOCATOR_PROGRAMME}},
        { 1, {NAV_FILTER_SERIES_ID},              {PARAM_TYPE_SERIES_ID},               {DATATYPE_ULONG}},
        { 1, {NAV_FILTER_RATING},                 {PARAM_TYPE_RATING},                  {DATATYPE_SYSTEM_STRING}},
        { 1, {NAV_FILTER_RECORD_START_DATETIME},  {PARAM_TYPE_RECORD_START_DATETIME},   {DATATYPE_SYSTEM_TIMEDATE}},
        { 1, {NAV_FILTER_DURATION},               {PARAM_TYPE_DURATION},                {DATATYPE_SYSTEM_TIMEDATE}},
        { 1, {NAV_FILTER_RES_SIZE},               {PARAM_TYPE_RES_SIZE},                {DATATYPE_ULONG}},
        { 1, {NAV_FILTER_CHANNEL_NR},             {PARAM_TYPE_CHANNEL_NR},              {DATATYPE_ULONG}},
        { 1, {NAV_FILTER_CHANNEL_NAME},           {PARAM_TYPE_CHANNEL_NAME},            {DATATYPE_SYSTEM_STRING}},
        { 1, {NAV_FILTER_DESCRIPTION},            {PARAM_TYPE_DESCRIPTION},             {DATATYPE_SYSTEM_STRING}},
        { 1, {NAV_FILTER_SCHD_START_TIME},        {PARAM_TYPE_SCHD_START_TIME},         {DATATYPE_SYSTEM_TIMEDATE}},
        { 1, {NAV_FILTER_SCHD_END_TIME},          {PARAM_TYPE_SCHD_END_TIME},           {DATATYPE_SYSTEM_TIMEDATE}},
        { 1, {NAV_FILTER_SCHD_DURATION},          {PARAM_TYPE_SCHD_DURATION},           {DATATYPE_SYSTEM_STRING}},
        { 1, {NAV_FILTER_PAY_PERVIEW},            {PARAM_TYPE_PAY_PERVIEW},             {DATATYPE_SYSTEM_STRING}},
        { 1, {NAV_FILTER_RECORD_DURATION},        {PARAM_TYPE_RECORD_DURATION},         {DATATYPE_SYSTEM_TIMEDATE}},
        { 1, {NAV_FILTER_GENRE},                  {PARAM_TYPE_GENRE},                   {DATATYPE_ULONG}},
        { 1, {NAV_FILTER_SERVICE_TYPE},           {PARAM_TYPE_SERVICE_TYPE},            {DATATYPE_ULONG}},
        { 1, {NAV_FILTER_BASE_TYPE},              {PARAM_TYPE_BASE_TYPE},               {DATATYPE_ULONG}},
        { 1, {NAV_FILTER_BOOKING_TIME},           {PARAM_TYPE_BOOKING_TIME},            {DATATYPE_SYSTEM_TIMEDATE}},
        { 1, {NAV_FILTER_BOOKING_TYPE},           {PARAM_TYPE_BOOKING_TYPE},            {DATATYPE_ULONG}},
        { 1, {NAV_FILTER_BOOKING_DISK_QUOTA_NAME},{PARAM_TYPE_BOOKING_DISK_QUOTA_NAME}, {DATATYPE_SYSTEM_STRING}},
        { 1, {NAV_FILTER_BOOKING_ACTIVE},         {PARAM_TYPE_BOOKING_ACTIVE},          {DATATYPE_BOOL}},
        { 1, {NAV_FILTER_BOOKING_KEEP},           {PARAM_TYPE_BOOKING_KEEP},            {DATATYPE_BOOL}},
        { 1, {NAV_FILTER_BOOKING_LOCK},           {PARAM_TYPE_BOOKING_LOCK},            {DATATYPE_BOOL}},
        { 1, {NAV_FILTER_REC_STATUS},             {PARAM_TYPE_REC_STATUS},              {DATATYPE_ULONG}},
        { 1, {NAV_FILTER_REMINDER_STATUS},        {PARAM_TYPE_REMINDER_STATUS},         {DATATYPE_ULONG}},
        { 1, {NAV_FILTER_IS_SERIES_LINKED},       {PARAM_TYPE_IS_SERIES_LINKED},        {DATATYPE_BOOL}},
        { 1, {NAV_FILTER_IS_VIEWED},              {PARAM_TYPE_IS_VIEWED},               {DATATYPE_BOOL}},
        { 1, {NAV_FILTER_PDL_DOWNLOAD_STATUS},    {PARAM_TYPE_PDL_DOWNLOAD_STATUS},     {DATATYPE_ULONG}},
        { 1, {NAV_FILTER_PUSH_LOCATOR},           {PARAM_TYPE_PUSH_LOCATOR},            {DATATYPE_SYSTEM_STRING}},
        { 1, {NAV_FILTER_SEARCHABLE},             {PARAM_TYPE_SEARCHABLE},              {DATATYPE_BOOL}},
        { 1, {NAV_FILTER_FECM_ID},                {PARAM_TYPE_FECM_ID},                 {DATATYPE_ULONG}},
        { 1, {NAV_FILTER_BOOKING_TIME_OFFSET},    {PARAM_TYPE_BOOKING_TIME_OFFSET},     {DATATYPE_ULONG}},
        { 1, {NAV_FILTER_IS_PLAYING},             {PARAM_TYPE_IS_PLAYING},              {DATATYPE_BOOL}},
        { 1, {TEST_NAVMRDVR_SRCH_INVALID_VALUE},  {PARAM_TYPE_OBJECT_ID},               {DATATYPE_SYSTEM_STRING}},

        { 2, {NAV_FILTER_CHANNEL_ID,            NAV_FILTER_PROGRAM_ID},
             {PARAM_TYPE_CHANNEL_ID,            PARAM_TYPE_PROGRAM_ID},
             {DATATYPE_SYSTEM_LOCATOR_SERVICE,  DATATYPE_SYSTEM_LOCATOR_PROGRAMME}},

        { 2, {NAV_FILTER_CHANNEL_ID,            TEST_NAVMRDVR_SRCH_INVALID_VALUE},
             {PARAM_TYPE_CHANNEL_ID,            PARAM_TYPE_OBJECT_ID},
             {DATATYPE_SYSTEM_LOCATOR_SERVICE,  DATATYPE_SYSTEM_STRING}},

        { 3, {NAV_FILTER_CHANNEL_ID,            NAV_FILTER_PROGRAM_ID,              NAV_FILTER_CHANNEL_NR},
             {PARAM_TYPE_CHANNEL_ID,            PARAM_TYPE_PROGRAM_ID,              PARAM_TYPE_CHANNEL_NR},
             {DATATYPE_SYSTEM_LOCATOR_SERVICE,  DATATYPE_SYSTEM_LOCATOR_PROGRAMME,  DATATYPE_ULONG}}
    };

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMRDVR_SrchGetFilterCriteriaParams", 
        "ENTRY, testcase_id=%lu, indx:%u", testcase_id, indx));
    
    if((NULL != param_values) && (NULL != navtool_param))
    {
        param_values->filter_criteria.no_of_values = filter_criteria[indx].no_of_values;

        for(loop_cnt = 0; loop_cnt < filter_criteria[indx].no_of_values; loop_cnt++)
        {
            param_values->filter_criteria.filter_type[loop_cnt] = filter_criteria[indx].filter_type[loop_cnt];
            navtool_param->prop_type[loop_cnt]                  = filter_criteria[indx].prop_type[loop_cnt];
            navtool_param->prop_dataType[loop_cnt]              = filter_criteria[indx].prop_dataType[loop_cnt];
        }

        for(loop_cnt = 0; loop_cnt < param_values->filter_criteria.no_of_values; loop_cnt++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_SrchGetFilterCriteriaParams", 
                "FilterCriteriaParams==> loop_cnt:%u, NoOfValues:%u, FilterType:%u",
                loop_cnt, param_values->filter_criteria.no_of_values, 
                param_values->filter_criteria.filter_type[loop_cnt]));
        }

        parambag_status = PARAMBAG_STATUS_OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMRDVR_SrchGetFilterCriteriaParams", 
            "!!!!!!NULL param_values (or) navtool_param"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMRDVR_SrchGetFilterCriteriaParams", 
        "EXIT, parambag_status=[%u]", parambag_status));

    return(parambag_status);
}


/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_SrchGetSortCriteriaParams
*
*  Description     : Function to assign different sort criteria values
*
*  Parameters      : [OUT] TEST_NAVMRDVR_SRCH_PARAMBAG      *param_values, 
*                    [IN]  NAV_ULONG                        testcase_id,
*                    [OUT] TEST_NAVMRDVR_SRCH_NAVTOOL_PARAM *srch_data
*
*  Returns         : PARAMBAG_STATUS_OK /PARAMBAG_STATUS_NOT_OK
*
*******************************************************************************/
static PARAMBAG_API_STATUS Test_NAVMRDVR_SrchGetSortCriteriaParams(
                                        TEST_NAVMRDVR_SRCH_PARAMBAG *param_values, 
                                        NAV_ULONG                  testcase_id,
                                        TEST_NAVMRDVR_SRCH_REQT    *srch_data)
{
    PARAMBAG_API_STATUS parambag_status = PARAMBAG_STATUS_NOT_OK;
    NAV_UBYTE           loop_cnt        = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMRDVR_SrchGetSortCriteriaParams", 
        "ENTRY, testcase_id=%lu", testcase_id));


	/*
	*  Sort criteria supports for 
	*	1) NAV_SORT_TITLE 					as NAV_SORT_ASCENDING & NAV_SORT_DESCENDING
	*	2) NAV_SORT_SCHEDULED_START_TIME	as NAV_SORT_ASCENDING & NAV_SORT_DESCENDING
	*/
    if((NULL != param_values) && (NULL != srch_data))
    {
        switch(testcase_id)
        {
            case NAVMRDVR_TESTCASE_359:
            {
                param_values->sort_criteria.no_of_values  = 1;
                param_values->sort_criteria.sort_by[0]    = NAV_SORT_NONE;
                param_values->sort_criteria.sort_order[0] = NAV_SORT_ORDER_NONE;
            }
            break;

            case NAVMRDVR_TESTCASE_360:
            {
                param_values->sort_criteria.no_of_values  = 1;
                param_values->sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
                param_values->sort_criteria.sort_order[0] = NAV_SORT_ORDER_NONE;
            }
            break;

            case NAVMRDVR_TESTCASE_361:
            {
                param_values->sort_criteria.no_of_values  = 1;
                param_values->sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
                param_values->sort_criteria.sort_order[0] = NAV_SORT_DESCENDING;
            }
            break;

            case NAVMRDVR_TESTCASE_362:
            {
                param_values->sort_criteria.no_of_values  = 1;
                param_values->sort_criteria.sort_by[0]    = NAV_SORT_SCHEDULED_START_TIME;
                param_values->sort_criteria.sort_order[0] = NAV_SORT_ORDER_NONE;
            }
            break;

            case NAVMRDVR_TESTCASE_363:
            {
                param_values->sort_criteria.no_of_values  = 1;
                param_values->sort_criteria.sort_by[0]    = NAV_SORT_SCHEDULED_START_TIME;
                param_values->sort_criteria.sort_order[0] = NAV_SORT_ASCENDING;
            }
            break;

            case NAVMRDVR_TESTCASE_364:
            {
                param_values->sort_criteria.no_of_values  = 1;
                param_values->sort_criteria.sort_by[0]    = NAV_SORT_SCHEDULED_START_TIME;
                param_values->sort_criteria.sort_order[0] = NAV_SORT_DESCENDING;
            }
            break;

            case NAVMRDVR_TESTCASE_365:
            {
                param_values->sort_criteria.no_of_values  = 1;
                param_values->sort_criteria.sort_by[0]    = (NAV_PARAM_SORT_TYPE)TEST_NAVMRDVR_SRCH_INVALID_VALUE;
                param_values->sort_criteria.sort_order[0] = NAV_SORT_ASCENDING;
            }
            break;

            case NAVMRDVR_TESTCASE_366:
            {
                param_values->sort_criteria.no_of_values  = 1;
                param_values->sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
                param_values->sort_criteria.sort_order[0] = (NAV_PARAM_SORT_ORDER)TEST_NAVMRDVR_SRCH_INVALID_VALUE;
            }
            break;

            case NAVMRDVR_TESTCASE_367:
            {
                param_values->sort_criteria.no_of_values  = 2;
                param_values->sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
                param_values->sort_criteria.sort_by[1]    = NAV_SORT_SCHEDULED_START_TIME;
                param_values->sort_criteria.sort_order[0] = NAV_SORT_ORDER_NONE;
                param_values->sort_criteria.sort_order[1] = NAV_SORT_ORDER_NONE;
            }
            break;

            case NAVMRDVR_TESTCASE_368:
            {
                param_values->sort_criteria.no_of_values  = 2;
                param_values->sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
                param_values->sort_criteria.sort_by[1]    = NAV_SORT_SCHEDULED_START_TIME;
                param_values->sort_criteria.sort_order[0] = NAV_SORT_ORDER_NONE;
                param_values->sort_criteria.sort_order[1] = NAV_SORT_ASCENDING;
            }
            break;

            case NAVMRDVR_TESTCASE_369:
            {
                param_values->sort_criteria.no_of_values  = 2;
                param_values->sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
                param_values->sort_criteria.sort_by[1]    = NAV_SORT_SCHEDULED_START_TIME;
                param_values->sort_criteria.sort_order[0] = NAV_SORT_ASCENDING;
                param_values->sort_criteria.sort_order[1] = NAV_SORT_ASCENDING;
            }
            break;

            case NAVMRDVR_TESTCASE_370:
            {
                param_values->sort_criteria.no_of_values  = 2;
                param_values->sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
                param_values->sort_criteria.sort_by[1]    = NAV_SORT_SCHEDULED_START_TIME;
                param_values->sort_criteria.sort_order[0] = NAV_SORT_ASCENDING;
                param_values->sort_criteria.sort_order[1] = NAV_SORT_DESCENDING;
            }
            break;

            case NAVMRDVR_TESTCASE_371:
            {
                param_values->sort_criteria.no_of_values  = 2;
                param_values->sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
                param_values->sort_criteria.sort_by[1]    = NAV_SORT_SCHEDULED_START_TIME;
                param_values->sort_criteria.sort_order[0] = NAV_SORT_DESCENDING;
                param_values->sort_criteria.sort_order[1] = NAV_SORT_ASCENDING;
            }
            break;

            case NAVMRDVR_TESTCASE_372:
            {
                param_values->sort_criteria.no_of_values  = 2;
                param_values->sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
                param_values->sort_criteria.sort_by[1]    = NAV_SORT_SCHEDULED_START_TIME;
                param_values->sort_criteria.sort_order[0] = NAV_SORT_DESCENDING;
                param_values->sort_criteria.sort_order[1] = NAV_SORT_DESCENDING;
            }
            break;

            case NAVMRDVR_TESTCASE_373:
            {
                param_values->sort_criteria.no_of_values  = 2;
                param_values->sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
                param_values->sort_criteria.sort_by[1]    = (NAV_PARAM_SORT_ORDER)TEST_NAVMRDVR_SRCH_INVALID_VALUE;
                param_values->sort_criteria.sort_order[0] = NAV_SORT_ASCENDING;
                param_values->sort_criteria.sort_order[1] = NAV_SORT_ASCENDING;
            }
            break;

            case NAVMRDVR_TESTCASE_374:
            {
                param_values->sort_criteria.no_of_values  = 3;
                param_values->sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
                param_values->sort_criteria.sort_by[1]    = NAV_SORT_SCHEDULED_START_TIME;
                param_values->sort_criteria.sort_by[2]    = (NAV_PARAM_SORT_ORDER)TEST_NAVMRDVR_SRCH_INVALID_VALUE;
                param_values->sort_criteria.sort_order[0] = NAV_SORT_ASCENDING;
                param_values->sort_criteria.sort_order[1] = NAV_SORT_ASCENDING;
                param_values->sort_criteria.sort_order[2] = NAV_SORT_ASCENDING;
            }
            break;
        }

        switch(testcase_id)
        {
            case NAVMRDVR_TESTCASE_360:
			case NAVMRDVR_TESTCASE_362:
            case NAVMRDVR_TESTCASE_365:
			case NAVMRDVR_TESTCASE_366:
			case NAVMRDVR_TESTCASE_367:
			case NAVMRDVR_TESTCASE_368:
			case NAVMRDVR_TESTCASE_373:
			case NAVMRDVR_TESTCASE_374:
            {
                srch_data->search_request.starting_index  = 0;
                srch_data->search_request.requested_count = (NAV_USHORT)TEST_NAVMRDVR_SRCH_MAX_RSLTS;
                srch_data->usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data->usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;
            }
            break;

            default:
            {
                srch_data->search_request.starting_index  = 0;
                srch_data->search_request.requested_count = (NAV_USHORT)TEST_NAVMRDVR_SRCH_MAX_RSLTS;
                srch_data->usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data->usr_ctx.ntfy_type = NAV_SEARCH_OK;
            }
            break;
        }

        

        for(loop_cnt = 0; loop_cnt < param_values->sort_criteria.no_of_values; loop_cnt++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_SrchGetSortCriteriaParams", 
                "FilterCriteriaParams==> loop_cnt:%u, NoOfValues:%u, SortBy:%u, SortOrder:%u",
                loop_cnt, param_values->sort_criteria.no_of_values, 
                param_values->sort_criteria.sort_by[loop_cnt],
                param_values->sort_criteria.sort_order[loop_cnt]));
        }
        
        parambag_status = PARAMBAG_STATUS_OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMRDVR_SrchGetSortCriteriaParams", 
            "!!!!!!NULL param_values (or) srch_data"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMRDVR_SrchGetSortCriteriaParams", 
        "EXIT, parambag_status=[%u]", parambag_status));

    return(parambag_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_SrchGetSerchCriteriaParams
*
*  Description     : Function to assign different search criteria values
*
*  Parameters      : [OUT] TEST_NAVMRDVR_SRCH_PARAMBAG      *param_values, 
*                    [IN]  NAV_ULONG                        testcase_id,
*                    [OUT] TEST_NAVMRDVR_SRCH_NAVTOOL_PARAM *srch_data
*
*  Returns         : PARAMBAG_STATUS_OK / PARAMBAG_STATUS_NOT_OK
*
*******************************************************************************/
static PARAMBAG_API_STATUS Test_NAVMRDVR_SrchGetSerchCriteriaParams(
                                        TEST_NAVMRDVR_SRCH_PARAMBAG *param_values, 
                                        NAV_ULONG                   testcase_id,
                                        TEST_NAVMRDVR_SRCH_REQT     *srch_data)
{
    PARAMBAG_API_STATUS parambag_status = PARAMBAG_STATUS_NOT_OK;
    NAV_UBYTE           loop_cnt        = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMRDVR_SrchGetSerchCriteriaParams", 
        "ENTRY, testcase_id=[%lu]", testcase_id));
    
    if((NULL != param_values) && (NULL != srch_data))
    {
        switch(testcase_id)
        {
            case NAVMRDVR_TESTCASE_375:
            {
                param_values->search_criteria.no_of_values        = 1;
                param_values->search_criteria.group_count[0]      = 1;
                
                param_values->search_criteria.search_by[0]        = NAV_SEARCH_TITLE;
                param_values->search_criteria.operator[0]         = NAV_OPERATOR_EQUAL_TO;
                param_values->search_criteria.value[0]            = f_test_navmrdvr_item_obj_id;
                param_values->search_criteria.logical_operator[0] = NAV_LOGICAL_OP_NONE;
            }
            break;

            case NAVMRDVR_TESTCASE_376:
            {
                param_values->search_criteria.no_of_values        = 1;
                param_values->search_criteria.group_count[0]      = 1;
                
                param_values->search_criteria.search_by[0]        = NAV_SEARCH_TITLE;
                param_values->search_criteria.operator[0]         = NAV_OPERATOR_EQUAL_TO;
                param_values->search_criteria.value[0]            = "******";
                param_values->search_criteria.logical_operator[0] = NAV_LOGICAL_OP_NONE;
            }
            break;

            case NAVMRDVR_TESTCASE_377:
            {
                param_values->search_criteria.no_of_values        = 1;
                param_values->search_criteria.group_count[0]      = 1;
                
                param_values->search_criteria.search_by[0]        = NAV_SEARCH_CHANNEL_NR;
                param_values->search_criteria.operator[0]         = NAV_OPERATOR_EQUAL_TO;
                param_values->search_criteria.value[0]            = f_test_navmrdvr_item_ch_num;
                param_values->search_criteria.logical_operator[0] = NAV_LOGICAL_OP_NONE;
            }
            break;

            case NAVMRDVR_TESTCASE_378:
            {
                param_values->search_criteria.no_of_values        = 1;
                param_values->search_criteria.group_count[0]      = 1;
                
                param_values->search_criteria.search_by[0]        = NAV_SEARCH_CHANNEL_NR;
                param_values->search_criteria.operator[0]         = NAV_OPERATOR_LESS_THEN;
                param_values->search_criteria.value[0]            = f_test_navmrdvr_item_ch_num;
                param_values->search_criteria.logical_operator[0] = NAV_LOGICAL_OP_NONE;
            }
            break;

            case NAVMRDVR_TESTCASE_379:
            {
                param_values->search_criteria.no_of_values        = 1;
                param_values->search_criteria.group_count[0]      = 1;
                
                param_values->search_criteria.search_by[0]        = NAV_SEARCH_CHANNEL_NR;
                param_values->search_criteria.operator[0]         = NAV_OPERATOR_GREATER_THEN;
                param_values->search_criteria.value[0]            = f_test_navmrdvr_item_ch_num;
                param_values->search_criteria.logical_operator[0] = NAV_LOGICAL_OP_NONE;
            }
            break;

            case NAVMRDVR_TESTCASE_380:
            {
                param_values->search_criteria.no_of_values        = 1;
                param_values->search_criteria.group_count[0]      = 1;
                
                param_values->search_criteria.search_by[0]        = NAV_SEARCH_CHANNEL_NR;
                param_values->search_criteria.operator[0]         = NAV_OPERATOR_LESS_THEN_EQUAL_TO;
                param_values->search_criteria.value[0]            = f_test_navmrdvr_item_ch_num;
                param_values->search_criteria.logical_operator[0] = NAV_LOGICAL_OP_NONE;
            }
            break;

            case NAVMRDVR_TESTCASE_381:
            {
                param_values->search_criteria.no_of_values        = 1;
                param_values->search_criteria.group_count[0]      = 1;
                
                param_values->search_criteria.search_by[0]        = NAV_SEARCH_CHANNEL_NR;
                param_values->search_criteria.operator[0]         = NAV_OPERATOR_GREATER_THEN_EQUAL_TO;
                param_values->search_criteria.value[0]            = f_test_navmrdvr_item_ch_num;
                param_values->search_criteria.logical_operator[0] = NAV_LOGICAL_OP_NONE;
            }
            break;

            case NAVMRDVR_TESTCASE_382:
            {
                param_values->search_criteria.no_of_values        = 1;
                param_values->search_criteria.group_count[0]      = 1;
                
                param_values->search_criteria.search_by[0]        = NAV_SEARCH_CHANNEL_NR;
                param_values->search_criteria.operator[0]         = NAV_OPERATOR_NONE;
                param_values->search_criteria.value[0]            = f_test_navmrdvr_item_ch_num;
                param_values->search_criteria.logical_operator[0] = NAV_LOGICAL_OP_NONE;
            }
            break;

            case NAVMRDVR_TESTCASE_383:
            {
                param_values->search_criteria.no_of_values        = 2;
                param_values->search_criteria.group_count[0]      = 1;
                
                param_values->search_criteria.search_by[0]        = NAV_SEARCH_CHANNEL_NR;
                param_values->search_criteria.operator[0]         = NAV_OPERATOR_GREATER_THEN_EQUAL_TO;
                param_values->search_criteria.value[0]            = f_test_navmrdvr_low_ch_num;
                param_values->search_criteria.logical_operator[0] = NAV_LOGICAL_OP_OR;

                param_values->search_criteria.search_by[1]        = NAV_SEARCH_CHANNEL_NR;
                param_values->search_criteria.operator[1]         = NAV_OPERATOR_LESS_THEN_EQUAL_TO;
                param_values->search_criteria.value[1]            = f_test_navmrdvr_high_ch_num;
                param_values->search_criteria.logical_operator[1] = NAV_LOGICAL_OP_NONE;
            }
            break;

            case NAVMRDVR_TESTCASE_384:
            {
                param_values->search_criteria.no_of_values        = 2;
                param_values->search_criteria.group_count[0]      = 1;
                
                param_values->search_criteria.search_by[0]        = NAV_SEARCH_CHANNEL_NR;
                param_values->search_criteria.operator[0]         = NAV_OPERATOR_GREATER_THEN_EQUAL_TO;
                param_values->search_criteria.value[0]            = f_test_navmrdvr_low_ch_num;
                param_values->search_criteria.logical_operator[0] = NAV_LOGICAL_OP_AND;

                param_values->search_criteria.search_by[1]        = NAV_SEARCH_CHANNEL_NR;
                param_values->search_criteria.operator[1]         = NAV_OPERATOR_LESS_THEN_EQUAL_TO;
                param_values->search_criteria.value[1]            = f_test_navmrdvr_high_ch_num;
                param_values->search_criteria.logical_operator[1] = NAV_LOGICAL_OP_NONE;
            }
            break;

            case NAVMRDVR_TESTCASE_385:
            {
                param_values->search_criteria.no_of_values        = 2;
                param_values->search_criteria.group_count[0]      = 1;
                
                param_values->search_criteria.search_by[0]        = NAV_SEARCH_CHANNEL_NR;
                param_values->search_criteria.operator[0]         = NAV_OPERATOR_GREATER_THEN_EQUAL_TO;
                param_values->search_criteria.value[0]            = f_test_navmrdvr_high_ch_num;
                param_values->search_criteria.logical_operator[0] = NAV_LOGICAL_OP_OR;

                param_values->search_criteria.search_by[1]        = NAV_SEARCH_CHANNEL_NR;
                param_values->search_criteria.operator[1]         = NAV_OPERATOR_LESS_THEN_EQUAL_TO;
                param_values->search_criteria.value[1]            = f_test_navmrdvr_low_ch_num;
                param_values->search_criteria.logical_operator[1] = NAV_LOGICAL_OP_NONE;
            }
            break;

            case NAVMRDVR_TESTCASE_386:
            {
                param_values->search_criteria.no_of_values        = 2;
                param_values->search_criteria.group_count[0]      = 1;
                
                param_values->search_criteria.search_by[0]        = NAV_SEARCH_CHANNEL_NR;
                param_values->search_criteria.operator[0]         = NAV_OPERATOR_GREATER_THEN_EQUAL_TO;
                param_values->search_criteria.value[0]            = f_test_navmrdvr_high_ch_num;
                param_values->search_criteria.logical_operator[0] = NAV_LOGICAL_OP_AND;

                param_values->search_criteria.search_by[1]        = NAV_SEARCH_CHANNEL_NR;
                param_values->search_criteria.operator[1]         = NAV_OPERATOR_LESS_THEN_EQUAL_TO;
                param_values->search_criteria.value[1]            = f_test_navmrdvr_low_ch_num;
                param_values->search_criteria.logical_operator[1] = NAV_LOGICAL_OP_NONE;
            }
            break;

            case NAVMRDVR_TESTCASE_387:
            {
                param_values->search_criteria.no_of_values        = 2;
                param_values->search_criteria.group_count[0]      = 2;
                
                param_values->search_criteria.search_by[0]        = NAV_SEARCH_CHANNEL_NR;
                param_values->search_criteria.operator[0]         = NAV_OPERATOR_EQUAL_TO;
                param_values->search_criteria.value[0]            = f_test_navmrdvr_high_ch_num;
                param_values->search_criteria.logical_operator[0] = NAV_LOGICAL_OP_OR;

                param_values->search_criteria.search_by[1]        = NAV_SEARCH_TITLE;
                param_values->search_criteria.operator[1]         = NAV_OPERATOR_EQUAL_TO;
                param_values->search_criteria.value[1]            = f_test_navmrdvr_item_obj_id;
                param_values->search_criteria.logical_operator[1] = NAV_LOGICAL_OP_NONE;
            }
            break;

            case NAVMRDVR_TESTCASE_388:
            {
                param_values->search_criteria.no_of_values        = 2;
                param_values->search_criteria.group_count[0]      = 2;
                
                param_values->search_criteria.search_by[0]        = NAV_SEARCH_CHANNEL_NR;
                param_values->search_criteria.operator[0]         = NAV_OPERATOR_EQUAL_TO;
                param_values->search_criteria.value[0]            = f_test_navmrdvr_high_ch_num;
                param_values->search_criteria.logical_operator[0] = NAV_LOGICAL_OP_AND;

                param_values->search_criteria.search_by[1]        = NAV_SEARCH_TITLE;
                param_values->search_criteria.operator[1]         = NAV_OPERATOR_EQUAL_TO;
                param_values->search_criteria.value[1]            = f_test_navmrdvr_item_obj_id;
                param_values->search_criteria.logical_operator[1] = NAV_LOGICAL_OP_NONE;
            }
            break;
        }
        
        for(loop_cnt = 0; loop_cnt < param_values->search_criteria.no_of_values; loop_cnt++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_SrchGetSerchCriteriaParams", 
                "FilterCriteriaParams==> loop_cnt:%u, NoOfValues:%u, search_by:%u, operator:%u, value:%s, logical_operator:%u",
                loop_cnt, param_values->search_criteria.no_of_values, 
                param_values->search_criteria.search_by[loop_cnt],
                param_values->search_criteria.operator[loop_cnt],
                param_values->search_criteria.value[loop_cnt],
                param_values->search_criteria.logical_operator[loop_cnt]));
        }

        switch(testcase_id)
        {
            case NAVMRDVR_TESTCASE_382:
            {
                srch_data->usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;
            }
            break;

            case NAVMRDVR_TESTCASE_376:
            case NAVMRDVR_TESTCASE_378:
            {
                srch_data->usr_ctx.ntfy_type = NAV_SEARCH_EMPTY;
            }
            break;

            default:
            {
                srch_data->usr_ctx.ntfy_type = NAV_SEARCH_OK;
            }
            break;
        }

        srch_data->search_request.starting_index  = 0;
        srch_data->search_request.requested_count = (NAV_USHORT)TEST_NAVMRDVR_SRCH_MAX_RSLTS;
        srch_data->usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
        
        parambag_status = PARAMBAG_STATUS_OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMRDVR_SrchGetSerchCriteriaParams", 
            "!!!!!!NULL param_values (or) srch_data"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMRDVR_SrchGetSerchCriteriaParams", 
        "EXIT, parambag_status=[%u]", parambag_status));

    return(parambag_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_SrchTestcaseExitDebug
*
*  Description     : Testcase exit debug
*
*  Parameters      : [IN] NAV_UBYTE  *func_name, 
*                    [IN] STATUS     ret_status
*
*  Returns         : None
*
*******************************************************************************/
static void Test_NAVMRDVR_SrchTestcaseExitDebug(NAV_UBYTE  *func_name, 
                                                STATUS     ret_status)
{
    if(NULL != func_name)
    {
        if(OK == ret_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, (char *)func_name, 
                "############# TESTCASE PASSED ############# ret_status=[%u]", 
                ret_status));
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, (char *)func_name, 
                "############# TESTCASE FAILED ############# ret_status=[%u]", 
                ret_status));
        }
    }
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_SrchDestroyHandles
*
*  Description     : Function to destroy handles
*
*  Parameters      : [IN] PARAMBAG_PARAMETER_BAG  param_bag
*                    [IN] NAV_OPERATION_HANDLE    session_handle
*                    [IN] NAV_ULONG               resp_handle
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMRDVR_SrchDestroyHandles(
                                            PARAMBAG_PARAMETER_BAG param_bag,
                                            NAV_OPERATION_HANDLE   session_handle,
                                            NAV_ULONG              resp_handle)
{
    STATUS              status           = OK;
    PARAMBAG_API_STATUS parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS      navigator_status = NAV_STATUS_NOT_OK;
    NAVT_STATUS         navtool_status   = NAVT_STATUS_NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_SrchDestroyHandles", "Entry"));


    if(PARAMBAG_INVALID_HANDLE != param_bag)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_NAVMRDVR_SrchDestroyHandles", 
            "Destroying parambag handle, %u", param_bag));

        /* API to destroy the created parambag */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_SrchDestroyHandles",
                "!!!!! PARAMBAG_API_ParameterBagDestroy FAILED, parambag_status:[%u]",
                parambag_status));
            status = NOT_OK;
        }
    }

    if(NAV_INVALID_HANDLE != session_handle)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMRDVR_SrchDestroyHandles",
            "NAVIGATOR_API_DestroySearchSession() Called, session_handle:%u",
            session_handle));

        /* API to destroy search session */
        navigator_status = NAVIGATOR_API_DestroySearchSession(session_handle);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_SrchDestroyHandles", 
                "!!!!!!NAVIGATOR_API_DestroySearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            status = NOT_OK;
        }
    }

    if(NAVT_INVALID_NUM != resp_handle)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_NAVMRDVR_SrchDestroyHandles",
            "Destroying Resp Handle, resp_handle:0x0%x", resp_handle));

        /* Destroy response handle */
        navtool_status = NAVTOOLS_API_DestroyRespHandle(resp_handle);
        if(NAVT_STATUS_OK != navtool_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_SrchDestroyHandles",
                "!!!!! NAVTOOLS_API_DestroyRespHandle FAILED, navtool_status:[%u]",
                navtool_status));
            status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMRDVR_SrchDestroyHandles", "Exit, status=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_SrchResultValidation
*
*  Description     : Function to validate results
*
*  Parameters      : [IN] NAVT_REQ_PROPERTY_DATA_TYPE resp_data_type,
*                    [IN] NAV_ULONG                   prop_cnt,
*                    [IN] NAVT_REQUESTED_DATA_TYPES   *data,
*                    [IN] NAVT_REQ_PROPERTY_TYPE      property
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMRDVR_SrchResultValidation(
                                          NAVT_REQ_PROPERTY_DATA_TYPE resp_data_type,
                                          NAV_ULONG                   prop_cnt,
                                          NAVT_REQUESTED_DATA_TYPES   *data,
                                          NAVT_REQ_PROPERTY_TYPE      property)
{
    STATUS          status                     = NOT_OK;
    SYSTEM_STATUS   sys_status                 = SYSTEMSTRING_STATUS_FAILED;
    uint8_t         str_value[NAV_MAX_STR_LEN] = {0};
    uint32_t        actualLength               = 0;
    uint32_t        service_id                 = 0;
    uint32_t        network_id                 = 0;
    uint32_t        transport_id               = 0;
    uint32_t        event_id                   = 0;
    NAV_UBYTE       lp_cnt                     = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_SrchResultValidation", "ENTRY"));
    do
    {
        if(data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_SrchResultValidation", "!!!!!NULL data"));
            break;
        }

        for(lp_cnt = 0; lp_cnt < prop_cnt; lp_cnt++)
        {
            switch(resp_data_type)
            {

                case DATATYE_CHAR:
                {
                    printf("\n <<<<<< RESULT : DATATYE_CHAR[%u], prop_cnt:%u >>>>>>\n",
                        data[lp_cnt].char_value, prop_cnt);
                    
                    status = OK;
                }
                break;
                
                case DATATYPE_ULONG:
                {
                    printf("\n <<<<<< RESULT : DATATYPE_ULONG[%lu], prop_cnt:%u >>>>>>\n",
                        data[lp_cnt].ulong_value, prop_cnt);
                    
                    status = OK;
                }
                break;
                
                case DATATYPE_BOOL:
                {
                    printf("\n <<<<<< RESULT : DATATYPE_BOOL[%u], prop_cnt:%u >>>>>>\n",
                        data[lp_cnt].bool_value, prop_cnt);
                    
                    status = OK;
                }
                break;
                
                case DATATYPE_SYSTEM_TIMEDATE:
                {
                    printf("\n <<<<<< RESULT : DATATYPE_SYSTEM_TIMEDATE[%u], prop_cnt:%u >>>>>>\n",
                        data[lp_cnt].sys_datetime, prop_cnt);
                    
                    status = OK;
                }
                break;
        
                case DATATYPE_SYSTEM_STRING:
                {   
                    /* To get string value by passing its string handle */
                    sys_status = SYSTEMSTRING_GetBytes( data[lp_cnt].sys_string,
                                                SYSTEMSTRING_ENCODING_UNCHANGED,
                                                NAV_MAX_STR_LEN,
                                                &actualLength, str_value);
                    
                    if((SYSTEMSTRING_STATUS_OK != sys_status) || (0 == actualLength))
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_NAVMRDVR_SrchResultValidation",
                            "!!!!!SYSTEMSTRING_GetBytes() Failed,  sys_status:[%u], actualLength:[%u]", 
                            sys_status, actualLength));
                        break;
                    }

                    printf("\n <<<<<< RESULT : DATATYPE_SYSTEM_STRING[%s], prop_cnt:%u >>>>>>\n",
                        str_value, prop_cnt);

                    //SYSTEMSTRING_Destroy(data[lp_cnt].sys_string);

                    status = OK;
                }
                break;
                
                case DATATYPE_SYSTEM_LOCATOR_SERVICE:
                {
                    sys_status = SYSTEMLOCATOR_GetIntegerProperty(data[lp_cnt].sys_locator,
                       SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, &network_id);
                    
                    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_NAVMRDVR_SrchResultValidation",
                            "!!!!!SYSTEMLOCATOR_GetIntegerProperty() Failed, NETWORK_ID  sys_status:[%u]", 
                            sys_status));
                    }

                    sys_status = SYSTEMLOCATOR_GetIntegerProperty(data[lp_cnt].sys_locator,
                       SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, &transport_id);
                    
                    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_NAVMRDVR_SrchResultValidation",
                            "!!!!!SYSTEMLOCATOR_GetIntegerProperty() Failed,  TRANSPORT_STREAM_ID sys_status:[%u]", 
                            sys_status));
                    }

                    sys_status = SYSTEMLOCATOR_GetIntegerProperty(data[lp_cnt].sys_locator,
                       SYSTEMLOCATOR_PROPID_I_SERVICE_ID, &service_id);

                    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_NAVMRDVR_SrchResultValidation",
                            "!!!!!SYSTEMLOCATOR_GetIntegerProperty() Failed, SERVICE_ID sys_status:[%u]", 
                            sys_status));
                    }
                   
                    printf("\n <<<<<< RESULT : DATATYPE_SYSTEM_LOCATOR_SERVICE: %u:%u:%u, prop_cnt:%u >>>>>>\n",
                           service_id, transport_id, network_id, prop_cnt);

                    //SYSTEMLOCATOR_Delete(data[lp_cnt].sys_locator);

                    status = OK;
                }
                break;
                
                case DATATYPE_SYSTEM_LOCATOR_PROGRAMME: 
                {
                    sys_status = SYSTEMLOCATOR_GetIntegerProperty(data[lp_cnt].sys_locator,
                       SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, &network_id);
                    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_NAVMRDVR_SrchResultValidation",
                            "!!!!!SYSTEMLOCATOR_GetIntegerProperty() Failed, NETWORK_ID  sys_status:[%u]", 
                            sys_status));
                    }
            
                    sys_status = SYSTEMLOCATOR_GetIntegerProperty(data[lp_cnt].sys_locator,
                       SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, &transport_id);
                    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_NAVMRDVR_SrchResultValidation",
                            "!!!!!SYSTEMLOCATOR_GetIntegerProperty() Failed, TRANSPORT_STREAM_ID  sys_status:[%u]", 
                            sys_status));
                    }

                    sys_status = SYSTEMLOCATOR_GetIntegerProperty(data[lp_cnt].sys_locator,
                       SYSTEMLOCATOR_PROPID_I_SERVICE_ID, &service_id);
                    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_NAVMRDVR_SrchResultValidation",
                            "!!!!!SYSTEMLOCATOR_GetIntegerProperty() Failed, SERVICE_ID  sys_status:[%u]", 
                            sys_status));
                    }

                    sys_status = SYSTEMLOCATOR_GetIntegerProperty(data[lp_cnt].sys_locator,
                       SYSTEMLOCATOR_PROPID_I_EVENT_ID, &event_id);

                    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_NAVMRDVR_SrchResultValidation",
                            "!!!!!SYSTEMLOCATOR_GetIntegerProperty() Failed,  EVENT_ID sys_status:[%u]", 
                            sys_status));
                    }
                   
                    printf("\n <<<<<< RESULT : DATATYPE_SYSTEM_LOCATOR_PROGRAMME: %u:%u:%u:%u, prop_cnt:%u >>>>>>\n",
                           service_id, transport_id, network_id, event_id, prop_cnt);

                    //SYSTEMLOCATOR_Delete(data[lp_cnt].sys_locator);

                    status = OK;
                }
                break;
                
                case DATATYPE_SYSTEM_LOCATOR_GENERIC_URI:
                {
                    sys_status = SYSTEMLOCATOR_GetStringProperty(
                                               data[lp_cnt].sys_locator,
                                               SYSTEMLOCATOR_PROPID_S_URI,
                                               //SYSTEMLOCATOR_MAX_SIZE_URI_RESOURCE,
                                               NAV_MAX_STR_LEN,
                                               str_value);
                    
                    printf("\n <<<<<< RESULT : DATATYPE_SYSTEM_LOCATOR_GENERIC_URI:[%s], prop_cnt:%u >>>>>>\n", str_value, prop_cnt);

                    //SYSTEMLOCATOR_Delete(data[lp_cnt].sys_locator);

                    status = OK;
                }
                break;
            }
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMRDVR_SrchResultValidation", "EXIT, status=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_SrchGetAndValidateResults
*
*  Description     : Function to get & validate results
*
*  Parameters      : [IN] NAVT_ULONG                  resp_handle,
*                    [IN] NAVT_ULONG                  index,
*                    [IN] NAVT_REQ_PROPERTY_TYPE      property,
*                    [IN] NAVT_REQ_PROPERTY_DATA_TYPE resp_data_type
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMRDVR_SrchGetAndValidateResults(
                                    NAVT_ULONG                  resp_handle,
                                    NAVT_ULONG                  index,
                                    NAVT_REQ_PROPERTY_TYPE      property,
                                    NAVT_REQ_PROPERTY_DATA_TYPE resp_data_type)
{ 
    STATUS                      ret_status     = NOT_OK;
    NAVT_STATUS                 navtool_status = NAVT_STATUS_NOT_OK;
    NAVT_REQUESTED_DATA_TYPES   *data          = NULL;
    NAV_ULONG                   prop_cnt       = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_SrchGetAndValidateResults", "ENTRY"));

    do
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMRDVR_SrchGetAndValidateResults",
            "NAVTOOLS_API_GetProperty_count() Called"));

        /* API to get property count */
        navtool_status = NAVTOOLS_API_GetProperty_count(resp_handle, index,
                                                        property, &prop_cnt);
        if((NAVT_STATUS_OK != navtool_status) || (0 == prop_cnt))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_SrchGetAndValidateResults",
                "!!!!!NAVTOOLS_API_GetProperty_count() Failed, navtool_status:%u, prop_cnt:%u", 
                navtool_status, prop_cnt));
            break;
        }

        data = NAV_PORT_malloc(sizeof(NAVT_REQUESTED_DATA_TYPES) * prop_cnt);
        if(NULL == data)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_SrchGetAndValidateResults", 
                "!!!!!Memory allocation Failed --> data"));
            break;
        }

		memset(data, 0x00, sizeof(NAVT_REQUESTED_DATA_TYPES) * prop_cnt);
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMRDVR_SrchGetAndValidateResults",
            "NAVTOOLS_API_GetParameter_AtIndex() Called"));

        /* API to get result based on the index value */
        navtool_status = NAVTOOLS_API_GetParameter_AtIndex(resp_handle,
                                                    index, prop_cnt,
                                                    property, resp_data_type, 
                                                    data);
        if(NAVT_STATUS_OK != navtool_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_SrchGetAndValidateResults",
                "!!!!!NAVTOOLS_API_GetParameter_AtIndex() Failed, navtool_status:%u", 
                navtool_status));
            break;
        }

        /* Function to validate results */
        ret_status = Test_NAVMRDVR_SrchResultValidation(resp_data_type,
                                                        prop_cnt, data, property);

    }while(0);

    if(NULL != data)
    {
        NAV_PORT_free(data);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_SrchGetAndValidateResults", "EXIT, ret_status:[%u]",
        ret_status));

    return(OK);
}

#if 0
/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_SrchGetObjectId
*
*  Description     : Function to get initial object-id values to global variable
*
*  Parameters      : [IN] NAV_UBYTE *obj_Id
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMRDVR_SrchGetObjectId(NAV_UBYTE *obj_Id)
{
    STATUS                    ret_status       = NOT_OK;
    STATUS                    status           = NOT_OK;
    NAV_API_STATUS            navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_API_STATUS       parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAVT_STATUS               navtool_status   = NAVT_STATUS_NOT_OK;
    NAV_ULONG                 resp_handle      = NAV_INVALID_HANDLE;
    NAV_OPERATION_HANDLE      browse_handle    = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG    param_bag        = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMRDVR_BROWSE_DATA browse_data      = {0};
    NAV_ULONG                 indx             = 0;
    uint8_t                   title_buffer[NAV_MAX_STR_LEN] = {0};
    uint8_t                   objId_buffer[NAV_MAX_STR_LEN] = {0};
    NAVT_REQUESTED_DATA_TYPES data             = {0};
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_BrowGetObjectId", "ENTRY"));

    do
    {
        if(obj_Id == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowGetObjectId", "!!!!!NULL obj_Id"));
            break;
        }

        /* Function to Create and set parameters to its default values
         * for catalogue browsing 
         */
        parambag_status = Test_NAVMRDVR_BrowCreateAndSetParambag(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }
        
        strcpy((char *)browse_data.browse_req.object_id_str, (char *)obj_Id);
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = 0;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_DIRETCHILDREN;
        browse_data.browse_req.no_of_values     = 1;
        browse_data.browse_req.filter_type[0]   = NAV_FILTER_CHANNEL_NR;

        browse_data.user_ctx.api_type  = NAV_API_TYPE_BROWSE;
        browse_data.user_ctx.ntfy_type = NAV_BROWSE_OK;

        /* Function to initiate browse operation & to get resp handle */
        navigator_status = Test_NAVMRDVR_BrowsPerformBrowseOperation(&browse_handle, 
                                                                param_bag,
                                                                &browse_data );
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }
        
        resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle;

        for(indx = 0; indx < f_test_navmrdvr_browse_response.number_returned; indx++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowGetObjectId",
                "NAVIGATOR_API_GetParameter_AtIndex() Called for indx=[%u], total_count=[%u]",
                indx, f_test_navmrdvr_browse_response.total_count));

            status = Test_NAVMRDVR_SrchGetStringValue(resp_handle, indx, 
                                                      PARAM_TYPE_TITLE, 
                                                      title_buffer);
            if(OK != status)
            {
                break;
            }

            status = Test_NAVMRDVR_SrchGetStringValue(resp_handle, indx, 
                                                      PARAM_TYPE_OBJECT_ID, 
                                                      objId_buffer);
            if(OK != status)
            {
                break;
            }
            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowGetObjectId",
                "title_buffer=[%s], objId_buffer[%s]",
                title_buffer, objId_buffer));

            if(!strcmp((char *)obj_Id, (char *)f_test_navmrdvr_pvr_obj_id))
            {
                strcpy((char *)f_test_navmrdvr_item_obj_id, (char *)objId_buffer);

                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowGetObjectId",
                "<<<< Copied Item ObjId >>>>> f_test_navmrdvr_item_obj_id = [%s]",
                f_test_navmrdvr_item_obj_id));

                /* Navtool API to get parameter by its indx value */
                navtool_status = NAVTOOLS_API_GetParameter_AtIndex( resp_handle,
                                                                    indx, 1, 
                                                                    PARAM_TYPE_CHANNEL_NR,
                                                                    DATATYPE_ULONG,
                                                                    &data);
                if(NAVT_STATUS_OK != navtool_status)
                {
                    break;
                }

                sprintf(f_test_navmrdvr_item_ch_num, "%lu", data.ulong_value);
                sprintf(f_test_navmrdvr_low_ch_num,  "%lu", data.ulong_value - 1);
                sprintf(f_test_navmrdvr_high_ch_num, "%lu", data.ulong_value + 1);

                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowGetObjectId",
                "<<<< Copied Item ChNum >>>>> f_test_navmrdvr_item_ch_num = [%s], <:%s, >:%s",
                f_test_navmrdvr_item_ch_num,
                f_test_navmrdvr_low_ch_num,
                f_test_navmrdvr_high_ch_num));
                    
                ret_status = OK;
                break;
            }
            else
            {
                if(!strcmp((char *)title_buffer, (char *)TEST_NAVMRDVR_PVR_CONTAINER))
                {
                    strcpy((char *)f_test_navmrdvr_pvr_obj_id, (char *)objId_buffer);

                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMRDVR_BrowGetObjectId",
                    "<<<< Copied PVR ObjId >>>>> f_test_navmrdvr_pvr_obj_id = [%s]",
                    f_test_navmrdvr_pvr_obj_id));
                    
                    ret_status = OK;
                }

                if(!strcmp((char *)title_buffer, (char *)TEST_NAVMRDVR_EPG_CONTAINER))
                {
                    strcpy((char *)f_test_navmrdvr_epg_obj_id, (char *)objId_buffer);

                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMRDVR_BrowGetObjectId",
                    "<<<< Copied EPG ObjId >>>>> f_test_navmrdvr_epg_obj_id = [%s]",
                    f_test_navmrdvr_epg_obj_id));
                    
                    ret_status = OK;
                }
            }
        }
        
    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMRDVR_BrowGetObjectId", "EXIT, ret_status=[%u]", ret_status));

    return(ret_status);
}
#endif

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_SrchGetGlobalValues
*
*  Description     : Function to get device-info & obj-id values
*
*  Parameters      : None
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMRDVR_SrchGetGlobalValues()
{
    STATUS    status = NOT_OK;
    NAV_ULONG ch_id  = 0;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_NAVMRDVR_SrchGetGlobalValues", "Entry"));
    
    do
    {
        if(f_test_navmrdvr_deviceinfo_status == NAV_TRUE)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_SrchGetGlobalValues",
                "<<< Initial Values are already got >>>"));
            
            status = OK;
            break;
        }

        /* Function to discover devices and to get device information */
        status = Test_NAVMRDVR_DiscoveryGetPartialDeviceInfo(
                                        &f_test_navmrdvr_discovery_handle,
                                        &f_test_navmrdvr_device_info);
        if(OK != status)
        {
            break;
        }

		Test_NAVMRDVR_BrowSetDeviceInfo(&f_test_navmrdvr_device_info);

        /* Function to get PVR object-id to the global variable */
        status = Test_NAVMRDVR_BrowGetObjectId(TEST_NAVMRDVR_PVR_OBJ_ID,
                                        (void *)f_test_navmrdvr_pvr_obj_id);
        if(OK != status)
        {
            break;
        }
		
		Test_NAVMRDVR_BrowSetPvrObjId(f_test_navmrdvr_pvr_obj_id);

#if 0   /* TEST_NAVMRDVR_EPG_OBJ_ID : For future use */
		/* Function to get Video-item object-id to the global variable */
        status = Test_NAVMRDVR_BrowGetObjectId(TEST_NAVMRDVR_EPG_OBJ_ID,
                                         (void *)f_test_navmrdvr_epg_obj_id);
        if(OK != status)
        {
            break;
        }
#endif

#if 0   /* TEST_NAVMRDVR_ITEM_OBJ_ID : For future use */
        /* Function to get Video-item object-id to the global variable */
        status = Test_NAVMRDVR_BrowGetObjectId(TEST_NAVMRDVR_ITEM_OBJ_ID,
                                        (void *)f_test_navmrdvr_item_obj_id);
        if(OK != status)
        {
            break;
        }
#endif

#if 0   /* TEST_NAVMRDVR_ITEM_CH_NUM : For future use */
        /* Function to get Video-item object-id to the global variable */
        status = Test_NAVMRDVR_BrowGetObjectId(TEST_NAVMRDVR_ITEM_CH_NUM,
                                                (void *)&ch_id);
        if(OK != status)
        {
            break;
        }

        sprintf(f_test_navmrdvr_item_ch_num, "%lu", ch_id);
        sprintf(f_test_navmrdvr_low_ch_num,  "%lu", ch_id - 1);
        sprintf(f_test_navmrdvr_high_ch_num, "%lu", ch_id + 1);

		DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMRDVR_SrchGetGlobalValues",
            "<<< ChNum : %lu, %lu. %lu >>>", f_test_navmrdvr_item_ch_num,
            								 f_test_navmrdvr_low_ch_num,
            								 f_test_navmrdvr_high_ch_num));
#endif
        f_test_navmrdvr_deviceinfo_status = NAV_TRUE;
        status = OK;
        
    }while(0);

    if(f_test_navmrdvr_deviceinfo_status != NAV_TRUE)
    {
        /* Function to stop device discovery in the failed case */
        NAVIGATOR_API_DeviceDiscoveryStop(f_test_navmrdvr_discovery_handle);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_NAVMRDVR_SrchGetGlobalValues", "Exit, status:%u", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_SrchGetResponseCount
*
*  Description     : Function to get & validate result response count
*
*  Parameters      : [IN] NAV_ULONG resp_handle
*
*  Returns         : STATUS -> OK/ NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMRDVR_SrchGetResponseCount(NAV_ULONG resp_handle)
{
    STATUS               ret_status     = NOT_OK;
    NAVT_STATUS          navtool_status = NAVT_STATUS_NOT_OK;
    NAVT_ULONG           act_count      = 0;
    NAVT_ULONG           exp_count      = 0;
    NAVT_RESP_COUNT_TYPE count_type     = RESP_COUNT_NONE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_SrchGetResponseCount", "Entry, RespHndl:%u", resp_handle));

	/*
	* 8-Mar-2012 : Navigator is not giving items & containers count as this
	*			   value is not using anywhere in the main code
	*/
    for(count_type = RESP_COUNT_TOTAL; count_type < RESP_COUNT_ITEM; count_type++)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMRDVR_SrchGetResponseCount",
            "NAVTOOLS_API_GetResponse_count() Called for count_type=[%u]", 
            count_type));

        /* API to get number of responses */
        navtool_status = NAVTOOLS_API_GetResponse_count(resp_handle, 
                                                    count_type, &act_count);
        if(NAVT_STATUS_OK != navtool_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_SrchGetResponseCount",
                "!!!!! NAVTOOLS_API_GetResponse_count() Failed for count_type=[%u], navigator_status=[%u]",
                count_type, navtool_status));
            ret_status = NOT_OK;
            break;
        }

        switch(count_type)
        {
            case RESP_COUNT_TOTAL:
            {
                exp_count = f_test_navmrdvr_srch_response.total_count;
                
            }
            break;
            
            case RESP_COUNT_NUM_RETURNED:
            {
                exp_count = f_test_navmrdvr_srch_response.number_returned;
                
            }
            break;

            case RESP_COUNT_ITEM:
            {
                exp_count = f_test_navmrdvr_srch_response.items_returned;
                
            }
            break;
            
            case RESP_COUNT_CONTAINER:
            {
                exp_count = f_test_navmrdvr_srch_response.containers_returned;
                
            }
            break;
        }

        if(exp_count == act_count)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_SrchGetResponseCount",
                "Act & Exp Count is SUCCESS for count_type=[%u], %u == %u",
                count_type, act_count, exp_count));
            ret_status = OK;
            exp_count  = 0;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_SrchGetResponseCount",
                "!!!!! Act & Exp Count is not matching for count_type=[%u], %u != %u",
                count_type, act_count, exp_count));
            ret_status = NOT_OK;
            break;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMRDVR_SrchGetResponseCount", "EXIT, status=[%u]", ret_status));
        
    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_SrchSetNullParambag
*
*  Description     : Function to set Null values to parambag
*
*  Parameters      : [OUT] PARAMBAG_PARAMETER_BAG     *param_bag, 
*                    [IN] TEST_NAVMRDVR_SRCH_PARAMBAG *param_values,
*                    [IN] NAV_ULONG                   testcase_id
*
*  Returns         : PARAMBAG_STATUS_OK / PARAMBAG_STATUS_NOT_OK
*
*******************************************************************************/
static PARAMBAG_API_STATUS Test_NAVMRDVR_SrchSetNullParambag(
                                        PARAMBAG_PARAMETER_BAG      *param_bag, 
                                        TEST_NAVMRDVR_SRCH_PARAMBAG *param_values,
                                        NAV_ULONG                   testcase_id)
{
    NAV_SEARCH_SORT_CRITERIA    sort_criteria        = {0};
    NAV_SEARCH_REQD_FILTERS     filter_criteria      = {0};
    NAV_SEARCH_SEARCH_CRITERIA  search_criteria      = {0};
    NAV_SEARCH_CONFIGURATION    search_configuration = {{0}};
    PARAMBAG_BAG_PARAMETER      set_param[8]         = {{0}};
    PARAMBAG_API_STATUS         parambag_status      = PARAMBAG_STATUS_NOT_OK;
    NAV_USHORT                  indx                 = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_NAVMRDVR_SrchSetNullParambag", "ENTRY"));

    do
    {
        if((NULL == param_bag) || (NULL == param_values))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_SrchSetNullParambag", 
                "!!!!!NULL param_bag (or) param_values"));
            break;
        }

        /*************** NAV_PARAM_TYPE_SEARCH_CONFIGURATION ******************/
        strcpy((char *)search_configuration.object_id, (char *)param_values->search_configuration.object_id);
        search_configuration.max_results_req    = param_values->search_configuration.max_results_req;
        search_configuration.time_out_limit     = param_values->search_configuration.time_out_limit;
        search_configuration.search_lang        = param_values->search_configuration.search_lang;

        set_param[0].type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_CONFIGURATION;
        set_param[0].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        set_param[0].data.aggr_data.data     = (void *) &search_configuration;
        set_param[0].data.aggr_data.data_len = sizeof(NAV_SEARCH_CONFIGURATION);


        /************* NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO ***************/
        set_param[1].type                    = NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO;
        set_param[1].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        set_param[1].data.aggr_data.data     = &param_values->device_info.partial_device_info; 
        set_param[1].data.aggr_data.data_len = sizeof(NAV_PARTIAL_DEVICE_INFO);
        

        /****************** NAV_PARAM_TYPE_SEARCH_FILTERS *********************/
        filter_criteria.no_of_values = param_values->filter_criteria.no_of_values;
        filter_criteria.filter_type  = param_values->filter_criteria.filter_type;

        set_param[2].type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_FILTERS;
        set_param[2].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        set_param[2].data.aggr_data.data     = (void *) &filter_criteria;
        set_param[2].data.aggr_data.data_len = sizeof(NAV_SEARCH_REQD_FILTERS);     


        /*************** NAV_PARAM_TYPE_SEARCH_REQD_ASSET_TYPE ****************/
/*      reqd_asset_type.no_of_values     = param_values->reqd_asset_type.no_of_values;
        reqd_asset_type.reqd_asset_type  = param_values->reqd_asset_type.asset_type;
        reqd_asset_type.logical_operator = param_values->reqd_asset_type.logical_operator;
    
        set_param[3].type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_REQD_ASSET_TYPE;
        set_param[3].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        set_param[3].data.aggr_data.data     = (void *) &reqd_asset_type;
        set_param[3].data.aggr_data.data_len = sizeof(NAV_SEARCH_REQD_ASSET_TYPE);
        
*/
        /*************** NAV_PARAM_TYPE_SEARCH_SEARCH_CRITERIA ****************/
        search_criteria.no_of_values     = param_values->search_criteria.no_of_values;
        search_criteria.group_count      = param_values->search_criteria.group_count;
        search_criteria.search_by        = param_values->search_criteria.search_by;
        search_criteria.operator         = param_values->search_criteria.operator;
        search_criteria.logical_operator = param_values->search_criteria.logical_operator;
        search_criteria.value            = param_values->search_criteria.value;

        set_param[4].type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_SEARCH_CRITERIA;
        set_param[4].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        set_param[4].data.aggr_data.data     = (void *) &search_criteria;
        set_param[4].data.aggr_data.data_len = sizeof(NAV_SEARCH_SEARCH_CRITERIA);
        

        /**************** NAV_PARAM_TYPE_SEARCH_SORT_CRITERIA *****************/
        sort_criteria.no_of_values = param_values->sort_criteria.no_of_values;
        sort_criteria.sort_by      = param_values->sort_criteria.sort_by;
        sort_criteria.sort_order   = param_values->sort_criteria.sort_order;
        
        set_param[5].type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_SORT_CRITERIA;
        set_param[5].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        set_param[5].data.aggr_data.data     = (void *) &sort_criteria;
        set_param[5].data.aggr_data.data_len = sizeof(NAV_SEARCH_SORT_CRITERIA);    
        

        /*************** NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE ****************/
        set_param[6].type                        = NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        set_param[6].data_type                   = PARAMBAG_PARAM_DATATYPE_STRING;
        set_param[6].data.string_data.string     = (PARAMBAG_UBYTE *)param_values->set_language.language;
        set_param[6].data.string_data.string_len = NAV_MAX_STR_LEN;


        /************** NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE ***************/
        set_param[3].type             =  NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        set_param[3].data_type        =  PARAMBAG_PARAM_DATATYPE_INT;
        set_param[3].data.int_value   =  param_values->navigator_type.type_of_dev;

        switch(testcase_id)
        {
            case NAVMRDVR_TESTCASE_438:
            {
                set_param[0].data.aggr_data.data = NULL;
            }
            break;

            case NAVMRDVR_TESTCASE_439:
            {
                set_param[1].data.aggr_data.data = NULL;
                
            }
            break;

            case NAVMRDVR_TESTCASE_440:
            {
                set_param[2].data.aggr_data.data = NULL;
            }
            break;

            case NAVMRDVR_TESTCASE_441:
            {
                filter_criteria.no_of_values = param_values->filter_criteria.no_of_values;
                filter_criteria.filter_type  = NULL;
                set_param[2].data.aggr_data.data = (void *) &filter_criteria;
            }
            break;

            case NAVMRDVR_TESTCASE_442:
            {
                set_param[3].data.aggr_data.data = NULL;
            }
            break;

            case NAVMRDVR_TESTCASE_443:
            {
                set_param[4].data.aggr_data.data = NULL;
            }
            break;

            case NAVMRDVR_TESTCASE_444:
            {
                search_criteria.search_by        = NULL;
                search_criteria.operator         = param_values->search_criteria.operator;
                search_criteria.logical_operator = param_values->search_criteria.logical_operator;
                search_criteria.value            = param_values->search_criteria.value;

                set_param[4].data.aggr_data.data = (void *) &search_criteria;
            }
            break;

            case NAVMRDVR_TESTCASE_445:
            {
                search_criteria.search_by        = param_values->search_criteria.search_by;
                search_criteria.operator         = NULL;
                search_criteria.logical_operator = param_values->search_criteria.logical_operator;
                search_criteria.value            = param_values->search_criteria.value;

                set_param[4].data.aggr_data.data = (void *) &search_criteria;
            }
            break;

            case NAVMRDVR_TESTCASE_446:
            {
                search_criteria.search_by        = param_values->search_criteria.search_by;
                search_criteria.operator         = param_values->search_criteria.operator;
                search_criteria.logical_operator = NULL;
                search_criteria.value            = param_values->search_criteria.value;

                set_param[4].data.aggr_data.data = (void *) &search_criteria;
            }
            break;

            case NAVMRDVR_TESTCASE_447:
            {
                search_criteria.search_by        = param_values->search_criteria.search_by;
                search_criteria.operator         = param_values->search_criteria.operator;
                search_criteria.logical_operator = param_values->search_criteria.logical_operator;
                search_criteria.value            = NULL;

                set_param[4].data.aggr_data.data = (void *) &search_criteria;
            }
            break;

            case NAVMRDVR_TESTCASE_448:
            {
                set_param[5].data.aggr_data.data = NULL;
            }
            break;

            case NAVMRDVR_TESTCASE_449:
            {
                sort_criteria.sort_by      = NULL;
                sort_criteria.sort_order   = param_values->sort_criteria.sort_order;
                set_param[5].data.aggr_data.data  = (void *) &sort_criteria;
            }
            break;

            case NAVMRDVR_TESTCASE_450:
            {
                sort_criteria.sort_by      = param_values->sort_criteria.sort_by;
                sort_criteria.sort_order   = NULL;
                set_param[5].data.aggr_data.data  = (void *) &sort_criteria;
            }
            break;

            case NAVMRDVR_TESTCASE_451:
            {
                set_param[6].data.string_data.string = NULL;
            }
            break;
        }


        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMRDVR_SrchSetNullParambag", "PARAMBAG_API_Create() Called"));

        /* API to create parambag */
        parambag_status = PARAMBAG_API_Create(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_SrchSetNullParambag", 
                "!!!!!!PARAMBAG_API_Create() Failed, parambag_status=[%u]",
                parambag_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMRDVR_SrchSetNullParambag", 
            "PARAMBAG_API_SetParameter() called, param_bag=[%u], indx=[%u]",
            param_bag, indx));

        /* API to set parambag values */
        parambag_status = PARAMBAG_API_SetParameter(*param_bag, set_param, 7);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_SrchSetNullParambag", 
                "!!!!!!PARAMBAG_API_SetParameter() Failed, parambag_status=[%u]",
                parambag_status));
            break;
        }
        
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
            "Test_NAVMRDVR_SrchSetNullParambag",
            "EXIT, parambag_status=[%u]", parambag_status));

    return(parambag_status);
}

/* GLOBAL FUNCTION IMPLEMENTATIONS */

            /*******************************************************************
            *               MRDVR - Navigator Search Testcases
            *******************************************************************/
/*******************************************************************************
*
*  Function Name   : NAVMRDVR_301_SrchForPvrCont
*
*  Description     : Testcase to initiate NAvigator search for PVR container
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag for Navigator search
*                    3)Create search session and start navigator search
*					 4)Get and validate result response count & its value
*                    5)Finally destroy handles 
*
*                  [PASS Criteria] : Test_NAVMRDVR_SrchGetAndValidateResults()
*							shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
* 
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_301_SrchForPvrCont(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_USHORT                  count            = 0;
    NAV_USHORT                  lp_cnt           = 0;
    TEST_NAVMRDVR_SRCH_PARAMBAG *param_values    = NULL;
    TEST_NAVMRDVR_SRCH_REQT     srch_data        = {{0}};

    TEST_NAVMRDVR_SRCH_NAVTOOL_PARAM   indx_params[] =
    {
        {{PARAM_TYPE_RESTRICTED},               {DATATYPE_BOOL}},
        {{PARAM_TYPE_OBJECT_ID},                {DATATYPE_SYSTEM_STRING}},
        {{PARAM_TYPE_PARENT_ID},                {DATATYPE_SYSTEM_STRING}},
        {{PARAM_TYPE_TITLE},                    {DATATYPE_SYSTEM_STRING}},
        {{PARAM_TYPE_CLASS},                    {DATATYPE_SYSTEM_STRING}},
        {{PARAM_TYPE_CHANNEL_ID},               {DATATYPE_SYSTEM_LOCATOR_SERVICE}},
        {{PARAM_TYPE_PROGRAM_ID},               {DATATYPE_SYSTEM_LOCATOR_PROGRAMME}},
        {{PARAM_TYPE_SERIES_ID},                {DATATYPE_ULONG}},
        {{PARAM_TYPE_RATING},                   {DATATYPE_SYSTEM_STRING}},
        {{PARAM_TYPE_RECORD_START_DATETIME},    {DATATYPE_SYSTEM_TIMEDATE}},
        {{PARAM_TYPE_DURATION},                 {DATATYPE_SYSTEM_TIMEDATE}},
        {{PARAM_TYPE_RES_SIZE},                 {DATATYPE_ULONG}},
        {{PARAM_TYPE_CHANNEL_NR},               {DATATYPE_ULONG}},
        {{PARAM_TYPE_CHANNEL_NAME},             {DATATYPE_SYSTEM_STRING}},
        {{PARAM_TYPE_DESCRIPTION},              {DATATYPE_SYSTEM_STRING}},
        {{PARAM_TYPE_SCHD_START_TIME},          {DATATYPE_SYSTEM_TIMEDATE}},
        //{{PARAM_TYPE_SCHD_END_TIME},            {DATATYPE_SYSTEM_TIMEDATE}},
        {{PARAM_TYPE_SCHD_DURATION},            {DATATYPE_SYSTEM_STRING}},
        {{PARAM_TYPE_PAY_PERVIEW},              {DATATYPE_SYSTEM_STRING}},
        {{PARAM_TYPE_RECORD_DURATION},          {DATATYPE_SYSTEM_TIMEDATE}},
        {{PARAM_TYPE_GENRE},                    {DATATYPE_ULONG}},
        {{PARAM_TYPE_SERVICE_TYPE},             {DATATYPE_ULONG}},
        {{PARAM_TYPE_BASE_TYPE},                {DATATYPE_ULONG}},
        {{PARAM_TYPE_BOOKING_TIME},             {DATATYPE_SYSTEM_TIMEDATE}},
        {{PARAM_TYPE_BOOKING_TYPE},             {DATATYPE_ULONG}},
        {{PARAM_TYPE_BOOKING_DISK_QUOTA_NAME},  {DATATYPE_SYSTEM_STRING}},
        {{PARAM_TYPE_BOOKING_ACTIVE},           {DATATYPE_BOOL}},
        {{PARAM_TYPE_BOOKING_KEEP},             {DATATYPE_BOOL}},
        {{PARAM_TYPE_BOOKING_LOCK},             {DATATYPE_BOOL}},
        {{PARAM_TYPE_REC_STATUS},               {DATATYPE_ULONG}},
        {{PARAM_TYPE_REMINDER_STATUS},          {DATATYPE_ULONG}},
        {{PARAM_TYPE_IS_SERIES_LINKED},         {DATATYPE_BOOL}},
        {{PARAM_TYPE_IS_VIEWED},                {DATATYPE_BOOL}},
        {{PARAM_TYPE_PDL_DOWNLOAD_STATUS},      {DATATYPE_ULONG}},
        {{PARAM_TYPE_PUSH_LOCATOR},             {DATATYPE_SYSTEM_STRING}},
        {{PARAM_TYPE_SEARCHABLE},               {DATATYPE_BOOL}},
        {{PARAM_TYPE_FECM_ID},                  {DATATYPE_ULONG}},
        {{PARAM_TYPE_BOOKING_TIME_OFFSET},      {DATATYPE_ULONG}},
        {{PARAM_TYPE_IS_PLAYING},               {DATATYPE_BOOL}}
    };

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_301_SrchForPvrCont", "ENTRY"));

    do
    {
        param_values = (TEST_NAVMRDVR_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMRDVR_301_SrchForPvrCont", "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

		memset(param_values, 0x00, sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG));
        
        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;

        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        /* Set parameters to parambag for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = 1;
        srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;

        /* Function to start Navigator search */
        navigator_status = Test_NAVMRDVR_SrchReqContent(param_bag, &session_handle, &srch_data);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        resp_handle = f_test_navmrdvr_srch_response.mrdvr_resp_handle;

        /* Function to get & validate result response count */
        if(OK != Test_NAVMRDVR_SrchGetResponseCount(resp_handle))
        {
            break;
        }

        for(lp_cnt = 0; lp_cnt < 38; lp_cnt++)
        {
            for(count = 0; count < f_test_navmrdvr_srch_response.number_returned; count++)
            {
                /* Function to get & validate results */
                ret_status = Test_NAVMRDVR_SrchGetAndValidateResults(resp_handle,
                                               count, indx_params[lp_cnt].prop_type[0],
                                               indx_params[lp_cnt].prop_dataType[0]);
                if(OK != ret_status)
                {
                    break;
                }
            }

            if(OK != ret_status)
            {
                break;
            }
        }
        
    }while(0);

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, session_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_302_SrchForDiffConfiguration
*
*  Description     : Testcase to initiate Navigator Search for different types
*					 of search configurations
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag for Navigator search
*                    3)Create search session and start navigator search
*					 4)Get and validate result response count & OBJ-ID value
*                    5)Finally destroy all handles                    
*
*                  [PASS Criteria] : Test_NAVMRDVR_SrchGetAndValidateResults()
*									 shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_302_SrchForDiffConfiguration(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;
    NAV_USHORT                  count            = 0;
    TEST_NAVMRDVR_SRCH_PARAMBAG *param_values    = NULL;
    TEST_NAVMRDVR_SRCH_REQT     srch_data        = {{0}};
    NAV_UBYTE                   indx  = testcase_id % NAVMRDVR_TESTCASE_302;

    TEST_NAVMRDVR_SEARCH_CONFIG search_config[] =   
    {
        /*INDX*/ /*********//******** OBJECT-ID *******//***********MAX RESULTS*****************//*TIMEOUT*//******SRCH-LANG******/

        /* 00 */ {NAV_FALSE, f_test_navmrdvr_pvr_obj_id, (NAV_ULONG)TEST_NAVMRDVR_SRCH_MAX_RSLTS,    0,      NAV_LANGUAGE_ENGLISH},
        /* 01 */ {NAV_FALSE, (NAV_UBYTE *)"CORE_DROID",  (NAV_ULONG)TEST_NAVMRDVR_SRCH_MAX_RSLTS,    0,      NAV_LANGUAGE_ENGLISH},
        /* 02 */ {NAV_FALSE, (NAV_UBYTE *)"",            (NAV_ULONG)TEST_NAVMRDVR_SRCH_MAX_RSLTS,    0,      NAV_LANGUAGE_ENGLISH},
        /* 03 */ {NAV_FALSE, f_test_navmrdvr_pvr_obj_id, 0,                                          0,      NAV_LANGUAGE_ENGLISH},
        /* 04 */ {NAV_FALSE, f_test_navmrdvr_pvr_obj_id, 1,                                          0,      NAV_LANGUAGE_ENGLISH},
        /* 05 */ {NAV_FALSE, f_test_navmrdvr_pvr_obj_id, (NAV_ULONG)TEST_NAVMRDVR_SRCH_MAX_RSLTS,    5,      NAV_LANGUAGE_ENGLISH},
        /* 06 */ {NAV_FALSE, f_test_navmrdvr_pvr_obj_id, (NAV_ULONG)TEST_NAVMRDVR_SRCH_MAX_RSLTS,    0,      NAV_LANGUAGE_INVALID},
        /* 07 */ {NAV_FALSE, f_test_navmrdvr_pvr_obj_id, (NAV_ULONG)TEST_NAVMRDVR_SRCH_MAX_RSLTS,    0,      NAV_LANGUAGE_HEBREW},
        /* 08 */ {NAV_FALSE, f_test_navmrdvr_pvr_obj_id, (NAV_ULONG)TEST_NAVMRDVR_SRCH_MAX_RSLTS,    0,      (NAV_LANGUAGE)TEST_NAVMRDVR_SRCH_INVALID_VALUE},
    };

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_302_SrchForDiffConfiguration", 
        "ENTRY, TC:%lu, Indx:%u, Obj_id:%s, Max_results:%u, Timeout:%u, Srch_lang:%u",
        testcase_id, indx, search_config[indx].object_id, search_config[indx].max_results_req, 
        search_config[indx].time_out_limit, search_config[indx].search_lang));

    do
    {
        param_values = (TEST_NAVMRDVR_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMRDVR_302_SrchForDiffConfiguration",
                "!!!!! NAV_PORT_malloc() for param_values Failed"));
            break;
        }

		memset(param_values, 0x00, sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG));

        memcpy(&param_values->search_configuration, &search_config[indx], sizeof(TEST_NAVMRDVR_SEARCH_CONFIG));
        
        param_values->device_info.set_status         = NAV_TRUE;
        param_values->filter_criteria.set_status     = NAV_TRUE;
        param_values->search_criteria.set_status     = NAV_TRUE;
        param_values->sort_criteria.set_status       = NAV_TRUE;
        param_values->navigator_type.set_status      = NAV_TRUE;
        param_values->set_language.set_status        = NAV_TRUE;

        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        param_values->search_configuration.set_status = NAV_TRUE;

        /* Set parameters to parambag for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = 1;
        srch_data.usr_ctx.api_type = NAV_API_TYPE_SEARCH;

		switch(testcase_id)
		{
			case NAVMRDVR_TESTCASE_303:
			case NAVMRDVR_TESTCASE_304:
			case NAVMRDVR_TESTCASE_308:
			{
				srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;
			}
			break;

			default:
			{
				srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;
			}
			break;
		}

        /* Function to start Navigator search */
        navigator_status = Test_NAVMRDVR_SrchReqContent(param_bag, &session_handle, &srch_data);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        if(NAV_SEARCH_NOT_OK == srch_data.usr_ctx.ntfy_type)
        {
            ret_status = OK;
            break;
        }

        resp_handle = f_test_navmrdvr_srch_response.mrdvr_resp_handle;

        /* Function to get & validate result response count */
        if(OK != Test_NAVMRDVR_SrchGetResponseCount(resp_handle))
        {
            break;
        }

        for(count = 0; count < f_test_navmrdvr_srch_response.number_returned; count++)
        {
            /* Function to get OBJ-ID value & to validate result */
            ret_status = Test_NAVMRDVR_SrchGetAndValidateResults(resp_handle, count, PARAM_TYPE_OBJECT_ID, DATATYPE_SYSTEM_STRING);
            if(OK != ret_status)
            {
                break;
            }
        }
        
    }while(0);

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, session_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_311_SrchForDiffFilterCriteria
*
*  Description     : Testcase for Navigator Search for different types of filter
*					 criteria
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*					 2)Set different filter criteria values
*                    3)Set parameters to parambag
*                    4)Create search session and start navigator search
*					 5)Get and validate result response count & its value
*                    6)Finally destroy all handles                   
*
*                  [PASS Criteria] : Test_NAVMRDVR_SrchGetAndValidateResults()
*									 shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_311_SrchForDiffFilterCriteria(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    TEST_NAVMRDVR_SRCH_REQT     srch_data        = {{0}};
    TEST_NAVMRDVR_SRCH_PARAMBAG *param_values    = NULL;
    TEST_NAVMRDVR_SRCH_NAVTOOL_PARAM navtool_param = {0};
    NAV_USHORT                  indx             = 0;
    NAV_USHORT                  lp_cnt           = 0;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_311_SrchForDiffFilterCriteria", 
        "ENTRY, Tc-id=[%u]", testcase_id));

    do
    {
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        param_values = (TEST_NAVMRDVR_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMRDVR_311_SrchForDiffFilterCriteria",
                "!!!!! NAV_PORT_malloc() for param_values Failed"));
            break;
        }

		memset(param_values, 0x00, sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status         = NAV_TRUE;
        param_values->filter_criteria.set_status     = NAV_FALSE;
        param_values->search_criteria.set_status     = NAV_TRUE;
        param_values->sort_criteria.set_status       = NAV_TRUE;
        param_values->navigator_type.set_status      = NAV_TRUE;
        param_values->set_language.set_status        = NAV_TRUE;

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        /* Function to assign different filter criteria values */
        parambag_status = Test_NAVMRDVR_SrchGetFilterCriteriaParams(param_values, 
                                                                 testcase_id,
                                                                 &navtool_param);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        param_values->filter_criteria.set_status = NAV_TRUE;

        /* Set parameters to parambag for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = 1;
        srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;

        /* Function to start Navigator search */
        navigator_status = Test_NAVMRDVR_SrchReqContent(param_bag, &session_handle, &srch_data);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        if(srch_data.usr_ctx.ntfy_type != NAV_SEARCH_OK)
        {
            ret_status = OK;
            break;
        }

        resp_handle = f_test_navmrdvr_srch_response.mrdvr_resp_handle;

		if((testcase_id == NAVMRDVR_TESTCASE_350) ||
		   (testcase_id == NAVMRDVR_TESTCASE_352))
        {
            ret_status = OK;
			break;
        }

        /* Function to get & validate result response count */
        if(OK != Test_NAVMRDVR_SrchGetResponseCount(resp_handle))
        {
            break;
        }

        for(lp_cnt = 0; lp_cnt < param_values->filter_criteria.no_of_values; lp_cnt++)
        {
            for(indx = 0; indx < f_test_navmrdvr_srch_response.number_returned; indx++)
            {
                /* Function to get & validate results */
                ret_status = Test_NAVMRDVR_SrchGetAndValidateResults(resp_handle, indx, navtool_param.prop_type[lp_cnt], navtool_param.prop_dataType[lp_cnt]);
                if(OK != ret_status)
                {
                    break;
                }
            }
            
            if(OK != ret_status)
            {
                break;
            }
        }

    }while(0);

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, session_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_354_SrchForDiffTypeOfDev
*
*  Description     : Testcase to initaite Navigator search for different type
*					 of devices
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*					 2)Set different type of devices
*                    3)Set parameters to parambag
*                    4)Create search session and start navigator search
*                    5)Finally destroy all handles 
*
*                  [PASS Criteria] : Test_NAVMRDVR_SrchReqContent() shall return
*									 status as NAV_STATUS_NOT_OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_354_SrchForDiffTypeOfDev(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    TEST_NAVMRDVR_SRCH_REQT     srch_data        = {{0}};
    TEST_NAVMRDVR_SRCH_PARAMBAG *param_values    = NULL;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_354_SrchForDiffTypeOfDev", 
        "ENTRY, TcId=[%u]", testcase_id));

    do
    {
    	/* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }
		
    	param_values = (TEST_NAVMRDVR_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMRDVR_354_SrchForDiffTypeOfDev",
                "!!!!! NAV_PORT_malloc() for param_values Failed"));
            break;
        }

		memset(param_values, 0x00, sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG));
		
	    if(testcase_id == NAVMRDVR_TESTCASE_354)
	    {
	        param_values->navigator_type.type_of_dev = DLNA_DMS;
	    }

	    if(testcase_id == NAVMRDVR_TESTCASE_355)
	    {
	        param_values->navigator_type.type_of_dev = (NAV_USHORT)TEST_NAVMRDVR_SRCH_INVALID_VALUE;
	    }

	    param_values->search_configuration.set_status = NAV_TRUE;
	    param_values->device_info.set_status          = NAV_TRUE;
	    param_values->filter_criteria.set_status      = NAV_TRUE;
	    param_values->search_criteria.set_status      = NAV_TRUE;
	    param_values->sort_criteria.set_status        = NAV_TRUE;
	    param_values->navigator_type.set_status       = NAV_FALSE;
	    param_values->set_language.set_status         = NAV_TRUE;

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        param_values->navigator_type.set_status = NAV_TRUE;
        
        /* Set parameters to parambag for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        /* Function to start Navigator search */
        navigator_status = Test_NAVMRDVR_SrchReqContent(param_bag, &session_handle, &srch_data);
        if(NAV_STATUS_NOT_OK != navigator_status)
        {
            break;
        }

        ret_status = OK;
        
    }while(0);

	if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, session_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_356_SrchForOtherReqLang
*
*  Description     : Testcase to initaite Navigator search by passing different 
*					 search languages
*
*                  [Steps]:
*                    [Steps]:
*                    1)Set default values for Navigator search
*					 2)Set different search languages
*                    3)Set parameters to parambag
*                    4)Create search session and start navigator search
*					 5)Get and validate result response count & its OBJ-ID value
*                    6)Finally destroy all handles                    
*
*                  [PASS Criteria] : Test_NAVMRDVR_SrchGetAndValidateResults()
*									 shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_356_SrchForOtherReqLang(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    STATUS                      status           = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMRDVR_SRCH_REQT     srch_data        = {{0}};
    TEST_NAVMRDVR_SRCH_PARAMBAG param_values     = {{0}};
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;
    NAV_USHORT                  count            = 0;

	memset(&param_values, 0x00, sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG));

    if(testcase_id == NAVMRDVR_TESTCASE_356)
    {
        strcpy((char *)param_values.set_language.language, (char *)"heb");
    }

    if(testcase_id == NAVMRDVR_TESTCASE_357)
    {
        strcpy((char *)param_values.set_language.language, (char *)"");
    }

    if(testcase_id == NAVMRDVR_TESTCASE_358)
    {
        strcpy((char *)param_values.set_language.language, (char *)"**");
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_356_SrchForOtherReqLang",
        "ENTRY, Testcase_id=[%u], ReqLang=[%s]",
        testcase_id, param_values.set_language.language));

    param_values.search_configuration.set_status = NAV_TRUE;
    param_values.device_info.set_status          = NAV_TRUE;
    param_values.filter_criteria.set_status      = NAV_TRUE;
    param_values.search_criteria.set_status      = NAV_TRUE;
    param_values.sort_criteria.set_status        = NAV_TRUE;
    param_values.navigator_type.set_status       = NAV_TRUE;
    param_values.set_language.set_status         = NAV_FALSE;

    do
    {
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(&param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        param_values.set_language.set_status = NAV_TRUE;

        /* Set parameters to parambag for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag, &param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = (NAV_USHORT)TEST_NAVMRDVR_SRCH_MAX_RSLTS;
        srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;

        /* Function to start Navigator search */
        navigator_status = Test_NAVMRDVR_SrchReqContent(param_bag, &session_handle, &srch_data);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        resp_handle = f_test_navmrdvr_srch_response.mrdvr_resp_handle;

        /* Function to get & validate result response count */
        if(OK != Test_NAVMRDVR_SrchGetResponseCount(resp_handle))
        {
            break;
        }

        for(count = 0; count < f_test_navmrdvr_srch_response.number_returned; count++)
        {
            /* Function to get OBJ-ID value & to validate result */
            ret_status = Test_NAVMRDVR_SrchGetAndValidateResults(resp_handle, count, PARAM_TYPE_OBJECT_ID, DATATYPE_SYSTEM_STRING);
            if(OK != ret_status)
            {
                break;
            }
        }
        
    }while(0);

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, session_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_359_SrchForDiffSortCriteria
*
*  Description     : Testcase to start Navigator search by set different type 
*					 of sort criteria
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*					 2)Set different sort criteria values
*                    3)Set parameters to parambag
*                    4)Create search session and start navigator search
*					 5)Get and validate result response count & its Obj-Id value
*                    6)Finally destroy all handles                 
*
*                  [PASS Criteria] : Test_NAVMRDVR_SrchGetAndValidateResults()
*									 shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_359_SrchForDiffSortCriteria(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    TEST_NAVMRDVR_SRCH_REQT     srch_data        = {{0}};
    TEST_NAVMRDVR_SRCH_PARAMBAG *param_values    = NULL;
    NAV_USHORT                  count            = 0;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_359_SrchForDiffSortCriteria",
        "ENTRY, Tc-id=[%u]", testcase_id));

    do
    {
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        param_values = NAV_PORT_malloc(sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_359_SrchForDiffSortCriteria", 
                "!!!!!!NAV_PORT_malloc() Failed for 'param_values'"));
            break;
        }

		memset(param_values, 0x00, sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_FALSE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        /* Function to assign different sort criteria values */
        parambag_status = Test_NAVMRDVR_SrchGetSortCriteriaParams(param_values, testcase_id, &srch_data);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }
        
        param_values->sort_criteria.set_status = NAV_TRUE;

        /* Set parameters to parambag for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        /* Function to start Navigator search */
        navigator_status = Test_NAVMRDVR_SrchReqContent(param_bag, &session_handle, &srch_data);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        if(srch_data.usr_ctx.ntfy_type != NAV_SEARCH_OK)
        {
            ret_status = OK;
            break;
        }

        resp_handle = f_test_navmrdvr_srch_response.mrdvr_resp_handle;

        /* Function to get & validate result response count */
        if(OK != Test_NAVMRDVR_SrchGetResponseCount(resp_handle))
        {
            break;
        }

        for(count = 0; count < f_test_navmrdvr_srch_response.number_returned; count++)
        {
            /* Function to get OBJ-ID value & to validate result */
            ret_status = Test_NAVMRDVR_SrchGetAndValidateResults(resp_handle, count, PARAM_TYPE_OBJECT_ID, DATATYPE_SYSTEM_STRING);
            if(OK != ret_status)
            {
                break;
            }
        }

    }while(0);

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, session_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_375_SrchForDiffSearchCriteria
*
*  Description     : Testcase to start Navigator search for different search 
*					 criteria params
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*					 2)Set different search criteria values
*                    3)Set parameters to parambag
*                    4)Create search session and start navigator search
*					 5)Get and validate result response count & its value
*                    6)Finally destroy all handles 
*
*                  [PASS Criteria] : Test_NAVMRDVR_SrchGetAndValidateResults()
*									 shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_375_SrchForDiffSearchCriteria(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    TEST_NAVMRDVR_SRCH_REQT     srch_data        = {{0}};
    TEST_NAVMRDVR_SRCH_PARAMBAG param_values     = {{0}};
    NAV_UBYTE                   lp_cnt           = 0;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_375_SrchForDiffSearchCriteria", 
        "ENTRY, Tc-id=[%u]", testcase_id));

	memset(&param_values, 0x00, sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG));

    param_values.search_configuration.set_status = NAV_TRUE;
    param_values.device_info.set_status          = NAV_TRUE;
    param_values.filter_criteria.set_status      = NAV_TRUE;
    param_values.search_criteria.set_status      = NAV_FALSE;
    param_values.sort_criteria.set_status        = NAV_TRUE;
    param_values.navigator_type.set_status       = NAV_TRUE;
    param_values.set_language.set_status         = NAV_TRUE;

    do
    {
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(&param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        /* Function to assign different search criteria values */
        parambag_status = Test_NAVMRDVR_SrchGetSerchCriteriaParams(&param_values, testcase_id, &srch_data);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        param_values.search_criteria.set_status = NAV_TRUE;

        /* Set parameters to parambag for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag, &param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        /* Function to start Navigator search */
        navigator_status = Test_NAVMRDVR_SrchReqContent(param_bag, &session_handle, &srch_data);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        resp_handle = f_test_navmrdvr_srch_response.mrdvr_resp_handle;

        if(srch_data.usr_ctx.ntfy_type != NAV_SEARCH_OK)
        {
            ret_status = OK;
            break;
        }

        /* Function to get & validate result response count */
        if(OK != Test_NAVMRDVR_SrchGetResponseCount(resp_handle))
        {
            break;
        }

        for(lp_cnt = 0; lp_cnt < f_test_navmrdvr_srch_response.number_returned; lp_cnt++)
        {
            /* Function to get OBJ-ID value & to validate result */
            ret_status = Test_NAVMRDVR_SrchGetAndValidateResults(resp_handle, lp_cnt, PARAM_TYPE_OBJECT_ID, DATATYPE_SYSTEM_STRING);
            if(OK != ret_status)
            {
                break;
            }
        }

    }while(0);

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, session_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_401_SrchForVariousReqt
*
*  Description     : Testcase to start Navigator search for various type
*					(Valid / invalid) of search requests
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*					 3)Pass various(Valid / invalid) search request
*                    4)Create search session and start navigator search
*					 5)check for the response count
*
*                  [PASS Criteria] : Response count should be equal to exp-count
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_401_SrchForVariousReqt(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_ULONG                   exp_cnt          = 0;
    TEST_NAVMRDVR_SRCH_PARAMBAG param_values     = {{0}};
    TEST_NAVMRDVR_SRCH_REQT     srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_401_SrchForVariousReqt", "ENTRY"));

	memset(&param_values, 0x00, sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG));

    param_values.search_configuration.set_status = NAV_TRUE;
    param_values.device_info.set_status          = NAV_TRUE;
    param_values.filter_criteria.set_status      = NAV_TRUE;
    param_values.search_criteria.set_status      = NAV_TRUE;
    param_values.sort_criteria.set_status        = NAV_TRUE;
    param_values.navigator_type.set_status       = NAV_TRUE;
    param_values.set_language.set_status         = NAV_TRUE;

    do
    {
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(&param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        /* Set parameters to parambag for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag, &param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        switch(testcase_id)
        {
            case NAVMRDVR_TESTCASE_401:
            {
                srch_data.search_request.starting_index  = 0;
                srch_data.search_request.requested_count = 0;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;
                exp_cnt = TEST_NAVMRDVR_SRCH_TOTAL_CNT;
            }
            break;

            case NAVMRDVR_TESTCASE_402:
            {
                srch_data.search_request.starting_index  = 1;
                srch_data.search_request.requested_count = 0;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;
                exp_cnt = TEST_NAVMRDVR_SRCH_TOTAL_CNT;
            }
            break;

            case NAVMRDVR_TESTCASE_403:
            {
                srch_data.search_request.starting_index  = 1;
                srch_data.search_request.requested_count = 1;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;
                exp_cnt = 1;
            }
            break;

            case NAVMRDVR_TESTCASE_404:
            {
                srch_data.search_request.starting_index  = 0;
                srch_data.search_request.requested_count = TEST_NAVMRDVR_SRCH_MAX_RSLTS + TEST_NAVMRDVR_SRCH_MAX_RSLTS;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;
                exp_cnt = TEST_NAVMRDVR_SRCH_TOTAL_CNT;
            }
            break;

            case NAVMRDVR_TESTCASE_405:
            {
                srch_data.search_request.starting_index  = TEST_NAVMRDVR_SRCH_MAX_RSLTS;
                srch_data.search_request.requested_count = TEST_NAVMRDVR_SRCH_MAX_RSLTS;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;
                exp_cnt = TEST_NAVMRDVR_SRCH_TOTAL_CNT - TEST_NAVMRDVR_SRCH_MAX_RSLTS;
            }
            break;
        }

        /* Function to start Navigator search */
        navigator_status = Test_NAVMRDVR_SrchReqContent(param_bag, &session_handle, &srch_data);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        resp_handle = f_test_navmrdvr_srch_response.mrdvr_resp_handle;

        if(exp_cnt != f_test_navmrdvr_srch_response.number_returned)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_401_SrchForVariousReqt",
                "!!!!!!number_returned in Callback is failed, Exp:%u, Act:%u",
                exp_cnt, f_test_navmrdvr_srch_response.number_returned));
            break;
        }

        ret_status = OK;
        
    }while(0);

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, session_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_406_SrchMultipleTimeBySameHndl
*
*  Description     : Testcase to start Nav search multiple times on same session
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create search session
*					 4)start navigator search multiple times for same handle
*                    5)Finally destroy all handles 
*                    
*                  [PASS Criteria] : Resp count should be equal to TEST_NAVMRDVR_SRCH_MAX_RSLTS
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_406_SrchMultipleTimeBySameHndl()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle[NAV_MAX_SEARCH_SESSIONS];
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_USHORT                  lp_cnt           = 0;
    TEST_NAVMRDVR_SRCH_PARAMBAG param_values     = {{0}};
    TEST_NAVMRDVR_SRCH_REQT     srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_406_SrchMultipleTimeBySameHndl", "ENTRY"));

	memset(&param_values, 0x00, sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG));

    param_values.search_configuration.set_status = NAV_TRUE;
    param_values.device_info.set_status          = NAV_TRUE;
    param_values.filter_criteria.set_status      = NAV_TRUE;
    param_values.search_criteria.set_status      = NAV_TRUE;
    param_values.sort_criteria.set_status        = NAV_TRUE;
    param_values.navigator_type.set_status       = NAV_TRUE;
    param_values.set_language.set_status         = NAV_TRUE;

    do
    {
    	for(lp_cnt = 0; lp_cnt < NAV_MAX_SEARCH_SESSIONS; lp_cnt++)
    	{
    		resp_handle[lp_cnt] = NAVT_INVALID_NUM;
    	}
		
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(&param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        /* Set parameters to parambag for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag, &param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_406_SrchMultipleTimeBySameHndl", 
            "NAVIGATOR_API_CreateSearchSession() Called"));

        /* API to create search session */
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                             param_bag, 
                                                             Test_NAVMRDVR_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_406_SrchMultipleTimeBySameHndl", 
                "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        srch_data.usr_ctx.api_type               = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.ntfy_type              = NAV_SEARCH_OK;
        srch_data.usr_ctx.srch_handle            = session_handle;
        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = TEST_NAVMRDVR_SRCH_MAX_RSLTS;
        srch_data.search_request.application_mem.allocated_memory = NULL;
        srch_data.search_request.application_mem.allocate_size    = 0;

        for(lp_cnt = 0; lp_cnt < NAV_MAX_SEARCH_SESSIONS; lp_cnt++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_406_SrchMultipleTimeBySameHndl",
                "NAVIGATOR_API_Search() Called for %u time for the same handl [%u]",
                lp_cnt, session_handle));

            /* API to start Naviator search */
            navigator_status = NAVIGATOR_API_Search(session_handle, param_bag,
                                                    &srch_data.search_request,
                                                    (NAV_USER_COOKIE)&srch_data.usr_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_406_SrchMultipleTimeBySameHndl", 
                    "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMRDVR_SRCH_TIMEOUT);
            OSTimeDly(50);

            resp_handle[lp_cnt] = f_test_navmrdvr_srch_response.mrdvr_resp_handle;

            if((NAV_STATUS_OK    != f_test_navmrdvr_srch_cb_status) || 
               (NAVT_INVALID_NUM == f_test_navmrdvr_srch_response.mrdvr_resp_handle) ||
               (TEST_NAVMRDVR_SRCH_MAX_RSLTS != f_test_navmrdvr_srch_response.number_returned))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_406_SrchMultipleTimeBySameHndl",
                    "!!!!! Callback status (or) RespHandle (or) number_returned is failed, cb_status:%u, RespHandle:%u, number_returned==>Exp:%u,Act:%u",
                    f_test_navmrdvr_srch_cb_status,
                    f_test_navmrdvr_srch_response.mrdvr_resp_handle,
                    (USHORT)TEST_NAVMRDVR_SRCH_MAX_RSLTS,
                    f_test_navmrdvr_srch_response.number_returned));
                ret_status = NOT_OK;
                break;
            }

            f_test_navmrdvr_srch_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navmrdvr_srch_response, 0, sizeof(NAV_SEARCH_RESPONSE));
            f_test_navmrdvr_srch_response.mrdvr_resp_handle = NAVT_INVALID_NUM;
            ret_status = OK;
        }
        
    }while(0);

    for(lp_cnt = 0; lp_cnt < NAV_MAX_SEARCH_SESSIONS; lp_cnt++)
    {
        /* Function to destroy Response handles */
        if(OK != Test_NAVMRDVR_SrchDestroyHandles(PARAMBAG_INVALID_HANDLE, NAV_INVALID_HANDLE, resp_handle[lp_cnt]))
        {
            ret_status = NOT_OK;
        }
    }

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, session_handle, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_407_SrchByDiffReqForSameHndl
*
*  Description     : To start Nav search multiple times on same session with
*					 various serach requests
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create search session
*					 4)start navigator search multiple times for same handle
*					   by set different search request on each time
*                    5)Finally destroy all handles
*
*                  [PASS Criteria] : Response count should be equal to exp-count
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_407_SrchByDiffReqForSameHndl()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle[NAV_MAX_SEARCH_SESSIONS];
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_USHORT                  lp_cnt           = 0;
    NAV_ULONG                   exp_cnt          = 0;
    TEST_NAVMRDVR_SRCH_PARAMBAG param_values     = {{0}};
    TEST_NAVMRDVR_SRCH_REQT     srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_407_SrchByDiffReqForSameHndl", "ENTRY"));

	memset(&param_values, 0x00, sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG));

    param_values.search_configuration.set_status = NAV_TRUE;
    param_values.device_info.set_status          = NAV_TRUE;
    param_values.filter_criteria.set_status      = NAV_TRUE;
    param_values.search_criteria.set_status      = NAV_TRUE;
    param_values.sort_criteria.set_status        = NAV_TRUE;
    param_values.navigator_type.set_status       = NAV_TRUE;
    param_values.set_language.set_status         = NAV_TRUE;

    do
    {
    	for(lp_cnt = 0; lp_cnt < NAV_MAX_SEARCH_SESSIONS; lp_cnt++)
    	{
    		resp_handle[lp_cnt] = NAVT_INVALID_NUM;
    	}
		
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(&param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        /* Set parameters to parambag for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag, &param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_407_SrchByDiffReqForSameHndl", 
            "NAVIGATOR_API_CreateSearchSession() Called"));

        /* API to create search session */
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                             param_bag, 
                                                             Test_NAVMRDVR_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_407_SrchByDiffReqForSameHndl", 
                "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        srch_data.usr_ctx.api_type               = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.ntfy_type              = NAV_SEARCH_OK;
        srch_data.usr_ctx.srch_handle            = session_handle;
        srch_data.search_request.application_mem.allocated_memory = NULL;
        srch_data.search_request.application_mem.allocate_size    = 0;

        for(lp_cnt = 0; lp_cnt < NAV_MAX_SEARCH_SESSIONS; lp_cnt++)
        {
            if(lp_cnt == 0)
            {
                srch_data.search_request.starting_index  = 0;
                srch_data.search_request.requested_count = TEST_NAVMRDVR_SRCH_MAX_RSLTS;
                exp_cnt = TEST_NAVMRDVR_SRCH_MAX_RSLTS;
            }

            if(lp_cnt == 1)
            {
                srch_data.search_request.starting_index  = 2;
                srch_data.search_request.requested_count = 2;
                exp_cnt = 2; 
            }

            if(lp_cnt == 2)
            {
                srch_data.search_request.starting_index  = 0;
                srch_data.search_request.requested_count = 0;
                exp_cnt = TEST_NAVMRDVR_SRCH_TOTAL_CNT;
            }
            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_407_SrchByDiffReqForSameHndl",
                "NAVIGATOR_API_Search() Called for %u time for the same handl",
                lp_cnt));

            /* API to start Naviator search */
            navigator_status = NAVIGATOR_API_Search(session_handle, param_bag,
                                                    &srch_data.search_request,
                                                    (NAV_USER_COOKIE)&srch_data.usr_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_407_SrchByDiffReqForSameHndl", 
                    "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMRDVR_SRCH_TIMEOUT);
            OSTimeDly(50);

            resp_handle[lp_cnt] = f_test_navmrdvr_srch_response.mrdvr_resp_handle;

            if((NAV_STATUS_OK    != f_test_navmrdvr_srch_cb_status) ||
               (NAVT_INVALID_NUM == f_test_navmrdvr_srch_response.mrdvr_resp_handle) ||
               (exp_cnt          != f_test_navmrdvr_srch_response.number_returned))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_407_SrchByDiffReqForSameHndl",
                    "!!!!! Callback status (or) RespHandle (or) number_returned is failed, cb_status:%u, RespHandle:%u, number_returned==>Exp:%u, Act:%u",
                    f_test_navmrdvr_srch_cb_status,
                    f_test_navmrdvr_srch_response.mrdvr_resp_handle,
                    exp_cnt, f_test_navmrdvr_srch_response.number_returned));
                ret_status = NOT_OK;
                break;
            }

            ret_status = OK;
            f_test_navmrdvr_srch_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navmrdvr_srch_response, 0, sizeof(NAV_SEARCH_RESPONSE));
            f_test_navmrdvr_srch_response.mrdvr_resp_handle = NAVT_INVALID_NUM;
        }
        
    }while(0);

    for(lp_cnt = 0; lp_cnt < NAV_MAX_SEARCH_SESSIONS; lp_cnt++)
    {
        /* Function to destroy Resp handles */
        if(OK != Test_NAVMRDVR_SrchDestroyHandles(PARAMBAG_INVALID_HANDLE, NAV_INVALID_HANDLE, resp_handle[lp_cnt]))
        {
            ret_status = NOT_OK;
        }
    }

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, session_handle, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_408_SrchByDiffFilterForSameHndl
*
*  Description     : To start search multiple times on same session with different
*					 filters
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create search session
*					 4)start navigator search multiple times for same handle
*					   by set different filter criteria on each time
*					 5)Get and validate result response value
*                    6)Finally destroy all handles                   
*
*                  [PASS Criteria] : Test_NAVMRDVR_SrchGetAndValidateResults()
*									 shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_408_SrchByDiffFilterForSameHndl(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle[4]   = {NAVT_INVALID_NUM, NAVT_INVALID_NUM, NAVT_INVALID_NUM, NAVT_INVALID_NUM};
    PARAMBAG_PARAMETER_BAG      param_bag[4]     = {PARAMBAG_INVALID_HANDLE};
    NAV_USHORT                  lp_cnt           = 0;
    NAV_USHORT                  count            = 0;
    NAV_USHORT                  indx             = 0;
    TEST_NAVMRDVR_SRCH_PARAMBAG *param_values    = NULL;
    TEST_NAVMRDVR_SRCH_REQT     srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_408_SrchByDiffFilterForSameHndl", "ENTRY"));

    do
    {
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        param_values = NAV_PORT_malloc(sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG) * 4);
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_408_SrchByDiffFilterForSameHndl", 
                "!!!!!!NAV_PORT_malloc() Failed for 'param_values'"));
            break;
        }

		memset(param_values, 0x00, sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG) * 4);

        /* Filter type for channel-id for the first search */
        param_values[0].filter_criteria.no_of_values   = 1;
        param_values[0].filter_criteria.filter_type[0] = NAV_FILTER_CHANNEL_ID;
        
        /* Filter type for program-id for the 2 time search by same hndl */
        param_values[1].filter_criteria.no_of_values   = 1;
        param_values[1].filter_criteria.filter_type[0] = NAV_FILTER_PROGRAM_ID;

        /* Filter type for both channel-id & program-id for the 3rd
         * time search by same hndl */
        param_values[2].filter_criteria.no_of_values   = 2;
        param_values[2].filter_criteria.filter_type[0] = NAV_FILTER_CHANNEL_ID;
        param_values[2].filter_criteria.filter_type[1] = NAV_FILTER_PROGRAM_ID;

        /* Invalid Filter type for the 4th search by same hndl */
        param_values[3].filter_criteria.no_of_values   = 1;
        param_values[3].filter_criteria.filter_type[0] = (NAV_PARAM_FILTER_TYPE)TEST_NAVMRDVR_SRCH_INVALID_VALUE;

        for(lp_cnt = 0; lp_cnt < 4; lp_cnt++)
        {
            param_values[lp_cnt].search_configuration.set_status = NAV_TRUE;
            param_values[lp_cnt].device_info.set_status          = NAV_TRUE;
            param_values[lp_cnt].filter_criteria.set_status      = NAV_FALSE;
            param_values[lp_cnt].search_criteria.set_status      = NAV_TRUE;
            param_values[lp_cnt].sort_criteria.set_status        = NAV_TRUE;
            param_values[lp_cnt].navigator_type.set_status       = NAV_TRUE;
            param_values[lp_cnt].set_language.set_status         = NAV_TRUE;

            /* Function to assign default values for Navigator search */
            parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(&param_values[lp_cnt]);
            if(PARAMBAG_STATUS_OK != parambag_status)
            {
                break;
            }

            param_values[lp_cnt].filter_criteria.set_status = NAV_TRUE;

            /* Set parameters to parambag for Navigator search */
            parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag[lp_cnt], &param_values[lp_cnt]);
            if(PARAMBAG_STATUS_OK != parambag_status)
            {
                break;
            }
        }

        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_408_SrchByDiffFilterForSameHndl", 
            "NAVIGATOR_API_CreateSearchSession() Called"));

        /* API to create search session */
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                             param_bag[0], 
                                                             Test_NAVMRDVR_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_408_SrchByDiffFilterForSameHndl", 
                "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        srch_data.usr_ctx.api_type               = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.srch_handle            = session_handle;
		srch_data.usr_ctx.ntfy_type              = NAV_SEARCH_OK;
        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = TEST_NAVMRDVR_SRCH_MAX_RSLTS;
        srch_data.search_request.application_mem.allocated_memory = NULL;
        srch_data.search_request.application_mem.allocate_size    = 0;

        for(lp_cnt = 0; lp_cnt < 4; lp_cnt++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_408_SrchByDiffFilterForSameHndl",
                "NAVIGATOR_API_Search() Called for %u time for the same handl",
                lp_cnt));

            /* API to start Naviator search */
            navigator_status = NAVIGATOR_API_Search(session_handle, param_bag[lp_cnt],
                                                    &srch_data.search_request,
                                                    (NAV_USER_COOKIE)&srch_data.usr_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_408_SrchByDiffFilterForSameHndl", 
                    "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMRDVR_SRCH_TIMEOUT);
            OSTimeDly(50);

            resp_handle[lp_cnt] = f_test_navmrdvr_srch_response.mrdvr_resp_handle;

            if(NAV_STATUS_OK != f_test_navmrdvr_srch_cb_status)
            {
                ret_status = NOT_OK;
                break;
            }

			if(lp_cnt == 3)
            {
                ret_status = OK;
				break;
            }

            for(indx = 0; indx < f_test_navmrdvr_srch_response.number_returned; indx++)
            {
                switch(lp_cnt)
                {
                    case 0:
                    {
                        /* Function to get Channel-ID value & to validate result */
                        ret_status = Test_NAVMRDVR_SrchGetAndValidateResults(resp_handle[lp_cnt], 
                                                indx, PARAM_TYPE_CHANNEL_ID,
                                                DATATYPE_SYSTEM_LOCATOR_SERVICE);
                    }
                    break;

                    case 1:
                    {
                        /* Function to get Progrm-ID value & to validate result */
                        ret_status = Test_NAVMRDVR_SrchGetAndValidateResults(resp_handle[lp_cnt], 
                                                indx, PARAM_TYPE_PROGRAM_ID,
                                                DATATYPE_SYSTEM_LOCATOR_PROGRAMME);
                    }
                    break;

                    case 2:
                    {
                        /* Function to get Ch-ID value & to validate result */
                        ret_status = Test_NAVMRDVR_SrchGetAndValidateResults(resp_handle[lp_cnt], 
                                                indx, PARAM_TYPE_CHANNEL_ID,
                                                DATATYPE_SYSTEM_LOCATOR_SERVICE);
                        if(OK == ret_status)
                        {
                            /* Function to get pro-ID value & to validate result */
                            ret_status = Test_NAVMRDVR_SrchGetAndValidateResults(resp_handle[lp_cnt], 
                                                indx, PARAM_TYPE_PROGRAM_ID,
                                                DATATYPE_SYSTEM_LOCATOR_PROGRAMME);
                        }
                    }
                    break;

                    case 3:
                    {
                        ret_status = OK;
                    }
                    break;
                }
                
                if(OK != ret_status)
                {
                    break;
                }
            }

            f_test_navmrdvr_srch_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navmrdvr_srch_response, 0, sizeof(NAV_SEARCH_RESPONSE));
            f_test_navmrdvr_srch_response.mrdvr_resp_handle = NAVT_INVALID_NUM;
        }
        
    }while(0);

    for(lp_cnt = 0; lp_cnt < 4; lp_cnt++)
    {
        /* Function to destroy handles */
        if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag[lp_cnt], NAV_INVALID_HANDLE, resp_handle[lp_cnt]))
        {
            ret_status = NOT_OK;
        }
    }

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(PARAMBAG_INVALID_HANDLE, session_handle, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_409_SrchByDiffSortCriteriaForSameHndl
*
*  Description     : To start search multiple times on same session with different
*					 Sort-Criteria
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create search session
*					 4)start navigator search multiple times for same handle
*					   by set different Sort-Criteria on each time
*                    5)Finally destroy all handles                     
*
*                  [PASS Criteria] : Response count should be equal to exp-count
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_409_SrchByDiffSortCriteriaForSameHndl()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle[4]   = {NAVT_INVALID_NUM, NAVT_INVALID_NUM, NAVT_INVALID_NUM, NAVT_INVALID_NUM};
    PARAMBAG_PARAMETER_BAG      param_bag[4]     = {PARAMBAG_INVALID_HANDLE};
    NAV_USHORT                  lp_cnt           = 0;
    NAV_USHORT                  count            = 0;
    NAV_USHORT                  exp_cnt          = 0;
    TEST_NAVMRDVR_SRCH_PARAMBAG *param_values    = NULL;
    TEST_NAVMRDVR_SRCH_REQT     srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_409_SrchByDiffSortCriteriaForSameHndl", "ENTRY"));

    do
    {
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        param_values = NAV_PORT_malloc(sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG) * 4);
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_409_SrchByDiffSortCriteriaForSameHndl", 
                "!!!!!!NAV_PORT_malloc() Failed for 'param_values'"));
            break;
        }

        memset(param_values, 0, sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG) * 4);

        param_values[0].sort_criteria.no_of_values  = 1;
        param_values[0].sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
        param_values[0].sort_criteria.sort_order[0] = NAV_SORT_ASCENDING;

        param_values[1].sort_criteria.no_of_values  = 1;
        param_values[1].sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
        param_values[1].sort_criteria.sort_order[0] = NAV_SORT_DESCENDING;

        param_values[2].sort_criteria.no_of_values  = 1;
        param_values[2].sort_criteria.sort_by[0]    = NAV_SORT_NONE;
		param_values[2].sort_criteria.sort_order[0] = NAV_SORT_ORDER_NONE;

        param_values[3].sort_criteria.no_of_values  = 1;
        param_values[3].sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
        param_values[3].sort_criteria.sort_order[0] = NAV_SORT_ORDER_NONE;

        for(lp_cnt = 0; lp_cnt < 4; lp_cnt++)
        {
            param_values[lp_cnt].search_configuration.set_status = NAV_TRUE;
            param_values[lp_cnt].device_info.set_status          = NAV_TRUE;
            param_values[lp_cnt].filter_criteria.set_status      = NAV_TRUE;
            param_values[lp_cnt].search_criteria.set_status      = NAV_TRUE;
            param_values[lp_cnt].sort_criteria.set_status        = NAV_FALSE;
            param_values[lp_cnt].navigator_type.set_status       = NAV_TRUE;
            param_values[lp_cnt].set_language.set_status         = NAV_TRUE;

            /* Function to assign default values for Navigator search */
            parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(&param_values[lp_cnt]);
            if(PARAMBAG_STATUS_OK != parambag_status)
            {
                break;
            }

            param_values[lp_cnt].sort_criteria.set_status = NAV_TRUE;

            /* Set parameters to parambag for Navigator search */
            parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag[lp_cnt], &param_values[lp_cnt]);
            if(PARAMBAG_STATUS_OK != parambag_status)
            {
                break;
            }
        }

        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_409_SrchByDiffSortCriteriaForSameHndl", 
            "NAVIGATOR_API_CreateSearchSession() Called"));

        /* API to create search session */
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                             param_bag[0], 
                                                             Test_NAVMRDVR_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_409_SrchByDiffSortCriteriaForSameHndl", 
                "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        srch_data.usr_ctx.api_type               = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.srch_handle            = session_handle;
        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = TEST_NAVMRDVR_SRCH_MAX_RSLTS;
        srch_data.search_request.application_mem.allocated_memory = NULL;
        srch_data.search_request.application_mem.allocate_size    = 0;

        for(lp_cnt = 0; lp_cnt < 4; lp_cnt++)
        {
            if(lp_cnt == 3)
            {
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;
                exp_cnt = 0;
            }
            else
            {
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;
                exp_cnt = (NAV_USHORT)TEST_NAVMRDVR_SRCH_MAX_RSLTS;
            }
            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_409_SrchByDiffSortCriteriaForSameHndl",
                "NAVIGATOR_API_Search() Called for %u time for the same handl",
                lp_cnt));

            /* API to start Naviator search */
            navigator_status = NAVIGATOR_API_Search(session_handle, param_bag[lp_cnt],
                                                    &srch_data.search_request,
                                                    (NAV_USER_COOKIE)&srch_data.usr_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_409_SrchByDiffSortCriteriaForSameHndl", 
                    "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMRDVR_SRCH_TIMEOUT);
            OSTimeDly(50);

            resp_handle[lp_cnt] = f_test_navmrdvr_srch_response.mrdvr_resp_handle;

            if((NAV_STATUS_OK    != f_test_navmrdvr_srch_cb_status) ||
               (exp_cnt          != f_test_navmrdvr_srch_response.number_returned))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_409_SrchByDiffSortCriteriaForSameHndl",
                    "!!!!! Callback status (or) number_returned is failed, cb_status:%u, number_returned==>Exp:%u,Act:%u",
                    f_test_navmrdvr_srch_cb_status,
                    exp_cnt, f_test_navmrdvr_srch_response.number_returned));
                ret_status = NOT_OK;
                break;
            }

            ret_status = OK;
            f_test_navmrdvr_srch_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navmrdvr_srch_response, 0, sizeof(NAV_SEARCH_RESPONSE));
            f_test_navmrdvr_srch_response.mrdvr_resp_handle = NAVT_INVALID_NUM;
        }
        
    }while(0);

    for(lp_cnt = 0; lp_cnt < 4; lp_cnt++)
    {
        /* Function to destroy handles */
        if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag[lp_cnt], NAV_INVALID_HANDLE, resp_handle[lp_cnt]))
        {
            ret_status = NOT_OK;
        }
    }

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(PARAMBAG_INVALID_HANDLE, session_handle, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_410_SrchInMultipleSessions
*
*  Description     : Testcase to start Navigator search in multiple sessions
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create TEST_NAVMRDVR_MAX_SESSIONS search sessions
*					 4)start navigator search for TEST_NAVMRDVR_MAX_SESSIONS
*					   times for the same set of values
*                    5)Finally destroy all session handles                   
*
*                  [PASS Criteria] : Response count should be equal to
*									 TEST_NAVMRDVR_SRCH_MAX_RSLTS
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_410_SrchInMultipleSessions()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_ULONG                   resp_handle[TEST_NAVMRDVR_MAX_SESSIONS];
    NAV_OPERATION_HANDLE        session_handle[TEST_NAVMRDVR_MAX_SESSIONS] = {NAV_INVALID_HANDLE};
    NAV_UBYTE                   lp_cnt           = 0;
    TEST_NAVMRDVR_SRCH_PARAMBAG param_values     = {{0}};
    TEST_NAVMRDVR_SRCH_REQT     srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_410_SrchInMultipleSessions", "Entry"));

	memset(&param_values, 0x00, sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG));

    param_values.search_configuration.set_status = NAV_TRUE;
    param_values.device_info.set_status          = NAV_TRUE;
    param_values.filter_criteria.set_status      = NAV_TRUE;
    param_values.search_criteria.set_status      = NAV_TRUE;
    param_values.sort_criteria.set_status        = NAV_TRUE;
    param_values.navigator_type.set_status       = NAV_TRUE;
    param_values.set_language.set_status         = NAV_TRUE;

    do
    {
    	for(lp_cnt = 0; lp_cnt < TEST_NAVMRDVR_MAX_SESSIONS; lp_cnt++)
    	{
    		resp_handle[lp_cnt] = NAVT_INVALID_NUM;
    	}
		
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(&param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }
    
        /* Set parameters to parambag for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag, &param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        for(lp_cnt = 0; lp_cnt < TEST_NAVMRDVR_MAX_SESSIONS; lp_cnt++)
        {
            /* Create Search session */
            navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle[lp_cnt], 
                                                                 param_bag, 
                                                                 Test_NAVMRDVR_SrchCallBack);
            if(navigator_status != NAV_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_410_SrchInMultipleSessions",
                    "!!!!! NAVIGATOR_API_BrowseCreateSession() failed in the %u session, navigator_status:[%u]",
                    lp_cnt, navigator_status));
                break;
            }
        }

        if(navigator_status != NAV_STATUS_OK)
        {
            break;
        }

        srch_data.usr_ctx.api_type               = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.ntfy_type              = NAV_SEARCH_OK;
        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = TEST_NAVMRDVR_SRCH_MAX_RSLTS;
        srch_data.search_request.application_mem.allocated_memory = NULL;
        srch_data.search_request.application_mem.allocate_size    = 0;

        for(lp_cnt = 0; lp_cnt < TEST_NAVMRDVR_MAX_SESSIONS; lp_cnt++)
        {
            srch_data.usr_ctx.srch_handle = session_handle[lp_cnt];
            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_410_SrchInMultipleSessions",
                "NAVIGATOR_API_Search() Called for %u session", lp_cnt));

            /* API to start Naviator search */
            navigator_status = NAVIGATOR_API_Search(session_handle[lp_cnt], param_bag,
                                                    &srch_data.search_request,
                                                    (NAV_USER_COOKIE)&srch_data.usr_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_410_SrchInMultipleSessions", 
                    "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMRDVR_SRCH_TIMEOUT);
            OSTimeDly(50);

            resp_handle[lp_cnt] = f_test_navmrdvr_srch_response.mrdvr_resp_handle;

            if((NAV_STATUS_OK    != f_test_navmrdvr_srch_cb_status) || 
               (NAVT_INVALID_NUM == f_test_navmrdvr_srch_response.mrdvr_resp_handle) ||
               (TEST_NAVMRDVR_SRCH_MAX_RSLTS != f_test_navmrdvr_srch_response.number_returned))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_410_SrchInMultipleSessions",
                    "!!!!! Callback status (or) RespHandle (or) number_returned is failed, cb_status:%u, RespHandle:%u, number_returned==>Exp:%u,Act:%u",
                    f_test_navmrdvr_srch_cb_status,
                    f_test_navmrdvr_srch_response.mrdvr_resp_handle,
                    (USHORT)TEST_NAVMRDVR_SRCH_MAX_RSLTS,
                    f_test_navmrdvr_srch_response.number_returned));
                ret_status = NOT_OK;
                break;
            }

            ret_status = OK;
            f_test_navmrdvr_srch_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navmrdvr_srch_response, 0, sizeof(NAV_SEARCH_RESPONSE));
            f_test_navmrdvr_srch_response.mrdvr_resp_handle = NAVT_INVALID_NUM;
        }
        
    }while(0);

    for(lp_cnt = 0; lp_cnt < TEST_NAVMRDVR_MAX_SESSIONS; lp_cnt++)
    {
        /* Function to destroy handles */
        if(OK != Test_NAVMRDVR_SrchDestroyHandles(PARAMBAG_INVALID_HANDLE, session_handle[lp_cnt], resp_handle[lp_cnt]))
        {
            ret_status = NOT_OK;
        }
    }

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, NAV_INVALID_HANDLE, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_411_SrchByDiffParambagInMltpleSessions
*
*  Description     : Testcase to start Navigator search in multiple sessions by
*					 pass different parambag on each session
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create TEST_NAVMRDVR_MAX_SESSIONS search sessions
*					 4)start navigator search for TEST_NAVMRDVR_MAX_SESSIONS
*					   times by set different parambag on each session
*                    5)Finally destroy all session handles                   
*
*                  [PASS Criteria] : Response count should be equal to
*									 TEST_NAVMRDVR_SRCH_MAX_RSLTS
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_411_SrchByDiffParambagInMltpleSessions()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag[TEST_NAVMRDVR_MAX_SESSIONS]      = {PARAMBAG_INVALID_HANDLE};
    NAV_ULONG                   resp_handle[TEST_NAVMRDVR_MAX_SESSIONS];
    NAV_OPERATION_HANDLE        session_handle[TEST_NAVMRDVR_MAX_SESSIONS] = {NAV_INVALID_HANDLE};
    NAV_UBYTE                   lp_cnt           = 0;
    TEST_NAVMRDVR_SRCH_PARAMBAG param_values     = {{0}};
    TEST_NAVMRDVR_SRCH_REQT     srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_411_SrchByDiffParambagInMltpleSessions", "Entry"));

	memset(&param_values, 0x00, sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG));

    param_values.search_configuration.set_status = NAV_TRUE;
    param_values.device_info.set_status          = NAV_TRUE;
    param_values.filter_criteria.set_status      = NAV_TRUE;
    param_values.search_criteria.set_status      = NAV_TRUE;
    param_values.sort_criteria.set_status        = NAV_TRUE;
    param_values.navigator_type.set_status       = NAV_TRUE;
    param_values.set_language.set_status         = NAV_TRUE;

    do
    {
    	for(lp_cnt = 0; lp_cnt < TEST_NAVMRDVR_MAX_SESSIONS; lp_cnt++)
    	{
    		resp_handle[lp_cnt] = NAVT_INVALID_NUM;
    	}
		
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(&param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        for(lp_cnt = 0; lp_cnt < TEST_NAVMRDVR_MAX_SESSIONS; lp_cnt++)
        {
            /* Set parameters to parambag for Navigator search */
            parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag[lp_cnt], &param_values);
            if(PARAMBAG_STATUS_OK != parambag_status)
            {
                break;
            }
        
            /* Create Search session */
            navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle[lp_cnt], 
                                                                 param_bag[lp_cnt], 
                                                                 Test_NAVMRDVR_SrchCallBack);
            if(navigator_status != NAV_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_411_SrchByDiffParambagInMltpleSessions",
                    "!!!!! NAVIGATOR_API_BrowseCreateSession() failed in the %u session, navigator_status:[%u]",
                    lp_cnt, navigator_status));
                break;
            }
        }

        if((navigator_status != NAV_STATUS_OK) || (parambag_status != PARAMBAG_STATUS_OK))
        {
            break;
        }

        srch_data.usr_ctx.api_type               = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.ntfy_type              = NAV_SEARCH_OK;
        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = TEST_NAVMRDVR_SRCH_MAX_RSLTS;
        srch_data.search_request.application_mem.allocated_memory = NULL;
        srch_data.search_request.application_mem.allocate_size    = 0;

        for(lp_cnt = 0; lp_cnt < TEST_NAVMRDVR_MAX_SESSIONS; lp_cnt++)
        {
            srch_data.usr_ctx.srch_handle = session_handle[lp_cnt];
            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_411_SrchByDiffParambagInMltpleSessions",
                "NAVIGATOR_API_Search() Called for %u session", lp_cnt));

            /* API to start Naviator search */
            navigator_status = NAVIGATOR_API_Search(session_handle[lp_cnt], param_bag[lp_cnt],
                                                    &srch_data.search_request,
                                                    (NAV_USER_COOKIE)&srch_data.usr_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_411_SrchByDiffParambagInMltpleSessions", 
                    "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMRDVR_SRCH_TIMEOUT);
            OSTimeDly(50);

            resp_handle[lp_cnt] = f_test_navmrdvr_srch_response.mrdvr_resp_handle;

            if((NAV_STATUS_OK    != f_test_navmrdvr_srch_cb_status) || 
               (NAVT_INVALID_NUM == f_test_navmrdvr_srch_response.mrdvr_resp_handle) ||
               (TEST_NAVMRDVR_SRCH_MAX_RSLTS != f_test_navmrdvr_srch_response.number_returned))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_411_SrchByDiffParambagInMltpleSessions",
                    "!!!!! Callback status (or) RespHandle (or) number_returned is failed, cb_status:%u, RespHandle:%u, number_returned==>Exp:%u,Act:%u",
                    f_test_navmrdvr_srch_cb_status,
                    f_test_navmrdvr_srch_response.mrdvr_resp_handle,
                    (USHORT)TEST_NAVMRDVR_SRCH_MAX_RSLTS,
                    f_test_navmrdvr_srch_response.number_returned));
                ret_status = NOT_OK;
                break;
            }

            ret_status = OK;
            f_test_navmrdvr_srch_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navmrdvr_srch_response, 0, sizeof(NAV_SEARCH_RESPONSE));
            f_test_navmrdvr_srch_response.mrdvr_resp_handle = NAVT_INVALID_NUM;
        }
        
    }while(0);

    for(lp_cnt = 0; lp_cnt < TEST_NAVMRDVR_MAX_SESSIONS; lp_cnt++)
    {
        /* Function to destroy handles */
        if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag[lp_cnt], 
                                                  session_handle[lp_cnt],
                                                  resp_handle[lp_cnt]))
        {
            ret_status = NOT_OK;
        }
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_412_SrchByDiffReqInEachSession
*
*  Description     : Testcase to start Navigator search in multiple sessions by
*					 pass different search-request on each session
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create TEST_NAVMRDVR_MAX_SESSIONS search sessions
*					 4)start navigator search for TEST_NAVMRDVR_MAX_SESSIONS
*					   times by set different search request on each session
*                    5)Finally destroy all session handles                   
*
*                  [PASS Criteria] : Response count should be equal to
*									 TEST_NAVMRDVR_SRCH_MAX_RSLTS
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_412_SrchByDiffReqInEachSession()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = {PARAMBAG_INVALID_HANDLE};
    NAV_ULONG                   resp_handle[TEST_NAVMRDVR_MAX_SESSIONS];
    NAV_OPERATION_HANDLE        session_handle[TEST_NAVMRDVR_MAX_SESSIONS] = {NAV_INVALID_HANDLE};
    NAV_UBYTE                   lp_cnt           = 0;
    TEST_NAVMRDVR_SRCH_PARAMBAG param_values     = {{0}};
    TEST_NAVMRDVR_SRCH_REQT     srch_data        = {{0}};
    NAV_USHORT                  exp_cnt          = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_412_SrchByDiffReqInEachSession", "Entry"));

	memset(&param_values, 0x00, sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG));

    param_values.search_configuration.set_status = NAV_TRUE;
    param_values.device_info.set_status          = NAV_TRUE;
    param_values.filter_criteria.set_status      = NAV_TRUE;
    param_values.search_criteria.set_status      = NAV_TRUE;
    param_values.sort_criteria.set_status        = NAV_TRUE;
    param_values.navigator_type.set_status       = NAV_TRUE;
    param_values.set_language.set_status         = NAV_TRUE;

    do
    {
    	for(lp_cnt = 0; lp_cnt < TEST_NAVMRDVR_MAX_SESSIONS; lp_cnt++)
    	{
    		resp_handle[lp_cnt] = NAVT_INVALID_NUM;
    	}
		
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(&param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        /* Set parameters to parambag for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag, &param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        for(lp_cnt = 0; lp_cnt < TEST_NAVMRDVR_MAX_SESSIONS; lp_cnt++)
        {
            /* Create Search session */
            navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle[lp_cnt], 
                                                                 param_bag, 
                                                                 Test_NAVMRDVR_SrchCallBack);
            if(navigator_status != NAV_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_412_SrchByDiffReqInEachSession",
                    "!!!!! NAVIGATOR_API_BrowseCreateSession() failed in the %u session, navigator_status:[%u]",
                    lp_cnt, navigator_status));
                break;
            }
        }

        if(navigator_status != NAV_STATUS_OK)
        {
            break;
        }

        for(lp_cnt = 0; lp_cnt < TEST_NAVMRDVR_MAX_SESSIONS; lp_cnt++)
        {
            srch_data.usr_ctx.api_type               = NAV_API_TYPE_SEARCH;
            srch_data.usr_ctx.srch_handle            = session_handle[lp_cnt];
            srch_data.search_request.application_mem.allocated_memory = NULL;
            srch_data.search_request.application_mem.allocate_size    = 0;
                
            if(lp_cnt == 2)
            {
                srch_data.usr_ctx.ntfy_type              = NAV_SEARCH_OK;
                srch_data.search_request.starting_index  = 0;
                srch_data.search_request.requested_count = TEST_NAVMRDVR_SRCH_MAX_RSLTS;
                exp_cnt = srch_data.search_request.requested_count;
            }

            if(lp_cnt == 1)
            {
                srch_data.usr_ctx.ntfy_type              = NAV_SEARCH_OK;
                srch_data.search_request.starting_index  = 2;
                srch_data.search_request.requested_count = 2;
                exp_cnt = srch_data.search_request.requested_count;
            }

            if(lp_cnt == 0)
            {
                srch_data.usr_ctx.ntfy_type              = NAV_SEARCH_OK;
                srch_data.search_request.starting_index  = 0;
                srch_data.search_request.requested_count = 0;
                exp_cnt = TEST_NAVMRDVR_SRCH_TOTAL_CNT;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_412_SrchByDiffReqInEachSession",
                "NAVIGATOR_API_Search() Called for %u session", lp_cnt));

            /* API to start Naviator search */
            navigator_status = NAVIGATOR_API_Search(session_handle[lp_cnt], param_bag,
                                                    &srch_data.search_request,
                                                    (NAV_USER_COOKIE)&srch_data.usr_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_412_SrchByDiffReqInEachSession", 
                    "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMRDVR_SRCH_TIMEOUT);
            OSTimeDly(50);

            resp_handle[lp_cnt] = f_test_navmrdvr_srch_response.mrdvr_resp_handle;

            if((NAV_STATUS_OK    != f_test_navmrdvr_srch_cb_status) || 
               (NAVT_INVALID_NUM == f_test_navmrdvr_srch_response.mrdvr_resp_handle) ||
               (exp_cnt != f_test_navmrdvr_srch_response.number_returned))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_412_SrchByDiffReqInEachSession",
                    "!!!!! Callback status (or) RespHandle (or) number_returned is failed, cb_status:%u, RespHandle:%u, number_returned==>Exp:%u,Act:%u",
                    f_test_navmrdvr_srch_cb_status,
                    f_test_navmrdvr_srch_response.mrdvr_resp_handle,
                    (USHORT)TEST_NAVMRDVR_SRCH_MAX_RSLTS,
                    f_test_navmrdvr_srch_response.number_returned));
                ret_status = NOT_OK;
                break;
            }

            ret_status = OK;
            f_test_navmrdvr_srch_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navmrdvr_srch_response, 0, sizeof(NAV_SEARCH_RESPONSE));
            f_test_navmrdvr_srch_response.mrdvr_resp_handle = NAVT_INVALID_NUM;
        }
        
    }while(0);

    for(lp_cnt = 0; lp_cnt < TEST_NAVMRDVR_MAX_SESSIONS; lp_cnt++)
    {
        /* Function to destroy handles */
        if(OK != Test_NAVMRDVR_SrchDestroyHandles(PARAMBAG_INVALID_HANDLE, 
                                                  session_handle[lp_cnt],
                                                  resp_handle[lp_cnt]))
        {
            ret_status = NOT_OK;
        }
    }

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, NAV_INVALID_HANDLE, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_413_SrchByDiffFiltersInEachSession
*
*  Description     : Testcase to start Navigator search in multiple sessions by
*					 pass different filters on each session
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create TEST_NAVMRDVR_MAX_SESSIONS search sessions
*					 4)Start navigator search for TEST_NAVMRDVR_MAX_SESSIONS
*					   times by set different filters on each session
*					 5)Get and validate each session results
*                    6)Finally destroy all session handles
*
*                  [PASS Criteria] : Test_NAVMRDVR_SrchGetAndValidateResults()
*									 shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_413_SrchByDiffFiltersInEachSession(ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle[TEST_NAVMRDVR_MAX_SESSIONS] = {NAV_INVALID_HANDLE};
    NAV_ULONG                   resp_handle[TEST_NAVMRDVR_MAX_SESSIONS];
    PARAMBAG_PARAMETER_BAG      param_bag[TEST_NAVMRDVR_MAX_SESSIONS]      = {PARAMBAG_INVALID_HANDLE};
    NAV_USHORT                  lp_cnt           = 0;
    NAV_USHORT                  indx             = 0;
    TEST_NAVMRDVR_SRCH_PARAMBAG param_values     = {{0}};
    TEST_NAVMRDVR_SRCH_REQT     srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_413_SrchByDiffFiltersInEachSession", "ENTRY"));

	memset(&param_values, 0x00, sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG));

    param_values.search_configuration.set_status = NAV_TRUE;
    param_values.device_info.set_status          = NAV_TRUE;
    param_values.filter_criteria.set_status      = NAV_FALSE;
    param_values.search_criteria.set_status      = NAV_TRUE;
    param_values.sort_criteria.set_status        = NAV_TRUE;
    param_values.navigator_type.set_status       = NAV_TRUE;
    param_values.set_language.set_status         = NAV_TRUE;

    do
    {
    	for(lp_cnt = 0; lp_cnt < TEST_NAVMRDVR_MAX_SESSIONS; lp_cnt++)
    	{
    		resp_handle[lp_cnt] = NAVT_INVALID_NUM;
    	}
		
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(&param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        for(lp_cnt = 0; lp_cnt < TEST_NAVMRDVR_MAX_SESSIONS; lp_cnt++)
        {
            if(lp_cnt == 0)
            {
                param_values.filter_criteria.no_of_values   = 1;
                param_values.filter_criteria.filter_type[0] = NAV_FILTER_CHANNEL_ID;
            }

            if(lp_cnt == 1)
            {
                param_values.filter_criteria.no_of_values = 2;
                param_values.filter_criteria.filter_type[0] = NAV_FILTER_CHANNEL_ID;
                param_values.filter_criteria.filter_type[1] = NAV_FILTER_PROGRAM_ID;
            }

            if(lp_cnt == 2)
            {
                param_values.filter_criteria.no_of_values = 1;
                param_values.filter_criteria.filter_type[0] = NAV_FILTER_ALL;
            }

            param_values.filter_criteria.set_status = NAV_TRUE;

            /* Set parameters to parambag for Navigator search */
            parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag[lp_cnt], &param_values);
            if(PARAMBAG_STATUS_OK != parambag_status)
            {
                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_413_SrchByDiffFiltersInEachSession", 
                "NAVIGATOR_API_CreateSearchSession() Called, lp_cnt:%u", lp_cnt));

            /* API to create search session */
            navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle[lp_cnt], 
                                                                 param_bag[lp_cnt], 
                                                                 Test_NAVMRDVR_SrchCallBack);
            if(NAV_STATUS_OK != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_413_SrchByDiffFiltersInEachSession", 
                    "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                    navigator_status));
                break;
            }
        }

        if((navigator_status != NAV_STATUS_OK) || (parambag_status != PARAMBAG_STATUS_OK))
        {
            break;
        }
        
        srch_data.usr_ctx.api_type               = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.ntfy_type              = NAV_SEARCH_OK;
        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = TEST_NAVMRDVR_SRCH_MAX_RSLTS;
        srch_data.search_request.application_mem.allocated_memory = NULL;
        srch_data.search_request.application_mem.allocate_size    = 0;

        for(lp_cnt = 0; lp_cnt < TEST_NAVMRDVR_MAX_SESSIONS; lp_cnt++)
        {
            srch_data.usr_ctx.srch_handle = session_handle[lp_cnt];
            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_413_SrchByDiffFiltersInEachSession",
                "NAVIGATOR_API_Search() Called for %u time for the same handl :%u",
                lp_cnt, session_handle[lp_cnt]));

            /* API to start Naviator search */
            navigator_status = NAVIGATOR_API_Search(session_handle[lp_cnt], param_bag[lp_cnt],
                                                    &srch_data.search_request,
                                                    (NAV_USER_COOKIE)&srch_data.usr_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_413_SrchByDiffFiltersInEachSession", 
                    "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMRDVR_SRCH_TIMEOUT);
            OSTimeDly(50);

            resp_handle[lp_cnt] = f_test_navmrdvr_srch_response.mrdvr_resp_handle;

            if(NAV_STATUS_OK != f_test_navmrdvr_srch_cb_status)
            {
                ret_status = NOT_OK;
                break;
            }

            for(indx = 0; indx < f_test_navmrdvr_srch_response.number_returned; indx++)
            {
                switch(lp_cnt)
                {
                    case 0:
                    {
                        /* Function to get & validate results */
                        ret_status = Test_NAVMRDVR_SrchGetAndValidateResults(resp_handle[lp_cnt], 
                                                indx, PARAM_TYPE_CHANNEL_ID,
                                                DATATYPE_SYSTEM_LOCATOR_SERVICE);
                    }
                    break;

                    case 1:
                    {
                        /* Function to get & validate results */
                        ret_status = Test_NAVMRDVR_SrchGetAndValidateResults(resp_handle[lp_cnt], 
                                                indx, PARAM_TYPE_CHANNEL_ID,
                                                DATATYPE_SYSTEM_LOCATOR_SERVICE);
                        if(OK == ret_status)
                        {
                            /* Function to get & validate results */
                            ret_status = Test_NAVMRDVR_SrchGetAndValidateResults(resp_handle[lp_cnt], 
                                                indx, PARAM_TYPE_PROGRAM_ID,
                                                DATATYPE_SYSTEM_LOCATOR_PROGRAMME);
                        }
                    }
                    break;

                    case 2:
                    {
                        /* Function to get & validate results */
                        ret_status = Test_NAVMRDVR_SrchGetAndValidateResults(resp_handle[lp_cnt], 
                                                indx, PARAM_TYPE_PROGRAM_ID,
                                                DATATYPE_SYSTEM_LOCATOR_PROGRAMME);
                    }
                    break;
                }
                
                if(OK != ret_status)
                {
                    break;
                }
            }

            f_test_navmrdvr_srch_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navmrdvr_srch_response, 0, sizeof(NAV_SEARCH_RESPONSE));
            f_test_navmrdvr_srch_response.mrdvr_resp_handle = NAVT_INVALID_NUM;
        }
        
    }while(0);

    for(lp_cnt = 0; lp_cnt < TEST_NAVMRDVR_MAX_SESSIONS; lp_cnt++)
    {
        /* Function to destroy handles */
        if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag[lp_cnt],
                                                  session_handle[lp_cnt],
                                                  resp_handle[lp_cnt]))
        {
            ret_status = NOT_OK;
        }
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_414_SrchByDiffSortCriteriaInEachSession
*
*  Description     : Testcase to start Navigator search in multiple sessions by
*					 pass different sort criteria on each session
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create TEST_NAVMRDVR_MAX_SESSIONS search sessions
*					 4)Start navigator search for TEST_NAVMRDVR_MAX_SESSIONS
*					   times by set different sort criteria on each session
*                    5)Finally destroy all session handles                 
*
*                  [PASS Criteria] : Response count should be equal to
*									 TEST_NAVMRDVR_SRCH_MAX_RSLTS
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_414_SrchByDiffSortCriteriaInEachSession()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle[2]= {NAV_INVALID_HANDLE};
    NAV_ULONG                   resp_handle[2];
    PARAMBAG_PARAMETER_BAG      param_bag[2]     = {PARAMBAG_INVALID_HANDLE};
    NAV_USHORT                  lp_cnt           = 0;
	NAV_USHORT                  exp_cnt          = 0;
    TEST_NAVMRDVR_SRCH_PARAMBAG param_values     = {{0}};
    TEST_NAVMRDVR_SRCH_REQT     srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_414_SrchByDiffSortCriteriaInEachSession", "ENTRY"));

	memset(&param_values, 0x00, sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG));

    param_values.search_configuration.set_status = NAV_TRUE;
    param_values.device_info.set_status          = NAV_TRUE;
    param_values.filter_criteria.set_status      = NAV_TRUE;
    param_values.search_criteria.set_status      = NAV_TRUE;
    param_values.sort_criteria.set_status        = NAV_FALSE;
    param_values.navigator_type.set_status       = NAV_TRUE;
    param_values.set_language.set_status         = NAV_TRUE;

    do
    {
    	for(lp_cnt = 0; lp_cnt < 2; lp_cnt++)
    	{
    		resp_handle[lp_cnt] = NAVT_INVALID_NUM;
    	}
		
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(&param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        for(lp_cnt = 0; lp_cnt < 2; lp_cnt++)
        {
            if(lp_cnt == 0)
            {
                param_values.sort_criteria.no_of_values  = 1;
                param_values.sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
                param_values.sort_criteria.sort_order[0] = NAV_SORT_ASCENDING;
            }

            if(lp_cnt == 1)
            {
                param_values.sort_criteria.no_of_values  = 1;
                param_values.sort_criteria.sort_by[0]    = NAV_SORT_SCHEDULED_START_TIME;
                param_values.sort_criteria.sort_order[0] = NAV_SORT_DESCENDING;
            }

            param_values.sort_criteria.set_status = NAV_TRUE;

            /* Set parameters to parambag for Navigator search */
            parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag[lp_cnt], &param_values);
            if(PARAMBAG_STATUS_OK != parambag_status)
            {
                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_414_SrchByDiffSortCriteriaInEachSession", 
                "NAVIGATOR_API_CreateSearchSession() Called"));

            /* API to create search session */
            navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle[lp_cnt], 
                                                                 param_bag[lp_cnt], 
                                                                 Test_NAVMRDVR_SrchCallBack);
            if(NAV_STATUS_OK != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_414_SrchByDiffSortCriteriaInEachSession", 
                    "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                    navigator_status));
                break;
            }
        }

        if((PARAMBAG_STATUS_OK != parambag_status) || (NAV_STATUS_OK != navigator_status))
        {
            break;
        }

        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = TEST_NAVMRDVR_SRCH_MAX_RSLTS;
        srch_data.search_request.application_mem.allocated_memory = NULL;
        srch_data.search_request.application_mem.allocate_size    = 0;

        for(lp_cnt = 0; lp_cnt < 2; lp_cnt++)
        {
            srch_data.usr_ctx.srch_handle = session_handle[lp_cnt];

			srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
    		srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;
			exp_cnt = (USHORT)TEST_NAVMRDVR_SRCH_MAX_RSLTS;
			
            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_414_SrchByDiffSortCriteriaInEachSession",
                "NAVIGATOR_API_Search() Called for %u session",
                lp_cnt));

            /* API to start Naviator search */
            navigator_status = NAVIGATOR_API_Search(session_handle[lp_cnt],
                                                    param_bag[lp_cnt],
                                                    &srch_data.search_request,
                                                    (NAV_USER_COOKIE)&srch_data.usr_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_414_SrchByDiffSortCriteriaInEachSession", 
                    "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMRDVR_SRCH_TIMEOUT);
            OSTimeDly(50);

            resp_handle[lp_cnt] = f_test_navmrdvr_srch_response.mrdvr_resp_handle;

            if((NAV_STATUS_OK    != f_test_navmrdvr_srch_cb_status) || 
               (exp_cnt          != f_test_navmrdvr_srch_response.number_returned))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_414_SrchByDiffSortCriteriaInEachSession",
                    "!!!!! Callback status (or) RespHandle (or) number_returned is failed, cb_status:%u, number_returned==>Exp:%u,Act:%u",
                    f_test_navmrdvr_srch_cb_status,
                    exp_cnt,
                    f_test_navmrdvr_srch_response.number_returned));
                ret_status = NOT_OK;
                break;
            }

            ret_status = OK;
            f_test_navmrdvr_srch_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navmrdvr_srch_response, 0, sizeof(NAV_SEARCH_RESPONSE));
            f_test_navmrdvr_srch_response.mrdvr_resp_handle = NAVT_INVALID_NUM;
        }
        
    }while(0);

    for(lp_cnt = 0; lp_cnt < 2; lp_cnt++)
    {
        /* Function to destroy handles */
        if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag[lp_cnt], session_handle[lp_cnt], resp_handle[lp_cnt]))
        {
            ret_status = NOT_OK;
        }
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_415_SrchMoreThanMaxSessions
*
*  Description     : Testcase to start Navigator search more than max sessions
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create more than TEST_NAVMRDVR_MAX_SESSIONS search sessions
*                    4)Finally destroy all session handles                     
*
*                  [PASS Criteria] : NAVIGATOR_API_CreateSearchSession shall 
*						return NAV_STATUS_NOT_OK after TEST_NAVMRDVR_MAX_SESSIONS
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_415_SrchMoreThanMaxSessions()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        session_handle[TEST_NAVMRDVR_MAX_SESSIONS] = {NAV_INVALID_HANDLE};
    NAV_UBYTE                   indx             = 0;
    NAV_UBYTE                   del_count        = 0;
    TEST_NAVMRDVR_SRCH_PARAMBAG param_values     = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_415_SrchMoreThanMaxSessions", "Entry"));

	memset(&param_values, 0x00, sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG));

    param_values.search_configuration.set_status = NAV_TRUE;
    param_values.device_info.set_status          = NAV_TRUE;
    param_values.filter_criteria.set_status      = NAV_TRUE;
    param_values.search_criteria.set_status      = NAV_TRUE;
    param_values.sort_criteria.set_status        = NAV_TRUE;
    param_values.navigator_type.set_status       = NAV_TRUE;
    param_values.set_language.set_status         = NAV_TRUE;

    do
    {
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(&param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        /* Set parameters to parambag for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag, &param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        for(indx = 0; indx <= TEST_NAVMRDVR_MAX_SESSIONS; indx++)
        {
            /* Create Search session */
            navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle[indx], 
                                                                 param_bag, 
                                                                 Test_NAVMRDVR_SrchCallBack);
            if(navigator_status == NAV_STATUS_OK)
            {
                del_count++;
            }
            else
            if((navigator_status == NAV_STATUS_NOT_OK) && 
               (indx             == TEST_NAVMRDVR_MAX_SESSIONS))
            {
                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_415_SrchMoreThanMaxSessions",
                    "!!!!! NAVIGATOR_API_BrowseCreateSession() failed in the %u session, navigator_status:[%u]",
                    indx, navigator_status));
                break;
            }
        }

        for(indx = 0; indx < del_count; indx++)
        {
            /* Function to destroy handles */
            if(OK != Test_NAVMRDVR_SrchDestroyHandles(PARAMBAG_INVALID_HANDLE, session_handle[indx], NAVT_INVALID_NUM))
            {
                ret_status = NOT_OK;
            }
        }
        
    }while(0);

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, NAV_INVALID_HANDLE, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_416_SrchByIncompleteParams
*
*  Description     : To start navigator search for incomplete parambag values
*
*                  [Steps]:
*                    1)Set incomplete values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create search session & start navigator search  
*                    4)Finally destroy all handles
*                    
*                  [PASS Criteria] : NAVIGATOR_API_Search() shall return expected
*									status
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_416_SrchByIncompleteParams(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_API_STATUS              exp_nav_status   = NAV_STATUS_ASYNC;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMRDVR_SRCH_PARAMBAG param_values     = {{0}};
    TEST_NAVMRDVR_SRCH_REQT     srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_416_SrchByIncompleteParams", "ENTRY"));

	memset(&param_values, 0x00, sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG));

    param_values.search_configuration.set_status = NAV_TRUE;
    param_values.device_info.set_status          = NAV_TRUE;
    param_values.filter_criteria.set_status      = NAV_TRUE;
    param_values.search_criteria.set_status      = NAV_TRUE;
    param_values.sort_criteria.set_status        = NAV_TRUE;
    param_values.navigator_type.set_status       = NAV_TRUE;
    param_values.set_language.set_status         = NAV_TRUE;

    do
    {
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        switch(testcase_id)
        {
            case NAVMRDVR_TESTCASE_416:
            {
                param_values.search_configuration.set_status = NAV_FALSE;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;
            }
            break;

            case NAVMRDVR_TESTCASE_417:
            {
                param_values.device_info.set_status  = NAV_FALSE;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;
            }
            break;

            case NAVMRDVR_TESTCASE_418:
            {
                param_values.filter_criteria.set_status = NAV_FALSE;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;
            }
            break;

            case NAVMRDVR_TESTCASE_419:
            {
                param_values.search_criteria.set_status = NAV_FALSE;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;
            }
            break;

            case NAVMRDVR_TESTCASE_420:
            {
                param_values.sort_criteria.set_status = NAV_FALSE;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;
            }
            break;

            case NAVMRDVR_TESTCASE_421:
            {
                param_values.navigator_type.set_status = NAV_FALSE;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;
                exp_nav_status   = NAV_STATUS_NOT_OK;
            }
            break;

            case NAVMRDVR_TESTCASE_422:
            {
                param_values.set_language.set_status = NAV_FALSE;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;
            }
            break;
        }

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(&param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        /* Set parameters to parambag for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag, &param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_416_SrchByIncompleteParams",
            "NAVIGATOR_API_CreateSearchSession() Called"));

        /* API to create search session */
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                             param_bag, 
                                                             Test_NAVMRDVR_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_SrchReqContent", 
                "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = 1;
        srch_data.search_request.application_mem.allocated_memory = NULL;
        srch_data.search_request.application_mem.allocate_size    = 0;
        srch_data.usr_ctx.srch_handle = session_handle;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_416_SrchByIncompleteParams",
            "NAVIGATOR_API_Search() Called"));

        /* API to start Naviator search */
        navigator_status = NAVIGATOR_API_Search(session_handle, param_bag, 
                                                &srch_data.search_request, 
                                                (NAV_USER_COOKIE)&srch_data.usr_ctx);
        if(NAV_STATUS_ASYNC == navigator_status)
        {
            CoreDroidSemPend(TEST_NAVMRDVR_SRCH_TIMEOUT);
            OSTimeDly(50);
            resp_handle = f_test_navmrdvr_srch_response.mrdvr_resp_handle;

            if(NAV_STATUS_OK != f_test_navmrdvr_srch_cb_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_416_SrchByIncompleteParams",
                    "!!!!! CallBack status is Failed"));
                break;
            }
        }

        if(exp_nav_status != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_416_SrchByIncompleteParams",
                "!!!!! NAVIGATOR_API_Search() navigator_status Failed, Exp:%u, Act:%u", 
                exp_nav_status, navigator_status));
            break;
        }

        ret_status = OK;
        
    }while(0);

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, session_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_423_SrchDestroySessionBeforeResponse
*
*  Description     : To stop Navigator search before its response
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create search session & start navigator search
*					 4)Immediately destroy search session before response
*                    5)Finally destroy all other handles
*
*                  [PASS Criteria] : Search ntfy_type should be NAV_SEARCH_NOT_OK
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_423_SrchDestroySessionBeforeResponse()
{
    STATUS                      ret_status       = NOT_OK;
    STATUS                      status           = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMRDVR_SRCH_PARAMBAG param_values     = {{0}};
    TEST_NAVMRDVR_SRCH_REQT     srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_423_SrchDestroySessionBeforeResponse", "ENTRY"));

	memset(&param_values, 0x00, sizeof(TEST_NAVMRDVR_SRCH_PARAMBAG));

    param_values.search_configuration.set_status = NAV_TRUE;
    param_values.device_info.set_status          = NAV_TRUE;
    param_values.filter_criteria.set_status      = NAV_TRUE;
    param_values.search_criteria.set_status      = NAV_TRUE;
    param_values.sort_criteria.set_status        = NAV_TRUE;
    param_values.navigator_type.set_status       = NAV_TRUE;
    param_values.set_language.set_status         = NAV_TRUE;

    do
    {
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(&param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        /* Set parameters to parambag for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag, 
                                                        &param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_423_SrchDestroySessionBeforeResponse", 
            "NAVIGATOR_API_CreateSearchSession() Called"));

        /* API to create search session */
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                    param_bag, 
                                                    Test_NAVMRDVR_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_423_SrchDestroySessionBeforeResponse", 
                "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = 1;
        srch_data.search_request.application_mem.allocated_memory = NULL;
        srch_data.search_request.application_mem.allocate_size    = 0;
        
        srch_data.usr_ctx.api_type    = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.ntfy_type   = NAV_SEARCH_NOT_OK;
        srch_data.usr_ctx.srch_handle = session_handle;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_423_SrchDestroySessionBeforeResponse",
            "NAVIGATOR_API_Search() Called"));

        /* API to start Naviator search */
        navigator_status = NAVIGATOR_API_Search(session_handle, param_bag, 
                                                &srch_data.search_request,
                                                (NAV_USER_COOKIE)&srch_data.usr_ctx);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_423_SrchDestroySessionBeforeResponse", 
                "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        /* Function to destroy Session handle */
        status = Test_NAVMRDVR_SrchDestroyHandles(PARAMBAG_INVALID_HANDLE, 
                                                  session_handle,
                                                  NAVT_INVALID_NUM);

        CoreDroidSemPend(TEST_NAVMRDVR_SRCH_TIMEOUT);
        OSTimeDly(50);

        if(OK != status)
        {
            break;
        }

        session_handle = NAV_INVALID_HANDLE;

        if(NAV_STATUS_OK == f_test_navmrdvr_srch_cb_status)
        {
            ret_status = OK;
        }
        
    }while(0);

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, session_handle, f_test_navmrdvr_srch_response.mrdvr_resp_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_424_SrchAfterDestroySessionHandle
*
*  Description     : Start navigator search after destroy its session handle
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create search session
*					 4)Destroy search session before start search
*					 5)Start navigator search
*                    6)Finally destroy all other handles                   
*
*                  [PASS Criteria] : NAVIGATOR_API_Search() shall return 
*									 NAV_STATUS_NOT_OK
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_424_SrchAfterDestroySessionHandle()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMRDVR_SRCH_PARAMBAG param_values     = {{0}};
    TEST_NAVMRDVR_SRCH_REQT     srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_424_SrchAfterDestroySessionHandle", "ENTRY"));

    param_values.search_configuration.set_status = NAV_TRUE;
    param_values.device_info.set_status          = NAV_TRUE;
    param_values.filter_criteria.set_status      = NAV_TRUE;
    param_values.search_criteria.set_status      = NAV_TRUE;
    param_values.sort_criteria.set_status        = NAV_TRUE;
    param_values.navigator_type.set_status       = NAV_TRUE;
    param_values.set_language.set_status         = NAV_TRUE;

    do
    {
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(&param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        /* Set parameters to parambag for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag, &param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_424_SrchAfterDestroySessionHandle", 
            "NAVIGATOR_API_CreateSearchSession() Called"));

        /* API to create search session */
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                             param_bag, 
                                                             Test_NAVMRDVR_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_424_SrchAfterDestroySessionHandle", 
                "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = 1;
        srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;
        srch_data.search_request.application_mem.allocated_memory = NULL;
        srch_data.search_request.application_mem.allocate_size    = 0;
        srch_data.usr_ctx.srch_handle = session_handle;

        /* Function to destroy Session handle */
        if(OK != Test_NAVMRDVR_SrchDestroyHandles(PARAMBAG_INVALID_HANDLE, 
                                                  session_handle,
                                                  NAVT_INVALID_NUM))
        {
            break;
        }

        session_handle = NAV_INVALID_HANDLE;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_424_SrchAfterDestroySessionHandle",
            "NAVIGATOR_API_Search() Called"));

        /* API to start Naviator search */
        navigator_status = NAVIGATOR_API_Search(session_handle, param_bag, 
                                                &srch_data.search_request, 
                                                (NAV_USER_COOKIE)&srch_data.usr_ctx);

        if(NAV_STATUS_ASYNC == navigator_status)
        {
            CoreDroidSemPend(TEST_NAVMRDVR_SRCH_TIMEOUT);
            OSTimeDly(50);
            break;
        }

        if(NAV_STATUS_NOT_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_424_SrchAfterDestroySessionHandle", 
                "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=> exp:%u, Act:%u",
                (USHORT)NAV_STATUS_NOT_OK, navigator_status));
            break;
        }

        ret_status = OK;
        
    }while(0);

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, session_handle, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_425_SrchMoreThanMaxLimit
*
*  Description     : Search more than NAVT_MAX_CLIENTS times
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create search session
*					 4)Start navigator search more than NAVT_MAX_CLIENTS times					 
*                    5)Finally destroy all handles 
*
*                  [PASS Criteria] : 
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_425_SrchMoreThanMaxLimit()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
	NAV_USHORT                  exp_count		 = 0;
    NAV_USHORT                  lp_cnt           = 0;
    NAV_USHORT                  del_cnt          = 0;
    TEST_NAVMRDVR_SRCH_PARAMBAG param_values     = {{0}};
    TEST_NAVMRDVR_SRCH_REQT     srch_data        = {{0}};
    NAV_ULONG                   resp_handle[11]  = {NAVT_INVALID_NUM,
                                                    NAVT_INVALID_NUM,
                                                    NAVT_INVALID_NUM,
                                                    NAVT_INVALID_NUM,
                                                    NAVT_INVALID_NUM,
                                                    NAVT_INVALID_NUM,
                                                    NAVT_INVALID_NUM,
                                                    NAVT_INVALID_NUM,
                                                    NAVT_INVALID_NUM,
                                                    NAVT_INVALID_NUM,
                                                    NAVT_INVALID_NUM};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_425_SrchMoreThanMaxLimit", "ENTRY"));

    param_values.search_configuration.set_status = NAV_TRUE;
    param_values.device_info.set_status          = NAV_TRUE;
    param_values.filter_criteria.set_status      = NAV_TRUE;
    param_values.search_criteria.set_status      = NAV_TRUE;
    param_values.sort_criteria.set_status        = NAV_TRUE;
    param_values.navigator_type.set_status       = NAV_TRUE;
    param_values.set_language.set_status         = NAV_TRUE;

    f_test_navmrdvr_srch_cb_status = NAV_STATUS_NOT_OK;

    do
    {
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(&param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        /* Set parameters to parambag for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag, &param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_425_SrchMoreThanMaxLimit", "NAVIGATOR_API_CreateSearchSession() Called"));

        /* API to create search session */
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                             param_bag, 
                                                             Test_NAVMRDVR_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_425_SrchMoreThanMaxLimit", 
                "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        srch_data.usr_ctx.api_type               = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.ntfy_type              = NAV_SEARCH_OK;
        srch_data.usr_ctx.srch_handle            = session_handle;
        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = 1;
        srch_data.search_request.application_mem.allocated_memory = NULL;
        srch_data.search_request.application_mem.allocate_size    = 0;
		exp_count = srch_data.search_request.requested_count;

        for(lp_cnt = 0; lp_cnt <= NAVT_MAX_CLIENTS; lp_cnt++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_425_SrchMoreThanMaxLimit",
                "NAVIGATOR_API_Search() Called for %u time for the same handl",
                lp_cnt));

			if(lp_cnt == NAVT_MAX_CLIENTS)
			{
				srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;
				exp_count = 0;
			}

            /* API to start Naviator search */
            navigator_status = NAVIGATOR_API_Search(session_handle,
                                                    param_bag,
                                                    &srch_data.search_request,
                                                    (NAV_USER_COOKIE)&srch_data.usr_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_425_SrchMoreThanMaxLimit", 
                    "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMRDVR_SRCH_TIMEOUT);
            OSTimeDly(50);

            resp_handle[lp_cnt] = f_test_navmrdvr_srch_response.mrdvr_resp_handle;
            del_cnt++;

            if((NAV_STATUS_OK  != f_test_navmrdvr_srch_cb_status) || 
               (exp_count      != f_test_navmrdvr_srch_response.number_returned))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
	                "NAVMRDVR_425_SrchMoreThanMaxLimit",
	                "!!!!! Callback status (or) RespHandle (or) number_returned is failed, cb_status:%u, number_returned==>Exp:%u,Act:%u",
	                f_test_navmrdvr_srch_cb_status,
	                exp_count,
	                f_test_navmrdvr_srch_response.number_returned));
                ret_status = NOT_OK;
                break;
            }

            ret_status = OK;
            f_test_navmrdvr_srch_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navmrdvr_srch_response, 0, sizeof(NAV_SEARCH_RESPONSE));
            f_test_navmrdvr_srch_response.mrdvr_resp_handle = NAVT_INVALID_NUM;
        }
        
    }while(0);

    for(lp_cnt = 0; lp_cnt < del_cnt; lp_cnt++)
    {
        /* Function to destroy Resp handles */
        if(OK != Test_NAVMRDVR_SrchDestroyHandles(PARAMBAG_INVALID_HANDLE, NAV_INVALID_HANDLE, resp_handle[lp_cnt]))
        {
            ret_status = NOT_OK;
        }
    }

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, session_handle, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_426_SrchByInvalidDevInfo
*
*  Description     : To search for invalid device information values
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*					 2)Set invalid device information
*                    3)Set parameters to parambag
*                    4)Create search session and start navigator search
*                    5)Finally destroy all handles
*
*                  [PASS Criteria] : Search ntfy_type should be NAV_SEARCH_NOT_OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_426_SrchByInvalidDevInfo(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMRDVR_SRCH_PARAMBAG param_values     = {{0}};
    TEST_NAVMRDVR_SRCH_REQT     srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_426_SrchByInvalidDevInfo", "ENTRY"));

    param_values.search_configuration.set_status = NAV_TRUE;
    param_values.device_info.set_status          = NAV_FALSE;
    param_values.filter_criteria.set_status      = NAV_TRUE;
    param_values.search_criteria.set_status      = NAV_TRUE;
    param_values.sort_criteria.set_status        = NAV_TRUE;
    param_values.navigator_type.set_status       = NAV_TRUE;
    param_values.set_language.set_status         = NAV_TRUE;

    do
    {
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(&param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        memcpy(&param_values.device_info.partial_device_info, &f_test_navmrdvr_device_info, sizeof(NAV_PARTIAL_DEVICE_INFO));

        if(NAVMRDVR_TESTCASE_426 == testcase_id)
        {
            param_values.device_info.partial_device_info.cds_service_handle = 0;
        }

        if(NAVMRDVR_TESTCASE_427 == testcase_id)
        {
            param_values.device_info.partial_device_info.upnp_wrap_client_handle = 0;
        }
        
        param_values.device_info.set_status = NAV_TRUE;

        /* Set parameters to parambag for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag, &param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = 1;
        srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;

        /* Function to start Navigator search */
        navigator_status = Test_NAVMRDVR_SrchReqContent(param_bag, &session_handle, &srch_data);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        ret_status = OK;
        
    }while(0);

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, session_handle, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_428_SrchByInvalidParams
*
*  Description     : To start search for invalid parameters
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    3)Set parameters to parambag
*                    4)Create search session and start navigator search for 
*					   invalid values
*                    5)Finally destroy all handles                    
*
*                  [PASS Criteria] : NAVIGATOR_API_Search() shall return exp-status
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_428_SrchByInvalidParams(NAV_ULONG testcase_id)
{
    STATUS                      ret_status          = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status     = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status    = NAV_STATUS_NOT_OK;
    NAV_API_STATUS              exp_status          = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag           = PARAMBAG_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      dup_parambag_handle = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        session_handle      = NAV_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        dup_session_handle  = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle         = NAVT_INVALID_NUM;
    TEST_NAVMRDVR_SRCH_PARAMBAG param_values        = {{0}};
    NAV_SEARCH_REQUEST          search_request      = {0};
    TEST_NAVMRDVR_SRCH_USER_CTX usr_ctx             = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_428_SrchByInvalidParams", "Entry"));

    param_values.search_configuration.set_status = NAV_TRUE;
    param_values.device_info.set_status          = NAV_TRUE;
    param_values.filter_criteria.set_status      = NAV_TRUE;
    param_values.search_criteria.set_status      = NAV_TRUE;
    param_values.sort_criteria.set_status        = NAV_TRUE;
    param_values.navigator_type.set_status       = NAV_TRUE;
    param_values.set_language.set_status         = NAV_TRUE;

    do
    {
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(&param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        /* Set parameters to parambag for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag, &param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_428_SrchByInvalidParams",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Search session */
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                             param_bag, 
                                                             Test_NAVMRDVR_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_428_SrchByInvalidParams",
                "!!!!! NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        search_request.starting_index  = 0;
        search_request.requested_count = 1;
        search_request.application_mem.allocated_memory = NULL;
        search_request.application_mem.allocate_size    = 0;

        usr_ctx.srch_handle = session_handle;
        usr_ctx.api_type    = NAV_API_TYPE_SEARCH;
        usr_ctx.ntfy_type   = NAV_SEARCH_OK;
        
        switch(testcase_id)
        {
            case NAVMRDVR_TESTCASE_428:
            {
                dup_session_handle  = NAV_INVALID_HANDLE;
                dup_parambag_handle = param_bag;
                exp_status          = NAV_STATUS_NOT_OK;
            }
            break;

            case NAVMRDVR_TESTCASE_429:
            {
                dup_session_handle  = TEST_NAVMRDVR_SRCH_INVALID_VALUE;
                dup_parambag_handle = param_bag;
                exp_status          = NAV_STATUS_NOT_OK;
            }
            break;

            case NAVMRDVR_TESTCASE_430:
            {
                dup_session_handle  = session_handle;
                dup_parambag_handle = PARAMBAG_INVALID_HANDLE;
                exp_status          = NAV_STATUS_ASYNC;
            }
            break;

            case NAVMRDVR_TESTCASE_431:
            {
                dup_session_handle  = session_handle;
                dup_parambag_handle = TEST_NAVMRDVR_SRCH_INVALID_VALUE;
                exp_status          = NAV_STATUS_NOT_OK;
            }
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_428_SrchByInvalidParams",
            "NAVIGATOR_API_Search() Called"));

        /* API to start Naviator search */
        navigator_status = NAVIGATOR_API_Search(dup_session_handle, dup_parambag_handle, 
                                                &search_request, (NAV_USER_COOKIE)&usr_ctx);
        
        if(NAV_STATUS_ASYNC == navigator_status)
        {
            CoreDroidSemPend(TEST_NAVMRDVR_SRCH_TIMEOUT);
            OSTimeDly(50);

            resp_handle = f_test_navmrdvr_srch_response.mrdvr_resp_handle;

            if(f_test_navmrdvr_srch_cb_status != NAV_STATUS_OK)
            {
                break;
            }
        }
        
        if(exp_status != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_428_SrchByInvalidParams",
                "!!!!!!NAVIGATOR_API_Browse() Failed, navigator_status=> Exp:%u, Act:%u",
                exp_status, navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, session_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_432_SrchDestroyByInvalidHandle
*
*  Description     : Try to destroy the invalid search handle
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create search session 
*					 4)Destroy the session handle
*                    5)Again try to destroy the same session handle
*					 6)Finally destroy parambag handle
*
*                  [PASS Criteria] : NAVIGATOR_API_DestroySearchSession()
*								shall return NAV_STATUS_INVALID_PARAMS
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_432_SrchDestroyByInvalidHandle()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    TEST_NAVMRDVR_SRCH_PARAMBAG param_values     = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_432_SrchDestroyByInvalidHandle", "Entry"));

    param_values.search_configuration.set_status = NAV_TRUE;
    param_values.device_info.set_status          = NAV_TRUE;
    param_values.filter_criteria.set_status      = NAV_TRUE;
    param_values.search_criteria.set_status      = NAV_TRUE;
    param_values.sort_criteria.set_status        = NAV_TRUE;
    param_values.navigator_type.set_status       = NAV_TRUE;
    param_values.set_language.set_status         = NAV_TRUE;
    
    do
    {
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(&param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        /* Set parameters to parambag for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag, &param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_432_SrchDestroyByInvalidHandle",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Search session */
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                             param_bag, 
                                                             Test_NAVMRDVR_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_432_SrchDestroyByInvalidHandle",
                "!!!!!! NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_432_SrchDestroyByInvalidHandle",
            "NAVIGATOR_API_BrowseDestroySession() Called"));

        /* Destroy Browse session */
        navigator_status = NAVIGATOR_API_DestroySearchSession(session_handle);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_432_SrchDestroyByInvalidHandle",
                "!!!!! NAVIGATOR_API_BrowseDestroySession FAILED, navigator_status:[%u]",
                navigator_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_432_SrchDestroyByInvalidHandle",
            "NAVIGATOR_API_BrowseDestroySession() Called again"));
            
        /* Destroy Browse session */
        navigator_status = NAVIGATOR_API_DestroySearchSession(session_handle);
        if(NAV_STATUS_INVALID_PARAMS != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_432_SrchDestroyByInvalidHandle",
                "!!!!! NAVIGATOR_API_BrowseDestroySession FAILED, navigator_status=> exp:%u, act:%u",
                (USHORT)NAV_STATUS_INVALID_PARAMS, navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, NAV_INVALID_HANDLE, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}
/*******************************************************************************
*
*  Function Name   : NAVMRDVR_433_SrchWithoutSetParambag
*
*  Description     : To start search without set parambag values
*
*                  [Steps]:
*                    1)Create search session without create parambag
*                    2)Start navigator search
*                    3)Finally destory all handles
*
*                  [PASS Criteria] : NAVIGATOR_API_Search() shall return 
*									 NAV_STATUS_NOT_OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_433_SrchWithoutSetParambag(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    NAV_SEARCH_REQUEST          search_request   = {0};
    TEST_NAVMRDVR_SRCH_USER_CTX usr_ctx          = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_433_SrchWithoutSetParambag", "Entry"));

    do
    {
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        if(NAVMRDVR_TESTCASE_434 == testcase_id)
        {
            /* API to create a parameter bag */
            parambag_status =  PARAMBAG_API_Create(&param_bag);
            if(PARAMBAG_STATUS_OK != parambag_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_433_SrchWithoutSetParambag",
                    "!!!!! PARAMBAG_API_Create FAILED, parambag_status:[%u]",
                    parambag_status));
                break;
            }
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_433_SrchWithoutSetParambag", 
            "NAVIGATOR_API_CreateSearchSession() Called"));

        /* API to create search session */
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                             param_bag, 
                                                             Test_NAVMRDVR_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_433_SrchWithoutSetParambag", 
                "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        search_request.starting_index  = 0;
        search_request.requested_count = 1;
        search_request.application_mem.allocated_memory = NULL;
        search_request.application_mem.allocate_size    = 0;

        usr_ctx.srch_handle = session_handle;
        usr_ctx.api_type    = NAV_API_TYPE_SEARCH;
        usr_ctx.ntfy_type   = NAV_SEARCH_OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_433_SrchWithoutSetParambag",
            "NAVIGATOR_API_Search() Called"));

        /* API to start Naviator search */
        navigator_status = NAVIGATOR_API_Search(session_handle, param_bag, &search_request, (NAV_USER_COOKIE)&usr_ctx);
        if(NAV_STATUS_ASYNC == navigator_status)
        {
            CoreDroidSemPend(TEST_NAVMRDVR_SRCH_TIMEOUT);
            OSTimeDly(50);
            break;
        }

        if(NAV_STATUS_NOT_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_433_SrchWithoutSetParambag", 
                "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, session_handle, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_435_SrchCreateSessionByNullParam
*
*  Description     : Null check for API NAVIGATOR_API_CreateSearchSession()
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create search session by passing Null parameters
*                    4)Finally destroy parambag handle                    
*
*                  [PASS Criteria] : NAVIGATOR_API_CreateSearchSession() shall 
*									 return NAV_STATUS_INVALID_PARAMS
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_435_SrchCreateSessionByNullParam(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    TEST_NAVMRDVR_SRCH_PARAMBAG param_values     = {{0}};
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_435_SrchCreateSessionByNullParam", "Entry"));

    param_values.search_configuration.set_status = NAV_TRUE;
    param_values.device_info.set_status          = NAV_TRUE;
    param_values.filter_criteria.set_status      = NAV_TRUE;
    param_values.search_criteria.set_status      = NAV_TRUE;
    param_values.sort_criteria.set_status        = NAV_TRUE;
    param_values.navigator_type.set_status       = NAV_TRUE;
    param_values.set_language.set_status         = NAV_TRUE;

    do
    {
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(&param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        /* Set parameters to parambag for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag, &param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_435_SrchCreateSessionByNullParam",
            "NAVIGATOR_API_BrowseCreateSession() Called for Null param"));

        if(NAVMRDVR_TESTCASE_435 == testcase_id)
        {
            /* Create Browse session */
            navigator_status = NAVIGATOR_API_CreateSearchSession(NULL, 
                                                                 param_bag, 
                                                                 Test_NAVMRDVR_SrchCallBack);
        }

        if(NAVMRDVR_TESTCASE_436 == testcase_id)
        {
            /* Create search session */
            navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                                 param_bag, 
                                                                 NULL);
        }

        if(NAV_STATUS_INVALID_PARAMS != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_435_SrchCreateSessionByNullParam",
                "!!!!!!NAVIGATOR_API_BrowseCreateSession() doesnt return NAV_STATUS_INVALID_PARAMS, navigator_status=[%u]",
                navigator_status));
            break;
        }

        ret_status = OK;
        
    }while(0);

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, session_handle, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_437_SrchByNullReq
*
*  Description     : Null check for API NAVIGATOR_API_Search()
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create search session
*					 4)Start search by passing Null parameters
*                    5)Finally destroy all handles                 
*
*                  [PASS Criteria] : NAVIGATOR_API_Search() shall return
*									 NAV_STATUS_INVALID_PARAMS
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_437_SrchByNullReq()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMRDVR_SRCH_PARAMBAG param_values     = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_437_SrchByNullReq", "ENTRY"));

    param_values.search_configuration.set_status = NAV_TRUE;
    param_values.device_info.set_status          = NAV_TRUE;
    param_values.filter_criteria.set_status      = NAV_TRUE;
    param_values.search_criteria.set_status      = NAV_TRUE;
    param_values.sort_criteria.set_status        = NAV_TRUE;
    param_values.navigator_type.set_status       = NAV_TRUE;
    param_values.set_language.set_status         = NAV_TRUE;

    do
    {
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        /* Function to assign default values for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchGetDefaultParamValues(&param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        /* Set parameters to parambag for Navigator search */
        parambag_status = Test_NAVMRDVR_SrchSetParambag(&param_bag, &param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_437_SrchByNullReq", 
            "NAVIGATOR_API_CreateSearchSession() Called"));

        /* API to create search session */
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                             param_bag, 
                                                             Test_NAVMRDVR_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_437_SrchByNullReq", 
                "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_437_SrchByNullReq", 
            "NAVIGATOR_API_Search() Called for null srch reqt"));

        /* API to start Naviator search */
        navigator_status = NAVIGATOR_API_Search(session_handle, param_bag, NULL, 0);
        if(NAV_STATUS_ASYNC == navigator_status)
        {
            CoreDroidSemPend(TEST_NAVMRDVR_SRCH_TIMEOUT);
            OSTimeDly(50);
            break;
        }
        
        if(NAV_STATUS_INVALID_PARAMS != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_437_SrchByNullReq", 
                "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        ret_status = OK;
        
    }while(0);

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, session_handle, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_438_SrchByNullParamValues
*
*  Description     : Null check for parambag values
*
*                  [Steps]:
*                    1)Set null pointer values to parambag
*                    2)Create search session and start navigator search
*                    3)Finally destroy handles
*
*                  [PASS Criteria] : Search ntfy_type should be NAV_SEARCH_NOT_OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_438_SrchByNullParamValues(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_API_STATUS              exp_nav_status   = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMRDVR_SRCH_PARAMBAG param_values     = {{0}};
    TEST_NAVMRDVR_SRCH_REQT     srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_438_SrchByNullParamValues", "ENTRY"));

    do
    {
        /* Function to get device-info & obj-id values */
        if(OK != Test_NAVMRDVR_SrchGetGlobalValues())
        {
            break;
        }

        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = 1;
        srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;

        /* Function to set Null values to parambag */
        parambag_status = Test_NAVMRDVR_SrchSetNullParambag(&param_bag, &param_values, testcase_id);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        /* Function to start Navigator search */
        navigator_status = Test_NAVMRDVR_SrchReqContent(param_bag, &session_handle, &srch_data);
        if(NAV_STATUS_OK == navigator_status)
        {
            resp_handle = f_test_navmrdvr_srch_response.mrdvr_resp_handle;
        }

        if(exp_nav_status != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_438_SrchByNullParamValues",
                "!!!!! Failed for EXP_NAV_STATUS=[%u], ACT_NAV_STATUS=[%u]", 
                exp_nav_status, navigator_status));
            break;
        }

        ret_status = OK;
        
    }while(0);

    /* Function to destroy handles */
    if(OK != Test_NAVMRDVR_SrchDestroyHandles(param_bag, session_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDVR_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

