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
*  Task/Module Name     : Navigator browsing droid testcases
*  File Name            : nav_ms_browsing_testcase.c
*  Author               : Manjunath B
*  Originated           : 11/04/2012
*
*  Description          : Testcases for Mediashare Navigator browsing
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
#define TEST_NAVMS_MAX_REQCOUNT    (5)          /* Maximum requst for results */
#define TEST_NAVMS_STR_LEN         (255)        /* String length */
#define TEST_NAVMS_BROWSE_TIMEOUT  (10*100)     /* Browse timeout */
#define TEST_NAVMS_MAX_FILTER_TYPE (1)          /* Max Filter types */
#define TEST_NAVMS_INVLAID_VALUE   (99)         /* some invalid value */
#define TEST_NAVMS_LANG_ENG        ("eng")      /* browse lang */


/* ENUMS DECLERATIONS */
/* NONE */


/* STRUCTURE & UNION DECLERATIONS */

typedef struct test_navms_browse_req
{
    NAV_UBYTE                   object_id_str[NAV_MAX_STR_LEN];          /* Object-id */
    NAV_USHORT                  starting_index;                          /* start index */
    NAV_USHORT                  requested_count;                         /* noumber if results */
    NAV_BROWSE_REQUEST_TYPE     browse_flag;                             /* Browse flag(DirectChildren / Metadata) */
    NAV_UBYTE                   no_of_values;                            /* Num of filter type */
    NAV_PARAM_FILTER_TYPE       filter_type[TEST_NAVMS_MAX_FILTER_TYPE]; /* Filter type */
    NAV_OBJECT_TYPE             browse_filter;                           /* browse filter */

}TEST_NAVMS_BROWSE_REQ;

typedef struct test_navms_user_ctx
{
    NAV_OPERATION_HANDLE      browse_handle; /* session handle */
    NAV_BROWSE_NOTIFY_TYPE    ntfy_type;     /* notify type */
    NAV_API_TYPE              api_type;      /* API type (Discovery/Browse/Search) */

}TEST_NAVMS_USER_CTX;

typedef struct test_navms_browse_data
{
    TEST_NAVMS_BROWSE_REQ  browse_req;  /* Browse request sructure */
    TEST_NAVMS_USER_CTX    user_ctx;    /* user context */

}TEST_NAVMS_BROWSE_DATA;


typedef struct test_navms_parambag_values
{
    NAV_ULONG                   testcase_id; /* Testcase id */
    NAV_UBYTE                   *language;   /* Search Language */
    NAV_DEVICE_TYPE             device_type; /* type of device */
    NAV_PARAM_SORT_ORDER        sort_order;  /* Results sort order */
    NAV_PARAM_SORT_TYPE         sort_type;   /* Sort type */
    NAV_API_STATUS              nav_status;  /* Expected navigator status */

}TEST_NAVMS_PARAMBAG_VALUES;

/* GLOBAL VARIABLE DECLERATIONS */
/* NONE */

/* STATIC VARIABLE DECLERATIONS */
static NAV_API_STATUS            f_test_navms_cb_status        = NAV_STATUS_NOT_OK;   /* Status of callback results */

static NAV_OPERATION_HANDLE      f_test_navms_discovery_handle = NAV_INVALID_HANDLE;  /* discovery handle */

static NAV_BOOL                  f_test_navms_discovery_flag   = NAV_FALSE;           /* To check device discovery flag is set ot not set */

static NAV_PARTIAL_DEVICE_INFO   f_test_navms_device_info;                            /* Device information */

static NAV_BROWSE_RESPONSE       f_test_navms_browse_response;                        /* Browse response which get from Browse callback func */             

static TEST_NAVMS_PARAMBAG_VALUES g_test_ms_parambag_values[]=
{
    /* 00 */{(NAV_ULONG)NAVMS_TESTCASE_141, (NAV_UBYTE *)TEST_NAVMS_LANG_ENG, DLNA_DMP,                     NAV_SORT_ASCENDING,         NAV_SORT_NONE,              NAV_STATUS_OK},
    /* 01 */{(NAV_ULONG)NAVMS_TESTCASE_142, (NAV_UBYTE *)TEST_NAVMS_LANG_ENG, DLNA_DMP,                     NAV_SORT_ASCENDING,         NAV_SORT_NONE,              NAV_STATUS_OK},
    /* 02 */{(NAV_ULONG)NAVMS_TESTCASE_143, (NAV_UBYTE *)TEST_NAVMS_LANG_ENG, DLNA_DMP,                     NAV_SORT_ASCENDING,         NAV_SORT_NONE,              NAV_STATUS_INVALID_PARAMS},
    /* 03 */{(NAV_ULONG)NAVMS_TESTCASE_144, (NAV_UBYTE *)TEST_NAVMS_LANG_ENG, DLNA_DMP,                     NAV_SORT_ASCENDING,         NAV_SORT_NONE,              NAV_STATUS_OK},
    /* 04 */{(NAV_ULONG)NAVMS_TESTCASE_145, (NAV_UBYTE *)TEST_NAVMS_LANG_ENG, DLNA_DMP,                     NAV_SORT_ASCENDING,         NAV_SORT_NONE,              NAV_STATUS_NOT_OK},
    /* 05 */{(NAV_ULONG)NAVMS_TESTCASE_146, (NAV_UBYTE *)TEST_NAVMS_LANG_ENG, DLNA_DMP,                     NAV_SORT_ASCENDING,         NAV_SORT_NONE,              NAV_STATUS_OK},
    
    /* 06 */{(NAV_ULONG)NAVMS_TESTCASE_147, (NAV_UBYTE *)TEST_NAVMS_LANG_ENG, DLNA_DMC,                     NAV_SORT_ASCENDING,         NAV_SORT_NONE,              NAV_STATUS_OK},
    /* 07 */{(NAV_ULONG)NAVMS_TESTCASE_148, (NAV_UBYTE *)TEST_NAVMS_LANG_ENG, DLNA_DMS,                     NAV_SORT_ASCENDING,         NAV_SORT_NONE,              NAV_STATUS_NOT_OK},
    /* 08 */{(NAV_ULONG)NAVMS_TESTCASE_149, (NAV_UBYTE *)TEST_NAVMS_LANG_ENG, DLNA_DMR,                     NAV_SORT_ASCENDING,         NAV_SORT_NONE,              NAV_STATUS_NOT_OK},
    /* 09 */{(NAV_ULONG)NAVMS_TESTCASE_150, (NAV_UBYTE *)TEST_NAVMS_LANG_ENG, (NAV_DEVICE_TYPE)TEST_NAVMS_INVLAID_VALUE,NAV_SORT_ASCENDING,      NAV_SORT_NONE,     NAV_STATUS_NOT_OK},
    /* 10 */{(NAV_ULONG)NAVMS_TESTCASE_151, (NAV_UBYTE *)TEST_NAVMS_LANG_ENG, DLNA_DMP,                     NAV_SORT_ASCENDING,         NAV_SORT_TITLE,             NAV_STATUS_OK},
    /* 11 */{(NAV_ULONG)NAVMS_TESTCASE_152, (NAV_UBYTE *)TEST_NAVMS_LANG_ENG, DLNA_DMP,                     NAV_SORT_DESCENDING,        NAV_SORT_NONE,              NAV_STATUS_OK},
    /* 12 */{(NAV_ULONG)NAVMS_TESTCASE_153, (NAV_UBYTE *)TEST_NAVMS_LANG_ENG, DLNA_DMP,                     NAV_SORT_DESCENDING,        NAV_SORT_TITLE,             NAV_STATUS_OK},
    /* 13 */{(NAV_ULONG)NAVMS_TESTCASE_154, (NAV_UBYTE *)TEST_NAVMS_LANG_ENG, DLNA_DMP,                     NAV_SORT_ORDER_NONE,        NAV_SORT_TITLE,             NAV_STATUS_OK},
    /* 14 */{(NAV_ULONG)NAVMS_TESTCASE_155, (NAV_UBYTE *)TEST_NAVMS_LANG_ENG, DLNA_DMP, (NAV_PARAM_SORT_ORDER)TEST_NAVMS_INVLAID_VALUE,NAV_SORT_TITLE,              NAV_STATUS_OK},
    /* 15 */{(NAV_ULONG)NAVMS_TESTCASE_156, (NAV_UBYTE *)TEST_NAVMS_LANG_ENG, DLNA_DMP,               NAV_SORT_ASCENDING, (NAV_PARAM_SORT_TYPE)TEST_NAVMS_INVLAID_VALUE, NAV_STATUS_OK},
};


/* STATIC FUNCTION DECLERATIONS */
static NAV_API_STATUS Test_NAVMS_BrowsingCallBack(
                                    NAV_OPERATION_HANDLE   browse_session_handle,
                                    void                   *browse_response,
                                    NAV_BROWSE_NOTIFY_TYPE ntfy_type,
                                    NAV_API_TYPE           api_type,
                                    NAV_INT32              upnp_error_code,
                                    NAV_USER_COOKIE        user_ctx );

static PARAMBAG_API_STATUS Test_NAVMS_BrowCreateAndSetParameters(PARAMBAG_PARAMETER_BAG *param_bag);

static PARAMBAG_API_STATUS Test_NAVMS_BrowSetParambagForDevID(
                                    PARAMBAG_PARAMETER_BAG *param_bag,
                                    NAV_UBYTE *dev_str);

static PARAMBAG_API_STATUS Test_NAVMS_BrowSetParambagReqValues(
                                    PARAMBAG_PARAMETER_BAG *param_bag,
                                    NAV_UBYTE              array_indx);

static STATUS Test_NAVMS_BrowDestroyHandles(
                                    PARAMBAG_PARAMETER_BAG param_bag,
                                    NAV_OPERATION_HANDLE   browse_handle);
                                    
static void Test_NAVMS_BrowToPrintProp(NAV_OBJECT *nav_obj);

static void Test_NAVMS_BrowTestcaseValidation(void);

static NAV_API_STATUS Test_NAVMS_BrowsPerformBrowseOperation(
                                    NAV_OPERATION_HANDLE   *browse_handle,
                                    PARAMBAG_PARAMETER_BAG param_bag,
                                    TEST_NAVMS_BROWSE_DATA *browse_data);

static STATUS Test_NAVMS_BrowGetInitialValues(void);

static STATUS Test_NAVMS_BrowGetInitialValues1(void);

static void Test_NAVMS_BrowTestcaseExitDebug(
                                    NAV_UBYTE  *func_name,
                                    STATUS     ret_status);

/* GLOBAL FUNCTION DECLERATIONS */
/* NONE */


