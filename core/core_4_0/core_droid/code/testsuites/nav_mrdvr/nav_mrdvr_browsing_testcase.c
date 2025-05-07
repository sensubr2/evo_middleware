/****************************Copyright (c) 2010  : NDS**************************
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
********************************************************************************
*
*  Project Name         : DROID
*  Task/Module Name     : Navigator Core-Droid testcases
*  File Name            : nav_mrdvr_browsing_testcase.c
*  Author               : Manjunath B
*  Originated           : 11/04/2012
*
*  Description          : Testcases for MRDVR Navigator browsing
*
*******************************************************************************/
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
#include "testsuite.h"
#include "nav_mrdvr_testcase.h"


/* MACRO DECLERATIONS */
#define TEST_NAVMRDVR_MAX_REQCOUNT    (5)               /* To get the max result count */       
#define TEST_NAVMRDVR_BROWSE_TIMEOUT  (10*100)          /* Time delay to get response */
#define TEST_NAVMRDVR_MAX_FILTER_TYPE (5)               /* Maximum filters to set */
#define TEST_NAVMRDVR_INVLAID_VALUE   (99)              /* some invalid input value */
#define TEST_NAVMRDVR_DEVICE_NAME     ("MRDVR")         /* Server name hardcoded */
#define TEST_NAVMRDVR_LANG_ENG        ("en")            /* Language as English */
#define TEST_NAVMRDVR_EPG_CONTAINER   ("EPG")           /* EPG container name */
#define TEST_NAVMRDVR_PVR_CONTAINER   ("PVR")           /* PVR container name */
// #define TEST_NAVMRDVR_VIDEO_ITEM      ("Series17")      /* Video item hardcoded */


/* ENUMS DECLERATIONS */
/* NONE */


/* STRUCTURE & UNION DECLERATIONS */

typedef struct test_navmrdvr_browse_req
{
    NAV_UBYTE                   object_id_str[NAV_MAX_STR_LEN];             /* Object-id */
    NAV_USHORT                  starting_index;                             /* starting indx */
    NAV_USHORT                  requested_count;                            /* Req count */
    NAV_BROWSE_REQUEST_TYPE     browse_flag;                                /* Browse flag -> DirectChild or Metadata*/
    NAV_UBYTE                   no_of_values;                               /* Num of values required */
    NAV_PARAM_FILTER_TYPE       filter_type[TEST_NAVMRDVR_MAX_FILTER_TYPE]; /* Filter type */
    NAV_OBJECT_TYPE             browse_filter;                              /* object-type */

}TEST_NAVMRDVR_BROWSE_REQ;

typedef struct test_navmrdvr_user_ctx
{
    NAV_OPERATION_HANDLE      browse_handle;    /* Browse handle */
    NAV_BROWSE_NOTIFY_TYPE    ntfy_type;        /* Notify type */
    NAV_API_TYPE              api_type;         /* Browsed request type */

}TEST_NAVMRDVR_USER_CTX;

typedef struct test_navmrdvr_browse_data
{
    TEST_NAVMRDVR_BROWSE_REQ  browse_req;       /* Browse request structure */
    TEST_NAVMRDVR_USER_CTX    user_ctx;         /* Ucer ctx structure */

}TEST_NAVMRDVR_BROWSE_DATA;


typedef struct test_navmrdvr_indx_params
{
    NAV_UBYTE                   *object_id_str; /* object-id */
    NAV_BROWSE_REQUEST_TYPE     browse_flag;    /* Browse flag -> DirectChild or Metadata*/
    NAV_PARAM_FILTER_TYPE       filter_type;    /* Filter type */
    NAVT_REQ_PROPERTY_TYPE      prop_type;      /* Property type */
    NAVT_REQ_PROPERTY_DATA_TYPE resp_data_type; /* Requsted data type */
    
}TEST_NAVMRDVR_INDX_PARAMS;


typedef struct test_navmrdvr_parambag_values
{
    NAV_ULONG                   testcase_id;    /* Testcase-id */
    NAV_UBYTE                   *language;      /* Requset language */
    NAV_DEVICE_TYPE             device_type;    /* Navigator type of device */
    NAV_PARAM_SORT_ORDER        sort_order;     /* Sorting order */
    NAV_PARAM_SORT_TYPE         sort_type;      /* Sorting item type */
    NAV_API_STATUS              nav_status;     /* Expected navigator API status */
    
}TEST_NAVMRDVR_BROWSE_PARAMS;


/* STATIC VARIABLE DECLERATIONS */
static NAV_PARTIAL_DEVICE_INFO f_test_navmrdvr_device_info;                     /* variable to hold device information */

static NAV_API_STATUS          f_test_navmrdvr_cb_status = NAV_STATUS_NOT_OK;   /* variable to validate callback status */

static NAV_BROWSE_RESPONSE     f_test_navmrdvr_browse_response;                 /* static structure for browse response */

static NAV_OPERATION_HANDLE    f_test_navmrdvr_discovery_handle = NAV_INVALID_HANDLE; /* static variable to hold discovery handle */

static NAV_BOOL                f_test_navmrdvr_discovery_flag = NAV_FALSE;      /* static variable to check the discovery requirement for the testcase */

static NAV_UBYTE               f_test_navmrdvr_pvr_obj_id[NAV_MAX_STR_LEN];     /* static variable to hold PVR obj-id */

static NAV_UBYTE               f_test_navmrdvr_epg_obj_id[NAV_MAX_STR_LEN];     /* static variable to hold EPG obj-id */

static NAV_UBYTE               f_test_navmrdvr_item_obj_id[NAV_MAX_STR_LEN];    /* static variable to hold Video-item obj-id */

static TEST_NAVMRDVR_BROWSE_PARAMS f_test_mrdvr_parambag_values[]=
{
    /* 00 */{(NAV_ULONG)NAVMRDVR_TESTCASE_179, (NAV_UBYTE *)TEST_NAVMRDVR_LANG_ENG,         DLNA_DMP,                   NAV_SORT_ASCENDING,             NAV_SORT_NONE,              NAV_STATUS_OK},
    /* 01 */{(NAV_ULONG)NAVMRDVR_TESTCASE_180, (NAV_UBYTE *)TEST_NAVMRDVR_LANG_ENG,         DLNA_DMP,                   NAV_SORT_ASCENDING,             NAV_SORT_NONE,              NAV_STATUS_OK},
    /* 02 */{(NAV_ULONG)NAVMRDVR_TESTCASE_181, (NAV_UBYTE *)TEST_NAVMRDVR_LANG_ENG,         DLNA_DMP,                   NAV_SORT_ASCENDING,             NAV_SORT_NONE,              NAV_STATUS_INVALID_PARAMS},
    /* 03 */{(NAV_ULONG)NAVMRDVR_TESTCASE_182, (NAV_UBYTE *)TEST_NAVMRDVR_LANG_ENG,         DLNA_DMP,                   NAV_SORT_ASCENDING,             NAV_SORT_NONE,              NAV_STATUS_OK},
    /* 04 */{(NAV_ULONG)NAVMRDVR_TESTCASE_183, (NAV_UBYTE *)TEST_NAVMRDVR_LANG_ENG,         DLNA_DMP,                   NAV_SORT_ASCENDING,             NAV_SORT_NONE,              NAV_STATUS_NOT_OK},
    /* 05 */{(NAV_ULONG)NAVMRDVR_TESTCASE_184, (NAV_UBYTE *)TEST_NAVMRDVR_LANG_ENG,         DLNA_DMP,                   NAV_SORT_ASCENDING,             NAV_SORT_NONE,              NAV_STATUS_OK},

    /* 06 */{(NAV_ULONG)NAVMRDVR_TESTCASE_185, (NAV_UBYTE *)"xx",                           DLNA_DMP,                   NAV_SORT_ASCENDING,             NAV_SORT_NONE,              NAV_STATUS_OK},
    /* 07 */{(NAV_ULONG)NAVMRDVR_TESTCASE_186, (NAV_UBYTE *)"",                             DLNA_DMP,                   NAV_SORT_ASCENDING,             NAV_SORT_NONE,              NAV_STATUS_OK},

    /* 08 */{(NAV_ULONG)NAVMRDVR_TESTCASE_187, (NAV_UBYTE *)TEST_NAVMRDVR_LANG_ENG,         DLNA_DMC,                   NAV_SORT_ASCENDING,             NAV_SORT_NONE,              NAV_STATUS_OK},
    /* 09 */{(NAV_ULONG)NAVMRDVR_TESTCASE_188, (NAV_UBYTE *)TEST_NAVMRDVR_LANG_ENG,         DLNA_DMS,                   NAV_SORT_ASCENDING,             NAV_SORT_NONE,              NAV_STATUS_NOT_OK},
    /* 10 */{(NAV_ULONG)NAVMRDVR_TESTCASE_189, (NAV_UBYTE *)TEST_NAVMRDVR_LANG_ENG,         DLNA_DMR,                   NAV_SORT_ASCENDING,             NAV_SORT_NONE,              NAV_STATUS_NOT_OK},
    /* 11 */{(NAV_ULONG)NAVMRDVR_TESTCASE_190, (NAV_UBYTE *)TEST_NAVMRDVR_LANG_ENG, (NAV_DEVICE_TYPE)TEST_NAVMRDVR_INVLAID_VALUE,NAV_SORT_ASCENDING,    NAV_SORT_NONE,              NAV_STATUS_NOT_OK},
    /* 12 */{(NAV_ULONG)NAVMRDVR_TESTCASE_191, (NAV_UBYTE *)TEST_NAVMRDVR_LANG_ENG,         DLNA_DMP,                   NAV_SORT_ASCENDING,             NAV_SORT_TITLE,             NAV_STATUS_OK},
    /* 13 */{(NAV_ULONG)NAVMRDVR_TESTCASE_192, (NAV_UBYTE *)TEST_NAVMRDVR_LANG_ENG,         DLNA_DMP,                   NAV_SORT_DESCENDING,            NAV_SORT_NONE,              NAV_STATUS_OK},
    /* 14 */{(NAV_ULONG)NAVMRDVR_TESTCASE_193, (NAV_UBYTE *)TEST_NAVMRDVR_LANG_ENG,         DLNA_DMP,                   NAV_SORT_DESCENDING,            NAV_SORT_TITLE,             NAV_STATUS_OK},
    /* 15 */{(NAV_ULONG)NAVMRDVR_TESTCASE_194, (NAV_UBYTE *)TEST_NAVMRDVR_LANG_ENG,         DLNA_DMP,                   NAV_SORT_ORDER_NONE,            NAV_SORT_TITLE,             NAV_STATUS_OK},
    /* 16 */{(NAV_ULONG)NAVMRDVR_TESTCASE_195, (NAV_UBYTE *)TEST_NAVMRDVR_LANG_ENG,         DLNA_DMP,(NAV_PARAM_SORT_ORDER)TEST_NAVMRDVR_INVLAID_VALUE, NAV_SORT_TITLE,             NAV_STATUS_OK},
    /* 17 */{(NAV_ULONG)NAVMRDVR_TESTCASE_196, (NAV_UBYTE *)TEST_NAVMRDVR_LANG_ENG,         DLNA_DMP,                   NAV_SORT_ASCENDING, (NAV_PARAM_SORT_TYPE)TEST_NAVMRDVR_INVLAID_VALUE, NAV_STATUS_OK},
};


/* GLOBAL VARIABLE DECLERATIONS */
/* NONE */

/* GLOBAL FUNCTION DECLERATIONS */
void Test_NAVMRDVR_BrowSetDeviceInfo(NAV_PARTIAL_DEVICE_INFO *partial_device_info);

void Test_NAVMRDVR_BrowSetPvrObjId(NAV_UBYTE *pvr_ObjId);

STATUS Test_NAVMRDVR_BrowGetObjectId(
                                    TEST_NAVMRDVR_REQ_TYPE req_type,
                                    void * value);

/* STATIC FUNCTION DECLERATIONS */
static NAV_API_STATUS Test_NAVMRDVR_BrowsingCallBack(
                                    NAV_OPERATION_HANDLE   browse_session_handle,
                                    void                   *browse_response,
                                    NAV_BROWSE_NOTIFY_TYPE ntfy_type,
                                    NAV_API_TYPE           api_type,
                                    NAV_INT32              upnp_error_code,
                                    NAV_USER_COOKIE        user_ctx );

static PARAMBAG_API_STATUS Test_NAVMRDVR_BrowCreateAndSetParambag(PARAMBAG_PARAMETER_BAG *param_bag);

static PARAMBAG_API_STATUS Test_NAVMRDVR_BrowSetParambagForDevID(PARAMBAG_PARAMETER_BAG *param_bag, NAV_UBYTE *dev_str);

static PARAMBAG_API_STATUS Test_NAVMRDVR_BrowSetParambagReqValues(
                                    PARAMBAG_PARAMETER_BAG *param_bag, 
                                    NAV_UBYTE              array_indx);

static STATUS Test_NAVMRDVR_BrowDestroyHandles(
                                    PARAMBAG_PARAMETER_BAG param_bag,
                                    NAV_OPERATION_HANDLE   browse_handle,
                                    NAV_ULONG              resp_handle);

static NAV_API_STATUS Test_NAVMRDVR_BrowsPerformBrowseOperation(
                                    NAV_OPERATION_HANDLE      *browse_handle,
                                    PARAMBAG_PARAMETER_BAG    param_bag,
                                    TEST_NAVMRDVR_BROWSE_DATA *browse_data);

static STATUS Test_NAVMRDVR_BrowGetStringValue(
                                    NAVT_ULONG              resp_handle,
                                    NAVT_ULONG              arg_index,
                                    NAVT_REQ_PROPERTY_TYPE  property,
                                    uint8_t                 *buffer);

static STATUS Test_NAVMRDVR_BrowGetInitialValues(void);

static STATUS Test_NAVMRDVR_BrowTestcaseValidation(
                                    NAV_ULONG                   testcase_id,
                                    NAVT_REQ_PROPERTY_DATA_TYPE resp_data_type,
                                    NAV_ULONG                   prop_cnt,
                                    NAVT_REQUESTED_DATA_TYPES   *data);

static STATUS Test_NAVMRDVR_BrowGetParameterAtIndex(
                                    NAVT_ULONG                  resp_handle,
                                    NAVT_ULONG                  indx,
                                    NAVT_REQ_PROPERTY_TYPE      property,
                                    NAVT_REQ_PROPERTY_DATA_TYPE resp_data_type,
                                    NAV_ULONG                   testcase_id);

static void Test_NAVMRDR_BrowTestcaseExitDebug(
                                    NAV_UBYTE  *func_name, 
                                    STATUS     ret_status,
                                    NAV_ULONG  testcase_id);

static STATUS Test_NAVMRDVR_BrowGetIndxOfTheReqItem(
                                    NAV_ULONG resp_handle,
                                    NAV_ULONG total_items,
                                    NAV_UBYTE *req_item,
                                    NAV_ULONG *indx);


/* STATIC FUNCTION IMPLEMENTATION */
/*lint -e717*/ /*lint -e40*/ /*lint -e64*/ /* These comments is to eliminate PCLint warnings */
/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_BrowsingCallBack
*
*  Description     : Browsing callback function
*
*  Parameters      : [OUT] NAV_OPERATION_HANDLE   browse_session_handle,
*                    [OUT] void                   *browse_response,
*                    [OUT] NAV_BROWSE_NOTIFY_TYPE ntfy_type,
*                    [OUT] NAV_API_TYPE           api_type,
*                    [OUT] NAV_INT32              upnp_error_code,
*                    [IN]  NAV_USER_COOKIE        user_ctx 
*
*  Returns         : NAV_API_STATUS - NAV_STATUS_OK / NAV_STATUS_NOT_OK
*
*******************************************************************************/
static NAV_API_STATUS Test_NAVMRDVR_BrowsingCallBack(
                                    NAV_OPERATION_HANDLE   browse_session_handle,
                                    void                   *browse_response,
                                    NAV_BROWSE_NOTIFY_TYPE ntfy_type,
                                    NAV_API_TYPE           api_type,
                                    NAV_INT32              upnp_error_code,
                                    NAV_USER_COOKIE        user_ctx )
{
    TEST_NAVMRDVR_USER_CTX  *tmp_ctx = NULL;
    
    f_test_navmrdvr_cb_status = NAV_STATUS_NOT_OK;
    f_test_navmrdvr_browse_response.mrdvr_resp_handle = NAVT_INVALID_NUM;
    
    /* Copy browse response to global staic variable */
    memcpy(&f_test_navmrdvr_browse_response, 
           (NAV_BROWSE_RESPONSE *)browse_response, sizeof(NAV_BROWSE_RESPONSE));

    printf("\n<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< BROWSING CALLBACK >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n");
    printf("browse_session_handle   = [%lu]\n", browse_session_handle);
    printf("ntfy_type               = [%u] \n", ntfy_type);
    printf("api_type                = [%u] \n", api_type);
    printf("upnp_error_code         = [%u] \n", upnp_error_code);
    printf("\n");
    printf("Resp_handle             = [%lu]\n", f_test_navmrdvr_browse_response.mrdvr_resp_handle);
    printf("BrowseResponseType      = [%u] \n", f_test_navmrdvr_browse_response.type);
    printf("Total_count             = [%lu]\n", f_test_navmrdvr_browse_response.total_count);
    printf("Display_count           = [%lu]\n", f_test_navmrdvr_browse_response.number_returned);
    printf("containers              = [%u] \n", f_test_navmrdvr_browse_response.containers_returned);
    printf("items                   = [%u] \n", f_test_navmrdvr_browse_response.items_returned);
    
    if(0 != user_ctx)
    {
        tmp_ctx = (TEST_NAVMRDVR_USER_CTX  *)user_ctx;
        
        if((browse_session_handle == tmp_ctx->browse_handle) &&
           (ntfy_type             == tmp_ctx->ntfy_type)     &&
           (api_type              == tmp_ctx->api_type))
        {
            f_test_navmrdvr_cb_status = NAV_STATUS_OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowsingCallBack",
                "Actual values ===> api_type=%u, ntfy_type=%u, session_handle=[%u]",
                api_type, ntfy_type, browse_session_handle));

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowsingCallBack",
                "Expted values ===> api_type=%u, ntfy_type=%u, session_handle=[%u]",
                tmp_ctx->api_type, tmp_ctx->ntfy_type, tmp_ctx->browse_handle));
        }

        if((ntfy_type == NAV_BROWSE_OK) || (ntfy_type == NAV_SEARCH_EMPTY))
        {
            if(f_test_navmrdvr_browse_response.type != NAV_MRDVR_RESPONSE)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMRDVR_BrowsingCallBack",
                    "!!!!! NAV_RESPONSE_TYPE is FAILED in CallBack Func,[NAV_MRDVR_RESPONSE != %u]",
                    f_test_navmrdvr_browse_response.type));

                f_test_navmrdvr_cb_status = NAV_STATUS_NOT_OK;

                NAVTOOLS_API_DestroyRespHandle(f_test_navmrdvr_browse_response.mrdvr_resp_handle);
                f_test_navmrdvr_browse_response.mrdvr_resp_handle = NAVT_INVALID_NUM;

            }
        }
        else
        {
            NAVTOOLS_API_DestroyRespHandle(f_test_navmrdvr_browse_response.mrdvr_resp_handle);
            f_test_navmrdvr_browse_response.mrdvr_resp_handle = NAVT_INVALID_NUM;
        }
    }
    printf(">>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n");

    CoreDroidSemPost();
    return(NAV_STATUS_OK); /* This return status is for eliminate PC Lint 553 */
}


/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_BrowCreateAndSetParambag
*
*  Description     : Function to Create and set parameters to its default values
*                    for catalogue browsing
*
*  Parameters      : [OUT] PARAMBAG_PARAMETER_BAG *param_bag
*
*  Returns         : PARAMBAG_API_STATUS -> PARAMBAG_STATUS_OK
*                                           PARAMBAG_STATUS_NOT_OK,
*                                           PARAMBAG_STATUS_INVALID_PARAMS,
*                                           PARAMBAG_STATUS_OUT_OF_RESOURCE,
*                                           PARAMBAG_STATUS_FEATURE_NOT_SUPPORTED
*
*******************************************************************************/
static PARAMBAG_API_STATUS Test_NAVMRDVR_BrowCreateAndSetParambag(PARAMBAG_PARAMETER_BAG *param_bag)
{
    PARAMBAG_API_STATUS     parambag_status    = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER  browsing_params[4] = {{0}};
    NAV_PARAM_SORT_CRITERIA sort_criteria      = {0};
    NAV_USHORT              indx               = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_BrowCreateAndSetParambag", "ENTRY"));

    do
    {
        if(NULL == param_bag)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowCreateAndSetParambag", 
                "!!!!!Recieved Null param_bag"));
            break;
        }

        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowCreateAndSetParambag",
                "!!!!! PARAMBAG_API_Create FAILED, parambag_status:[%u]",
                parambag_status));
            break;
        }

        sort_criteria.sort_order   = NAV_SORT_ASCENDING;
        sort_criteria.type_of_sort = NAV_SORT_NONE;

        /* Update Device Information */
        browsing_params[indx].type                        = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO;
        browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        browsing_params[indx].data.aggr_data.data         = &f_test_navmrdvr_device_info;
        browsing_params[indx].data.aggr_data.data_len     = sizeof(NAV_PARTIAL_DEVICE_INFO);
        indx++;

         /* Update Accept Language */
        browsing_params[indx].type                        = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_STRING;
        browsing_params[indx].data.string_data.string     = (PARAMBAG_UBYTE *)TEST_NAVMRDVR_LANG_ENG;
        browsing_params[indx].data.string_data.string_len = sizeof(TEST_NAVMRDVR_LANG_ENG);
        indx++;

        /* Update Device Type */
        browsing_params[indx].type                        = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_INT;
        browsing_params[indx].data.int_value              = (PARAMBAG_ULONG)DLNA_DMP;
        indx++;

        /* Set sort criteria */
        browsing_params[indx].type                        = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        browsing_params[indx].data.aggr_data.data         = (void *) &sort_criteria;
        browsing_params[indx].data.aggr_data.data_len     = sizeof(NAV_PARAM_SORT_CRITERIA);
        indx++;

        /* API to set parameters */
        parambag_status = PARAMBAG_API_SetParameter(*param_bag, 
                                                    browsing_params, indx);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowCreateAndSetParambag",
                "!!!!! PARAMBAG_API_SetParameter - Failed, parambag_status:[%u]",
                parambag_status));
            break;
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMRDVR_BrowCreateAndSetParambag", 
        "EXIT, parambag_status=[%u]", parambag_status));

    return(parambag_status);
}


/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_BrowSetParambagForDevID
*
*  Description     : Function to create parambag and to set Device-id parameters 
*
*  Parameters      : [OUT] PARAMBAG_PARAMETER_BAG   *param_bag,
*                    [IN]  NAV_UBYTE                *dev_str
*
*  Returns         : PARAMBAG_API_STATUS -> PARAMBAG_STATUS_OK
*                                           PARAMBAG_STATUS_NOT_OK,
*                                           PARAMBAG_STATUS_INVALID_PARAMS,
*                                           PARAMBAG_STATUS_OUT_OF_RESOURCE,
*                                           PARAMBAG_STATUS_FEATURE_NOT_SUPPORTED
*
*******************************************************************************/
static PARAMBAG_API_STATUS Test_NAVMRDVR_BrowSetParambagForDevID(
                                            PARAMBAG_PARAMETER_BAG  *param_bag,
                                            NAV_UBYTE               *dev_str)
{
    PARAMBAG_API_STATUS     parambag_status    = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER  browsing_params[4] = {{0}};
    NAV_PARAM_SORT_CRITERIA sort_criteria      = {0};
    NAV_USHORT              indx               = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_BrowSetParambagForDevID", "ENTRY"));

    do
    {
        if(NULL == param_bag)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowSetParambagForDevID", 
                "!!!!!Recieved Null param_bag"));
            break;
        }

        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowSetParambagForDevID",
                "!!!!! PARAMBAG_API_Create FAILED, parambag_status:[%u]",
                parambag_status));
            break;
        }

        sort_criteria.sort_order   = NAV_SORT_ASCENDING;
        sort_criteria.type_of_sort = NAV_SORT_NONE;

        /* Update Device Information */
        browsing_params[indx].type                        = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_DEVICE_ID;
        browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_STRING;
        browsing_params[indx].data.string_data.string     = (PARAMBAG_UBYTE *)dev_str;
        browsing_params[indx].data.string_data.string_len = NAV_MAX_STR_LEN;
        indx++;

         /* Update Accept Language */
        browsing_params[indx].type                        = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_STRING;
        browsing_params[indx].data.string_data.string     = (PARAMBAG_UBYTE *)TEST_NAVMRDVR_LANG_ENG;
        browsing_params[indx].data.string_data.string_len = sizeof(TEST_NAVMRDVR_LANG_ENG);
        indx++;

        /* Update Device Type */
        browsing_params[indx].type                        = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_INT;
        browsing_params[indx].data.int_value              = (PARAMBAG_ULONG)DLNA_DMP;
        indx++;

        /* Set sort criteria */
        browsing_params[indx].type                        = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        browsing_params[indx].data.aggr_data.data         = (void *) &sort_criteria;
        browsing_params[indx].data.aggr_data.data_len     = sizeof(NAV_PARAM_SORT_CRITERIA);
        indx++;

        /* API to set parameters */
        parambag_status = PARAMBAG_API_SetParameter(*param_bag, 
                                                    browsing_params, indx);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowSetParambagForDevID",
                "!!!!! PARAMBAG_API_SetParameter - Failed, parambag_status:[%u]",
                parambag_status));
            break;
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMRDVR_BrowSetParambagForDevID", 
        "EXIT, parambag_status=[%u]", parambag_status));

    return(parambag_status);
}


