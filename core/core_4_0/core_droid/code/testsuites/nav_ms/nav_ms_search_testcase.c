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
*  Task/Module Name     : Navigator search droid testcases
*  File Name            : nav_ms_search_testcase.c
*  Author               : Manjunath B
*  Originated           : 17/04/2012
*
*  Description          : Testcases for Mediashare Navigator search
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

/* Intramodule includes */
#include "nav_ms_testcase.h"
#include "testsuite.h"


/* MACRO DECLERATIONS */
#define TEST_NAVMS_SRCH_LANG_ENG        ("eng")     /* search language */
#define TEST_NAVMS_SRCH_MAX_RSLTS       (5)         /* Maximum search results */
#define TEST_NAVMS_SRCH_TOTAL_CNT       (10)        /* Maximum count from callback */
#define TEST_NAVMS_SRCH_STRING          ("s")       /* Serach char */
#define TEST_NAVMS_SRCH_INVALID_VALUE   (0xFF)      /* some invalid value */
#define TEST_NAVMS_SRCH_TIMEOUT         (20*100)    /* search timeout */
#define TEST_NAVMS_MAX_SESSIONS         (NAV_MAX_SEARCH_SESSIONS - 1) /* Search max sessions */


/* ENUMS DECLERATIONS */
/* NONE */


/* STRUCTURE & UNION DECLERATIONS */
typedef struct test_navms_search_config
{
    NAV_BOOL        set_status;         /* search-config set status */
    NAV_UBYTE       *object_id;         /* object-id */
    NAV_ULONG       max_results_req;    /* Maximum results */
    NAV_ULONG       time_out_limit;     /* Timeout limit */
    NAV_LANGUAGE    search_lang;        /* search language */

}TEST_NAVMS_SEARCH_CONFIG;


typedef struct test_navms_srch_partial_info
{
    NAV_BOOL                  set_status;           /* device info set status */
    NAV_PARTIAL_DEVICE_INFO   partial_device_info;  /* device information */

}TEST_NAVMS_SRCH_PARTIAL_INFO;


typedef struct test_navms_srch_filter_criteria
{
    NAV_BOOL                  set_status;                               /* Filter criteria set status */
    NAV_UBYTE                 no_of_values;                             /* Num of filter to set */
    NAV_PARAM_FILTER_TYPE     filter_type[TEST_NAVMS_SRCH_MAX_RSLTS];   /* filter type */

}TEST_NAVMS_SRCH_FILTER_CRITERIA;


typedef struct test_navms_srch_asset_type
{
    NAV_BOOL                  set_status;                                   /* Asset type set status */
    NAV_UBYTE                 no_of_values;                                 /* Num of aseet types */
    NAV_OBJECT_TYPE           asset_type[TEST_NAVMS_SRCH_MAX_RSLTS];        /* Asset type */
    NAV_LOGICAL_OPERATOR      logical_operator[TEST_NAVMS_SRCH_MAX_RSLTS];  /* Operator to set next asset type */

}TEST_NAVMS_SRCH_ASSET_TYPE;


typedef struct test_navms_srch_criteria
{
    NAV_BOOL                  set_status;                                   /* serach criteria status */
    NAV_UBYTE                 no_of_values;                                 /* Number of search values */
    NAV_UBYTE                 group_count[TEST_NAVMS_SRCH_MAX_RSLTS];       /* Number of group values */
    NAV_PARAM_SEARCH_CRITERIA search_by[TEST_NAVMS_SRCH_MAX_RSLTS];         /* search criteria */
    NAV_OPERATOR              operator[TEST_NAVMS_SRCH_MAX_RSLTS];          /* Operator to set srch criteria */
    NAV_UBYTE                 *value[TEST_NAVMS_SRCH_MAX_RSLTS];            /* search string */
    NAV_LOGICAL_OPERATOR      logical_operator[TEST_NAVMS_SRCH_MAX_RSLTS];  /* To set next criteria */

}TEST_NAVMS_SRCH_CRITERIA;


typedef struct test_navms_srch_sort_criteria
{
    NAV_BOOL                  set_status;                               /* Sort criteria set status */
    NAV_UBYTE                 no_of_values;                             /* Num of sort criterias */
    NAV_PARAM_SORT_TYPE       sort_by[TEST_NAVMS_SRCH_MAX_RSLTS];       /* Type of sort */
    NAV_PARAM_SORT_ORDER      sort_order[TEST_NAVMS_SRCH_MAX_RSLTS];    /* Sort order */

}TEST_NAVMS_SRCH_SORT_CRITERIA;


typedef struct test_navms_srch_dev_type
{
    NAV_BOOL    set_status;     /* Device type status */
    NAV_USHORT  type_of_dev;    /* Type of device */

}TEST_NAVMS_SRCH_DEV_TYPE;


typedef struct test_navms_srch_lang
{
    NAV_BOOL   set_status;                  /* Serach language status */
    NAV_UBYTE  language[NAV_MAX_STR_LEN];   /* Search Language */

}TEST_NAVMS_SRCH_LANG;


typedef struct test_navms_srch_parambag
{
    TEST_NAVMS_SEARCH_CONFIG          search_configuration; /* Search configuration */
    TEST_NAVMS_SRCH_PARTIAL_INFO      device_info;          /* Device info */
    TEST_NAVMS_SRCH_FILTER_CRITERIA   filter_criteria;      /* Filter criteria */
    TEST_NAVMS_SRCH_ASSET_TYPE        reqd_asset_type;      /* Asset type */
    TEST_NAVMS_SRCH_CRITERIA          search_criteria;      /* Search criteria */
    TEST_NAVMS_SRCH_SORT_CRITERIA     sort_criteria;        /* Sort criteria */
    TEST_NAVMS_SRCH_DEV_TYPE          navigator_type;       /* Navigator type of device */
    TEST_NAVMS_SRCH_LANG              set_language;         /* Search language */

}TEST_NAVMS_SRCH_PARAMBAG;


typedef struct test_navms_srch_usr_ctx
{
    NAV_OPERATION_HANDLE      srch_handle;  /* Search session handle */
    NAV_SEARCH_NOTIFY_TYPE    ntfy_type;    /* Notify type */
    NAV_API_TYPE              api_type;     /* API type API type (Discovery/Browse/Search) */

}TEST_NAVMS_SRCH_USER_CTX;


typedef struct test_navms_srch_reqt
{
    NAV_SEARCH_REQUEST          search_request; /* To set search request */
    TEST_NAVMS_SRCH_USER_CTX    usr_ctx;        /* User ctx */

}TEST_NAVMS_SRCH_REQT;


/* GLOBAL VARIABLE DECLERATIONS */
/* NONE */


/* STATIC VARIABLE DECLERATIONS */
static NAV_BOOL                 f_test_navms_deviceinfo_status  = NAV_FALSE;          /* Device info status */

static NAV_API_STATUS           f_test_navms_srch_cb_status     = NAV_STATUS_NOT_OK;  /* Search callback status */

static NAV_OPERATION_HANDLE     f_test_navms_discovery_handle   = NAV_INVALID_HANDLE; /* discovery handle */

static NAV_SEARCH_RESPONSE      f_test_navms_srch_response;                           /* Search response */

static NAV_PARTIAL_DEVICE_INFO  f_test_navms_device_info;                             /* Partial device info */


/* STATIC FUNCTION DECLERATIONS */
static NAV_API_STATUS Test_NAVMS_SrchCallBack(
                                NAV_OPERATION_HANDLE    search_session_handle,
                                void                    *search_response,
                                NAV_SEARCH_NOTIFY_TYPE  ntfy_type,
                                NAV_API_TYPE            api_type,
                                NAV_INT32               upnp_error_code,
                                NAV_USER_COOKIE         user_ctx);

static PARAMBAG_API_STATUS Test_NAVMS_SrchSetParambag(
                                PARAMBAG_PARAMETER_BAG   *param_bag, 
                                TEST_NAVMS_SRCH_PARAMBAG *param_values);

static NAV_API_STATUS Test_NAVMS_SrchReqContent(
                                PARAMBAG_PARAMETER_BAG  param_bag, 
                                NAV_OPERATION_HANDLE    *session_handle,
                                TEST_NAVMS_SRCH_REQT    *srch_data);

static PARAMBAG_API_STATUS Test_NAVMS_SrchGetDefaultParamValues(TEST_NAVMS_SRCH_PARAMBAG *param_values);

static PARAMBAG_API_STATUS Test_NAVMS_SrchGetFilterCriteriaParams(
                                TEST_NAVMS_SRCH_PARAMBAG     *param_values, 
                                NAV_ULONG                    testcase_id);

static PARAMBAG_API_STATUS Test_NAVMS_SrchGetSortCriteriaParams(
                                TEST_NAVMS_SRCH_PARAMBAG *param_values, 
                                NAV_ULONG                testcase_id,
                                TEST_NAVMS_SRCH_REQT     *srch_data);

static PARAMBAG_API_STATUS Test_NAVMS_SrchGetSerchCriteriaParams(
                                TEST_NAVMS_SRCH_PARAMBAG *param_values, 
                                NAV_ULONG                testcase_id,
                                TEST_NAVMS_SRCH_REQT     *srch_data);

static PARAMBAG_API_STATUS Test_NAVMS_SrchGetAssetTypeParams(
                                TEST_NAVMS_SRCH_PARAMBAG *param_values, 
                                NAV_ULONG                testcase_id,
                                TEST_NAVMS_SRCH_REQT     *srch_data);

static void Test_NAVMS_SrchTestcaseExitDebug(
                                NAV_UBYTE  *func_name, 
                                STATUS     ret_status);

static STATUS Test_NAVMS_SrchDestroyHandles(
                                PARAMBAG_PARAMETER_BAG param_bag,
                                NAV_OPERATION_HANDLE   session_handle);

static STATUS Test_NAVMS_SrchGetInitialValues(void);

static STATUS Test_NAVMS_SrchGetInitialValues1(void);

static void Test_NAVMS_SrchToPrintProp(NAV_OBJECT *nav_obj);

static void Test_NAVMS_SrchTestcaseValidation(void);


/* GLOBAL FUNCTION DECLERATIONS */
/* NONE */


/* STATIC FUNCTION IMPLEMENTATION */
/*lint -e717*/ /* This comment is to eliminate the 'do-while(0)' PCLint warning */
/*******************************************************************************
*
*  Function Name   : Test_NAVMS_SrchCallBack
*
*  Description     : Search Callback function
*
*  Parameters      : [OUT] NAV_OPERATION_HANDLE    search_session_handle,
*                    [OUT] void                    *search_response,
*                    [OUT] NAV_SEARCH_NOTIFY_TYPE  ntfy_type,
*                    [OUT] NAV_API_TYPE            api_type,
*                    [OUT] NAV_INT32               upnp_error_code,
*                    [OUT] NAV_USER_COOKIE         user_ctx
*
*  Returns         : NAV_STATUS_OK
*
*******************************************************************************/
static NAV_API_STATUS Test_NAVMS_SrchCallBack(
                                NAV_OPERATION_HANDLE    search_session_handle,
                                void                    *search_response,
                                NAV_SEARCH_NOTIFY_TYPE  ntfy_type,
                                NAV_API_TYPE            api_type,
                                NAV_INT32               upnp_error_code,
                                NAV_USER_COOKIE         user_ctx)
{
    TEST_NAVMS_SRCH_USER_CTX  *tmp_ctx = NULL;
    f_test_navms_srch_cb_status = NAV_STATUS_NOT_OK;

    memcpy(&f_test_navms_srch_response, 
           (NAV_SEARCH_RESPONSE *)search_response, sizeof(NAV_SEARCH_RESPONSE));

    printf("\n<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< SEARCH CALLBACK >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n");
    printf("search_session_handle   = [%lu] \n",search_session_handle);
    printf("ntfy_type               = [%u] \n", ntfy_type);
    printf("api_type                = [%u] \n", api_type);
    printf("upnp_error_code         = [%u] \n", upnp_error_code);
    printf("\n");
    printf("SearchResponseType      = [%u] \n", f_test_navms_srch_response.type);
    printf("Total_count             = [%lu]\n", f_test_navms_srch_response.total_count);
    printf("Display_count           = [%lu]\n", f_test_navms_srch_response.number_returned);
    printf("containers              = [%u] \n", f_test_navms_srch_response.containers_returned);
    printf("items                   = [%u] \n", f_test_navms_srch_response.items_returned);
    
    
    if(0 == user_ctx)
    {
        f_test_navms_srch_cb_status = NAV_STATUS_OK;
    }
    else
    {
        tmp_ctx = (TEST_NAVMS_SRCH_USER_CTX  *)user_ctx;
        
        if((search_session_handle == tmp_ctx->srch_handle) &&
           (ntfy_type             == tmp_ctx->ntfy_type)   &&
           (api_type              == tmp_ctx->api_type))
        {
            f_test_navms_srch_cb_status = NAV_STATUS_OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_SrchCallBack",
                "!!!!! Act:Exp ===> api_type=[%u]:[%u], ntfy_type=[%u]:[%u], session_handle=[%u]:[%u]",
                api_type, tmp_ctx->api_type, ntfy_type, tmp_ctx->ntfy_type,
                search_session_handle, tmp_ctx->srch_handle));
        }
    }

    if(ntfy_type == NAV_SEARCH_OK)
    {
        if(f_test_navms_srch_response.type != NAV_MEDIASHARE_RESPONSE)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_SrchCallBack",
                "!!!!! NAV_RESPONSE_TYPE is FAILED from CallBack ,[NAV_MEDIASHARE_RESPONSE != %u]",
                f_test_navms_srch_response.type));

            f_test_navms_srch_cb_status = NAV_STATUS_NOT_OK;
        }
    }

    printf(">>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n");

    CoreDroidSemPost();
    return(NAV_STATUS_OK);   /* This return status is for eliminate PC Lint 553 */
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_SrchSetParambag
*
*  Description     : Function to set parameters to parambag for Navigator search
*
*  Parameters      : [OUT] PARAMBAG_PARAMETER_BAG   *param_bag
*                    [IN]  TEST_NAVMS_SRCH_PARAMBAG *param_values
*
*  Returns         : PARAMBAG_STATUS_OK / PARAMBAG_STATUS_NOT_OK
*
*******************************************************************************/
static PARAMBAG_API_STATUS Test_NAVMS_SrchSetParambag(PARAMBAG_PARAMETER_BAG   *param_bag, 
                                                      TEST_NAVMS_SRCH_PARAMBAG *param_values)
{
    NAV_SEARCH_SORT_CRITERIA    sort_criteria        = {0};
    NAV_SEARCH_REQD_FILTERS     filter_criteria      = {0};
    NAV_SEARCH_SEARCH_CRITERIA  search_criteria      = {0};
    static NAV_SEARCH_CONFIGURATION search_configuration;
    NAV_SEARCH_REQD_ASSET_TYPE  reqd_asset_type      = {0};
    PARAMBAG_BAG_PARAMETER      set_param[8]         = {{0}};
    PARAMBAG_API_STATUS         parambag_status      = PARAMBAG_STATUS_NOT_OK;
    NAV_USHORT                  indx                 = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_NAVMS_SrchSetParambag", "ENTRY"));

    do
    {
        if((NULL == param_bag) || (NULL == param_values))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMS_SrchSetParambag", 
                "!!!!!NULL param_bag (or) param_values"));
            break;
        }

        memset(&search_configuration, 0x00, sizeof(NAV_SEARCH_CONFIGURATION));

        /*************** NAV_PARAM_TYPE_SEARCH_CONFIGURATION ******************/
        if(param_values->search_configuration.set_status == NAV_TRUE)
        {
            strcpy((char *)search_configuration.object_id, (char *)param_values->search_configuration.object_id);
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
            
            set_param[indx].type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_FILTERS;
            set_param[indx].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
            set_param[indx].data.aggr_data.data     = (void *) &filter_criteria;
            set_param[indx].data.aggr_data.data_len = sizeof(NAV_SEARCH_REQD_FILTERS);     
            indx++;
        }

        /*************** NAV_PARAM_TYPE_SEARCH_REQD_ASSET_TYPE ****************/
        if(param_values->reqd_asset_type.set_status == NAV_TRUE)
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

        /************** NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE ***************/
        if(param_values->navigator_type.set_status == NAV_TRUE)
        {
            set_param[indx].type             =     NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
            set_param[indx].data_type        =     PARAMBAG_PARAM_DATATYPE_INT;
            set_param[indx].data.int_value   =     param_values->navigator_type.type_of_dev;
            indx++;
        }

        /*************** NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE ****************/        
        if(param_values->set_language.set_status == NAV_TRUE)
        {
            set_param[indx].type                        =     NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
            set_param[indx].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING;
            set_param[indx].data.string_data.string     =     (PARAMBAG_UBYTE *)param_values->set_language.language;
            set_param[indx].data.string_data.string_len =     NAV_MAX_STR_LEN;
            indx++;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMS_SrchSetParambag", "PARAMBAG_API_Create() Called"));
        
        parambag_status = PARAMBAG_API_Create(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMS_SrchSetParambag", 
                "!!!!!!PARAMBAG_API_Create() Failed, parambag_status=[%u]",
                parambag_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMS_SrchSetParambag", 
            "PARAMBAG_API_SetParameter() called, param_bag=[%u], indx=[%u]",
            param_bag, indx));

        parambag_status = PARAMBAG_API_SetParameter(*param_bag, set_param, indx);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMS_SrchSetParambag", 
                "!!!!!!PARAMBAG_API_SetParameter() Failed, parambag_status=[%u]",
                parambag_status));
            break;
        }
        
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
            "Test_NAVMS_SrchSetParambag",
            "EXIT, parambag_status=[%u]", parambag_status));

    return(parambag_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_SrchReqContent
*
*  Description     : Function to start Navigator search
*
*  Parameters      : [IN]  PARAMBAG_PARAMETER_BAG  param_bag, 
*                    [OUT] NAV_OPERATION_HANDLE    *session_handle,
*                    [IN]  TEST_NAVMS_SRCH_REQT    *srch_data
*
*  Returns         : NAV_STATUS_OK / NAV_STATUS_NOT_OK
*
*******************************************************************************/
static NAV_API_STATUS Test_NAVMS_SrchReqContent(PARAMBAG_PARAMETER_BAG  param_bag, 
                                                NAV_OPERATION_HANDLE    *session_handle,
                                                TEST_NAVMS_SRCH_REQT    *srch_data)
{
    NAV_API_STATUS      navigator_status  =  NAV_STATUS_NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_NAVMS_SrchReqContent", "ENTRY"));

    do
    {
        if((NULL == session_handle) || (NULL == srch_data))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMS_SrchReqContent", 
                "!!!!!!Null session_handle (or) srch_data"));
            break;
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMS_SrchReqContent", 
            "NAVIGATOR_API_CreateSearchSession() Called"));
        
        navigator_status = NAVIGATOR_API_CreateSearchSession(session_handle, 
                                                             param_bag, 
                                                             Test_NAVMS_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMS_SrchReqContent", 
                "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        srch_data->search_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * srch_data->search_request.requested_count);
        srch_data->search_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * srch_data->search_request.requested_count);
        srch_data->usr_ctx.srch_handle = *session_handle;

        if(NULL == srch_data->search_request.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_SrchReqContent",
                "!!!!!NULL browse_request.application_mem.allocated_memory"));
            navigator_status = NAV_STATUS_INVALID_PARAMS;
            break;
        }
        
        memset(srch_data->search_request.application_mem.allocated_memory, 0x00, (sizeof(NAV_OBJECT) * srch_data->search_request.requested_count));

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMS_SrchReqContent", "NAVIGATOR_API_Search() Called"));
        
        navigator_status = NAVIGATOR_API_Search(*session_handle, param_bag, 
                                                &srch_data->search_request, 
                                                (NAV_USER_COOKIE)&srch_data->usr_ctx);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMS_SrchReqContent", 
                "$$$$$$$ NAVIGATOR_API_Search() not return NAV_STATUS_ASYNC, navigator_status=[%u]",
                navigator_status));
            break;
        }

        CoreDroidSemPend(TEST_NAVMS_SRCH_TIMEOUT);
        OSTimeDly(50);

        if(NAV_STATUS_OK != f_test_navms_srch_cb_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_SrchReqContent",
                "!!!!! Callback status is failed, cb_status=[%u]",
                f_test_navms_srch_cb_status));

            navigator_status = NAV_STATUS_INVALID_PARAMS;
            break;
        }

        Test_NAVMS_SrchTestcaseValidation();

        navigator_status = NAV_STATUS_OK;
        
    }while(0);

    if(NULL != srch_data->search_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(srch_data->search_request.application_mem.allocated_memory);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMS_SrchReqContent",
        "EXIT, navigator_status=[%u]", navigator_status));

    return(navigator_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_SrchGetDefaultParamValues
*
*  Description     : Function to assign default values for Navigator search
*
*  Parameters      : [IN] TEST_NAVMS_SRCH_PARAMBAG *param_values
*
*  Returns         : PARAMBAG_STATUS_OK / PARAMBAG_STATUS_NOT_OK
*
*******************************************************************************/
static PARAMBAG_API_STATUS Test_NAVMS_SrchGetDefaultParamValues(TEST_NAVMS_SRCH_PARAMBAG *param_values)
{
    PARAMBAG_API_STATUS parambag_status = PARAMBAG_STATUS_NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_NAVMS_SrchGetDefaultParamValues", "Entry"));
    
    if(NULL != param_values)
    {
        if(param_values->search_configuration.set_status == NAV_TRUE)
        {
            param_values->search_configuration.object_id       = (NAV_UBYTE *)TEST_NAVMS_SRCH_CONT_ID;
            param_values->search_configuration.max_results_req = TEST_NAVMS_SRCH_MAX_RSLTS;
            param_values->search_configuration.time_out_limit  = 0;
            param_values->search_configuration.search_lang     = NAV_LANGUAGE_ENGLISH;
        }

        if(param_values->device_info.set_status == NAV_TRUE)
        {
            memcpy(&(param_values->device_info.partial_device_info),
                   &f_test_navms_device_info, sizeof(NAV_PARTIAL_DEVICE_INFO));
        }

        if(param_values->navigator_type.set_status == NAV_TRUE)
        {
            param_values->navigator_type.type_of_dev = DLNA_DMP;
        }

        if(param_values->set_language.set_status == NAV_TRUE)
        {   
            strcpy((char *)param_values->set_language.language, 
                   (char *)TEST_NAVMS_SRCH_LANG_ENG);
        }

        if(param_values->filter_criteria.set_status == NAV_TRUE)
        {
            param_values->filter_criteria.no_of_values   = 1;
            param_values->filter_criteria.filter_type[0] = NAV_FILTER_ALL;
        }

        if(param_values->reqd_asset_type.set_status == NAV_TRUE)
        {
            param_values->reqd_asset_type.no_of_values        = 1;
            param_values->reqd_asset_type.asset_type[0]       = PRIVATE_ALL_ITEM_TYPE;
            param_values->reqd_asset_type.logical_operator[0] = NAV_LOGICAL_OP_NONE;
        }

        if(param_values->search_criteria.set_status == NAV_TRUE)
        {
            param_values->search_criteria.no_of_values        = 1; 
            param_values->search_criteria.group_count[0]      = 1;
            param_values->search_criteria.search_by[0]        = NAV_SEARCH_ALL;             
            param_values->search_criteria.operator[0]         = NAV_OPERATOR_NONE;              
            param_values->search_criteria.value[0]            = (NAV_UBYTE *)TEST_NAVMS_SRCH_STRING;
            param_values->search_criteria.logical_operator[0] = NAV_LOGICAL_OP_NONE;      
        }

        if(param_values->sort_criteria.set_status == NAV_TRUE)
        {
            param_values->sort_criteria.no_of_values  = 1;
            param_values->sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
            param_values->sort_criteria.sort_order[0] = NAV_SORT_ASCENDING;
        }
        
        parambag_status = PARAMBAG_STATUS_OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMS_SrchGetDefaultParamValues", 
            "!!!!!!NULL param_values, parambag_status=[%u]", parambag_status));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMS_SrchGetDefaultParamValues", "Exit, parambag_status:%u",
        parambag_status));

    return(parambag_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_SrchGetFilterCriteriaParams
*
*  Description     : Function to assign different filter criteria values
*
*  Parameters      : [OUT] TEST_NAVMS_SRCH_PARAMBAG  *param_values, 
*                    [IN]  NAV_ULONG                 testcase_id,
*
*  Returns         : PARAMBAG_STATUS_OK /PARAMBAG_STATUS_NOT_OK
*
*******************************************************************************/
static PARAMBAG_API_STATUS Test_NAVMS_SrchGetFilterCriteriaParams(
                                      TEST_NAVMS_SRCH_PARAMBAG     *param_values, 
                                      NAV_ULONG                    testcase_id)
{
    PARAMBAG_API_STATUS parambag_status = PARAMBAG_STATUS_NOT_OK;
    NAV_UBYTE           loop_cnt        = 0;
    NAV_UBYTE           indx            = testcase_id % NAVMS_TESTCASE_211;

    TEST_NAVMS_SRCH_FILTER_CRITERIA filter_criteria[] =
    {
        {NAV_TRUE,  1, { NAV_FILTER_RESTRICTED}},
        {NAV_TRUE,  1, { NAV_FILTER_OBJECT_ID}},
        {NAV_TRUE,  1, { NAV_FILTER_PARENT_ID}},
        {NAV_TRUE,  1, { NAV_FILTER_TITLE}},
        {NAV_TRUE,  1, { NAV_FILTER_RES}},
        {NAV_TRUE,  1, { NAV_FILTER_THUMBNAIL_URL}},
        {NAV_TRUE,  1, { NAV_FILTER_GENRE}},
        {NAV_TRUE,  1, { NAV_FILTER_CLASS}},
        {NAV_TRUE,  1, { NAV_FILTER_DATE}},
        {NAV_TRUE,  1, { TEST_NAVMS_SRCH_INVALID_VALUE}},
        {NAV_TRUE,  2, { NAV_FILTER_DATE, NAV_FILTER_THUMBNAIL_URL}},
        {NAV_TRUE,  2, { NAV_FILTER_DATE, TEST_NAVMS_SRCH_INVALID_VALUE}},
        {NAV_TRUE,  3, { NAV_FILTER_DATE, NAV_FILTER_THUMBNAIL_URL, NAV_FILTER_GENRE}},
    };

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMS_SrchGetFilterCriteriaParams", 
        "ENTRY, testcase_id=%lu, indx:%u", testcase_id, indx));
    
    if(NULL != param_values)
    {
        param_values->filter_criteria.no_of_values = filter_criteria[indx].no_of_values;

        for(loop_cnt = 0; loop_cnt < filter_criteria[indx].no_of_values; loop_cnt++)
        {
            param_values->filter_criteria.filter_type[loop_cnt] = filter_criteria[indx].filter_type[loop_cnt];
        }

        for(loop_cnt = 0; loop_cnt < param_values->filter_criteria.no_of_values; loop_cnt++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMS_SrchGetFilterCriteriaParams", 
                "FilterCriteriaParams==> loop_cnt:%u, NoOfValues:%u, FilterType:%u",
                loop_cnt, param_values->filter_criteria.no_of_values, 
                param_values->filter_criteria.filter_type[loop_cnt]));
        }

        parambag_status = PARAMBAG_STATUS_OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMS_SrchGetFilterCriteriaParams", 
            "!!!!!!NULL param_values"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMS_SrchGetFilterCriteriaParams", 
        "EXIT, parambag_status=[%u]", parambag_status));

    return(parambag_status);
}