/* STATIC FUNCTION IMPLEMENTATION */
/*lint -e717*/ /* This comment is to eliminate the 'do-while(0)' PCLint warning */
/*******************************************************************************
*
*  Function Name   : Test_NAVMS_BrowsingCallBack
*
*  Description     : Navigator Browse callback function
*
*  Parameters      : [OUT] NAV_OPERATION_HANDLE   browse_session_handle,
*                    [OUT] void                   *browse_response,
*                    [OUT] NAV_BROWSE_NOTIFY_TYPE ntfy_type,
*                    [OUT] NAV_API_TYPE           api_type,
*                    [OUT] NAV_INT32              upnp_error_code,
*                    [OUT] NAV_USER_COOKIE        user_ctx
*
*  Returns         : NAV_STATUS_OK
*
*******************************************************************************/
static NAV_API_STATUS Test_NAVMS_BrowsingCallBack(
                                    NAV_OPERATION_HANDLE   browse_session_handle,
                                    void                   *browse_response,
                                    NAV_BROWSE_NOTIFY_TYPE ntfy_type,
                                    NAV_API_TYPE           api_type,
                                    NAV_INT32              upnp_error_code,
                                    NAV_USER_COOKIE        user_ctx )
{
    TEST_NAVMS_USER_CTX  *tmp_ctx = NULL;

    f_test_navms_cb_status = NAV_STATUS_NOT_OK;

    memcpy(&f_test_navms_browse_response,
           (NAV_BROWSE_RESPONSE *)browse_response, sizeof(NAV_BROWSE_RESPONSE));

    printf("\n<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<< BROWSING CALLBACK >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n");
    printf("browse_session_handle   = [%lu] \n",browse_session_handle);
    printf("ntfy_type               = [%u] \n", ntfy_type);
    printf("api_type                = [%u] \n", api_type);
    printf("upnp_error_code         = [%u] \n", upnp_error_code);
    printf("\n");
    printf("BrowseResponseType      = [%u] \n", f_test_navms_browse_response.type);
    printf("Total_count             = [%lu]\n", f_test_navms_browse_response.total_count);
    printf("Display_count           = [%lu]\n", f_test_navms_browse_response.number_returned);
    printf("containers              = [%u] \n", f_test_navms_browse_response.containers_returned);
    printf("items                   = [%u] \n", f_test_navms_browse_response.items_returned);

    if(0 != user_ctx)
    {
        tmp_ctx = (TEST_NAVMS_USER_CTX  *)user_ctx;

        if((browse_session_handle == tmp_ctx->browse_handle) &&
           (ntfy_type             == tmp_ctx->ntfy_type)     &&
           (api_type              == tmp_ctx->api_type))
        {
            f_test_navms_cb_status = NAV_STATUS_OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_BrowsingCallBack",
                "Actual values ===> api_type=%u, ntfy_type=%u, session_handle=[%u]",
                api_type, ntfy_type, browse_session_handle));

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_BrowsingCallBack",
                "Expted values ===> api_type=%u, ntfy_type=%u, session_handle=[%u]",
                tmp_ctx->api_type, tmp_ctx->ntfy_type, tmp_ctx->browse_handle));
        }

        if(ntfy_type == NAV_BROWSE_OK)
        {
            if(f_test_navms_browse_response.type != NAV_MEDIASHARE_RESPONSE)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMS_BrowsingCallBack",
                    "!!!!! NAV_RESPONSE_TYPE is FAILED from CallBack ,[NAV_MEDIASHARE_RESPONSE != %u]",
                    f_test_navms_browse_response.type));

                f_test_navms_cb_status = NAV_STATUS_NOT_OK;
            }
        }
    }
    printf(">>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n");

    CoreDroidSemPost();
    return(NAV_STATUS_OK);   /* This return status is for eliminate PC Lint 553 */
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_BrowCreateAndSetParameters
*
*  Description     : Function to set parameters to parambag for Navigator browse
*
*  Parameters      : [IN]PARAMBAG_PARAMETER_BAG *param_bag
*
*  Returns         : PARAMBAG_STATUS_OK / PARAMBAG_STATUS_NOT_OK
*
*******************************************************************************/
static PARAMBAG_API_STATUS Test_NAVMS_BrowCreateAndSetParameters(PARAMBAG_PARAMETER_BAG *param_bag)
{
    PARAMBAG_API_STATUS     parambag_status    = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER  browsing_params[4] = {{0}};
    NAV_PARAM_SORT_CRITERIA sort_criteria      = {0};
    NAV_USHORT              indx               = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_BrowCreateAndSetParameters", "ENTRY"));

    do
    {
        if(NULL == param_bag)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_BrowCreateAndSetParameters",
                "!!!!!Recieved Null param_bag"));
            break;
        }

        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_BrowCreateAndSetParameters",
                "!!!!! PARAMBAG_API_Create FAILED, parambag_status:[%u]",
                parambag_status));
            break;
        }

        sort_criteria.sort_order   = NAV_SORT_ASCENDING;
        sort_criteria.type_of_sort = NAV_SORT_NONE;

        /* Update Device Information */
        browsing_params[indx].type                        = NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO;
        browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        browsing_params[indx].data.aggr_data.data         = &f_test_navms_device_info;
        browsing_params[indx].data.aggr_data.data_len     = sizeof(NAV_PARTIAL_DEVICE_INFO);
        indx++;

         /* Update Accept Language */
        browsing_params[indx].type                        = NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_STRING;
        browsing_params[indx].data.string_data.string     = (PARAMBAG_UBYTE *)TEST_NAVMS_LANG_ENG;
        browsing_params[indx].data.string_data.string_len = sizeof(TEST_NAVMS_LANG_ENG);
        indx++;

        /* Update Device Type */
        browsing_params[indx].type                        = NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_INT;
        browsing_params[indx].data.int_value              = (PARAMBAG_ULONG)DLNA_DMP;
        indx++;

        /* Set sort criteria */
        browsing_params[indx].type                        = NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        browsing_params[indx].data.aggr_data.data         = (void *) &sort_criteria;
        browsing_params[indx].data.aggr_data.data_len     = sizeof(NAV_PARAM_SORT_CRITERIA);
        indx++;

        /* API to set parameters to parambag */
        parambag_status = PARAMBAG_API_SetParameter(*param_bag,
                                                    browsing_params, indx);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_BrowCreateAndSetParameters",
                "!!!!! PARAMBAG_API_SetParameter - Failed, parambag_status:[%u]",
                parambag_status));
            break;
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMS_BrowCreateAndSetParameters",
        "EXIT, parambag_status=[%u]", parambag_status));

    return(parambag_status);
}


/*******************************************************************************
*
*  Function Name   : Test_NAVMS_BrowSetParambagForDevID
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
static PARAMBAG_API_STATUS Test_NAVMS_BrowSetParambagForDevID(PARAMBAG_PARAMETER_BAG *param_bag,
                                                              NAV_UBYTE *dev_str)
{
    PARAMBAG_API_STATUS     parambag_status    = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER  browsing_params[4] = {{0}};
    NAV_PARAM_SORT_CRITERIA sort_criteria      = {0};
    NAV_USHORT              indx               = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_BrowSetParambagForDevID", "ENTRY"));

    do
    {
        if(NULL == param_bag)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_BrowSetParambagForDevID",
                "!!!!!Recieved Null param_bag"));
            break;
        }

        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_BrowSetParambagForDevID",
                "!!!!! PARAMBAG_API_Create FAILED, parambag_status:[%u]",
                parambag_status));
            break;
        }

        sort_criteria.sort_order   = NAV_SORT_ASCENDING;
        sort_criteria.type_of_sort = NAV_SORT_NONE;

        /* Update Device Information */
        browsing_params[indx].type                        = NAV_PARAM_TYPE_DEVICE_ID;
        browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_STRING;
        browsing_params[indx].data.string_data.string     = (PARAMBAG_UBYTE *)dev_str;
        browsing_params[indx].data.string_data.string_len = NAV_MAX_STR_LEN;
        indx++;

         /* Update Accept Language */
        browsing_params[indx].type                        = NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_STRING;
        browsing_params[indx].data.string_data.string     = (PARAMBAG_UBYTE *)TEST_NAVMS_LANG_ENG;
        browsing_params[indx].data.string_data.string_len = sizeof(TEST_NAVMS_LANG_ENG);
        indx++;

        /* Update Device Type */
        browsing_params[indx].type                        = NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_INT;
        browsing_params[indx].data.int_value              = (PARAMBAG_ULONG)DLNA_DMP;
        indx++;

        /* Set sort criteria */
        browsing_params[indx].type                        = NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        browsing_params[indx].data.aggr_data.data         = (void *) &sort_criteria;
        browsing_params[indx].data.aggr_data.data_len     = sizeof(NAV_PARAM_SORT_CRITERIA);
        indx++;

        /* API to set parameters to parambag */
        parambag_status = PARAMBAG_API_SetParameter(*param_bag,
                                                    browsing_params, indx);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_BrowSetParambagForDevID",
                "!!!!! PARAMBAG_API_SetParameter - Failed, parambag_status:[%u]",
                parambag_status));
            break;
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMS_BrowSetParambagForDevID",
        "EXIT, parambag_status=[%u]", parambag_status));

    return(parambag_status);
}


/*******************************************************************************
*
*  Function Name   : Test_NAVMS_BrowSetParambagReqValues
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
static PARAMBAG_API_STATUS Test_NAVMS_BrowSetParambagReqValues(
                                            PARAMBAG_PARAMETER_BAG *param_bag,
                                            NAV_UBYTE              array_indx)
{
    PARAMBAG_API_STATUS     parambag_status    = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER  browsing_params[4] = {{0}};
    NAV_PARAM_SORT_CRITERIA sort_criteria      = {0};
    NAV_USHORT              indx               = 0;
    NAV_PARTIAL_DEVICE_INFO *device_info       = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_BrowSetParambagReqValues", "ENTRY"));

    do
    {
        if(NULL == param_bag)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_BrowSetParambagReqValues",
                "!!!!!Recieved Null param_bag"));
            break;
        }

        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_BrowSetParambagReqValues",
                "!!!!! PARAMBAG_API_Create FAILED, parambag_status:[%u]",
                parambag_status));
            break;
        }

        device_info = NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        if(NULL == device_info)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_BrowSetParambagReqValues",
                "!!!!!NAV_PORT_malloc() - 'device_info' FAILED"));
            break;
        }

        memset(device_info, 0x00, (sizeof(NAV_PARTIAL_DEVICE_INFO)));

        sort_criteria.sort_order   = g_test_ms_parambag_values[array_indx].sort_order;
        sort_criteria.type_of_sort = g_test_ms_parambag_values[array_indx].sort_type;
        memcpy(device_info, &f_test_navms_device_info, sizeof(NAV_PARTIAL_DEVICE_INFO));

        if(g_test_ms_parambag_values[array_indx].testcase_id == NAVMS_TESTCASE_141)
        {
            device_info->upnp_wrap_client_handle = 0;
        }

        if(g_test_ms_parambag_values[array_indx].testcase_id == NAVMS_TESTCASE_142)
        {
            device_info->cds_service_handle = 0;
        }

        if(g_test_ms_parambag_values[array_indx].testcase_id != NAVMS_TESTCASE_143)
        {
            /* Update Device Information */
            browsing_params[indx].type                        = NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO;
            browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
            browsing_params[indx].data.aggr_data.data         = device_info;
            browsing_params[indx].data.aggr_data.data_len     = sizeof(NAV_PARTIAL_DEVICE_INFO);
            indx++;
        }

        if(g_test_ms_parambag_values[array_indx].testcase_id != NAVMS_TESTCASE_144)
        {
            /* Update Accept Language */
            browsing_params[indx].type                        = NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
            browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_STRING;
            browsing_params[indx].data.string_data.string     = (PARAMBAG_UBYTE *)g_test_ms_parambag_values[array_indx].language;
            browsing_params[indx].data.string_data.string_len = sizeof(TEST_NAVMS_LANG_ENG);
            indx++;
        }

        if(g_test_ms_parambag_values[array_indx].testcase_id != NAVMS_TESTCASE_145)
        {
            /* Update Device Type */
            browsing_params[indx].type                        = NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
            browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_INT;
            browsing_params[indx].data.int_value              = (PARAMBAG_ULONG)g_test_ms_parambag_values[array_indx].device_type;
            indx++;
        }

        if(g_test_ms_parambag_values[array_indx].testcase_id != NAVMS_TESTCASE_146)
        {
            /* Set sort criteria */
            browsing_params[indx].type                        = NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
            browsing_params[indx].data_type                   = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
            browsing_params[indx].data.aggr_data.data         = (void *) &sort_criteria;
            browsing_params[indx].data.aggr_data.data_len     = sizeof(NAV_PARAM_SORT_CRITERIA);
            indx++;
        }

        /* API to set parameters to parambag */
        parambag_status = PARAMBAG_API_SetParameter(*param_bag,
                                                    browsing_params, indx);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_BrowSetParambagReqValues",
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
        "Test_NAVMS_BrowSetParambagReqValues",
        "EXIT, parambag_status=[%u]", parambag_status));

    return(parambag_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_BrowDestroyHandles
*
*  Description     : Function to destroy parambag and Browse handles
*
*  Parameters      : [IN] PARAMBAG_PARAMETER_BAG param_bag,
*                    [IN] NAV_OPERATION_HANDLE   browse_handle,
*
*  Returns         : STATUS - OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMS_BrowDestroyHandles(
                                            PARAMBAG_PARAMETER_BAG param_bag,
                                            NAV_OPERATION_HANDLE   browse_handle)
{
    STATUS              status           = OK;
    PARAMBAG_API_STATUS parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS      navigator_status = NAV_STATUS_NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_BrowDestroyHandles", "Entry"));


    if(PARAMBAG_INVALID_HANDLE != param_bag)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_NAVMS_BrowDestroyHandles", "Destroying parambag handle"));

        /* API to destroy the created parambag */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_BrowDestroyHandles",
                "!!!!! PARAMBAG_API_ParameterBagDestroy FAILED, parambag_status:[%u]",
                parambag_status));
            status = NOT_OK;
        }
    }

    if(NAV_INVALID_HANDLE != browse_handle)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_NAVMS_BrowDestroyHandles", "Destroying Browse Session"));

        /* Destroy Browse session */
        navigator_status = NAVIGATOR_API_BrowseDestroySession(browse_handle);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_BrowDestroyHandles",
                "!!!!! NAVIGATOR_API_BrowseDestroySession FAILED, navigator_status:[%u]",
                navigator_status));
            status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMS_BrowDestroyHandles", "Exit, status=[%u]", status));

    return(status);
}