/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_BrowSetParambagReqValues
*
*  Description     : Function to create parambag and to set values by array indx
* 
*  Parameters      : [OUT] PARAMBAG_PARAMETER_BAG *param_bag, 
*                    [IN]  NAV_UBYTE              array_indx
*
*  Returns         : PARAMBAG_API_STATUS -> PARAMBAG_STATUS_OK
*                                           PARAMBAG_STATUS_NOT_OK,
*                                           PARAMBAG_STATUS_INVALID_PARAMS,
*                                           PARAMBAG_STATUS_OUT_OF_RESOURCE,
*                                           PARAMBAG_STATUS_FEATURE_NOT_SUPPORTED
*
*******************************************************************************/
static PARAMBAG_API_STATUS Test_NAVMRDVR_BrowSetParambagReqValues(
                                            PARAMBAG_PARAMETER_BAG *param_bag, 
                                            NAV_UBYTE              array_indx)
{
    PARAMBAG_API_STATUS     parambag_status    = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER  browsing_params[4] = {{0}};
    NAV_PARAM_SORT_CRITERIA sort_criteria      = {0};
    NAV_USHORT              indx               = 0;
    NAV_PARTIAL_DEVICE_INFO *device_info       = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_BrowSetParambagReqValues", "ENTRY"));

    do
    {
        if(NULL == param_bag)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowSetParambagReqValues", 
                "!!!!!Recieved Null param_bag"));
            break;
        }

        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowSetParambagReqValues",
                "!!!!! PARAMBAG_API_Create FAILED, parambag_status:[%u]",
                parambag_status));
            break;
        }

        device_info = NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        if(NULL == device_info)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowSetParambagReqValues",
                "!!!!!NAV_PORT_malloc() - 'device_info' FAILED"));
            break;
        }

        memset(device_info, 0x00, sizeof(NAV_PARTIAL_DEVICE_INFO));
        sort_criteria.sort_order   = f_test_mrdvr_parambag_values[array_indx].sort_order;
        sort_criteria.type_of_sort = f_test_mrdvr_parambag_values[array_indx].sort_type;
        memcpy(device_info, &f_test_navmrdvr_device_info, sizeof(NAV_PARTIAL_DEVICE_INFO));

        if(f_test_mrdvr_parambag_values[array_indx].testcase_id == NAVMRDVR_TESTCASE_179)
        {
            device_info->upnp_wrap_client_handle = 0;
        }

        if(f_test_mrdvr_parambag_values[array_indx].testcase_id == NAVMRDVR_TESTCASE_180)
        {
            device_info->cds_service_handle = 0;
        }

        if(f_test_mrdvr_parambag_values[array_indx].testcase_id != NAVMRDVR_TESTCASE_181)
        {
            /* Update Device Information */
            browsing_params[indx].type                        = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO;
            browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
            browsing_params[indx].data.aggr_data.data         = device_info;
            browsing_params[indx].data.aggr_data.data_len     = sizeof(NAV_PARTIAL_DEVICE_INFO);
            indx++;
        }

        if(f_test_mrdvr_parambag_values[array_indx].testcase_id != NAVMRDVR_TESTCASE_182)
        {
            /* Update Accept Language */
            browsing_params[indx].type                        = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
            browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_STRING;
            browsing_params[indx].data.string_data.string     = (PARAMBAG_UBYTE *)f_test_mrdvr_parambag_values[array_indx].language;
            browsing_params[indx].data.string_data.string_len = sizeof(TEST_NAVMRDVR_LANG_ENG);
            indx++;
        }

        if(f_test_mrdvr_parambag_values[array_indx].testcase_id != NAVMRDVR_TESTCASE_183)
        {
            /* Update Device Type */
            browsing_params[indx].type                        = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
            browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_INT;
            browsing_params[indx].data.int_value              = (PARAMBAG_ULONG)f_test_mrdvr_parambag_values[array_indx].device_type;
            indx++;
        }

        if(f_test_mrdvr_parambag_values[array_indx].testcase_id != NAVMRDVR_TESTCASE_184)
        {
            /* Set sort criteria */
            browsing_params[indx].type                        = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
            browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
            browsing_params[indx].data.aggr_data.data         = (void *) &sort_criteria;
            browsing_params[indx].data.aggr_data.data_len     = sizeof(NAV_PARAM_SORT_CRITERIA);
            indx++;
        }

        /* API to set parameters */
        parambag_status = PARAMBAG_API_SetParameter(*param_bag, 
                                                    browsing_params, indx);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowSetParambagReqValues",
                "!!!!! PARAMBAG_API_SetParameter - Failed, parambag_status:[%u]",
                parambag_status));
            break;
        }

    }while(0);

    if(NULL != device_info)
    {
        NAV_PORT_free(device_info);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMRDVR_BrowSetParambagReqValues", 
        "EXIT, parambag_status=[%u]", parambag_status));

    return(parambag_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_BrowDestroyHandles
*
*  Description     : Function to destroy parambag/Browse/Resp handles
*
*  Parameters      : [IN] PARAMBAG_PARAMETER_BAG param_bag,
*                    [IN] NAV_OPERATION_HANDLE   browse_handle,
*                    [IN] NAV_ULONG              resp_handle
*
*  Returns         : STATUS - OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMRDVR_BrowDestroyHandles(
                                        PARAMBAG_PARAMETER_BAG param_bag,
                                        NAV_OPERATION_HANDLE   browse_handle,
                                        NAV_ULONG              resp_handle)
{
    STATUS              status           = OK;
    PARAMBAG_API_STATUS parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS      navigator_status = NAV_STATUS_NOT_OK;
    NAVT_STATUS         navtool_status   = NAVT_STATUS_NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_BrowDestroyHandles", "Entry"));


    if(PARAMBAG_INVALID_HANDLE != param_bag)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_NAVMRDVR_BrowDestroyHandles",
            "Destroying parambag handle, param_bag:%u", param_bag));

        /* API to destroy parambag handle */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowDestroyHandles",
                "!!!!! PARAMBAG_API_ParameterBagDestroy FAILED, parambag_status:[%u]",
                parambag_status));
            status = NOT_OK;
        }
    }

    if(NAV_INVALID_HANDLE != browse_handle)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_NAVMRDVR_BrowDestroyHandles",
            "Destroying Browse Session, browse_handle:%u", browse_handle));

        /* To Destroy Browse session */
        navigator_status = NAVIGATOR_API_BrowseDestroySession(browse_handle);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowDestroyHandles",
                "!!!!! NAVIGATOR_API_BrowseDestroySession FAILED, navigator_status:[%u]",
                navigator_status));
            status = NOT_OK;
        }
    }

    if(NAVT_INVALID_NUM != resp_handle)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_NAVMRDVR_BrowDestroyHandles",
            "Destroying Resp Handle, resp_handle:%u", resp_handle));

        /* To Destroy response handle */
        navtool_status = NAVTOOLS_API_DestroyRespHandle(resp_handle);
        if(NAVT_STATUS_OK != navtool_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowDestroyHandles",
                "!!!!! NAVTOOLS_API_DestroyRespHandle FAILED, navtool_status:[%u]",
                navtool_status));
            status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMRDVR_BrowDestroyHandles", "Exit, status=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_BrowsPerformBrowseOperation
*
*  Description     : Function to initiate browse operation & to get resp handle
*
*  Parameters      : [OUT]  NAV_OPERATION_HANDLE      *browse_handle,
*                    [IN]   PARAMBAG_PARAMETER_BAG    param_bag,
*                    [IN]   TEST_NAVMRDVR_BROWSE_DATA *browse_data
*
*  Returns         : NAV_API_STATUS -> NAV_STATUS_OK / NAV_STATUS_NOT_OK
*
*******************************************************************************/
static NAV_API_STATUS Test_NAVMRDVR_BrowsPerformBrowseOperation(
                                        NAV_OPERATION_HANDLE      *browse_handle,
                                        PARAMBAG_PARAMETER_BAG    param_bag,
                                        TEST_NAVMRDVR_BROWSE_DATA *browse_data)
{
    NAV_API_STATUS       navigator_status    =   NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST   browse_request      =   {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_BrowsPerformBrowseOperation", "Entry"));
    do
    {
        if((NULL == browse_handle) ||
           (NULL == browse_data))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowsPerformBrowseOperation", "!!!!!NULL params"));
            navigator_status = NAV_STATUS_INVALID_PARAMS;
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMRDVR_BrowsPerformBrowseOperation",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* API to Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(browse_handle,
                                    param_bag, Test_NAVMRDVR_BrowsingCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowsPerformBrowseOperation",
                "$$$$$$$ NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        browse_request.object_id                        = browse_data->browse_req.object_id_str;
        browse_request.starting_index                   = browse_data->browse_req.starting_index;
        browse_request.requested_count                  = browse_data->browse_req.requested_count;
        browse_request.browse_flag                      = browse_data->browse_req.browse_flag;
        browse_request.property_filters.no_of_values    = browse_data->browse_req.no_of_values;
        browse_request.property_filters.filter_type     = browse_data->browse_req.filter_type;
        browse_request.browse_filter.number_of_filters  = 0;
        browse_request.browse_filter.filter             = NULL;
        browse_request.application_mem.allocated_memory = NULL;
        browse_request.application_mem.allocate_size    = 0;

        browse_data->user_ctx.browse_handle = *browse_handle;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMRDVR_BrowsPerformBrowseOperation", 
            "NAVIGATOR_API_Browse() Called"));

        /* API to browse and to get the resp handle from Cb func */
        navigator_status = NAVIGATOR_API_Browse(*browse_handle, 
                                                param_bag, 
                                                &browse_request, 
                                                (NAV_USER_COOKIE)&(browse_data->user_ctx));
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowsPerformBrowseOperation",
                "$$$$$$$ NAVIGATOR_API_Browse(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        CoreDroidSemPend(TEST_NAVMRDVR_BROWSE_TIMEOUT);
        OSTimeDly(50);

        if(NAV_STATUS_OK != f_test_navmrdvr_cb_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowsPerformBrowseOperation",
                "!!!!! Callback status is failed, cb_status=[%u]",
                f_test_navmrdvr_cb_status));

            navigator_status = NAV_STATUS_INVALID_PARAMS;
            break;
        }

        navigator_status = NAV_STATUS_OK;

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMRDVR_BrowsPerformBrowseOperation",
        "Exit, navigator_status=[%u]", navigator_status));

    return(navigator_status);
}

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
static STATUS Test_NAVMRDVR_BrowGetStringValue(
                                        NAVT_ULONG              resp_handle,
                                        NAVT_ULONG              arg_index,
                                        NAVT_REQ_PROPERTY_TYPE  property,
                                        uint8_t                 *buffer)
{
    STATUS                    ret_status       = NOT_OK;
    NAVT_STATUS               navtool_status   = NAVT_STATUS_NOT_OK;
    SYSTEM_STATUS             sys_status       = SYSTEMSTRING_STATUS_FAILED;
    NAVT_REQUESTED_DATA_TYPES data             = {0};
    uint32_t                  str_length       = 0;
    
    do
    {
        if(NULL == buffer)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowGetStringValue", "!!!!!NULL buffer"));
            break;
        }
        
        /* Navtool API to get parameter by its indx value */
        navtool_status = NAVTOOLS_API_GetParameter_AtIndex( resp_handle,
                                                            arg_index, 1, 
                                                            property,
                                                            DATATYPE_SYSTEM_STRING,
                                                            &data);
        if(NAVT_STATUS_OK != navtool_status)
        {
            break;
        }

        /* To get string value by passing its string handle */
        sys_status = SYSTEMSTRING_GetBytes( data.sys_string,
                                            SYSTEMSTRING_ENCODING_UNCHANGED,
                                            NAV_MAX_STR_LEN,
                                            &str_length,
                                            buffer);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowGetStringValue",
                "!!!!!SYSTEMSTRING_GetBytes() Failed,  sys_status=[%u]", 
                sys_status));
            break;
        }

        ret_status = OK;
            
    }while(0);

    return(ret_status);
}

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
void Test_NAVMRDVR_BrowSetDeviceInfo(NAV_PARTIAL_DEVICE_INFO *partial_device_info)
{
    memcpy(&f_test_navmrdvr_device_info, partial_device_info, sizeof(NAV_PARTIAL_DEVICE_INFO));
}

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
void Test_NAVMRDVR_BrowSetPvrObjId(NAV_UBYTE *pvr_ObjId)
{
    strcpy(f_test_navmrdvr_pvr_obj_id, pvr_ObjId);
}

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
STATUS Test_NAVMRDVR_BrowGetObjectId(TEST_NAVMRDVR_REQ_TYPE req_type, void * value)
{
    STATUS                    ret_status       = NOT_OK;
    STATUS                    status           = NOT_OK;
    NAV_API_STATUS            navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_API_STATUS       parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAVT_STATUS               navtool_status   = NAVT_STATUS_NOT_OK;
    NAV_ULONG                 resp_handle      = NAV_INVALID_HANDLE;
    NAV_OPERATION_HANDLE      browse_handle    = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG    param_bag        = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMRDVR_BROWSE_DATA browse_data;
    NAV_ULONG                 indx             = 0;
    uint8_t                   title_buffer[NAV_MAX_STR_LEN] = {0};
    uint8_t                   objId_buffer[NAV_MAX_STR_LEN] = {0};
    NAVT_REQUESTED_DATA_TYPES data             = {0};
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_BrowGetObjectId", "ENTRY"));

    do
    {
        if(NULL == value)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowGetObjectId", "!!!!!NULL value"));
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMRDVR_BROWSE_DATA));

        /* Function to Create and set parameters to its default values
         * for catalogue browsing 
         */
        parambag_status = Test_NAVMRDVR_BrowCreateAndSetParambag(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        if((req_type == TEST_NAVMRDVR_PVR_OBJ_ID) ||
           (req_type == TEST_NAVMRDVR_EPG_OBJ_ID))
        {
            strcpy((char *)browse_data.browse_req.object_id_str, (char *)NAV_UPNP_ROOT_CONTAINER_ID);
        }

        if((req_type == TEST_NAVMRDVR_ITEM_OBJ_ID) ||
           (req_type == TEST_NAVMRDVR_ITEM_CH_NUM))
        {
            strcpy((char *)browse_data.browse_req.object_id_str, (char *)f_test_navmrdvr_pvr_obj_id);
        }
        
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

            status = Test_NAVMRDVR_BrowGetStringValue(resp_handle, indx, 
                                                      PARAM_TYPE_TITLE, 
                                                      title_buffer);
            if(OK != status)
            {
                break;
            }

            status = Test_NAVMRDVR_BrowGetStringValue(resp_handle, indx, 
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

            switch(req_type)
            {
                case TEST_NAVMRDVR_PVR_OBJ_ID:
                {
                    if(!strcmp((char *)title_buffer, (char *)TEST_NAVMRDVR_PVR_CONTAINER))
                    {
                        strcpy((char *)value, (char *)objId_buffer);

                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_NAVMRDVR_BrowGetObjectId",
                        "<<<< Copied PVR ObjId >>>>> f_test_navmrdvr_pvr_obj_id = [%s]",
                        (char *)value));
                        
                        ret_status = OK;
                    }
                }
                break;
                
                case TEST_NAVMRDVR_EPG_OBJ_ID:
                {
                    if(!strcmp((char *)title_buffer, (char *)TEST_NAVMRDVR_EPG_CONTAINER))
                    {
                        strcpy((char *)value, (char *)objId_buffer);

                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_NAVMRDVR_BrowGetObjectId",
                        "<<<< Copied EPG ObjId >>>>> f_test_navmrdvr_epg_obj_id = [%s]",
                        (char *)value));
                        
                        ret_status = OK;
                    }
                }
                break;
                
                case TEST_NAVMRDVR_ITEM_OBJ_ID:
                {
                    strcpy((char *)value, (char *)objId_buffer);

                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMRDVR_BrowGetObjectId",
                    "<<<< Copied Item ObjId >>>>> f_test_navmrdvr_item_obj_id = [%s]",
                    (char *)value));

                    ret_status = OK;
                }
                break;
                
                case TEST_NAVMRDVR_ITEM_CH_NUM:
                {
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

                    memcpy(value, &data.ulong_value, sizeof(NAV_ULONG));
                    ret_status = OK;
                }
                break;
            }

            if(OK == ret_status)
            {
                break;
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
#if 0
/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_BrowGetObjectId
*
*  Description     : Function to get initial object-id values to global variable
*
*  Parameters      : [IN] NAV_UBYTE *obj_Id
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMRDVR_BrowGetObjectId(NAV_UBYTE *obj_Id)
{
    STATUS                    ret_status       = NOT_OK;
    NAV_API_STATUS            navigator_status = NAV_STATUS_NOT_OK;
    NAVT_STATUS               navtool_status   = NAVT_STATUS_NOT_OK;
    PARAMBAG_API_STATUS       parambag_status  = PARAMBAG_STATUS_NOT_OK;
    SYSTEM_STATUS             sys_status       = SYSTEMSTRING_STATUS_FAILED;
    NAV_ULONG                 resp_handle      = NAV_INVALID_HANDLE;
    NAV_OPERATION_HANDLE      browse_handle    = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG    param_bag        = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMRDVR_BROWSE_DATA browse_data      = {0};
    NAV_UBYTE                 indx             = 0;
    uint32_t                  title_Length     = 0;
    uint8_t                   title_buffer[NAV_MAX_STR_LEN] = {0};
    uint32_t                  objId_Length     = 0;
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
        browse_data.browse_req.filter_type[0]   = NAV_FILTER_OBJECT_ID;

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

            /* Navtool API to get parameter by its indx value */
            navtool_status = NAVTOOLS_API_GetParameter_AtIndex(resp_handle,
                                                indx, 1,
                                                PARAM_TYPE_TITLE,
                                                DATATYPE_SYSTEM_STRING, &data);
            
            if(NAVT_STATUS_OK != navtool_status)
            {
                ret_status = NOT_OK;
                break;
            }

            /* To get string value by passing its string handle */
            sys_status = SYSTEMSTRING_GetBytes( data.sys_string,
                                                SYSTEMSTRING_ENCODING_UNCHANGED,
                                                NAV_MAX_STR_LEN,
                                                &title_Length,
                                                title_buffer);
            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMRDVR_BrowGetObjectId",
                    "!!!!!SYSTEMSTRING_GetBytes() Failed,  sys_status=[%u]", 
                    sys_status));
                ret_status = NOT_OK;
            }

            /* Navtool API to get parameter by its indx value */
            navtool_status = NAVTOOLS_API_GetParameter_AtIndex(resp_handle,
                                                indx, 1,
                                                PARAM_TYPE_OBJECT_ID,
                                                DATATYPE_SYSTEM_STRING, &data);
            
            if(NAVT_STATUS_OK != navtool_status)
            {
                ret_status = NOT_OK;
                break;
            }

            /* To get string value by passing its string handle */
            sys_status = SYSTEMSTRING_GetBytes( data.sys_string,
                                                SYSTEMSTRING_ENCODING_UNCHANGED,
                                                NAV_MAX_STR_LEN,
                                                &objId_Length,
                                                objId_buffer);
            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMRDVR_BrowGetObjectId",
                    "!!!!!SYSTEMSTRING_GetBytes() Failed,  sys_status=[%u]", 
                    sys_status));
                ret_status = NOT_OK;
            }

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowGetObjectId", "title_buffer=[%s], objId_buffer[%s]",
                title_buffer, objId_buffer));

            if(!strcmp((char *)obj_Id, (char *)f_test_navmrdvr_pvr_obj_id))
            {
                strcpy((char *)f_test_navmrdvr_item_obj_id, (char *)objId_buffer);

                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowGetObjectId",
                "<<<< Copied Item ObjId >>>>> f_test_navmrdvr_item_obj_id = [%s]",
                f_test_navmrdvr_item_obj_id));
                    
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
*  Function Name   : Test_NAVMRDVR_BrowGetInitialValues
*
*  Description     : Function to get device information and object-id values
*
*  Parameters      : NONE
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMRDVR_BrowGetInitialValues()
{
    STATUS                      status                  =   NOT_OK;
    NAV_API_STATUS              navigator_status        =   NAV_STATUS_NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_BrowGetInitialValues", "ENTRY"));

    do
    {
        if(f_test_navmrdvr_discovery_flag == NAV_TRUE)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowGetInitialValues",
                "<<< Initial Values are already got >>>"));
            
            status = OK;
            break;
        }

        /* Function to do device discovery and to get partial device info */
        status = Test_NAVMRDVR_DiscoveryGetPartialDeviceInfo(
                                            &f_test_navmrdvr_discovery_handle,
                                            &f_test_navmrdvr_device_info);        
        if(OK != status)
        {
            break;
        } 

        /* Function to get PVR object-id to the global variable */
        status = Test_NAVMRDVR_BrowGetObjectId(TEST_NAVMRDVR_PVR_OBJ_ID,
                                        (void *)f_test_navmrdvr_pvr_obj_id);
        if(OK != status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMRDVR_BrowGetInitialValues",
            "<<< f_test_navmrdvr_pvr_obj_id : %s >>>",
            f_test_navmrdvr_pvr_obj_id));

        /* Function to get EPG object-id to the global variable */
        status = Test_NAVMRDVR_BrowGetObjectId(TEST_NAVMRDVR_EPG_OBJ_ID,
                                         (void *)f_test_navmrdvr_epg_obj_id);
        if(OK != status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMRDVR_BrowGetInitialValues",
            "<<< f_test_navmrdvr_epg_obj_id : %s >>>",
            f_test_navmrdvr_epg_obj_id));
        
        /* Function to get Video-item object-id to the global variable */
        status = Test_NAVMRDVR_BrowGetObjectId(TEST_NAVMRDVR_ITEM_OBJ_ID,
                                        (void *)f_test_navmrdvr_item_obj_id);
        if(OK != status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMRDVR_BrowGetInitialValues",
            "<<< f_test_navmrdvr_item_obj_id : %s >>>",
            f_test_navmrdvr_item_obj_id));

        f_test_navmrdvr_discovery_flag = NAV_TRUE;
 
    }while(0);

    if((OK != status) && 
       (f_test_navmrdvr_discovery_handle != NAV_INVALID_HANDLE))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMRDVR_BrowGetInitialValues",
            "DEVICE DISCOVERY STOP --- NAVIGATOR_API_DeviceDiscoveryStop()"));

        /* API to stop the device discovery */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStop(f_test_navmrdvr_discovery_handle);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowGetInitialValues", 
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStop--FAILED, navigator_status:[%u]",
                navigator_status));
            status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMRDVR_BrowGetInitialValues", "EXIT, status=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_BrowTestcaseValidation