/*******************************************************************************
*
*  Function Name   : Test_NAVMS_SrchGetSortCriteriaParams
*
*  Description     : Function to assign different sort criteria values
*
*  Parameters      : [OUT] TEST_NAVMS_SRCH_PARAMBAG *param_values, 
*                    [IN]  NAV_ULONG                testcase_id,
*                    [OUT] TEST_NAVMS_SRCH_REQT     *srch_data
*
*  Returns         : PARAMBAG_STATUS_OK /PARAMBAG_STATUS_NOT_OK
*
*******************************************************************************/
static PARAMBAG_API_STATUS Test_NAVMS_SrchGetSortCriteriaParams(
                                        TEST_NAVMS_SRCH_PARAMBAG *param_values, 
                                        NAV_ULONG                testcase_id,
                                        TEST_NAVMS_SRCH_REQT     *srch_data)
{
    PARAMBAG_API_STATUS parambag_status = PARAMBAG_STATUS_NOT_OK;
    NAV_UBYTE           loop_cnt        = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMS_SrchGetSortCriteriaParams", 
        "ENTRY, testcase_id=%lu", testcase_id));

    if((NULL != param_values) && (NULL != srch_data))
    {
        switch(testcase_id)
        {
            case NAVMS_TESTCASE_224:
            {
                param_values->sort_criteria.no_of_values  = 1;
                param_values->sort_criteria.sort_by[0]    = NAV_SORT_NONE;
                param_values->sort_criteria.sort_order[0] = NAV_SORT_ORDER_NONE;
            }
            break;

            case NAVMS_TESTCASE_225:
            {
                param_values->sort_criteria.no_of_values  = 1;
                param_values->sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
                param_values->sort_criteria.sort_order[0] = NAV_SORT_ORDER_NONE;
            }
            break;

            case NAVMS_TESTCASE_226:
            {
                param_values->sort_criteria.no_of_values  = 1;
                param_values->sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
                param_values->sort_criteria.sort_order[0] = NAV_SORT_DESCENDING;
            }
            break;

            case NAVMS_TESTCASE_227:
            {
                param_values->sort_criteria.no_of_values  = 1;
                param_values->sort_criteria.sort_by[0]    = (NAV_PARAM_SORT_TYPE)TEST_NAVMS_SRCH_INVALID_VALUE;
                param_values->sort_criteria.sort_order[0] = NAV_SORT_ASCENDING;
            }
            break;

            case NAVMS_TESTCASE_228:
            {
                param_values->sort_criteria.no_of_values  = 1;
                param_values->sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
                param_values->sort_criteria.sort_order[0] = (NAV_PARAM_SORT_ORDER)TEST_NAVMS_SRCH_INVALID_VALUE;
            }
            break;

            case NAVMS_TESTCASE_229:
            {
                param_values->sort_criteria.no_of_values  = 2;
                param_values->sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
                param_values->sort_criteria.sort_by[1]    = (NAV_PARAM_SORT_ORDER)TEST_NAVMS_SRCH_INVALID_VALUE;
                param_values->sort_criteria.sort_order[0] = NAV_SORT_ASCENDING;
                param_values->sort_criteria.sort_order[1] = NAV_SORT_ASCENDING;
            }
            break;
        }

        srch_data->search_request.starting_index  = 0;
        srch_data->search_request.requested_count = (NAV_USHORT)TEST_NAVMS_SRCH_MAX_RSLTS;
        srch_data->usr_ctx.api_type  = NAV_API_TYPE_SEARCH;

       /* if((NAVMS_TESTCASE_227 == testcase_id) || (NAVMS_TESTCASE_229 == testcase_id))
        {
            srch_data->usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;   
        }
        else*/
        {
            srch_data->usr_ctx.ntfy_type = NAV_SEARCH_OK;   
        }

        for(loop_cnt = 0; loop_cnt < param_values->sort_criteria.no_of_values; loop_cnt++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMS_SrchGetSortCriteriaParams", 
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
            "Test_NAVMS_SrchGetSortCriteriaParams", 
            "!!!!!!NULL param_values (or) srch_data"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMS_SrchGetSortCriteriaParams", 
        "EXIT, parambag_status=[%u]", parambag_status));

    return(parambag_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_SrchGetSerchCriteriaParams
*
*  Description     : Function to assign different search criteria values
*
*  Parameters      : [OUT] TEST_NAVMS_SRCH_PARAMBAG  *param_values, 
*                    [IN]  NAV_ULONG                 testcase_id,
*                    [OUT] TEST_NAVMS_SRCH_REQT      *srch_data
*
*  Returns         : PARAMBAG_STATUS_OK / PARAMBAG_STATUS_NOT_OK
*
*******************************************************************************/
static PARAMBAG_API_STATUS Test_NAVMS_SrchGetSerchCriteriaParams(
                                        TEST_NAVMS_SRCH_PARAMBAG *param_values, 
                                        NAV_ULONG                testcase_id,
                                        TEST_NAVMS_SRCH_REQT     *srch_data)
{
    PARAMBAG_API_STATUS parambag_status = PARAMBAG_STATUS_NOT_OK;
    NAV_UBYTE           loop_cnt        = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMS_SrchGetSerchCriteriaParams", 
        "ENTRY, testcase_id=[%lu]", testcase_id));
    
    if((NULL != param_values) && (NULL != srch_data))
    {
        switch(testcase_id)
        {
            case NAVMS_TESTCASE_230:
            {
                param_values->search_criteria.no_of_values        = 1;
                param_values->search_criteria.group_count[0]      = 1;
                
                param_values->search_criteria.search_by[0]        = NAV_SEARCH_TITLE;
                param_values->search_criteria.operator[0]         = NAV_OPERATOR_EQUAL_TO;
                param_values->search_criteria.value[0]            = (NAV_UBYTE *)TEST_NAVMS_SRCH_ITEM;
                param_values->search_criteria.logical_operator[0] = NAV_LOGICAL_OP_NONE;
            }
            break;

            case NAVMS_TESTCASE_231:
            {
                param_values->search_criteria.no_of_values        = 1;
                param_values->search_criteria.group_count[0]      = 1;
                
                param_values->search_criteria.search_by[0]        = NAV_SEARCH_TITLE;
                param_values->search_criteria.operator[0]         = NAV_OPERATOR_EQUAL_TO;
                param_values->search_criteria.value[0]            = (NAV_UBYTE *)"******";
                param_values->search_criteria.logical_operator[0] = NAV_LOGICAL_OP_NONE;
            }
            break;

            case NAVMS_TESTCASE_232:
            {
                param_values->search_criteria.no_of_values        = 1;
                param_values->search_criteria.group_count[0]      = 1;
                
                param_values->search_criteria.search_by[0]        = NAV_SEARCH_DATE;
                param_values->search_criteria.operator[0]         = NAV_OPERATOR_LESS_THEN;
                param_values->search_criteria.value[0]            = (NAV_UBYTE *)"2012-3-2T14:51:16";
                param_values->search_criteria.logical_operator[0] = NAV_LOGICAL_OP_NONE;
            }
            break;

            case NAVMS_TESTCASE_233:
            {
                param_values->search_criteria.no_of_values        = 2;
                param_values->search_criteria.group_count[0]      = 1;
                
                param_values->search_criteria.search_by[0]        = NAV_SEARCH_DATE;
                param_values->search_criteria.operator[0]         = NAV_OPERATOR_LESS_THEN;
                param_values->search_criteria.value[0]            = (NAV_UBYTE *)"2011-01-01";
                param_values->search_criteria.logical_operator[0] = NAV_LOGICAL_OP_AND;
                
                param_values->search_criteria.search_by[1]        = NAV_SEARCH_DATE;
                param_values->search_criteria.operator[1]         = NAV_OPERATOR_GREATER_THEN;
                param_values->search_criteria.value[1]            = (NAV_UBYTE *)"2012-02-01";
                param_values->search_criteria.logical_operator[1] = NAV_LOGICAL_OP_NONE;
            }
            break;

            case NAVMS_TESTCASE_234:
            {
                param_values->search_criteria.no_of_values        = 2;
                param_values->search_criteria.group_count[0]      = 1;
                
                param_values->search_criteria.search_by[0]        = NAV_SEARCH_DATE;
                param_values->search_criteria.operator[0]         = NAV_OPERATOR_GREATER_THEN;
                param_values->search_criteria.value[0]            = (NAV_UBYTE *)"2011-01-01";
                param_values->search_criteria.logical_operator[0] = NAV_LOGICAL_OP_OR;
                
                param_values->search_criteria.search_by[1]        = NAV_SEARCH_DATE;
                param_values->search_criteria.operator[1]         = NAV_OPERATOR_LESS_THEN;
                param_values->search_criteria.value[1]            = (NAV_UBYTE *)"2012-02-01";
                param_values->search_criteria.logical_operator[1] = NAV_LOGICAL_OP_NONE;
            }
            break;
        }
        
        for(loop_cnt = 0; loop_cnt < param_values->search_criteria.no_of_values; loop_cnt++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMS_SrchGetSerchCriteriaParams", 
                "FilterCriteriaParams==> loop_cnt:%u, NoOfValues:%u, search_by:%u, operator:%u, value:%s, logical_operator:%u",
                loop_cnt, param_values->search_criteria.no_of_values, 
                param_values->search_criteria.search_by[loop_cnt],
                param_values->search_criteria.operator[loop_cnt],
                param_values->search_criteria.value[loop_cnt],
                param_values->search_criteria.logical_operator[loop_cnt]));
        }
        
        parambag_status = PARAMBAG_STATUS_OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMS_SrchGetSerchCriteriaParams", 
            "!!!!!!NULL param_values (or) srch_data"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMS_SrchGetSerchCriteriaParams", 
        "EXIT, parambag_status=[%u]", parambag_status));

    return(parambag_status);
}