/*******************************************************************************
*
*  Function Name   : Test_NAVMS_BrowToPrintProp
*
*  Description     : Function to print properties
*
*  Parameters      : [IN] NAV_OBJECT *nav_obj
*
*  Returns         : None
*
*******************************************************************************/
static void Test_NAVMS_BrowToPrintProp(NAV_OBJECT *nav_obj)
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
*  Function Name   : Test_NAVMS_BrowTestcaseValidation
*
*  Description     : Function to validate results
*
*  Parameters      : None
*
*  Returns         : None
*
*******************************************************************************/
static void Test_NAVMS_BrowTestcaseValidation()
{
    NAV_USHORT lp_cnt = 0;

    if(NULL != f_test_navms_browse_response.p_dlna_object)
    {
        for(lp_cnt = 0; lp_cnt < f_test_navms_browse_response.number_returned; lp_cnt++)
        {
            printf("<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<\n");
            Test_NAVMS_BrowToPrintProp(&f_test_navms_browse_response.p_dlna_object[lp_cnt]);
            printf(">>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n");
        }
    }
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_BrowsPerformBrowseOperation
*
*  Description     : Function to create browse session and to start browse
*
*  Parameters      : [OUT]  NAV_OPERATION_HANDLE      *browse_handle,
*                    [IN]   PARAMBAG_PARAMETER_BAG    param_bag,
*                    [IN]   TEST_NAVMS_BROWSE_DATA    *browse_data
*
*  Returns         : NAV_API_STATUS -> NAV_STATUS_OK / NAV_STATUS_NOT_OK
*
*******************************************************************************/
static NAV_API_STATUS Test_NAVMS_BrowsPerformBrowseOperation(
                                        NAV_OPERATION_HANDLE     *browse_handle,
                                        PARAMBAG_PARAMETER_BAG   param_bag,
                                        TEST_NAVMS_BROWSE_DATA   *browse_data)
{
    NAV_API_STATUS       navigator_status    =   NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST   browse_request      =   {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_BrowsPerformBrowseOperation", "Entry"));
    do
    {
        if((NULL == browse_handle) ||
           (NULL == browse_data))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_BrowsPerformBrowseOperation", "!!!!!NULL params"));
            navigator_status = NAV_STATUS_INVALID_PARAMS;
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMS_BrowsPerformBrowseOperation",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(browse_handle,
                                    param_bag, Test_NAVMS_BrowsingCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_BrowsPerformBrowseOperation",
                "$$$$$$$ NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        browse_request.object_id                        = browse_data->browse_req.object_id_str;
        browse_request.starting_index                   = browse_data->browse_req.starting_index;
        browse_request.requested_count                  = browse_data->browse_req.requested_count;
        browse_request.browse_flag                      = browse_data->browse_req.browse_flag;
        browse_request.property_filters.no_of_values    = 0;
        browse_request.property_filters.filter_type     = NULL;
        browse_request.browse_filter.number_of_filters  = 0;
        browse_request.browse_filter.filter             = NULL;
        browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * browse_request.requested_count);
        browse_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * browse_request.requested_count);

        browse_data->user_ctx.browse_handle = *browse_handle;

        if(NULL == browse_request.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_BrowsPerformBrowseOperation",
                "!!!!!NULL browse_request.application_mem.allocated_memory"));
            navigator_status = NAV_STATUS_INVALID_PARAMS;
            break;
        }

        memset(browse_request.application_mem.allocated_memory, 0x00, (sizeof(NAV_OBJECT) * browse_request.requested_count));

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMS_BrowsPerformBrowseOperation",
            "NAVIGATOR_API_Browse() Called"));

        /* API to start Mediashare browse */
        navigator_status = NAVIGATOR_API_Browse(
                                    *browse_handle,
                                    param_bag,
                                    &browse_request,
                                    (NAV_USER_COOKIE)&(browse_data->user_ctx));
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_BrowsPerformBrowseOperation",
                "$$$$$$$ NAVIGATOR_API_Browse(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        CoreDroidSemPend(TEST_NAVMS_BROWSE_TIMEOUT);
        OSTimeDly(50);

        if(NAV_STATUS_OK != f_test_navms_cb_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_BrowsPerformBrowseOperation",
                "!!!!! Callback status is failed, cb_status=[%u]",
                f_test_navms_cb_status));

            navigator_status = NAV_STATUS_INVALID_PARAMS;
            break;
        }

        /* Function to print results */
        Test_NAVMS_BrowTestcaseValidation();

        navigator_status = NAV_STATUS_OK;

    }while(0);

    if(NULL != browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(browse_request.application_mem.allocated_memory);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMS_BrowsPerformBrowseOperation",
        "Exit, navigator_status=[%u]", navigator_status));

    return(navigator_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_BrowGetInitialValues
*
*  Description     : Function to get device information
*
*  Parameters      : NONE
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMS_BrowGetInitialValues()
{
    STATUS                      status                  =   NOT_OK;
    NAV_USHORT  lp_cnt = 0;

    for(lp_cnt = 0; lp_cnt < 3; lp_cnt++)
    {
        status = Test_NAVMS_BrowGetInitialValues1();
        if(OK == status)
        {
            break;
        }
    }

    if(OK != status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_NAVMS_BrowGetInitialValues", "!!!!! Device discovery is failed"));
    }

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_BrowGetInitialValues1
*
*  Description     : Function to get device information
*
*  Parameters      : NONE
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMS_BrowGetInitialValues1()
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_BrowGetInitialValues", "ENTRY"));

    do
    {
        if(f_test_navms_discovery_flag == NAV_TRUE)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_BrowGetInitialValues",
                "<<< Initial Values are already set >>>"));

            status = OK;
            break;
        }

        /*  Function to discover Mediashare devices & 
         *  to get partial device information
         */
        status = Test_NAVMS_DiscoveryGetPartialDeviceInfo(
                                            &f_test_navms_discovery_handle,
                                            (char *)TEST_NAVMS_SRCH_SERVER,
                                            &f_test_navms_device_info);

        if(OK != status)
        {
            break;
        }
        
        status = OK;
        
        f_test_navms_discovery_flag = NAV_TRUE;

    }while(0);

    if(f_test_navms_discovery_flag != NAV_TRUE)
    {
        NAVIGATOR_API_DeviceDiscoveryStop(f_test_navms_discovery_handle);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMS_BrowGetInitialValues", "EXIT, status=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_BrowTestcaseExitDebug
*
*  Description     : Function to print testcase status
*
*  Parameters      :  [IN] NAV_UBYTE *func_name, 
*                     [IN] STATUS    ret_status
*
*  Returns         : NONE
*
*******************************************************************************/
static void Test_NAVMS_BrowTestcaseExitDebug(NAV_UBYTE  *func_name,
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

/* GLOBAL FUNCTION IMPLEMENTATIONS */

            /*******************************************************************
            *               Mediashare - CATALOGUE BROWSING Testcases
            *******************************************************************/

/*******************************************************************************
*
*  Function Name   : NAVMS_101_BrowForMetadataProperties
*
*  Description     : Testcase to browse metadata properties
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMS_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMS_BrowCreateAndSetParameters()
*                    3)Initiate browse operation for NAV_BROWSE_METADATA using
*                       Test_NAVMS_BrowsPerformBrowseOperation()
*                    4)Finally destroy all created handles using 
*                       Test_NAVMS_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-3 shall return status NAV_STATUS_OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_101_BrowForMetadataProperties(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    TEST_NAVMS_BROWSE_DATA      browse_data;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_101_BrowForMetadataProperties", "Entry"));

    do
    {
        /* Function to get device information */
        if(OK != Test_NAVMS_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMS_BROWSE_DATA));

        /* set parameters to parambag for Navigator browse */
        parambag_status = Test_NAVMS_BrowCreateAndSetParameters(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        if(testcase_id == NAVMS_TESTCASE_101)
        {
            strcpy((char *)browse_data.browse_req.object_id_str,
                   (char *)NAV_UPNP_ROOT_CONTAINER_ID);
        }

        if(testcase_id == NAVMS_TESTCASE_102)
        {
            strcpy((char *)browse_data.browse_req.object_id_str,
                   (char *)TEST_NAVMS_CONT_ID);
        }

        if(testcase_id == NAVMS_TESTCASE_103)
        {
            strcpy((char *)browse_data.browse_req.object_id_str,
                   (char *)TEST_NAVMS_AUDIO_ID);
        }

        if(testcase_id == NAVMS_TESTCASE_104)
        {
            strcpy((char *)browse_data.browse_req.object_id_str,
                   (char *)TEST_NAVMS_VIDEO_ID);
        }

        if(testcase_id == NAVMS_TESTCASE_105)
        {
            strcpy((char *)browse_data.browse_req.object_id_str,
                   (char *)TEST_NAVMS_IMAGE_ID);
        }

        if(testcase_id == NAVMS_TESTCASE_106)
        {
            strcpy((char *)browse_data.browse_req.object_id_str,
                   (char *)TEST_NAVMS_EMPTY_ID);
        }

        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = 1;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_METADATA;

        browse_data.user_ctx.api_type  = NAV_API_TYPE_BROWSE;
        browse_data.user_ctx.ntfy_type = NAV_BROWSE_OK;

        /* Function to create browse session and to start browse */
        navigator_status = Test_NAVMS_BrowsPerformBrowseOperation(&browse_handle,
                                                             param_bag,
                                                             &browse_data );
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }
        ret_status = OK;
    }while(0);

    /* Destroy parambag and Browse handles */
    if(OK != Test_NAVMS_BrowDestroyHandles(param_bag, browse_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_107_BrowContForDirectChild
*
*  Description     : Testcase to browse container for DirectChild properties
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMS_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMS_BrowCreateAndSetParameters()
*                    3)Initiate browse operation for NAV_BROWSE_DIRETCHILDREN using
*                       Test_NAVMS_BrowsPerformBrowseOperation()
*                    4)Finally destroy all created handles using 
*                       Test_NAVMS_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-3 shall return status NAV_STATUS_OK
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_107_BrowContForDirectChild(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    TEST_NAVMS_BROWSE_DATA      browse_data;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_107_BrowContForDirectChild", "Entry"));

    do
    {
        /* Function to get device information */
        if(OK != Test_NAVMS_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMS_BROWSE_DATA));

        /* set parameters to parambag for Navigator browse */
        parambag_status = Test_NAVMS_BrowCreateAndSetParameters(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        if(testcase_id == NAVMS_TESTCASE_107)
        {
            strcpy((char *)browse_data.browse_req.object_id_str,
                   (char *)NAV_UPNP_ROOT_CONTAINER_ID);
            browse_data.user_ctx.ntfy_type = NAV_BROWSE_OK;
        }

        if(testcase_id == NAVMS_TESTCASE_108)
        {
            strcpy((char *)browse_data.browse_req.object_id_str,
                   (char *)TEST_NAVMS_CONT_ID);
            browse_data.user_ctx.ntfy_type = NAV_BROWSE_OK;
        }

        if(testcase_id == NAVMS_TESTCASE_109)
        {
            strcpy((char *)browse_data.browse_req.object_id_str,
                   (char *)TEST_NAVMS_EMPTY_ID);
            browse_data.user_ctx.ntfy_type = NAV_BROWSE_EMPTY;
        }

        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = TEST_NAVMS_MAX_REQCOUNT;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_DIRETCHILDREN;
        browse_data.browse_req.no_of_values     = 1;
        browse_data.browse_req.filter_type[0]   = NAV_FILTER_ALL;

        browse_data.user_ctx.api_type  = NAV_API_TYPE_BROWSE;

        /* Function to create browse session and to start browse */
        navigator_status = Test_NAVMS_BrowsPerformBrowseOperation(&browse_handle,
                                                                param_bag,
                                                                &browse_data );
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }
        
        ret_status = OK;
        
    }while(0);

    /* Destroy parambag and Browse handles */
    if(OK != Test_NAVMS_BrowDestroyHandles(param_bag, browse_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_110_BrowVariousBrowseReqs
*
*  Description     : Testcase to start browse by passing various browse request
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMS_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMS_BrowCreateAndSetParameters()
*                    3)Create Browse session using NAVIGATOR_API_BrowseCreateSession() 
*                    4)Pass various(Valid/Invalid) BrowseReq params
*                    5)Start browse operation using NAVIGATOR_API_Browse() 
*                    6)Finally destroy all created handles using 
*                       Test_NAVMS_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-5 shall return expected status
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_110_BrowVariousBrowseReqs(NAV_ULONG testcase_id)
{
    STATUS                 ret_status       = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS         navigator_status = NAV_STATUS_NOT_OK;
    NAV_API_STATUS         exp_nav_status   = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE   browse_handle    = NAV_INVALID_HANDLE;
    NAV_BROWSE_REQUEST     *browse_request  = NULL;
    TEST_NAVMS_USER_CTX    user_ctx        = {0};
    NAV_UBYTE              indx             = testcase_id % NAVMS_TESTCASE_110;

    TEST_NAVMS_BROWSE_REQ browse_req[] =
    {
        /* 00 */ {"*****",                      0,  1,  NAV_BROWSE_DIRETCHILDREN,                   1, {NAV_FILTER_OBJECT_ID},      CDS_IMAGE_ITEM},
        /* 01 */ {"",                           0,  1,  NAV_BROWSE_DIRETCHILDREN,                   1, {NAV_FILTER_OBJECT_ID},      CDS_IMAGE_ITEM},
        /* 02 */ {NAV_UPNP_ROOT_CONTAINER_ID,   3,  2,  NAV_BROWSE_DIRETCHILDREN,                   1, {NAV_FILTER_OBJECT_ID},      CDS_IMAGE_ITEM},
        /* 03 */ {NAV_UPNP_ROOT_CONTAINER_ID,   1,  2,  NAV_BROWSE_DIRETCHILDREN,                   1, {NAV_FILTER_OBJECT_ID},      CDS_IMAGE_ITEM},
        /* 04 */ {NAV_UPNP_ROOT_CONTAINER_ID,   0,  0,  NAV_BROWSE_DIRETCHILDREN,                   1, {NAV_FILTER_OBJECT_ID},      CDS_IMAGE_ITEM},
        /* 05 */ {NAV_UPNP_ROOT_CONTAINER_ID,   0,  1, (NAV_BROWSE_REQUEST_TYPE)TEST_NAVMS_INVLAID_VALUE, 1, {NAV_FILTER_OBJECT_ID},CDS_IMAGE_ITEM},
        /* 06 */ {{0},                          0,  1,  NAV_BROWSE_DIRETCHILDREN,                   1, {NAV_FILTER_OBJECT_ID},      CDS_IMAGE_ITEM},
        /* 07 */ {NAV_UPNP_ROOT_CONTAINER_ID,   0,  1,  NAV_BROWSE_METADATA,                        1, {NAV_FILTER_OBJECT_ID},  CDS_IMAGE_ITEM},
        /* 08 */ {{0},                          0,  1,  NAV_BROWSE_METADATA,                        1, {NAV_FILTER_OBJECT_ID},  CDS_IMAGE_ITEM},
        /* 09 */ {NAV_UPNP_ROOT_CONTAINER_ID,   0,  2,  NAV_BROWSE_DIRETCHILDREN,                   1, {NAV_FILTER_OBJECT_ID},      CDS_IMAGE_ITEM},
        /* 10 */ {NAV_UPNP_ROOT_CONTAINER_ID,   0,  2,  NAV_BROWSE_DIRETCHILDREN,                   1, {NAV_FILTER_OBJECT_ID},      CDS_IMAGE_ITEM},
        /* 11 */ {NAV_UPNP_ROOT_CONTAINER_ID,   0,  2,  NAV_BROWSE_DIRETCHILDREN,                   1, {NAV_FILTER_OBJECT_ID}, (NAV_OBJECT_TYPE)TEST_NAVMS_INVLAID_VALUE}
    };

    f_test_navms_cb_status = NAV_STATUS_NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_110_BrowVariousBrowseReqs",
        "Entry, indx=[%u], TcId=[%u]", indx, testcase_id));

    do
    {
        /* Function to get device information */
        if(OK != Test_NAVMS_BrowGetInitialValues())
        {
            break;
        }

        /* set parameters to parambag for Navigator browse */
        parambag_status = Test_NAVMS_BrowCreateAndSetParameters(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_110_BrowVariousBrowseReqs",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(&browse_handle,
                                    param_bag, Test_NAVMS_BrowsingCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_110_BrowVariousBrowseReqs",
                "!!!!! NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        browse_request = (NAV_BROWSE_REQUEST *)NAV_PORT_malloc(sizeof(NAV_BROWSE_REQUEST));
        if((NULL == browse_request))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_110_BrowVariousBrowseReqs",
                "!!!!!Memory Allocation FAILED for browse_request"));
            break;
        }

        memset(browse_request, 0x00, (sizeof(NAV_BROWSE_REQUEST)));

        browse_request->object_id = (NAV_UBYTE *)NAV_PORT_malloc(TEST_NAVMS_STR_LEN);
        browse_request->property_filters.filter_type = NAV_PORT_malloc(sizeof(NAV_PARAM_FILTER_TYPE));
        if((NULL == browse_request->object_id) || (NULL == browse_request->property_filters.filter_type))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_110_BrowVariousBrowseReqs",
                "!!!!!Memory Allocation FAILED for object_id (or) filter_type"));
            break;
        }

        memset(browse_request->object_id, 0x00, TEST_NAVMS_STR_LEN);
        memset(browse_request->property_filters.filter_type, 0x00, (sizeof(NAV_PARAM_FILTER_TYPE)));

        if((testcase_id == NAVMS_TESTCASE_116) ||
           (testcase_id == NAVMS_TESTCASE_118))
        {
            strcpy((char *)browse_request->object_id, (char *)TEST_NAVMS_AUDIO_ID);
        }
        else
        {
            strcpy((char *)browse_request->object_id, (char *)browse_req[indx].object_id_str);
        }

        if((testcase_id == NAVMS_TESTCASE_120) ||
           (testcase_id == NAVMS_TESTCASE_121))
        {
            browse_request->browse_filter.number_of_filters = 1;
            browse_request->browse_filter.filter            = &browse_req[indx].browse_filter;
        }
        else
        {
            browse_request->browse_filter.number_of_filters = 0;
            browse_request->browse_filter.filter            = NULL;
        }

        browse_request->starting_index                = browse_req[indx].starting_index;
        browse_request->requested_count               = browse_req[indx].requested_count;
        browse_request->browse_flag                   = browse_req[indx].browse_flag;
        browse_request->property_filters.no_of_values = 0;
        browse_request->property_filters.filter_type  = NULL;
        

        browse_request->application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * browse_request->requested_count);
        browse_request->application_mem.allocate_size    = (sizeof(NAV_OBJECT) * browse_request->requested_count);

        if(NULL == browse_request->application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_110_BrowVariousBrowseReqs",
                "!!!!!Memory Allocation FAILED for allocated_memory"));
            break;
        }

        memset(browse_request->application_mem.allocated_memory, 0x00,
                (sizeof(NAV_OBJECT) * browse_request->requested_count));

        user_ctx.browse_handle = browse_handle;
        user_ctx.api_type      = NAV_API_TYPE_BROWSE;

        switch(testcase_id)
        {
            case NAVMS_TESTCASE_110:
            case NAVMS_TESTCASE_111:
            case NAVMS_TESTCASE_115:
            case NAVMS_TESTCASE_121:
            {
                exp_nav_status     = NAV_STATUS_ASYNC;
                user_ctx.ntfy_type = NAV_BROWSE_NOT_OK;
            }
            break;

            case NAVMS_TESTCASE_114:
            case NAVMS_TESTCASE_116:
            case NAVMS_TESTCASE_120:
            {
                exp_nav_status     = NAV_STATUS_ASYNC;
                user_ctx.ntfy_type = NAV_BROWSE_EMPTY;
            }break;

            case NAVMS_TESTCASE_112:
            {
                exp_nav_status     = NAV_STATUS_ASYNC;
                user_ctx.ntfy_type = NAV_BROWSE_OK;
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
            "NAVMS_110_BrowVariousBrowseReqs", "NAVIGATOR_API_Browse() Called"));

        /* API to start Mediashare browse */
        navigator_status = NAVIGATOR_API_Browse(browse_handle, param_bag, browse_request,
                                                 (NAV_USER_COOKIE)&user_ctx);

        if(NAV_STATUS_ASYNC == navigator_status)
        {
            CoreDroidSemPend(TEST_NAVMS_BROWSE_TIMEOUT);
            OSTimeDly(50);

            if(f_test_navms_cb_status != NAV_STATUS_OK)
            {
                break;
            }
        }

        if(exp_nav_status != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_110_BrowVariousBrowseReqs",
                "!!!!!!NAVIGATOR_API_Browse() failed, navigator_status -> Exp:%u, Act:%u",
                navigator_status, exp_nav_status));
            break;
        }

        /* This switch case is to validate the testcase */
        switch(testcase_id)
        {
            case NAVMS_TESTCASE_138:
            {
                if(f_test_navms_browse_response.number_returned == browse_request->requested_count)
                {
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "NAVMS_110_BrowVariousBrowseReqs:38",
                        "!!!!!!number_returned in Callback is failed, Exp:%u, Act:%u",
                        (NAV_USHORT)browse_request->requested_count,
                        f_test_navms_browse_response.number_returned));
                }
            }
            break;

            case NAVMS_TESTCASE_139:
            {
                if(f_test_navms_browse_response.number_returned != 0)
                {
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "NAVMS_110_BrowVariousBrowseReqs:39",
                        "!!!!!!number_returned in Callback is failed, Exp:%u, Act:%u",
                        (NAV_USHORT)TEST_NAVMS_MAX_REQCOUNT,
                        f_test_navms_browse_response.number_returned));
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

    /* Destroy parambag and Browse handles */
    if(OK != Test_NAVMS_BrowDestroyHandles(param_bag, browse_handle))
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

        if(NULL != browse_request->application_mem.allocated_memory)
        {
            NAV_PORT_free(browse_request->application_mem.allocated_memory);
        }

        NAV_PORT_free(browse_request);
    }

    Test_NAVMS_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_122_BrowByPassingDeviceId