*
*  Description     : Function to validate the results
*
*  Parameters      : [IN] NAV_ULONG                     testcase_id,
*                    [IN] NAVT_REQ_PROPERTY_DATA_TYPE   resp_data_type,
*                    [IN] NAV_ULONG                     prop_cnt,
*                    [IN] NAVT_REQUESTED_DATA_TYPES     *data
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMRDVR_BrowTestcaseValidation(
                                    NAV_ULONG                   testcase_id,
                                    NAVT_REQ_PROPERTY_DATA_TYPE resp_data_type,
                                    NAV_ULONG                   prop_cnt,
                                    NAVT_REQUESTED_DATA_TYPES   *data)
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
        "Test_NAVMRDVR_BrowTestcaseValidation", "ENTRY"));
    do
    {
        if(data == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowTestcaseValidation", "!!!!!NULL data"));
            break;
        }

        for(lp_cnt = 0; lp_cnt < prop_cnt; lp_cnt++)
        {
            switch(resp_data_type)
            {

                case DATATYE_CHAR:
                {
                    printf("\n <<<<<< RESULT : DATATYE_CHAR[%u], prop_cnt:%lu >>>>>>\n",
                        data[lp_cnt].char_value, prop_cnt);
                    
                    status = OK;
                }
                break;
                
                case DATATYPE_ULONG:
                {
                    printf("\n <<<<<< RESULT : DATATYPE_ULONG[%lu], prop_cnt:%lu >>>>>>\n",
                        data[lp_cnt].ulong_value, prop_cnt);
                    
                    status = OK;
                }
                break;
                
                case DATATYPE_BOOL:
                {
                    printf("\n <<<<<< RESULT : DATATYPE_BOOL[%u], prop_cnt:%lu >>>>>>\n",
                        data[lp_cnt].bool_value, prop_cnt);
                    
                    status = OK;
                }
                break;
                
                case DATATYPE_SYSTEM_TIMEDATE:
                {
                    printf("\n <<<<<< RESULT : DATATYPE_SYSTEM_TIMEDATE[%u], prop_cnt:%lu >>>>>>\n",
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
                            "Test_NAVMRDVR_BrowTestcaseValidation",
                            "!!!!!SYSTEMSTRING_GetBytes() Failed,  sys_status:[%u], actualLength:[%u]", 
                            sys_status, actualLength));
                        break;
                    }

                    printf("\n <<<<<< RESULT : DATATYPE_SYSTEM_STRING[%s], prop_cnt:%lu >>>>>>\n",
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
                            "Test_NAVMRDVR_BrowTestcaseValidation",
                            "!!!!!SYSTEMLOCATOR_GetIntegerProperty() Failed, NETWORK_ID  sys_status:[%u]", 
                            sys_status));
                    }

                    sys_status = SYSTEMLOCATOR_GetIntegerProperty(data[lp_cnt].sys_locator,
                       SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, &transport_id);
                    
                    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_NAVMRDVR_BrowTestcaseValidation",
                            "!!!!!SYSTEMLOCATOR_GetIntegerProperty() Failed,  TRANSPORT_STREAM_ID sys_status:[%u]", 
                            sys_status));
                    }

                    sys_status = SYSTEMLOCATOR_GetIntegerProperty(data[lp_cnt].sys_locator,
                       SYSTEMLOCATOR_PROPID_I_SERVICE_ID, &service_id);

                    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_NAVMRDVR_BrowTestcaseValidation",
                            "!!!!!SYSTEMLOCATOR_GetIntegerProperty() Failed, SERVICE_ID sys_status:[%u]", 
                            sys_status));
                    }
                   
                    printf("\n <<<<<< RESULT : DATATYPE_SYSTEM_LOCATOR_SERVICE: %u:%u:%u, prop_cnt:%lu >>>>>>\n",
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
                            "Test_NAVMRDVR_BrowTestcaseValidation",
                            "!!!!!SYSTEMLOCATOR_GetIntegerProperty() Failed, NETWORK_ID  sys_status:[%u]", 
                            sys_status));
                    }
            
                    sys_status = SYSTEMLOCATOR_GetIntegerProperty(data[lp_cnt].sys_locator,
                       SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, &transport_id);
                    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_NAVMRDVR_BrowTestcaseValidation",
                            "!!!!!SYSTEMLOCATOR_GetIntegerProperty() Failed, TRANSPORT_STREAM_ID  sys_status:[%u]", 
                            sys_status));
                    }

                    sys_status = SYSTEMLOCATOR_GetIntegerProperty(data[lp_cnt].sys_locator,
                       SYSTEMLOCATOR_PROPID_I_SERVICE_ID, &service_id);
                    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_NAVMRDVR_BrowTestcaseValidation",
                            "!!!!!SYSTEMLOCATOR_GetIntegerProperty() Failed, SERVICE_ID  sys_status:[%u]", 
                            sys_status));
                    }

                    sys_status = SYSTEMLOCATOR_GetIntegerProperty(data[lp_cnt].sys_locator,
                       SYSTEMLOCATOR_PROPID_I_EVENT_ID, &event_id);

                    if(SYSTEMLOCATOR_STATUS_OK != sys_status)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                            "Test_NAVMRDVR_BrowTestcaseValidation",
                            "!!!!!SYSTEMLOCATOR_GetIntegerProperty() Failed,  EVENT_ID sys_status:[%u]", 
                            sys_status));
                    }
                   
                    printf("\n <<<<<< RESULT : DATATYPE_SYSTEM_LOCATOR_PROGRAMME: %u:%u:%u:%u, prop_cnt:%lu >>>>>>\n",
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
                    
                    printf("\n <<<<<< RESULT : DATATYPE_SYSTEM_LOCATOR_GENERIC_URI:[%s], prop_cnt:%lu >>>>>>\n", str_value, prop_cnt);

                    //SYSTEMLOCATOR_Delete(data[lp_cnt].sys_locator);

                    status = OK;
                }
                break;

                default:
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_NAVMRDVR_BrowTestcaseValidation",
                        "!!!!!Default case"));
                    status = OK;
                }
                break;
            }
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMRDVR_BrowTestcaseValidation", "EXIT, status=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_BrowGetParameterAtIndex
*
*  Description     : Function to get and validate results
*
*  Parameters      : [IN] NAVT_ULONG                    resp_handle,
*                    [IN] NAVT_ULONG                    indx,
*                    [IN] NAVT_REQ_PROPERTY_TYPE        property,
*                    [IN] NAVT_REQ_PROPERTY_DATA_TYPE   resp_data_type,
*                    [IN] NAV_ULONG                     testcase_id
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMRDVR_BrowGetParameterAtIndex(
                            NAVT_ULONG                  resp_handle,
                            NAVT_ULONG                  indx,
                            NAVT_REQ_PROPERTY_TYPE      property,
                            NAVT_REQ_PROPERTY_DATA_TYPE resp_data_type,
                            NAV_ULONG                   testcase_id)
{ 
    STATUS                      ret_status     = NOT_OK;
    NAVT_STATUS                 navtool_status = NAVT_STATUS_NOT_OK;
    NAVT_REQUESTED_DATA_TYPES   *data          = NULL;
    NAV_ULONG                   prop_cnt       = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_BrowGetParameterAtIndex", "ENTRY"));

    do
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMRDVR_BrowGetParameterAtIndex",
            "NAVTOOLS_API_GetProperty_count() Called"));

        /* Navtool API to get its property count */
        navtool_status = NAVTOOLS_API_GetProperty_count(resp_handle, indx,
                                                        property, &prop_cnt);
        if((NAVT_STATUS_OK != navtool_status) || (0 == prop_cnt))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowGetParameterAtIndex",
                "!!!!!NAVTOOLS_API_GetProperty_count() Failed, navtool_status:%u, prop_cnt:%u", 
                navtool_status, prop_cnt));
            break;
        }

        data = NAV_PORT_malloc(sizeof(NAVT_REQUESTED_DATA_TYPES) * prop_cnt);
        if(NULL == data)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowGetParameterAtIndex", 
                "!!!!!Memory allocation Failed --> data"));
            break;
        }

        memset(data, 0x00, sizeof(NAVT_REQUESTED_DATA_TYPES) * prop_cnt);
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMRDVR_BrowGetParameterAtIndex",
            "NAVTOOLS_API_GetParameter_AtIndex() Called"));

        /* Navtool API to get parameter by its indx value */
        navtool_status = NAVTOOLS_API_GetParameter_AtIndex(resp_handle,
                                                    indx, prop_cnt,
                                                    property, resp_data_type, 
                                                    data);

        if(NAVT_STATUS_OK != navtool_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_BrowGetParameterAtIndex",
                "!!!!!NAVTOOLS_API_GetParameter_AtIndex() Failed, navtool_status=[%u]", 
                navtool_status));
            break;
        }

        /* Function to validate the results */
        ret_status = Test_NAVMRDVR_BrowTestcaseValidation(testcase_id,
                                                          resp_data_type, 
                                                          prop_cnt,
                                                          data);
        if(OK != ret_status)
        {
            break;
        }

    }while(0);

    if(NULL != data)
    {
        NAV_PORT_free(data);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_BrowGetParameterAtIndex", "EXIT, ret_status:[%u]",
        ret_status));

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDR_BrowTestcaseExitDebug
*
*  Description     : Function to print testcase status
*
*  Parameters      :  [IN] NAV_UBYTE  *func_name, 
*                     [IN] STATUS    ret_status
*
*  Returns         : NONE
*
*******************************************************************************/
static void Test_NAVMRDR_BrowTestcaseExitDebug(NAV_UBYTE  *func_name, 
                                               STATUS     ret_status,
                                               NAV_ULONG  testcase_id)
{
    if(OK == ret_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            (char *)func_name, 
            "############# TESTCASE PASSED ############# testcase_id:%u, ret_status:%u", 
            testcase_id, ret_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            (char *)func_name, 
            "############# TESTCASE FAILED ############# testcase_id:%u, ret_status:%u", 
            testcase_id, ret_status));
    }
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_BrowGetIndxOfTheReqItem
*
*  Description     : Function to get indx value of the required video item
*
*  Parameters      : [IN]  NAV_ULONG    resp_handle,
*                    [IN]  NAV_ULONG    total_items,
*                    [IN]  NAV_UBYTE    *req_item,
*                    [OUT] NAV_ULONG    *indx
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMRDVR_BrowGetIndxOfTheReqItem( NAV_ULONG resp_handle,
                                                     NAV_ULONG total_items,
                                                     NAV_UBYTE *req_item,
                                                     NAV_ULONG *indx)
{
    NAV_ULONG                 no_of_item     = 0;
    NAVT_STATUS               navtool_status = NAVT_STATUS_NOT_OK;
    STATUS                    ret_status     = NOT_OK;
    SYSTEM_STATUS             sys_status     = SYSTEMSTRING_STATUS_FAILED;
    NAVT_REQUESTED_DATA_TYPES data           = {0};
    uint32_t                  actualLength   = 0;
    uint8_t                   buffer[256]    = {0};

    if((NULL != req_item) && (NULL != indx))
    {
        for(no_of_item = 0; no_of_item < total_items; no_of_item++)
        {
            /* Navtool API to get parameter by its indx value */
            navtool_status = NAVTOOLS_API_GetParameter_AtIndex(resp_handle,
                                                        no_of_item, 1,
                                                        PARAM_TYPE_TITLE,
                                                        DATATYPE_SYSTEM_STRING, 
                                                        &data);
            if(NAVT_STATUS_OK != navtool_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMRDVR_BrowGetIndxOfTheReqItem",
                    "!!!!!NAVTOOLS_API_GetParameter_AtIndex() Failed for indx=[%u],  navtool_status=[%u]", 
                    no_of_item, navtool_status));
                ret_status = NOT_OK;
                break;
            }

            memset(buffer, 0, NAV_MAX_STR_LEN);

            /* To get string value by passing its string handle */
            sys_status = SYSTEMSTRING_GetBytes( data.sys_string,
                                                SYSTEMSTRING_ENCODING_UNCHANGED,
                                                NAV_MAX_STR_LEN,
                                                &actualLength,
                                                buffer);
            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMRDVR_BrowGetIndxOfTheReqItem",
                    "!!!!!SYSTEMSTRING_GetBytes() Failed,  sys_status=[%u]", 
                    sys_status));
                ret_status = NOT_OK;
                break;
            }

            if(!strcmp((char *)buffer, (char *)req_item))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMRDVR_BrowGetIndxOfTheReqItem",
                    "***** REQ VIDEO FILE IS PRESENT, [%s] *****", buffer));
                ret_status = OK;
                *indx = no_of_item;
                break;
            }

            if((total_items - 1) == no_of_item)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMRDVR_BrowGetIndxOfTheReqItem",
                    "!!!!!! Req video file is not present"));
            }
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMRDVR_BrowGetIndxOfTheReqItem",
            "!!!!!! Null params -> req_item (or) indx"));
    }

    return(ret_status);
}


/* GLOBAL FUNCTION IMPLEMENTATIONS */

            /*******************************************************************
            *               MRDVR - CATALOGUE BROWSING Testcases
            *******************************************************************/

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_101_BrowGetContMetadataForFilterTypeAll
*
*  Description     : Testcase to browse content metadata by set filter
*                    type as NAV_FILTER_ALL
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Initiate browse operation for container and NAV_FILTER_ALL
*                       & get resp handle using
*                       Test_NAVMRDVR_BrowsPerformBrowseOperation()
*                    4)Get & validate results using 
*                       Test_NAVMRDVR_BrowGetParameterAtIndex()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-4 shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_101_BrowGetContMetadataForFilterTypeAll(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;
    TEST_NAVMRDVR_BROWSE_DATA   browse_data;
    NAV_UBYTE                   indx             = 0;
    NAV_UBYTE                   count            = 0;

    TEST_NAVMRDVR_INDX_PARAMS   indx_params[] =
    {
        {NULL,  0,  0,  PARAM_TYPE_OBJECT_ID,   DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0,  PARAM_TYPE_PARENT_ID,   DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0,  PARAM_TYPE_RESTRICTED,  DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0,  PARAM_TYPE_SEARCHABLE,  DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0,  PARAM_TYPE_TITLE,       DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0,  PARAM_TYPE_CLASS,       DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0,  PARAM_TYPE_CHILD_COUNT, DATATYPE_ULONG}
    };

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_101_BrowGetContMetadataForFilterTypeAll", 
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMRDVR_BROWSE_DATA));
        
        /* Function to Create and set parameters to its default values
         * for catalogue browsing 
         */
        parambag_status = Test_NAVMRDVR_BrowCreateAndSetParambag(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        if(testcase_id == NAVMRDVR_TESTCASE_101)
        {
            /* To copy ROOT container obj-id */
            strcpy((char *)browse_data.browse_req.object_id_str, 
                   (char *)NAV_UPNP_ROOT_CONTAINER_ID);
        }

        if(testcase_id == NAVMRDVR_TESTCASE_102)
        {
            /* To copy PVR container obj-id */
            strcpy((char *)browse_data.browse_req.object_id_str, 
                   (char *)f_test_navmrdvr_pvr_obj_id);
        }
        
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = 1;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_METADATA;
        browse_data.browse_req.no_of_values     = 1;
        browse_data.browse_req.filter_type[0]   = NAV_FILTER_ALL;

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

        for(count = 0; count < 6; count++)
        {
            /* Function to get and validate results */
            ret_status =  Test_NAVMRDVR_BrowGetParameterAtIndex(resp_handle, indx, 
                                        indx_params[count].prop_type,
                                        indx_params[count].resp_data_type,
                                        testcase_id);
            if(OK != ret_status)
            {
                break;
            }
        }

    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_103_BrowGetContMetadataForSpecificFilterType
*
*  Description     : Testcase to browse content metadata for the specific 
*                    filter types
*
*                  [Steps]:
*                    1) Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2) Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Initiate browse operation for container for individual prop
*                       & get resp handle using
*                       Test_NAVMRDVR_BrowsPerformBrowseOperation()
*                    4)Get & validate results using 
*                       Test_NAVMRDVR_BrowGetParameterAtIndex()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-4 shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_103_BrowGetContMetadataForSpecificFilterType(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;
    TEST_NAVMRDVR_BROWSE_DATA   browse_data;
    NAV_UBYTE                   indx             = 0;
    NAV_UBYTE                   count            = 0;

    TEST_NAVMRDVR_INDX_PARAMS   indx_params[] =
    {
        {NULL,  0,  NAV_FILTER_OBJECT_ID,   PARAM_TYPE_OBJECT_ID,   DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_PARENT_ID,   PARAM_TYPE_PARENT_ID,   DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_RESTRICTED,  PARAM_TYPE_RESTRICTED,  DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_SEARCHABLE,  PARAM_TYPE_SEARCHABLE,  DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_TITLE,       PARAM_TYPE_TITLE,       DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_CLASS,       PARAM_TYPE_CLASS,       DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_CHILD_COUNT, PARAM_TYPE_CHILD_COUNT, DATATYPE_ULONG},
    };

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_103_BrowGetContMetadataForSpecificFilterType",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMRDVR_BROWSE_DATA));

        /* Function to Create and set parameters to its default values
         * for catalogue browsing 
         */
        parambag_status = Test_NAVMRDVR_BrowCreateAndSetParambag(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        if(testcase_id == NAVMRDVR_TESTCASE_103)
        {
            strcpy((char *)browse_data.browse_req.object_id_str, (char *)NAV_UPNP_ROOT_CONTAINER_ID);
        }

        if(testcase_id == NAVMRDVR_TESTCASE_104)
        {
            strcpy((char *)browse_data.browse_req.object_id_str, (char *)f_test_navmrdvr_pvr_obj_id);
        }

        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = 1;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_METADATA;
        browse_data.browse_req.no_of_values     = 1;

        browse_data.user_ctx.api_type  = NAV_API_TYPE_BROWSE;
        browse_data.user_ctx.ntfy_type = NAV_BROWSE_OK;

        for(count = 0; count < 6; count++)
        {
            browse_data.browse_req.filter_type[0] = indx_params[count].filter_type;

            /* Function to initiate browse operation & to get resp handle */
            navigator_status = Test_NAVMRDVR_BrowsPerformBrowseOperation(&browse_handle, 
                                                                    param_bag,
                                                                    &browse_data );
            if(NAV_STATUS_OK != navigator_status)
            {
                ret_status = NOT_OK;
                break;
            }

            resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle;

            /* Function to get and validate results */
            ret_status =  Test_NAVMRDVR_BrowGetParameterAtIndex(resp_handle, indx, 
                                        indx_params[count].prop_type,
                                        indx_params[count].resp_data_type,
                                        testcase_id);
            if(OK != ret_status)
            {
                break;
            }

            /* Function to destroy parambag/Browse/Resp handles */
            ret_status = Test_NAVMRDVR_BrowDestroyHandles(PARAMBAG_INVALID_HANDLE, 
                                                    browse_handle, resp_handle);
            if(OK != ret_status)
            {
                break;
            }

            browse_handle = NAV_INVALID_HANDLE;
            resp_handle   = NAVT_INVALID_NUM;
        }

    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }
    
    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_105_BrowRootDirectChildForAllFilterType
*
*  Description     : Testcase to browse ROOT container for its direct children
*                    flag by set filter as NAV_FILTER_ALL
*
*                  [Steps]:
*                    1) Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2) Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3) Initiate browse operation & get resp handle using
*                       Test_NAVMRDVR_BrowsPerformBrowseOperation()
*                    4)Get & validate results using 
*                       Test_NAVMRDVR_BrowGetParameterAtIndex()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-4 shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_105_BrowRootDirectChildForAllFilterType(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;
    TEST_NAVMRDVR_BROWSE_DATA   browse_data;
    NAV_UBYTE                   indx             = 0;
    NAV_UBYTE                   count            = 0;

    TEST_NAVMRDVR_INDX_PARAMS   indx_params[] =
    {
        {NULL,  0,  0,  PARAM_TYPE_OBJECT_ID,   DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0,  PARAM_TYPE_PARENT_ID,   DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0,  PARAM_TYPE_RESTRICTED,  DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0,  PARAM_TYPE_SEARCHABLE,  DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0,  PARAM_TYPE_TITLE,       DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0,  PARAM_TYPE_CLASS,       DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0,  PARAM_TYPE_CHILD_COUNT, DATATYPE_ULONG}
    };

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_105_BrowRootDirectChildForAllFilterType",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMRDVR_BROWSE_DATA));

        /* Function to Create and set parameters to its default values
         * for catalogue browsing 
         */
        parambag_status = Test_NAVMRDVR_BrowCreateAndSetParambag(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        strcpy((char *)browse_data.browse_req.object_id_str, (char *)NAV_UPNP_ROOT_CONTAINER_ID);
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = TEST_NAVMRDVR_MAX_REQCOUNT;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_DIRETCHILDREN;
        browse_data.browse_req.no_of_values     = 1;
        browse_data.browse_req.filter_type[0]   = NAV_FILTER_ALL;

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
                "NAVMRDVR_105_BrowRootDirectChildForAllFilterType",
                "<<<< Test_NAVMRDVR_BrowGetParameterAtIndex(), Indx:%u >>>>", indx));
            
            for(count = 0; count < 6; count++)
            {
                /* Function to get and validate results */
                ret_status =  Test_NAVMRDVR_BrowGetParameterAtIndex(resp_handle,
                                        indx, 
                                        indx_params[count].prop_type,
                                        indx_params[count].resp_data_type,
                                        testcase_id);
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

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }
    
    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_106_BrowRootDirectChildForSpecificFilterType
*
*  Description     : Testcase to browse ROOT container for its direct children
*                    flag by set specific filter types
*
*                  [Steps]:
*                    1) Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2) Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3) Initiate browse operation & get resp handle using
*                       Test_NAVMRDVR_BrowsPerformBrowseOperation()
*                    4)Get & validate results using 
*                       Test_NAVMRDVR_BrowGetParameterAtIndex()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-4 shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_106_BrowRootDirectChildForSpecificFilterType(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;
    TEST_NAVMRDVR_BROWSE_DATA   browse_data;
    NAV_UBYTE                   indx             = 0;
    NAV_UBYTE                   count            = 0;

    TEST_NAVMRDVR_INDX_PARAMS   indx_params[] =
    {
        {NULL,  0,  NAV_FILTER_OBJECT_ID,   PARAM_TYPE_OBJECT_ID,   DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_PARENT_ID,   PARAM_TYPE_PARENT_ID,   DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_RESTRICTED,  PARAM_TYPE_RESTRICTED,  DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_SEARCHABLE,  PARAM_TYPE_SEARCHABLE,  DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_TITLE,       PARAM_TYPE_TITLE,       DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_CLASS,       PARAM_TYPE_CLASS,       DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_CHILD_COUNT, PARAM_TYPE_CHILD_COUNT, DATATYPE_ULONG},
    };

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_106_BrowRootDirectChildForSpecificFilterType",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMRDVR_BROWSE_DATA));

        /* Function to Create and set parameters to its default values
         * for catalogue browsing 
         */
        parambag_status = Test_NAVMRDVR_BrowCreateAndSetParambag(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        strcpy((char *)browse_data.browse_req.object_id_str, (char *)NAV_UPNP_ROOT_CONTAINER_ID);
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = TEST_NAVMRDVR_MAX_REQCOUNT;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_DIRETCHILDREN;
        browse_data.browse_req.no_of_values     = 1;
        
        browse_data.user_ctx.api_type  = NAV_API_TYPE_BROWSE;
        browse_data.user_ctx.ntfy_type = NAV_BROWSE_OK;

        for(count = 0; count < 6; count++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_106_BrowRootDirectChildForSpecificFilterType",
                "<<<< Test_NAVMRDVR_BrowsPerformBrowseOperation(), Filter_type:%u >>>>",
                browse_data.browse_req.filter_type[0]));
            
            browse_data.browse_req.filter_type[0] = indx_params[count].filter_type;

            /* Function to initiate browse operation & to get resp handle */
            navigator_status = Test_NAVMRDVR_BrowsPerformBrowseOperation(&browse_handle, 
                                                                    param_bag,
                                                                    &browse_data );
            if(NAV_STATUS_OK != navigator_status)
            {
                ret_status = NOT_OK;
                break;
            }

            resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle;

            for(indx = 0; indx < f_test_navmrdvr_browse_response.number_returned; indx++)
            {
                /* Function to get and validate results */
                ret_status =  Test_NAVMRDVR_BrowGetParameterAtIndex(resp_handle,
                                        indx, 
                                        indx_params[count].prop_type,
                                        indx_params[count].resp_data_type,
                                        testcase_id);
                if(OK != ret_status)
                {
                    break;
                }
            }

            /* Function to destroy parambag/Browse/Resp handles */
            if(OK != Test_NAVMRDVR_BrowDestroyHandles(PARAMBAG_INVALID_HANDLE, 
                                                    browse_handle, resp_handle))
            {
                ret_status = NOT_OK;
                break;
            }

            browse_handle = NAV_INVALID_HANDLE;
            resp_handle   = NAVT_INVALID_NUM;

            if(OK != ret_status)
            {
                break;
            }
        }

    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }
    
    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_107_BrowPvrDirectChildForFilterTypeAll
*
*  Description     : Testcase to browse PVR container for its direct children
*                    flag by set filter as NAV_FILTER_ALL
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Initiate browse operation & get resp handle using
*                       Test_NAVMRDVR_BrowsPerformBrowseOperation()
*                    4)Get & validate results using 
*                       Test_NAVMRDVR_BrowGetParameterAtIndex()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-4 shall return status OK
* 
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_107_BrowPvrDirectChildForFilterTypeAll(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;
    NAV_USHORT                  starting_index   = 0;
    TEST_NAVMRDVR_BROWSE_DATA   browse_data;
    NAV_ULONG                   indx             = 0;
    NAV_UBYTE                   count            = 0;

    TEST_NAVMRDVR_INDX_PARAMS   indx_params[] =
    {
        {NULL,  0,  0, PARAM_TYPE_RESTRICTED,               DATATYPE_BOOL},
        {NULL,  0,  0, PARAM_TYPE_OBJECT_ID,                DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0, PARAM_TYPE_PARENT_ID,                DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0, PARAM_TYPE_TITLE,                    DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0, PARAM_TYPE_CLASS,                    DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0, PARAM_TYPE_CHANNEL_ID,               DATATYPE_SYSTEM_LOCATOR_SERVICE},
        {NULL,  0,  0, PARAM_TYPE_PROGRAM_ID,               DATATYPE_SYSTEM_LOCATOR_PROGRAMME},
        {NULL,  0,  0, PARAM_TYPE_SERIES_ID,                DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_RATING,                   DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0, PARAM_TYPE_RECORD_START_DATETIME,    DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  0, PARAM_TYPE_DURATION,                 DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  0, PARAM_TYPE_RES_SIZE,                 DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_CHANNEL_NR,               DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_CHANNEL_NAME,             DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0, PARAM_TYPE_DESCRIPTION,              DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0, PARAM_TYPE_SCHD_START_TIME,          DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  0, PARAM_TYPE_SCHD_END_TIME,            DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  0, PARAM_TYPE_SCHD_DURATION,            DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0, PARAM_TYPE_PAY_PERVIEW,              DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0, PARAM_TYPE_RECORD_DURATION,          DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  0, PARAM_TYPE_GENRE,                    DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_SERVICE_TYPE,             DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_BASE_TYPE,                DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_BOOKING_TIME,             DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  0, PARAM_TYPE_BOOKING_TYPE,             DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_BOOKING_DISK_QUOTA_NAME,  DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0, PARAM_TYPE_BOOKING_ACTIVE,           DATATYPE_BOOL},
        {NULL,  0,  0, PARAM_TYPE_BOOKING_KEEP,             DATATYPE_BOOL},
        {NULL,  0,  0, PARAM_TYPE_BOOKING_LOCK,             DATATYPE_BOOL},
        {NULL,  0,  0, PARAM_TYPE_REC_STATUS,               DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_REMINDER_STATUS,          DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_IS_SERIES_LINKED,         DATATYPE_BOOL},
        {NULL,  0,  0, PARAM_TYPE_IS_VIEWED,                DATATYPE_BOOL},
        {NULL,  0,  0, PARAM_TYPE_PDL_DOWNLOAD_STATUS,      DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_PUSH_LOCATOR,             DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0, PARAM_TYPE_SEARCHABLE,               DATATYPE_BOOL},
        {NULL,  0,  0, PARAM_TYPE_FECM_ID,                  DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_BOOKING_TIME_OFFSET,      DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_IS_PLAYING,               DATATYPE_BOOL},
        {NULL,  0,  0, PARAM_TYPE_CHILD_COUNT,              DATATYPE_ULONG}
    };

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_107_BrowPvrDirectChildForFilterTypeAll",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMRDVR_BROWSE_DATA));
        
        /* Function to Create and set parameters to its default values
         * for catalogue browsing 
         */
        parambag_status = Test_NAVMRDVR_BrowCreateAndSetParambag(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        strcpy((char *)browse_data.browse_req.object_id_str, (char *)f_test_navmrdvr_pvr_obj_id);
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = TEST_NAVMRDVR_MAX_REQCOUNT;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_DIRETCHILDREN;
        browse_data.browse_req.no_of_values     = 1;
        browse_data.browse_req.filter_type[0]   = NAV_FILTER_ALL;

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

        if(0 == f_test_navmrdvr_browse_response.number_returned)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "NAVMRDVR_108_BrowPvrDirectChildForSpecificFilterType",
                "!!!!!!None of the Items returned, number_returned:%lu", 
                f_test_navmrdvr_browse_response.number_returned));
            break;
        }

        /* Function to get indx value of the required video item */