/*******************************************************************************
*
*  Function Name   : Test_NAVMS_SrchGetAssetTypeParams
*
*  Description     : Function to assign search asset values
*
*  Parameters      : [OUT] TEST_NAVMS_SRCH_PARAMBAG *param_values, 
*                    [IN]  NAV_ULONG                testcase_id,
*                    [OUT] TEST_NAVMS_SRCH_REQT     *srch_data
*
*  Returns         : PARAMBAG_STATUS_OK / PARAMBAG_STATUS_NOT_OK
*
*******************************************************************************/
static PARAMBAG_API_STATUS Test_NAVMS_SrchGetAssetTypeParams(
                                        TEST_NAVMS_SRCH_PARAMBAG *param_values, 
                                        NAV_ULONG                testcase_id,
                                        TEST_NAVMS_SRCH_REQT     *srch_data)
{
    PARAMBAG_API_STATUS parambag_status = PARAMBAG_STATUS_NOT_OK;
    NAV_UBYTE           loop_cnt        = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMS_SrchGetAssetTypeParams", 
        "ENTRY, testcase_id=[%lu]", testcase_id));
    
    if((NULL != param_values) && (NULL != srch_data))
    {
        switch(testcase_id)
        {
            case NAVMS_TESTCASE_240:
            {
                param_values->reqd_asset_type.no_of_values        = 1;
                param_values->reqd_asset_type.asset_type[0]       = CDS_MUSIC_TRACK;
                param_values->reqd_asset_type.logical_operator[0] = NAV_LOGICAL_OP_NONE;

                srch_data->usr_ctx.ntfy_type = NAV_SEARCH_EMPTY;
            }
            break;

            case NAVMS_TESTCASE_241:
            {
                param_values->reqd_asset_type.no_of_values        = 1;
                param_values->reqd_asset_type.asset_type[0]       = CDS_PHOTO;
                param_values->reqd_asset_type.logical_operator[0] = NAV_LOGICAL_OP_NONE;

                srch_data->usr_ctx.ntfy_type = NAV_SEARCH_EMPTY;
            }
            break;

            case NAVMS_TESTCASE_242:
            {
                param_values->reqd_asset_type.no_of_values        = 1;
                param_values->reqd_asset_type.asset_type[0]       = CDS_VIDEO_ITEM;
                param_values->reqd_asset_type.logical_operator[0] = NAV_LOGICAL_OP_NONE;

                srch_data->usr_ctx.ntfy_type = NAV_SEARCH_EMPTY;
            }
            break;

            case NAVMS_TESTCASE_243:
            {
                param_values->reqd_asset_type.no_of_values        = 1;
                param_values->reqd_asset_type.asset_type[0]       = CDS_DUMMY;
                param_values->reqd_asset_type.logical_operator[0] = NAV_LOGICAL_OP_NONE;

                srch_data->usr_ctx.ntfy_type = NAV_SEARCH_EMPTY;
            }
            break;

            case NAVMS_TESTCASE_244:
            {
                param_values->reqd_asset_type.no_of_values        = 2;
                param_values->reqd_asset_type.asset_type[0]       = CDS_PHOTO;
                param_values->reqd_asset_type.logical_operator[0] = NAV_LOGICAL_OP_AND;
                param_values->reqd_asset_type.asset_type[1]       = CDS_VIDEO_ITEM;
                param_values->reqd_asset_type.logical_operator[1] = NAV_LOGICAL_OP_NONE;

                srch_data->usr_ctx.ntfy_type = NAV_SEARCH_EMPTY;
            }
            break;

            case NAVMS_TESTCASE_245:
            {
                param_values->reqd_asset_type.no_of_values        = 2;
                param_values->reqd_asset_type.asset_type[0]       = CDS_PHOTO;
                param_values->reqd_asset_type.logical_operator[0] = NAV_LOGICAL_OP_OR;
                param_values->reqd_asset_type.asset_type[1]       = CDS_VIDEO_ITEM;
                param_values->reqd_asset_type.logical_operator[1] = NAV_LOGICAL_OP_NONE;

                srch_data->usr_ctx.ntfy_type = NAV_SEARCH_EMPTY;
            }
            break;

            case NAVMS_TESTCASE_246:
            {
                param_values->reqd_asset_type.no_of_values        = 2;
                param_values->reqd_asset_type.asset_type[0]       = CDS_PHOTO;
                param_values->reqd_asset_type.logical_operator[0] = NAV_LOGICAL_OP_OR;
                param_values->reqd_asset_type.asset_type[1]       = CDS_DUMMY;
                param_values->reqd_asset_type.logical_operator[1] = NAV_LOGICAL_OP_NONE;
            }
            break;

            case NAVMS_TESTCASE_247:
            {
                param_values->reqd_asset_type.no_of_values        = 3;
                param_values->reqd_asset_type.asset_type[0]       = CDS_PHOTO;
                param_values->reqd_asset_type.logical_operator[0] = NAV_LOGICAL_OP_AND;
                param_values->reqd_asset_type.asset_type[1]       = CDS_VIDEO_ITEM;
                param_values->reqd_asset_type.logical_operator[1] = NAV_LOGICAL_OP_AND;
                param_values->reqd_asset_type.asset_type[2]       = CDS_MUSIC_TRACK;
                param_values->reqd_asset_type.logical_operator[2] = NAV_LOGICAL_OP_NONE;
            }
            break;

            case NAVMS_TESTCASE_248:
            {
                param_values->reqd_asset_type.no_of_values        = 3;
                param_values->reqd_asset_type.asset_type[0]       = CDS_PHOTO;
                param_values->reqd_asset_type.logical_operator[0] = NAV_LOGICAL_OP_OR;
                param_values->reqd_asset_type.asset_type[1]       = CDS_VIDEO_ITEM;
                param_values->reqd_asset_type.logical_operator[1] = NAV_LOGICAL_OP_AND;
                param_values->reqd_asset_type.asset_type[2]       = CDS_MUSIC_TRACK;
                param_values->reqd_asset_type.logical_operator[2] = NAV_LOGICAL_OP_NONE;
            }
            break;
        }

        for(loop_cnt = 0; loop_cnt < param_values->reqd_asset_type.no_of_values; loop_cnt++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMS_SrchGetAssetTypeParams", 
                "FilterCriteriaParams==> loop_cnt:%u, NoOfValues:%u, AssetType:%u, Logical_Opertr:%u",
                loop_cnt, param_values->reqd_asset_type.no_of_values, 
                param_values->reqd_asset_type.asset_type[loop_cnt],
                param_values->reqd_asset_type.logical_operator[loop_cnt]));
        }

        srch_data->usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
        
        parambag_status = PARAMBAG_STATUS_OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMS_SrchGetAssetTypeParams", 
            "!!!!!!NULL param_values (or) srch_data"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMS_SrchGetAssetTypeParams", 
        "EXIT, parambag_status=[%u]", parambag_status));

    return(parambag_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_SrchTestcaseExitDebug
*
*  Description     : Testcase exit debug
*
*  Parameters      : [IN] NAV_UBYTE  *func_name, 
*                    [IN] STATUS     ret_status
*
*  Returns         : None
*
*******************************************************************************/
static void Test_NAVMS_SrchTestcaseExitDebug(NAV_UBYTE  *func_name, 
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
*  Function Name   : Test_NAVMS_SrchDestroyHandles
*
*  Description     : Function to destroy handles
*
*  Parameters      : [IN] PARAMBAG_PARAMETER_BAG  param_bag
*                    [IN] NAV_OPERATION_HANDLE    session_handle
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMS_SrchDestroyHandles(
                                            PARAMBAG_PARAMETER_BAG param_bag,
                                            NAV_OPERATION_HANDLE   session_handle)
{
    STATUS              status           = OK;
    PARAMBAG_API_STATUS parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS      navigator_status = NAV_STATUS_NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_SrchDestroyHandles", "Entry"));


    if(PARAMBAG_INVALID_HANDLE != param_bag)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_NAVMS_SrchDestroyHandles", 
            "Destroying parambag handle, %u", param_bag));

        /* API to destroy the created parambag */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_SrchDestroyHandles",
                "!!!!! PARAMBAG_API_ParameterBagDestroy FAILED, parambag_status:[%u]",
                parambag_status));
            status = NOT_OK;
        }
    }

    if(NAV_INVALID_HANDLE != session_handle)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMS_SrchDestroyHandles",
            "NAVIGATOR_API_DestroySearchSession() Called, session_handle:%u",
            session_handle));
        
        navigator_status = NAVIGATOR_API_DestroySearchSession(session_handle);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMS_SrchDestroyHandles", 
                "!!!!!!NAVIGATOR_API_DestroySearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMS_SrchDestroyHandles", "Exit, status=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_SrchGetInitialValues
*
*  Description     : Function to get device-info & obj-id values
*
*  Parameters      : None
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMS_SrchGetInitialValues()
{
    STATUS status = NOT_OK;
    NAV_USHORT lp_cnt = 0;

    for(lp_cnt = 0; lp_cnt < 3; lp_cnt++)
    {        
        status = Test_NAVMS_SrchGetInitialValues1();
        if(OK == status)
        {
            break;
        }
    }

    if(OK != status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_NAVMS_SrchGetInitialValues", "!!!!! Device discovery is failed"));
    }

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_SrchGetInitialValues1
*
*  Description     : Function to get device-info & obj-id values
*
*  Parameters      : None
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMS_SrchGetInitialValues1()
{
    STATUS status = NOT_OK;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_NAVMS_SrchGetInitialValues", "Entry"));
    
    do
    {
        if(f_test_navms_deviceinfo_status == NAV_TRUE)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_SrchGetInitialValues",
                "<<< Initial Values are already set >>>"));
            
            status = OK;
            break;
        }
        
        status = Test_NAVMS_DiscoveryGetPartialDeviceInfo(
                                        &f_test_navms_discovery_handle,
                                        TEST_NAVMS_SRCH_SERVER,
                                        &f_test_navms_device_info);
        if(OK != status)
        {
            break;
        }