*
*  Description     : Testcase to perform browse by pass system UDN string
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMS_BrowGetInitialValues()
*                    2)Create parambag and set Device-id parameters
*                       using Test_NAVMS_BrowSetParambagForDevID()
*                    3)Initiate browse operation & get resp handle using
*                       Test_NAVMS_BrowsPerformBrowseOperation()
*                    4)Finally destroy all created handles using 
*                       Test_NAVMS_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-3 shall return expected status
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_122_BrowByPassingDeviceId(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    NAV_API_STATUS              exp_nav_status   = NAV_STATUS_INVALID_PARAMS;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_UBYTE                   device_str[NAV_MAX_STR_LEN] = {0};
    TEST_NAVMS_BROWSE_DATA      browse_data;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_122_BrowByPassingDeviceId", "Entry"));

    do
    {
        /* Function to get device information */
        if(OK != Test_NAVMS_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMS_BROWSE_DATA));

        switch(testcase_id)
        {
            case NAVMS_TESTCASE_124:
            {
                sprintf((char *)&device_str, (char *)"%lu##%s",
                        (NAV_ULONG)NAV_INVALID_HANDLE,
                        f_test_navms_device_info.udn);
            }
            break;

            case NAVMS_TESTCASE_125:
            {
                sprintf((char *)&device_str, (char *)"%lu##%s",
                        f_test_navms_discovery_handle,
                        "**************");
            }
            break;

            case NAVMS_TESTCASE_126:
            {
                sprintf((char *)&device_str, (char *)"%lu#%s",
                        f_test_navms_discovery_handle,
                        f_test_navms_device_info.udn);
            }
            break;

            case NAVMS_TESTCASE_127:
            {
                sprintf((char *)&device_str, (char *)"##%s",
                        f_test_navms_device_info.udn);
            }
            break;

            case NAVMS_TESTCASE_128:
            {
                sprintf((char *)&device_str, (char *)"%lu##",
                        f_test_navms_discovery_handle);
            }
            break;

            case NAVMS_TESTCASE_129:
            {
                sprintf((char *)&device_str, (char *)"%s##%lu",
                        f_test_navms_device_info.udn,
                        f_test_navms_discovery_handle);
            }
            break;

            default:
            {
                sprintf((char *)&device_str, (char *)"%lu##%s",
                        f_test_navms_discovery_handle,
                        f_test_navms_device_info.udn);
                exp_nav_status = NAV_STATUS_OK;
            }
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "NAVMS_122_BrowByPassingDeviceId",
            "<<<Device string formed = [%s]>>>", device_str));

        /*  create parambag and set Device-id parameters */
        parambag_status = Test_NAVMS_BrowSetParambagForDevID(&param_bag,
                                                                device_str);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        if(NAVMS_TESTCASE_123 == testcase_id)
        {
            strcpy((char *)browse_data.browse_req.object_id_str,
                   (char *)TEST_NAVMS_AUDIO_ID);
        }
        else
        {
            strcpy((char *)browse_data.browse_req.object_id_str,
                   (char *)NAV_UPNP_ROOT_CONTAINER_ID);
        }

        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = 1;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_METADATA;
        browse_data.browse_req.no_of_values     = 1;
        browse_data.browse_req.filter_type[0]   = NAV_FILTER_ALL;
        browse_data.user_ctx.api_type           = NAV_API_TYPE_BROWSE;
        browse_data.user_ctx.ntfy_type          = NAV_BROWSE_OK;

        /* Function to create browse session and to start browse */
        navigator_status = Test_NAVMS_BrowsPerformBrowseOperation(&browse_handle,
                                                                param_bag,
                                                                &browse_data );
        if(navigator_status != exp_nav_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_122_BrowByPassingDeviceId",
                "!!!!! Test_NAVMS_BrowsPerformBrowseOperation() - Failed, navigator_status==> Act:[%u], Exp:[%u]",
                navigator_status, exp_nav_status));
            break;
        }

        if(NAV_STATUS_OK == navigator_status)
        {
            ret_status = OK;
            break;
        }

    }while(0);

    /* Destroy parambag and Browse handles */
    if(OK != Test_NAVMS_BrowDestroyHandles(param_bag, browse_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_130_BrowMultTimesForSameHandle
*
*  Description     : Testcase to browse multiple times on same handle
*
*                  [Steps]:
*                    1) Get device information and object-id values using
*                       Test_NAVMS_BrowGetInitialValues()
*                    2) Create and set parameters to its default values using
*                       Test_NAVMS_BrowCreateAndSetParambag()
*                    3)Create Browse session using NAVIGATOR_API_BrowseCreateSession()
*                    4)Do browse multiple times for the same browse handle using
*                       NAVIGATOR_API_Browse()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMS_BrowDestroyHandles()
*
*                  [PASS Criteria] : Callback status shall be NAV_STATUS_OK
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_130_BrowMultTimesForSameHandle()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_UBYTE                   count            = 0;
    NAV_BROWSE_REQUEST          browse_request   = {0};
    TEST_NAVMS_USER_CTX         user_ctx         = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_130_BrowMultTimesForSameHandle", "Entry"));

    do
    {
        /* Function to get device information */
        if(OK != Test_NAVMS_BrowGetInitialValues())
        {
            break;
        }

        /* set parameters to parambag for Navigator browse */
        parambag_status = Test_NAVMS_BrowCreateAndSetParameters(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_130_BrowMultTimesForSameHandle",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(&browse_handle,
                                    param_bag, Test_NAVMS_BrowsingCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_130_BrowMultTimesForSameHandle",
                "!!!!!! NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        browse_request.object_id                        = (NAV_UBYTE *)NAV_UPNP_ROOT_CONTAINER_ID;
        browse_request.starting_index                   = 0;
        browse_request.requested_count                  = 1;
        browse_request.browse_flag                      = NAV_BROWSE_METADATA;
        browse_request.property_filters.no_of_values    = 0;
        browse_request.property_filters.filter_type     = NULL;
        browse_request.browse_filter.number_of_filters  = 0;
        browse_request.browse_filter.filter             = NULL;
        browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * browse_request.requested_count);
        browse_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * browse_request.requested_count);
        user_ctx.api_type      = NAV_API_TYPE_BROWSE;
        user_ctx.ntfy_type     = NAV_BROWSE_OK;
        user_ctx.browse_handle = browse_handle;

        if(NULL == browse_request.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_130_BrowMultTimesForSameHandle",
                "!!!!!Memory Allocation FAILED for allocated_memory"));
            break;
        }

        memset(browse_request.application_mem.allocated_memory, 0x00,
                (sizeof(NAV_OBJECT) * browse_request.requested_count));

        for(count = 0; count < 3; count++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_130_BrowMultTimesForSameHandle",
                "NAVIGATOR_API_Browse() Called [%u] time for the same handle",
                count));

            /* API to start Mediashare browse */
            navigator_status = NAVIGATOR_API_Browse(browse_handle,
                                                    param_bag,
                                                    &browse_request,
                                                    (NAV_USER_COOKIE)&(user_ctx));
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMS_130_BrowMultTimesForSameHandle",
                    "!!!!!!! NAVIGATOR_API_Browse(), navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMS_BROWSE_TIMEOUT);
            OSTimeDly(50);

            if((NAV_STATUS_OK    != f_test_navms_cb_status) ||
               (1                != f_test_navms_browse_response.number_returned))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMS_130_BrowMultTimesForSameHandle",
                    "!!!!! Callback status (or) number_returned is failed, cb_status=[%u], number_returned==> Exp:[%u],Act:[%u]",
                    f_test_navms_cb_status,
                    (USHORT)1,
                    f_test_navms_browse_response.number_returned));
                ret_status = NOT_OK;
                break;
            }

            f_test_navms_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navms_browse_response, 0, sizeof(NAV_BROWSE_RESPONSE));

            ret_status = OK;
        }

    }while(0);

    if(NULL != browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(browse_request.application_mem.allocated_memory);
    }

    /* Destroy parambag and Browse handles */
    if(OK != Test_NAVMS_BrowDestroyHandles(param_bag, browse_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_131_BrowAgainBySameHandleForDiffObjId
*
*  Description     : Testcase to browse multiple times for same handle 
*                    with different obj-id
*
*                  [Steps]:
*                    1) Get device information and object-id values using
*                       Test_NAVMS_BrowGetInitialValues()
*                    2) Create and set parameters to its default values using
*                       Test_NAVMS_BrowCreateAndSetParambag()
*                    3)Create Browse session using NAVIGATOR_API_BrowseCreateSession()
*                    4)Do browse multiple times for same browse handle with different
*                       obj-id using NAVIGATOR_API_Browse()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMS_BrowDestroyHandles()
*
*                  [PASS Criteria] : Callback values shall be same as expected
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_131_BrowAgainBySameHandleForDiffObjId()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_UBYTE                   count            = 0;
    NAV_BROWSE_REQUEST          browse_request   = {0};
    TEST_NAVMS_USER_CTX         user_ctx         = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_131_BrowAgainBySameHandleForDiffObjId", "Entry"));

    do
    {
        /* Function to get device information */
        if(OK != Test_NAVMS_BrowGetInitialValues())
        {
            break;
        }

        /* set parameters to parambag for Navigator browse */
        parambag_status = Test_NAVMS_BrowCreateAndSetParameters(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_131_BrowAgainBySameHandleForDiffObjId",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(&browse_handle,
                                    param_bag, Test_NAVMS_BrowsingCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_131_BrowAgainBySameHandleForDiffObjId",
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
                browse_request.object_id = (NAV_UBYTE *)NAV_UPNP_ROOT_CONTAINER_ID;
            }

            if(count == 1)
            {
                browse_request.object_id = (NAV_UBYTE *)TEST_NAVMS_AUDIO_ID;
            }

            browse_request.starting_index                   = 0;
            browse_request.requested_count                  = 1;
            browse_request.browse_flag                      = NAV_BROWSE_METADATA;
            browse_request.property_filters.no_of_values    = 0;
            browse_request.property_filters.filter_type     = NULL;
            browse_request.browse_filter.number_of_filters  = 0;
            browse_request.browse_filter.filter             = NULL;
            browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * browse_request.requested_count);
            browse_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * browse_request.requested_count);

            if(NULL == browse_request.application_mem.allocated_memory)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_131_BrowAgainBySameHandleForDiffObjId",
                    "!!!!!Memory Allocation FAILED for allocated_memory"));
                break;
            }

            memset(browse_request.application_mem.allocated_memory, 0x00,
                    (sizeof(NAV_OBJECT) * browse_request.requested_count));


            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_131_BrowAgainBySameHandleForDiffObjId",
                "NAVIGATOR_API_Browse() Called [%u] time for the same handle",
                count));

            /* API to start Mediashare browse */
            navigator_status = NAVIGATOR_API_Browse(browse_handle,
                                                    param_bag,
                                                    &browse_request,
                                                    (NAV_USER_COOKIE)&(user_ctx));
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMS_131_BrowAgainBySameHandleForDiffObjId",
                    "!!!!!!! NAVIGATOR_API_Browse(), navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMS_BROWSE_TIMEOUT);
            OSTimeDly(50);

            if((NAV_STATUS_OK    != f_test_navms_cb_status) ||
               (1                != f_test_navms_browse_response.number_returned))
            {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_131_BrowAgainBySameHandleForDiffObjId",
                "!!!!! Callback status (or) number_returned is failed, cb_status=[%u], number_returned==> Exp:[%u],Act:[%u]",
                f_test_navms_cb_status,
                (USHORT)1,
                f_test_navms_browse_response.number_returned));
            ret_status = NOT_OK;
            break;
        }

            f_test_navms_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navms_browse_response, 0, sizeof(NAV_BROWSE_RESPONSE));
            memset(&browse_request, 0, sizeof(NAV_BROWSE_REQUEST));

            ret_status = OK;
        }

    }while(0);

    if(NULL != browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(browse_request.application_mem.allocated_memory);
    }

    /* Destroy parambag and Browse handles */
    if(OK != Test_NAVMS_BrowDestroyHandles(param_bag, browse_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_132_BrowAgainBySameHandleForDiffFlag
*
*  Description     : Testcase to browse multiple times for same handle with
*                    different browse flag (NAV_BROWSE_METADATA / NAV_BROWSE_DIRETCHILDREN)
*
*                  [Steps]:
*                    1) Get device information and object-id values using
*                       Test_NAVMS_BrowGetInitialValues()
*                    2) Create and set parameters to its default values using
*                       Test_NAVMS_BrowCreateAndSetParambag()
*                    3)Create Browse session using NAVIGATOR_API_BrowseCreateSession()
*                    4)Do browse multiple times for same browse handle with different
*                       browse_flag using NAVIGATOR_API_Browse()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMS_BrowDestroyHandles()
*
*                  [PASS Criteria] : Callback values shall be same as expected
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_132_BrowAgainBySameHandleForDiffFlag()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_UBYTE                   count            = 0;
    NAV_BROWSE_REQUEST          browse_request   = {0};
    TEST_NAVMS_USER_CTX      user_ctx         = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_132_BrowAgainBySameHandleForDiffFlag", "Entry"));

    do
    {
        /* Function to get device information */
        if(OK != Test_NAVMS_BrowGetInitialValues())
        {
            break;
        }

        /* set parameters to parambag for Navigator browse */
        parambag_status = Test_NAVMS_BrowCreateAndSetParameters(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_132_BrowAgainBySameHandleForDiffFlag",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(&browse_handle,
                                    param_bag, Test_NAVMS_BrowsingCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_132_BrowAgainBySameHandleForDiffFlag",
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
            browse_request.property_filters.no_of_values    = 0;
            browse_request.property_filters.filter_type     = NULL;
            browse_request.browse_filter.number_of_filters  = 0;
            browse_request.browse_filter.filter             = NULL;
            browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * browse_request.requested_count);
            browse_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * browse_request.requested_count);

            if(NULL == browse_request.application_mem.allocated_memory)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_132_BrowAgainBySameHandleForDiffFlag",
                    "!!!!!Memory Allocation FAILED for allocated_memory"));
                break;
            }

            memset(browse_request.application_mem.allocated_memory, 0x00,
                    (sizeof(NAV_OBJECT) * browse_request.requested_count));
            
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_132_BrowAgainBySameHandleForDiffFlag",
                "NAVIGATOR_API_Browse() Called [%u] time for the same handle",
                count));

            /* API to start Mediashare browse */
            navigator_status = NAVIGATOR_API_Browse(browse_handle,
                                                    param_bag,
                                                    &browse_request,
                                                    (NAV_USER_COOKIE)&(user_ctx));
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMS_132_BrowAgainBySameHandleForDiffFlag",
                    "!!!!!!! NAVIGATOR_API_Browse(), navigator_status=[%u]",
                    navigator_status));
                ret_status = NOT_OK;
                break;
            }

            CoreDroidSemPend(TEST_NAVMS_BROWSE_TIMEOUT);
            OSTimeDly(50);

            if((NAV_STATUS_OK              != f_test_navms_cb_status) ||
               (browse_request.requested_count != f_test_navms_browse_response.number_returned))
            {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_132_BrowAgainBySameHandleForDiffFlag",
                "!!!!! Callback status (or) number_returned is failed, cb_status=[%u], number_returned==> Exp:[%u],Act:[%u]",
                f_test_navms_cb_status,
                browse_request.requested_count,
                f_test_navms_browse_response.number_returned));
            ret_status = NOT_OK;
            break;
        }

            f_test_navms_cb_status = NAV_STATUS_NOT_OK;
            memset(&f_test_navms_browse_response, 0, sizeof(NAV_BROWSE_RESPONSE));
            memset(&browse_request, 0, sizeof(NAV_BROWSE_REQUEST));

            ret_status = OK;
        }

    }while(0);

    if(NULL != browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(browse_request.application_mem.allocated_memory);
    }

    /* Destroy parambag and Browse handles */
    if(OK != Test_NAVMS_BrowDestroyHandles(param_bag, browse_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_133_BrowAgainBySameHandleForDiffParambag
*
*  Description     : Testcase to browse multiple times for same handle with
*                    different parambag
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMS_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMS_BrowCreateAndSetParambag()
*                    3)Create Browse session using NAVIGATOR_API_BrowseCreateSession()
*                    4)Do browse multiple times for same browse handle with different
*                       parambag parameters using NAVIGATOR_API_Browse()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMS_BrowDestroyHandles()
*
*                  [PASS Criteria] : Callback values shall be same as expected
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_133_BrowAgainBySameHandleForDiffParambag()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag[2]     = {PARAMBAG_INVALID_HANDLE};
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_UBYTE                   count            = 0;
    NAV_BROWSE_REQUEST          browse_request   = {0};
    TEST_NAVMS_USER_CTX      user_ctx         = {0};
    NAV_UBYTE                   dev_str[NAV_MAX_STR_LEN];

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_133_BrowAgainBySameHandleForDiffParambag", "Entry"));

    do
    {
        /* Function to get device information */
        if(OK != Test_NAVMS_BrowGetInitialValues())
        {
            break;
        }

        /* set parameters to parambag for Navigator browse */
        parambag_status = Test_NAVMS_BrowCreateAndSetParameters(&param_bag[0]);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_133_BrowAgainBySameHandleForDiffParambag",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(&browse_handle,
                                    param_bag[0], Test_NAVMS_BrowsingCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_133_BrowAgainBySameHandleForDiffParambag",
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
        browse_request.browse_flag                      = NAV_BROWSE_METADATA;
        browse_request.property_filters.no_of_values    = 0;
        browse_request.property_filters.filter_type     = NULL;
        browse_request.browse_filter.number_of_filters  = 0;
        browse_request.browse_filter.filter             = NULL;
        browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * browse_request.requested_count);
        browse_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * browse_request.requested_count);

        if(NULL == browse_request.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_133_BrowAgainBySameHandleForDiffParambag",
                "!!!!!Memory Allocation FAILED for allocated_memory"));
            break;
        }

        memset(browse_request.application_mem.allocated_memory, 0x00,
                (sizeof(NAV_OBJECT) * browse_request.requested_count));
            
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_133_BrowAgainBySameHandleForDiffParambag",
            "NAVIGATOR_API_Browse() Called"));

        /* API to start Mediashare browse */
        navigator_status = NAVIGATOR_API_Browse(browse_handle,
                                                param_bag[0],
                                                &browse_request,
                                               (NAV_USER_COOKIE)&(user_ctx));
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_133_BrowAgainBySameHandleForDiffParambag",
                "!!!!!!! NAVIGATOR_API_Browse(), navigator_status=[%u]",
                navigator_status));
            ret_status = NOT_OK;
            break;
        }

        CoreDroidSemPend(TEST_NAVMS_BROWSE_TIMEOUT);
        OSTimeDly(50);

        if((NAV_STATUS_OK    != f_test_navms_cb_status) ||
           (1                != f_test_navms_browse_response.number_returned))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_133_BrowAgainBySameHandleForDiffParambag",
                "!!!!! Callback status (or) number_returned is failed, cb_status=[%u], number_returned==> Exp:[%u],Act:[%u]",
                f_test_navms_cb_status,
                (USHORT)1,
                f_test_navms_browse_response.number_returned));
            ret_status = NOT_OK;
            break;
        }

        f_test_navms_cb_status = NAV_STATUS_NOT_OK;
        memset(&f_test_navms_browse_response, 0, sizeof(NAV_BROWSE_RESPONSE));

        sprintf((char *)dev_str, (char *)"%lu##%s",
        f_test_navms_discovery_handle, f_test_navms_device_info.udn);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_133_BrowAgainBySameHandleForDiffParambag",
            "Device string Formed, %s", dev_str));