/*        ret_status = Test_NAVMRDVR_BrowGetIndxOfTheReqItem(resp_handle,
                                            f_test_navmrdvr_browse_response.number_returned,
                                            f_test_navmrdvr_item_obj_id, &indx);

        if(OK != ret_status)
        {
            break;
        }
*/
        for(count = 0; count < 39; count++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_107_BrowPvrDirectChildForFilterTypeAll",
                "<<<<< Test_NAVMRDVR_BrowGetParameterAtIndex(), indx=[%u], prop_type=[%u] >>>>>",
                indx, indx_params[count].prop_type));

            /* Function to get and validate results */
            ret_status =  Test_NAVMRDVR_BrowGetParameterAtIndex(resp_handle,
                                                    0, 
                                                    indx_params[count].prop_type,
                                                    indx_params[count].resp_data_type,
                                                    testcase_id);
            if(OK != ret_status)
            {
                break;
            }
        }

    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }
    
    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_108_BrowPvrDirectChildForSpecificFilterType
*
*  Description     : Testcase to browse PVR container for its direct children
*                    flag by set specific filter types
*
*                  [Steps]:
*                    1) Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2) Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3) Initiate browse operation & get resp handle using
*                       Test_NAVMRDVR_BrowsPerformBrowseOperation()
*                    4)Get & validate results using 
*                       Test_NAVMRDVR_BrowGetParameterAtIndex()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-4 shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_108_BrowPvrDirectChildForSpecificFilterType(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;
    TEST_NAVMRDVR_BROWSE_DATA   browse_data;
    NAV_ULONG                   indx             = 0;
    NAV_UBYTE                   count            = 0;

    TEST_NAVMRDVR_INDX_PARAMS   indx_params[] =
    {
        {NULL,  0,  NAV_FILTER_RESTRICTED,              PARAM_TYPE_RESTRICTED,              DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_OBJECT_ID,               PARAM_TYPE_OBJECT_ID,               DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_PARENT_ID,               PARAM_TYPE_PARENT_ID,               DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_TITLE,                   PARAM_TYPE_TITLE,                   DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_CLASS,                   PARAM_TYPE_CLASS,                   DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_CHANNEL_ID,              PARAM_TYPE_CHANNEL_ID,              DATATYPE_SYSTEM_LOCATOR_SERVICE},
        {NULL,  0,  NAV_FILTER_PROGRAM_ID,              PARAM_TYPE_PROGRAM_ID,              DATATYPE_SYSTEM_LOCATOR_PROGRAMME},
        {NULL,  0,  NAV_FILTER_SERIES_ID,               PARAM_TYPE_SERIES_ID,               DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_RATING,                  PARAM_TYPE_RATING,                  DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_RECORD_START_DATETIME,   PARAM_TYPE_RECORD_START_DATETIME,   DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  NAV_FILTER_DURATION,                PARAM_TYPE_DURATION,                DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  NAV_FILTER_RES_SIZE,                PARAM_TYPE_RES_SIZE,                DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_CHANNEL_NR,              PARAM_TYPE_CHANNEL_NR,              DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_CHANNEL_NAME,            PARAM_TYPE_CHANNEL_NAME,            DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_DESCRIPTION,             PARAM_TYPE_DESCRIPTION,             DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_SCHD_START_TIME,         PARAM_TYPE_SCHD_START_TIME,         DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  NAV_FILTER_SCHD_END_TIME,           PARAM_TYPE_SCHD_END_TIME,           DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  NAV_FILTER_SCHD_DURATION,           PARAM_TYPE_SCHD_DURATION,           DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_PAY_PERVIEW,             PARAM_TYPE_PAY_PERVIEW,             DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_RECORD_DURATION,         PARAM_TYPE_RECORD_DURATION,         DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  NAV_FILTER_GENRE,                   PARAM_TYPE_GENRE,                   DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_SERVICE_TYPE,            PARAM_TYPE_SERVICE_TYPE,            DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_BASE_TYPE,               PARAM_TYPE_BASE_TYPE,               DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_BOOKING_TIME,            PARAM_TYPE_BOOKING_TIME,            DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  NAV_FILTER_BOOKING_TYPE,            PARAM_TYPE_BOOKING_TYPE,            DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_BOOKING_DISK_QUOTA_NAME, PARAM_TYPE_BOOKING_DISK_QUOTA_NAME, DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_BOOKING_ACTIVE,          PARAM_TYPE_BOOKING_ACTIVE,          DATATYPE_BOOL},
        {NULL,  0,  NAV_FILTER_BOOKING_KEEP,            PARAM_TYPE_BOOKING_KEEP,            DATATYPE_BOOL},
        {NULL,  0,  NAV_FILTER_BOOKING_LOCK,            PARAM_TYPE_BOOKING_LOCK,            DATATYPE_BOOL},
        {NULL,  0,  NAV_FILTER_REC_STATUS,              PARAM_TYPE_REC_STATUS,              DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_REMINDER_STATUS,         PARAM_TYPE_REMINDER_STATUS,         DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_IS_SERIES_LINKED,        PARAM_TYPE_IS_SERIES_LINKED,        DATATYPE_BOOL},
        {NULL,  0,  NAV_FILTER_IS_VIEWED,               PARAM_TYPE_IS_VIEWED,               DATATYPE_BOOL},
        {NULL,  0,  NAV_FILTER_PDL_DOWNLOAD_STATUS,     PARAM_TYPE_PDL_DOWNLOAD_STATUS,     DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_PUSH_LOCATOR,            PARAM_TYPE_PUSH_LOCATOR,            DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_SEARCHABLE,              PARAM_TYPE_SEARCHABLE,              DATATYPE_BOOL},
        {NULL,  0,  NAV_FILTER_FECM_ID,                 PARAM_TYPE_FECM_ID,                 DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_BOOKING_TIME_OFFSET,     PARAM_TYPE_BOOKING_TIME_OFFSET,     DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_IS_PLAYING,              PARAM_TYPE_IS_PLAYING,              DATATYPE_BOOL},
        {NULL,  0,  NAV_FILTER_CHILD_COUNT,             PARAM_TYPE_CHILD_COUNT,             DATATYPE_ULONG}
    };

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_108_BrowPvrDirectChildForSpecificFilterType",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMRDVR_BROWSE_DATA));

        /* Function to Create and set parameters to its default values
         * for catalogue browsing 
         */
        parambag_status = Test_NAVMRDVR_BrowCreateAndSetParambag(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        strcpy((char *)browse_data.browse_req.object_id_str, (char *)f_test_navmrdvr_pvr_obj_id);
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = TEST_NAVMRDVR_MAX_REQCOUNT;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_DIRETCHILDREN;
        browse_data.browse_req.no_of_values     = 1;
        
        browse_data.user_ctx.api_type  = NAV_API_TYPE_BROWSE;
        browse_data.user_ctx.ntfy_type = NAV_BROWSE_OK;

        for(count = 0; count < 39; count++)
        {
            browse_data.browse_req.filter_type[0] = indx_params[count].filter_type;

            /* Function to initiate browse operation & to get resp handle */
            navigator_status = Test_NAVMRDVR_BrowsPerformBrowseOperation(&browse_handle, 
                                                                param_bag,
                                                                &browse_data );
            if(NAV_STATUS_OK != navigator_status)
            {
                ret_status = NOT_OK;
                break;
            }

            resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle;

            if(0 == f_test_navmrdvr_browse_response.number_returned)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "NAVMRDVR_108_BrowPvrDirectChildForSpecificFilterType",
                    "!!!!!!None of the Items returned, number_returned:%lu", 
                    f_test_navmrdvr_browse_response.number_returned));
                break;
            }

            /* Function to get indx value of the required video item */
/*            ret_status = Test_NAVMRDVR_BrowGetIndxOfTheReqItem(resp_handle,
                                            f_test_navmrdvr_browse_response.number_returned,
                                            f_test_navmrdvr_item_obj_id, &indx);
            if(OK != ret_status)
            {
                ret_status = NOT_OK;
                break;
            }
*/
            /* Function to get and validate results */
            ret_status =  Test_NAVMRDVR_BrowGetParameterAtIndex(resp_handle,
                                                    0, 
                                                    indx_params[count].prop_type,
                                                    indx_params[count].resp_data_type,
                                                    testcase_id);
            if(OK != ret_status)
            {
                break;
            }

            /* Function to destroy parambag/Browse/Resp handles */
            if(OK != Test_NAVMRDVR_BrowDestroyHandles(PARAMBAG_INVALID_HANDLE, browse_handle, resp_handle))
            {
                ret_status = NOT_OK;
                break;
            }
        }

    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }
    
    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_109_BrowItemMetadataForFilterTypeAll
*
*  Description     : Testcase to browse item metadata by set filter
*                    type as NAV_FILTER_ALL
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Initiate browse operation & get resp handle using
*                       Test_NAVMRDVR_BrowsPerformBrowseOperation()
*                    4)Get & validate results using 
*                       Test_NAVMRDVR_BrowGetParameterAtIndex()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-4 shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_109_BrowItemMetadataForFilterTypeAll(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;
    TEST_NAVMRDVR_BROWSE_DATA   browse_data;
    NAV_UBYTE                   indx             = 0;
    NAV_UBYTE                   count            = 0;

    TEST_NAVMRDVR_INDX_PARAMS   indx_params[] =
    {
        {NULL,  0,  0, PARAM_TYPE_RESTRICTED,               DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0, PARAM_TYPE_OBJECT_ID,                DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0, PARAM_TYPE_PARENT_ID,                DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0, PARAM_TYPE_TITLE,                    DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0, PARAM_TYPE_CLASS,                    DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0, PARAM_TYPE_CHANNEL_ID,               DATATYPE_SYSTEM_LOCATOR_SERVICE},
        {NULL,  0,  0, PARAM_TYPE_PROGRAM_ID,               DATATYPE_SYSTEM_LOCATOR_PROGRAMME},
        {NULL,  0,  0, PARAM_TYPE_SERIES_ID,                DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_RATING,                   DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0, PARAM_TYPE_RECORD_START_DATETIME,    DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  0, PARAM_TYPE_DURATION,                 DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  0, PARAM_TYPE_RES_SIZE,                 DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_CHANNEL_NR,               DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_CHANNEL_NAME,             DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0, PARAM_TYPE_DESCRIPTION,              DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0, PARAM_TYPE_SCHD_START_TIME,          DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  0, PARAM_TYPE_SCHD_END_TIME,            DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  0, PARAM_TYPE_SCHD_DURATION,            DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0, PARAM_TYPE_PAY_PERVIEW,              DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0, PARAM_TYPE_RECORD_DURATION,          DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  0, PARAM_TYPE_GENRE,                    DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_SERVICE_TYPE,             DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_BASE_TYPE,                DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_BOOKING_TIME,             DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  0, PARAM_TYPE_BOOKING_TYPE,             DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_BOOKING_DISK_QUOTA_NAME,  DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0, PARAM_TYPE_BOOKING_ACTIVE,           DATATYPE_BOOL},
        {NULL,  0,  0, PARAM_TYPE_BOOKING_KEEP,             DATATYPE_BOOL},
        {NULL,  0,  0, PARAM_TYPE_BOOKING_LOCK,             DATATYPE_BOOL},
        {NULL,  0,  0, PARAM_TYPE_REC_STATUS,               DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_REMINDER_STATUS,          DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_IS_SERIES_LINKED,         DATATYPE_BOOL},
        {NULL,  0,  0, PARAM_TYPE_IS_VIEWED,                DATATYPE_BOOL},
        {NULL,  0,  0, PARAM_TYPE_PDL_DOWNLOAD_STATUS,      DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_PUSH_LOCATOR,             DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0, PARAM_TYPE_SEARCHABLE,               DATATYPE_BOOL},
        {NULL,  0,  0, PARAM_TYPE_FECM_ID,                  DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_BOOKING_TIME_OFFSET,      DATATYPE_ULONG},
        {NULL,  0,  0, PARAM_TYPE_IS_PLAYING,               DATATYPE_BOOL},
        {NULL,  0,  0, PARAM_TYPE_CHILD_COUNT,              DATATYPE_ULONG}
    };

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_109_BrowItemMetadataForFilterTypeAll",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMRDVR_BROWSE_DATA));

        /* Function to Create and set parameters to its default values
         * for catalogue browsing 
         */
        parambag_status = Test_NAVMRDVR_BrowCreateAndSetParambag(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        strcpy((char *)browse_data.browse_req.object_id_str, (char *)f_test_navmrdvr_item_obj_id);
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = 1;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_METADATA;
        browse_data.browse_req.no_of_values     = 1;
        browse_data.browse_req.filter_type[0]   = NAV_FILTER_ALL;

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

        for(count = 0; count < 39; count++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_109_BrowItemMetadataForFilterTypeAll",
                "<<<< Test_NAVMRDVR_BrowGetParameterAtIndex(), prop_type:%u>>>>",
                indx_params[count].prop_type));

            /* Function to get and validate results */
            ret_status =  Test_NAVMRDVR_BrowGetParameterAtIndex(resp_handle,
                                                    indx, 
                                                    indx_params[count].prop_type,
                                                    indx_params[count].resp_data_type,
                                                    testcase_id);
            if(OK != ret_status)
            {
                break;
            }
        }

    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }
    
    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_110_BrowItemMetadataForSpecificFilterType
*
*  Description     : Testcase to browse item metadata for specific 
*                    filter types
* 
*                  [Steps]:
*                    1) Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2) Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3) Initiate browse operation & get resp handle using
*                       Test_NAVMRDVR_BrowsPerformBrowseOperation()
*                    4)Get & validate results using 
*                       Test_NAVMRDVR_BrowGetParameterAtIndex()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-4 shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_110_BrowItemMetadataForSpecificFilterType(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK; 
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;
    TEST_NAVMRDVR_BROWSE_DATA   browse_data;
    NAV_UBYTE                   count            = 0; 
 
    TEST_NAVMRDVR_INDX_PARAMS   indx_params[] =
    {
        {NULL,  0,  NAV_FILTER_RESTRICTED,              PARAM_TYPE_RESTRICTED,              DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_OBJECT_ID,               PARAM_TYPE_OBJECT_ID,               DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_PARENT_ID,               PARAM_TYPE_PARENT_ID,               DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_TITLE,                   PARAM_TYPE_TITLE,                   DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_CLASS,                   PARAM_TYPE_CLASS,                   DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_CHANNEL_ID,              PARAM_TYPE_CHANNEL_ID,              DATATYPE_SYSTEM_LOCATOR_SERVICE},
        {NULL,  0,  NAV_FILTER_PROGRAM_ID,              PARAM_TYPE_PROGRAM_ID,              DATATYPE_SYSTEM_LOCATOR_PROGRAMME},
        {NULL,  0,  NAV_FILTER_SERIES_ID,               PARAM_TYPE_SERIES_ID,               DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_RATING,                  PARAM_TYPE_RATING,                  DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_RECORD_START_DATETIME,   PARAM_TYPE_RECORD_START_DATETIME,   DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  NAV_FILTER_DURATION,                PARAM_TYPE_DURATION,                DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  NAV_FILTER_RES_SIZE,                PARAM_TYPE_RES_SIZE,                DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_CHANNEL_NR,              PARAM_TYPE_CHANNEL_NR,              DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_CHANNEL_NAME,            PARAM_TYPE_CHANNEL_NAME,            DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_DESCRIPTION,             PARAM_TYPE_DESCRIPTION,             DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_SCHD_START_TIME,         PARAM_TYPE_SCHD_START_TIME,         DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  NAV_FILTER_SCHD_END_TIME,           PARAM_TYPE_SCHD_END_TIME,           DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  NAV_FILTER_SCHD_DURATION,           PARAM_TYPE_SCHD_DURATION,           DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_PAY_PERVIEW,             PARAM_TYPE_PAY_PERVIEW,             DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_RECORD_DURATION,         PARAM_TYPE_RECORD_DURATION,         DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  NAV_FILTER_GENRE,                   PARAM_TYPE_GENRE,                   DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_SERVICE_TYPE,            PARAM_TYPE_SERVICE_TYPE,            DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_BASE_TYPE,               PARAM_TYPE_BASE_TYPE,               DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_BOOKING_TIME,            PARAM_TYPE_BOOKING_TIME,            DATATYPE_SYSTEM_TIMEDATE},
        {NULL,  0,  NAV_FILTER_BOOKING_TYPE,            PARAM_TYPE_BOOKING_TYPE,            DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_BOOKING_DISK_QUOTA_NAME, PARAM_TYPE_BOOKING_DISK_QUOTA_NAME, DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_BOOKING_ACTIVE,          PARAM_TYPE_BOOKING_ACTIVE,          DATATYPE_BOOL},
        {NULL,  0,  NAV_FILTER_BOOKING_KEEP,            PARAM_TYPE_BOOKING_KEEP,            DATATYPE_BOOL},
        {NULL,  0,  NAV_FILTER_BOOKING_LOCK,            PARAM_TYPE_BOOKING_LOCK,            DATATYPE_BOOL},
        {NULL,  0,  NAV_FILTER_REC_STATUS,              PARAM_TYPE_REC_STATUS,              DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_REMINDER_STATUS,         PARAM_TYPE_REMINDER_STATUS,         DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_IS_SERIES_LINKED,        PARAM_TYPE_IS_SERIES_LINKED,        DATATYPE_BOOL},
        {NULL,  0,  NAV_FILTER_IS_VIEWED,               PARAM_TYPE_IS_VIEWED,               DATATYPE_BOOL},
        {NULL,  0,  NAV_FILTER_PDL_DOWNLOAD_STATUS,     PARAM_TYPE_PDL_DOWNLOAD_STATUS,     DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_PUSH_LOCATOR,            PARAM_TYPE_PUSH_LOCATOR,            DATATYPE_SYSTEM_STRING},
        {NULL,  0,  NAV_FILTER_SEARCHABLE,              PARAM_TYPE_SEARCHABLE,              DATATYPE_BOOL},
        {NULL,  0,  NAV_FILTER_FECM_ID,                 PARAM_TYPE_FECM_ID,                 DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_BOOKING_TIME_OFFSET,     PARAM_TYPE_BOOKING_TIME_OFFSET,     DATATYPE_ULONG},
        {NULL,  0,  NAV_FILTER_IS_PLAYING,              PARAM_TYPE_IS_PLAYING,              DATATYPE_BOOL},
        {NULL,  0,  NAV_FILTER_CHILD_COUNT,             PARAM_TYPE_CHILD_COUNT,             DATATYPE_ULONG}
    };

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_110_BrowItemMetadataForSpecificFilterType",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMRDVR_BROWSE_DATA));

        /* Function to Create and set parameters to its default values
         * for catalogue browsing 
         */
        parambag_status = Test_NAVMRDVR_BrowCreateAndSetParambag(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        strcpy((char *)browse_data.browse_req.object_id_str, (char *)f_test_navmrdvr_item_obj_id);
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = 1;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_METADATA;
        browse_data.browse_req.no_of_values     = 1;
        
        browse_data.user_ctx.api_type  = NAV_API_TYPE_BROWSE;
        browse_data.user_ctx.ntfy_type = NAV_BROWSE_OK;

        for(count = 0; count < 39; count++)
        {
            browse_data.browse_req.filter_type[0] = indx_params[count].filter_type;

            /* Function to initiate browse operation & to get resp handle */
            navigator_status = Test_NAVMRDVR_BrowsPerformBrowseOperation(&browse_handle, 
                                                                param_bag,
                                                                &browse_data );
            if(NAV_STATUS_OK != navigator_status)
            {
                ret_status = NOT_OK;
                break;
            }

            resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle;

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_110_BrowItemMetadataForSpecificFilterType",
                "<<<< Test_NAVMRDVR_BrowGetParameterAtIndex(), prop_type:%u>>>>",
                indx_params[count].prop_type));

            /* Function to get and validate results */
            ret_status =  Test_NAVMRDVR_BrowGetParameterAtIndex(resp_handle,
                                                    0, 
                                                    indx_params[count].prop_type,
                                                    indx_params[count].resp_data_type,
                                                    testcase_id);
            if(OK != ret_status)
            {
                break;
            }

            /* Function to destroy parambag/Browse/Resp handles */
            if(OK != Test_NAVMRDVR_BrowDestroyHandles(PARAMBAG_INVALID_HANDLE, browse_handle, resp_handle))
            {
                break;
            }
        }

    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }
    
    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_111_BrowGetRespCount
*
*  Description     : Testcase to get and validate to response count
*
*                  [Steps]:
*                    1) Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2) Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3) Initiate browse operation & get resp handle using
*                       Test_NAVMRDVR_BrowsPerformBrowseOperation()
*                    4)Get response count using NAVTOOLS_API_GetResponse_count()
*                    5)Check for its exact count by its call back values
*                    6)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-4 shall return status OK & Act count 
*                        should be same as expected count
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_111_BrowGetRespCount(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAVT_STATUS                 navtool_status   = NAVT_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;
    NAVT_ULONG                  act_count        = 0;
    NAVT_ULONG                  exp_count        = 0;
    TEST_NAVMRDVR_BROWSE_DATA   browse_data;
    NAV_USHORT                  req_cnt          = 1;
    NAVT_RESP_COUNT_TYPE        count_type       = RESP_COUNT_NONE;
    NAV_UBYTE                   array_indx       = testcase_id % NAVMRDVR_TESTCASE_111;

    TEST_NAVMRDVR_INDX_PARAMS   indx_params[] =
    {
        { (NAV_UBYTE *)NAV_UPNP_ROOT_CONTAINER_ID, NAV_BROWSE_METADATA,      NAV_FILTER_OBJECT_ID, 0, 0},
        { (NAV_UBYTE *)NAV_UPNP_ROOT_CONTAINER_ID, NAV_BROWSE_DIRETCHILDREN, NAV_FILTER_OBJECT_ID, 0, 0},
        { f_test_navmrdvr_pvr_obj_id,              NAV_BROWSE_METADATA,      NAV_FILTER_OBJECT_ID, 0, 0},
        { f_test_navmrdvr_pvr_obj_id,              NAV_BROWSE_DIRETCHILDREN, NAV_FILTER_OBJECT_ID, 0, 0},
        { f_test_navmrdvr_epg_obj_id,              NAV_BROWSE_METADATA,      NAV_FILTER_OBJECT_ID, 0, 0},
        { f_test_navmrdvr_epg_obj_id,              NAV_BROWSE_DIRETCHILDREN, NAV_FILTER_OBJECT_ID, 0, 0},
        { f_test_navmrdvr_item_obj_id,             NAV_BROWSE_METADATA,      NAV_FILTER_OBJECT_ID, 0, 0},
    };

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_111_BrowGetRespCount",
        "Entry, indx=[%u], testcase_id:%lu", array_indx, testcase_id));
    
    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMRDVR_BROWSE_DATA));

        /* Function to Create and set parameters to its default values
         * for catalogue browsing 
         */
        parambag_status = Test_NAVMRDVR_BrowCreateAndSetParambag(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        if(indx_params[array_indx].browse_flag == NAV_BROWSE_DIRETCHILDREN)
        {
            req_cnt = (NAV_USHORT)TEST_NAVMRDVR_MAX_REQCOUNT;
        }

        strcpy((char *)browse_data.browse_req.object_id_str, (char *)indx_params[array_indx].object_id_str);
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = req_cnt;
        browse_data.browse_req.browse_flag      = indx_params[array_indx].browse_flag;
        browse_data.browse_req.no_of_values     = 1;
        browse_data.browse_req.filter_type[0]   = indx_params[array_indx].filter_type;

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

        for(count_type = RESP_COUNT_TOTAL; count_type < RESP_COUNT_NONE; count_type++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_111_BrowGetRespCount",
                "NAVTOOLS_API_GetResponse_count() Called for count_type=[%u]", 
                count_type));

            /* API to get response count */
            navtool_status = NAVTOOLS_API_GetResponse_count(resp_handle, 
                                                        count_type, &act_count);
            if(NAVT_STATUS_OK != navtool_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_111_BrowGetRespCount",
                    "!!!!! NAVTOOLS_API_GetResponse_count() Failed for count_type=[%u], navigator_status=[%u]",
                    count_type, navtool_status));
                ret_status = NOT_OK;
                break;
            }

            switch(count_type)
            {
                case RESP_COUNT_TOTAL:
                {
                    exp_count = f_test_navmrdvr_browse_response.total_count;
                    
                }
                break;
                
                case RESP_COUNT_NUM_RETURNED:
                {
                    exp_count = f_test_navmrdvr_browse_response.number_returned;
                    
                }
                break;

                case RESP_COUNT_ITEM:
                {
                    exp_count = f_test_navmrdvr_browse_response.items_returned;
                    
                }
                break;
                
                case RESP_COUNT_CONTAINER:
                {
                    exp_count = f_test_navmrdvr_browse_response.containers_returned;
                    
                }
                break;

                case RESP_COUNT_NONE:
                {
                    exp_count = 0;
                }
                break;
            }

            if(exp_count == act_count)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_111_BrowGetRespCount",
                    "Act & Exp Count is SUCCESS for count_type=[%u], %u == %u",
                    count_type, act_count, exp_count));
                ret_status = OK;
                exp_count  = 0;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_111_BrowGetRespCount",
                    "!!!!! Act & Exp Count is not matching for count_type=[%u], %u != %u",
                    count_type, act_count, exp_count));
                ret_status = NOT_OK;
                break;
            }
        }

    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_118_BrowByPassingDeviceId