/*
        status = Test_NAVMS_BrowGetObjectId(NAV_UPNP_ROOT_CONTAINER_ID);
        if(OK != status)
        {
            break;
        }

        status = Test_NAVMS_BrowGetObjectId(f_test_navms_pvr_obj_id);
        if(OK != status)
        {
            break;
        }
*/      
        f_test_navms_deviceinfo_status = NAV_TRUE;
        status = OK;
        
    }while(0);

    if(f_test_navms_deviceinfo_status != NAV_TRUE)
    {
        NAVIGATOR_API_DeviceDiscoveryStop(f_test_navms_discovery_handle);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_NAVMS_SrchGetInitialValues", "Exit, status:%u", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_SrchToPrintProp
*
*  Description     : Function to Print the results
*
*  Parameters      : [IN] NAV_OBJECT *nav_obj
*
*  Returns         : None
*
*******************************************************************************/
static void Test_NAVMS_SrchToPrintProp(NAV_OBJECT *nav_obj)
{
    NAV_UPNP_CDS_OBJECT         *object         = NULL;
    NAV_UPNP_CDS_ITEM           *cds_item       = NULL;
    NAV_UPNP_CDS_CONTAINER      *cds_cont       = NULL;
    NAV_UPNP_CDS_AUDIO_ITEM     *cds_audio_item = NULL;
    NAV_UPNP_CDS_VIDEO_ITEM     *cds_video_item = NULL;
    NAV_UPNP_CDS_IMAGE_ITEM     *cds_image_item = NULL;
    NAV_UPNP_CDS_ALBUM          *cds_album      = NULL;
    NAV_UPNP_CDS_GENRE          *cds_genre      = NULL;
    NAV_UPNP_CDS_PERSON         *cds_person     = NULL;

    if(nav_obj != NULL)
    {
        if((nav_obj->type >= CDS_ITEM) && (nav_obj->type <= CDS_TEXT_ITEM))
        {
            if(nav_obj->type == CDS_ITEM)
            {
                cds_item = &nav_obj->generic_object.item;
            }
                
            if((nav_obj->type >= CDS_AUDIO_ITEM) && (nav_obj->type <= CDS_AUDIO_BOOK))
            {
                if(nav_obj->type == CDS_AUDIO_ITEM)
                {
                    cds_audio_item = &nav_obj->generic_object.audio_item;
                }
                else
                if(nav_obj->type == CDS_MUSIC_TRACK)
                {
                    printf("artist              = %s\n", nav_obj->generic_object.music_track.artist);
                    printf("album               = %s\n", nav_obj->generic_object.music_track.album);
                    printf("track_number        = %s\n", nav_obj->generic_object.music_track.original_track_number);
                    printf("playlist            = %s\n", nav_obj->generic_object.music_track.playlist);
                    printf("storage_medium      = %s\n", nav_obj->generic_object.music_track.storage_medium);
                    printf("contributor         = %s\n", nav_obj->generic_object.music_track.contributor);
                    printf("date                = %s\n", nav_obj->generic_object.music_track.date);
                    printf("time                = %s\n", nav_obj->generic_object.music_track.time);
                    cds_audio_item = &nav_obj->generic_object.music_track.audio_item;
                }
                else
                if(nav_obj->type == CDS_AUDIO_BROADCAST)
                {
                    printf("region              = %s\n", nav_obj->generic_object.audio_broadcast.region);
                    printf("radio_call_sign     = %s\n", nav_obj->generic_object.audio_broadcast.radio_call_sign);
                    printf("radio_station_id    = %s\n", nav_obj->generic_object.audio_broadcast.radio_station_id);
                    printf("radio_band          = %s\n", nav_obj->generic_object.audio_broadcast.radio_band);
                    printf("channel_num         = %s\n", nav_obj->generic_object.audio_broadcast.channel_num);
                    cds_audio_item = &nav_obj->generic_object.audio_broadcast.audio_item;
                }
                else
                if(nav_obj->type == CDS_AUDIO_BOOK)
                {
                    printf("storage_medium      = %s\n", nav_obj->generic_object.audio_book.storage_medium);
                    printf("producer            = %s\n", nav_obj->generic_object.audio_book.producer);
                    printf("contributor         = %s\n", nav_obj->generic_object.audio_book.contributor);
                    printf("date                = %s\n", nav_obj->generic_object.audio_book.date);
                    printf("time                = %s\n", nav_obj->generic_object.audio_book.time);
                    cds_audio_item = &nav_obj->generic_object.audio_book.audio_item;
                }
                
                if(NULL != cds_audio_item)
                {
                    printf("duration            = %lu\n", cds_audio_item->duration);
                    printf("bitrate             = %lu\n", cds_audio_item->bitrate);
                    printf("genre               = %s\n",  cds_audio_item->genre);
                    printf("description         = %s\n",  cds_audio_item->description);
                    printf("long_description    = %s\n",  cds_audio_item->long_description);
                    printf("publisher           = %s\n",  cds_audio_item->publisher);
                    printf("language            = %s\n",  cds_audio_item->language);
                    printf("relation            = %s\n",  cds_audio_item->relation);
                    printf("rights              = %s\n",  cds_audio_item->rights);
                    cds_item = &cds_audio_item->item;
                }
            }

            if((nav_obj->type >= CDS_VIDEO_ITEM) && (nav_obj->type <= CDS_MUSIC_VIDEOCLIP))
            {
                if(nav_obj->type == CDS_VIDEO_ITEM)
                {
                    cds_video_item = &nav_obj->generic_object.video_item;
                }
                else
                if(nav_obj->type == CDS_MOVIE)
                {
                    printf("storage_medium      = %s\n", nav_obj->generic_object.movie.storage_medium);
                    printf("dvd_region_code     = %s\n", nav_obj->generic_object.movie.dvd_region_code);
                    printf("channel_name        = %s\n", nav_obj->generic_object.movie.channel_name);
                    printf("scheduld_start_time = %s\n", nav_obj->generic_object.movie.scheduled_start_time);
                    printf("scheduled_end_time  = %s\n", nav_obj->generic_object.movie.scheduled_end_time);
    
                    cds_video_item = &nav_obj->generic_object.movie.video_item;
                }
                else
                if(nav_obj->type == CDS_VIDEO_BROADCAST)
                {
                    printf("region              = %s\n", nav_obj->generic_object.video_broadcast.region);
                    printf("channel_number      = %s\n", nav_obj->generic_object.video_broadcast.channel_number);
                    cds_video_item = &nav_obj->generic_object.video_broadcast.video_item;
                }
                else
                if(nav_obj->type == CDS_MUSIC_VIDEOCLIP)
                {
                    printf("artist              = %s\n", nav_obj->generic_object.music_videoclip.artist);
                    printf("storage_medium      = %s\n", nav_obj->generic_object.music_videoclip.storage_medium);
                    printf("album               = %s\n", nav_obj->generic_object.music_videoclip.album);
                    printf("schedled_start_time = %s\n", nav_obj->generic_object.music_videoclip.scheduled_start_time);
                    printf("scheduled_end_time  = %s\n", nav_obj->generic_object.music_videoclip.scheduled_end_time);
                    printf("director            = %s\n", nav_obj->generic_object.music_videoclip.director);
                    printf("contributor         = %s\n", nav_obj->generic_object.music_videoclip.contributor);
                    printf("date                = %s\n", nav_obj->generic_object.music_videoclip.date);
                    printf("time                = %s\n", nav_obj->generic_object.music_videoclip.time);
                    cds_video_item = &nav_obj->generic_object.music_videoclip.video_item;
                }

                if(NULL != cds_video_item)
                {
                    printf("duration            = %lu\n", cds_video_item->duration);
                    printf("bitrate             = %lu\n", cds_video_item->bitrate);
                    printf("rating              = %u\n",  cds_video_item->rating);
                    printf("genre               = %s\n",  cds_video_item->genre);
                    printf("long_description    = %s\n",  cds_video_item->long_description);
                    printf("producer            = %s\n",  cds_video_item->producer);
                    printf("actor               = %s\n",  cds_video_item->actor);
                    printf("director            = %s\n",  cds_video_item->director);
                    printf("description         = %s\n",  cds_video_item->description);
                    printf("publisher           = %s\n",  cds_video_item->publisher);
                    printf("language            = %s\n",  cds_video_item->language);
                    printf("relation            = %s\n",  cds_video_item->relation);
                    printf("resolution.height   = %u\n",  cds_video_item->resolution.height);
                    printf("resolution.width    = %u\n",  cds_video_item->resolution.width);
                    printf("last_position       = %lu\n", cds_video_item->last_position_this_stb);
                    printf("last_position       = %lu\n", cds_video_item->last_position_most_recent_stb);
                    printf("last_time_position  = %lu\n", cds_video_item->last_time_position_this_stb);
                    printf("duration            = %lu\n", cds_video_item->last_time_position_most_recent_stb);
                    cds_item = &cds_video_item->item;
                }
            }

            if((nav_obj->type >= CDS_IMAGE_ITEM) && (nav_obj->type <= CDS_PHOTO))
            {
                if(nav_obj->type == CDS_IMAGE_ITEM)
                {
                    cds_image_item = &nav_obj->generic_object.image_item;
                }
                else
                if(nav_obj->type == CDS_PHOTO)
                {
                    printf("album               = %s\n", nav_obj->generic_object.photo.album);
                    cds_image_item = &nav_obj->generic_object.photo.image_item;
                }

                if(NULL != cds_image_item)
                {
                    printf("rating              = %u\n", cds_image_item->rating);
                    printf("long_description    = %s\n", cds_image_item->long_description);
                    printf("storage_medium      = %s\n", cds_image_item->storage_medium);
                    printf("description         = %s\n", cds_image_item->description);
                    printf("publisher           = %s\n", cds_image_item->publisher);
                    printf("date                = %s\n", cds_image_item->date);
                    printf("time                = %s\n", cds_image_item->time);
                    printf("rights              = %s\n", cds_image_item->rights);
                    printf("resolution.height   = %u\n", cds_image_item->resolution.height); 
                    printf("resolution.width    = %u\n", cds_image_item->resolution.width);
                    printf("size                = %lu\n",cds_image_item->size);
                    cds_item = &cds_image_item->item;
                }
            }

            if(nav_obj->type == CDS_PLAYLIST_ITEM)
            {
                printf("artist              = %s\n", nav_obj->generic_object.playlist_item.artist);
                printf("genre               = %s\n", nav_obj->generic_object.playlist_item.genre);
                printf("long_description    = %s\n", nav_obj->generic_object.playlist_item.long_description);
                printf("storage_medium      = %s\n", nav_obj->generic_object.playlist_item.storage_medium);
                printf("description         = %s\n", nav_obj->generic_object.playlist_item.description);
                printf("date                = %s\n", nav_obj->generic_object.playlist_item.date);
                printf("time                = %s\n", nav_obj->generic_object.playlist_item.time);
                printf("language            = %s\n", nav_obj->generic_object.playlist_item.language);
                cds_item = &nav_obj->generic_object.playlist_item.item;
            }

            if(nav_obj->type == CDS_TEXT_ITEM)
            {
                printf("rating              = %u\n", nav_obj->generic_object.text_item.rating);
                printf("author              = %s\n", nav_obj->generic_object.text_item.author);
                printf("protection          = %s\n", nav_obj->generic_object.text_item.protection);
                printf("long_description    = %s\n", nav_obj->generic_object.text_item.long_description);
                printf("storage_medium      = %s\n", nav_obj->generic_object.text_item.storage_medium);
                printf("description         = %s\n", nav_obj->generic_object.text_item.description);
                printf("publisher           = %s\n", nav_obj->generic_object.text_item.publisher);
                printf("contributor         = %s\n", nav_obj->generic_object.text_item.contributor);
                printf("date                = %s\n", nav_obj->generic_object.text_item.date);
                printf("time                = %s\n", nav_obj->generic_object.text_item.time);
                printf("relation            = %s\n", nav_obj->generic_object.text_item.relation);
                printf("language            = %s\n", nav_obj->generic_object.text_item.language);
                printf("rights              = %s\n", nav_obj->generic_object.text_item.rights);
                cds_item = &nav_obj->generic_object.text_item.item;
            }

            if(cds_item != NULL)
            {
                printf("res                 = %s\n", cds_item->res);
                printf("ref_id              = %s\n", cds_item->ref_id);
                printf("bitmask_flag        = %u\n", cds_item->bitmask_flag);
                printf("albumArtURI         = %s\n", cds_item->albumArtURI);        
                object = &cds_item->object;
            }
        }

        if((nav_obj->type >= CDS_CONTAINER) && (nav_obj->type <= CDS_STORAGE_FOLDER))
        {
            if(nav_obj->type == CDS_CONTAINER)
            {
                cds_cont = &nav_obj->generic_object.container;
            }
                
            if((nav_obj->type >= CDS_ALBUM) && (nav_obj->type <= CDS_MUSIC_ALBUM))
            {
                if(nav_obj->type == CDS_ALBUM)
                {
                    cds_album = &nav_obj->generic_object.album;
                }
                else
                if(nav_obj->type == CDS_PHOTO_ALBUM)
                {
                    cds_album = &nav_obj->generic_object.photo_album.album;
                }
                else
                if(nav_obj->type == CDS_MUSIC_ALBUM)
                {
                    printf("artist              = %s\n", nav_obj->generic_object.music_album.artist);
                    printf("genre               = %s\n", nav_obj->generic_object.music_album.genre); 
                    printf("producer            = %s\n", nav_obj->generic_object.music_album.producer); 
                    printf("albumArt_url        = %s\n", nav_obj->generic_object.music_album.albumArt_url); 
                    printf("toc                 = %s\n", nav_obj->generic_object.music_album.toc); 
                    cds_album = &nav_obj->generic_object.music_album.album;
                }

                if(NULL != cds_album)
                {
                    printf("language            = %s\n", cds_album->language);
                    printf("storage_medium      = %s\n", cds_album->storage_medium);
                    printf("description         = %s\n", cds_album->description);
                    printf("long_description    = %s\n", cds_album->long_description);
                    printf("publisher           = %s\n", cds_album->publisher);
                    printf("contributor         = %s\n", cds_album->contributor);
                    printf("date                = %s\n", cds_album->date);
                    printf("time                = %s\n", cds_album->time);
                    printf("relation            = %s\n", cds_album->relation);
                    printf("rights              = %s\n", cds_album->rights);
                    cds_cont = &cds_album->container;
                }
            }

            if((nav_obj->type >= CDS_GENRE) && (nav_obj->type <= CDS_MOVIE_GENRE))
            {
                if(nav_obj->type == CDS_GENRE)
                {
                    cds_genre = &nav_obj->generic_object.genre;
                }
                else
                if(nav_obj->type == CDS_MUSIC_GENRE)
                {
                    cds_genre = &nav_obj->generic_object.music_genre.genre;
                }
                else
                if(nav_obj->type == CDS_MOVIE_GENRE)
                {
                    cds_genre = &nav_obj->generic_object.movie_genre.genre;
                }

                if(NULL != cds_genre)
                {
                    printf("long_description    = %s\n", cds_genre->long_description);
                    printf("description         = %s\n", cds_genre->description); 
                    cds_cont = &cds_genre->container;
                }
            }

            if((nav_obj->type >= CDS_PERSON) && (nav_obj->type <= CDS_MUSIC_ARTIST))
            {
                if(nav_obj->type == CDS_PERSON)
                {
                    cds_person = &nav_obj->generic_object.person;
                }
                else
                if(nav_obj->type == CDS_MUSIC_ARTIST)
                {
                    printf("genre               = %s\n", nav_obj->generic_object.music_artist.genre);
                    printf("discography_uri     = %s\n", nav_obj->generic_object.music_artist.artist_discography_uri);
                    cds_person = &nav_obj->generic_object.music_artist.person;
                }
                
                if(NULL != cds_person)
                {
                    printf("language            = %s\n", cds_person->language);
                    cds_cont = &cds_person->container;
                }
            }

            if(nav_obj->type == CDS_PLAYLIST_CONTAINER)
            {
                printf("artist                  = %s\n", nav_obj->generic_object.playlist_container.artist);
                printf("genre                   = %s\n", nav_obj->generic_object.playlist_container.genre);
                printf("producer                = %s\n", nav_obj->generic_object.playlist_container.producer);
                printf("description             = %s\n", nav_obj->generic_object.playlist_container.description);
                printf("long_description        = %s\n", nav_obj->generic_object.playlist_container.long_description);
                printf("storage_medium          = %s\n", nav_obj->generic_object.playlist_container.storage_medium);
                printf("contributor             = %s\n", nav_obj->generic_object.playlist_container.contributor);
                printf("date                    = %s\n", nav_obj->generic_object.playlist_container.date);
                printf("time                    = %s\n", nav_obj->generic_object.playlist_container.time);
                printf("language                = %s\n", nav_obj->generic_object.playlist_container.language);
                printf("rights                  = %s\n", nav_obj->generic_object.playlist_container.rights);
                cds_cont = &nav_obj->generic_object.playlist_container.container;
            }
            
            if(nav_obj->type == CDS_STORAGE_SYSTEM)
            {
                printf("storage_total           = %s\n", nav_obj->generic_object.storage_system.storage_total);
                printf("storage_used            = %s\n", nav_obj->generic_object.storage_system.storage_used);
                printf("storage_free            = %s\n", nav_obj->generic_object.storage_system.storage_free);
                printf("storage_max_partition   = %s\n", nav_obj->generic_object.storage_system.storage_max_partition);
                printf("storage_medium          = %s\n", nav_obj->generic_object.storage_system.storage_medium);
                cds_cont = &nav_obj->generic_object.storage_system.container;
            }

            if(nav_obj->type == CDS_STORAGE_VOLUME)
            {
                printf("storage_total           = %s\n", nav_obj->generic_object.storage_volume.storage_total);
                printf("storage_used            = %s\n", nav_obj->generic_object.storage_volume.storage_used);
                printf("storage_free            = %s\n", nav_obj->generic_object.storage_volume.storage_free);
                printf("storage_medium          = %s\n", nav_obj->generic_object.storage_volume.storage_medium);
                cds_cont = &nav_obj->generic_object.storage_volume.container;
            }
            
            if(nav_obj->type == CDS_STORAGE_FOLDER)
            {
                printf("storage_used            = %s\n", nav_obj->generic_object.storage_folder.storage_used); 
                cds_cont = &nav_obj->generic_object.storage_folder.container;
            }

            if(cds_cont != NULL)
            {
                printf("child_count         = %u\n", cds_cont->child_count);
                printf("create_class        = %s\n", cds_cont->create_class);
                printf("search_class        = %s\n", cds_cont->search_class);
                printf("searchable          = %u\n", cds_cont->searchable);
                printf("restricted          = %u\n", cds_cont->restricted);
                object = &cds_cont->object;
            }
        }

        if(object != NULL)
        {
            printf("id                  = %s\n", object->id);
            printf("parent_id           = %s\n", object->parent_id);
            printf("grand_parent_id     = %s\n", object->grand_parent_id);
            printf("title               = %s\n", object->title);
            printf("creator             = %s\n", object->creator);
            printf("class               = %s\n", object->class);
            printf("restricted          = %u\n", object->restricted);
            printf("rating              = %u\n", object->rating);
            printf("write_status        = %s\n", object->write_status);
            printf("icon                = %s\n", object->icon);
            printf("udn                 = %s\n", nav_obj->udn);
        }
    }
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_SrchTestcaseValidation
*
*  Description     : Function to validate results
*
*  Parameters      : None
*
*  Returns         : None
*
*******************************************************************************/
static void Test_NAVMS_SrchTestcaseValidation()
{
    NAV_USHORT lp_cnt = 0;
    
    if(NULL != f_test_navms_srch_response.p_dlna_object)
    {
        for(lp_cnt = 0; lp_cnt < f_test_navms_srch_response.number_returned; lp_cnt++)
        {
            printf("<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<\n");
            Test_NAVMS_SrchToPrintProp(&f_test_navms_srch_response.p_dlna_object[lp_cnt]);
            printf(">>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n");
        }
    }
}

/* GLOBAL FUNCTION IMPLEMENTATIONS */

            /*******************************************************************
            *               Mediashare - Navigator Search Testcases
            *******************************************************************/
/*******************************************************************************
*
*  Function Name   : NAVMS_201_SrchContentsInRootCont
*
*  Description     : Testcase to initiate Navigator search for Root container
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag for Navigator search
*                    3)Create search session and start navigator search
*                    4)Finally destroy handles 
*
*                  [PASS Criteria] : Test_NAVMS_SrchReqContent()
*                           shall return status OK
*
*  Parameters      : None
* 
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_201_SrchContentsInRootContainer()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;
    TEST_NAVMS_SRCH_REQT        srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMS_201_SrchForPvrCont", "ENTRY"));

    do
    {
        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_201_SrchForPvrCont",
                "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        
        param_values->search_configuration.set_status = NAV_FALSE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;
    
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }

        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        param_values->search_configuration.object_id       = (NAV_UBYTE *)NAV_UPNP_ROOT_CONTAINER_ID;
        param_values->search_configuration.max_results_req = TEST_NAVMS_SRCH_MAX_RSLTS;
        param_values->search_configuration.time_out_limit  = 0;
        param_values->search_configuration.search_lang     = NAV_LANGUAGE_ENGLISH;
        param_values->search_configuration.set_status      = NAV_TRUE;
        
        parambag_status = Test_NAVMS_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = (NAV_USHORT)TEST_NAVMS_SRCH_MAX_RSLTS;
        srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;

        navigator_status = Test_NAVMS_SrchReqContent(param_bag, &session_handle, &srch_data);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        ret_status = OK;
        
    }while(0);

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, session_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_202_SrchForDiffConfiguration
*
*  Description     : Testcase to initiate Navigator Search for different types
*                    of search configurations
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag for Navigator search
*                    3)Create search session and start navigator search
*                    4)Finally destroy all handles                    
*
*                  [PASS Criteria] : Test_NAVMS_SrchReqContent() shall return
*                                    status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_202_SrchForDiffConfiguration(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;
    TEST_NAVMS_SRCH_REQT        srch_data        = {{0}};
    NAV_UBYTE                   indx  = testcase_id % NAVMS_TESTCASE_202;

    TEST_NAVMS_SEARCH_CONFIG search_config[] =   
    {
        /**** Testcase-ID ******//*INDX*/ /*********//******** OBJECT-ID *****************//***********MAX RESULTS***********//*TIMEOUT*//******SRCH-LANG******/

        /* NAVMS_TESTCASE_202 *//* 00 */ {NAV_FALSE, (NAV_UBYTE *)TEST_NAVMS_AUDIO_ID,      (NAV_ULONG)TEST_NAVMS_SRCH_MAX_RSLTS, 0, NAV_LANGUAGE_ENGLISH},
        /* NAVMS_TESTCASE_203 *//* 01 */ {NAV_FALSE, (NAV_UBYTE *)"CORE_DROID",             (NAV_ULONG)TEST_NAVMS_SRCH_MAX_RSLTS, 0, NAV_LANGUAGE_ENGLISH},
        /* NAVMS_TESTCASE_204 *//* 02 */ {NAV_FALSE, (NAV_UBYTE *)"",                       (NAV_ULONG)TEST_NAVMS_SRCH_MAX_RSLTS, 0, NAV_LANGUAGE_ENGLISH},
        /* NAVMS_TESTCASE_205 *//* 03 */ {NAV_FALSE, (NAV_UBYTE *)TEST_NAVMS_SRCH_CONT_ID,               0,                       0, NAV_LANGUAGE_ENGLISH},
        /* NAVMS_TESTCASE_206 *//* 04 */ {NAV_FALSE, (NAV_UBYTE *)TEST_NAVMS_SRCH_CONT_ID,               1,                       0, NAV_LANGUAGE_ENGLISH},
        /* NAVMS_TESTCASE_207 *//* 05 */ {NAV_FALSE, (NAV_UBYTE *)TEST_NAVMS_SRCH_CONT_ID,  (NAV_ULONG)TEST_NAVMS_SRCH_MAX_RSLTS, 5, NAV_LANGUAGE_ENGLISH},
        /* NAVMS_TESTCASE_208 *//* 06 */ {NAV_FALSE, (NAV_UBYTE *)TEST_NAVMS_SRCH_CONT_ID,  (NAV_ULONG)TEST_NAVMS_SRCH_MAX_RSLTS, 0, NAV_LANGUAGE_INVALID},
        /* NAVMS_TESTCASE_209 *//* 07 */ {NAV_FALSE, (NAV_UBYTE *)TEST_NAVMS_SRCH_CONT_ID,  (NAV_ULONG)TEST_NAVMS_SRCH_MAX_RSLTS, 0, NAV_LANGUAGE_HEBREW},
        /* NAVMS_TESTCASE_210 *//* 08 */ {NAV_FALSE, (NAV_UBYTE *)TEST_NAVMS_SRCH_CONT_ID,  (NAV_ULONG)TEST_NAVMS_SRCH_MAX_RSLTS, 0, (NAV_LANGUAGE)TEST_NAVMS_SRCH_INVALID_VALUE},
    };

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMS_202_SrchForDiffConfiguration", 
        "ENTRY, Indx:[%u], Obj_id:[%s], Max_results:[%u], Timeout:[%u], Srch_lang:[%u]",
        indx, search_config[indx].object_id, search_config[indx].max_results_req, 
        search_config[indx].time_out_limit, search_config[indx].search_lang));

    do
    {
        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_202_SrchForDiffConfiguration",
                "!!!!! NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        memcpy(&param_values->search_configuration, &search_config[indx], sizeof(TEST_NAVMS_SEARCH_CONFIG));
        
        param_values->device_info.set_status         = NAV_TRUE;
        param_values->filter_criteria.set_status     = NAV_TRUE;
        param_values->search_criteria.set_status     = NAV_TRUE;
        param_values->sort_criteria.set_status       = NAV_TRUE;
        param_values->navigator_type.set_status      = NAV_TRUE;
        param_values->set_language.set_status        = NAV_TRUE;
        param_values->reqd_asset_type.set_status     = NAV_TRUE;
    
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }
        
        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        param_values->search_configuration.set_status = NAV_TRUE;
        
        parambag_status = Test_NAVMS_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = (NAV_USHORT)TEST_NAVMS_SRCH_MAX_RSLTS;
        srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;

        switch(testcase_id)
        {
            case NAVMS_TESTCASE_203:
            case NAVMS_TESTCASE_204:
            case NAVMS_TESTCASE_208:
            {
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;
            }
            break;

            case NAVMS_TESTCASE_202:
            {
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_EMPTY;
            }
            break;  

            default:
            {
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;
            }
            break;
        }

        navigator_status = Test_NAVMS_SrchReqContent(param_bag, &session_handle, &srch_data);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        ret_status = OK;
        
    }while(0);

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, session_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_211_SrchForDiffFilterCriteria
*
*  Description     : Testcase to start Navigator Search for different types of
*                    filter criteria
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set different filter criteria values
*                    3)Set parameters to parambag
*                    4)Create search session and start navigator search
*                    5)Finally destroy all handles                   
*
*                  [PASS Criteria] : Test_NAVMS_SrchReqContent()
*                                    shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_211_SrchForDiffFilterCriteria(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    TEST_NAVMS_SRCH_REQT        srch_data        = {{0}};
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMS_211_SrchForDiffFilterCriteria", 
        "ENTRY, Tc-id=[%u]", testcase_id));

    do
    {
        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_211_SrchForDiffFilterCriteria", "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_FALSE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;

        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }

        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        parambag_status = Test_NAVMS_SrchGetFilterCriteriaParams(param_values, 
                                                                 testcase_id);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        param_values->filter_criteria.set_status = NAV_TRUE;
        
        parambag_status = Test_NAVMS_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = (NAV_USHORT)TEST_NAVMS_SRCH_MAX_RSLTS;
        srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;