#if 0 /* Device-id is not supported in Mediashare */
        /*  create parambag and set Device-id parameters */
        parambag_status = Test_NAVMS_BrowSetParambagForDevID(&param_bag[1], dev_str);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }
#else
        /* set parameters to parambag for Navigator browse */
        parambag_status = Test_NAVMS_BrowCreateAndSetParameters(&param_bag[1]);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }
#endif
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_133_BrowAgainBySameHandleForDiffParambag",
            "NAVIGATOR_API_Browse() Called again for diff parambag"));

        /* API to start Mediashare browse */
        navigator_status = NAVIGATOR_API_Browse(browse_handle,
                                                param_bag[1],
                                                &browse_request,
                                                (NAV_USER_COOKIE)&(user_ctx));
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_133_BrowAgainBySameHandleForDiffParambag",
                "!!!!!!! NAVIGATOR_API_Browse(), navigator_status=[%u]",
                navigator_status));
            ret_status = NOT_OK;
            break;
        }

        CoreDroidSemPend(TEST_NAVMS_BROWSE_TIMEOUT);
        OSTimeDly(50);

        if((NAV_STATUS_OK    != f_test_navms_cb_status) ||
           (1                != f_test_navms_browse_response.number_returned))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_133_BrowAgainBySameHandleForDiffParambag",
                "!!!!! Callback status (or) number_returned is failed, cb_status=[%u], number_returned==> Exp:[%u],Act:[%u]",
                f_test_navms_cb_status,
                (USHORT)1,
                f_test_navms_browse_response.number_returned));
            ret_status = NOT_OK;
            break;
        }

        ret_status = OK;
        
    }while(0);

    if(NULL != browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(browse_request.application_mem.allocated_memory);
    }

    for(count = 0; count < 2; count++)
    {
        /* Destroy parambag handles */
        if(OK != Test_NAVMS_BrowDestroyHandles(param_bag[count], NAV_INVALID_HANDLE))
        {
            ret_status = NOT_OK;
        }
    }

    /* Destroy Browse handle */
    if(OK != Test_NAVMS_BrowDestroyHandles(PARAMBAG_INVALID_HANDLE, browse_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_134_BrowInMultipleSessions
*
*  Description     : Testcase to start browse in multiple sessions
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMS_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMS_BrowCreateAndSetParambag()
*                    3)Initiate browse operation in multiple sessions & get resp
*                       handle for each session using
*                       Test_NAVMS_BrowsPerformBrowseOperation()
*                    4)Finally destroy all created handles for all sessions using 
*                       Test_NAVMS_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-3 shall return status NAV_STATUS_OK
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_134_BrowInMultipleSessions()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle[NAV_MAX_BROWSE_SESSIONS] = {NAV_INVALID_HANDLE};
    TEST_NAVMS_BROWSE_DATA      browse_data;
    NAV_UBYTE                   indx             = 0;
    NAV_UBYTE                   del_count        = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_134_BrowInMultipleSessions", "Entry"));

    do
    {
        /* Function to get device information */
        if(OK != Test_NAVMS_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMS_BROWSE_DATA));

        /* set parameters to parambag for Navigator browse */
        parambag_status = Test_NAVMS_BrowCreateAndSetParameters(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        strcpy((char *)browse_data.browse_req.object_id_str, (char *)TEST_NAVMS_AUDIO_ID);
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = 1;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_METADATA;
        browse_data.browse_req.no_of_values     = 1;
        browse_data.browse_req.filter_type[0]   = NAV_FILTER_ALL;

        browse_data.user_ctx.api_type  = NAV_API_TYPE_BROWSE;
        browse_data.user_ctx.ntfy_type = NAV_BROWSE_OK;

        for(indx = 0; indx < NAV_MAX_BROWSE_SESSIONS; indx++)
        {   
            /* Function to create browse session and to start browse */
            navigator_status = Test_NAVMS_BrowsPerformBrowseOperation(&browse_handle[indx],
                                                                    param_bag,
                                                                    &browse_data );
            if(NAV_STATUS_OK != navigator_status)
            {
                break;
            }

            del_count++;
        }
        ret_status = OK;
    }while(0);

    for(indx = 0; indx < del_count; indx++)
    {
        /* Destroy Browse handles */
        if(OK != Test_NAVMS_BrowDestroyHandles(PARAMBAG_INVALID_HANDLE, browse_handle[indx]))
        {
            ret_status = NOT_OK;
        }
    }

    /* Destroy parambag handle */
    if(OK != Test_NAVMS_BrowDestroyHandles(param_bag, NAV_INVALID_HANDLE))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_135_BrowseInMultipleSessionsByDiffParambag