*
*  Description     : Testcase to perform browse by pass system UDN string
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create parambag and set Device-id parameters
*                       using Test_NAVMRDVR_BrowSetParambagForDevID()
*                    3)Initiate browse operation & get resp handle using
*                       Test_NAVMRDVR_BrowsPerformBrowseOperation()
*                    4)Get & validate results using 
*                       Test_NAVMRDVR_BrowGetParameterAtIndex()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-4 shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_118_BrowByPassingDeviceId(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_API_STATUS              exp_nav_status   = NAV_STATUS_INVALID_PARAMS;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;
    NAV_UBYTE                   device_str[NAV_MAX_STR_LEN] = {0};
    TEST_NAVMRDVR_BROWSE_DATA   browse_data;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_118_BrowByPassingDeviceId",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMRDVR_BROWSE_DATA));
        
        switch(testcase_id)
        {
            case NAVMRDVR_TESTCASE_118:
            case NAVMRDVR_TESTCASE_119:
            {
                sprintf((char *)device_str, (char *)"%s",
                        f_test_navmrdvr_device_info.udn);
                exp_nav_status = NAV_STATUS_OK;
            }
            break;
            
            case NAVMRDVR_TESTCASE_120:
            {
                sprintf((char *)device_str, (char *)"%lu##%s",
                        (NAV_ULONG)NAV_INVALID_HANDLE, 
                        f_test_navmrdvr_device_info.udn);
            }
            break;

            case NAVMRDVR_TESTCASE_121:
            {
                sprintf((char *)device_str, (char *)"%s",
                        "**************");
            }
            break;

            case NAVMRDVR_TESTCASE_122:
            {
                sprintf((char *)device_str, (char *)"%lu#%s",
                        f_test_navmrdvr_discovery_handle, 
                        f_test_navmrdvr_device_info.udn);
            }
            break;

            case NAVMRDVR_TESTCASE_123:
            {
                sprintf((char *)device_str, (char *)"##%s",
                        f_test_navmrdvr_device_info.udn);
            }
            break;

            case NAVMRDVR_TESTCASE_124:
            {
                sprintf((char *)device_str, (char *)"%lu##",
                        f_test_navmrdvr_discovery_handle);
            }
            break;

            case NAVMRDVR_TESTCASE_125:
            {
                sprintf((char *)device_str, (char *)"%s##%lu",
                        f_test_navmrdvr_device_info.udn,
                        f_test_navmrdvr_discovery_handle);
            }
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "NAVMRDVR_118_BrowByPassingDeviceId",
            "<<<Device string formed = [%s]>>>", device_str));

        /* Function to create parambag and to set Device-id parameters */
        parambag_status = Test_NAVMRDVR_BrowSetParambagForDevID(&param_bag, 
                                                                device_str);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        if(NAVMRDVR_TESTCASE_119 == testcase_id)
        {
            strcpy((char *)browse_data.browse_req.object_id_str, 
                   (char *)f_test_navmrdvr_item_obj_id);
        }
        else
        {
            strcpy((char *)browse_data.browse_req.object_id_str, 
                   (char *)f_test_navmrdvr_pvr_obj_id);
        }
        
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = 1;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_METADATA;
        browse_data.browse_req.no_of_values     = 1;
        browse_data.browse_req.filter_type[0]   = NAV_FILTER_ALL;
        browse_data.user_ctx.api_type           = NAV_API_TYPE_BROWSE;
        browse_data.user_ctx.ntfy_type          = NAV_BROWSE_OK;

        /* Function to initiate browse operation & to get resp handle */
        navigator_status = Test_NAVMRDVR_BrowsPerformBrowseOperation(&browse_handle, 
                                                                param_bag,
                                                                &browse_data );
        if(navigator_status != exp_nav_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_118_BrowByPassingDeviceId",
                "!!!!! Test_NAVMRDVR_BrowsPerformBrowseOperation() - Failed, navigator_status==> Act:[%u], Exp:[%u]",
                navigator_status, exp_nav_status));
            break;
        }
        
        if(NAV_STATUS_OK != navigator_status)
        {
            ret_status = OK;
            break;
        }

        resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle;

        /* Function to get and validate results */
        ret_status =  Test_NAVMRDVR_BrowGetParameterAtIndex(resp_handle, 0, 
                                                            PARAM_TYPE_OBJECT_ID,
                                                            DATATYPE_SYSTEM_STRING,
                                                            testcase_id);
        if(OK != ret_status)
        {
            break;
        }

    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_126_BrowSetMultipleFilters
*
*  Description     : Testcase to browse by set multiple filters
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Initiate browse operation for multiple filters & 
*                       get resp handle using Test_NAVMRDVR_BrowsPerformBrowseOperation()
*                    4)Get & validate results using 
*                       Test_NAVMRDVR_BrowGetParameterAtIndex()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-4 shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_126_BrowSetMultipleFilters(NAV_ULONG testcase_id)
{
    STATUS                    ret_status              = NOT_OK;
    PARAMBAG_API_STATUS       parambag_status         = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS            navigator_status        = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG    param_bag               = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE      browse_handle           = NAV_INVALID_HANDLE;
    NAV_ULONG                 resp_handle             = NAVT_INVALID_NUM;
    NAV_UBYTE                 lp_cnt                  = 0;
    TEST_NAVMRDVR_BROWSE_DATA browse_data;

    TEST_NAVMRDVR_INDX_PARAMS   prop_types[] =
    {
        {NULL,  0,  0,  PARAM_TYPE_RESTRICTED, DATATYPE_BOOL},
        {NULL,  0,  0,  PARAM_TYPE_OBJECT_ID,  DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0,  PARAM_TYPE_PARENT_ID,  DATATYPE_SYSTEM_STRING},
        //{NULL,  0,  0,  PARAM_TYPE_TITLE,      DATATYPE_SYSTEM_STRING},
        //{NULL,  0,  0,  PARAM_TYPE_CLASS,      DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0,  PARAM_TYPE_CHANNEL_ID, DATATYPE_SYSTEM_LOCATOR_SERVICE},
        {NULL,  0,  0,  PARAM_TYPE_PROGRAM_ID, DATATYPE_SYSTEM_LOCATOR_PROGRAMME},
        {NULL,  0,  0,  PARAM_TYPE_SERIES_ID,  DATATYPE_ULONG}
    };

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_126_BrowSetMultipleFilters",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMRDVR_BROWSE_DATA));

        /* Function to Create and set parameters to its default values
         * for catalogue browsing 
         */
        parambag_status = Test_NAVMRDVR_BrowCreateAndSetParambag(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        strcpy((char *)browse_data.browse_req.object_id_str, (char *)f_test_navmrdvr_item_obj_id);
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = 1;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_METADATA;
        browse_data.browse_req.no_of_values     = 4;
        browse_data.browse_req.filter_type[0]   = NAV_FILTER_OBJECT_ID;
        browse_data.browse_req.filter_type[1]   = NAV_FILTER_CHANNEL_ID;
        browse_data.browse_req.filter_type[2]   = NAV_FILTER_PROGRAM_ID;
        browse_data.browse_req.filter_type[3]   = NAV_FILTER_SERIES_ID;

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

        for(lp_cnt = 0; lp_cnt < 6; lp_cnt++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_126_BrowSetMultipleFilters",
                "NAVIGATOR_API_GetParameter_AtIndex(), lp_cnt:%u, Prop_Type:%u",
                lp_cnt, prop_types[lp_cnt].prop_type));

            /* Function to get and validate results */
            ret_status =  Test_NAVMRDVR_BrowGetParameterAtIndex(resp_handle, 0, 
                                    prop_types[lp_cnt].prop_type, 
                                    prop_types[lp_cnt].resp_data_type,
                                    testcase_id);
            if(OK != ret_status)
            {
                break;
            }
        }

    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_127_BrowSetMultipleFilters
*
*  Description     : Testcase to browse by set NAV_FILTER_ALL with multiple filters
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Initiate browse operation for multiple filters & get 
*                       resp handle using Test_NAVMRDVR_BrowsPerformBrowseOperation()
*                    4)Get & validate results using 
*                       Test_NAVMRDVR_BrowGetParameterAtIndex()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-4 shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_127_BrowSetMultipleFiltersWtAll(NAV_ULONG testcase_id)
{
    STATUS                    ret_status        = NOT_OK;
    PARAMBAG_API_STATUS       parambag_status   = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS            navigator_status  = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG    param_bag         = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE      browse_handle     = NAV_INVALID_HANDLE;
    NAV_ULONG                 resp_handle       = NAVT_INVALID_NUM;
    TEST_NAVMRDVR_BROWSE_DATA browse_data;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_127_BrowSetMultipleFilters",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMRDVR_BROWSE_DATA));

        /* Function to Create and set parameters to its default values
         * for catalogue browsing 
         */
        parambag_status = Test_NAVMRDVR_BrowCreateAndSetParambag(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        strcpy((char *)browse_data.browse_req.object_id_str, (char *)f_test_navmrdvr_item_obj_id);
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = 1;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_METADATA;
        browse_data.browse_req.no_of_values     = 4;
        browse_data.browse_req.filter_type[0]   = NAV_FILTER_OBJECT_ID;
        browse_data.browse_req.filter_type[1]   = NAV_FILTER_PARENT_ID;
        browse_data.browse_req.filter_type[2]   = NAV_FILTER_CHANNEL_ID;
        browse_data.browse_req.filter_type[3]   = NAV_FILTER_ALL;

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

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_127_BrowSetMultipleFilters",
            "NAVIGATOR_API_GetParameter_AtIndex() Called for PARAM_TYPE_CHANNEL_ID"));

        /* Function to get and validate results */
        ret_status =  Test_NAVMRDVR_BrowGetParameterAtIndex(resp_handle, 0, 
                                                PARAM_TYPE_CHANNEL_ID,
                                                DATATYPE_SYSTEM_STRING,
                                                testcase_id);
        if(OK != ret_status)
        {
            break;
        }

    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_128_BrowSetMultipleFilters
*
*  Description     : Testcase to browse by set invalid filter
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Initiate browse operation for invalid filter & get 
*                       resp handle using Test_NAVMRDVR_BrowsPerformBrowseOperation()
*                    4)Get & validate results using 
*                       Test_NAVMRDVR_BrowGetParameterAtIndex()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-4 shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_128_BrowSetMultipleFiltersWtInvalid(NAV_ULONG testcase_id)
{
    STATUS                    ret_status        = NOT_OK;
    PARAMBAG_API_STATUS       parambag_status   = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS            navigator_status  = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG    param_bag         = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE      browse_handle     = NAV_INVALID_HANDLE;
    NAV_ULONG                 resp_handle       = NAVT_INVALID_NUM;
    NAV_UBYTE                 lp_cnt            = 0;
    TEST_NAVMRDVR_BROWSE_DATA browse_data;

    TEST_NAVMRDVR_INDX_PARAMS   prop_types[] =
    {
        {NULL,  0,  0,  PARAM_TYPE_RESTRICTED, DATATYPE_BOOL},
        {NULL,  0,  0,  PARAM_TYPE_OBJECT_ID,  DATATYPE_SYSTEM_STRING},
        {NULL,  0,  0,  PARAM_TYPE_PARENT_ID,  DATATYPE_SYSTEM_STRING}
    };

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_128_BrowSetMultipleFilters",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMRDVR_BROWSE_DATA));

        /* Function to Create and set parameters to its default values
         * for catalogue browsing 
         */
        parambag_status = Test_NAVMRDVR_BrowCreateAndSetParambag(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        strcpy((char *)browse_data.browse_req.object_id_str, (char *)f_test_navmrdvr_item_obj_id);
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = 1;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_METADATA;
        browse_data.browse_req.no_of_values     = 4;
        browse_data.browse_req.filter_type[0]   = NAV_FILTER_RESTRICTED;
        browse_data.browse_req.filter_type[1]   = NAV_FILTER_OBJECT_ID;
        browse_data.browse_req.filter_type[2]   = NAV_FILTER_PARENT_ID;
        browse_data.browse_req.filter_type[3]   = (NAV_PARAM_FILTER_TYPE)TEST_NAVMRDVR_INVLAID_VALUE;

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

        for(lp_cnt = 0; lp_cnt < 3; lp_cnt++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_128_BrowSetMultipleFilters",
                "NAVIGATOR_API_GetParameter_AtIndex(), lp_cnt:%u, Prop_Type:%u",
                lp_cnt, prop_types[lp_cnt].prop_type));

            /* Function to get and validate results */
            ret_status =  Test_NAVMRDVR_BrowGetParameterAtIndex(resp_handle, 0, 
                                                    prop_types[lp_cnt].prop_type,
                                                    prop_types[lp_cnt].resp_data_type,
                                                    testcase_id);
            if(OK != ret_status)
            {
                break;
            }
        }

    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_129_BrowInMultipleSessions
*
*  Description     : Testcase to start browse in multiple sessions
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Initiate browse operation in multiple sessions & get resp
*                       handle for each session using
*                       Test_NAVMRDVR_BrowsPerformBrowseOperation()
*                    4)Get & validate results for all sessions using 
*                       Test_NAVMRDVR_BrowGetParameterAtIndex()
*                    5)Finally destroy all created handles for all sessions using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-4 shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_129_BrowInMultipleSessions(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle[NAV_MAX_BROWSE_SESSIONS] = {NAV_INVALID_HANDLE};
    TEST_NAVMRDVR_BROWSE_DATA   browse_data;
    NAV_UBYTE                   indx             = 0;
    NAV_UBYTE                   del_count        = 0;
    NAV_ULONG                   resp_handle[NAV_MAX_BROWSE_SESSIONS];

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_129_BrowInMultipleSessions",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* To initialise for default values to resp hndl */
        for(indx = 0; indx < NAV_MAX_BROWSE_SESSIONS; indx++)
        {
            resp_handle[indx] = NAVT_INVALID_NUM;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMRDVR_BROWSE_DATA));

        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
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

        strcpy((char *)browse_data.browse_req.object_id_str, (char *)f_test_navmrdvr_item_obj_id);
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = 1;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_METADATA;
        browse_data.browse_req.no_of_values     = 1;
        browse_data.browse_req.filter_type[0]   = NAV_FILTER_ALL;

        browse_data.user_ctx.api_type  = NAV_API_TYPE_BROWSE;
        browse_data.user_ctx.ntfy_type = NAV_BROWSE_OK;

        for(indx = 0; indx < NAV_MAX_BROWSE_SESSIONS; indx++)
        {
            /* Function to initiate browse operation & to get resp handle */
            navigator_status = Test_NAVMRDVR_BrowsPerformBrowseOperation(&browse_handle[indx], 
                                                                    param_bag,
                                                                    &browse_data );
            if(NAV_STATUS_OK != navigator_status)
            {
                break;
            }
            
            del_count++;
            resp_handle[indx] = f_test_navmrdvr_browse_response.mrdvr_resp_handle;

            /* Function to get and validate results */
            ret_status =  Test_NAVMRDVR_BrowGetParameterAtIndex(resp_handle[indx], 0, 
                                                            PARAM_TYPE_OBJECT_ID,
                                                            DATATYPE_SYSTEM_STRING,
                                                            testcase_id);
            if(OK != ret_status)
            {
                break;
            }
        }

    }while(0);

    for(indx = 0; indx < del_count; indx++)
    {
        /* Function to destroy parambag/Browse/Resp handles */
        if(OK != Test_NAVMRDVR_BrowDestroyHandles(PARAMBAG_INVALID_HANDLE, browse_handle[indx], resp_handle[indx]))
        {
            ret_status = NOT_OK;
        }
    }

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, NAV_INVALID_HANDLE, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }
    
    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_130_BrowInMultipleSessionsForDiffRequest
*
*  Description     : Testcase to start browse by set different browse request in 
*                    each session
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Craete 2 browse sessions using 
*                       NAVIGATOR_API_BrowseCreateSession()
*                    4)Start browse by pass different browse req in each session
*                       using  NAVIGATOR_API_Browse()
*                    5)Get & validate results using 
*                       Test_NAVMRDVR_BrowGetParameterAtIndex()
*                    6)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-5 shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_130_BrowInMultipleSessionsForDiffRequest(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle[NAV_MAX_BROWSE_SESSIONS] = {NAV_INVALID_HANDLE};
    NAV_UBYTE                   indx             = 0;
    NAV_UBYTE                   del_count        = 0;
    NAV_BROWSE_REQUEST          browse_request[2]= {{0}};
    NAV_PARAM_FILTER_TYPE       filter_type[2]   = {0};
    TEST_NAVMRDVR_USER_CTX      user_ctx         = {0};
    NAV_ULONG                   resp_handle[2]   = {NAVT_INVALID_NUM, NAVT_INVALID_NUM};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_130_BrowInMultipleSessionsForDiffRequest",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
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

        for(indx = 0; indx < 2; indx++)
        {
            /* Create Browse session */
            navigator_status = NAVIGATOR_API_BrowseCreateSession(
                                                &browse_handle[indx], param_bag, 
                                                Test_NAVMRDVR_BrowsingCallBack);
            if(navigator_status == NAV_STATUS_OK)
            {
                del_count++;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_130_BrowInMultipleSessionsForDiffRequest",
                    "!!!!! NAVIGATOR_API_BrowseCreateSession() failed in the [%u] session, navigator_status:[%u]",
                    indx, navigator_status));
                break;
            }
        }

        if(navigator_status != NAV_STATUS_OK)
        {
            break;
        }

        filter_type[0] = NAV_FILTER_ALL;
        browse_request[0].object_id                         = (NAV_UBYTE *)f_test_navmrdvr_item_obj_id;
        browse_request[0].starting_index                    = 0;
        browse_request[0].requested_count                   = 1;
        browse_request[0].browse_flag                       = NAV_BROWSE_METADATA;
        browse_request[0].property_filters.no_of_values     = 1;
        browse_request[0].property_filters.filter_type      = &filter_type[0];
        browse_request[0].browse_filter.number_of_filters   = 0;
        browse_request[0].browse_filter.filter              = NULL;
        browse_request[0].application_mem.allocated_memory  = NULL;
        browse_request[0].application_mem.allocate_size     = 0;

        filter_type[1] = NAV_FILTER_CHANNEL_ID;
        browse_request[1].object_id                         = (NAV_UBYTE *)f_test_navmrdvr_item_obj_id;
        browse_request[1].starting_index                    = 0;
        browse_request[1].requested_count                   = 1;
        browse_request[1].browse_flag                       = NAV_BROWSE_METADATA;
        browse_request[1].property_filters.no_of_values     = 1;
        browse_request[1].property_filters.filter_type      = &filter_type[1];
        browse_request[1].browse_filter.number_of_filters   = 0;
        browse_request[1].browse_filter.filter              = NULL;
        browse_request[1].application_mem.allocated_memory  = NULL;
        browse_request[1].application_mem.allocate_size     = 0;
        
        user_ctx.api_type  = NAV_API_TYPE_BROWSE;
        user_ctx.ntfy_type = NAV_BROWSE_OK;

        for(indx = 0; indx < 2; indx++)
        {
            user_ctx.browse_handle = browse_handle[indx];
            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_130_BrowInMultipleSessionsForDiffRequest", 
                "NAVIGATOR_API_Browse() Called for the [%u] session", indx));

            /* API to browse and to get the resp handle from Cb func */
            navigator_status = NAVIGATOR_API_Browse(browse_handle[indx], 
                                                    param_bag, 
                                                    &browse_request[indx], 
                                                    (NAV_USER_COOKIE)&user_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_130_BrowInMultipleSessionsForDiffRequest",
                    "$$$$$$$ NAVIGATOR_API_Browse(), navigator_status=[%u]",
                    navigator_status));
                break;
            }

            CoreDroidSemPend(TEST_NAVMRDVR_BROWSE_TIMEOUT);
            OSTimeDly(50);

            if(f_test_navmrdvr_cb_status != NAV_STATUS_OK)
            {
                break;
            }

            resp_handle[indx] = f_test_navmrdvr_browse_response.mrdvr_resp_handle;
        }

        if(NAV_STATUS_ASYNC != navigator_status)
        {
            break;
        }

        for(indx = 0; indx < 2; indx++)
        {
            /* Function to get and validate results for obj-id prop */
            ret_status =  Test_NAVMRDVR_BrowGetParameterAtIndex(resp_handle[indx], 0, 
                                                            PARAM_TYPE_OBJECT_ID,
                                                            DATATYPE_SYSTEM_STRING,
                                                            testcase_id);
            if(OK != ret_status)
            {
                break;
            }

            /* Function to get and validate results for channel-id prop */
            ret_status =  Test_NAVMRDVR_BrowGetParameterAtIndex(resp_handle[indx], 0, 
                                                            PARAM_TYPE_CHANNEL_ID,
                                                            DATATYPE_SYSTEM_LOCATOR_SERVICE,
                                                            testcase_id);
            if(OK != ret_status)
            {
                break;
            }
        }

    }while(0);

    for(indx = 0; indx < del_count; indx++)
    {
        /* Function to destroy parambag/Browse/Resp handles */
        if(OK != Test_NAVMRDVR_BrowDestroyHandles(PARAMBAG_INVALID_HANDLE, browse_handle[indx], resp_handle[indx]))
        {
            ret_status = NOT_OK;
        }
    }

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, NAV_INVALID_HANDLE, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_131_BrowseInMultipleSessionsByDiffParambag
*
*  Description     : Testacse to start browse by set different parambag in 
*                    each session
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create and set parameters for its values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag() & 
*                       Test_NAVMRDVR_BrowSetParambagForDevID()
*                    3)Craete 2 browse sessions using 
*                       NAVIGATOR_API_BrowseCreateSession()
*                    4)Start browse by pass different parambags in each session
*                       using  NAVIGATOR_API_Browse()
*                    5)Get & validate results using 
*                       Test_NAVMRDVR_BrowGetParameterAtIndex()
*                    6)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-5 shall return status OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_131_BrowseInMultipleSessionsByDiffParambag(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag[2]     = {PARAMBAG_INVALID_HANDLE};
    NAV_UBYTE                   indx             = 0;
    NAV_BROWSE_REQUEST          browse_request   = {0};
    NAV_PARAM_FILTER_TYPE       filter_type      = NAV_FILTER_ALL;
    TEST_NAVMRDVR_USER_CTX      user_ctx         = {0};
    NAV_ULONG                   resp_handle[2]   = {NAVT_INVALID_NUM, NAVT_INVALID_NUM};
    NAV_UBYTE                   device_str[NAV_MAX_STR_LEN]            = {0};
    NAV_OPERATION_HANDLE        browse_handle[NAV_MAX_BROWSE_SESSIONS] = {NAV_INVALID_HANDLE};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_131_BrowseInMultipleSessionsByDiffParambag",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        sprintf((char *)device_str, (char *)"%s",
                        f_test_navmrdvr_device_info.udn);

        /* Function to Create and set parameters to its default values
         * for catalogue browsing 
         */
        parambag_status = Test_NAVMRDVR_BrowCreateAndSetParambag(&param_bag[0]);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        /* Function to create parambag and to set Device-id parameters */
        parambag_status = Test_NAVMRDVR_BrowSetParambagForDevID(&param_bag[1], device_str);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        for(indx = 0; indx < 2; indx++)
        {
            /* Create Browse session more than max sessions */
            navigator_status = NAVIGATOR_API_BrowseCreateSession(
                                                &browse_handle[indx], param_bag[indx], 
                                                Test_NAVMRDVR_BrowsingCallBack);
            if(navigator_status != NAV_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_131_BrowseInMultipleSessionsByDiffParambag",
                    "!!!!! NAVIGATOR_API_BrowseCreateSession() failed in the [%u] session, navigator_status:[%u]",
                    indx, navigator_status));
                break;
            }
        }

        if(navigator_status != NAV_STATUS_OK)
        {
            break;
        }

        browse_request.object_id                        = (NAV_UBYTE *)f_test_navmrdvr_item_obj_id;
        browse_request.starting_index                   = 0;
        browse_request.requested_count                  = 1;
        browse_request.browse_flag                      = NAV_BROWSE_METADATA;
        browse_request.property_filters.no_of_values    = 1;
        browse_request.property_filters.filter_type     = &filter_type;
        browse_request.browse_filter.number_of_filters  = 0;
        browse_request.browse_filter.filter             = NULL;
        browse_request.application_mem.allocated_memory = NULL;
        browse_request.application_mem.allocate_size    = 0;
        
        user_ctx.api_type  = NAV_API_TYPE_BROWSE;
        user_ctx.ntfy_type = NAV_BROWSE_OK;

        for(indx = 0; indx < 2; indx++)
        {
            user_ctx.browse_handle = browse_handle[indx];
            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_131_BrowseInMultipleSessionsByDiffParambag", 
                "NAVIGATOR_API_Browse() Called for the [%u] session", indx));

            /* API to browse and to get the resp handle from Cb func */
            navigator_status = NAVIGATOR_API_Browse(browse_handle[indx], 
                                                    param_bag[indx], 
                                                    &browse_request, 
                                                    (NAV_USER_COOKIE)&user_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_131_BrowseInMultipleSessionsByDiffParambag",
                    "!!!!!!NAVIGATOR_API_Browse(), navigator_status=[%u]",
                    navigator_status));
                break;
            }

            CoreDroidSemPend(TEST_NAVMRDVR_BROWSE_TIMEOUT);
            OSTimeDly(50);

            if(f_test_navmrdvr_cb_status != NAV_STATUS_OK)
            {
                break;
            }
            
            resp_handle[indx] = f_test_navmrdvr_browse_response.mrdvr_resp_handle;
        }

        if(NAV_STATUS_ASYNC != navigator_status)
        {
            break;
        }

        for(indx = 0; indx < 2; indx++)
        {
            /* Function to get and validate results */
            ret_status =  Test_NAVMRDVR_BrowGetParameterAtIndex(resp_handle[indx], 0, 
                                                            PARAM_TYPE_OBJECT_ID,
                                                            DATATYPE_SYSTEM_STRING,
                                                            testcase_id);
            if(OK != ret_status)
            {
                break;
            }
        }

    }while(0);

    for(indx = 0; indx < 2; indx++)
    {
        /* Function to destroy parambag/Browse/Resp handles */
        if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag[indx], browse_handle[indx], resp_handle[indx]))
        {
            ret_status = NOT_OK;
        }
    }

    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_132_BrowMultTimesForSameHandle