/*        if((testcase_id == NAVMS_TESTCASE_220) || (testcase_id == NAVMS_TESTCASE_222))
        {
            srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;
        }
        else*/
        {
            srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;
        }

        navigator_status = Test_NAVMS_SrchReqContent(param_bag, &session_handle, &srch_data);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        ret_status = OK;
        
    }while(0);

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, session_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_224_SrchForDiffSortCriteria
*
*  Description     : Testcase to start Navigator search by set different type 
*                    of sort criteria
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set different sort criteria values
*                    3)Set parameters to parambag
*                    4)Create search session and start navigator search
*                    5)Finally destroy all handles                 
*
*                  [PASS Criteria] : Test_NAVMS_SrchReqContent()
*                                    shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_224_SrchForDiffSortCriteria(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    TEST_NAVMS_SRCH_REQT        srch_data        = {{0}};
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMS_224_SrchForDiffSortCriteria",
        "ENTRY, Tc-id=[%u]", testcase_id));

    do
    {
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }

        param_values = NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_224_SrchForDiffSortCriteria", 
                "!!!!!!NAV_PORT_malloc() Failed for 'param_values'"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_FALSE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;

        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }
        
        parambag_status = Test_NAVMS_SrchGetSortCriteriaParams(param_values, testcase_id, &srch_data);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }
        
        param_values->sort_criteria.set_status = NAV_TRUE;
        
        parambag_status = Test_NAVMS_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        navigator_status = Test_NAVMS_SrchReqContent(param_bag, &session_handle, &srch_data);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        ret_status = OK;

    }while(0);

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, session_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_230_SrchForDiffSearchCriteria
*
*  Description     : Testcase to start Navigator search for different search 
*                    criteria params
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set different search criteria values
*                    3)Set parameters to parambag
*                    4)Create search session and start navigator search
*                    5)Finally destroy all handles 
*
*                  [PASS Criteria] : Test_NAVMS_SrchReqContent() shall return
*                                    status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_230_SrchForDiffSearchCriteria(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    TEST_NAVMS_SRCH_REQT        srch_data        = {{0}};
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMS_230_SrchForDiffSearchCriteria", 
        "ENTRY, Tc-id=[%u]", testcase_id));

    do
    {
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }

        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_230_SrchForDiffSearchCriteria",
                "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_FALSE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;

        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }
        
        parambag_status = Test_NAVMS_SrchGetSerchCriteriaParams(param_values, testcase_id, &srch_data);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        param_values->search_criteria.set_status = NAV_TRUE;
        
        parambag_status = Test_NAVMS_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        navigator_status = Test_NAVMS_SrchReqContent(param_bag, &session_handle, &srch_data);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        ret_status = OK;

    }while(0);

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, session_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_235_SrchForDiffTypeOfDev
*
*  Description     : Testcase to initaite Navigator search for different type
*                    of devices
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set different type of devices
*                    3)Set parameters to parambag
*                    4)Create search session and start navigator search
*                    5)Finally destroy all handles 
*
*                  [PASS Criteria] : Test_NAVMRDVR_SrchReqContent() shall return
*                                    status as NAV_STATUS_NOT_OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_235_SrchForDiffTypeOfDev(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    TEST_NAVMS_SRCH_REQT        srch_data        = {{0}};
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMS_235_SrchForDiffTypeOfDev", 
        "ENTRY, Testcase_id=[%u]", testcase_id));

    do
    {
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }

        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_230_SrchForDiffSearchCriteria",
                "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_FALSE;
        param_values->set_language.set_status         = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;
        
        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        if(testcase_id == NAVMS_TESTCASE_235)
        {
            param_values->navigator_type.type_of_dev = DLNA_DMS;
        }

        if(testcase_id == NAVMS_TESTCASE_236)
        {
            param_values->navigator_type.type_of_dev = (NAV_USHORT)TEST_NAVMS_SRCH_INVALID_VALUE;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
            "NAVMS_235_SrchForDiffTypeOfDev", 
            "ENTRY, TcId=[%u], Type+Of+Device=[%u]",
            testcase_id, param_values->navigator_type.type_of_dev));
        
        param_values->navigator_type.set_status = NAV_TRUE;
        
        parambag_status = Test_NAVMS_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        navigator_status = Test_NAVMS_SrchReqContent(param_bag, &session_handle, &srch_data);
        if(NAV_STATUS_NOT_OK != navigator_status)
        {
            break;
        }

        ret_status = OK;
        
    }while(0);

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, session_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_237_SrchForOtherReqLang
*
*  Description     : Testcase to initaite Navigator search by passing different 
*                    search languages
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set different search languages
*                    3)Set parameters to parambag
*                    4)Create search session and start navigator search
*                    5)Finally destroy all handles                    
*
*                  [PASS Criteria] : Test_NAVMS_SrchReqContent() shall return
*                                    status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_237_SrchForOtherReqLang(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMS_SRCH_REQT        srch_data        = {{0}};
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMS_237_SrchForOtherReqLang",
        "ENTRY, Testcase_id=[%u]", testcase_id));

    do
    {
        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_237_SrchForOtherReqLang", "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_FALSE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;
        
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }
        
        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        if(testcase_id == NAVMS_TESTCASE_237)
        {
            strcpy((char *)param_values->set_language.language, (char *)"heb");
        }

        if(testcase_id == NAVMS_TESTCASE_238)
        {
            strcpy((char *)param_values->set_language.language, (char *)"");
        }

        if(testcase_id == NAVMS_TESTCASE_239)
        {
            strcpy((char *)param_values->set_language.language, (char *)"**");
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
            "NAVMS_237_SrchForOtherReqLang",
            "ENTRY, Testcase_id=[%u], ReqLang=[%s]",
            testcase_id, param_values->set_language.language));

        param_values->set_language.set_status = NAV_TRUE;
        
        parambag_status = Test_NAVMS_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = (NAV_USHORT)TEST_NAVMS_SRCH_MAX_RSLTS;
        srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;

        navigator_status = Test_NAVMS_SrchReqContent(param_bag, &session_handle, &srch_data);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        ret_status = OK;
        
    }while(0);

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, session_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_240_SrchForDiffAssetTypes
*
*  Description     : Testcase to start Navigator Search for different asset types
*                    filter criteria
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set different Asset Type values
*                    3)Set parameters to parambag
*                    4)Create search session and start navigator search
*                    5)Finally destroy all handles                   
*
*                  [PASS Criteria] : Test_NAVMS_SrchReqContent()
*                                    shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_240_SrchForDiffAssetTypes(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    TEST_NAVMS_SRCH_REQT        srch_data        = {{0}};
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMS_240_SrchForDiffAssetTypes", 
        "ENTRY, Tc-id=[%u]", testcase_id));

    do
    {
        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_240_SrchForDiffAssetTypes",
                "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_FALSE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;
        
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }

        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }
        
        parambag_status = Test_NAVMS_SrchGetAssetTypeParams(param_values, testcase_id, &srch_data);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        param_values->reqd_asset_type.set_status = NAV_TRUE;

        parambag_status = Test_NAVMS_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        navigator_status = Test_NAVMS_SrchReqContent(param_bag, &session_handle, &srch_data);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        ret_status = OK;

    }while(0);

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, session_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_249_SrchMultipleTimeBySameHndl
*
*  Description     : Testcase to start Nav search multiple times on same session
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create search session
*                    4)start navigator search multiple times for same handle
*                    5)Finally destroy all handles 
*                    
*                  [PASS Criteria] : Resp count should be equal to TEST_NAVMS_SRCH_MAX_RSLTS
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_249_SrchMultipleTimeBySameHndl()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_USHORT                  lp_cnt           = 0;
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;
    TEST_NAVMS_SRCH_REQT        srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMS_249_SrchMultipleTimeBySameHndl", "ENTRY"));

    do
    {
        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_249_SrchMultipleTimeBySameHndl",
                "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;
        
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }
        
        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }
        
        parambag_status = Test_NAVMS_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMS_249_SrchMultipleTimeBySameHndl", 
            "NAVIGATOR_API_CreateSearchSession() Called"));
        
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                             param_bag, 
                                                             Test_NAVMS_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_249_SrchMultipleTimeBySameHndl", 
                "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        srch_data.usr_ctx.api_type               = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.ntfy_type              = NAV_SEARCH_OK;
        srch_data.usr_ctx.srch_handle            = session_handle;
        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = TEST_NAVMS_SRCH_MAX_RSLTS;
        srch_data.search_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);
        srch_data.search_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);

        if(NULL == srch_data.search_request.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_249_SrchMultipleTimeBySameHndl",
                "!!!!!NULL browse_request.application_mem.allocated_memory"));
            break;
        }

        for(lp_cnt = 0; lp_cnt < NAV_MAX_SEARCH_SESSIONS; lp_cnt++)
        {
            memset(srch_data.search_request.application_mem.allocated_memory, 0x00, (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count));

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_249_SrchMultipleTimeBySameHndl",
                "NAVIGATOR_API_Search() Called for %u time for the same handl [%u]",
                lp_cnt, session_handle));

            navigator_status = NAVIGATOR_API_Search(session_handle, param_bag,
                                                    &srch_data.search_request,
                                                    (NAV_USER_COOKIE)&srch_data.usr_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "NAVMS_249_SrchMultipleTimeBySameHndl", 
                    "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMS_SRCH_TIMEOUT);
            OSTimeDly(50);

            if((NAV_STATUS_OK    != f_test_navms_srch_cb_status) || 
               (TEST_NAVMS_SRCH_MAX_RSLTS != f_test_navms_srch_response.number_returned))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMS_249_SrchMultipleTimeBySameHndl",
                    "!!!!! Callback status (or) number_returned is failed, cb_status:%u, number_returned==>Exp:%u,Act:%u",
                    f_test_navms_srch_cb_status,
                    (USHORT)TEST_NAVMS_SRCH_MAX_RSLTS,
                    f_test_navms_srch_response.number_returned));
                ret_status = NOT_OK;
                break;
            }

            f_test_navms_srch_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navms_srch_response, 0, sizeof(NAV_SEARCH_RESPONSE));
            ret_status = OK;
        }
        
    }while(0);

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, session_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != srch_data.search_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(srch_data.search_request.application_mem.allocated_memory);
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_250_SrchByDiffReqForSameHndl
*
*  Description     : To start Nav search multiple times on same session with
*                    various serach requests
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create search session
*                    4)start navigator search multiple times for same handle
*                      by set different search request on each time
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
STATUS NAVMS_250_SrchByDiffReqForSameHndl()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_USHORT                  lp_cnt           = 0;
    NAV_ULONG                   exp_cnt          = 0;
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;
    TEST_NAVMS_SRCH_REQT        srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMS_250_SrchByDiffReqForSameHndl", "ENTRY"));

    do
    {
        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_250_SrchByDiffReqForSameHndl",
                "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;
        
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }
        
        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }
        
        parambag_status = Test_NAVMS_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMS_250_SrchByDiffReqForSameHndl", 
            "NAVIGATOR_API_CreateSearchSession() Called"));
        
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                             param_bag, 
                                                             Test_NAVMS_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_250_SrchByDiffReqForSameHndl", 
                "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        for(lp_cnt = 0; lp_cnt < NAV_MAX_SEARCH_SESSIONS; lp_cnt++)
        {
            if(lp_cnt == 0)
            {
                srch_data.search_request.starting_index  = 0;
                srch_data.search_request.requested_count = TEST_NAVMS_SRCH_MAX_RSLTS;
                srch_data.search_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);
                srch_data.search_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);
                
                exp_cnt = TEST_NAVMS_SRCH_MAX_RSLTS;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;
            }

            if(lp_cnt == 1)
            {
                srch_data.search_request.starting_index  = 2;
                srch_data.search_request.requested_count = 2;
                srch_data.search_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);
                srch_data.search_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);

                exp_cnt = 2;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;
            }

            if(lp_cnt == 2)
            {
                srch_data.search_request.starting_index  = 0;
                srch_data.search_request.requested_count = 0;
                srch_data.search_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * TEST_NAVMS_SRCH_TOTAL_CNT);
                srch_data.search_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * TEST_NAVMS_SRCH_TOTAL_CNT);

                exp_cnt = 0;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_EMPTY;
            }

            srch_data.usr_ctx.api_type               = NAV_API_TYPE_SEARCH;
            srch_data.usr_ctx.srch_handle            = session_handle;

            if(NULL == srch_data.search_request.application_mem.allocated_memory)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMS_250_SrchByDiffReqForSameHndl",
                    "!!!!!NULL browse_request.application_mem.allocated_memory"));
                break;
            }

            memset(srch_data.search_request.application_mem.allocated_memory, 0x00, srch_data.search_request.application_mem.allocate_size);
            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_250_SrchByDiffReqForSameHndl",
                "NAVIGATOR_API_Search() Called for %u time for the same handl",
                lp_cnt));

            navigator_status = NAVIGATOR_API_Search(session_handle, param_bag,
                                                    &srch_data.search_request,
                                                    (NAV_USER_COOKIE)&srch_data.usr_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "NAVMS_250_SrchByDiffReqForSameHndl", 
                    "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMS_SRCH_TIMEOUT);
            OSTimeDly(50);

            if((NAV_STATUS_OK    != f_test_navms_srch_cb_status) ||
               (exp_cnt          != f_test_navms_srch_response.number_returned))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMS_250_SrchByDiffReqForSameHndl",
                    "!!!!! Callback status (or) number_returned is failed, cb_status:%u, number_returned==>Exp:%u,Act:%u",
                    f_test_navms_srch_cb_status,
                    (USHORT)exp_cnt,
                    f_test_navms_srch_response.number_returned));
                ret_status = NOT_OK;
                break;
            }

            if(NULL != srch_data.search_request.application_mem.allocated_memory)
            {
                NAV_PORT_free(srch_data.search_request.application_mem.allocated_memory);
            }

            ret_status = OK;
            f_test_navms_srch_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navms_srch_response, 0, sizeof(NAV_SEARCH_RESPONSE));
        }
        
    }while(0);

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, session_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != srch_data.search_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(srch_data.search_request.application_mem.allocated_memory);
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_251_SrchByDiffFilterForSameHndl
*
*  Description     : To start search multiple times on same session with different
*                    filters
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create search session
*                    4)start navigator search multiple times for same handle
*                      by set different filter criteria on each time
*                    5)Finally destroy all handles                   
*
*                  [PASS Criteria] : Search call back status should be
*                                    NAV_STATUS_OK
*
*  Parameters      : [IN] None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_251_SrchByDiffFilterForSameHndl()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag[4]     = {PARAMBAG_INVALID_HANDLE};
    NAV_USHORT                  lp_cnt           = 0;
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;
    TEST_NAVMS_SRCH_REQT        srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMS_251_SrchByDiffFilterForSameHndl", "ENTRY"));

    do
    {
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }

        param_values = NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG) * 4);
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_251_SrchByDiffFilterForSameHndl", 
                "!!!!!!NAV_PORT_malloc() Failed for 'param_values'"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG) * 4);

        /* Filter type for channel-id for the first search */
        param_values[0].filter_criteria.no_of_values   = 1;
        param_values[0].filter_criteria.filter_type[0] = NAV_FILTER_PARENT_ID;
        
        /* Filter type for program-id for the 2 time search by same hndl */
        param_values[1].filter_criteria.no_of_values   = 1;
        param_values[1].filter_criteria.filter_type[0] = NAV_FILTER_GENRE;

        /* Filter type for both channel-id & program-id for the 3rd
         * time search by same hndl */
        param_values[2].filter_criteria.no_of_values   = 2;
        param_values[2].filter_criteria.filter_type[0] = NAV_FILTER_CLASS;
        param_values[2].filter_criteria.filter_type[1] = NAV_FILTER_RESTRICTED;

        /* Invalid Filter type for the 4th search by same hndl */
        param_values[3].filter_criteria.no_of_values   = 1;
        param_values[3].filter_criteria.filter_type[0] = (NAV_PARAM_FILTER_TYPE)TEST_NAVMS_SRCH_INVALID_VALUE;

        for(lp_cnt = 0; lp_cnt < 4; lp_cnt++)
        {
            param_values[lp_cnt].search_configuration.set_status = NAV_TRUE;
            param_values[lp_cnt].device_info.set_status          = NAV_TRUE;
            param_values[lp_cnt].filter_criteria.set_status      = NAV_FALSE;
            param_values[lp_cnt].search_criteria.set_status      = NAV_TRUE;
            param_values[lp_cnt].sort_criteria.set_status        = NAV_TRUE;
            param_values[lp_cnt].navigator_type.set_status       = NAV_TRUE;
            param_values[lp_cnt].set_language.set_status         = NAV_TRUE;
            param_values[lp_cnt].reqd_asset_type.set_status      = NAV_TRUE;
            
            parambag_status = Test_NAVMS_SrchGetDefaultParamValues(&param_values[lp_cnt]);
            if(PARAMBAG_STATUS_OK != parambag_status)
            {
                break;
            }

            param_values[lp_cnt].filter_criteria.set_status = NAV_TRUE;
            
            parambag_status = Test_NAVMS_SrchSetParambag(&param_bag[lp_cnt], &param_values[lp_cnt]);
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
            "NAVMS_251_SrchByDiffFilterForSameHndl", 
            "NAVIGATOR_API_CreateSearchSession() Called"));
    
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                             param_bag[0], 
                                                             Test_NAVMS_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_251_SrchByDiffFilterForSameHndl", 
                "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        srch_data.usr_ctx.api_type               = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.srch_handle            = session_handle;
        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = TEST_NAVMS_SRCH_MAX_RSLTS;
        srch_data.search_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);
        srch_data.search_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);

        if(NULL == srch_data.search_request.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_251_SrchByDiffFilterForSameHndl",
                "!!!!!NULL browse_request.application_mem.allocated_memory"));
            break;
        }

        memset(srch_data.search_request.application_mem.allocated_memory, 0x00, 
               (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count));

        for(lp_cnt = 0; lp_cnt < 4; lp_cnt++)
        {
            /*if(lp_cnt == 3)
            {
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;
            }
            else*/
            {
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;
            }

            memset(srch_data.search_request.application_mem.allocated_memory, 0, (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count));
            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_251_SrchByDiffFilterForSameHndl",
                "NAVIGATOR_API_Search() Called for %u time for the same handl",
                lp_cnt));

            navigator_status = NAVIGATOR_API_Search(session_handle, param_bag[lp_cnt],
                                                    &srch_data.search_request,
                                                    (NAV_USER_COOKIE)&srch_data.usr_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "NAVMS_251_SrchByDiffFilterForSameHndl", 
                    "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMS_SRCH_TIMEOUT);
            OSTimeDly(50);

            if(NAV_STATUS_OK != f_test_navms_srch_cb_status)
            {
                ret_status = NOT_OK;
                break;
            }

            Test_NAVMS_SrchTestcaseValidation();
            ret_status = OK;
            
            f_test_navms_srch_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navms_srch_response, 0, sizeof(NAV_SEARCH_RESPONSE));
        }
        
    }while(0);

    for(lp_cnt = 0; lp_cnt < 4; lp_cnt++)
    {
        if(OK != Test_NAVMS_SrchDestroyHandles(param_bag[lp_cnt], NAV_INVALID_HANDLE))
        {
            ret_status = NOT_OK;
        }
    }

    if(OK != Test_NAVMS_SrchDestroyHandles(PARAMBAG_INVALID_HANDLE, session_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    if(NULL != srch_data.search_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(srch_data.search_request.application_mem.allocated_memory);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_252_SrchByDiffSortCriteriaForSameHndl
*
*  Description     : To start search multiple times on same session with different
*                    Sort-Criteria
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create search session
*                    4)start navigator search multiple times for same handle
*                      by set different Sort-Criteria on each time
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
STATUS NAVMS_252_SrchByDiffSortCriteriaForSameHndl()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag[4]     = {PARAMBAG_INVALID_HANDLE};
    NAV_USHORT                  lp_cnt           = 0;
    NAV_USHORT                  exp_cnt          = 0;
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;
    TEST_NAVMS_SRCH_REQT        srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMS_252_SrchByDiffSortCriteriaForSameHndl", "ENTRY"));

    do
    {
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }

        param_values = NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG) * 4);
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_252_SrchByDiffSortCriteriaForSameHndl", 
                "!!!!!!NAV_PORT_malloc() Failed for 'param_values'"));
            break;
        }

        memset(param_values, 0, sizeof(TEST_NAVMS_SRCH_PARAMBAG) * 4);

        param_values[0].sort_criteria.no_of_values  = 1;
        param_values[0].sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
        param_values[0].sort_criteria.sort_order[0] = NAV_SORT_ASCENDING;

        param_values[1].sort_criteria.no_of_values  = 1;
        param_values[1].sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
        param_values[1].sort_criteria.sort_order[0] = NAV_SORT_DESCENDING;

        param_values[2].sort_criteria.no_of_values  = 1;
        param_values[2].sort_criteria.sort_by[0]    = NAV_SORT_NONE;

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
            param_values[lp_cnt].reqd_asset_type.set_status      = NAV_TRUE;

            parambag_status = Test_NAVMS_SrchGetDefaultParamValues(&param_values[lp_cnt]);
            if(PARAMBAG_STATUS_OK != parambag_status)
            {
                break;
            }

            param_values[lp_cnt].sort_criteria.set_status = NAV_TRUE;
            
            parambag_status = Test_NAVMS_SrchSetParambag(&param_bag[lp_cnt], &param_values[lp_cnt]);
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
            "NAVMS_252_SrchByDiffSortCriteriaForSameHndl", 
            "NAVIGATOR_API_CreateSearchSession() Called"));
    
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                             param_bag[0], 
                                                             Test_NAVMS_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_252_SrchByDiffSortCriteriaForSameHndl", 
                "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        srch_data.usr_ctx.api_type               = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.srch_handle            = session_handle;
        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = TEST_NAVMS_SRCH_MAX_RSLTS;
        srch_data.search_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);
        srch_data.search_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);

        if(NULL == srch_data.search_request.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_252_SrchByDiffSortCriteriaForSameHndl",
                "!!!!!NULL browse_request.application_mem.allocated_memory"));
            break;
        }

        memset(srch_data.search_request.application_mem.allocated_memory, 0x00, 
               (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count));

        for(lp_cnt = 0; lp_cnt < 4; lp_cnt++)
        {
            /*if(lp_cnt == 3)
            {
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;
                exp_cnt = 0;
            }
            else*/
            {
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;
                exp_cnt = (NAV_USHORT)TEST_NAVMS_SRCH_MAX_RSLTS;
            }

            memset(srch_data.search_request.application_mem.allocated_memory, 0, (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count));

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_252_SrchByDiffSortCriteriaForSameHndl",
                "NAVIGATOR_API_Search() Called for %u time for the same handl",
                lp_cnt));

            navigator_status = NAVIGATOR_API_Search(session_handle, param_bag[lp_cnt],
                                                    &srch_data.search_request,
                                                    (NAV_USER_COOKIE)&srch_data.usr_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "NAVMS_252_SrchByDiffSortCriteriaForSameHndl", 
                    "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMS_SRCH_TIMEOUT);
            OSTimeDly(50);

            if((NAV_STATUS_OK    != f_test_navms_srch_cb_status) || 
               (exp_cnt          != f_test_navms_srch_response.number_returned))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMS_252_SrchByDiffSortCriteriaForSameHndl",
                    "!!!!! Callback status (or) number_returned is failed, cb_status:%u, number_returned==>Exp:%u,Act:%u",
                    f_test_navms_srch_cb_status,
                    (USHORT)exp_cnt,
                    f_test_navms_srch_response.number_returned));
                ret_status = NOT_OK;
                break;
            }

            Test_NAVMS_SrchTestcaseValidation();

            ret_status = OK;
            f_test_navms_srch_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navms_srch_response, 0, sizeof(NAV_SEARCH_RESPONSE));
        }
        
    }while(0);

    for(lp_cnt = 0; lp_cnt < 4; lp_cnt++)
    {
        if(OK != Test_NAVMS_SrchDestroyHandles(param_bag[lp_cnt], NAV_INVALID_HANDLE))
        {
            ret_status = NOT_OK;
        }
    }

    if(OK != Test_NAVMS_SrchDestroyHandles(PARAMBAG_INVALID_HANDLE, session_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    if(NULL != srch_data.search_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(srch_data.search_request.application_mem.allocated_memory);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_253_SrchInMultipleSessions
*
*  Description     : Testcase to start Navigator search in multiple sessions
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create TEST_NAVMRDVR_MAX_SESSIONS search sessions
*                    4)start navigator search for TEST_NAVMRDVR_MAX_SESSIONS
*                      times for the same set of values
*                    5)Finally destroy all session handles                   
*
*                  [PASS Criteria] : Response count should be equal to
*                                    TEST_NAVMRDVR_SRCH_MAX_RSLTS
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_253_SrchInMultipleSessions()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        session_handle[TEST_NAVMS_MAX_SESSIONS] = {NAV_INVALID_HANDLE};
    NAV_UBYTE                   lp_cnt           = 0;
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;
    TEST_NAVMS_SRCH_REQT        srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_253_SrchInMultipleSessions", "Entry"));

    do
    {
        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_253_SrchInMultipleSessions",
                "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;
        
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }

        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        parambag_status = Test_NAVMS_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        for(lp_cnt = 0; lp_cnt < TEST_NAVMS_MAX_SESSIONS; lp_cnt++)
        {
            /* Create Search session */
            navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle[lp_cnt], 
                                                                 param_bag, 
                                                                 Test_NAVMS_SrchCallBack);
            if(navigator_status != NAV_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_253_SrchInMultipleSessions",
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
        srch_data.search_request.requested_count = TEST_NAVMS_SRCH_MAX_RSLTS;
        srch_data.search_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);
        srch_data.search_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);

        if(NULL == srch_data.search_request.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_253_SrchInMultipleSessions",
                "!!!!!NULL browse_request.application_mem.allocated_memory"));
            break;
        }

        memset(srch_data.search_request.application_mem.allocated_memory, 0x00, 
               (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count));

        for(lp_cnt = 0; lp_cnt < TEST_NAVMS_MAX_SESSIONS; lp_cnt++)
        {
            srch_data.usr_ctx.srch_handle = session_handle[lp_cnt];
            memset(srch_data.search_request.application_mem.allocated_memory, 0, (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count));

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_253_SrchInMultipleSessions",
                "NAVIGATOR_API_Search() Called for %u session", lp_cnt));

            navigator_status = NAVIGATOR_API_Search(session_handle[lp_cnt], param_bag,
                                                    &srch_data.search_request,
                                                    (NAV_USER_COOKIE)&srch_data.usr_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "NAVMS_253_SrchInMultipleSessions", 
                    "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMS_SRCH_TIMEOUT);
            OSTimeDly(50);

            if((NAV_STATUS_OK    != f_test_navms_srch_cb_status) || 
               (TEST_NAVMS_SRCH_MAX_RSLTS != f_test_navms_srch_response.number_returned))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMS_253_SrchInMultipleSessions",
                    "!!!!! Callback status (or) number_returned is failed, cb_status:%u, number_returned==>Exp:%u,Act:%u",
                    f_test_navms_srch_cb_status,
                    (USHORT)TEST_NAVMS_SRCH_MAX_RSLTS,
                    f_test_navms_srch_response.number_returned));
                ret_status = NOT_OK;
                break;
            }

            ret_status = OK;
            Test_NAVMS_SrchTestcaseValidation();
            f_test_navms_srch_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navms_srch_response, 0, sizeof(NAV_SEARCH_RESPONSE));
        }
        
    }while(0);

    for(lp_cnt = 0; lp_cnt < TEST_NAVMS_MAX_SESSIONS; lp_cnt++)
    {
        if(OK != Test_NAVMS_SrchDestroyHandles(PARAMBAG_INVALID_HANDLE, session_handle[lp_cnt]))
        {
            ret_status = NOT_OK;
        }
    }

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, NAV_INVALID_HANDLE))
    {
        ret_status = NOT_OK;
    }

    if(NULL != srch_data.search_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(srch_data.search_request.application_mem.allocated_memory);
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_254_SrchByDiffParambagInMltpleSessions
*
*  Description     : Testcase to start Navigator search in multiple sessions by
*                    pass different parambag on each session
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create TEST_NAVMRDVR_MAX_SESSIONS search sessions
*                    4)start navigator search for TEST_NAVMRDVR_MAX_SESSIONS
*                      times by set different parambag on each session
*                    5)Finally destroy all session handles                   
*
*                  [PASS Criteria] : Response count should be equal to
*                                    TEST_NAVMRDVR_SRCH_MAX_RSLTS
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_254_SrchByDiffParambagInMltpleSessions()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag[TEST_NAVMS_MAX_SESSIONS]      = {PARAMBAG_INVALID_HANDLE};
    NAV_OPERATION_HANDLE        session_handle[TEST_NAVMS_MAX_SESSIONS] = {NAV_INVALID_HANDLE};
    NAV_UBYTE                   lp_cnt           = 0;
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;
    TEST_NAVMS_SRCH_REQT        srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_254_SrchByDiffParambagInMltpleSessions", "Entry"));

    do
    {
        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_254_SrchByDiffParambagInMltpleSessions",
                "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;
        
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }

        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        for(lp_cnt = 0; lp_cnt < TEST_NAVMS_MAX_SESSIONS; lp_cnt++)
        {
            parambag_status = Test_NAVMS_SrchSetParambag(&param_bag[lp_cnt], param_values);
            if(PARAMBAG_STATUS_OK != parambag_status)
            {
                break;
            }
        
            /* Create Search session */
            navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle[lp_cnt], 
                                                                 param_bag[lp_cnt], 
                                                                 Test_NAVMS_SrchCallBack);
            if(navigator_status != NAV_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_254_SrchByDiffParambagInMltpleSessions",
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
        srch_data.search_request.requested_count = TEST_NAVMS_SRCH_MAX_RSLTS;
        srch_data.search_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);
        srch_data.search_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);

        if(NULL == srch_data.search_request.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_254_SrchByDiffParambagInMltpleSessions",
                "!!!!!NULL browse_request.application_mem.allocated_memory"));
            break;
        }

        memset(srch_data.search_request.application_mem.allocated_memory, 0x00, 
               (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count));

        for(lp_cnt = 0; lp_cnt < TEST_NAVMS_MAX_SESSIONS; lp_cnt++)
        {
            srch_data.usr_ctx.srch_handle = session_handle[lp_cnt];
            memset(srch_data.search_request.application_mem.allocated_memory, 0, (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count));
            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_254_SrchByDiffParambagInMltpleSessions",
                "NAVIGATOR_API_Search() Called for %u session", lp_cnt));

            navigator_status = NAVIGATOR_API_Search(session_handle[lp_cnt], param_bag[lp_cnt],
                                                    &srch_data.search_request,
                                                    (NAV_USER_COOKIE)&srch_data.usr_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "NAVMS_254_SrchByDiffParambagInMltpleSessions", 
                    "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMS_SRCH_TIMEOUT);
            OSTimeDly(50);

            if((NAV_STATUS_OK    != f_test_navms_srch_cb_status) || 
               (TEST_NAVMS_SRCH_MAX_RSLTS != f_test_navms_srch_response.number_returned))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMS_254_SrchByDiffParambagInMltpleSessions",
                    "!!!!! Callback status (or) number_returned is failed, cb_status:%u, number_returned==>Exp:%u,Act:%u",
                    f_test_navms_srch_cb_status,
                    (USHORT)TEST_NAVMS_SRCH_MAX_RSLTS,
                    f_test_navms_srch_response.number_returned));
                ret_status = NOT_OK;
                break;
            }

            ret_status = OK;
            f_test_navms_srch_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navms_srch_response, 0, sizeof(NAV_SEARCH_RESPONSE));
        }
        
    }while(0);

    for(lp_cnt = 0; lp_cnt < TEST_NAVMS_MAX_SESSIONS; lp_cnt++)
    {
        if(OK != Test_NAVMS_SrchDestroyHandles(param_bag[lp_cnt], 
                                                  session_handle[lp_cnt]))
        {
            ret_status = NOT_OK;
        }
    }
    
    if(NULL != srch_data.search_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(srch_data.search_request.application_mem.allocated_memory);
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_255_SrchByDiffReqInEachSession
*
*  Description     : Testcase to start Navigator search in multiple sessions by
*                    pass different search-request on each session
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create TEST_NAVMRDVR_MAX_SESSIONS search sessions
*                    4)start navigator search for TEST_NAVMRDVR_MAX_SESSIONS
*                      times by set different search request on each session
*                    5)Finally destroy all session handles                   
*
*                  [PASS Criteria] : Response count should be equal to
*                                    TEST_NAVMRDVR_SRCH_MAX_RSLTS
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_255_SrchByDiffReqInEachSession()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = {PARAMBAG_INVALID_HANDLE};
    NAV_OPERATION_HANDLE        session_handle[TEST_NAVMS_MAX_SESSIONS] = {NAV_INVALID_HANDLE};
    NAV_UBYTE                   lp_cnt           = 0;
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;
    TEST_NAVMS_SRCH_REQT        srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_255_SrchByDiffReqInEachSession", "Entry"));

    do
    {
        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_255_SrchByDiffReqInEachSession",
                "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;
        
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }

        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        parambag_status = Test_NAVMS_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        for(lp_cnt = 0; lp_cnt < TEST_NAVMS_MAX_SESSIONS; lp_cnt++)
        {
            /* Create Search session */
            navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle[lp_cnt], 
                                                                 param_bag, 
                                                                 Test_NAVMS_SrchCallBack);
            if(navigator_status != NAV_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_255_SrchByDiffReqInEachSession",
                    "!!!!! NAVIGATOR_API_BrowseCreateSession() failed in the %u session, navigator_status:[%u]",
                    lp_cnt, navigator_status));
                break;
            }
        }

        if(navigator_status != NAV_STATUS_OK)
        {
            break;
        }

        for(lp_cnt = 0; lp_cnt < TEST_NAVMS_MAX_SESSIONS; lp_cnt++)
        {               
            if(lp_cnt == 2)
            {
                srch_data.usr_ctx.ntfy_type              = NAV_SEARCH_OK;
                srch_data.search_request.starting_index  = 0;
                srch_data.search_request.requested_count = TEST_NAVMS_SRCH_MAX_RSLTS;
                srch_data.search_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);
                srch_data.search_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);
            }

            if(lp_cnt == 0)
            {
                srch_data.usr_ctx.ntfy_type              = NAV_SEARCH_OK;
                srch_data.search_request.starting_index  = 2;
                srch_data.search_request.requested_count = 2;
                srch_data.search_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);
                srch_data.search_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);

            }

            if(lp_cnt == 1)
            {
                srch_data.usr_ctx.ntfy_type              = NAV_SEARCH_EMPTY;
                srch_data.search_request.starting_index  = 0;
                srch_data.search_request.requested_count = 0;
                srch_data.search_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * TEST_NAVMS_SRCH_TOTAL_CNT);
                srch_data.search_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * TEST_NAVMS_SRCH_TOTAL_CNT);
            }

            srch_data.usr_ctx.api_type               = NAV_API_TYPE_SEARCH;
            srch_data.usr_ctx.srch_handle            = session_handle[lp_cnt];

            if(NULL == srch_data.search_request.application_mem.allocated_memory)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMS_255_SrchByDiffReqInEachSession",
                    "!!!!!NULL browse_request.application_mem.allocated_memory"));
                break;
            }

            memset(srch_data.search_request.application_mem.allocated_memory, 0x00, srch_data.search_request.application_mem.allocate_size);
            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_255_SrchByDiffReqInEachSession",
                "NAVIGATOR_API_Search() Called for %u session", lp_cnt));

            navigator_status = NAVIGATOR_API_Search(session_handle[lp_cnt], param_bag,
                                                    &srch_data.search_request,
                                                    (NAV_USER_COOKIE)&srch_data.usr_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "NAVMS_255_SrchByDiffReqInEachSession", 
                    "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMS_SRCH_TIMEOUT);
            OSTimeDly(50);

            if((NAV_STATUS_OK    != f_test_navms_srch_cb_status) || 
               (srch_data.search_request.requested_count != f_test_navms_srch_response.number_returned))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMS_255_SrchByDiffReqInEachSession",
                    "!!!!! Callback status (or) number_returned is failed, cb_status:%u, number_returned==>Exp:%u,Act:%u",
                    f_test_navms_srch_cb_status,
                    (USHORT)TEST_NAVMS_SRCH_MAX_RSLTS,
                    f_test_navms_srch_response.number_returned));
                ret_status = NOT_OK;
                break;
            }

            if(NULL != srch_data.search_request.application_mem.allocated_memory)
            {
                NAV_PORT_free(srch_data.search_request.application_mem.allocated_memory);
            }

            ret_status = OK;
            f_test_navms_srch_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navms_srch_response, 0, sizeof(NAV_SEARCH_RESPONSE));
        }
        
    }while(0);

    for(lp_cnt = 0; lp_cnt < TEST_NAVMS_MAX_SESSIONS; lp_cnt++)
    {
        if(OK != Test_NAVMS_SrchDestroyHandles(PARAMBAG_INVALID_HANDLE, 
                                                  session_handle[lp_cnt]))
        {
            ret_status = NOT_OK;
        }
    }

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, NAV_INVALID_HANDLE))
    {
        ret_status = NOT_OK;
    }

    if(NULL != srch_data.search_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(srch_data.search_request.application_mem.allocated_memory);
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_256_SrchByDiffFiltersInEachSession
*
*  Description     : Testcase to start Navigator search in multiple sessions by
*                    pass different filters on each session
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create TEST_NAVMRDVR_MAX_SESSIONS search sessions
*                    4)Start navigator search for TEST_NAVMRDVR_MAX_SESSIONS
*                      times by set different filters on each session
*                    5)Finally destroy all session handles
*
*                  [PASS Criteria] : Callback status shall be NAV_STATUS_OK
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_256_SrchByDiffFiltersInEachSession()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle[TEST_NAVMS_MAX_SESSIONS] = {NAV_INVALID_HANDLE};
    PARAMBAG_PARAMETER_BAG      param_bag[TEST_NAVMS_MAX_SESSIONS]      = {PARAMBAG_INVALID_HANDLE};
    NAV_USHORT                  lp_cnt           = 0;
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;
    TEST_NAVMS_SRCH_REQT        srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMS_256_SrchByDiffFiltersInEachSession", "ENTRY"));

    do
    {
        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_256_SrchByDiffFiltersInEachSession",
                "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_FALSE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;
        
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }

        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        for(lp_cnt = 0; lp_cnt < TEST_NAVMS_MAX_SESSIONS; lp_cnt++)
        {
            if(lp_cnt == 0)
            {
                param_values->filter_criteria.no_of_values   = 1;
                param_values->filter_criteria.filter_type[0] = NAV_FILTER_PARENT_ID;
            }

            if(lp_cnt == 2)
            {
                param_values->filter_criteria.no_of_values = 1;
                param_values->filter_criteria.filter_type[0] = NAV_FILTER_ALL;
            }

            if(lp_cnt == 1)
            {
                param_values->filter_criteria.no_of_values = 2;
                param_values->filter_criteria.filter_type[0] = NAV_FILTER_GENRE;
                param_values->filter_criteria.filter_type[1] = NAV_FILTER_CLASS;
            }

            param_values->filter_criteria.set_status = NAV_TRUE;
            
            parambag_status = Test_NAVMS_SrchSetParambag(&param_bag[lp_cnt], param_values);
            if(PARAMBAG_STATUS_OK != parambag_status)
            {
                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_256_SrchByDiffFiltersInEachSession", 
                "NAVIGATOR_API_CreateSearchSession() Called"));
    
            navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle[lp_cnt], 
                                                                 param_bag[lp_cnt], 
                                                                 Test_NAVMS_SrchCallBack);
            if(NAV_STATUS_OK != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "NAVMS_256_SrchByDiffFiltersInEachSession", 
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
        srch_data.search_request.requested_count = TEST_NAVMS_SRCH_MAX_RSLTS;
        srch_data.search_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);
        srch_data.search_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);

        if(NULL == srch_data.search_request.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_256_SrchByDiffFiltersInEachSession",
                "!!!!!NULL browse_request.application_mem.allocated_memory"));
            break;
        }

        for(lp_cnt = 0; lp_cnt < TEST_NAVMS_MAX_SESSIONS; lp_cnt++)
        {
            memset(srch_data.search_request.application_mem.allocated_memory, 0x00, (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count));
            srch_data.usr_ctx.srch_handle = session_handle[lp_cnt];
            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_256_SrchByDiffFiltersInEachSession",
                "NAVIGATOR_API_Search() Called for %u time for the same handl :%u",
                lp_cnt, session_handle[lp_cnt]));

            navigator_status = NAVIGATOR_API_Search(session_handle[lp_cnt], param_bag[lp_cnt],
                                                    &srch_data.search_request,
                                                    (NAV_USER_COOKIE)&srch_data.usr_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "NAVMS_256_SrchByDiffFiltersInEachSession", 
                    "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMS_SRCH_TIMEOUT);
            OSTimeDly(50);

            if(NAV_STATUS_OK != f_test_navms_srch_cb_status)
            {
                ret_status = NOT_OK;
                break;
            }

            Test_NAVMS_SrchTestcaseValidation();

            ret_status = OK;
            
            f_test_navms_srch_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navms_srch_response, 0, sizeof(NAV_SEARCH_RESPONSE));
        }
        
    }while(0);

    for(lp_cnt = 0; lp_cnt < TEST_NAVMS_MAX_SESSIONS; lp_cnt++)
    {
        if(OK != Test_NAVMS_SrchDestroyHandles(param_bag[lp_cnt],
                                            session_handle[lp_cnt]))
        {
            ret_status = NOT_OK;
        }
    }

    if(NULL != srch_data.search_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(srch_data.search_request.application_mem.allocated_memory);
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_257_SrchByDiffSortCriteriaInEachSession
*
*  Description     : Testcase to start Navigator search in multiple sessions by
*                    pass different sort criteria in each session
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create TEST_NAVMRDVR_MAX_SESSIONS search sessions
*                    4)Start navigator search for TEST_NAVMRDVR_MAX_SESSIONS
*                      times by set different sort criteria on each session
*                    5)Finally destroy all session handles                 
*
*                  [PASS Criteria] : Response count should be equal to
*                                    TEST_NAVMRDVR_SRCH_MAX_RSLTS
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_257_SrchByDiffSortCriteriaInEachSession()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle[TEST_NAVMS_MAX_SESSIONS]= {NAV_INVALID_HANDLE};
    PARAMBAG_PARAMETER_BAG      param_bag[TEST_NAVMS_MAX_SESSIONS]     = {PARAMBAG_INVALID_HANDLE};
    NAV_USHORT                  lp_cnt           = 0;
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;
    TEST_NAVMS_SRCH_REQT        srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMS_257_SrchByDiffSortCriteriaInEachSession", "ENTRY"));

    do
    {
        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_257_SrchByDiffSortCriteriaInEachSession",
                "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_FALSE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;
        
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }

        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        for(lp_cnt = 0; lp_cnt < TEST_NAVMS_MAX_SESSIONS; lp_cnt++)
        {
            if(lp_cnt == 0)
            {
                param_values->sort_criteria.no_of_values  = 1;
                param_values->sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
                param_values->sort_criteria.sort_order[0] = NAV_SORT_ASCENDING;
            }

            if(lp_cnt == 1)
            {
                param_values->sort_criteria.no_of_values  = 1;
                param_values->sort_criteria.sort_by[0]    = NAV_SORT_TITLE;
                param_values->sort_criteria.sort_order[0] = NAV_SORT_DESCENDING;
            }

            if(lp_cnt == 2)
            {
                param_values->sort_criteria.no_of_values  = 1;
                param_values->sort_criteria.sort_by[0]    = NAV_SORT_NONE;
            }

            param_values->sort_criteria.set_status = NAV_TRUE;
            parambag_status = Test_NAVMS_SrchSetParambag(&param_bag[lp_cnt], param_values);
            if(PARAMBAG_STATUS_OK != parambag_status)
            {
                break;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_257_SrchByDiffSortCriteriaInEachSession", 
                "NAVIGATOR_API_CreateSearchSession() Called"));
    
            navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle[lp_cnt], 
                                                                 param_bag[lp_cnt], 
                                                                 Test_NAVMS_SrchCallBack);
            if(NAV_STATUS_OK != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "NAVMS_257_SrchByDiffSortCriteriaInEachSession", 
                    "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                    navigator_status));
                break;
            }
        }

        if((PARAMBAG_STATUS_OK != parambag_status) || (NAV_STATUS_OK != navigator_status))
        {
            break;
        }

        srch_data.usr_ctx.api_type               = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.ntfy_type              = NAV_SEARCH_OK;
        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = TEST_NAVMS_SRCH_MAX_RSLTS;
        srch_data.search_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);
        srch_data.search_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);

        if(NULL == srch_data.search_request.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_257_SrchByDiffSortCriteriaInEachSession",
                "!!!!!NULL browse_request.application_mem.allocated_memory"));
            break;
        }

        for(lp_cnt = 0; lp_cnt < TEST_NAVMS_MAX_SESSIONS; lp_cnt++)
        {
            memset(srch_data.search_request.application_mem.allocated_memory, 0x00, (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count));
            srch_data.usr_ctx.srch_handle = session_handle[lp_cnt];
            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_257_SrchByDiffSortCriteriaInEachSession",
                "NAVIGATOR_API_Search() Called for %u time for the same handl",
                lp_cnt));

            navigator_status = NAVIGATOR_API_Search(session_handle[lp_cnt],
                                                    param_bag[lp_cnt],
                                                    &srch_data.search_request,
                                                    (NAV_USER_COOKIE)&srch_data.usr_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "NAVMS_257_SrchByDiffSortCriteriaInEachSession", 
                    "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMS_SRCH_TIMEOUT);
            OSTimeDly(50);

            if((NAV_STATUS_OK    != f_test_navms_srch_cb_status) ||
               (TEST_NAVMS_SRCH_MAX_RSLTS != f_test_navms_srch_response.number_returned))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMS_257_SrchByDiffSortCriteriaInEachSession",
                    "!!!!! Callback status (or) RespHandle (or) number_returned is failed, cb_status:%u, number_returned==>Exp:%u,Act:%u",
                    f_test_navms_srch_cb_status,
                    (USHORT)TEST_NAVMS_SRCH_MAX_RSLTS,
                    f_test_navms_srch_response.number_returned));
                ret_status = NOT_OK;
                break;
            }

            ret_status = OK;

            Test_NAVMS_SrchTestcaseValidation();
            f_test_navms_srch_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navms_srch_response, 0, sizeof(NAV_SEARCH_RESPONSE));
        }
        
    }while(0);

    for(lp_cnt = 0; lp_cnt < TEST_NAVMS_MAX_SESSIONS; lp_cnt++)
    {
        if(OK != Test_NAVMS_SrchDestroyHandles(param_bag[lp_cnt], session_handle[lp_cnt]))
        {
            ret_status = NOT_OK;
        }
    }

    if(NULL != srch_data.search_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(srch_data.search_request.application_mem.allocated_memory);
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_258_SrchMoreThanMaxSessions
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
*                       return NAV_STATUS_NOT_OK after TEST_NAVMRDVR_MAX_SESSIONS
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_258_SrchMoreThanMaxSessions()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        session_handle[TEST_NAVMS_MAX_SESSIONS] = {NAV_INVALID_HANDLE};
    NAV_UBYTE                   indx             = 0;
    NAV_UBYTE                   del_count        = 0;
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_258_SrchMoreThanMaxSessions", "Entry"));
    
    do
    {
        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_258_SrchMoreThanMaxSessions",
                "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;
        
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }

        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        parambag_status = Test_NAVMS_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        for(indx = 0; indx <= TEST_NAVMS_MAX_SESSIONS; indx++)
        {
            /* Create Search session */
            navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle[indx], 
                                                                 param_bag, 
                                                                 Test_NAVMS_SrchCallBack);
            if(navigator_status == NAV_STATUS_OK)
            {
                del_count++;
            }
            else
            if((navigator_status == NAV_STATUS_NOT_OK) && 
               (indx             == TEST_NAVMS_MAX_SESSIONS))
            {
                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_258_SrchMoreThanMaxSessions",
                    "!!!!! NAVIGATOR_API_BrowseCreateSession() failed in the %u session, navigator_status:[%u]",
                    indx, navigator_status));
                break;
            }
        }

        for(indx = 0; indx < del_count; indx++)
        {
            if(OK != Test_NAVMS_SrchDestroyHandles(PARAMBAG_INVALID_HANDLE, session_handle[indx]))
            {
                ret_status = NOT_OK;
            }
        }
        
    }while(0);

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, NAV_INVALID_HANDLE))
    {
        ret_status = NOT_OK;
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_259_SrchForVariousReqt
*
*  Description     : Testcase to start Navigator search for various type
*                   (Valid / invalid) of search requests
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Pass various(Valid / invalid) search request
*                    4)Create search session and start navigator search
*                    5)check for the response count
*
*                  [PASS Criteria] : Response count should be equal to exp-count
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_259_SrchForVariousReqt(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_ULONG                   exp_cnt          = 0;
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;
    TEST_NAVMS_SRCH_REQT        srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMS_259_SrchForVariousReqt", "ENTRY"));

    do
    {
        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_259_SrchForVariousReqt",
                "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;        

        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }
        
        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }
        
        parambag_status = Test_NAVMS_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        switch(testcase_id)
        {
            case NAVMS_TESTCASE_259:
            {
                srch_data.search_request.starting_index  = 0;
                srch_data.search_request.requested_count = 0;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_EMPTY;
                exp_cnt = srch_data.search_request.requested_count;
            }
            break;

            case NAVMS_TESTCASE_260:
            {
                srch_data.search_request.starting_index  = 1;
                srch_data.search_request.requested_count = 0;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_EMPTY;
                exp_cnt = srch_data.search_request.requested_count;
            }
            break;

            case NAVMS_TESTCASE_261:
            {
                srch_data.search_request.starting_index  = 1;
                srch_data.search_request.requested_count = 1;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;
                exp_cnt = srch_data.search_request.requested_count;
            }
            break;

            case NAVMS_TESTCASE_262:
            {
                srch_data.search_request.starting_index  = 0;
                srch_data.search_request.requested_count = TEST_NAVMS_SRCH_MAX_RSLTS + TEST_NAVMS_SRCH_MAX_RSLTS;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;
            }
            break;

            case NAVMS_TESTCASE_263:
            {
                srch_data.search_request.starting_index  = TEST_NAVMS_SRCH_MAX_RSLTS;
                srch_data.search_request.requested_count = TEST_NAVMS_SRCH_MAX_RSLTS;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;
            }
            break;
        }

        navigator_status = Test_NAVMS_SrchReqContent(param_bag, &session_handle, &srch_data);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        if((NAVMS_TESTCASE_262 == testcase_id) || (NAVMS_TESTCASE_263 == testcase_id))
        {
            if(0 == f_test_navms_srch_response.number_returned)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMS_259_SrchForVariousReqt",
                    "!!!!!!number_returned in Callback is failed, Count:%u",
                    f_test_navms_srch_response.number_returned));
                break;
            }
        }
        else
        if(exp_cnt != f_test_navms_srch_response.number_returned)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_259_SrchForVariousReqt",
                "!!!!!!number_returned in Callback is failed, Exp:%u, Act:%u",
                exp_cnt, f_test_navms_srch_response.number_returned));
            break;
        }

        ret_status = OK;
        
    }while(0);

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, session_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_264_SrchByIncompleteParams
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
*                                   status
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_264_SrchByIncompleteParams(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_API_STATUS              exp_nav_status   = NAV_STATUS_ASYNC;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;
    TEST_NAVMS_SRCH_REQT        srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMS_264_SrchByIncompleteParams", "ENTRY"));

    do
    {
        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_264_SrchByIncompleteParams",
                "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;        

        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }

        switch(testcase_id)
        {
            case NAVMS_TESTCASE_264:
            {
                param_values->search_configuration.set_status = NAV_FALSE;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;
            }
            break;

            case NAVMS_TESTCASE_265:
            {
                param_values->device_info.set_status  = NAV_FALSE;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;
            }
            break;

            case NAVMS_TESTCASE_266:
            {
                param_values->filter_criteria.set_status = NAV_FALSE;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;
            }
            break;

            case NAVMS_TESTCASE_267:
            {
                param_values->reqd_asset_type.set_status = NAV_FALSE;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;
            }
            break;

            case NAVMS_TESTCASE_268:
            {
                param_values->search_criteria.set_status = NAV_FALSE;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;
            }
            break;

            case NAVMS_TESTCASE_269:
            {
                param_values->sort_criteria.set_status = NAV_FALSE;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;
            }
            break;

            case NAVMS_TESTCASE_270:
            {
                param_values->navigator_type.set_status = NAV_FALSE;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;
                exp_nav_status   = NAV_STATUS_NOT_OK;
            }
            break;

            case NAVMS_TESTCASE_271:
            {
                param_values->set_language.set_status = NAV_FALSE;
                srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
                srch_data.usr_ctx.ntfy_type = NAV_SEARCH_OK;
            }
            break;
        }

        
        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }
        
        parambag_status = Test_NAVMS_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMS_264_SrchByIncompleteParams",
            "NAVIGATOR_API_CreateSearchSession() Called"));
        
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                             param_bag, 
                                                             Test_NAVMS_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_264_SrchByIncompleteParams", 
                "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = 1;
        srch_data.search_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);
        srch_data.search_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);
        srch_data.usr_ctx.srch_handle = session_handle;

        if(NULL == srch_data.search_request.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_264_SrchByIncompleteParams",
                "!!!!!NULL browse_request.application_mem.allocated_memory"));
            break;
        }

        memset(srch_data.search_request.application_mem.allocated_memory, 0x00, (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count));

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMS_264_SrchByIncompleteParams",
            "NAVIGATOR_API_Search() Called"));
        
        navigator_status = NAVIGATOR_API_Search(session_handle, param_bag, 
                                                &srch_data.search_request, 
                                                (NAV_USER_COOKIE)&srch_data.usr_ctx);
        if(NAV_STATUS_ASYNC == navigator_status)
        {
            CoreDroidSemPend(TEST_NAVMS_SRCH_TIMEOUT);
            OSTimeDly(50);
        }

        if(exp_nav_status != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_264_SrchByIncompleteParams",
                "!!!!! NAVIGATOR_API_Search() navigator_status Failed, Exp:%u, Act:%u", 
                exp_nav_status, navigator_status));
            break;
        }

        ret_status = OK;
        
    }while(0);

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, session_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != srch_data.search_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(srch_data.search_request.application_mem.allocated_memory);
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_272_SrchByInvalidParams
*
*  Description     : To start search for invalid parameters
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    3)Set parameters to parambag
*                    4)Create search session and start navigator search for 
*                      invalid values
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
STATUS NAVMS_272_SrchByInvalidParams(NAV_ULONG testcase_id)
{
    STATUS                      ret_status          = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status     = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status    = NAV_STATUS_NOT_OK;
    NAV_API_STATUS              exp_status          = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag           = PARAMBAG_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      dup_parambag_handle = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        session_handle      = NAV_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        dup_session_handle  = NAV_INVALID_HANDLE;
    TEST_NAVMS_SRCH_PARAMBAG    *param_values       = NULL;
    NAV_SEARCH_REQUEST          search_request      = {0};
    TEST_NAVMS_SRCH_USER_CTX    usr_ctx             = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_272_SrchByInvalidParams", "Entry"));

    do
    {
        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_272_SrchByInvalidParams",
                "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;  
        
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }

        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        parambag_status = Test_NAVMS_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_272_SrchByInvalidParams",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Search session */
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                             param_bag, 
                                                             Test_NAVMS_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_272_SrchByInvalidParams",
                "!!!!! NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        search_request.starting_index  = 0;
        search_request.requested_count = 1;
        search_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * search_request.requested_count);
        search_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * search_request.requested_count);

        usr_ctx.srch_handle = session_handle;
        usr_ctx.api_type    = NAV_API_TYPE_SEARCH;
        usr_ctx.ntfy_type   = NAV_SEARCH_OK;

        if(NULL == search_request.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_272_SrchByInvalidParams",
                "!!!!!NULL browse_request.application_mem.allocated_memory"));
            break;
        }

        memset(search_request.application_mem.allocated_memory, 0x00, (sizeof(NAV_OBJECT) * search_request.requested_count));
        
        switch(testcase_id)
        {
            case NAVMS_TESTCASE_272:
            {
                dup_session_handle  = NAV_INVALID_HANDLE;
                dup_parambag_handle = param_bag;
                exp_status          = NAV_STATUS_NOT_OK;
            }
            break;

            case NAVMS_TESTCASE_273:
            {
                dup_session_handle  = TEST_NAVMS_SRCH_INVALID_VALUE;
                dup_parambag_handle = param_bag;
                exp_status          = NAV_STATUS_NOT_OK;
            }
            break;

            case NAVMS_TESTCASE_274:
            {
                dup_session_handle  = session_handle;
                dup_parambag_handle = PARAMBAG_INVALID_HANDLE;
                exp_status          = NAV_STATUS_ASYNC;
            }
            break;

            case NAVMS_TESTCASE_275:
            {
                dup_session_handle  = session_handle;
                dup_parambag_handle = TEST_NAVMS_SRCH_INVALID_VALUE;
                exp_status          = NAV_STATUS_NOT_OK;
            }
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMS_272_SrchByInvalidParams",
            "NAVIGATOR_API_Search() Called"));
        
        navigator_status = NAVIGATOR_API_Search(dup_session_handle, dup_parambag_handle, 
                                                &search_request, (NAV_USER_COOKIE)&usr_ctx);
        
        if(NAV_STATUS_ASYNC == navigator_status)
        {
            CoreDroidSemPend(TEST_NAVMS_SRCH_TIMEOUT);
            OSTimeDly(50);

            if(f_test_navms_srch_cb_status != NAV_STATUS_OK)
            {
                break;
            }
        }
        
        if(exp_status != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_272_SrchByInvalidParams",
                "!!!!!!NAVIGATOR_API_Browse() Failed, navigator_status=> Exp:%u, Act:%u",
                exp_status, navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, session_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != search_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(search_request.application_mem.allocated_memory);
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_276_SrchAfterDestroySessionHandle
*
*  Description     : Start navigator search after destroy its session handle
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create search session
*                    4)Destroy search session before start search
*                    5)Start navigator search
*                    6)Finally destroy all other handles                   
*
*                  [PASS Criteria] : NAVIGATOR_API_Search() shall return 
*                                    NAV_STATUS_NOT_OK
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_276_SrchAfterDestroySessionHandle()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;
    TEST_NAVMS_SRCH_REQT        srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMS_276_SrchAfterDestroySessionHandle", "ENTRY"));

    do
    {
        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_276_SrchAfterDestroySessionHandle",
                "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;  
        
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }
        
        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }
        
        parambag_status = Test_NAVMS_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMS_276_SrchAfterDestroySessionHandle", 
            "NAVIGATOR_API_CreateSearchSession() Called"));
        
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                             param_bag, 
                                                             Test_NAVMS_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_276_SrchAfterDestroySessionHandle", 
                "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = 1;
        srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;
        srch_data.search_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);
        srch_data.search_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);
        srch_data.usr_ctx.srch_handle = session_handle;

        if(NULL == srch_data.search_request.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_276_SrchAfterDestroySessionHandle",
                "!!!!!NULL browse_request.application_mem.allocated_memory"));
            break;
        }

        memset(srch_data.search_request.application_mem.allocated_memory, 0x00, (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count));

        if(OK != Test_NAVMS_SrchDestroyHandles(PARAMBAG_INVALID_HANDLE, 
                                                  session_handle))
        {
            break;
        }

        session_handle = NAV_INVALID_HANDLE;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMS_276_SrchAfterDestroySessionHandle",
            "NAVIGATOR_API_Search() Called"));
        
        navigator_status = NAVIGATOR_API_Search(session_handle, param_bag, 
                                                &srch_data.search_request, 
                                                (NAV_USER_COOKIE)&srch_data.usr_ctx);

        if(NAV_STATUS_ASYNC == navigator_status)
        {
            CoreDroidSemPend(TEST_NAVMS_SRCH_TIMEOUT);
            OSTimeDly(50);
            break;
        }

        if(NAV_STATUS_NOT_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_276_SrchAfterDestroySessionHandle", 
                "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=> exp:%u, Act:%u",
                (USHORT)NAV_STATUS_INVALID_PARAMS, navigator_status));
            break;
        }

        ret_status = OK;
        
    }while(0);

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, session_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != srch_data.search_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(srch_data.search_request.application_mem.allocated_memory);
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_277_SrchDestroySessionBeforeResponse
*
*  Description     : To stop Navigator search before its response
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create search session & start navigator search
*                    4)Immediately destroy search session before response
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
STATUS NAVMS_277_SrchDestroySessionBeforeResponse()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;
    TEST_NAVMS_SRCH_REQT        srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMS_277_SrchDestroySessionBeforeResponse", "ENTRY"));

    do
    {
        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_277_SrchDestroySessionBeforeResponse",
                "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;  
        
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }
        
        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }
        
        parambag_status = Test_NAVMS_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMS_277_SrchDestroySessionBeforeResponse", 
            "NAVIGATOR_API_CreateSearchSession() Called"));
        
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                    param_bag, 
                                                    Test_NAVMS_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_277_SrchDestroySessionBeforeResponse", 
                "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = (NAV_USHORT)TEST_NAVMS_SRCH_MAX_RSLTS;
        srch_data.search_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);
        srch_data.search_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count);
        
        srch_data.usr_ctx.api_type    = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.ntfy_type   = NAV_SEARCH_NOT_OK;
        srch_data.usr_ctx.srch_handle = session_handle;

        if(NULL == srch_data.search_request.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_277_SrchDestroySessionBeforeResponse",
                "!!!!!NULL browse_request.application_mem.allocated_memory"));
            break;
        }

        memset(srch_data.search_request.application_mem.allocated_memory, 0x00, (sizeof(NAV_OBJECT) * srch_data.search_request.requested_count));

        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMS_277_SrchDestroySessionBeforeResponse",
            "NAVIGATOR_API_Search() Called"));
        
        navigator_status = NAVIGATOR_API_Search(session_handle, param_bag, 
                                                &srch_data.search_request,
                                                (NAV_USER_COOKIE)&srch_data.usr_ctx);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_277_SrchDestroySessionBeforeResponse", 
                "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        if(OK != Test_NAVMS_SrchDestroyHandles(PARAMBAG_INVALID_HANDLE, 
                                               session_handle))
        {
            CoreDroidSemPend(TEST_NAVMS_SRCH_TIMEOUT);
            break;
        }

        CoreDroidSemPend(TEST_NAVMS_SRCH_TIMEOUT);
        OSTimeDly(50);
        session_handle = NAV_INVALID_HANDLE;

        if(NAV_STATUS_OK == f_test_navms_srch_cb_status)
        {
            ret_status = OK;
        }
        
    }while(0);

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, session_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != srch_data.search_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(srch_data.search_request.application_mem.allocated_memory);
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_278_SrchByInvalidDevInfo
*
*  Description     : To search for invalid device information values
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set invalid device information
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
STATUS NAVMS_278_SrchByInvalidDevInfo(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;
    TEST_NAVMS_SRCH_REQT        srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMS_278_SrchByInvalidDevInfo", "ENTRY"));

    do
    {
        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_278_SrchByInvalidDevInfo",
                "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_FALSE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;
        
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }
        
        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        memcpy(&param_values->device_info.partial_device_info, &f_test_navms_device_info, sizeof(NAV_PARTIAL_DEVICE_INFO));

        if(NAVMS_TESTCASE_278 == testcase_id)
        {
            param_values->device_info.partial_device_info.cds_service_handle = 0;
        }

        if(NAVMS_TESTCASE_279 == testcase_id)
        {
            param_values->device_info.partial_device_info.upnp_wrap_client_handle = 0;
        }
        
        param_values->device_info.set_status = NAV_TRUE;
        
        parambag_status = Test_NAVMS_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = 1;
        srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;

        navigator_status = Test_NAVMS_SrchReqContent(param_bag, &session_handle, &srch_data);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        ret_status = OK;
        
    }while(0);

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, session_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_280_SrchDestroyByInvalidHandle
*
*  Description     : Try to destroy the invalid search handle
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create search session 
*                    4)Destroy the session handle
*                    5)Again try to destroy the same session handle
*                    6)Finally destroy parambag handle
*
*                  [PASS Criteria] : NAVIGATOR_API_DestroySearchSession()
*                               shall return NAV_STATUS_INVALID_PARAMS
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_280_SrchDestroyByInvalidHandle()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_280_SrchDestroyByInvalidHandle", "Entry"));

    do
    {
        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_280_SrchDestroyByInvalidHandle",
                "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;

        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }

        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        parambag_status = Test_NAVMS_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_280_SrchDestroyByInvalidHandle",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Search session */
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                             param_bag, 
                                                             Test_NAVMS_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_280_SrchDestroyByInvalidHandle",
                "!!!!!! NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_280_SrchDestroyByInvalidHandle",
            "NAVIGATOR_API_BrowseDestroySession() Called"));

        /* Destroy Browse session */
        navigator_status = NAVIGATOR_API_DestroySearchSession(session_handle);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_280_SrchDestroyByInvalidHandle",
                "!!!!! NAVIGATOR_API_BrowseDestroySession FAILED, navigator_status:[%u]",
                navigator_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_280_SrchDestroyByInvalidHandle",
            "NAVIGATOR_API_BrowseDestroySession() Called again"));
            
        /* Destroy Browse session */
        navigator_status = NAVIGATOR_API_DestroySearchSession(session_handle);
        if(NAV_STATUS_INVALID_PARAMS != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_280_SrchDestroyByInvalidHandle",
                "!!!!! NAVIGATOR_API_BrowseDestroySession FAILED, navigator_status=> exp:%u, act:%u",
                (USHORT)NAV_STATUS_INVALID_PARAMS, navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, NAV_INVALID_HANDLE))
    {
        ret_status = NOT_OK;
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_281_SrchWithoutSetParambag
*
*  Description     : To start search without set parambag values
*
*                  [Steps]:
*                    1)Create search session without create parambag
*                    2)Start navigator search
*                    3)Finally destory all handles
*
*                  [PASS Criteria] : NAVIGATOR_API_Search() shall return 
*                                    NAV_STATUS_NOT_OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_281_SrchWithoutSetParambag(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    NAV_SEARCH_REQUEST          search_request   = {0};
    TEST_NAVMS_SRCH_USER_CTX    usr_ctx          = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_281_SrchWithoutSetParambag", "Entry"));

    do
    {
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }

        if(NAVMS_TESTCASE_282 == testcase_id)
        {
            /* API to create a parameter bag */
            parambag_status =  PARAMBAG_API_Create(&param_bag);
            if(PARAMBAG_STATUS_OK != parambag_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_281_SrchWithoutSetParambag",
                    "!!!!! PARAMBAG_API_Create FAILED, parambag_status:[%u]",
                    parambag_status));
                break;
            }
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMS_281_SrchWithoutSetParambag", 
            "NAVIGATOR_API_CreateSearchSession() Called"));
        
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                             param_bag, 
                                                             Test_NAVMS_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_281_SrchWithoutSetParambag", 
                "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        search_request.starting_index  = 0;
        search_request.requested_count = 1;
        search_request.application_mem.allocated_memory = (NAV_OBJECT *)NAV_PORT_malloc(sizeof(NAV_OBJECT) * search_request.requested_count);
        search_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * search_request.requested_count);
        usr_ctx.srch_handle = session_handle;
        usr_ctx.api_type    = NAV_API_TYPE_SEARCH;
        usr_ctx.ntfy_type   = NAV_SEARCH_OK;

        if(NULL == search_request.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_281_SrchWithoutSetParambag",
                "!!!!!NULL browse_request.application_mem.allocated_memory"));
            break;
        }

        memset(search_request.application_mem.allocated_memory, 0x00, (sizeof(NAV_OBJECT) * search_request.requested_count));

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMS_281_SrchWithoutSetParambag",
            "NAVIGATOR_API_Search() Called"));
        
        navigator_status = NAVIGATOR_API_Search(session_handle, param_bag, &search_request, (NAV_USER_COOKIE)&usr_ctx);
        if(NAV_STATUS_ASYNC == navigator_status)
        {
            CoreDroidSemPend(TEST_NAVMS_SRCH_TIMEOUT);
            OSTimeDly(50);
            break;
        }

        if(NAV_STATUS_NOT_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_281_SrchWithoutSetParambag", 
                "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, session_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != search_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(search_request.application_mem.allocated_memory);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_283_SrchCreateSessionByNullParam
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
*                                    return NAV_STATUS_INVALID_PARAMS
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_283_SrchCreateSessionByNullParam(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_283_SrchCreateSessionByNullParam", "Entry"));

    do
    {
        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_283_SrchCreateSessionByNullParam",
                "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;
        
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }
        
        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        parambag_status = Test_NAVMS_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_283_SrchCreateSessionByNullParam",
            "NAVIGATOR_API_BrowseCreateSession() Called for Null param"));

        if(NAVMS_TESTCASE_283 == testcase_id)
        {
            /* Create Browse session */
            navigator_status = NAVIGATOR_API_CreateSearchSession(NULL, 
                                                                 param_bag, 
                                                                 Test_NAVMS_SrchCallBack);
        }

        if(NAVMS_TESTCASE_284 == testcase_id)
        {
            /* Create search session */
            navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                                 param_bag, 
                                                                 NULL);
        }

        if(NAV_STATUS_INVALID_PARAMS != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_283_SrchCreateSessionByNullParam",
                "!!!!!!NAVIGATOR_API_BrowseCreateSession() doesnt return NAV_STATUS_INVALID_PARAMS, navigator_status=[%u]",
                navigator_status));
            break;
        }

        ret_status = OK;
        
    }while(0);

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, session_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_285_SrchByNullReq
*
*  Description     : Null check for API NAVIGATOR_API_Search()
*
*                  [Steps]:
*                    1)Set default values for Navigator search
*                    2)Set parameters to parambag
*                    3)Create search session
*                    4)Start search by passing Null parameters
*                    5)Finally destroy all handles                 
*
*                  [PASS Criteria] : NAVIGATOR_API_Search() shall return
*                                    NAV_STATUS_INVALID_PARAMS
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_285_SrchByNullReq()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMS_285_SrchByNullReq", "ENTRY"));

    do
    {
        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_285_SrchByNullReq",
                "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, sizeof(TEST_NAVMS_SRCH_PARAMBAG));

        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;
        
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }
        
        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }
        
        parambag_status = Test_NAVMS_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMS_285_SrchByNullReq", 
            "NAVIGATOR_API_CreateSearchSession() Called"));
        
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                             param_bag, 
                                                             Test_NAVMS_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_285_SrchByNullReq", 
                "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMS_285_SrchByNullReq", 
            "NAVIGATOR_API_Search() Called for null srch reqt"));
        
        navigator_status = NAVIGATOR_API_Search(session_handle, param_bag, NULL, 0);
        if(NAV_STATUS_ASYNC == navigator_status)
        {
            CoreDroidSemPend(TEST_NAVMS_SRCH_TIMEOUT);
            OSTimeDly(50);
            break;
        }
        
        if(NAV_STATUS_INVALID_PARAMS != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_285_SrchByNullReq", 
                "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        ret_status = OK;
        
    }while(0);

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, session_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_438_SrchByNullParamValues
*
*  Description     : Null check for parambag values
*
*                  [Steps]:
*                    1)Set null allocated memory to search data
*                    2)Create search session and start navigator search
*                    3)Finally destroy handles
*
*                  [PASS Criteria] : Search ntfy_type should be NAV_SEARCH_NOT_OK
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_286_SrchByNullParamValues()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle   = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMS_SRCH_PARAMBAG    *param_values    = NULL;
    TEST_NAVMS_SRCH_REQT        srch_data        = {{0}};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMS_286_SrchByNullParamValues", "ENTRY"));

    do
    {
        param_values = (TEST_NAVMS_SRCH_PARAMBAG *)NAV_PORT_malloc(sizeof(TEST_NAVMS_SRCH_PARAMBAG));
        if(NULL == param_values)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
                "NAVMS_286_SrchByNullParamValues",
                "NAV_PORT_malloc() for param_values Failed"));
            break;
        }

        memset(param_values, 0x00, (sizeof(TEST_NAVMS_SRCH_PARAMBAG)));
        
        param_values->search_configuration.set_status = NAV_TRUE;
        param_values->device_info.set_status          = NAV_TRUE;
        param_values->filter_criteria.set_status      = NAV_TRUE;
        param_values->search_criteria.set_status      = NAV_TRUE;
        param_values->sort_criteria.set_status        = NAV_TRUE;
        param_values->navigator_type.set_status       = NAV_TRUE;
        param_values->set_language.set_status         = NAV_TRUE;
        param_values->reqd_asset_type.set_status      = NAV_TRUE;
    
        if(OK != Test_NAVMS_SrchGetInitialValues())
        {
            break;
        }
        
        parambag_status = Test_NAVMS_SrchGetDefaultParamValues(param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }
        
        parambag_status = Test_NAVMS_SrchSetParambag(&param_bag, param_values);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        srch_data.search_request.starting_index  = 0;
        srch_data.search_request.requested_count = 1;
        srch_data.usr_ctx.api_type  = NAV_API_TYPE_SEARCH;
        srch_data.usr_ctx.ntfy_type = NAV_SEARCH_NOT_OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMS_286_SrchByNullParamValues", 
            "NAVIGATOR_API_CreateSearchSession() Called"));
        
        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, 
                                                             param_bag, 
                                                             Test_NAVMS_SrchCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_286_SrchByNullParamValues", 
                "!!!!!!NAVIGATOR_API_CreateSearchSession() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        srch_data.search_request.application_mem.allocated_memory = NULL;
        srch_data.search_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT));
        srch_data.usr_ctx.srch_handle = session_handle;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMS_286_SrchByNullParamValues",
            "NAVIGATOR_API_Search() Called"));
        
        navigator_status = NAVIGATOR_API_Search(session_handle, param_bag, 
                                                &srch_data.search_request, 
                                                (NAV_USER_COOKIE)&srch_data.usr_ctx);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMS_286_SrchByNullParamValues", 
                "!!!!!!NAVIGATOR_API_Search() Failed, navigator_status=[%u]",
                navigator_status));
            break;
        }

        CoreDroidSemPend(TEST_NAVMS_SRCH_TIMEOUT);
        OSTimeDly(50);

        if(f_test_navms_srch_cb_status == NAV_STATUS_OK)
        {
            ret_status = OK;
        }
        
    }while(0);

    if(OK != Test_NAVMS_SrchDestroyHandles(param_bag, session_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != param_values)
    {
        NAV_PORT_free(param_values);
    }

    Test_NAVMS_SrchTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