*
*  Description     : Testacse to start browse by set different parambag in 
*                    each session
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMS_BrowGetInitialValues()
*                    2)Create and set parameters for its values using
*                       Test_NAVMS_BrowCreateAndSetParambag() & 
*                       Test_NAVMS_BrowSetParambagForDevID()
*                    3)Craete 2 browse sessions using 
*                       NAVIGATOR_API_BrowseCreateSession()
*                    4)Start browse by pass different parambags in each session
*                       using  NAVIGATOR_API_Browse()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMS_BrowDestroyHandles()
*
*                  [PASS Criteria] : CallBack status should be NAV_STATUS_OK
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_135_BrowseInMultipleSessionsByDiffParambag()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag[2]     = {PARAMBAG_INVALID_HANDLE};
    NAV_UBYTE                   indx             = 0;
    NAV_BROWSE_REQUEST          browse_request;
    NAV_PARAM_FILTER_TYPE       filter_type      = 0;
    TEST_NAVMS_USER_CTX         user_ctx         = {0};
    NAV_UBYTE                   device_str[NAV_MAX_STR_LEN]            = {0};
    NAV_OPERATION_HANDLE        browse_handle[NAV_MAX_BROWSE_SESSIONS] = {NAV_INVALID_HANDLE};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_135_BrowseInMultipleSessionsByDiffParambag", "Entry"));

    do
    {
        /* Function to get device information */
        if(OK != Test_NAVMS_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_request, 0x00, sizeof(NAV_BROWSE_REQUEST));

        sprintf((char *)&device_str, (char *)"%lu##%s",
                        f_test_navms_discovery_handle,
                        f_test_navms_device_info.udn);

        /* set parameters to parambag for Navigator browse */
        parambag_status = Test_NAVMS_BrowCreateAndSetParameters(&param_bag[0]);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

#if 0 /* Device-id is not supported in Mediashare */
        /*  create parambag and set Device-id parameters */
        parambag_status = Test_NAVMS_BrowSetParambagForDevID(&param_bag[1], 
                                                    (NAV_UBYTE *)&device_str);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }
#else
        parambag_status = Test_NAVMS_BrowCreateAndSetParameters(&param_bag[1]);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }
#endif
        for(indx = 0; indx < 2; indx++)
        {
            /* Create Browse session more than max sessions */
            navigator_status = NAVIGATOR_API_BrowseCreateSession(
                                                &browse_handle[indx], param_bag[indx],
                                                Test_NAVMS_BrowsingCallBack);
            if(navigator_status != NAV_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_135_BrowseInMultipleSessionsByDiffParambag",
                    "!!!!! NAVIGATOR_API_BrowseCreateSession() failed in the [%u] session, navigator_status:[%u]",
                    indx, navigator_status));
                break;
            }
        }

        if(navigator_status != NAV_STATUS_OK)
        {
            break;
        }

        filter_type = NAV_FILTER_ALL;
        browse_request.object_id                        = (NAV_UBYTE *)TEST_NAVMS_AUDIO_ID;
        browse_request.starting_index                   = 0;
        browse_request.requested_count                  = 1;
        browse_request.browse_flag                      = NAV_BROWSE_METADATA;
        browse_request.property_filters.no_of_values    = 0;
        browse_request.property_filters.filter_type     = NULL;
        browse_request.browse_filter.number_of_filters  = 0;
        browse_request.browse_filter.filter             = NULL;
        browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * browse_request.requested_count);
        browse_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * browse_request.requested_count);

        user_ctx.api_type  = NAV_API_TYPE_BROWSE;
        user_ctx.ntfy_type = NAV_BROWSE_OK;

        if(NULL == browse_request.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_135_BrowseInMultipleSessionsByDiffParambag",
                "!!!!!Memory Allocation FAILED for allocated_memory"));
            break;
        }

        memset(browse_request.application_mem.allocated_memory, 0x00,
                (sizeof(NAV_OBJECT) * browse_request.requested_count));

        for(indx = 0; indx < 2; indx++)
        {
            user_ctx.browse_handle = browse_handle[indx];

            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_135_BrowseInMultipleSessionsByDiffParambag",
                "NAVIGATOR_API_Browse() Called for the [%u] session", indx));

            /* API to start Mediashare browse */
            navigator_status = NAVIGATOR_API_Browse(browse_handle[indx],
                                                    param_bag[indx],
                                                    &browse_request,
                                                    (NAV_USER_COOKIE)&user_ctx);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "NAVMS_135_BrowseInMultipleSessionsByDiffParambag",
                    "!!!!!!NAVIGATOR_API_Browse(), navigator_status=[%u]",
                    navigator_status));
                break;
            }

            CoreDroidSemPend(TEST_NAVMS_BROWSE_TIMEOUT);
            OSTimeDly(50);

            if(f_test_navms_cb_status != NAV_STATUS_OK)
            {
                break;
            }

            /* Function to print results */
            Test_NAVMS_BrowTestcaseValidation();
        }
        ret_status = OK;
        
    }while(0);

    if(NULL != browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(browse_request.application_mem.allocated_memory);
    }

    for(indx = 0; indx < 2; indx++)
    {
        /* Destroy parambag and Browse handles */
        if(OK != Test_NAVMS_BrowDestroyHandles(param_bag[indx], browse_handle[indx]))
        {
            ret_status = NOT_OK;
        }
    }

    Test_NAVMS_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_136_BrowCreateMoreThanMaxSessions
*
*  Description     : Testcase to create more than maximum sessions
*
*                  [Steps]:
*                    1) Get device information and object-id values using
*                       Test_NAVMS_BrowGetInitialValues()
*                    2) Create and set parameters to its default values using
*                       Test_NAVMS_BrowCreateAndSetParambag()
*                    3)Create Browse session more than max sessions using
*                       NAVIGATOR_API_BrowseCreateSession()
*                    4)Destroy all created browse sessions using 
*                       NAVIGATOR_API_BrowseDestroySession()
*                    5)Finally destroy parambag handle using 
*                       Test_NAVMS_BrowDestroyHandles()
*
*                  [PASS Criteria] : navigator_status shall be NAV_STATUS_NOT_OK
*                                    after the max session
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_136_BrowCreateMoreThanMaxSessions()
{
    STATUS                  ret_status       = NOT_OK;
    PARAMBAG_API_STATUS     parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS          navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG  param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE    browse_handle[NAV_MAX_BROWSE_SESSIONS] = {NAV_INVALID_HANDLE};
    NAV_UBYTE               indx             = 0;
    NAV_UBYTE               del_count        = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_136_BrowCreateMoreThanMaxSessions", "Entry"));

    do
    {
        /* Function to get device information */
        if(OK != Test_NAVMS_BrowGetInitialValues())
        {
            break;
        }

        /* set parameters to parambag for Navigator browse */
        parambag_status = Test_NAVMS_BrowCreateAndSetParameters(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        for(indx = 0; indx <= NAV_MAX_BROWSE_SESSIONS; indx++)
        {
            /* Create Browse session more than max sessions */
            navigator_status = NAVIGATOR_API_BrowseCreateSession(
                                                &browse_handle[indx], param_bag,
                                                Test_NAVMS_BrowsingCallBack);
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
                    "NAVMS_136_BrowCreateMoreThanMaxSessions",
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
                    "NAVMS_136_BrowCreateMoreThanMaxSessions",
                    "!!!!! NAVIGATOR_API_BrowseDestroySession() failed in the [%u] session, navigator_status:[%u]",
                    indx, navigator_status));
                ret_status = NOT_OK;
                break;
            }
        }

    }while(0);

    /* Destroy parambag handle */
    if(OK != Test_NAVMS_BrowDestroyHandles(param_bag, NAV_INVALID_HANDLE))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_137_BrowInvalidParambagInOneSession
*
*  Description     : Testcase to pass invalid parambag in one session
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMS_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMS_BrowCreateAndSetParambag()
*                    3)Create 2 sessions using NAVIGATOR_API_BrowseCreateSession()
*                    4)Pass invalid parambag in second session using 
*                       NAVIGATOR_API_Browse()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMS_BrowDestroyHandles()
*
*                  [PASS Criteria] : navigator_status shall be NAV_STATUS_OK for 
*                           1st session & NAV_STATUS_NOT_OK for 2nd session
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_137_BrowInvalidParambagInOneSession()
{
    STATUS                 ret_status           = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status      = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS         navigator_status     = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag[2]         = {PARAMBAG_INVALID_HANDLE};
    NAV_UBYTE              indx                 = 0;
    NAV_BROWSE_REQUEST     browse_request;
    NAV_PARAM_FILTER_TYPE  filter_type          = 0;
    TEST_NAVMS_USER_CTX user_ctx            = {0};
    NAV_OPERATION_HANDLE   browse_handle[NAV_MAX_BROWSE_SESSIONS] = {NAV_INVALID_HANDLE};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_137_BrowInvalidParambagInOneSession", "Entry"));

    do
    {
        /* Function to get device information */
        if(OK != Test_NAVMS_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_request, 0x00, sizeof(NAV_BROWSE_REQUEST));

        /* set parameters to parambag for Navigator browse */
        parambag_status = Test_NAVMS_BrowCreateAndSetParameters(&param_bag[0]);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        for(indx = 0; indx < 2; indx++)
        {
            /* Create Browse session more than max sessions */
            navigator_status = NAVIGATOR_API_BrowseCreateSession(
                                                &browse_handle[indx], param_bag[indx],
                                                Test_NAVMS_BrowsingCallBack);
            if(  ((indx == 0) && (navigator_status == NAV_STATUS_OK)) ||
                 ((indx == 1) && (navigator_status == NAV_STATUS_NOT_OK))  )
            {
                navigator_status = NAV_STATUS_OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_137_BrowInvalidParambagInOneSession",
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

        filter_type = NAV_FILTER_ALL;
        browse_request.object_id                        = (NAV_UBYTE *)TEST_NAVMS_AUDIO_ID;
        browse_request.starting_index                   = 0;
        browse_request.requested_count                  = 1;
        browse_request.browse_flag                      = NAV_BROWSE_METADATA;
        browse_request.property_filters.no_of_values    = 0;
        browse_request.property_filters.filter_type     = NULL;
        browse_request.browse_filter.number_of_filters  = 0;
        browse_request.browse_filter.filter             = NULL;
        browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * browse_request.requested_count);
        browse_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * browse_request.requested_count);

        user_ctx.api_type       = NAV_API_TYPE_BROWSE;
        user_ctx.ntfy_type      = NAV_BROWSE_OK;
        user_ctx.browse_handle  = browse_handle[0];

        if(NULL == browse_request.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_137_BrowInvalidParambagInOneSession",
                "!!!!!Memory Allocation FAILED for allocated_memory"));
            break;
        }

        memset(browse_request.application_mem.allocated_memory, 0x00,
                (sizeof(NAV_OBJECT) * browse_request.requested_count));

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_137_BrowInvalidParambagInOneSession",
            "NAVIGATOR_API_Browse() Called for the [%u] session", indx));

        /* API to start Mediashare browse */
        navigator_status = NAVIGATOR_API_Browse(browse_handle[0],
                                                param_bag[0],
                                                &browse_request,
                                                (NAV_USER_COOKIE)&user_ctx);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_137_BrowInvalidParambagInOneSession",
                "!!!!!!NAVIGATOR_API_Browse() Failed, navigator_status ==> [%u]",
                navigator_status));
            break;
        }

        CoreDroidSemPend(TEST_NAVMS_BROWSE_TIMEOUT);
        OSTimeDly(50);

        if(f_test_navms_cb_status == NAV_STATUS_OK)
        {
            ret_status = OK;
        }

    }while(0);

    if(NULL != browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(browse_request.application_mem.allocated_memory);
    }

    for(indx = 0; indx < 2; indx++)
    {
        /* Destroy parambag and Browse handles */
        if(OK != Test_NAVMS_BrowDestroyHandles(param_bag[indx], browse_handle[indx]))
        {
            ret_status = NOT_OK;
        }
    }

    Test_NAVMS_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_138_BrowStopBeforeResponse