*
*  Description     : Testcase to browse multiple times on same handle
*
*                  [Steps]:
*                    1) Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2) Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Create Browse session using NAVIGATOR_API_BrowseCreateSession()
*                    4)Do browse multiple times for the same browse handle using
*                       NAVIGATOR_API_Browse()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Callback values shall be same as expected
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_132_BrowMultTimesForSameHandle(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle[3]   = {NAVT_INVALID_NUM, NAVT_INVALID_NUM, NAVT_INVALID_NUM};
    NAV_UBYTE                   count            = 0;
    NAV_PARAM_FILTER_TYPE       filter_type      = NAV_FILTER_ALL;
    NAV_BROWSE_REQUEST          browse_request   = {0};
    TEST_NAVMRDVR_USER_CTX      user_ctx         = {0}; 

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_132_BrowMultTimesForSameHandle",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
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

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_132_BrowMultTimesForSameHandle",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(&browse_handle,
                                    param_bag, Test_NAVMRDVR_BrowsingCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_132_BrowMultTimesForSameHandle",
                "!!!!!! NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        browse_request.object_id                        = f_test_navmrdvr_pvr_obj_id;
        browse_request.starting_index                   = 0;
        browse_request.requested_count                  = 1;
        browse_request.browse_flag                      = NAV_BROWSE_METADATA;
        browse_request.property_filters.no_of_values    = 1;
        browse_request.property_filters.filter_type     = &filter_type;
        browse_request.browse_filter.number_of_filters  = 0;
        browse_request.browse_filter.filter             = NULL;
        browse_request.application_mem.allocated_memory = NULL;
        browse_request.application_mem.allocate_size    = 0;
        user_ctx.api_type      = NAV_API_TYPE_BROWSE;
        user_ctx.ntfy_type     = NAV_BROWSE_OK;
        user_ctx.browse_handle = browse_handle;

        for(count = 0; count < 3; count++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_132_BrowMultTimesForSameHandle", 
                "NAVIGATOR_API_Browse() Called [%u] time for the same handle",
                count));

            /* API to browse and to get the resp handle from Cb func */
            navigator_status = NAVIGATOR_API_Browse(browse_handle, 
                                                    param_bag, 
                                                    &browse_request, 
                                                    (NAV_USER_COOKIE)&user_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_132_BrowMultTimesForSameHandle",
                    "!!!!!!! NAVIGATOR_API_Browse(), navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMRDVR_BROWSE_TIMEOUT);
            OSTimeDly(50);
            resp_handle[count] = f_test_navmrdvr_browse_response.mrdvr_resp_handle;

            if((NAV_STATUS_OK    != f_test_navmrdvr_cb_status) || 
               (NAVT_INVALID_NUM == f_test_navmrdvr_browse_response.mrdvr_resp_handle) ||
               (1                != f_test_navmrdvr_browse_response.number_returned))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_132_BrowMultTimesForSameHandle",
                    "!!!!! Callback status (or) RespHandle (or) number_returned is failed, cb_status=[%u], RespHandle=[%u], number_returned==> Exp:[%u],Act:[%u]",
                    f_test_navmrdvr_cb_status,
                    f_test_navmrdvr_browse_response.mrdvr_resp_handle,
                    (USHORT)TEST_NAVMRDVR_MAX_REQCOUNT,
                    f_test_navmrdvr_browse_response.number_returned));
                ret_status = NOT_OK;
                break;
            }

            f_test_navmrdvr_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navmrdvr_browse_response, 0, sizeof(NAV_BROWSE_RESPONSE));

            ret_status = OK;
        }
        
    }while(0);

    for(count = 0; count < 3; count++)
    {
        /* Function to destroy parambag/Browse/Resp handles */
        if(OK != Test_NAVMRDVR_BrowDestroyHandles(PARAMBAG_INVALID_HANDLE, NAV_INVALID_HANDLE, resp_handle[count]))
        {
            ret_status = NOT_OK;
        }
    }

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }
    
    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_133_BrowAgainBySameHandleForDiffObjId
*
*  Description     : Testcase to browse multiple times for same handle 
*                    with different obj-id
*
*                  [Steps]:
*                    1) Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2) Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Create Browse session using NAVIGATOR_API_BrowseCreateSession()
*                    4)Do browse multiple times for same browse handle with different
*                       obj-id using NAVIGATOR_API_Browse()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Callback values shall be same as expected
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_133_BrowAgainBySameHandleForDiffObjId(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle[2]   = {NAVT_INVALID_NUM, NAVT_INVALID_NUM};
    NAV_UBYTE                   count            = 0;
    NAV_PARAM_FILTER_TYPE       filter_type      = NAV_FILTER_ALL;
    NAV_BROWSE_REQUEST          browse_request   = {0};
    TEST_NAVMRDVR_USER_CTX      user_ctx         = {0}; 

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_133_BrowAgainBySameHandleForDiffObjId",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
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

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_133_BrowAgainBySameHandleForDiffObjId",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(&browse_handle,
                                    param_bag, Test_NAVMRDVR_BrowsingCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_133_BrowAgainBySameHandleForDiffObjId",
                "!!!!!! NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        user_ctx.api_type      = NAV_API_TYPE_BROWSE;
        user_ctx.ntfy_type     = NAV_BROWSE_OK;
        user_ctx.browse_handle = browse_handle;

        for(count = 0; count < 2; count++)
        {
            if(count == 0)
            {
                browse_request.object_id = f_test_navmrdvr_pvr_obj_id;
            }
            
            if(count == 1)
            {
                browse_request.object_id = f_test_navmrdvr_item_obj_id;
            }

            browse_request.starting_index                   = 0;
            browse_request.requested_count                  = 1;
            browse_request.browse_flag                      = NAV_BROWSE_METADATA;
            browse_request.property_filters.no_of_values    = 1;
            browse_request.property_filters.filter_type     = &filter_type;
            browse_request.browse_filter.number_of_filters  = 0;
            browse_request.browse_filter.filter             = NULL;
            browse_request.application_mem.allocated_memory = NULL;
            browse_request.application_mem.allocate_size    = 0;
        
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_133_BrowAgainBySameHandleForDiffObjId", 
                "NAVIGATOR_API_Browse() Called [%u] time for the same handle",
                count));

            /* API to browse and to get the resp handle from Cb func */
            navigator_status = NAVIGATOR_API_Browse(browse_handle, 
                                                    param_bag, 
                                                    &browse_request, 
                                                    (NAV_USER_COOKIE)&user_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_133_BrowAgainBySameHandleForDiffObjId",
                    "!!!!!!! NAVIGATOR_API_Browse(), navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMRDVR_BROWSE_TIMEOUT);
            OSTimeDly(50);

            if((NAV_STATUS_OK    != f_test_navmrdvr_cb_status) || 
               (NAVT_INVALID_NUM == f_test_navmrdvr_browse_response.mrdvr_resp_handle) ||
               (1                != f_test_navmrdvr_browse_response.number_returned))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_133_BrowAgainBySameHandleForDiffObjId",
                    "!!!!! Callback status (or) RespHandle (or) number_returned is failed, cb_status=[%u], RespHandle=[%u], number_returned==> Exp:[%u],Act:[%u]",
                    f_test_navmrdvr_cb_status,
                    f_test_navmrdvr_browse_response.mrdvr_resp_handle,
                    (USHORT)TEST_NAVMRDVR_MAX_REQCOUNT,
                    f_test_navmrdvr_browse_response.number_returned));
                ret_status = NOT_OK;
                break;
            }

            resp_handle[count] = f_test_navmrdvr_browse_response.mrdvr_resp_handle;
            f_test_navmrdvr_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navmrdvr_browse_response, 0, sizeof(NAV_BROWSE_RESPONSE));
            memset(&browse_request, 0, sizeof(NAV_BROWSE_REQUEST));

            ret_status = OK;
        }
        
    }while(0);

    for(count = 0; count < 2; count++)
    {
        /* Function to destroy parambag/Browse/Resp handles */
        if(OK != Test_NAVMRDVR_BrowDestroyHandles(PARAMBAG_INVALID_HANDLE, NAV_INVALID_HANDLE, resp_handle[count]))
        {
            ret_status = NOT_OK;
        }
    }

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }
    
    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_134_BrowAgainBySameHandleForDiffFlag
*
*  Description     : Testcase to browse multiple times for same handle with
*                    different browse flag (NAV_BROWSE_METADATA / NAV_BROWSE_DIRETCHILDREN)
*
*                  [Steps]:
*                    1) Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2) Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Create Browse session using NAVIGATOR_API_BrowseCreateSession()
*                    4)Do browse multiple times for same browse handle with different
*                       browse_flag using NAVIGATOR_API_Browse()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Callback values shall be same as expected
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_134_BrowAgainBySameHandleForDiffFlag(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle[2]   = {NAVT_INVALID_NUM, NAVT_INVALID_NUM};
    NAV_UBYTE                   count            = 0;
    NAV_PARAM_FILTER_TYPE       filter_type      = NAV_FILTER_ALL;
    NAV_BROWSE_REQUEST          browse_request   = {0};
    TEST_NAVMRDVR_USER_CTX      user_ctx         = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_134_BrowAgainBySameHandleForDiffFlag",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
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

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_134_BrowAgainBySameHandleForDiffFlag",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(&browse_handle,
                                    param_bag, Test_NAVMRDVR_BrowsingCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_134_BrowAgainBySameHandleForDiffFlag",
                "!!!!!! NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        user_ctx.api_type      = NAV_API_TYPE_BROWSE;
        user_ctx.ntfy_type     = NAV_BROWSE_OK;
        user_ctx.browse_handle = browse_handle;

        for(count = 0; count < 2; count++)
        {
            if(count == 0)
            {
                browse_request.browse_flag      = NAV_BROWSE_METADATA;
                browse_request.requested_count  = 1;
            }
            
            if(count == 1)
            {
                browse_request.browse_flag      = NAV_BROWSE_DIRETCHILDREN;
                browse_request.requested_count  = 2;
            }

            browse_request.object_id                        = (NAV_UBYTE *)NAV_UPNP_ROOT_CONTAINER_ID;
            browse_request.starting_index                   = 0;
            browse_request.property_filters.no_of_values    = 1;
            browse_request.property_filters.filter_type     = &filter_type;
            browse_request.browse_filter.number_of_filters  = 0;
            browse_request.browse_filter.filter             = NULL;
            browse_request.application_mem.allocated_memory = NULL;
            browse_request.application_mem.allocate_size    = 0;
        
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_134_BrowAgainBySameHandleForDiffFlag", 
                "NAVIGATOR_API_Browse() Called [%u] time for the same handle",
                count));

            /* API to browse and to get the resp handle from Cb func */
            navigator_status = NAVIGATOR_API_Browse(browse_handle, 
                                                    param_bag, 
                                                    &browse_request, 
                                                    (NAV_USER_COOKIE)&user_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_134_BrowAgainBySameHandleForDiffFlag",
                    "!!!!!!! NAVIGATOR_API_Browse(), navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMRDVR_BROWSE_TIMEOUT);
            OSTimeDly(50);

            if((NAV_STATUS_OK              != f_test_navmrdvr_cb_status) || 
               (NAVT_INVALID_NUM           == f_test_navmrdvr_browse_response.mrdvr_resp_handle) ||
               (browse_request.requested_count != f_test_navmrdvr_browse_response.number_returned))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_134_BrowAgainBySameHandleForDiffFlag",
                    "!!!!! Callback status (or) RespHandle (or) number_returned is failed, cb_status=[%u], RespHandle=[%u], number_returned==> Exp:[%u],Act:[%u]",
                    f_test_navmrdvr_cb_status,
                    f_test_navmrdvr_browse_response.mrdvr_resp_handle,
                    browse_request.requested_count,
                    f_test_navmrdvr_browse_response.number_returned));
                ret_status = NOT_OK;
                break;
            }

            resp_handle[count] = f_test_navmrdvr_browse_response.mrdvr_resp_handle;
            f_test_navmrdvr_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navmrdvr_browse_response, 0, sizeof(NAV_BROWSE_RESPONSE));
            memset(&browse_request, 0, sizeof(NAV_BROWSE_REQUEST));

            ret_status = OK;
        }
        
    }while(0);

    for(count = 0; count < 2; count++)
    {
        /* Function to destroy parambag/Browse/Resp handles */
        if(OK != Test_NAVMRDVR_BrowDestroyHandles(PARAMBAG_INVALID_HANDLE, NAV_INVALID_HANDLE, resp_handle[count]))
        {
            ret_status = NOT_OK;
        }
    }

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }
    
    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_135_BrowAgainBySameHandleForDiffParambag
*
*  Description     : Testcase to browse multiple times for same handle with
*                    different parambag
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Create Browse session using NAVIGATOR_API_BrowseCreateSession()
*                    4)Do browse multiple times for same browse handle with different
*                       parambag parameters using NAVIGATOR_API_Browse()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Callback values shall be same as expected
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_135_BrowAgainBySameHandleForDiffParambag(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag[2]     = {PARAMBAG_INVALID_HANDLE};
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle[2]   = {NAVT_INVALID_NUM, NAVT_INVALID_NUM};
    NAV_UBYTE                   count            = 0;
    NAV_PARAM_FILTER_TYPE       filter_type      = NAV_FILTER_ALL;
    NAV_BROWSE_REQUEST          browse_request   = {0};
    TEST_NAVMRDVR_USER_CTX      user_ctx         = {0};
    NAV_UBYTE                   dev_str[NAV_MAX_STR_LEN];

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_135_BrowAgainBySameHandleForDiffParambag",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        /* Function to Create and set parameters to its default values
         * for catalogue browsing 
         */
        parambag_status = Test_NAVMRDVR_BrowCreateAndSetParambag(&param_bag[0]);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_135_BrowAgainBySameHandleForDiffParambag",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(&browse_handle,
                                    param_bag[0], Test_NAVMRDVR_BrowsingCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_135_BrowAgainBySameHandleForDiffParambag",
                "!!!!!! NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        user_ctx.api_type      = NAV_API_TYPE_BROWSE;
        user_ctx.ntfy_type     = NAV_BROWSE_OK;
        user_ctx.browse_handle = browse_handle;

        browse_request.object_id                        = (NAV_UBYTE *)NAV_UPNP_ROOT_CONTAINER_ID;
        browse_request.starting_index                   = 0;
        browse_request.requested_count                  = 1;
        browse_request.property_filters.no_of_values    = 1;
        browse_request.browse_flag                      = NAV_BROWSE_METADATA;
        browse_request.property_filters.filter_type     = &filter_type;
        browse_request.browse_filter.number_of_filters  = 0;
        browse_request.browse_filter.filter             = NULL;
        browse_request.application_mem.allocated_memory = NULL;
        browse_request.application_mem.allocate_size    = 0;
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_135_BrowAgainBySameHandleForDiffParambag", 
            "NAVIGATOR_API_Browse() Called"));

        /* API to browse and to get the resp handle from Cb func */
        navigator_status = NAVIGATOR_API_Browse(browse_handle, 
                                                param_bag[0], 
                                                &browse_request, 
                                                (NAV_USER_COOKIE)&user_ctx);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_135_BrowAgainBySameHandleForDiffParambag",
                "!!!!!!! NAVIGATOR_API_Browse(), navigator_status=[%u]",
                navigator_status));
            ret_status = NOT_OK;
            break;
        }

        CoreDroidSemPend(TEST_NAVMRDVR_BROWSE_TIMEOUT);
        OSTimeDly(50);

        if((NAV_STATUS_OK    != f_test_navmrdvr_cb_status) || 
           (NAVT_INVALID_NUM == f_test_navmrdvr_browse_response.mrdvr_resp_handle) ||
           (1                != f_test_navmrdvr_browse_response.number_returned))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_135_BrowAgainBySameHandleForDiffParambag",
                "!!!!! Callback status (or) RespHandle (or) number_returned is failed, cb_status=[%u], RespHandle=[%u], number_returned==> Exp:[%u],Act:[%u]",
                f_test_navmrdvr_cb_status,
                f_test_navmrdvr_browse_response.mrdvr_resp_handle,
                (USHORT)TEST_NAVMRDVR_MAX_REQCOUNT,
                f_test_navmrdvr_browse_response.number_returned));
            ret_status = NOT_OK;
            break;
        }

        resp_handle[0] = f_test_navmrdvr_browse_response.mrdvr_resp_handle;
        f_test_navmrdvr_cb_status = NAV_STATUS_NOT_OK;
        memset(&f_test_navmrdvr_browse_response, 0, sizeof(NAV_BROWSE_RESPONSE));

        sprintf((char *)dev_str, (char *)"%s", f_test_navmrdvr_device_info.udn);
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_135_BrowAgainBySameHandleForDiffParambag", 
            "Device string Formed, %s", dev_str));

        /* Function to create parambag and to set Device-id parameters */
        parambag_status = Test_NAVMRDVR_BrowSetParambagForDevID(&param_bag[1], dev_str);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_135_BrowAgainBySameHandleForDiffParambag", 
            "NAVIGATOR_API_Browse() Called again for diff parambag"));

        /* API to browse and to get the resp handle from Cb func */
        navigator_status = NAVIGATOR_API_Browse(browse_handle, 
                                                param_bag[1], 
                                                &browse_request, 
                                                (NAV_USER_COOKIE)&user_ctx);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_135_BrowAgainBySameHandleForDiffParambag",
                "!!!!!!! NAVIGATOR_API_Browse(), navigator_status=[%u]",
                navigator_status));
            ret_status = NOT_OK;
            break;
        }

        CoreDroidSemPend(TEST_NAVMRDVR_BROWSE_TIMEOUT);
        OSTimeDly(50);

        if((NAV_STATUS_OK    != f_test_navmrdvr_cb_status) || 
           (NAVT_INVALID_NUM == f_test_navmrdvr_browse_response.mrdvr_resp_handle) ||
           (1                != f_test_navmrdvr_browse_response.number_returned))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_135_BrowAgainBySameHandleForDiffParambag",
                "!!!!! Callback values failed when browse by diff parambag, cb_status=[%u], RespHandle=[%u], number_returned==> Exp:[%u],Act:[%u]",
                f_test_navmrdvr_cb_status,
                f_test_navmrdvr_browse_response.mrdvr_resp_handle,
                (USHORT)TEST_NAVMRDVR_MAX_REQCOUNT,
                f_test_navmrdvr_browse_response.number_returned));
            ret_status = NOT_OK;
            break;
        }

        resp_handle[1] = f_test_navmrdvr_browse_response.mrdvr_resp_handle;

        ret_status = OK;

        
    }while(0);

    for(count = 0; count < 2; count++)
    {
        /* Function to destroy parambag/Browse/Resp handles */
        if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag[count], NAV_INVALID_HANDLE, resp_handle[count]))
        {
            ret_status = NOT_OK;
        }
    }

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(PARAMBAG_INVALID_HANDLE, browse_handle, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }
    
    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_136_BrowVariousBrowseReqs
*
*  Description     : Testcase to start browse by passing various browse request
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Create Browse session using NAVIGATOR_API_BrowseCreateSession() 
*                    4)Pass various(Valid/Invalid) BrowseReq params
*                    5)Start browse operation using NAVIGATOR_API_Browse() 
*                    6)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-5 shall be same as expected status
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_136_BrowVariousBrowseReqs(NAV_ULONG testcase_id)
{
    STATUS                 ret_status       = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS         navigator_status = NAV_STATUS_NOT_OK;
    NAV_API_STATUS         exp_nav_status   = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE   browse_handle    = NAV_INVALID_HANDLE;
    NAV_OPERATION_HANDLE   resp_handle      = NAVT_INVALID_NUM;
    NAV_BROWSE_REQUEST     *browse_request  = NULL;
    TEST_NAVMRDVR_USER_CTX user_ctx         = {0};
    NAV_UBYTE              indx             = testcase_id % NAVMRDVR_TESTCASE_136;

    TEST_NAVMRDVR_BROWSE_REQ browse_req[] =
    {
        /* 00 */ {"*****",                      0,  1,  NAV_BROWSE_DIRETCHILDREN,                   1, {NAV_FILTER_OBJECT_ID},      CDS_VIDEO_ITEM},
        /* 01 */ {"",                           0,  1,  NAV_BROWSE_DIRETCHILDREN,                   1, {NAV_FILTER_OBJECT_ID},      CDS_VIDEO_ITEM},
        /* 02 */ {NAV_UPNP_ROOT_CONTAINER_ID,   3,  2,  NAV_BROWSE_DIRETCHILDREN,                   1, {NAV_FILTER_OBJECT_ID},      CDS_VIDEO_ITEM},
        /* 03 */ {NAV_UPNP_ROOT_CONTAINER_ID,   1,  2,  NAV_BROWSE_DIRETCHILDREN,                   1, {NAV_FILTER_OBJECT_ID},      CDS_VIDEO_ITEM},
        /* 04 */ {NAV_UPNP_ROOT_CONTAINER_ID,   0,  0,  NAV_BROWSE_DIRETCHILDREN,                   1, {NAV_FILTER_OBJECT_ID},      CDS_VIDEO_ITEM},
        /* 05 */ {NAV_UPNP_ROOT_CONTAINER_ID,   0,  1, (NAV_BROWSE_REQUEST_TYPE)TEST_NAVMRDVR_INVLAID_VALUE, 1, {NAV_FILTER_OBJECT_ID},CDS_VIDEO_ITEM},
        /* 06 */ {{0},                          0,  1,  NAV_BROWSE_DIRETCHILDREN,                   1, {NAV_FILTER_OBJECT_ID},      CDS_VIDEO_ITEM},
        /* 07 */ {NAV_UPNP_ROOT_CONTAINER_ID,   0,  1,  NAV_BROWSE_METADATA,                        1, {NAV_FILTER_CHANNEL_ID},     CDS_VIDEO_ITEM},
        /* 08 */ {{0},                          0,  1,  NAV_BROWSE_METADATA,                        1, {NAV_FILTER_CHANNEL_ID},     CDS_VIDEO_ITEM},
        /* 09 */ {NAV_UPNP_ROOT_CONTAINER_ID,   0,  2,  NAV_BROWSE_DIRETCHILDREN,                   1, {NAV_FILTER_OBJECT_ID},      CDS_VIDEO_ITEM},
        /* 10 */ {NAV_UPNP_ROOT_CONTAINER_ID,   0,  2,  NAV_BROWSE_DIRETCHILDREN,                   1, {NAV_FILTER_OBJECT_ID},      CDS_AUDIO_ITEM},
        /* 11 */ {NAV_UPNP_ROOT_CONTAINER_ID,   0,  2,  NAV_BROWSE_DIRETCHILDREN,                   1, {NAV_FILTER_OBJECT_ID}, (NAV_OBJECT_TYPE)TEST_NAVMRDVR_INVLAID_VALUE}
    };
    
    f_test_navmrdvr_cb_status = NAV_STATUS_NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_136_BrowVariousBrowseReqs",
        "Entry, indx=[%u], TcId=[%u]", indx, testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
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

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_136_BrowVariousBrowseReqs",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(&browse_handle,
                                    param_bag, Test_NAVMRDVR_BrowsingCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_136_BrowVariousBrowseReqs",
                "!!!!! NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        browse_request = (NAV_BROWSE_REQUEST *)NAV_PORT_malloc(sizeof(NAV_BROWSE_REQUEST));
        if((NULL == browse_request))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_136_BrowVariousBrowseReqs",
                "!!!!!Memory Allocation FAILED for browse_request"));
            break;
        }

        memset(browse_request, 0x00, sizeof(NAV_BROWSE_REQUEST));

        browse_request->object_id = (NAV_UBYTE *)NAV_PORT_malloc(NAV_MAX_STR_LEN);
        browse_request->property_filters.filter_type = NAV_PORT_malloc(sizeof(NAV_PARAM_FILTER_TYPE));
        if((NULL == browse_request->object_id) || (NULL == browse_request->property_filters.filter_type))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_136_BrowVariousBrowseReqs",
                "!!!!!Memory Allocation FAILED for object_id (or) filter_type"));
            break;
        }

        memset(browse_request->object_id, 0x00, NAV_MAX_STR_LEN);
        memset(browse_request->property_filters.filter_type, 0x00, sizeof(NAV_PARAM_FILTER_TYPE));

        if((testcase_id == NAVMRDVR_TESTCASE_142) || 
           (testcase_id == NAVMRDVR_TESTCASE_144))
        {
            strcpy((char *)browse_request->object_id, (char *)f_test_navmrdvr_item_obj_id);
        }
        else
        {
            strcpy((char *)browse_request->object_id, (char *)browse_req[indx].object_id_str);
        }

        browse_request->starting_index                = browse_req[indx].starting_index;
        browse_request->requested_count               = browse_req[indx].requested_count;
        browse_request->browse_flag                   = browse_req[indx].browse_flag;
        browse_request->property_filters.no_of_values = browse_req[indx].no_of_values;
        browse_request->property_filters.filter_type  = &browse_req[indx].filter_type[0];
        
        browse_request->application_mem.allocated_memory = NULL;
        browse_request->application_mem.allocate_size    = 0;

        if((testcase_id == NAVMRDVR_TESTCASE_146) || 
           (testcase_id == NAVMRDVR_TESTCASE_147))
        {
            browse_request->browse_filter.number_of_filters = 1;
            browse_request->browse_filter.filter            = (NAV_USHORT *)&browse_req[indx].browse_filter;
        }
        else
        {
            browse_request->browse_filter.number_of_filters = 0;
            browse_request->browse_filter.filter            = NULL;
        }

        user_ctx.browse_handle = browse_handle;
        user_ctx.api_type      = NAV_API_TYPE_BROWSE;

        switch(testcase_id)
        {   
            case NAVMRDVR_TESTCASE_136:
            case NAVMRDVR_TESTCASE_137:
            case NAVMRDVR_TESTCASE_141:
            case NAVMRDVR_TESTCASE_142:
            case NAVMRDVR_TESTCASE_146:
            case NAVMRDVR_TESTCASE_147:
            case NAVMRDVR_TESTCASE_148:
            {
                exp_nav_status     = NAV_STATUS_ASYNC;
                user_ctx.ntfy_type = NAV_BROWSE_NOT_OK;
            }
            break;

            case NAVMRDVR_TESTCASE_138:
            {
                exp_nav_status     = NAV_STATUS_ASYNC;
                user_ctx.ntfy_type = NAV_BROWSE_EMPTY;
            }
            break;

            default:
            {
                exp_nav_status     = NAV_STATUS_ASYNC;
                user_ctx.ntfy_type = NAV_BROWSE_OK;
            }
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_136_BrowVariousBrowseReqs", "NAVIGATOR_API_Browse() Called"));

        /* API to browse and to get the resp handle from Cb func */
        navigator_status = NAVIGATOR_API_Browse(browse_handle, param_bag, 
                                                browse_request, 
                                                (NAV_USER_COOKIE)&user_ctx);

        if(NAV_STATUS_ASYNC == navigator_status)
        {
            CoreDroidSemPend(TEST_NAVMRDVR_BROWSE_TIMEOUT);
            OSTimeDly(50);
            
            resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle;

            if(f_test_navmrdvr_cb_status != NAV_STATUS_OK)
            {
                break;
            }
        }
         
        if(exp_nav_status != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_136_BrowVariousBrowseReqs",
                "!!!!!!NAVIGATOR_API_Browse() failed, navigator_status -> Exp:%u, Act:%u",
                navigator_status, exp_nav_status));
            break;
        }

        /* This switch case is to validate the testcase */
        switch(testcase_id)
        {   
            case NAVMRDVR_TESTCASE_139:
            {
                if(f_test_navmrdvr_browse_response.number_returned == browse_request->requested_count )
                {
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "NAVMRDVR_136_BrowVariousBrowseReqs",
                        "!!!!!!number_returned in Callback is failed, Exp:%u, Act:%u",
                        browse_request->requested_count,
                        f_test_navmrdvr_browse_response.number_returned));
                }
            }
            break;

            case NAVMRDVR_TESTCASE_140:
            {
                if(f_test_navmrdvr_browse_response.number_returned != 0)
                {
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "NAVMRDVR_136_BrowVariousBrowseReqs",
                        "!!!!!!number_returned in Callback is failed, Exp:%u, Act:%u",
                        (NAV_USHORT)TEST_NAVMRDVR_MAX_REQCOUNT,
                        f_test_navmrdvr_browse_response.number_returned));
                }
            }
            break;

            default:
            {
                ret_status = OK;
            }
            break;
        }
        
    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != browse_request)
    {
        if(NULL != browse_request->object_id)
        {
            NAV_PORT_free(browse_request->object_id);
        }

        if(NULL != browse_request->property_filters.filter_type)
        {
            NAV_PORT_free(browse_request->property_filters.filter_type);
        }
        
        NAV_PORT_free(browse_request);
    }

    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_149_BrowCreateMoreThanMaxSessions
*
*  Description     : Testcase to create more than maximum sessions
*
*                  [Steps]:
*                    1) Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2) Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Create Browse session more than max sessions using
*                       NAVIGATOR_API_BrowseCreateSession()
*                    4)Destroy all created browse sessions using 
*                       NAVIGATOR_API_BrowseDestroySession()
*                    5)Finally destroy parambag handle using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : navigator_status shall be NAV_STATUS_NOT_OK
*                                    after the max session
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_149_BrowCreateMoreThanMaxSessions(NAV_ULONG testcase_id)
{
    STATUS                  ret_status       = NOT_OK;
    PARAMBAG_API_STATUS     parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS          navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG  param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE    browse_handle[NAV_MAX_BROWSE_SESSIONS] = {NAV_INVALID_HANDLE};
    NAV_UBYTE               indx             = 0;
    NAV_UBYTE               del_count        = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_149_BrowCreateMoreThanMaxSessions", "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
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

        for(indx = 0; indx <= NAV_MAX_BROWSE_SESSIONS; indx++)
        {
            /* Create Browse session more than max sessions */
            navigator_status = NAVIGATOR_API_BrowseCreateSession(
                                                &browse_handle[indx], param_bag, 
                                                Test_NAVMRDVR_BrowsingCallBack);
            if(navigator_status == NAV_STATUS_OK)
            {
                del_count++;
            }
            else
            if((navigator_status == NAV_STATUS_NOT_OK) && 
               (indx             == NAV_MAX_BROWSE_SESSIONS))
            {
                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_149_BrowCreateMoreThanMaxSessions",
                    "!!!!! NAVIGATOR_API_BrowseCreateSession() failed in the [%u] session, navigator_status:[%u]",
                    indx, navigator_status));
                break;
            }
        }

        for(indx = 0; indx < del_count; indx++)
        {
            /* Destroy all created browse sessions */
            navigator_status = NAVIGATOR_API_BrowseDestroySession(browse_handle[indx]);
            if(NAV_STATUS_OK != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_149_BrowCreateMoreThanMaxSessions",
                    "!!!!! NAVIGATOR_API_BrowseDestroySession() failed in the [%u] session, navigator_status:[%u]",
                    indx, navigator_status));
                ret_status = NOT_OK;
                break;
            }
        }
        
    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, NAV_INVALID_HANDLE, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_150_BrowInvalidParambagInOneSession
*
*  Description     : Testcase to pass invalid parambag in one session
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Create 2 sessions using NAVIGATOR_API_BrowseCreateSession()
*                    4)Pass invalid parambag in second session using 
*                       NAVIGATOR_API_Browse()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : navigator_status shall be NAV_STATUS_OK for 
*                           1st session & NAV_STATUS_NOT_OK for 2nd session
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_150_BrowInvalidParambagInOneSession(NAV_ULONG testcase_id)
{
    STATUS                 ret_status           = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status      = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS         navigator_status     = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag[2]         = {PARAMBAG_INVALID_HANDLE};
    NAV_UBYTE              indx                 = 0;
    NAV_BROWSE_REQUEST     browse_request       = {0};
    NAV_PARAM_FILTER_TYPE  filter_type          = NAV_FILTER_ALL;
    TEST_NAVMRDVR_USER_CTX user_ctx             = {0};
    NAV_ULONG              resp_handle          = NAVT_INVALID_NUM;
    NAV_OPERATION_HANDLE   browse_handle[NAV_MAX_BROWSE_SESSIONS] = {NAV_INVALID_HANDLE};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_150_BrowInvalidParambagInOneSession",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        /* Function to Create and set parameters to its default values
         * for catalogue browsing 
         */
        parambag_status = Test_NAVMRDVR_BrowCreateAndSetParambag(&param_bag[0]);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        for(indx = 0; indx < 2; indx++)
        {
            /* Create Browse session */
            navigator_status = NAVIGATOR_API_BrowseCreateSession(
                                                &browse_handle[indx], param_bag[indx], 
                                                Test_NAVMRDVR_BrowsingCallBack);
            if(  ((indx == 0) && (navigator_status == NAV_STATUS_OK)) ||
                 ((indx == 1) && (navigator_status == NAV_STATUS_NOT_OK))  )
            {
                navigator_status = NAV_STATUS_OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_150_BrowInvalidParambagInOneSession",
                    "!!!!! NAVIGATOR_API_BrowseCreateSession() failed in the [%u] session, navigator_status:[%u]",
                    indx, navigator_status));
                navigator_status = NAV_STATUS_NOT_OK;
                break;
            }
        }

        if(navigator_status != NAV_STATUS_OK)
        {
            break;
        }

        browse_request.object_id                        = f_test_navmrdvr_item_obj_id;
        browse_request.starting_index                   = 0;
        browse_request.requested_count                  = 1;
        browse_request.browse_flag                      = NAV_BROWSE_METADATA;
        browse_request.property_filters.no_of_values    = 1;
        browse_request.property_filters.filter_type     = &filter_type;
        browse_request.browse_filter.number_of_filters  = 0;
        browse_request.browse_filter.filter             = NULL;
        browse_request.application_mem.allocated_memory = NULL;
        browse_request.application_mem.allocate_size    = 0;
        
        user_ctx.api_type       = NAV_API_TYPE_BROWSE;
        user_ctx.ntfy_type      = NAV_BROWSE_OK;
        user_ctx.browse_handle  = browse_handle[0];
            
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_150_BrowInvalidParambagInOneSession", 
            "NAVIGATOR_API_Browse() Called for the [%u] session", indx));

        /* API to browse and to get the resp handle from Cb func */
        navigator_status = NAVIGATOR_API_Browse(browse_handle[0], 
                                                param_bag[0], 
                                                &browse_request, 
                                                (NAV_USER_COOKIE)&user_ctx);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_150_BrowInvalidParambagInOneSession",
                "!!!!!!NAVIGATOR_API_Browse() Failed, navigator_status ==> [%u]",
                navigator_status));
            break;
        }

        CoreDroidSemPend(TEST_NAVMRDVR_BROWSE_TIMEOUT);
        OSTimeDly(50);
        resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle;

        if(f_test_navmrdvr_cb_status == NAV_STATUS_OK)
        {
            ret_status = OK;
        }
        
    }while(0);

    for(indx = 0; indx < 2; indx++)
    {
        /* Function to destroy parambag/Browse/Resp handles */
        if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag[indx], browse_handle[indx], NAVT_INVALID_NUM))
        {
            ret_status = NOT_OK;
        }
    }

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(PARAMBAG_INVALID_HANDLE, NAV_INVALID_HANDLE, resp_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_151_BrowVariousParamForNavtoolIndx
*
*  Description     : Testcase to check various parameters to Navtool Indx API
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Initiate browse operation & get resp handle using
*                       Test_NAVMRDVR_BrowsPerformBrowseOperation()
*                    4)Pass various parameters(valid/invalid) for 
*                       NAVTOOLS_API_GetParameter_AtIndex()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : step-4 shall return expected status
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_151_BrowVariousParamForNavtoolIndx(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAVT_STATUS                 navtool_status   = NAVT_STATUS_NOT_OK;
    NAVT_STATUS                 exp_status       = NAVT_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_ULONG                   dup_resp_handle  = NAVT_INVALID_NUM;
    TEST_NAVMRDVR_BROWSE_DATA   browse_data;
    NAV_ULONG                   indx             = 0;
    NAVT_REQUESTED_DATA_TYPES   data             = {0};
    NAVT_REQ_PROPERTY_TYPE      prop_type;
    NAVT_UINT32                 num_of_data;
    NAVT_REQ_PROPERTY_DATA_TYPE data_type;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_151_BrowVariousParamForNavtoolIndx",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMRDVR_BROWSE_DATA));

        /* Function to Create and set parameters to its default values
         * for catalogue browsing 
         */
        parambag_status = Test_NAVMRDVR_BrowCreateAndSetParambag(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        strcpy((char *)browse_data.browse_req.object_id_str, (char *)NAV_UPNP_ROOT_CONTAINER_ID);
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = TEST_NAVMRDVR_MAX_REQCOUNT;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_DIRETCHILDREN;
        browse_data.browse_req.no_of_values     = 1;
        browse_data.browse_req.filter_type[0]   = NAV_FILTER_OBJECT_ID;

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

        switch(testcase_id)
        {

            case NAVMRDVR_TESTCASE_151:
            {
                dup_resp_handle = NAVT_INVALID_NUM;
                indx            = 0;
                num_of_data     = 1;
                prop_type       = PARAM_TYPE_OBJECT_ID;
                data_type       = DATATYPE_SYSTEM_STRING;
                exp_status      = NAVT_STATUS_NOT_OK;
            }
            break;

            case NAVMRDVR_TESTCASE_152:
            {
                dup_resp_handle = (NAV_ULONG)TEST_NAVMRDVR_INVLAID_VALUE;
                indx            = 0;
                num_of_data     = 1;
                prop_type       = PARAM_TYPE_OBJECT_ID;
                data_type       = DATATYPE_SYSTEM_STRING;
                exp_status      = NAVT_STATUS_NOT_OK;
            }
            break;

            case NAVMRDVR_TESTCASE_153:
            {
                dup_resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle;
                indx            = f_test_navmrdvr_browse_response.total_count + 1;
                num_of_data     = 1;
                prop_type       = PARAM_TYPE_OBJECT_ID;
                data_type       = DATATYPE_SYSTEM_STRING;
                exp_status      = NAVT_STATUS_NOT_OK;
            }
            break;

            case NAVMRDVR_TESTCASE_154:
            {
                dup_resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle;
                indx            = 0;
                num_of_data     = 0;
                prop_type       = PARAM_TYPE_OBJECT_ID;
                data_type       = DATATYPE_SYSTEM_STRING;
                exp_status      = NAVT_STATUS_OK;
            }
            break;

            case NAVMRDVR_TESTCASE_155:
            {
                dup_resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle;
                indx            = 0;
                num_of_data     = 5;
                prop_type       = PARAM_TYPE_OBJECT_ID;
                data_type       = DATATYPE_SYSTEM_STRING;
                exp_status      = NAVT_STATUS_OK;
            }
            break;

            case NAVMRDVR_TESTCASE_156:
            {
                dup_resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle;
                indx            = 0;
                num_of_data     = 1;
                prop_type       = (NAVT_REQ_PROPERTY_TYPE)TEST_NAVMRDVR_INVLAID_VALUE;
                data_type       = DATATYPE_SYSTEM_STRING;
                exp_status      = NAVT_STATUS_INVALID_PARAMS;
            }
            break;

            case NAVMRDVR_TESTCASE_157:
            {
                dup_resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle;
                indx            = 0;
                num_of_data     = 1;
                prop_type       = PARAM_TYPE_OBJECT_ID;
                data_type       = DATATYPE_NONE;
                exp_status      = NAVT_STATUS_INVALID_PARAMS;
            }
            break;

            case NAVMRDVR_TESTCASE_158:
            {
                dup_resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle;
                indx            = 0;
                num_of_data     = 1;
                prop_type       = PARAM_TYPE_OBJECT_ID;
                data_type       = (NAVT_REQ_PROPERTY_DATA_TYPE)TEST_NAVMRDVR_INVLAID_VALUE;
                exp_status      = NAVT_STATUS_INVALID_PARAMS;
            }
            break;

            default:
            {
                dup_resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle;
                indx            = 0;
                num_of_data     = 1;
                prop_type       = PARAM_TYPE_OBJECT_ID;
                data_type       = DATATYPE_SYSTEM_STRING;
            }
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_151_BrowVariousParamForNavtoolIndx",
            "NAVIGATOR_API_GetParameter_AtIndex(), resp_handle=[%u], indx=[%u], num_of_data=[%u], prop_type=[%u], data_type=[%u]",
            dup_resp_handle, indx, num_of_data, prop_type, data_type));

        if(testcase_id == NAVMRDVR_TESTCASE_159)
        {
            /* Navtool API to get parameter by its indx value for its Null data */
            navtool_status = NAVTOOLS_API_GetParameter_AtIndex(dup_resp_handle,
                                            indx, num_of_data, prop_type,
                                            data_type, NULL);
        }
        else
        {
            /* Navtool API to get parameter by its indx value */
            navtool_status = NAVTOOLS_API_GetParameter_AtIndex(dup_resp_handle,
                                            indx, num_of_data, prop_type,
                                            data_type, &data);
        }

        if(exp_status != navtool_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_151_BrowVariousParamForNavtoolIndx",
                "!!!!!NAVTOOLS_API_GetParameter_AtIndex() Failed, exp_status=[%u], navtool_status=[%u]", 
                exp_status, navtool_status));
            ret_status = NOT_OK;
            break;
        }

        ret_status = OK;

    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, 
                            f_test_navmrdvr_browse_response.mrdvr_resp_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_160_BrowVariousParamForRespCount
*
*  Description     : Testcase to check various parameters to Navtool RespCount API
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Initiate browse operation & get resp handle using
*                       Test_NAVMRDVR_BrowsPerformBrowseOperation()
*                    4)Pass various parameters(valid/invalid) for 
*                       NAVTOOLS_API_GetResponse_count()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : step-4 shall return expected status
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_160_BrowVariousParamForRespCount(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAVT_STATUS                 navtool_status   = NAVT_STATUS_NOT_OK;
    NAVT_STATUS                 exp_status       = NAVT_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;
    NAVT_ULONG                  act_count        = 0;
    TEST_NAVMRDVR_BROWSE_DATA   browse_data;
    NAVT_RESP_COUNT_TYPE        count_type       = RESP_COUNT_NONE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_160_BrowVariousParamForRespCount",
        "Entry, testcase_id:%lu", testcase_id));
    
    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMRDVR_BROWSE_DATA));

        /* Function to Create and set parameters to its default values
         * for catalogue browsing 
         */
        parambag_status = Test_NAVMRDVR_BrowCreateAndSetParambag(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        strcpy((char *)browse_data.browse_req.object_id_str, (char *)NAV_UPNP_ROOT_CONTAINER_ID);
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = TEST_NAVMRDVR_MAX_REQCOUNT;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_DIRETCHILDREN;
        browse_data.browse_req.no_of_values     = 1;
        browse_data.browse_req.filter_type[0]   = NAV_FILTER_OBJECT_ID;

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

        switch(testcase_id)
        {
            case NAVMRDVR_TESTCASE_160:
            {
                resp_handle = NAVT_INVALID_NUM;
                count_type  = RESP_COUNT_TOTAL;
                exp_status  = NAVT_STATUS_NOT_OK;
            }
            break;

            case NAVMRDVR_TESTCASE_161:
            {
                resp_handle = (NAV_ULONG)TEST_NAVMRDVR_INVLAID_VALUE;
                count_type  = RESP_COUNT_TOTAL;
                exp_status  = NAVT_STATUS_NOT_OK;
            }
            break;

            case NAVMRDVR_TESTCASE_162:
            {
                resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle;
                count_type  = RESP_COUNT_NONE;
                exp_status  = NAVT_STATUS_INVALID_PARAMS;
            }
            break;

            case NAVMRDVR_TESTCASE_163:
            {
                resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle;
                count_type  = (NAVT_RESP_COUNT_TYPE)TEST_NAVMRDVR_INVLAID_VALUE;
                exp_status  = NAVT_STATUS_INVALID_PARAMS;
            }
            break;

            default:
            {
                resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle;
                count_type  = RESP_COUNT_TOTAL;
                exp_status  = NAVT_STATUS_INVALID_PARAMS;
            }
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_160_BrowVariousParamForRespCount",
            "NAVTOOLS_API_GetResponse_count(), resp_handle=[%u], count_type=[%u]",
            resp_handle, count_type));

        if(testcase_id == NAVMRDVR_TESTCASE_164)
        {   
            navtool_status = NAVTOOLS_API_GetResponse_count(resp_handle, 
                                                            count_type, NULL);
        }
        else
        {   
            navtool_status = NAVTOOLS_API_GetResponse_count(resp_handle, 
                                                            count_type, &act_count);
        }
        
        if(exp_status != navtool_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_160_BrowVariousParamForRespCount",
                "!!!!! NAVTOOLS_API_GetResponse_count() Failed, exp_status=[%u], navigator_status=[%u]",
                exp_status, navtool_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, f_test_navmrdvr_browse_response.mrdvr_resp_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_165_BrowVariousParamForPropCount
*
*  Description     : Testcase to check various parameters to Navtool PropCount API
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Initiate browse operation & get resp handle using
*                       Test_NAVMRDVR_BrowsPerformBrowseOperation()
*                    4)Pass various parameters(valid/invalid) for 
*                       NAVTOOLS_API_GetProperty_count()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : step-4 shall return expected status
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_165_BrowVariousParamForPropCount(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAVT_STATUS                 navtool_status   = NAVT_STATUS_NOT_OK;
    NAVT_STATUS                 exp_status       = NAVT_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;
    NAVT_ULONG                  act_count        = 0;
    TEST_NAVMRDVR_BROWSE_DATA   browse_data;
    NAV_ULONG                   indx             = 0;
    NAVT_REQ_PROPERTY_TYPE      prop_type        = PARAM_TYPE_OBJECT_ID;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_165_BrowVariousParamForPropCount",
        "Entry, testcase_id:%lu", testcase_id));
    
    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMRDVR_BROWSE_DATA));

        /* Function to Create and set parameters to its default values
         * for catalogue browsing 
         */
        parambag_status = Test_NAVMRDVR_BrowCreateAndSetParambag(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        strcpy((char *)browse_data.browse_req.object_id_str, (char *)NAV_UPNP_ROOT_CONTAINER_ID);
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = TEST_NAVMRDVR_MAX_REQCOUNT;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_DIRETCHILDREN;
        browse_data.browse_req.no_of_values     = 1;
        browse_data.browse_req.filter_type[0]   = NAV_FILTER_OBJECT_ID;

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
        
        switch(testcase_id)
        {
            case NAVMRDVR_TESTCASE_165:
            {
                resp_handle = NAVT_INVALID_NUM;
                indx        = 0;
                prop_type   = PARAM_TYPE_OBJECT_ID;
                exp_status  = NAVT_STATUS_NOT_OK;
            }
            break;

            case NAVMRDVR_TESTCASE_166:
            {
                resp_handle = (NAV_ULONG)TEST_NAVMRDVR_INVLAID_VALUE;
                indx        = 0;
                prop_type   = PARAM_TYPE_OBJECT_ID;
                exp_status  = NAVT_STATUS_NOT_OK;
            }
            break;

            case NAVMRDVR_TESTCASE_167:
            {
                resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle;
                indx        = f_test_navmrdvr_browse_response.total_count + 1;
                prop_type   = PARAM_TYPE_OBJECT_ID;
                exp_status  = NAVT_STATUS_NOT_OK;
            }
            break;

            case NAVMRDVR_TESTCASE_168:
            {
                resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle;
                indx        = 0;
                prop_type   = (NAVT_REQ_PROPERTY_TYPE)TEST_NAVMRDVR_INVLAID_VALUE;
                exp_status  = NAVT_STATUS_NOT_OK;
            }
            break;

            case NAVMRDVR_TESTCASE_169:
            {
                resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle;
                indx        = 0;
                prop_type   = PARAM_TYPE_OBJECT_ID;
                exp_status  = NAVT_STATUS_NOT_OK;
            }
            break;
        }


        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_165_BrowVariousParamForPropCount",
            "NAVTOOLS_API_GetProperty_count() Called for indx=[%u]", 
            indx));

        if(testcase_id == NAVMRDVR_TESTCASE_169)
        {
            /* Navtool API to get its property count for Null param */
            navtool_status = NAVTOOLS_API_GetProperty_count(resp_handle, indx, 
                                                            prop_type, NULL);
        }
        else
        {
            /* Navtool API to get its property count for Null param */
            navtool_status = NAVTOOLS_API_GetProperty_count(resp_handle, indx, 
                                                        prop_type, &act_count);
        }
        
        if(exp_status != navtool_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_165_BrowVariousParamForPropCount",
                "!!!!! NAVTOOLS_API_GetResponse_count() Failed for indx:%u, navtool_status=Exp:%u, Act:%u",
                indx, exp_status, navtool_status));
            ret_status = NOT_OK;
            break;
        }

        ret_status = OK;
        
    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, f_test_navmrdvr_browse_response.mrdvr_resp_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);
    
    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_170_BrowWithoutSetParambag
*
*  Description     : Testcase to browse without set parambag values 
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create a parameter bag using PARAMBAG_API_Create()
*                    3)Initiate browse operation & get resp handle using
*                       Test_NAVMRDVR_BrowsPerformBrowseOperation()
*                    4)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : step-3 shall return NAV_STATUS_INVALID_PARAMS
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_170_BrowWithoutSetParambag(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    TEST_NAVMRDVR_BROWSE_DATA   browse_data;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_170_BrowWithoutSetParambag",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMRDVR_BROWSE_DATA));

        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_170_BrowWithoutSetParambag",
                "!!!!! PARAMBAG_API_Create FAILED, parambag_status:[%u]",
                parambag_status));
            break;
        }

        strcpy((char *)browse_data.browse_req.object_id_str,(char *)f_test_navmrdvr_pvr_obj_id);
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = 1;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_METADATA;
        browse_data.browse_req.no_of_values     = 1;
        browse_data.browse_req.filter_type[0]   = NAV_FILTER_ALL;

        /* Function to initiate browse operation & to get resp handle */
        navigator_status = Test_NAVMRDVR_BrowsPerformBrowseOperation(&browse_handle,
                                                                param_bag,
                                                                &browse_data);
        if(NAV_STATUS_INVALID_PARAMS != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_170_BrowWithoutSetParambag",
                "!!!!! NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_171_BrowStopBeforeResponse
*
*  Description     : Testcase to stop browse before gets response
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Create Browse session using NAVIGATOR_API_BrowseCreateSession()
*                    4)Start browse using NAVIGATOR_API_Browse()
*                    5)Immediately stop browse operation before get callback using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*                    6)Finally destroy created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : notify type should be NAV_BROWSE_NOT_OK in
*                                    a browse callback function
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_171_BrowStopBeforeResponse(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;
    NAV_BROWSE_REQUEST          browse_request   = {0};
    TEST_NAVMRDVR_USER_CTX      user_ctx         = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_171_BrowStopBeforeResponse",
        "Entry, testcase_id:%lu", testcase_id));
    
    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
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

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_171_BrowStopBeforeResponse",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(&browse_handle,
                                    param_bag, Test_NAVMRDVR_BrowsingCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_171_BrowStopBeforeResponse",
                "$$$$$$$ NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        browse_request.object_id = (NAV_UBYTE *)NAV_PORT_malloc(NAV_MAX_STR_LEN);
        browse_request.property_filters.filter_type = NAV_PORT_malloc(sizeof(NAV_PARAM_FILTER_TYPE));
        if((NULL == browse_request.object_id) ||
           (NULL == browse_request.property_filters.filter_type))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_171_BrowStopBeforeResponse",
                "!!!!! NAV_PORT_malloc(), filter_type FAILED"));
            break;
        }

        memset(browse_request.object_id, 0x00, NAV_MAX_STR_LEN);
        memset(browse_request.property_filters.filter_type, 0x00, sizeof(NAV_PARAM_FILTER_TYPE));

        browse_request.object_id                        = f_test_navmrdvr_pvr_obj_id;
        browse_request.starting_index                   = 0;
        browse_request.requested_count                  = 1;
        browse_request.browse_flag                      = NAV_BROWSE_METADATA;
        browse_request.property_filters.no_of_values    = 1;
        browse_request.property_filters.filter_type[0]  = NAV_FILTER_OBJECT_ID;
        browse_request.browse_filter.number_of_filters  = 0;
        browse_request.browse_filter.filter             = NULL;
        browse_request.application_mem.allocated_memory = NULL;
        browse_request.application_mem.allocate_size    = 0;

        user_ctx.api_type      = NAV_API_TYPE_BROWSE;
        user_ctx.ntfy_type     = NAV_BROWSE_NOT_OK;
        user_ctx.browse_handle = browse_handle;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_171_BrowStopBeforeResponse", 
            "NAVIGATOR_API_Browse() Called"));

        /* API to browse and to get the resp handle from Cb func */
        navigator_status = NAVIGATOR_API_Browse(browse_handle, param_bag, 
                                                &browse_request,
                                                (NAV_USER_COOKIE)&user_ctx);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_171_BrowStopBeforeResponse",
                "$$$$$$$ NAVIGATOR_API_Browse(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        /* Function to destroy Browse handle before get browse callback */
        if(OK != Test_NAVMRDVR_BrowDestroyHandles(PARAMBAG_INVALID_HANDLE, 
                                                  browse_handle,
                                                  NAVT_INVALID_NUM))
        {
            break;
        }

        CoreDroidSemPend(TEST_NAVMRDVR_BROWSE_TIMEOUT);
        browse_handle = NAV_INVALID_HANDLE;

        if(NAV_STATUS_OK == f_test_navmrdvr_cb_status)
        {
            ret_status = OK;
        }

    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != browse_request.object_id)
    {
        NAV_PORT_free(browse_request.object_id);
    }

    if(NULL != browse_request.property_filters.filter_type)
    {
        NAV_PORT_free(browse_request.property_filters.filter_type);
    }

    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_172_BrowDestroyInvalidSessionHandle