*
*  Description     : Testcase to stop browse before get its response
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMS_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMS_BrowCreateAndSetParambag()
*                    3)Create Browse session using NAVIGATOR_API_BrowseCreateSession()
*                    4)Start browse using NAVIGATOR_API_Browse()
*                    5)Immediately stop browse operation before get callback using 
*                       Test_NAVMS_BrowDestroyHandles()
*                    6)Finally destroy created handles using 
*                       Test_NAVMS_BrowDestroyHandles()
*
*                  [PASS Criteria] : notify type should be NAV_BROWSE_NOT_OK in
*                                    a browse callback function
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_138_BrowStopBeforeResponse()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_BROWSE_REQUEST          browse_request   =   {0};
    TEST_NAVMS_USER_CTX     user_ctx;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_138_BrowStopBeforeResponse", "Entry"));

    do
    {
        /* Function to get device information */
        if(OK != Test_NAVMS_BrowGetInitialValues())
        {
            break;
        }

        /* set parameters to parambag for Navigator browse */
        parambag_status = Test_NAVMS_BrowCreateAndSetParameters(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_138_BrowStopBeforeResponse",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(&browse_handle,
                                    param_bag, Test_NAVMS_BrowsingCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_138_BrowStopBeforeResponse",
                "$$$$$$$ NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        browse_request.property_filters.filter_type = NAV_PORT_malloc(sizeof(NAV_PARAM_FILTER_TYPE));
        if(NULL == browse_request.property_filters.filter_type)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_138_BrowStopBeforeResponse",
                "!!!!! NAV_PORT_malloc(), filter_type FAILED"));
            break;
        }

        memset(browse_request.property_filters.filter_type, 0x00,
                (sizeof(NAV_PARAM_FILTER_TYPE)));

        browse_request.object_id                        = (NAV_UBYTE *)NAV_UPNP_ROOT_CONTAINER_ID;
        browse_request.starting_index                   = 0;
        browse_request.requested_count                  = 1;
        browse_request.browse_flag                      = NAV_BROWSE_METADATA;
        browse_request.property_filters.no_of_values    = 0;
        browse_request.property_filters.filter_type     = NULL;
        browse_request.browse_filter.number_of_filters  = 0;
        browse_request.browse_filter.filter             = NULL;
        browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * browse_request.requested_count);
        browse_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * browse_request.requested_count);

        user_ctx.api_type      = NAV_API_TYPE_BROWSE;
        user_ctx.ntfy_type     = NAV_BROWSE_NOT_OK;
        user_ctx.browse_handle = browse_handle;

        if(NULL == browse_request.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_138_BrowStopBeforeResponse",
                "!!!!!Memory Allocation FAILED for allocated_memory"));
            break;
        }

        memset(browse_request.application_mem.allocated_memory, 0x00,
                (sizeof(NAV_OBJECT) * browse_request.requested_count));

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_138_BrowStopBeforeResponse",
            "NAVIGATOR_API_Browse() Called"));

        /* API to start Mediashare browse */
        navigator_status = NAVIGATOR_API_Browse(browse_handle, param_bag,
                                                &browse_request, 
                                                (NAV_USER_COOKIE)&user_ctx);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_138_BrowStopBeforeResponse",
                "$$$$$$$ NAVIGATOR_API_Browse(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        /* Destroy Browse handle */
        if(OK != Test_NAVMS_BrowDestroyHandles(PARAMBAG_INVALID_HANDLE,
                                                  browse_handle))
        {
            break;
        }

        CoreDroidSemPend(TEST_NAVMS_BROWSE_TIMEOUT);
        browse_handle = NAV_INVALID_HANDLE;

        if(NAV_STATUS_OK == f_test_navms_cb_status)
        {
            ret_status = OK;
        }

    }while(0);

    /* Destroy parambag and Browse handles */
    if(OK != Test_NAVMS_BrowDestroyHandles(param_bag, browse_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != browse_request.property_filters.filter_type)
    {
        NAV_PORT_free(browse_request.property_filters.filter_type);
    }

    if(NULL != browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(browse_request.application_mem.allocated_memory);
    }

    Test_NAVMS_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_139_BrowWithoutSetParambag
*
*  Description     : Testcase to browse without set parambag values 
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMS_BrowGetInitialValues()
*                    2)Create a parameter bag using PARAMBAG_API_Create()
*                    3)Initiate browse operation & get resp handle using
*                       Test_NAVMS_BrowsPerformBrowseOperation()
*                    4)Finally destroy all created handles using 
*                       Test_NAVMS_BrowDestroyHandles()
*
*                  [PASS Criteria] : step-3 shall return NAV_STATUS_INVALID_PARAMS
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_139_BrowWithoutSetParambag()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    TEST_NAVMS_BROWSE_DATA      browse_data;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_139_BrowWithoutSetParambag", "Entry"));

    do
    {
        /* Function to get device information */
        if(OK != Test_NAVMS_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMS_BROWSE_DATA));

        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_139_BrowWithoutSetParambag",
                "!!!!! PARAMBAG_API_Create FAILED, parambag_status:[%u]",
                parambag_status));
            break;
        }

        strcpy((char *)browse_data.browse_req.object_id_str,(char *)NAV_UPNP_ROOT_CONTAINER_ID);
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = 1;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_METADATA;
        browse_data.browse_req.no_of_values     = 1;
        browse_data.browse_req.filter_type[0]   = NAV_FILTER_ALL;

        /* Function to create browse session and to start browse */
        navigator_status = Test_NAVMS_BrowsPerformBrowseOperation(&browse_handle,
                                                                param_bag,
                                                                &browse_data);
        if(NAV_STATUS_INVALID_PARAMS != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_139_BrowWithoutSetParambag",
                "!!!!! NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* Destroy parambag and Browse handles */
    if(OK != Test_NAVMS_BrowDestroyHandles(param_bag, browse_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_140_BrowForInvalidParamHandle
*
*  Description     : Testcase to browse for invalid parambag handle
*
*                  [Steps]:
*                    1) Get device information and object-id values using
*                       Test_NAVMS_BrowGetInitialValues()
*                    2)Create browse session for invalid parambag using 
*                       NAVIGATOR_API_BrowseCreateSession()
*                    3)Finally destroy all created handles using 
*                       Test_NAVMS_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-2 shall return NAV_STATUS_NOT_OK
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_140_BrowForInvalidParamHandle()
{
    STATUS                      ret_status       = NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_140_BrowForInvalidParamHandle", "Entry"));

    do
    {
        /* Function to get device information */
        if(OK != Test_NAVMS_BrowGetInitialValues())
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_140_BrowForInvalidParamHandle",
            "NAVIGATOR_API_BrowseCreateSession() Called for invalid parambag handle"));

        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(&browse_handle,
                                    param_bag, Test_NAVMS_BrowsingCallBack);
        if(NAV_STATUS_NOT_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_140_BrowForInvalidParamHandle",
                "!!!!! NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* Destroy parambag and Browse handles */
    if(OK != Test_NAVMS_BrowDestroyHandles(param_bag, browse_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_141_BrowByInvalidParambagParams
*
*  Description     : Testcase to browse by set invalid/incomplete parambag values
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMS_BrowGetInitialValues()
*                    2)Set parambag values(valid/invalid) by global array indx  
*                       values using Test_NAVMS_BrowSetParambagReqValues()
*                    3)Initiate browse operation & get resp handle using
*                       Test_NAVMS_BrowsPerformBrowseOperation()
*                    4)Finally destroy all created handles using 
*                       Test_NAVMS_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-3 shall return expected status
*
*  Parameters      : [IN] NAV_UBYTE array_indx
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_141_BrowByInvalidParambagParams(NAV_UBYTE array_indx)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    TEST_NAVMS_BROWSE_DATA      browse_data;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_141_BrowByInvalidParambagParams", "Entry, indx=[%u], TC-Id:%u",
        array_indx, g_test_ms_parambag_values[array_indx].testcase_id));

    do
    {
        /* Function to get device information */
        if(OK != Test_NAVMS_BrowGetInitialValues())
        {
            break;
        }

        memset(&browse_data, 0x00, sizeof(TEST_NAVMS_BROWSE_DATA));

        /* Function to create parambag and to set values by array indx */
        parambag_status = Test_NAVMS_BrowSetParambagReqValues(&param_bag, array_indx);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        strcpy((char *)browse_data.browse_req.object_id_str, (char *)NAV_UPNP_ROOT_CONTAINER_ID);
        browse_data.browse_req.starting_index   = 0;
        browse_data.browse_req.requested_count  = TEST_NAVMS_MAX_REQCOUNT;
        browse_data.browse_req.browse_flag      = NAV_BROWSE_DIRETCHILDREN;
        browse_data.browse_req.no_of_values     = 1;
        browse_data.browse_req.filter_type[0]   = NAV_FILTER_OBJECT_ID;

        switch(g_test_ms_parambag_values[array_indx].testcase_id)
        {
            case NAVMS_TESTCASE_147:
            case NAVMS_TESTCASE_149:
            case NAVMS_TESTCASE_151:
            case NAVMS_TESTCASE_152: 
            case NAVMS_TESTCASE_153:
            case NAVMS_TESTCASE_154:
            case NAVMS_TESTCASE_155:
            case NAVMS_TESTCASE_156:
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

        /* Function to create browse session and to start browse */
        navigator_status = Test_NAVMS_BrowsPerformBrowseOperation(&browse_handle,
                                                                param_bag,
                                                                &browse_data );
        if(g_test_ms_parambag_values[array_indx].nav_status != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_141_BrowByInvalidParambagParams",
                "!!!!! Test_NAVMS_BrowsPerformBrowseOperation() Failed, navigator_status=> Exp:%u, Act:%u",
                g_test_ms_parambag_values[array_indx].nav_status,
                navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* Destroy parambag and Browse handles */
    if(OK != Test_NAVMS_BrowDestroyHandles(param_bag, browse_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_157_BrowNullCheckInCreateSession
* 
*  Description     : Testcase to pass NULL param for API browse create session
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMS_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMS_BrowCreateAndSetParambag()
*                    3)Pass null pointers to the API
*                        NAVIGATOR_API_BrowseCreateSession()
*                    4)Finally destroy all created handles using 
*                       Test_NAVMS_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-3 should return NAV_STATUS_INVALID_PARAMS
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_157_BrowNullCheckInCreateSession(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_157_BrowNullCheckInCreateSession", "Entry"));

    do
    {
        /* Function to get device information */
        if(OK != Test_NAVMS_BrowGetInitialValues())
        {
            break;
        }

        /* set parameters to parambag for Navigator browse */
        parambag_status = Test_NAVMS_BrowCreateAndSetParameters(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_157_BrowNullCheckInCreateSession",
            "NAVIGATOR_API_BrowseCreateSession() Called for Null param"));

        if(NAVMS_TESTCASE_157 == testcase_id)
        {
            /* Create Browse session */
            navigator_status = NAVIGATOR_API_BrowseCreateSession(NULL,
                                    param_bag, Test_NAVMS_BrowsingCallBack);
        }

        if(NAVMS_TESTCASE_158 == testcase_id)
        {
            /* Create Browse session */
            navigator_status = NAVIGATOR_API_BrowseCreateSession(&browse_handle,
                                                            param_bag, NULL);
        }

        if(NAV_STATUS_INVALID_PARAMS != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_157_BrowNullCheckInCreateSession",
                "!!!!!!NAVIGATOR_API_BrowseCreateSession() doesnt return NAV_STATUS_INVALID_PARAMS, navigator_status=[%u]",
                navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* Destroy parambag and Browse handles */
    if(OK != Test_NAVMS_BrowDestroyHandles(param_bag, browse_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_159_BrowForInvalidParams
*
*  Description     : Testcase to start browse for invalid parameters
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMS_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMS_BrowCreateAndSetParambag()
*                    3)Create Browse session using NAVIGATOR_API_BrowseCreateSession()
*                    4)Start browse for invalid parameters using NAVIGATOR_API_Browse()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMS_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-4 shall return expected status
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_159_BrowForInvalidParams(NAV_ULONG testcase_id)
{
    STATUS                 ret_status                = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status           = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS         navigator_status          = NAV_STATUS_NOT_OK;
    NAV_API_STATUS         exp_status                = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag                 = PARAMBAG_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG duplicate_parambag_handle = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE   browse_handle             = NAV_INVALID_HANDLE;
    NAV_OPERATION_HANDLE   duplicate_browse_handle   = NAV_INVALID_HANDLE;
    NAV_BROWSE_REQUEST     browse_request            = {0};
    TEST_NAVMS_USER_CTX user_ctx                 = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_159_BrowForInvalidParams", "Entry"));

    do
    {
        /* Function to get device information */
        if(OK != Test_NAVMS_BrowGetInitialValues())
        {
            break;
        }

        /* set parameters to parambag for Navigator browse */
        parambag_status = Test_NAVMS_BrowCreateAndSetParameters(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_159_BrowForInvalidParams",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(&browse_handle,
                                    param_bag, Test_NAVMS_BrowsingCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_159_BrowForInvalidParams",
                "!!!!! NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        browse_request.object_id = (NAV_UBYTE *)NAV_PORT_malloc(TEST_NAVMS_STR_LEN);
        if((NULL == browse_request.object_id))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_159_BrowForInvalidParams",
                "!!!!!Memory Allocation FAILED for object_id"));
            break;
        }

        memset(browse_request.object_id, 0x00, TEST_NAVMS_STR_LEN);

        browse_request.property_filters.filter_type = NAV_PORT_malloc(sizeof(NAV_PARAM_FILTER_TYPE));
        if(NULL == browse_request.property_filters.filter_type)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_159_BrowForInvalidParams",
                "!!!!!Memory Allocation FAILED for filter_type"));
            break;
        }

        memset(browse_request.property_filters.filter_type, 0x00,
                (sizeof(NAV_PARAM_FILTER_TYPE)));

        browse_request.object_id                        = (NAV_UBYTE *)NAV_UPNP_ROOT_CONTAINER_ID;
        browse_request.starting_index                   = 0;
        browse_request.requested_count                  = TEST_NAVMS_MAX_REQCOUNT;
        browse_request.browse_flag                      = NAV_BROWSE_DIRETCHILDREN;
        browse_request.property_filters.no_of_values    = 0;
        browse_request.property_filters.filter_type     = NULL;
        browse_request.browse_filter.number_of_filters  = 0;
        browse_request.browse_filter.filter             = NULL;
        browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * browse_request.requested_count);
        browse_request.application_mem.allocate_size    = (sizeof(NAV_OBJECT) * browse_request.requested_count);

        user_ctx.api_type      = NAV_API_TYPE_BROWSE;
        user_ctx.ntfy_type     = NAV_BROWSE_OK;
        user_ctx.browse_handle = browse_handle;

        if(NULL == browse_request.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_159_BrowForInvalidParams",
                "!!!!!Memory Allocation FAILED for allocated_memory"));
            break;
        }

        memset(browse_request.application_mem.allocated_memory, 0x00,
                (sizeof(NAV_OBJECT) * browse_request.requested_count));

        switch(testcase_id)
        {
            case NAVMS_TESTCASE_159:
            {
                duplicate_browse_handle   = NAV_INVALID_HANDLE;
                duplicate_parambag_handle = param_bag;
                exp_status                = NAV_STATUS_NOT_OK;
            }
            break;

            case NAVMS_TESTCASE_160:
            {
                duplicate_browse_handle   = TEST_NAVMS_INVLAID_VALUE;
                duplicate_parambag_handle = param_bag;
                exp_status                = NAV_STATUS_NOT_OK;
            }
            break;

            case NAVMS_TESTCASE_161:
            {
                duplicate_browse_handle   = browse_handle;
                duplicate_parambag_handle = PARAMBAG_INVALID_HANDLE;
                exp_status                = NAV_STATUS_ASYNC;
            }
            break;

            case NAVMS_TESTCASE_162:
            {
                duplicate_browse_handle   = browse_handle;
                duplicate_parambag_handle = TEST_NAVMS_INVLAID_VALUE;
                exp_status                = NAV_STATUS_INVALID_PARAMS;
            }
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_159_BrowForInvalidParams", "NAVIGATOR_API_Browse() Called"));

        /* API to start Mediashare browse */
        navigator_status = NAVIGATOR_API_Browse(duplicate_browse_handle,
                                                duplicate_parambag_handle,
                                                &browse_request,
                                                (NAV_USER_COOKIE)&(user_ctx));

        if(navigator_status == NAV_STATUS_ASYNC)
        {
            CoreDroidSemPend(TEST_NAVMS_BROWSE_TIMEOUT);
            OSTimeDly(100);

            if(f_test_navms_cb_status != NAV_STATUS_OK)
            {
                break;
            }
        }

        if(exp_status != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_159_BrowForInvalidParams",
                "!!!!!!NAVIGATOR_API_Browse() doesnt return NAV_STATUS_NOT_OK(1), navigator_status=[%u]",
                navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* Destroy parambag and Browse handles */
    if(OK != Test_NAVMS_BrowDestroyHandles(param_bag, browse_handle))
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

    if(NULL != browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(browse_request.application_mem.allocated_memory);
    }

    Test_NAVMS_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_163_BrowDestroyInvalidSessionHandle
*
*  Description     : Testcase to destroy browse operation by pass invalid session
*                    handle
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMS_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMS_BrowCreateAndSetParambag()
*                    3)Create Browse session using NAVIGATOR_API_BrowseCreateSession()
*                    4)Destroy Browse session using 
*                       NAVIGATOR_API_BrowseDestroySession()
*                    5)Again try to destroy Browse session using 
*                       NAVIGATOR_API_BrowseDestroySession()
*                    6)Finally destroy parambag handle using 
*                       Test_NAVMS_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-5 shall return NAV_STATUS_NOT_OK
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_163_BrowDestroyInvalidSessionHandle()
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_163_BrowDestroyInvalidSessionHandle", "Entry"));

    do
    {
        /* Function to get device information */
        if(OK != Test_NAVMS_BrowGetInitialValues())
        {
            break;
        }

        /* set parameters to parambag for Navigator browse */
        parambag_status = Test_NAVMS_BrowCreateAndSetParameters(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_163_BrowDestroyInvalidSessionHandle",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(&browse_handle,
                                    param_bag, Test_NAVMS_BrowsingCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_163_BrowDestroyInvalidSessionHandle",
                "!!!!!! NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_163_BrowDestroyInvalidSessionHandle",
            "NAVIGATOR_API_BrowseDestroySession() Called"));

        /* Destroy Browse session */
        navigator_status = NAVIGATOR_API_BrowseDestroySession(browse_handle);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_163_BrowDestroyInvalidSessionHandle",
                "!!!!! NAVIGATOR_API_BrowseDestroySession FAILED, navigator_status:[%u]",
                navigator_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_163_BrowDestroyInvalidSessionHandle",
            "NAVIGATOR_API_BrowseDestroySession() Called again"));

        /* Destroy Browse session */
        navigator_status = NAVIGATOR_API_BrowseDestroySession(browse_handle);
        if(NAV_STATUS_NOT_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_163_BrowDestroyInvalidSessionHandle",
                "!!!!! NAVIGATOR_API_BrowseDestroySession FAILED, navigator_status:[%u]",
                navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* Destroy parambag handle */
    if(OK != Test_NAVMS_BrowDestroyHandles(param_bag, NAV_INVALID_HANDLE))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_164_BrowByNullParams
*
*  Description     : Testcase to start browse by pass NULL parameters 
*
*                  [Steps]:
*                    1)Get device information and object-id values using
*                       Test_NAVMS_BrowGetInitialValues()
*                    2)Create and set parameters to its default values using
*                       Test_NAVMS_BrowCreateAndSetParambag()
*                    3)Create Browse session using 
*                       NAVIGATOR_API_BrowseCreateSession()
*                    4)Pass NULL pointers to the API NAVIGATOR_API_Browse()
*                    5)Finally destroy all created handles using 
*                       Test_NAVMS_BrowDestroyHandles()
*
*                  [PASS Criteria] : Step-4 shall return expected status
*
*  Parameters      : [IN] NAV_ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_164_BrowByNullParams(NAV_ULONG testcase_id)
{
    STATUS                      ret_status       = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status  = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag        = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE        browse_handle    = NAV_INVALID_HANDLE;
    NAV_BROWSE_REQUEST          browse_request   = {0};
    TEST_NAVMS_USER_CTX         user_ctx         = {0};
    NAV_API_STATUS              exp_nav_status   = NAV_STATUS_NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_164_BrowByNullParams", "Entry"));

    do
    {
        /* Function to get device information */
        if(OK != Test_NAVMS_BrowGetInitialValues())
        {
            break;
        }

        /* set parameters to parambag for Navigator browse */
        parambag_status = Test_NAVMS_BrowCreateAndSetParameters(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_164_BrowByNullParams",
            "NAVIGATOR_API_BrowseCreateSession() Called"));

        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(&browse_handle,
                                    param_bag, Test_NAVMS_BrowsingCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_164_BrowByNullParams",
                "!!!!! NAVIGATOR_API_BrowseCreateSession(), navigator_status=[%u]",
                navigator_status));
            break;
        }

        if(testcase_id == NAVMS_TESTCASE_164)
        {
            browse_request.object_id = NULL;
            exp_nav_status = NAV_STATUS_NOT_OK;
        }
        else
        {
            browse_request.object_id = (NAV_UBYTE *)NAV_PORT_malloc(TEST_NAVMS_STR_LEN);
            if((NULL == browse_request.object_id))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_164_BrowByNullParams",
                    "!!!!!Memory Allocation FAILED for object_id"));
                break;
            }

            memset(browse_request.object_id, 0x00, TEST_NAVMS_STR_LEN);

            browse_request.object_id = (NAV_UBYTE *)NAV_UPNP_ROOT_CONTAINER_ID;
        }

        if(testcase_id == NAVMS_TESTCASE_165)
        {
            browse_request.application_mem.allocated_memory = NULL;
            exp_nav_status = NAV_STATUS_ASYNC;
        }
        else
        {
            browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * TEST_NAVMS_MAX_REQCOUNT);
            if(NULL == browse_request.application_mem.allocated_memory)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_164_BrowByNullParams",
                    "!!!!!Memory Allocation FAILED for filter_type"));
                break;
            }

            browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * TEST_NAVMS_MAX_REQCOUNT);

            memset(browse_request.application_mem.allocated_memory, 0x00,
                                (sizeof(NAV_OBJECT) * TEST_NAVMS_MAX_REQCOUNT));
        }

        if(testcase_id == NAVMS_TESTCASE_166)
        {
            browse_request.browse_filter.number_of_filters = 1;
            exp_nav_status = NAV_STATUS_ASYNC;
        }
        else
        {
            browse_request.browse_filter.number_of_filters = 0;
        }

        browse_request.starting_index                   = 0;
        browse_request.requested_count                  = TEST_NAVMS_MAX_REQCOUNT;
        browse_request.browse_flag                      = NAV_BROWSE_DIRETCHILDREN;
        browse_request.property_filters.no_of_values    = 0;
        browse_request.browse_filter.filter             = NULL;
        browse_request.property_filters.filter_type     = NULL;
        browse_request.property_filters.no_of_values    = 0;

        user_ctx.api_type      = NAV_API_TYPE_BROWSE;
        user_ctx.browse_handle = browse_handle;

        if(testcase_id == NAVMS_TESTCASE_165)
        {
            user_ctx.ntfy_type = NAV_BROWSE_NOT_OK;
        }
        else
        {
            user_ctx.ntfy_type = NAV_BROWSE_OK;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_164_BrowByNullParams", "NAVIGATOR_API_Browse() Called"));

        if(testcase_id == NAVMS_TESTCASE_167)
        {
            /* API to start Mediashare browse */
            navigator_status = NAVIGATOR_API_Browse(browse_handle,
                                                    param_bag,
                                                    NULL,
                                                    (NAV_USER_COOKIE)&user_ctx);
            exp_nav_status = NAV_STATUS_INVALID_PARAMS;
        }
        else
        {
            /* API to start Mediashare browse */
            navigator_status = NAVIGATOR_API_Browse(browse_handle,
                                                    param_bag,
                                                    &browse_request,
                                                    (NAV_USER_COOKIE)&user_ctx);
        }

        if(NAV_STATUS_ASYNC == navigator_status)
        {
            CoreDroidSemPend(TEST_NAVMS_BROWSE_TIMEOUT);
            OSTimeDly(50);

            if(f_test_navms_cb_status != NAV_STATUS_OK)
            {
                break;
            }
        }

        if(exp_nav_status != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_164_BrowByNullParams",
                "!!!!!!NAVIGATOR_API_Browse() failed, navigator_status=[%u], exp_nav_status=[%u]",
                navigator_status, exp_nav_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* Destroy parambag and Browse handles */
    if(OK != Test_NAVMS_BrowDestroyHandles(param_bag, browse_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != browse_request.object_id)
    {
        NAV_PORT_free(browse_request.object_id);
    }

    if(NULL != browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(browse_request.application_mem.allocated_memory);
    }

    Test_NAVMS_BrowTestcaseExitDebug((NAV_UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}