*
*  Description     : Testcase to destroy browse operation by pass invalid session
*                    handle
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Create Browse session using NAVIGATOR_API_BrowseCreateSession()
*                    4)Destroy Browse session using 
*                       NAVIGATOR_API_BrowseDestroySession()
*                    5)Again try to destroy Browse session using 
*                       NAVIGATOR_API_BrowseDestroySession()
*                    6)Finally destroy parambag handle using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-5 shall return NAV_STATUS_NOT_OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_172_BrowDestroyInvalidSessionHandle(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_172_BrowDestroyInvalidSessionHandle",
        "Entry, testcase_id:%lu", testcase_id));
    
    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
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

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_172_BrowDestroyInvalidSessionHandle",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(&browse_handle,
                                    param_bag, Test_NAVMRDVR_BrowsingCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_172_BrowDestroyInvalidSessionHandle",
                "!!!!!! NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_172_BrowDestroyInvalidSessionHandle",
            "NAVIGATOR_API_BrowseDestroySession() Called"));

        /* Destroy Browse session */
        navigator_status = NAVIGATOR_API_BrowseDestroySession(browse_handle);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_172_BrowDestroyInvalidSessionHandle",
                "!!!!! NAVIGATOR_API_BrowseDestroySession FAILED, navigator_status:[%u]",
                navigator_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_172_BrowDestroyInvalidSessionHandle",
            "NAVIGATOR_API_BrowseDestroySession() Called again"));
            
        /* Again destroy the same Browse session */
        navigator_status = NAVIGATOR_API_BrowseDestroySession(browse_handle);
        if(NAV_STATUS_NOT_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_172_BrowDestroyInvalidSessionHandle",
                "!!!!! NAVIGATOR_API_BrowseDestroySession FAILED, navigator_status:[%u]",
                navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* Function to destroy parambag handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, NAV_INVALID_HANDLE, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_173_BrowDestroyInvalidRespHandle
*
*  Description     : Testcase to destroy browse operation by pass invalid response
*                    handle
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Initiate browse operation & get resp handle using
*                       Test_NAVMRDVR_BrowsPerformBrowseOperation()
*                    4)Destroy response handle using NAVTOOLS_API_DestroyRespHandle()
*                    5)Again try to destroy response handle
*                    6)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : step-5 shall return NAVT_STATUS_NOT_OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_173_BrowDestroyInvalidRespHandle(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAVT_STATUS                 navtool_status   = NAVT_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;
    TEST_NAVMRDVR_BROWSE_DATA   browse_data;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_173_BrowDestroyInvalidRespHandle",
        "Entry, testcase_id:%lu", testcase_id));
    
    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMRDVR_BROWSE_DATA));

        /* Function to Create and set parameters to its default values
         * for catalogue browsing 
         */
        parambag_status = Test_NAVMRDVR_BrowCreateAndSetParambag(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        strcpy((char *)browse_data.browse_req.object_id_str, (char *)NAV_UPNP_ROOT_CONTAINER_ID);
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = TEST_NAVMRDVR_MAX_REQCOUNT;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_DIRETCHILDREN;
        browse_data.browse_req.no_of_values     = 1;
        browse_data.browse_req.filter_type[0]   = NAV_FILTER_OBJECT_ID;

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

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_173_BrowDestroyInvalidRespHandle",
            "NAVTOOLS_API_DestroyRespHandle() Called"));

        /* Destroy response handle */
        navtool_status = NAVTOOLS_API_DestroyRespHandle(f_test_navmrdvr_browse_response.mrdvr_resp_handle);
        if(NAVT_STATUS_OK != navtool_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_173_BrowDestroyInvalidRespHandle",
                "!!!!! NAVTOOLS_API_DestroyRespHandle FAILED, navtool_status:[%u]",
                navtool_status));
            break;
        }

        /* Destroy response handle */
        navtool_status = NAVTOOLS_API_DestroyRespHandle(resp_handle);
        if(NAVT_STATUS_NOT_OK != navtool_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_173_BrowDestroyInvalidRespHandle",
                "!!!!! NAVTOOLS_API_DestroyRespHandle FAILED, navtool_status:[%u]",
                navtool_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_174_BrowWthInvalidParamHandle
*
*  Description     : Testcase to browse for invalid parambag handle
*
*                  [Steps]:
*                    1) Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create browse session for invalid parambag using 
*                       NAVIGATOR_API_BrowseCreateSession()
*                    3)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-2 shall return NAV_STATUS_NOT_OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_174_BrowWthInvalidParamHandle(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_174_BrowWthInvalidParamHandle",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_174_BrowWthInvalidParamHandle",
            "NAVIGATOR_API_BrowseCreateSession() Called for invalid parambag handle"));

        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(&browse_handle,
                                    param_bag, Test_NAVMRDVR_BrowsingCallBack);
        if(NAV_STATUS_NOT_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_174_BrowWthInvalidParamHandle",
                "!!!!! NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);
    
    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_175_BrowForInvalidParams
*
*  Description     : Testcase to start browse for invalid parameters
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Create Browse session using NAVIGATOR_API_BrowseCreateSession()
*                    4)Start browse for invalid parameters using NAVIGATOR_API_Browse()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-4 shall return expected status
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_175_BrowForInvalidParams(NAV_ULONG testcase_id)
{
    STATUS                 ret_status                = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status           = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS         navigator_status          = NAV_STATUS_NOT_OK;
    NAV_API_STATUS         exp_status                = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag                 = PARAMBAG_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG duplicate_parambag_handle = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE   browse_handle             = NAV_INVALID_HANDLE;
    NAV_OPERATION_HANDLE   duplicate_browse_handle   = NAV_INVALID_HANDLE;
    NAV_ULONG              resp_handle               = NAVT_INVALID_NUM;
    NAV_BROWSE_REQUEST     browse_request            = {0};
    TEST_NAVMRDVR_USER_CTX user_ctx                  = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_175_BrowForInvalidParams",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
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

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_175_BrowForInvalidParams",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(&browse_handle,
                                    param_bag, Test_NAVMRDVR_BrowsingCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_175_BrowForInvalidParams",
                "!!!!! NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        browse_request.object_id = (NAV_UBYTE *)NAV_PORT_malloc(NAV_MAX_STR_LEN);
        browse_request.property_filters.filter_type = NAV_PORT_malloc(sizeof(NAV_PARAM_FILTER_TYPE));
        if((NULL == browse_request.object_id) ||
           (NULL == browse_request.property_filters.filter_type))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_175_BrowForInvalidParams", "!!!!!Memory Allocation FAILED"));
            break;
        }

        memset(browse_request.object_id, 0x00, NAV_MAX_STR_LEN);
        memset(browse_request.property_filters.filter_type, 0x00, sizeof(NAV_PARAM_FILTER_TYPE));

        browse_request.object_id                        = (NAV_UBYTE *)NAV_UPNP_ROOT_CONTAINER_ID;
        browse_request.starting_index                   = 0;
        browse_request.requested_count                  = TEST_NAVMRDVR_MAX_REQCOUNT;
        browse_request.browse_flag                      = NAV_BROWSE_DIRETCHILDREN;
        browse_request.property_filters.no_of_values    = 1;
        browse_request.property_filters.filter_type[0]  = NAV_FILTER_OBJECT_ID;
        browse_request.browse_filter.number_of_filters  = 0;
        browse_request.browse_filter.filter             = NULL;
        browse_request.application_mem.allocated_memory = NULL;
        browse_request.application_mem.allocate_size    = 0;

        user_ctx.api_type      = NAV_API_TYPE_BROWSE;
        user_ctx.ntfy_type     = NAV_BROWSE_OK;
        user_ctx.browse_handle = browse_handle;

        switch(testcase_id)
        {
            case NAVMRDVR_TESTCASE_175:
            {
                duplicate_browse_handle   = NAV_INVALID_HANDLE;
                duplicate_parambag_handle = param_bag;
                exp_status                = NAV_STATUS_NOT_OK;
            }
            break;

            case NAVMRDVR_TESTCASE_176:
            {
                duplicate_browse_handle   = TEST_NAVMRDVR_INVLAID_VALUE;
                duplicate_parambag_handle = param_bag;
                exp_status                = NAV_STATUS_NOT_OK;
            }
            break;

            case NAVMRDVR_TESTCASE_177:
            {
                duplicate_browse_handle   = browse_handle;
                duplicate_parambag_handle = PARAMBAG_INVALID_HANDLE;
                exp_status                = NAV_STATUS_ASYNC;
            }
            break;

            case NAVMRDVR_TESTCASE_178:
            {
                duplicate_browse_handle   = browse_handle;
                duplicate_parambag_handle = TEST_NAVMRDVR_INVLAID_VALUE;
                exp_status                = NAV_STATUS_INVALID_PARAMS;
            }
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_175_BrowForInvalidParams", "NAVIGATOR_API_Browse() Called"));
    
        /* API to browse and to get the resp handle from Cb func */
        navigator_status = NAVIGATOR_API_Browse(duplicate_browse_handle, 
                                                duplicate_parambag_handle, 
                                                &browse_request, 
                                                (NAV_USER_COOKIE)&user_ctx);

        if(navigator_status == NAV_STATUS_ASYNC)
        {
            CoreDroidSemPend(TEST_NAVMRDVR_BROWSE_TIMEOUT);
            OSTimeDly(100);

            resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle;

            if(f_test_navmrdvr_cb_status != NAV_STATUS_OK)
            {
                break;
            }
        }
        
        if(exp_status != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_175_BrowForInvalidParams",
                "!!!!!!NAVIGATOR_API_Browse() Failed, navigator_status => Exp:%u, Act:%u",
                exp_status, navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != browse_request.object_id)
    {
        NAV_PORT_free(browse_request.object_id);
    }

    if(NULL != browse_request.property_filters.filter_type)
    {
        NAV_PORT_free(browse_request.property_filters.filter_type);
    }

    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_179_BrowByInvalidParams
*
*  Description     : Testcase to browse by set invalid/incomplete parambag values
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Set parambag values(valid/invalid) by global array indx  
*                       values using Test_NAVMRDVR_BrowSetParambagReqValues()
*                    3)Initiate browse operation & get resp handle using
*                       Test_NAVMRDVR_BrowsPerformBrowseOperation()
*                    4)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-3 shall return expected status
*
*  Parameters      : [IN] NAV_UBYTE array_indx
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_179_BrowByInvalidParambagParams(NAV_UBYTE array_indx)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;
    TEST_NAVMRDVR_BROWSE_DATA   browse_data;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_179_BrowByInvalidParambagParams",
        "Entry, indx=[%u] ==> Lang:%s, device_type:%u, sort_order:%u, sort_type:%u",
        array_indx, f_test_mrdvr_parambag_values[array_indx].language,
        f_test_mrdvr_parambag_values[array_indx].device_type,
        f_test_mrdvr_parambag_values[array_indx].sort_order,
        f_test_mrdvr_parambag_values[array_indx].sort_type));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMRDVR_BROWSE_DATA));

        /* Function to create parambag and to set values by array indx */
        parambag_status = Test_NAVMRDVR_BrowSetParambagReqValues(&param_bag, array_indx);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        strcpy((char *)browse_data.browse_req.object_id_str, (char *)f_test_navmrdvr_pvr_obj_id);
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = TEST_NAVMRDVR_MAX_REQCOUNT;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_DIRETCHILDREN;
        browse_data.browse_req.no_of_values     = 1;
        browse_data.browse_req.filter_type[0]   = NAV_FILTER_OBJECT_ID;

        switch(f_test_mrdvr_parambag_values[array_indx].testcase_id)
        {
            case NAVMRDVR_TESTCASE_185:
            case NAVMRDVR_TESTCASE_186:
            case NAVMRDVR_TESTCASE_187:
            case NAVMRDVR_TESTCASE_191:
            case NAVMRDVR_TESTCASE_192:
            case NAVMRDVR_TESTCASE_196:

			case NAVMRDVR_TESTCASE_193:
			case NAVMRDVR_TESTCASE_194:
			case NAVMRDVR_TESTCASE_195:
            {
                browse_data.user_ctx.api_type  = NAV_API_TYPE_BROWSE;
                browse_data.user_ctx.ntfy_type = NAV_BROWSE_OK;
            }
            break;

            default:
            {
                browse_data.user_ctx.api_type  = NAV_API_TYPE_BROWSE;
                browse_data.user_ctx.ntfy_type = NAV_BROWSE_NOT_OK;
            }
            break;
        }

        /* Function to initiate browse operation & to get resp handle */
        navigator_status = Test_NAVMRDVR_BrowsPerformBrowseOperation(&browse_handle, 
                                                                param_bag,
                                                                &browse_data );
        if(NAV_STATUS_OK == navigator_status)
        {
            resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle;
        }
        
        if(f_test_mrdvr_parambag_values[array_indx].nav_status != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_179_BrowByInvalidParambagParams",
                "!!!!! Test_NAVMRDVR_BrowsPerformBrowseOperation() Failed, navigator_status=> Exp:%u, Act:%u", 
                f_test_mrdvr_parambag_values[array_indx].nav_status, 
                navigator_status));
            break;
        }
        
        ret_status = OK;

    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, f_test_mrdvr_parambag_values[array_indx].testcase_id);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_197_BrowCreatSessWthSessHandAndCallbkAsNull
* 
*  Description     : Testcase to pass NULL param for browse create session 
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Pass null pointers to the API
*                        NAVIGATOR_API_BrowseCreateSession()
*                    4)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-3 should return NAV_STATUS_INVALID_PARAMS
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_197_BrowCreatSessWthSessHandAndCallbkAsNull(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_197_BrowCreatSessWthSessHandAndCallbkAsNull",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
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

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_197_BrowCreatSessWthSessHandAndCallbkAsNull",
            "NAVIGATOR_API_BrowseCreateSession() Called for Null param"));

        if(NAVMRDVR_TESTCASE_197 == testcase_id)
        {
            /* Create Browse session */
            navigator_status = NAVIGATOR_API_BrowseCreateSession(NULL,
                                    param_bag, Test_NAVMRDVR_BrowsingCallBack);
        }

        if(NAVMRDVR_TESTCASE_198 == testcase_id)
        {
            /* Create Browse session */
            navigator_status = NAVIGATOR_API_BrowseCreateSession(&browse_handle,
                                                            param_bag, NULL);
        }

        if(NAV_STATUS_INVALID_PARAMS != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_197_BrowCreatSessWthSessHandAndCallbkAsNull",
                "!!!!!!NAVIGATOR_API_BrowseCreateSession() doesnt return NAV_STATUS_INVALID_PARAMS, navigator_status=[%u]",
                navigator_status));
            break;
        }

        ret_status = OK;
        
    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, NAVT_INVALID_NUM))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_199_BrowByNullParams
*
*  Description     : Testcase to start browse by pass NULL parameters 
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMRDVR_BrowCreateAndSetParambag()
*                    3)Create Browse session using 
*                       NAVIGATOR_API_BrowseCreateSession()
*                    4)Pass NULL pointers to the API NAVIGATOR_API_Browse()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-4 shall return expected status
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_199_BrowByNullParams(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;
    NAV_BROWSE_REQUEST          browse_request   = {0};
    TEST_NAVMRDVR_USER_CTX      user_ctx         = {0};
    NAV_API_STATUS              exp_nav_status   = NAV_STATUS_NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_199_BrowByNullParams",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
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

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_199_BrowByNullParams",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(&browse_handle,
                                    param_bag, Test_NAVMRDVR_BrowsingCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_199_BrowByNullParams",
                "!!!!! NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        if(testcase_id == NAVMRDVR_TESTCASE_199)
        {
            browse_request.object_id = NULL;
            exp_nav_status = NAV_STATUS_NOT_OK;
        }
        else
        {
            browse_request.object_id = (NAV_UBYTE *)NAV_PORT_malloc(NAV_MAX_STR_LEN);
            if((NULL == browse_request.object_id))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_199_BrowByNullParams",
                    "!!!!!Memory Allocation FAILED for object_id"));
                break;
            }

            memset(browse_request.object_id, 0x00, NAV_MAX_STR_LEN);
            browse_request.object_id = (NAV_UBYTE *)NAV_UPNP_ROOT_CONTAINER_ID;
        }

        if(testcase_id == NAVMRDVR_TESTCASE_200)
        {
            browse_request.property_filters.filter_type = NULL;
            exp_nav_status = NAV_STATUS_ASYNC;
        }
        else
        {
            browse_request.property_filters.filter_type = NAV_PORT_malloc(sizeof(NAV_PARAM_FILTER_TYPE));
            if(NULL == browse_request.property_filters.filter_type)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMRDVR_199_BrowByNullParams",
                    "!!!!!Memory Allocation FAILED for filter_type"));
                break;
            }
            
            memset(browse_request.property_filters.filter_type, 0x00, sizeof(NAV_PARAM_FILTER_TYPE));
            browse_request.property_filters.filter_type[0]  = NAV_FILTER_OBJECT_ID;
        }

        if(testcase_id == NAVMRDVR_TESTCASE_201)
        {
            browse_request.browse_filter.number_of_filters = 1;
            exp_nav_status = NAV_STATUS_ASYNC;
        }
        else
        {
            browse_request.browse_filter.number_of_filters = 0;
        }

        browse_request.starting_index                   = 0;
        browse_request.requested_count                  = TEST_NAVMRDVR_MAX_REQCOUNT;
        browse_request.browse_flag                      = NAV_BROWSE_DIRETCHILDREN;
        browse_request.property_filters.no_of_values    = 1;
        browse_request.browse_filter.filter             = NULL;
        browse_request.application_mem.allocated_memory = NULL;
        browse_request.application_mem.allocate_size    = 0;

        user_ctx.api_type      = NAV_API_TYPE_BROWSE;
        user_ctx.ntfy_type     = NAV_BROWSE_OK;
        user_ctx.browse_handle = browse_handle;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMRDVR_199_BrowByNullParams", "NAVIGATOR_API_Browse() Called"));

        if(testcase_id == NAVMRDVR_TESTCASE_202)
        {
            /* API to browse and to get the resp handle from Cb func */
            navigator_status = NAVIGATOR_API_Browse(browse_handle, 
                                                    param_bag, 
                                                    NULL, 
                                                    (NAV_USER_COOKIE)&user_ctx);
            exp_nav_status = NAV_STATUS_INVALID_PARAMS;
        }
        else
        {
            /* API to browse and to get the resp handle from Cb func */
            navigator_status = NAVIGATOR_API_Browse(browse_handle, 
                                                    param_bag, 
                                                    &browse_request, 
                                                    (NAV_USER_COOKIE)&user_ctx);
        }

        if(NAV_STATUS_ASYNC == navigator_status)
        {
            CoreDroidSemPend(TEST_NAVMRDVR_BROWSE_TIMEOUT);
            OSTimeDly(50);

            resp_handle = f_test_navmrdvr_browse_response.mrdvr_resp_handle; 

            if(f_test_navmrdvr_cb_status != NAV_STATUS_OK)
            {
                break;
            }
        }

        if(exp_nav_status != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMRDVR_199_BrowByNullParams",
                "!!!!!!NAVIGATOR_API_Browse() failed, navigator_status=[%u], exp_nav_status=[%u]",
                navigator_status, exp_nav_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != browse_request.object_id)
    {
        NAV_PORT_free(browse_request.object_id);
    }

    if(NULL != browse_request.property_filters.filter_type)
    {
        NAV_PORT_free(browse_request.property_filters.filter_type);
    }

    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_203_NullCheckForParambagParams
*
*  Description     : Testcase to start browse by pass NULL parambag values 
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMRDVR_BrowGetInitialValues()
*                    2)Create a parambag using PARAMBAG_API_Create()
*                    3)Pass NULL pointers to the parambag params using
*                       PARAMBAG_API_SetParameter()
*                    4)Initiate browse operation & get resp handle using
*                       Test_NAVMRDVR_BrowsPerformBrowseOperation()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMRDVR_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-4 shall return expected status
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_203_NullCheckForParambagParams(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_API_STATUS              exp_nav_status   = NAV_STATUS_INVALID_PARAMS;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_ULONG                   resp_handle      = NAVT_INVALID_NUM;
    NAV_UBYTE                   count            = 0;
    TEST_NAVMRDVR_BROWSE_DATA   browse_data;
    PARAMBAG_BAG_PARAMETER      browsing_params[4];
    NAV_PARAM_SORT_CRITERIA     sort_criteria;
    NAV_UBYTE                   device_str[NAV_MAX_STR_LEN] = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_203_NullCheckForParambagParams",
        "Entry, testcase_id:%lu", testcase_id));

    do
    {
        /* Function to get device information and object-id values */
        if(OK != Test_NAVMRDVR_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data,     0x00, sizeof(TEST_NAVMRDVR_BROWSE_DATA));
        memset(browsing_params,  0x00, sizeof(PARAMBAG_BAG_PARAMETER) * 4);
        memset(&sort_criteria,   0x00, sizeof(NAV_PARAM_SORT_CRITERIA));

        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_203_NullCheckForParambagParams",
                "!!!!! PARAMBAG_API_Create FAILED, parambag_status:[%u]",
                parambag_status));
            break;
        }
        
        sort_criteria.sort_order   = NAV_SORT_ASCENDING;
        sort_criteria.type_of_sort = NAV_SORT_NONE;

        if(NAVMRDVR_TESTCASE_203 == testcase_id)
        {
            sprintf((char *)device_str, (char *)"%lu##%s",
                        f_test_navmrdvr_discovery_handle, 
                        f_test_navmrdvr_device_info.udn);
            
            browsing_params[count].type                        = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_DEVICE_ID;
            browsing_params[count].data_type                   = PARAMBAG_PARAM_DATATYPE_STRING;
            browsing_params[count].data.string_data.string_len = sizeof(device_str);
            browsing_params[count].data.string_data.string     = NULL;
            exp_nav_status = NAV_STATUS_INVALID_PARAMS;
        }
        else
        {
            /* Update Accept Language */
            browsing_params[count].type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO;
            browsing_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
            browsing_params[count].data.aggr_data.data_len = sizeof(NAV_PARTIAL_DEVICE_INFO);
            
            if(NAVMRDVR_TESTCASE_204 == testcase_id)
            {
                browsing_params[count].data.aggr_data.data = NULL;
            }
            else
            {
                browsing_params[count].data.aggr_data.data = &f_test_navmrdvr_device_info;;
            }
        }
        count++;

         /* Update Accept Language */
        browsing_params[count].type                        = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        browsing_params[count].data_type                   = PARAMBAG_PARAM_DATATYPE_STRING;
        browsing_params[count].data.string_data.string_len = sizeof(TEST_NAVMRDVR_LANG_ENG);

        if(NAVMRDVR_TESTCASE_205 == testcase_id)
        {
            browsing_params[count].data.string_data.string = NULL;
            exp_nav_status = NAV_STATUS_OK;
        }
        else
        {
            browsing_params[count].data.string_data.string = (PARAMBAG_UBYTE *)TEST_NAVMRDVR_LANG_ENG;
        }
        
        count++;
        
        /* Set sort criteria */
        browsing_params[count].type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        browsing_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        browsing_params[count].data.aggr_data.data_len = sizeof(NAV_PARAM_SORT_CRITERIA);

        if(NAVMRDVR_TESTCASE_206 == testcase_id)
        {
            browsing_params[count].data.aggr_data.data = NULL;
            exp_nav_status = NAV_STATUS_OK;
        }
        else
        {
            browsing_params[count].data.aggr_data.data = (void *) &sort_criteria;
        }
        count++;

        /* Update Device Type */
        browsing_params[count].type           = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        browsing_params[count].data_type      = PARAMBAG_PARAM_DATATYPE_INT;
        browsing_params[count].data.int_value = (PARAMBAG_ULONG)DLNA_DMP;
        count++;

        /* API to set parameters */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, 
                                                    browsing_params, count);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_203_NullCheckForParambagParams",
                "!!!!! PARAMBAG_API_SetParameter - Failed, parambag_status:[%u]",
                parambag_status));
            break;
        }

        strcpy((char *)browse_data.browse_req.object_id_str, (char *)f_test_navmrdvr_item_obj_id);
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = 1;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_METADATA;
        browse_data.browse_req.no_of_values     = 1;
        browse_data.browse_req.filter_type[0]   = NAV_FILTER_ALL;
        browse_data.user_ctx.api_type           = NAV_API_TYPE_BROWSE;
        browse_data.user_ctx.ntfy_type          = NAV_BROWSE_OK;

        /* Function to initiate browse operation & to get resp handle */
        navigator_status = Test_NAVMRDVR_BrowsPerformBrowseOperation(&browse_handle, 
                                                                param_bag,
                                                                &browse_data );
        if(navigator_status != exp_nav_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMRDVR_203_NullCheckForParambagParams",
                "!!!!! Test_NAVMRDVR_BrowsPerformBrowseOperation() - Failed, navigator_status==> Act:[%u], Exp:[%u]",
                navigator_status, exp_nav_status));
            break;
        }
        
        ret_status = OK;

    }while(0);

    /* Function to destroy parambag/Browse/Resp handles */
    if(OK != Test_NAVMRDVR_BrowDestroyHandles(param_bag, browse_handle, resp_handle))
    {
        ret_status = NOT_OK;
    }
    
    Test_NAVMRDR_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

