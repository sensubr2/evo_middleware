/****************************Copyright (c) 2010  : NDS********************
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
************************************************************************
*
*  Project Name         : NDS Core-Droid
*  Task/Module Name     : Mediashare Navigator Device discovery droid testcases
*  File Name            : nav_ms_discovery_testcase.c
*  Author               : Manjunath B
*  Originated           : 27/03/2012
*
*  Description          : Mediashare Navigator Device discovery droid testcases
*
*************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "ucos.h"
#include "type.h"
#include "xtvtypes.h"
#include "device.h"
#include "parambagtypes.h"
#include "navitypes.h"

/* HDI includes */
/* NONE */

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Intermodule includes */
#include "coredbg.h"
#include "navigator_internal.h"
#include "navigator_port.h"

/* Intramodule includes */
#include "nav_ms_testcase.h"
#include "testsuite.h"


/* MACRO DECLERATIONS */
#define     TEST_NAVMS_TIMEOUT_VALUE         (5)            /* Timeout value to find the devices from the network */
#define     TEST_NAVMS_DELAY_IN_TICKS        (5 * 100)      /* Time Delay 20Secs in Tickes */
#define     TEST_NAVMS_MAX_DEVICES           (7)            /* The maximum devices */
#define     TEST_NAVMS_INVALID_VALUE         (99)           /* Some invalid value to pass in the TCs */
#define     TEST_NAVMS_FILTER_STRING         ("Yes")        /* Device filter name */
#define     TEST_NAVMS_INVALID_UDN_STR       ("*******")    /* Some invalid UDN string */
#define     TEST_NAVMS_NAV_SESSIONS          (NAV_MAX_DISC_SESSIONS / 2)
#define		TEST_NAVMS_THREE_NAV_SESSIONS	 (3)	

/* ENUMS DECLERATIONS */
/* NONE */


/* STRUCTURE & UNION DECLERATIONS */

typedef struct test_navms_session_prop
{
    NAV_OPERATION_HANDLE         discovery_handle;              /* Discovery handle */
    NAV_SESSION_TYPE             session_type;                  /* Navigator type of session */
    NAV_SESSION_PROPERTY_TYPE    session_prop_type;             /* Navigaot type of prop */
    NAV_DEVICE_INFO_REQUEST_TYPE reqt_type;                     /* Type of request(PARTIAL/COMPLETE) */
    NAV_USHORT                   dev_num;                       /* Device number */
    NAV_UBYTE                    udn_str[NAV_MAX_STR_LEN];      /* UDN string of the dev */
    NAV_USHORT                   start_indx;                    /* Starting index of the dev */
    NAV_USHORT                   req_count;                     /* No of devices to get prop */
    NAV_USHORT                   num_of_propt_req;              /* Num of prop */
    NAV_PROPERTY_QUERY_STATUS    query_status;                  /* Expected query status */

}TEST_NAVMS_SESSION_PROP;

typedef struct test_navms_parambag_values
{
    NAV_ULONG           testcase_id;                            /* Testcase-id */
    NAV_DISCOVERY_TYPE  discovery_type_device;                  /* Type of the device to discover */
    NAV_DEVICE_TYPE     navigator_type_device;                  /* Type of the navigator */
    NAV_ULONG           timeout_value;                          /* Timeout value */
    NAV_USHORT          num_of_device_filters;                  /* Number of device filter setting */
    NAV_UBYTE           device_filter_string[NAV_MAX_STR_LEN];  /* UDN string */

}TEST_NAVMS_PARAMBAG_VALUES;


/* GLOBAL VARIABLE DECLERATIONS */
/* NONE */


/* STATIC VARIABLE DECLERATIONS */

static NAV_OPERATION_HANDLE      f_test_navms_handle = NAV_INVALID_HANDLE;

static NAV_PARTIAL_DEVICE_INFO   f_test_navms_partial_info = {0};

static NAV_ULONG                 f_test_navms_device_num[TEST_NAVMS_MAX_DEVICES];         /* variable to store the device nums from the cb func */

static NAV_USHORT                f_test_navms_device_count;                               /* Total num of devices discovered */

static NAV_DEVICE_NOTIFY_TYPE    f_test_navms_device_notify_type[TEST_NAVMS_MAX_DEVICES]; /* device notify type for the discovered devices */

static NAV_OPERATION_HANDLE      f_test_navms_discovery_handle[TEST_NAVMS_MAX_DEVICES];   /* discovery handle gets from the cb func */

static NAV_OPERATION_HANDLE      f_test_navms_fail_handle[TEST_NAVMS_MAX_DEVICES];        /* discovery handle gets from the cb func */

static NAV_DEVICE_NOTIFY_TYPE    f_test_navms_fail_notify_type[TEST_NAVMS_MAX_DEVICES];   /* device notify type for the discovered devices */

static NAV_ULONG                 f_test_navms_fail_count;                                 /* Total num of failed in discovering devices */

static NAV_API_TYPE              f_test_navms_api_type[TEST_NAVMS_MAX_DEVICES];           /* navigator type of the device */

static NAV_SESSION_TYPE          f_test_navms_session_type;                               /* session type of the device */

static NAV_OPERATION_HANDLE      f_test_navms_session_handle;                             /* session handle gets from the cb func */

static NAV_USHORT                f_test_navms_properties_list;                            /* Number of devices gets the session properties */

static NAV_SESSION_PROPERTY      f_test_navms_properties;                                 /* Session prop of the device */

static TEST_NAVMS_PARAMBAG_VALUES    f_test_navms_parambag_values[] =
{
        /** TESTCASE_ID **/ /*** DISCOVERY_TYPE *********************//**DEVICE_TYPE***//**** TIMEOUT_VALUE *****//********//***DEVICE_FILTER STRING*****/
        {NAVMS_TESTCASE_021, DLNA_DISCOVER_ALL,                          DLNA_DMP,       TEST_NAVMS_TIMEOUT_VALUE,    1,  TEST_NAVMS_FILTER_STRING},

        {NAVMS_TESTCASE_022, (NAV_DISCOVERY_TYPE)TEST_NAVMS_INVALID_VALUE, DLNA_DMP,     TEST_NAVMS_TIMEOUT_VALUE,    1,  TEST_NAVMS_FILTER_STRING},

        {NAVMS_TESTCASE_023, DLNA_DISCOVER_DMS,                          DLNA_DMS,       TEST_NAVMS_TIMEOUT_VALUE,    1,  TEST_NAVMS_FILTER_STRING},

        {NAVMS_TESTCASE_024, DLNA_DISCOVER_DMS, (NAV_DEVICE_TYPE)TEST_NAVMS_INVALID_VALUE, TEST_NAVMS_TIMEOUT_VALUE,  1,  TEST_NAVMS_FILTER_STRING},

        {NAVMS_TESTCASE_025, DLNA_DISCOVER_DMS,                          DLNA_DMP,       0,                           1,  TEST_NAVMS_FILTER_STRING},

        {NAVMS_TESTCASE_026, DLNA_DISCOVER_DMS,                          DLNA_DMP,       TEST_NAVMS_TIMEOUT_VALUE,    0,  TEST_NAVMS_FILTER_STRING},

        {NAVMS_TESTCASE_027, DLNA_DISCOVER_DMS,                          DLNA_DMP,       TEST_NAVMS_TIMEOUT_VALUE,    1,  "nds"},

        {NAVMS_TESTCASE_028, DLNA_DISCOVER_DMS,                          DLNA_DMP,       TEST_NAVMS_TIMEOUT_VALUE,    1,  ""},

        {NAVMS_TESTCASE_029, DLNA_DISCOVER_DMS,                          DLNA_DMP,       TEST_NAVMS_TIMEOUT_VALUE,    1,  TEST_NAVMS_FILTER_STRING},

        {NAVMS_TESTCASE_030, DLNA_DISCOVER_DMS,                          DLNA_DMP,       TEST_NAVMS_TIMEOUT_VALUE,    1,  TEST_NAVMS_FILTER_STRING}
};


/* GLOBAL FUNCTION DECLERATIONS */

STATUS Test_NAVMS_DiscoveryGetPartialDeviceInfo(
                            NAV_OPERATION_HANDLE    *discovery_handle,
                            NAV_USHORT              *friendly_name,
                            NAV_PARTIAL_DEVICE_INFO *partial_device_info);


/* STATIC FUNCTION DECLERATIONS */
static NAV_API_STATUS Test_NAVMS_DeviceDiscoveryCallBack(
                            NAV_OPERATION_HANDLE      discovery_session_handle,
                            NAV_ULONG                 device_number,
                            NAV_DEVICE_NOTIFY_TYPE    ntfy_type,
                            NAV_API_TYPE              api_type,
                            NAV_USHORT                upnp_error_code);

static NAV_API_STATUS Test_NAVMS_DiscPropertiesCallBack(
                            NAV_SESSION_TYPE        session_type,
                            NAV_OPERATION_HANDLE    session_handle,
                            NAV_SESSION_PROPERTY    *properties,
                            NAV_USHORT              num_properties_requested);

static void Test_NAVMS_DiscSetDefaultValues(void);

static void Test_NAVMS_DiscTestcaseExitDebug(
                            UBYTE  *func_name,
                            STATUS ret_status);

static STATUS Test_NAVMS_DiscDestoryHandles(
                            PARAMBAG_PARAMETER_BAG  param_bag,
                            NAV_OPERATION_HANDLE    discovery_handle);

static NAV_API_STATUS Test_NAVMS_DiscPropMemeoryAllocation(
                            void                       **device_info,
                            NAV_SESSION_PROPERTY       **session_properties,
                            TEST_NAVMS_SESSION_PROP *test_session_prop,
                            NAV_USHORT                 no_of_devices);

static void Test_NAVMS_DiscPropMemoryFree(
                            void                 *device_info,
                            NAV_SESSION_PROPERTY *session_properties);

static void Test_NAVMS_DiscPrintSessionProperties(
                            NAV_DEVICE_INFO_REQUEST_TYPE type_of_request,
                            void                         *tmp_ptr,
                            USHORT                       no_of_devices);

static PARAMBAG_API_STATUS Test_NAVMS_DiscSetParambagValues(PARAMBAG_PARAMETER_BAG * param_bag);

static NAV_API_STATUS Test_NAVMS_DeviceDiscoveryValidation(
                            NAV_OPERATION_HANDLE   *discovery_handle,
                            NAV_DEVICE_NOTIFY_TYPE notify_type,
                            NAV_API_TYPE           api_type,
                            NAV_USHORT             num_sessions);

static STATUS Test_NAVMS_DiscDeviceInfoReqValidation(
                            NAV_SESSION_PROPERTY  *session_properties,
                            NAV_USHORT            dev_num);

static STATUS Test_NAVMS_DiscDeviceListReqCBValidation(TEST_NAVMS_SESSION_PROP *test_session_prop);

static STATUS Test_NAVMS_DiscDeviceListPropValidation(
                            NAV_SESSION_PROPERTY *session_properties,
                            NAV_USHORT           req_count);

static STATUS Test_NAVMS_DiscDeviceInfoStrReqValidation(
                            NAV_SESSION_PROPERTY *session_properties,
                            NAV_UBYTE            *udn_str);

static NAV_API_STATUS Test_NAVMS_DiscGetDeviceInfoReqt(TEST_NAVMS_SESSION_PROP * test_session_prop);

static NAV_API_STATUS Test_NAVMS_DiscGetDeviceListReqt(TEST_NAVMS_SESSION_PROP * test_session_prop);

static NAV_API_STATUS Test_NAVMS_DiscGetDeviceInfoReqtStr(TEST_NAVMS_SESSION_PROP * test_session_prop);

static STATUS Test_NAVMS_DiscoverMediashareServers(
                            NAV_OPERATION_HANDLE   *discovery_handle,
                            PARAMBAG_PARAMETER_BAG *param_bag);

static STATUS Test_NAVMS_DiscGetSystemUDNStr(
                            NAV_OPERATION_HANDLE   *discovery_handle,
                            NAV_UBYTE              *udn_str,
                            PARAMBAG_PARAMETER_BAG *param_bag);


/* STATIC FUNCTION IMPLEMENTATION */
/*lint -e717*/ /* This comment is to eliminate the 'do-while(0)' PCLint warning */
/*******************************************************************************
*
*  Function Name   : Test_NAVMS_DeviceDiscoveryCallBack()
*
*  Description     : Call function for device discovery
*
*  Parameters      : [OUT]  NAV_OPERATION_HANDLE      discovery_session_handle
*                    [OUT]  NAV_ULONG                 device_number
*                    [OUT]  NAV_DEVICE_NOTIFY_TYPE    ntfy_type
*                    [OUT]  NAV_API_TYPE              api_type
*                    [OUT]  NAV_USHORT                upnp_error_code
*
*  Returns         : NAV_STATUS_OK
*
*******************************************************************************/
static NAV_API_STATUS Test_NAVMS_DeviceDiscoveryCallBack(
                            NAV_OPERATION_HANDLE      discovery_session_handle,
                            NAV_ULONG                 device_number,
                            NAV_DEVICE_NOTIFY_TYPE    ntfy_type,
                            NAV_API_TYPE              api_type,
                            NAV_USHORT                upnp_error_code)
{
    upnp_error_code = upnp_error_code; /* pc lint 830 */
    if(device_number != 0)
    {
        if(f_test_navms_device_count < TEST_NAVMS_MAX_DEVICES)
        {
            f_test_navms_discovery_handle[f_test_navms_device_count]   = discovery_session_handle;
            f_test_navms_api_type[f_test_navms_device_count]           = api_type;
            f_test_navms_device_num[f_test_navms_device_count]         = device_number;
            f_test_navms_device_notify_type[f_test_navms_device_count] = ntfy_type;
            f_test_navms_device_count++;
        }
    }
    else
    {
        f_test_navms_fail_handle[f_test_navms_fail_count]      = discovery_session_handle;
        f_test_navms_fail_notify_type[f_test_navms_fail_count] = ntfy_type;
        f_test_navms_fail_count++;
    }

    printf("\n<<<<<<<<<<<<<<<<<<<<<<<< DISCOVERY CALL BACK FUNC >>>>>>>>>>>>>>>>>>>>>>>>>>>>\n");
    printf("\t discovery_session_handle = [%lu]\n", discovery_session_handle);
    printf("\t device_number            = [%lu]\n", device_number);
    printf("\t api_type                 = [%u]\n",  api_type);
    printf("\t ntfy_type                = [%u]\n",  ntfy_type);
    printf("\t upnp_error_code          = [%u]\n",  upnp_error_code);
    printf("<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n");

    return(NAV_STATUS_OK);  /* pc lint 533 */
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_DiscPropertiesCallBack()
*
*  Description     : Callback function to get session props for list request
*
*  Parameters      : [OUT]  NAV_SESSION_TYPE        session_type,
*                    [OUT]  NAV_OPERATION_HANDLE    session_handle,
*                    [OUT]  NAV_SESSION_PROPERTY    *properties,
*                    [OUT]  NAV_USHORT              num_properties_requested
*
*  Returns         : NAV_STATUS_OK
*
*******************************************************************************/
static NAV_API_STATUS Test_NAVMS_DiscPropertiesCallBack(
                            NAV_SESSION_TYPE        session_type,
                            NAV_OPERATION_HANDLE    session_handle,
                            NAV_SESSION_PROPERTY    *properties,
                            NAV_USHORT              num_properties_requested)
{
    f_test_navms_session_type        =  session_type;
    f_test_navms_session_handle      =  session_handle;
    f_test_navms_properties_list     =  num_properties_requested;

    if(NULL != properties)
    {
        memcpy(&f_test_navms_properties, properties, sizeof(NAV_SESSION_PROPERTY));
        printf("\n<<<<<<<<<<<<<<<<<<<<<<<< PROPERTIES CALL BACK FUNC >>>>>>>>>>>>>>>>>>>>>>>>>>>>\n");
        printf("\t session_type             = [%u]\n", session_type);
        printf("\t session_handle           = [%lu]\n", session_handle);
        printf("\t num_properties_requested = [%u]\n", num_properties_requested);
        printf("\t query_status             = [%u]\n", properties->status);
        printf("<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n");
    }

    CoreDroidSemPost();
    return (NAV_STATUS_OK); /* pc lint 533 */
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_DiscSetDefaultValues()
*
*  Description     : Function to set the default values to the global/static
*                    variables
*
*  Parameters      : NONE
*
*  Returns         : NONE
*
*******************************************************************************/
static void Test_NAVMS_DiscSetDefaultValues()
{
    /************ Initialising dicovery CB values ***********/
    f_test_navms_device_count = 0;
    f_test_navms_fail_count   = 0;
    memset(f_test_navms_device_num,         0x00, sizeof(f_test_navms_device_num) * TEST_NAVMS_MAX_DEVICES);
    memset(f_test_navms_device_notify_type, 0x00, sizeof(f_test_navms_device_notify_type) * TEST_NAVMS_MAX_DEVICES);
    memset(f_test_navms_discovery_handle,   0x00, sizeof(f_test_navms_discovery_handle) * TEST_NAVMS_MAX_DEVICES);
    memset(f_test_navms_api_type,           0x00, sizeof(f_test_navms_api_type) * TEST_NAVMS_MAX_DEVICES);
    memset(f_test_navms_fail_handle,        0x00, sizeof(f_test_navms_fail_handle) * TEST_NAVMS_MAX_DEVICES);
    memset(f_test_navms_fail_notify_type,   0x00, sizeof(f_test_navms_fail_notify_type) * TEST_NAVMS_MAX_DEVICES);

    /************ Initialising properties CB values ***********/
    memset(&f_test_navms_properties, 0x00, sizeof(NAV_SESSION_PROPERTY));
    f_test_navms_session_type      = (NAV_SESSION_TYPE)TEST_NAVMS_INVALID_VALUE;
    f_test_navms_session_handle    = 0;
    f_test_navms_properties_list   = 0;
    f_test_navms_properties.status = NAV_QUERY_STATUS_NOT_OK;
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_DiscTestcaseExitDebug()
*
*  Description     : Function to print the exit debug
*
*  Parameters      : [IN] UBYTE     *func_name
*                    [IN] STATUS    ret_status
*
*  Returns         : NONE
*
*******************************************************************************/
static void Test_NAVMS_DiscTestcaseExitDebug(UBYTE  *func_name,
                                               STATUS ret_status)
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
*  Function Name   : Test_NAVMS_DiscDestoryHandles()
*
*  Description     : Fuction to destroy/stop the handles
*
*  Parameters      : [IN] PARAMBAG_PARAMETER_BAG    param_bag
*                    [IN] NAV_OPERATION_HANDLE      discovery_handle
*
*  Returns         : STATUS - OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMS_DiscDestoryHandles(
                                       PARAMBAG_PARAMETER_BAG  param_bag,
                                       NAV_OPERATION_HANDLE    discovery_handle)
{
    STATUS              status            = OK;
    PARAMBAG_API_STATUS parambag_status   = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS      navigator_status  = NAV_STATUS_NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_DiscDestoryHandles", "ENTRY"));

    if(param_bag != PARAMBAG_INVALID_HANDLE)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMS_DiscDestoryHandles",
            "Destroying parambag, Parambag=[%u]", param_bag));

        /* To destroy the PARAMBAG */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscDestoryHandles",
                "!!!!!PARAMBAG_API_ParameterBagDestroy--FAILED, parambag_status:[%u]",
                parambag_status));
            status = NOT_OK;
        }
    }

    if(discovery_handle != NAV_INVALID_HANDLE)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMS_DiscDestoryHandles",
            "Stop Device Discovery, discovery_handle=[%u]", discovery_handle));

        /* API to stop the device discovery */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStop(discovery_handle);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscDestoryHandles",
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStop--FAILED, navigator_status:[%u]",
                navigator_status));
            status = NOT_OK;
        }

		/* delay(1sec) added to give sufficient time to NAV to close all session */
		OSTimeDly(100);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMS_DiscDestoryHandles", "EXIT, status=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_DiscPropMemeoryAllocation()
*
*  Description     : Function to Allocate memory to get session properies
*
*  Parameters      : [IN]   void                     **device_info
*                    [IN]   NAV_SESSION_PROPERTY     **session_properties
*                    [IN]   TEST_NAVMS_SESSION_PROP  *test_session_prop
*                    [IN]   NAV_USHORT               no_of_devices
*
*  Returns         : NAV_API_STATUS -> NAV_STATUS_OK / NAV_STATUS_NOT_OK
*
*******************************************************************************/
static NAV_API_STATUS Test_NAVMS_DiscPropMemeoryAllocation(
                                void                       **device_info,
                                NAV_SESSION_PROPERTY       **session_properties,
                                TEST_NAVMS_SESSION_PROP    *test_session_prop,
                                NAV_USHORT                 no_of_devices)
{
    NAV_LONG                        out_size         = 0;
    NAV_API_STATUS                  navigator_status = NAV_STATUS_NOT_OK;
    NAV_DEVICE_INFO_REQUEST         *info_req_ptr    = NULL;
    NAV_DEVICE_LIST_REQUEST         *list_req_ptr    = NULL;
    NAV_DEVICE_INFO_REQUEST_STRING  *info_req_str    = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_DiscPropMemeoryAllocation",
        "STARTED, no_of_devices=[%u]", no_of_devices));

    do
    {
        if(test_session_prop == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscPropMemeoryAllocation",
                "!!!!!NULL test_session_prop"));
            break;
        }

        if(test_session_prop->reqt_type == NAV_DEVICE_INFO_COMPLETE)
        {
            out_size = sizeof(NAV_DEVICE) * no_of_devices;
        }
        else
        {
            out_size = sizeof(NAV_PARTIAL_DEVICE_INFO) * no_of_devices;
        }

        if(NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST == test_session_prop->session_prop_type)
        {
            info_req_ptr = (NAV_DEVICE_INFO_REQUEST *)NAV_PORT_malloc(sizeof(NAV_DEVICE_INFO_REQUEST));
            if(NULL == info_req_ptr)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMS_DiscPropMemeoryAllocation",
                    "!!!!!MEMORY ALLOCATION FAILED---info_req_ptr"));
                break;
            }
            memset(info_req_ptr, 0x00, sizeof(NAV_DEVICE_INFO_REQUEST));

            info_req_ptr->application_mem.allocated_memory = (void *) NAV_PORT_malloc(out_size);
            if(NULL == info_req_ptr->application_mem.allocated_memory)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMS_DiscPropMemeoryAllocation",
                    "!!!!!MEMORY ALLOCATION FAILED---(info_req_ptr->application_mem.allocated_memory)"));
                break;
            }
            memset((info_req_ptr->application_mem).allocated_memory, 0x00, out_size);

            *device_info = info_req_ptr;
            navigator_status = NAV_STATUS_OK;
        }

        if(NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING == test_session_prop->session_prop_type)
        {
            info_req_str = (NAV_DEVICE_INFO_REQUEST_STRING *)NAV_PORT_malloc(sizeof(NAV_DEVICE_INFO_REQUEST_STRING));
            if(NULL == info_req_str)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMS_DiscPropMemeoryAllocation",
                    "!!!!!MEMORY ALLOCATION FAILED---info_req_str"));
                break;
            }
            memset(info_req_str, 0x00, sizeof(NAV_DEVICE_INFO_REQUEST_STRING));

            info_req_str->application_mem.allocated_memory = (void *) NAV_PORT_malloc(out_size);
            if(NULL == info_req_str->application_mem.allocated_memory)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMS_DiscPropMemeoryAllocation",
                    "!!!!!MEMORY ALLOCATION FAILED---(info_req_str->application_mem.allocated_memory)"));
                break;
            }
            memset((info_req_str->application_mem).allocated_memory, 0x00, out_size);

            *device_info = info_req_str;
            navigator_status = NAV_STATUS_OK;
        }

        if((NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST == test_session_prop->session_prop_type) ||
          ((NAV_SESSION_PROPERTY_TYPE)TEST_NAVMS_INVALID_VALUE == test_session_prop->session_prop_type))
        {
            list_req_ptr = (NAV_DEVICE_LIST_REQUEST *)NAV_PORT_malloc(sizeof(NAV_DEVICE_LIST_REQUEST));
            if(NULL == list_req_ptr)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMS_DiscPropMemeoryAllocation",
                    "!!!!!MEMORY ALLOCATION FAILED---list_req_ptr"));
                break;
            }
            memset(list_req_ptr, 0x00, sizeof(NAV_DEVICE_LIST_REQUEST));

            list_req_ptr->application_mem.allocated_memory = (void *) NAV_PORT_malloc(out_size);
            if(NULL == list_req_ptr->application_mem.allocated_memory)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMS_DiscPropMemeoryAllocation",
                    "!!!!!MEMORY ALLOCATION FAILED---(list_req_ptr->application_mem.allocated_memory)"));
                break;
            }
            memset((list_req_ptr->application_mem).allocated_memory, 0x00, out_size);

            *device_info = list_req_ptr;
            navigator_status = NAV_STATUS_OK;
        }

        if(NAV_STATUS_OK == navigator_status)
        {
            *session_properties = (NAV_SESSION_PROPERTY *) NAV_PORT_malloc(sizeof(NAV_SESSION_PROPERTY));

            if(NULL == *session_properties)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMS_DiscPropMemeoryAllocation",
                    "!!!!!MEMORY ALLOCATION FAILED---session_properties"));
                navigator_status = NAV_STATUS_NOT_OK;
                break;
            }
            memset(*session_properties, 0x00, sizeof(NAV_SESSION_PROPERTY));
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMS_DiscPropMemeoryAllocation",
        "FINISHED, navigator_status=[%u]", navigator_status));

    return(navigator_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_DiscPropMemoryFree()
*
*  Description     : Function to free the memory for session prop
*
*  Parameters      : [IN]   void                    *device_info
*                    [IN]   NAV_SESSION_PROPERTY    *session_properties
*
*  Returns         : NONE
*
*******************************************************************************/
static void Test_NAVMS_DiscPropMemoryFree(
                                    void                 *device_info,
                                    NAV_SESSION_PROPERTY *session_properties)
{
    NAV_DEVICE_INFO_REQUEST         *info_req_ptr = NULL;
    NAV_DEVICE_LIST_REQUEST         *list_req_ptr = NULL;
    NAV_DEVICE_INFO_REQUEST_STRING  *info_str_ptr = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_DiscPropMemoryFree", "START"));

    if(NULL != session_properties)
    {
        if(NULL != device_info)
        {
            if(session_properties->type == NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST)
            {
                info_req_ptr = (NAV_DEVICE_INFO_REQUEST *)device_info;
                if(NULL != (info_req_ptr->application_mem).allocated_memory)
                {
                    NAV_PORT_free((info_req_ptr->application_mem).allocated_memory);
                }
            }

            if(session_properties->type == NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING)
            {
                info_str_ptr = (NAV_DEVICE_INFO_REQUEST_STRING *)device_info;
                if(NULL != (info_str_ptr->application_mem).allocated_memory)
                {
                    NAV_PORT_free((info_str_ptr->application_mem).allocated_memory);
                }
            }

            if((NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST    == session_properties->type) ||
              ((NAV_SESSION_PROPERTY_TYPE)TEST_NAVMS_INVALID_VALUE == session_properties->type))
            {
                list_req_ptr = (NAV_DEVICE_LIST_REQUEST *)device_info;
                if(NULL != (list_req_ptr->application_mem).allocated_memory)
                {
                    NAV_PORT_free((list_req_ptr->application_mem).allocated_memory);
                }
            }

            NAV_PORT_free(device_info);
        }

        NAV_PORT_free(session_properties);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMS_DiscPropMemoryFree", "EXIT"));
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_DiscPrintSessionProperties()
*
*  Description     : Function to print the session props (PARTIAL/COMPLETED)
*
*  Parameters      : [IN]  NAV_DEVICE_INFO_REQUEST_TYPE type_of_request,
*                    [IN]  void                         *tmp_ptr,
*                    [IN]  USHORT                       no_of_devices
*
*  Returns         : NONE
*
*******************************************************************************/
static void Test_NAVMS_DiscPrintSessionProperties(
                                NAV_DEVICE_INFO_REQUEST_TYPE type_of_request,
                                void                         *tmp_ptr,
                                USHORT                       no_of_devices)
{
    USHORT                  count              = 0;
    NAV_DEVICE              *complete_info_ptr = NULL;
    NAV_PARTIAL_DEVICE_INFO *partial_info_ptr  = NULL;

    if(NULL != tmp_ptr)
    {
        if(NAV_DEVICE_INFO_COMPLETE == type_of_request)
        {
            complete_info_ptr = (NAV_DEVICE *)tmp_ptr;

            for(count = 0; count < no_of_devices; count++)
            {
                printf("\n<<<<<<<<<<<<<<<<<<<<<<<<(NAV_DEVICE_INFO_COMPLETE)<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<\n");

                printf("friendly_name                   = [%s]\n",  complete_info_ptr->device.friendly_name);
                printf("device_number                   = [%lu]\n", complete_info_ptr->device_number);
                printf("device_type                     = [%s]\n",  complete_info_ptr->device.device_type);
                printf("manufacturer_name               = [%s]\n",  complete_info_ptr->device.manufacturer_name);
                printf("model_number                    = [%s]\n",  complete_info_ptr->device.model_number);
                printf("model_name                      = [%s]\n",  complete_info_ptr->device.model_name);
                printf("supported_sort_capabilities     = [%s]\n",  complete_info_ptr->supported_sort_capabilities);
                printf("supported_search_capabilities   = [%s]\n",  complete_info_ptr->supported_search_capabilities);
                printf("udn                             = [%s]\n",  complete_info_ptr->device.udn);
                printf("upnp_wrap_client_handle         = [%lu]\n", complete_info_ptr->upnp_wrap_client_handle);
                printf("cds_service_handle              = [%lu]\n", complete_info_ptr->cds_service_handle);
                printf("x_md_service_handle             = [%lu]\n", complete_info_ptr->metadata_service.service_handle);
                printf("srs_service_handle              = [%lu]\n", complete_info_ptr->srs_service.service_handle);

                printf(">>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n");

                complete_info_ptr++;
            }
        }

        if(NAV_DEVICE_INFO_PARTIAL == type_of_request)
        {
            partial_info_ptr  = (NAV_PARTIAL_DEVICE_INFO *)tmp_ptr;

            for(count = 0; count < no_of_devices; count++)
            {
                printf("\n<<<<<<<<<<<<<<<<<<<<<<<<(NAV_DEVICE_INFO_PARTIAL)<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<\n");

                printf("friendly_name                   = [%s]\n",  partial_info_ptr->friendly_name);
                printf("device_type                     = [%lu]\n", partial_info_ptr->device_number);
                printf("device_type                     = [%s]\n",  partial_info_ptr->device_type);
                printf("manufacturer_name               = [%s]\n",  partial_info_ptr->manufacturer_name);
                printf("model_number                    = [%s]\n",  partial_info_ptr->model_number);
                printf("control_url                     = [%s]\n",  partial_info_ptr->control_url);
                printf("metadata_service_url            = [%s]\n",  partial_info_ptr->metadata_service_url);
                printf("supported_sort_capabilities     = [%s]\n",  partial_info_ptr->supported_sort_capabilities);
                printf("supported_search_capabilities   = [%s]\n",  partial_info_ptr->supported_search_capabilities);
                printf("udn                             = [%s]\n",  partial_info_ptr->udn);
                printf("upnp_wrap_client_handle         = [%lu]\n", partial_info_ptr->upnp_wrap_client_handle);
                printf("cds_service_handle              = [%lu]\n", partial_info_ptr->cds_service_handle);
                printf("x_md_service_handle             = [%lu]\n", partial_info_ptr->x_md_service_handle);
                printf("srs_service_handle              = [%lu]\n", partial_info_ptr->srs_service_handle);

                printf(">>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n");

                partial_info_ptr++;
            }
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_NAVMS_DiscPrintSessionProperties", "!!!!!! NULL tmp_ptr"));
    }
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_DiscSetParambagValues()
*
*  Description     : Function to create the parambag & set the default values
*                    for discovery
*
*  Parameters      : [IN] PARAMBAG_PARAMETER_BAG    *param_bag
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static PARAMBAG_API_STATUS Test_NAVMS_DiscSetParambagValues(PARAMBAG_PARAMETER_BAG * param_bag)
{
    PARAMBAG_API_STATUS     parambag_status     = PARAMBAG_STATUS_NOT_OK;
    UBYTE                   indx                = 0;
    PARAMBAG_BAG_PARAMETER  discovery_params[4] = {{0}};
    NAV_DEVICE_FILTER       device_filter       = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_DiscSetParambagValues", "ENTRY"));

    do
    {
        if(NULL == param_bag)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscSetParambagValues",
                "!!!!!PASSING NULL param_bag"));
            break;
        }

        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscSetParambagValues",
                "!!!!!PARAMBAG_API_Create--FAILED, parambag_status:[%u]",
                parambag_status));
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }

        device_filter.number_of_device_filters        = 1;

        memcpy(device_filter.device_filters[0].string, TEST_NAVMS_FILTER_STRING, sizeof(TEST_NAVMS_FILTER_STRING));
        device_filter.device_filters[0].string_len    = sizeof(TEST_NAVMS_FILTER_STRING);
/*
        memcpy(device_filter.device_filters[1].string, NAV_DEFAULT_DEVICE_MODEL_NAME_EX, sizeof(NAV_DEFAULT_DEVICE_MODEL_NAME_EX));
        device_filter.device_filters[1].string_len    = sizeof(NAV_DEFAULT_DEVICE_MODEL_NAME_EX);

        memcpy(device_filter.device_filters[2].string, NAV_DEFAULT_DEVICE_MODEL_NAME, sizeof(NAV_DEFAULT_DEVICE_MODEL_NAME));
        device_filter.device_filters[2].string_len    = sizeof(NAV_DEFAULT_DEVICE_MODEL_NAME);
*/
        /* add the device type */
        discovery_params[indx].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
        discovery_params[indx].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[indx].data.int_value          = (PARAMBAG_ULONG)DLNA_DISCOVER_DMS;
        indx++;

        /* add the device type */
        discovery_params[indx].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        discovery_params[indx].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[indx].data.int_value          = (PARAMBAG_ULONG)DLNA_DMP;
        indx++;

        /* add the timeout value */
        discovery_params[indx].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
        discovery_params[indx].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[indx].data.int_value          = TEST_NAVMS_TIMEOUT_VALUE;
        indx++;

        /* add the timeout value */
        discovery_params[indx].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_DEVICE_FILTER;
        discovery_params[indx].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        discovery_params[indx].data.aggr_data.data     = (void *)&device_filter;
        discovery_params[indx].data.aggr_data.data_len = sizeof(NAV_DEVICE_FILTER);
        indx++;

        /* Set the parambag with device discovery params */
        parambag_status = PARAMBAG_API_SetParameter(*param_bag,
                                                    discovery_params, indx);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscSetParambagValues",
                "!!!!!PARAMBAG_API_SetParameter--FAILED, parambag_status:[%u]",
                parambag_status));
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMS_DiscSetParambagValues",
        "EXIT, parambag_status=[%u]", parambag_status));

    return(parambag_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_DeviceDiscoveryValidation()
*
*  Description     : To validate the Testcase from the discovery callback func
*                    values
*
*  Parameters      : [IN]   NAV_OPERATION_HANDLE    *discovery_handle
*                    [IN]   NAV_DEVICE_NOTIFY_TYPE  notify_type
*                    [IN]   NAV_API_TYPE            api_type
*                    [IN]   NAV_USHORT              num_sessions
*
*  Returns         : NAV_API_STATUS -> NAV_STATUS_OK / NAV_STATUS_NOT_OK
*
*******************************************************************************/
static NAV_API_STATUS Test_NAVMS_DeviceDiscoveryValidation(
                                    NAV_OPERATION_HANDLE   *discovery_handle,
                                    NAV_DEVICE_NOTIFY_TYPE notify_type,
                                    NAV_API_TYPE           api_type,
                                    NAV_USHORT             num_sessions)
{
    NAV_API_STATUS navigator_status = NAV_STATUS_NOT_OK;
    USHORT         count            = 0;
    USHORT         session_count    = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_DeviceDiscoveryValidation", "ENTRY"));

    if(NULL != discovery_handle)
    {
        for(count = 0; count < f_test_navms_device_count; count++)
        {
            for(session_count = 0; session_count < num_sessions; session_count++)
            {
                if(f_test_navms_discovery_handle[count] == discovery_handle[session_count])
                {
                    navigator_status = NAV_STATUS_OK;
                    break;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMS_DeviceDiscoveryValidation",
                    "!!!!!SESSION HANDLE MISMATCH, f_test_navms_discovery_handle=[%u], discovery_handle=[%u]",
                    f_test_navms_discovery_handle[count],
                    discovery_handle[session_count]));
                    navigator_status = NAV_STATUS_NOT_OK;
                }
            }

            if((navigator_status == NAV_STATUS_OK)                        &&
               ((NAV_DEV_ADDED_COMPATIBLE == f_test_navms_device_notify_type[count]) || (NAV_DEV_RETRIEVE_LIST == f_test_navms_device_notify_type[count])) &&
               (api_type         == f_test_navms_api_type[count])      &&
               (0                != f_test_navms_device_num[count]))
            {
                navigator_status = NAV_STATUS_OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMS_DeviceDiscoveryValidation",
                    "<<<<<DEVICE_NUM=[%u]>>>>",
                    f_test_navms_device_num[count]));

                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMS_DeviceDiscoveryValidation",
                    "EXP_VALUES, discovery_handle=[%u], notify_type=[%u], api_type=[%u]",
                    discovery_handle, notify_type, api_type));

                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMS_DeviceDiscoveryValidation",
                    "ACT_VALUES, discovery_handle=[%u], notify_type=[%u], api_type=[%u]",
                    f_test_navms_discovery_handle[count],
                    f_test_navms_device_notify_type[count],
                    f_test_navms_api_type[count]));

                navigator_status = NAV_STATUS_NOT_OK;
                break;
            }
        }

        if(0 == f_test_navms_device_count)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DeviceDiscoveryValidation",
                "!!!!!No devices present, device_count=%u",
                f_test_navms_device_count));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMS_DeviceDiscoveryValidation",
            "!!!!!NULL discovery_handle"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMS_DeviceDiscoveryValidation",
        "EXIT, navigator_status=[%u]", navigator_status));

    return(navigator_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_DiscDeviceInfoReqValidation()
*
*  Description     : Function to validate the testcase from the session props
*
*  Parameters      : [IN] NAV_SESSION_PROPERTY          *session_properties,
*                    [IN] TEST_NAVMS_SESSION_PROP    *test_session_prop
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMS_DiscDeviceInfoReqValidation(
                                        NAV_SESSION_PROPERTY *session_properties,
                                        NAV_USHORT           dev_num)
{
    NAV_DEVICE_INFO_REQUEST     *device_info        = NULL;
    NAV_DEVICE                  *complete_info_ptr  = NULL;
    NAV_PARTIAL_DEVICE_INFO     *partial_info_ptr   = NULL;
    STATUS                      status              = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_DiscDeviceInfoReqValidation", "ENTRY"));

    do
    {
        if(NULL == session_properties)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscDeviceInfoReqValidation",
                "!!!! NULL session_properties"));
            break;
        }

        if(session_properties->status != NAV_QUERY_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscDeviceInfoReqValidation",
                "!!!! Query Status Failed, Query_status=[%u]",
                session_properties->status));
            break;
        }

        device_info = (NAV_DEVICE_INFO_REQUEST *)(session_properties->data.aggr_data.data);

        if(NULL == device_info)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscDeviceInfoReqValidation",
                "!!!! NULL device_info"));
            break;
        }

        if(NULL == device_info->application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscDeviceInfoReqValidation",
                "!!!! NULL device_info->application_mem.allocated_memory"));
            break;
        }

        /* Fun to print the session properties */
        Test_NAVMS_DiscPrintSessionProperties(device_info->type_of_request,
                                    device_info->application_mem.allocated_memory,
                                    1);

        if(device_info->type_of_request == NAV_DEVICE_INFO_COMPLETE)
        {
            complete_info_ptr = (NAV_DEVICE *)device_info->application_mem.allocated_memory;

            if((complete_info_ptr->device_number == dev_num) &&
               (!strcmp((char *)complete_info_ptr->device.manufacturer_name, (char *)TEST_NAVMS_FILTER_STRING)) &&
               (complete_info_ptr->upnp_wrap_client_handle != 0))
            {
                status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMS_DiscDeviceInfoReqValidation",
                    "!!!!! EXP VALUES ===> device_number=[%u], manufacturer_name=[%s], upnp_wrap_client_handle=[!0]",
                    dev_num, (char *)TEST_NAVMS_FILTER_STRING));

                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMS_DiscDeviceInfoReqValidation",
                    "!!!!! ACT VALUES ===> device_number=[%u], manufacturer_name=[%s], upnp_wrap_client_handle=[%u]",
                    complete_info_ptr->device_number,
                    complete_info_ptr->device.manufacturer_name,
                    complete_info_ptr->upnp_wrap_client_handle));
                break;

            }
        }
        else
        if(device_info->type_of_request == NAV_DEVICE_INFO_PARTIAL)
        {
            partial_info_ptr = (NAV_PARTIAL_DEVICE_INFO *)device_info->application_mem.allocated_memory;

            if((partial_info_ptr->device_number == dev_num) &&
               (!strcmp((char *)partial_info_ptr->manufacturer_name, (char *)TEST_NAVMS_FILTER_STRING)) &&
               (partial_info_ptr->upnp_wrap_client_handle != 0))
            {
                status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMS_DiscDeviceInfoReqValidation",
                    "EXP VALUES ===> device_number=[%u], manufacturer_name=[%s], upnp_wrap_client_handle=[!0]",
                    dev_num,
                    (char *)TEST_NAVMS_FILTER_STRING));

                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMS_DiscDeviceInfoReqValidation",
                    "ACT VALUES ===> device_number=[%u], manufacturer_name=[%s], upnp_wrap_client_handle=[%u]",
                    partial_info_ptr->device_number,
                    partial_info_ptr->manufacturer_name,
                    partial_info_ptr->upnp_wrap_client_handle));
                break;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscDeviceInfoReqValidation",
                "!!!! Invalid type_of_request, [%u]",
                device_info->type_of_request));
            break;
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMS_DiscDeviceInfoReqValidation",
        "EXIT, status=[%u]", status));

    return(status);
}


/*******************************************************************************
*
*  Function Name   : Test_NAVMS_DiscDeviceListReqCBValidation()
*
*  Description     : Function to validate the testcase from the prop callback
*                    values
*
*  Parameters      : [IN] TEST_NAVMS_SESSION_PROP *test_session_prop
*
*  Returns         : STATUS -> NOT_OK / OK
*
*******************************************************************************/
static STATUS Test_NAVMS_DiscDeviceListReqCBValidation(TEST_NAVMS_SESSION_PROP *test_session_prop)
{
    STATUS                  ret_status   = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_DiscDeviceListReqCBValidation", "ENTRY"));

    if(NULL != test_session_prop)
    {
        if((test_session_prop->query_status      == f_test_navms_properties.status)&&
           (test_session_prop->discovery_handle  == f_test_navms_session_handle)   &&
           (test_session_prop->session_type      == f_test_navms_session_type)     &&
           (test_session_prop->req_count         == f_test_navms_properties_list)  &&
           (test_session_prop->session_prop_type == f_test_navms_properties.type))
        {
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscDeviceListReqCBValidation",
                "!!!!!Properties validation is failed in Callback func"));
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMS_DiscDeviceListReqCBValidation",
            "EXP VALUES ===> query_status=[%u], session_prop_type=[%u], discovery_handle=[%u], session_type=[%u], num_of_prop=[%u]",
            (USHORT)test_session_prop->query_status,
            test_session_prop->session_prop_type,
            test_session_prop->discovery_handle,
            test_session_prop->session_type,
            test_session_prop->req_count));

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMS_DiscDeviceListReqCBValidation",
            "ACT VALUES ===> query_status=[%u], session_prop_type=[%u], discovery_handle=[%u], session_type=[%u], num_of_prop=[%u]",
            f_test_navms_properties.status,
            f_test_navms_properties.type,
            f_test_navms_session_handle,
            f_test_navms_session_type,
            f_test_navms_properties_list));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "Test_NAVMS_DiscDeviceListReqCBValidation",
            "!!!!!NULL test_session_prop"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_DiscDeviceListReqCBValidation",
        "EXIT, ret_status=[%u]", ret_status));

    return(ret_status);

}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_DiscDeviceListPropValidation()
*
*  Description     : Function to validate the TC by the list property
*
*  Parameters      : [IN] NAV_SESSION_PROPERTY         *session_properties
*                    [IN] TEST_NAVMS_SESSION_PROP   *test_session_pro
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMS_DiscDeviceListPropValidation(
                                NAV_SESSION_PROPERTY *session_properties,
                                NAV_USHORT           req_count)
{
    NAV_DEVICE_LIST_REQUEST *device_info       = NULL;
    NAV_DEVICE              *complete_info_ptr = NULL;
    NAV_PARTIAL_DEVICE_INFO *partial_info_ptr  = NULL;
    STATUS                  status             = NOT_OK;
    NAV_USHORT              count              = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_DiscDeviceListPropValidation", "ENTRY"));

    do
    {
        if(NULL == session_properties)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscDeviceListPropValidation",
                "!!!! NULL session_properties"));
            break;
        }

        if(session_properties->status != NAV_QUERY_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscDeviceListPropValidation",
                "!!!! Query Status Failed, Query_status=[%u]",
                session_properties->status));
            break;
        }

        device_info = (NAV_DEVICE_LIST_REQUEST *)(session_properties->data.aggr_data.data);

        if(NULL == device_info)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscDeviceListPropValidation",
                "!!!! NULL device_info"));
            break;
        }

        if(NULL == device_info->application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscDeviceListPropValidation",
                "!!!! NULL device_info->application_mem.allocated_memory"));
            break;
        }

        /* Fun to print the session properties */
        Test_NAVMS_DiscPrintSessionProperties(device_info->type_of_request,
                                    device_info->application_mem.allocated_memory,
                                    req_count);

        if(device_info->type_of_request == NAV_DEVICE_INFO_COMPLETE)
        {
            complete_info_ptr = (NAV_DEVICE *)device_info->application_mem.allocated_memory;

            for(count = 0; count < req_count; count++)
            {
                if((!strcmp((char *)complete_info_ptr->device.manufacturer_name, (char *)TEST_NAVMS_FILTER_STRING)) &&
                   (complete_info_ptr->device_number           != 0) &&
                   (complete_info_ptr->upnp_wrap_client_handle != 0))
                {
                    status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_NAVMS_DiscDeviceListPropValidation",
                        "EXP VALUES ===> count=[%u] ==> device_number=[!0], manufacturer_name=[%s], upnp_wrap_client_handle=[!0]",
                        count, (char *)TEST_NAVMS_FILTER_STRING));

                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_NAVMS_DiscDeviceListPropValidation",
                        "ACT VALUES ===> count=[%u] ==> device_number=[%u], manufacturer_name=[%s], upnp_wrap_client_handle=[%u]",
                        count, complete_info_ptr->device_number,
                        (char *)complete_info_ptr->device.manufacturer_name,
                        complete_info_ptr->upnp_wrap_client_handle));
                    status = NOT_OK;
                    break;
                }
                complete_info_ptr++;
            }
        }
        else
        if(device_info->type_of_request == NAV_DEVICE_INFO_PARTIAL)
        {
            partial_info_ptr = (NAV_PARTIAL_DEVICE_INFO *)device_info->application_mem.allocated_memory;

            for(count = 0; count < req_count; count++)
            {
                if((!strcmp((char *)partial_info_ptr->manufacturer_name, (char *)TEST_NAVMS_FILTER_STRING)) &&
                   (partial_info_ptr->device_number           != 0) &&
                   (partial_info_ptr->upnp_wrap_client_handle != 0))
                {
                    status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_NAVMS_DiscDeviceListPropValidation",
                        "EXP VALUES ===> count=[%u] ==> device_number=[!0], manufacturer_name=[%s], upnp_wrap_client_handle=[!0]",
                        count, (char *)TEST_NAVMS_FILTER_STRING));

                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_NAVMS_DiscDeviceListPropValidation",
                        "ACT VALUES ===> count=[%u] ==> device_number=[%u], manufacturer_name=[%s], upnp_wrap_client_handle=[%u]",
                        count, partial_info_ptr->device_number,
                        (char *)partial_info_ptr->manufacturer_name,
                        partial_info_ptr->upnp_wrap_client_handle));
                    status = NOT_OK;
                    break;
                }
                partial_info_ptr++;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscDeviceListPropValidation",
                "!!!! Invalid type_of_request, [%u]",
                device_info->type_of_request));
            break;
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMS_DiscDeviceListPropValidation",
        "EXIT, status=[%u]", status));

    return(status);
}


/*******************************************************************************
*
*  Function Name   : Test_NAVMS_DiscDeviceInfoStrReqValidation()
*
*  Description     : Func to validate the TC for its UDN string
*
*  Parameters      : [IN] NAV_SESSION_PROPERTY          *session_properties,
*                    [IN] TEST_NAVMS_SESSION_PROP    *test_session_prop
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMS_DiscDeviceInfoStrReqValidation(
                                NAV_SESSION_PROPERTY *session_properties,
                                NAV_UBYTE            *udn_str)
{
    STATUS                          status             = NOT_OK;
    NAV_DEVICE_INFO_REQUEST_STRING  *device_info       = NULL;
    NAV_DEVICE                      *complete_info_ptr = NULL;
    NAV_PARTIAL_DEVICE_INFO         *partial_info_ptr  = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_DiscDeviceInfoStrReqValidation", "ENTRY"));

    do
    {
        if((NULL == session_properties) || (NULL == udn_str))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscDeviceInfoStrReqValidation",
                "!!!! NULL session_properties (or) udn_str"));
            break;
        }

        if(session_properties->status != NAV_QUERY_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscDeviceInfoStrReqValidation",
                "!!!! Query Status Failed, Query_status=[%u]",
                session_properties->status));
            break;
        }

        device_info = (NAV_DEVICE_INFO_REQUEST_STRING *)(session_properties->data.aggr_data.data);

        if(NULL == device_info)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscDeviceInfoStrReqValidation",
                "!!!! NULL device_info"));
            break;
        }

        if(NULL == device_info->application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscDeviceInfoStrReqValidation",
                "!!!! NULL device_info->application_mem.allocated_memory"));
            break;
        }

        /* Fun to print the session properties */
        Test_NAVMS_DiscPrintSessionProperties(device_info->type_of_request,
                                    device_info->application_mem.allocated_memory,
                                    1);

        if(device_info->type_of_request == NAV_DEVICE_INFO_COMPLETE)
        {
            complete_info_ptr = (NAV_DEVICE *)device_info->application_mem.allocated_memory;

            if((!strcmp((char *)complete_info_ptr->device.udn, (char *)udn_str)) &&
               (!strcmp((char *)complete_info_ptr->device.manufacturer_name, (char *)TEST_NAVMS_FILTER_STRING)) &&
               (complete_info_ptr->device_number           != 0) &&
               (complete_info_ptr->upnp_wrap_client_handle != 0))
            {
                status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMS_DiscDeviceInfoStrReqValidation",
                    "EXP VALUES ===> UDN=[%s], device_number=[!0], manufacturer_name=[%s], upnp_wrap_client_handle=[!0]",
                    (char *)udn_str, (char *)TEST_NAVMS_FILTER_STRING));

                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMS_DiscDeviceInfoStrReqValidation",
                    "ACT VALUES ===> UDN=[%s], device_number=[%u], manufacturer_name=[%s], upnp_wrap_client_handle=[%u]",
                    (char *)complete_info_ptr->device.udn,
                    complete_info_ptr->device_number,
                    (char *)complete_info_ptr->device.manufacturer_name,
                    complete_info_ptr->upnp_wrap_client_handle));
                break;

            }
        }
        else
        if(device_info->type_of_request == NAV_DEVICE_INFO_PARTIAL)
        {
            partial_info_ptr = (NAV_PARTIAL_DEVICE_INFO *)device_info->application_mem.allocated_memory;

            if((!strcmp((char *)partial_info_ptr->udn,               (char *)udn_str )) &&
               (!strcmp((char *)partial_info_ptr->manufacturer_name, (char *)TEST_NAVMS_FILTER_STRING)) &&
               (partial_info_ptr->device_number           != 0) &&
               (partial_info_ptr->upnp_wrap_client_handle != 0))
            {
                status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMS_DiscDeviceInfoStrReqValidation",
                    "EXP VALUES ===> UDN=[%s], device_number=[!0], manufacturer_name=[%s], upnp_wrap_client_handle=[!0]",
                    (char *)udn_str, (char *)TEST_NAVMS_FILTER_STRING));

                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMS_DiscDeviceInfoStrReqValidation",
                    "ACT VALUES ===> UDN=[%s], device_number=[%u], manufacturer_name=[%s], upnp_wrap_client_handle=[%u]",
                    (char *)partial_info_ptr->udn,
                    partial_info_ptr->device_number,
                    (char *)partial_info_ptr->manufacturer_name,
                    partial_info_ptr->upnp_wrap_client_handle));
                break;

            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscDeviceInfoStrReqValidation",
                "!!!! Invalid type_of_request, [%u]",
                device_info->type_of_request));
            break;
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMS_DiscDeviceInfoStrReqValidation",
        "EXIT, status=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_DiscGetDeviceInfoReqt
*
*  Description     : Function to get the session properties from the dev num
*
*  Parameters      : [IN] TEST_NAVMS_SESSION_PROP *test_session_prop
*
*  Returns         : NAV_API_STATUS -> NAV_STATUS_OK / NAV_STATUS_NOT_OK
*
*******************************************************************************/
static NAV_API_STATUS Test_NAVMS_DiscGetDeviceInfoReqt(TEST_NAVMS_SESSION_PROP * test_session_prop)
{
    STATUS                  status              = NOT_OK;
    NAV_DEVICE_INFO_REQUEST *device_info        = NULL;
    NAV_SESSION_PROPERTY    *session_properties = NULL;
    NAV_API_STATUS          navigator_status    = NAV_STATUS_NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_DiscGetDeviceInfoReqt", "ENTRY"));

    do
    {
        if(NULL == test_session_prop)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscGetDeviceInfoReqt", "!!!!!NULL test_session_prop"));
            break;
        }

        /* Func to allocate memory to get session prop */
        navigator_status = Test_NAVMS_DiscPropMemeoryAllocation(
                                                        (void *)&device_info,
                                                        &session_properties,
                                                        test_session_prop, 1);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        device_info->device_number   =  test_session_prop->dev_num;
        device_info->type_of_request =  test_session_prop->reqt_type;

        session_properties->type                    = test_session_prop->session_prop_type;
        session_properties->data.aggr_data.data     = (void *)device_info;
        session_properties->data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMS_DiscGetDeviceInfoReqt",
            "NAVIGATOR_API_GetSessionProperties() CALLED"));

        /* get the complete device info by passing all valid parameters */
        navigator_status = NAVIGATOR_API_GetSessionProperties(
                                            test_session_prop->session_type,
                                            test_session_prop->discovery_handle,
                                            session_properties,
                                            test_session_prop->num_of_propt_req,
                                            Test_NAVMS_DiscPropertiesCallBack);

        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscGetDeviceInfoReqt",
                "$$$$$ NAVIGATOR_API_GetSessionProperties --- navigator_status=[%u]",
                navigator_status));
            break;
        }

        if(test_session_prop->query_status != session_properties->status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscGetDeviceInfoReqt",
                "$$$$$ query_status --- Exp_QueryStatus=[%u], Act_QueryStatus=[%u]",
                test_session_prop->query_status, session_properties->status));
            navigator_status = NAV_STATUS_NOT_OK;
            break;
        }

        if(session_properties->status == NAV_QUERY_STATUS_OK)
        {
            /* Func to validate the TC */
            status = Test_NAVMS_DiscDeviceInfoReqValidation(
                                                session_properties,
                                                test_session_prop->dev_num);
            if(OK != status)
            {
                navigator_status = NAV_STATUS_NOT_OK;
                break;
            }
        }

    }while(0);

    /* Free the allocated memory */
    Test_NAVMS_DiscPropMemoryFree(device_info, session_properties);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMS_DiscGetDeviceInfoReqt", "EXIT, navigator_status=[%u]",
        navigator_status));

    return(navigator_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_DiscGetDeviceListReqt()
*
*  Description     : Function to get session properties for the list of devices
*
*  Parameters      : [IN] TEST_NAVMS_SESSION_PROP *test_session_prop
*
*  Returns         : NAV_API_STATUS -> NAV_STATUS_OK / NAV_STATUS_NOT_OK
*
*******************************************************************************/
static NAV_API_STATUS Test_NAVMS_DiscGetDeviceListReqt(TEST_NAVMS_SESSION_PROP * test_session_prop)
{
    STATUS                  status              = NOT_OK;
    NAV_API_STATUS          navigator_status    = NAV_STATUS_NOT_OK;
    NAV_DEVICE_LIST_REQUEST *device_info        = NULL;
    NAV_SESSION_PROPERTY    *session_properties = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_DiscGetDeviceListReqt", "ENTRY"));

    do
    {
        if(NULL == test_session_prop)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscGetDeviceListReqt",
                "!!!!!NULL test_session_prop"));
            break;
        }

        /* Func to allocate memory to get session prop */
        navigator_status = Test_NAVMS_DiscPropMemeoryAllocation(
                                                (void *)&device_info,
                                                &session_properties,
                                                test_session_prop,
                                                test_session_prop->req_count);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        device_info->starting_index  = test_session_prop->start_indx;
        device_info->requested_count = test_session_prop->req_count;
        device_info->type_of_request = test_session_prop->reqt_type;

        session_properties->type                    = test_session_prop->session_prop_type;
        session_properties->data.aggr_data.data     = (void *)device_info;
        session_properties->data.aggr_data.data_len = sizeof(NAV_DEVICE_LIST_REQUEST);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMS_DiscGetDeviceListReqt",
            "NAVIGATOR_API_GetSessionProperties() CALLED"));

        /* get the complete device info by passing all valid parameters */
        navigator_status = NAVIGATOR_API_GetSessionProperties(
                                          test_session_prop->session_type,
                                          test_session_prop->discovery_handle,
                                          session_properties,
                                          test_session_prop->num_of_propt_req,
                                          Test_NAVMS_DiscPropertiesCallBack);

        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscGetDeviceListReqt",
                "$$$$$ NAVIGATOR_API_GetSessionProperties---Doesnt return NAV_QUERY_STATUS_ASYNC, navigator_status=[%u]",
                navigator_status));
            break;
        }

        CoreDroidSemPend(TEST_NAVMS_DELAY_IN_TICKS);
        OSTimeDly(50);

        if(test_session_prop->query_status != session_properties->status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscGetDeviceListReqt",
                "$$$$$ Query_status FAILED --- Exp_QueryStatus=[%u], Act_QueryStatus=[%u]",
                test_session_prop->query_status, session_properties->status));
            navigator_status = NAV_STATUS_NOT_OK;
            break;
        }

        if(session_properties->status == NAV_QUERY_STATUS_OK)
        {
            /* Function to validate the TC by the list property */
            status = Test_NAVMS_DiscDeviceListPropValidation(
                                            session_properties,
                                            f_test_navms_properties_list);
            if(OK != status)
            {
                navigator_status = NAV_STATUS_NOT_OK;
                break;
            }

            /* Function to validate the TC by the list property from the Callback */
            status = Test_NAVMS_DiscDeviceListPropValidation(
                                            &f_test_navms_properties,
                                            f_test_navms_properties_list);
            if(OK != status)
            {
                navigator_status = NAV_STATUS_NOT_OK;
                break;
            }
        }

        navigator_status = NAV_STATUS_OK;

    }while(0);

    /* Free the allocated memory */
    Test_NAVMS_DiscPropMemoryFree(device_info, session_properties);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMS_DiscGetDeviceListReqt", "EXIT, navigator_status=[%u]",
        navigator_status));

    return(navigator_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_DiscGetDeviceInfoReqtStr()
*
*  Description     : Function to get the session properties from the dev UDN str
*
*  Parameters      : [IN] TEST_NAVMS_SESSION_PROP *test_session_prop
*
*  Returns         : NAV_API_STATUS -> NAV_STATUS_OK / NAV_STATUS_NOT_OK
*
*******************************************************************************/
static NAV_API_STATUS Test_NAVMS_DiscGetDeviceInfoReqtStr(TEST_NAVMS_SESSION_PROP * test_session_prop)
{
    STATUS                         status              = NOT_OK;
    NAV_API_STATUS                 navigator_status    = NAV_STATUS_NOT_OK;
    NAV_DEVICE_INFO_REQUEST_STRING *device_info        = NULL;
    NAV_SESSION_PROPERTY           *session_properties = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_DiscGetDeviceInfoReqtStr", "ENTRY"));

    do
    {
        if(NULL == test_session_prop)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscGetDeviceInfoReqtStr",
                "!!!!!NULL test_session_prop"));
            break;
        }

        /* Func to allocate memory to get session prop */
        navigator_status = Test_NAVMS_DiscPropMemeoryAllocation((void *)&device_info, &session_properties, test_session_prop, 1);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        memcpy(device_info->device_string, test_session_prop->udn_str, sizeof(test_session_prop->udn_str));
        device_info->type_of_request =  test_session_prop->reqt_type;

        session_properties->type                    = test_session_prop->session_prop_type;
        session_properties->data.aggr_data.data     = (void *)device_info;
        session_properties->data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST_STRING);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscGetDeviceInfoReqtStr",
                "NAVIGATOR_API_GetSessionProperties() CALLED"));

        /* get the complete device info by passing all valid parameters */
        navigator_status = NAVIGATOR_API_GetSessionProperties(
                                      test_session_prop->session_type,
                                      test_session_prop->discovery_handle,
                                      session_properties,
                                      test_session_prop->num_of_propt_req,
                                      Test_NAVMS_DiscPropertiesCallBack);

        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscGetDeviceInfoReqtStr",
                "$$$$$ NAVIGATOR_API_GetSessionProperties --- navigator_status=[%u]",
                navigator_status));
            break;
        }

        if(test_session_prop->query_status != session_properties->status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscGetDeviceInfoReqtStr",
                "!!!!! query_status Failed --- Exp_QueryStatus=[%u], Act_QueryStatus=[%u]",
                test_session_prop->query_status, session_properties->status));
            navigator_status = NAV_STATUS_NOT_OK;
            break;
        }

        if(test_session_prop->query_status == NAV_QUERY_STATUS_OK)
        {
            /* Func to validate the TC for its UDN string */
            status = Test_NAVMS_DiscDeviceInfoStrReqValidation(
                                                    session_properties,
                                                    test_session_prop->udn_str);
            if(OK != status)
            {
                navigator_status = NAV_STATUS_NOT_OK;
                break;
            }
        }

    }while(0);

    /* free the allocated memory */
    Test_NAVMS_DiscPropMemoryFree(device_info,session_properties);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMS_DiscGetDeviceInfoReqtStr", "EXIT, navigator_status=[%u]",
        navigator_status));

    return(navigator_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_DiscoverMediashareServers()
*
*  Description     : Function to get the session properties from the dev UDN str
*
*  Parameters      : [IN] NAV_OPERATION_HANDLE     *discovery_handle,
*                    [IN] PARAMBAG_PARAMETER_BAG   *param_bag
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMS_DiscoverMediashareServers(
                                     NAV_OPERATION_HANDLE   *discovery_handle,
                                     PARAMBAG_PARAMETER_BAG *param_bag)
{
    STATUS                 status            = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status   = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_DiscoverMediashareServers", "ENTRY"));

    do
    {
        if(NULL == discovery_handle)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscoverMediashareServers",
                "!!!!!NULL discovery_handle"));
            break;
        }

        /* To create the parameter bag & set the default values for discovery */
        parambag_status = Test_NAVMS_DiscSetParambagValues(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "Test_NAVMS_DiscoverMediashareServers",
            "<<<<<<<DEVICE DISCOVERY STARTED>>>>>>> --- NAVIGATOR_API_DeviceDiscoveryStart()"));

        /* API to start the MS device discovery */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                        discovery_handle,
                                        *param_bag,
                                        Test_NAVMS_DeviceDiscoveryCallBack);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscoverMediashareServers",
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart--FAILED, navigator_status:[%u]",
                navigator_status));
            break;
        }

        /* Delay to get the server lists */
        OSTimeDly(TEST_NAVMS_DELAY_IN_TICKS);

        /* break from the loop if doesn't get the server enabled CB */
        if(f_test_navms_device_count == 0)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscoverMediashareServers",
                "!!!!!NO DEVICES DISCOVERED, f_test_device_count=[%u]",
                f_test_navms_device_count));
            break;
        }

        status = OK;

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMS_DiscoverMediashareServers", "EXIT, status=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMS_DiscGetSystemUDNStr()
*
*  Description     : Function to discover the devices & to get the UDN string
*                    of the device
*
*  Parameters      : [OUT] NAV_OPERATION_HANDLE     *discovery_handle,
*                    [OUT] NAV_UBYTE                *udn_str,
*                    [OUT] PARAMBAG_PARAMETER_BAG   *param_bag
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMS_DiscGetSystemUDNStr(
                                    NAV_OPERATION_HANDLE   * discovery_handle,
                                    NAV_UBYTE              * udn_str,
                                    PARAMBAG_PARAMETER_BAG * param_bag)
{
    STATUS                      ret_status          = NOT_OK;
    STATUS                      status              = NOT_OK;
    NAV_API_STATUS              navigator_status    = NAV_STATUS_NOT_OK;
    USHORT                      count               = 0;
    TEST_NAVMS_SESSION_PROP  test_session_prop   = {0};
    NAV_PARTIAL_DEVICE_INFO     *partial_info_ptr   = NULL;
    NAV_DEVICE_INFO_REQUEST     *device_info        = NULL;
    NAV_SESSION_PROPERTY        *session_properties = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_DiscGetSystemUDNStr", "ENTRY"));

    do
    {
        if(udn_str == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscGetSystemUDNStr", "!!!!!! Null udn_str"));
            break;
        }

        /* Func to discover the MS servers */
        status = Test_NAVMS_DiscoverMediashareServers(discovery_handle,
                                                    param_bag);
        if(OK != status)
        {
            break;
        }

        test_session_prop.reqt_type         = NAV_DEVICE_INFO_PARTIAL;
        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
        test_session_prop.discovery_handle  = *discovery_handle;
        test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.num_of_propt_req  = 1;
        test_session_prop.query_status      = NAV_QUERY_STATUS_NOT_OK;
        test_session_prop.dev_num           = f_test_navms_device_num[count];

        /* Func to allocate memory to get session prop */
        navigator_status = Test_NAVMS_DiscPropMemeoryAllocation(
                                                (void *)&device_info,
                                                &session_properties,
                                                &test_session_prop, 1);
        if(NAV_STATUS_OK != navigator_status)
        {
           break;
        }

        device_info->device_number   =  f_test_navms_device_num[count];
        device_info->type_of_request =  NAV_DEVICE_INFO_PARTIAL;

        session_properties->type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
        session_properties->data.aggr_data.data     = (void *)device_info;
        session_properties->data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
           "Test_NAVMS_DiscGetSystemUDNStr",
           "NAVIGATOR_API_GetSessionProperties() Called to get the UDN Str"));

        /* get the complete device info by passing all valid parameters */
        navigator_status = NAVIGATOR_API_GetSessionProperties(
                                         NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                         *discovery_handle,
                                         session_properties,
                                         1,
                                         Test_NAVMS_DiscPropertiesCallBack);
        if((NAV_STATUS_OK != navigator_status) ||
           (NAV_QUERY_STATUS_OK != session_properties->status))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscGetSystemUDNStr",
                "!!!!!!NAVIGATOR_API_GetSessionProperties Failed, navigator_status=[%u], Query_status=[%u]",
                navigator_status, session_properties->status));
            break;
        }

        device_info = (NAV_DEVICE_INFO_REQUEST *)(session_properties->data.aggr_data.data);
        partial_info_ptr = device_info->application_mem.allocated_memory;

        f_test_navms_properties_list = 0;
        strcpy((char *)udn_str, (char *)partial_info_ptr->udn);

		DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
           "Test_NAVMS_DiscGetSystemUDNStr",
           "<<<<<< Udn_String : %s >>>>>>>", udn_str));

        ret_status = OK;

    }while(0);

    /* Free the allocated memory */
    Test_NAVMS_DiscPropMemoryFree(device_info, session_properties);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMS_DiscGetSystemUDNStr",
        "EXIT, ret_status=[%u]", ret_status));

    return(ret_status);
}


/* GLOBAL FUNCTION IMPLEMENTATIONS */
/*******************************************************************************
*
*  Function Name   : Test_NAVMS_DiscoveryGetPartialDeviceInfo()
*
*  Description     : Global func to discover the Meadishare devices & to get the
*                    Partial device information of a particular device
*
*  Parameters      : [OUT] NAV_OPERATION_HANDLE     *discovery_handle,
*                    [IN]  NAV_USHORT               *friendly_name,
*                    [OUT] NAV_PARTIAL_DEVICE_INFO  *partial_device_info
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
STATUS Test_NAVMS_DiscoveryGetPartialDeviceInfo(
                                NAV_OPERATION_HANDLE    *discovery_handle,
                                NAV_USHORT              *friendly_name,
                                NAV_PARTIAL_DEVICE_INFO *partial_device_info)
{
    STATUS                      status            = NOT_OK;
    STATUS                      ret_status        = NOT_OK;
    NAV_API_STATUS              navigator_status  = NAV_STATUS_NOT_OK;
    NAV_DEVICE_LIST_REQUEST     device_info       = {0};
    NAV_DEVICE_LIST_REQUEST     *tmp_dev_info     = NULL;
    NAV_PARTIAL_DEVICE_INFO     *tmp_ptr          = NULL;
    NAV_UBYTE                   count             = 0;
    PARAMBAG_PARAMETER_BAG      param_bag         = PARAMBAG_INVALID_HANDLE;
    NAV_SESSION_PROPERTY        session_properties;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMS_DiscoveryGetPartialDeviceInfo", "ENTRY"));

    do
    {
        if((NULL == friendly_name)     ||
           (NULL == partial_device_info))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscoveryGetPartialDeviceInfo",
                "!!!!!NULL parameter"));
            break;
        }

        /* 
         *  This below check will be useful when run all navigator testcases together
         *  (NAVMS_Discovery, NAVMS_Browsing and NAVMS_Search)
         *  
         */
        if(f_test_navms_handle != NAV_INVALID_HANDLE)
        {
            *discovery_handle = f_test_navms_handle;
            memcpy(partial_device_info, &f_test_navms_partial_info, sizeof(NAV_PARTIAL_DEVICE_INFO));
            ret_status = OK;
            break;
        }

        /* Func to discover the Mediashare servers */
        status = Test_NAVMS_DiscoverMediashareServers(discovery_handle, &param_bag);
        if(OK != status)
        {
            break;
        }

        f_test_navms_handle = *discovery_handle;

        device_info.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO) * f_test_navms_device_count);
        if(NULL == device_info.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscoveryGetPartialDeviceInfo",
                "!!!!!MEMORY ALLOCATION FAILED---(list_req_ptr->application_mem.allocated_memory)"));
            break;
        }
        memset((device_info.application_mem).allocated_memory, 0x00, sizeof(NAV_PARTIAL_DEVICE_INFO) * f_test_navms_device_count);

        device_info.starting_index  = 0;
        device_info.requested_count = f_test_navms_device_count;
        device_info.type_of_request = NAV_DEVICE_INFO_PARTIAL;
        device_info.application_mem.allocate_size = (sizeof(NAV_PARTIAL_DEVICE_INFO) * f_test_navms_device_count);

        session_properties.type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        session_properties.data.aggr_data.data     = (void *)&device_info;
        session_properties.data.aggr_data.data_len = sizeof(NAV_DEVICE_LIST_REQUEST);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMS_DiscoveryGetPartialDeviceInfo",
            "NAVIGATOR_API_GetSessionProperties() CALLED"));

        /* get the complete device info by passing all valid parameters */
        navigator_status = NAVIGATOR_API_GetSessionProperties(
                                      NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                      *discovery_handle,
                                      &session_properties,
                                      1,
                                      Test_NAVMS_DiscPropertiesCallBack);

        CoreDroidSemPend(TEST_NAVMS_DELAY_IN_TICKS);
        OSTimeDly(50);

        if((NAV_STATUS_ASYNC    != navigator_status)          ||
           (NAV_QUERY_STATUS_OK != session_properties.status) ||
           (0                   == f_test_navms_properties_list))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscoveryGetPartialDeviceInfo",
                "$$$$$ NAVIGATOR_API_GetSessionProperties --- navigator_status=[%u], session_properties.status=[%u], prop_list=[%u]",
                navigator_status, session_properties.status, f_test_navms_properties_list));
            break;
        }

        tmp_dev_info = (NAV_DEVICE_LIST_REQUEST *)(session_properties.data.aggr_data.data);
        tmp_ptr  = (NAV_PARTIAL_DEVICE_INFO *)tmp_dev_info->application_mem.allocated_memory;

        for(count = 0; count < f_test_navms_properties_list; count++)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscoveryGetPartialDeviceInfo",
                "FRIENDLY-NAME==> Actual=[%s], Exp=[%s]",
                tmp_ptr->friendly_name, friendly_name));

            if(!strcmp((char *)tmp_ptr->friendly_name, (char *)friendly_name))
            {
                memcpy(partial_device_info, tmp_ptr, sizeof(NAV_PARTIAL_DEVICE_INFO));
                memcpy(&f_test_navms_partial_info, tmp_ptr, sizeof(NAV_PARTIAL_DEVICE_INFO));
                
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_NAVMS_DiscoveryGetPartialDeviceInfo",
                    "<<<REQUIRED DEVICE FOUND>>>"));

                ret_status = OK;
                break;
            }
            tmp_ptr++;
        }

        if(OK != ret_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMS_DiscoveryGetPartialDeviceInfo",
                "!!!!! Required device not present"));
        }

    }while(0);

    f_test_navms_device_count = 0;

    if(NULL != device_info.application_mem.allocated_memory)
    {
        NAV_PORT_free(device_info.application_mem.allocated_memory);
    }

    /* To destory the parambag */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, NAV_INVALID_HANDLE))
    {
        ret_status = NOT_OK;
    }

    if(OK != ret_status)
    {
        f_test_navms_handle = NAV_INVALID_HANDLE;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMS_DiscoveryGetPartialDeviceInfo",
        "EXIT, ret_status=[%u]", ret_status));

    return(ret_status);
}



            /*******************************************************************
            *               Mediashare - DEVICE DISCOVERY Testcases
            *******************************************************************/


/*******************************************************************************
*
*  Function Name   : NAVMS_001_DiscoverMediashareServers
*
*  Description     : Testcase to discover the Mediashare devices
*
*                  [Steps]:
*                    1)Initialise global/static variables to the default values
*                      before TC start
*                    2)Discover the Mediashare servers & get the parambag & discovery
*                      handles using Test_NAVMS_DiscoverMediashareServers()
*                    3)Validate the testcases using the func
*                      Test_NAVMS_DeviceDiscoveryValidation()
*                    4)Destroy the parambag & stop the discovery using
*                      Test_NAVMS_DiscDestoryHandles()
*
*                  [PASS Criteria] : All steps shall return the positive status
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_001_DiscoverMediashareServers()
{
    STATUS                 ret_status        = NOT_OK;
    STATUS                 status            = NOT_OK;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag         = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE   discovery_handle  = NAV_INVALID_HANDLE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_001_DiscoverMediashareServers", "ENTRY"));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* Func to discover the Mediashare servers */
        status = Test_NAVMS_DiscoverMediashareServers(&discovery_handle,
                                                      &param_bag);
        if(OK != status)
        {
            break;
        }

        /* Function to validate the testcase */
        navigator_status = Test_NAVMS_DeviceDiscoveryValidation(
                                                    &discovery_handle,
                                                    NAV_DEV_ADDED_COMPATIBLE,
                                                    NAV_API_TYPE_DISCOVERY, 1);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        ret_status = OK;

    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_002_DiscGetDeviceInfoReq
*
*  Description     : Testcase to get the device information (Partial & Complete)
*                    from the device number to the all devices discovered
*
*                  [Steps]:
*                    1)Initialise global/static variables to the default values
*                      before TC start
*                    2)Discover the Mediashare servers & get the parambag & discovetry
*                      handles using Test_NAVMS_DiscoverMediashareServers()
*                    3)Get the session properties by passing the dev num using
*                      Test_NAVMS_DiscGetDeviceInfoReqt()
*                    4)Destroy the parambag & stop the discovery using
*                      Test_NAVMS_DiscDestoryHandles()
*
*                  [PASS Criteria] :
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_002_DiscGetDeviceInfoReq(ULONG testcase_id)
{
    STATUS                      ret_status        = NOT_OK;
    STATUS                      status            = NOT_OK;
    NAV_API_STATUS              navigator_status  = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle  = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag         = PARAMBAG_INVALID_HANDLE;
    USHORT                      count             = 0;
    TEST_NAVMS_SESSION_PROP     session_prop      = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_002_DiscGetDeviceInfoReq",
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* Func to discover the Mediashare servers */
        status = Test_NAVMS_DiscoverMediashareServers(&discovery_handle,
                                                      &param_bag);
        if(OK != status)
        {
            break;
        }

        if(NAVMS_TESTCASE_002 == testcase_id)
        {
            session_prop.reqt_type = NAV_DEVICE_INFO_PARTIAL;
        }

        if(NAVMS_TESTCASE_003 == testcase_id)
        {
            session_prop.reqt_type = NAV_DEVICE_INFO_COMPLETE;
        }

        session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
        session_prop.discovery_handle  = discovery_handle;
        session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        session_prop.num_of_propt_req  = 1;
        session_prop.query_status      = NAV_QUERY_STATUS_OK;

        for(count = 0; count < f_test_navms_device_count; count++)
        {
            session_prop.dev_num = f_test_navms_device_num[count];

            /* Function to get the session properties from the dev num */
            navigator_status = Test_NAVMS_DiscGetDeviceInfoReqt(&session_prop);
            if(NAV_STATUS_OK != navigator_status)
            {
                ret_status = NOT_OK;
                break;
            }

            ret_status = OK;
            f_test_navms_properties_list = 0;
        }

    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_004_DiscGetDeviceInfoReqStr
*
*  Description     : Testcase to get the device information (Partial & Complete)
*                    from the device string(UDN str)
*
*                  [Steps]:
*                    1)Initialise global/static variables to the default values
*                      before TC start
*                    2)Discover the Mediashare servers & get the parambag & discovetry
*                      handles using Test_NAVMS_DiscGetSystemUDNStr()
*                    3)Get the session properties by passing the dev UDN using
*                      Test_NAVMS_DiscGetDeviceInfoReqtStr()
*                    4)Destroy the parambag & stop the discovery using
*                      Test_NAVMS_DiscDestoryHandles()
*
*                  [PASS Criteria] :
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_004_DiscGetDeviceInfoReqStr(ULONG testcase_id)
{
    STATUS                      ret_status          = NOT_OK;
    STATUS                      status              = NOT_OK;
    NAV_API_STATUS              navigator_status    = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle    = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag           = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMS_SESSION_PROP     test_session_prop   = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_004_DiscGetDeviceInfoReqStr",
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* Func to discover the Mediashare servers & to get the UDN str of the dev */
        status = Test_NAVMS_DiscGetSystemUDNStr(&discovery_handle,
                                                   (UBYTE *)test_session_prop.udn_str,
                                                   &param_bag);
        if(OK != status)
        {
            break;
        }

        if(NAVMS_TESTCASE_004 == testcase_id)
        {
            test_session_prop.reqt_type = NAV_DEVICE_INFO_PARTIAL;
        }

        if(NAVMS_TESTCASE_005 == testcase_id)
        {
            test_session_prop.reqt_type = NAV_DEVICE_INFO_COMPLETE;
        }

        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING;
        test_session_prop.discovery_handle  = discovery_handle;
        test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.num_of_propt_req  = 1;
        test_session_prop.query_status      = NAV_QUERY_STATUS_OK;

        /* Function to get the session properties from the dev UDN str */
        navigator_status = Test_NAVMS_DiscGetDeviceInfoReqtStr(&test_session_prop);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        ret_status = OK;

    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_006_DiscGetDeviceListReq
*
*  Description     : Testcase to get the device information (Partial & Complete)
*                    for the list of devices
*
*                  [Steps]:
*                    1)Initialise global/static variables to the default values
*                      before TC start
*                    2)Discover the Mediashare servers & get the parambag & discovetry
*                      handles using Test_NAVMS_DiscoverMediashareServers()
*                    3)Get the session properties for the list of devices using
*                      Test_NAVMS_DiscGetDeviceListReqt()
*                    4)Destroy the parambag & stop the discovery using
*                      Test_NAVMS_DiscDestoryHandles()
*
*                  [PASS Criteria] :
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_006_DiscGetDeviceListReq(ULONG testcase_id)
{
    STATUS                      ret_status        = NOT_OK;
    STATUS                      status            = NOT_OK;
    NAV_API_STATUS              navigator_status  = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle  = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag         = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMS_SESSION_PROP     test_session_prop = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_006_DiscGetDeviceListReq",
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* Func to discover the Mediashare servers */
        status = Test_NAVMS_DiscoverMediashareServers(&discovery_handle,
                                                    &param_bag);
        if(OK != status)
        {
            break;
        }

        if(NAVMS_TESTCASE_006 == testcase_id)
        {
            test_session_prop.reqt_type = NAV_DEVICE_INFO_PARTIAL;
        }

        if(NAVMS_TESTCASE_007 == testcase_id)
        {
            test_session_prop.reqt_type = NAV_DEVICE_INFO_COMPLETE;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "NAVMS_006_DiscGetDeviceListReq",
            "No of devices adding, f_test_navms_device_count=[%u]",
            f_test_navms_device_count));

        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        test_session_prop.discovery_handle  = discovery_handle;
        test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.num_of_propt_req  = 1;
        test_session_prop.start_indx        = 0;
        test_session_prop.req_count         = f_test_navms_device_count;
        test_session_prop.query_status      = NAV_QUERY_STATUS_OK;

        /* Function to get the session properties for the list of devices */
        navigator_status = Test_NAVMS_DiscGetDeviceListReqt(&test_session_prop);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        /* Function to validate the testcase */
        ret_status = Test_NAVMS_DiscDeviceListReqCBValidation(&test_session_prop);

    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_008_DiscGetAllRequestProp
*
*  Description     : Testcase to get the properties of the device for the all
*                    session types
*
*                  [Steps]:
*                    1)Initialise global/static variables to the default values
*                      before TC start
*                    2)discover the Mediashare servers & to get the UDN str of the dev
*                      using Test_NAVMS_DiscoverMediashareServers()
*                    3)Get the session properties for all session prop types
*                      using NAVIGATOR_API_GetSessionProperties()
*                    4)Destroy the parambag & stop the discovery using
*                      Test_NAVMS_DiscDestoryHandles()
*
*                  [PASS Criteria] :
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_008_DiscGetAllRequestProp()
#if 1 
{
    STATUS                          status                  = NOT_OK;
    STATUS                          ret_status              = NOT_OK;
    NAV_API_STATUS                  navigator_status        = NAV_STATUS_NOT_OK;
    NAV_DEVICE_INFO_REQUEST         device_info             = {0};
    NAV_DEVICE_INFO_REQUEST_STRING  device_infoStr          = {{0}};
    NAV_OPERATION_HANDLE            discovery_handle        = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG          param_bag               = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMS_SESSION_PROP         test_session_prop       = {0};
    NAV_SESSION_PROPERTY            session_properties[2];

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_008_DiscGetAllRequestProp", "ENTRY"));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* Func to discover the Mediashare servers & to get the UDN str of the dev */
        status = Test_NAVMS_DiscGetSystemUDNStr(&discovery_handle,
                                                   (UBYTE *)test_session_prop.udn_str,
                                                   &param_bag);
        if(OK != status)
        {
            break;
        }

        device_info.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        device_infoStr.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        if((NULL == device_info.application_mem.allocated_memory) ||
           (NULL == device_infoStr.application_mem.allocated_memory))
        {
            break;
        }

        memset(device_info.application_mem.allocated_memory, 0x00, (sizeof(NAV_PARTIAL_DEVICE_INFO)));
        memset(device_infoStr.application_mem.allocated_memory, 0x00, (sizeof(NAV_PARTIAL_DEVICE_INFO)));

        device_info.device_number   =  f_test_navms_device_num[0];
        device_info.type_of_request =  NAV_DEVICE_INFO_PARTIAL;
		device_info.application_mem.allocate_size = (sizeof(NAV_PARTIAL_DEVICE_INFO));

        strcpy((char *)device_infoStr.device_string, (char *)test_session_prop.udn_str);
        device_infoStr.type_of_request = NAV_DEVICE_INFO_PARTIAL;
		device_infoStr.application_mem.allocate_size = (sizeof(NAV_PARTIAL_DEVICE_INFO));

        session_properties[0].type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
        session_properties[0].data.aggr_data.data     = (void *)&device_info;
        session_properties[0].data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST);

        session_properties[1].type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING;
        session_properties[1].data.aggr_data.data     = (void *)&device_infoStr;
        session_properties[1].data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST_STRING);

		test_session_prop.discovery_handle  = discovery_handle;
        test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.req_count         = f_test_navms_device_count;
        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        test_session_prop.dev_num           = f_test_navms_device_num[0];
        test_session_prop.query_status      = NAV_QUERY_STATUS_OK;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_008_DiscGetAllRequestProp",
            "NAVIGATOR_API_GetSessionProperties() CALLED, discovery_handle=[%u]",
            discovery_handle));

        /* get the complete device info by passing all valid parameters */
        navigator_status = NAVIGATOR_API_GetSessionProperties(
                                      NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                      discovery_handle,
                                      session_properties, 2,
                                      Test_NAVMS_DiscPropertiesCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_008_DiscGetAllRequestProp",
                "!!!!!NAVIGATOR_API_GetSessionProperties---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        CoreDroidSemPend(TEST_NAVMS_DELAY_IN_TICKS);
        OSTimeDly(50);

        /* Function to validate the testcase from the session props */
        ret_status = Test_NAVMS_DiscDeviceInfoReqValidation(&session_properties[0], f_test_navms_device_num[0]);
        if(OK != ret_status)
        {
            break;
        }

        /* Func to validate the TC for its UDN string */
        ret_status = Test_NAVMS_DiscDeviceInfoStrReqValidation(&session_properties[1], test_session_prop.udn_str);

    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != device_info.application_mem.allocated_memory)
    {
        NAV_PORT_free(device_info.application_mem.allocated_memory);
    }

    if(NULL != device_infoStr.application_mem.allocated_memory)
    {
        NAV_PORT_free(device_infoStr.application_mem.allocated_memory);
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}
#else
{
    STATUS                          status                  = NOT_OK;
    STATUS                          ret_status              = NOT_OK;
    NAV_API_STATUS                  navigator_status        = NAV_STATUS_NOT_OK;
    NAV_DEVICE_LIST_REQUEST         device_list             = {0};
    NAV_DEVICE_INFO_REQUEST         device_info             = {0};
    NAV_DEVICE_INFO_REQUEST_STRING  device_infoStr          = {{0}};
    NAV_OPERATION_HANDLE            discovery_handle        = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG          param_bag               = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMS_SESSION_PROP         test_session_prop       = {0};
    NAV_SESSION_PROPERTY            session_properties[3];

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_008_DiscGetAllRequestProp", "ENTRY"));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* Func to discover the Mediashare servers & to get the UDN str of the dev */
        status = Test_NAVMS_DiscGetSystemUDNStr(&discovery_handle,
                                                   (UBYTE *)test_session_prop.udn_str,
                                                   &param_bag);
        if(OK != status)
        {
            break;
        }

        device_list.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO) * f_test_navms_device_count);
        device_info.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        device_infoStr.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        if((NULL == device_list.application_mem.allocated_memory) ||
           (NULL == device_info.application_mem.allocated_memory) ||
           (NULL == device_infoStr.application_mem.allocated_memory))
        {
            break;
        }

		memset(device_info.application_mem.allocated_memory, 0x00, (sizeof(NAV_PARTIAL_DEVICE_INFO)));
        memset(device_infoStr.application_mem.allocated_memory, 0x00, (sizeof(NAV_PARTIAL_DEVICE_INFO)));
		memset(device_list.application_mem.allocated_memory, 0x00, (sizeof(NAV_PARTIAL_DEVICE_INFO) * f_test_navms_device_count));	

        device_list.starting_index  = 0;
        device_list.requested_count = f_test_navms_device_count;
        device_list.type_of_request = NAV_DEVICE_INFO_PARTIAL;
		device_list.application_mem.allocate_size = (sizeof(NAV_PARTIAL_DEVICE_INFO) * f_test_navms_device_count);

		device_info.device_number   = f_test_navms_device_num[0];
        device_info.type_of_request = NAV_DEVICE_INFO_PARTIAL;
		device_info.application_mem.allocate_size = (sizeof(NAV_PARTIAL_DEVICE_INFO));

        strcpy((char *)device_infoStr.device_string, (char *)test_session_prop.udn_str);
        device_infoStr.type_of_request = NAV_DEVICE_INFO_PARTIAL;
		device_infoStr.application_mem.allocate_size = (sizeof(NAV_PARTIAL_DEVICE_INFO));

        session_properties[0].type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        session_properties[0].data.aggr_data.data     = (void *)&device_list;
        session_properties[0].data.aggr_data.data_len = sizeof(NAV_DEVICE_LIST_REQUEST);

        session_properties[1].type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
        session_properties[1].data.aggr_data.data     = (void *)&device_info;
        session_properties[1].data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST);

        session_properties[2].type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING;
        session_properties[2].data.aggr_data.data     = (void *)&device_infoStr;
        session_properties[2].data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST_STRING);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_008_DiscGetAllRequestProp",
            "NAVIGATOR_API_GetSessionProperties() CALLED, discovery_handle=[%u]",
            discovery_handle));

        /* get the complete device info by passing all valid parameters */
        navigator_status = NAVIGATOR_API_GetSessionProperties(
                                      NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                      discovery_handle,
                                      session_properties, 3,
                                      Test_NAVMS_DiscPropertiesCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_008_DiscGetAllRequestProp",
                "!!!!!NAVIGATOR_API_GetSessionProperties---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        CoreDroidSemPend(TEST_NAVMS_DELAY_IN_TICKS);
        OSTimeDly(50);

        test_session_prop.discovery_handle  = discovery_handle;
        test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.req_count         = f_test_navms_device_count;
        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        test_session_prop.dev_num           = f_test_navms_device_num[0];
        test_session_prop.query_status      = NAV_QUERY_STATUS_OK;

        /* Function to validate the testcase from the prop callback values */
        ret_status = Test_NAVMS_DiscDeviceListReqCBValidation(&test_session_prop);
        if(OK != ret_status)
        {
            break;
        }

        /* Function to validate the TC by the list property */
        ret_status = Test_NAVMS_DiscDeviceListPropValidation(&session_properties[0], f_test_navms_device_count);
        if(OK != ret_status)
        {
            break;
        }

        /* Function to validate the TC by the list property from the callback */
        ret_status = Test_NAVMS_DiscDeviceListPropValidation(&f_test_navms_properties, f_test_navms_device_count);
        if(OK != ret_status)
        {
            break;
        }

        /* Function to validate the testcase from the session props */
        ret_status = Test_NAVMS_DiscDeviceInfoReqValidation(&session_properties[1], f_test_navms_device_num[0]);
        if(OK != ret_status)
        {
            break;
        }

        /* Func to validate the TC for its UDN string */
        ret_status = Test_NAVMS_DiscDeviceInfoStrReqValidation(&session_properties[2], test_session_prop.udn_str);

    }while(0);

    if(NULL != device_list.application_mem.allocated_memory)
    {
        NAV_PORT_free(device_list.application_mem.allocated_memory);
    }

    if(NULL != device_info.application_mem.allocated_memory)
    {
        NAV_PORT_free(device_info.application_mem.allocated_memory);
    }

    if(NULL != device_infoStr.application_mem.allocated_memory)
    {
        NAV_PORT_free(device_infoStr.application_mem.allocated_memory);
    }

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}
#endif

/*******************************************************************************
*
*  Function Name   : NAVMS_009_DiscGetAllPropsFromSameHandle()
*
*  Description     : Testcase to get the session properties for all session types
*                    & for all request types
*
*                  [Steps]:
*                    1)Initialise global/static variables to the default values
*                      before TC start
*                    2)Discover the Mediashare servers & get the parambag & discovetry
*                      handles using Test_NAVMS_DiscGetSystemUDNStr()
*                    3)Get botgh partial & complete session properties for all
*                       request types by the same discovery handle using the
*                       below funcs
*                       a) Test_NAVMS_DiscGetDeviceInfoReqt()
*                       b) Test_NAVMS_DiscGetDeviceInfoReqtStr()
*                       c) Test_NAVMS_DiscGetDeviceListReqt()
*                    4)Destroy the parambag & stop the discovery using
*                      Test_NAVMS_DiscDestoryHandles()
*
*                  [PASS Criteria] :
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_009_DiscGetAllPropsFromSameHandle()
{
    STATUS                      ret_status              = NOT_OK;
    STATUS                      status                  = NOT_OK;
    NAV_API_STATUS              navigator_status        = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle        = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag               = PARAMBAG_INVALID_HANDLE;
    USHORT                      count                   = 0;
    TEST_NAVMS_SESSION_PROP     test_session_prop       = {0};
    NAV_UBYTE                   udn_str[NAV_MAX_UDN_LEN]= {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_009_DiscGetAllPropsFromSameHandle", "ENTRY"));

    /* Func to initialise the callback values */
    Test_NAVMS_DiscSetDefaultValues();

    /* Func to discover the Mediashare servers & to get the UDN str of the dev */
    status = Test_NAVMS_DiscGetSystemUDNStr(&discovery_handle, (UBYTE *)udn_str,
                                               &param_bag);
    if(OK == status)
    {
        for(count = 0; count < 6; count++)
        {
            switch(count)
            {
                case 0:
                {
                    memset(&test_session_prop, 0x00, sizeof(TEST_NAVMS_SESSION_PROP));
                    f_test_navms_properties_list = 0;

                    test_session_prop.reqt_type         = NAV_DEVICE_INFO_PARTIAL;
                    test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
                    test_session_prop.discovery_handle  = discovery_handle;
                    test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
                    test_session_prop.num_of_propt_req  = 1;
                    test_session_prop.query_status      = NAV_QUERY_STATUS_OK;
                    test_session_prop.dev_num           = f_test_navms_device_num[0];

                    /* Function to get the session properties from the dev num */
                    navigator_status = Test_NAVMS_DiscGetDeviceInfoReqt(&test_session_prop);
                }
                break;

                case 1:
                {
                    memset(&test_session_prop, 0x00, sizeof(TEST_NAVMS_SESSION_PROP));
                    f_test_navms_properties_list = 0;

                    test_session_prop.reqt_type         = NAV_DEVICE_INFO_COMPLETE;
                    test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
                    test_session_prop.discovery_handle  = discovery_handle;
                    test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
                    test_session_prop.num_of_propt_req  = 1;
                    test_session_prop.query_status      = NAV_QUERY_STATUS_OK;
                    test_session_prop.dev_num           = f_test_navms_device_num[0];

                    /* Function to get the session properties from the dev num */
                    navigator_status = Test_NAVMS_DiscGetDeviceInfoReqt(&test_session_prop);
                }
                break;

                case 2:
                {
                    memset(&test_session_prop, 0x00, sizeof(TEST_NAVMS_SESSION_PROP));
                    f_test_navms_properties_list = 0;

                    test_session_prop.reqt_type         = NAV_DEVICE_INFO_PARTIAL;
                    test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING;
                    test_session_prop.discovery_handle  = discovery_handle;
                    test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
                    test_session_prop.num_of_propt_req  = 1;
                    test_session_prop.query_status      = NAV_QUERY_STATUS_OK;
                    strcpy((char *)test_session_prop.udn_str, (char *)udn_str);

                    /* Function to get the session properties from the dev UDN str */
                    navigator_status = Test_NAVMS_DiscGetDeviceInfoReqtStr(&test_session_prop);
                }
                break;

                case 3:
                {
                    memset(&test_session_prop, 0x00, sizeof(TEST_NAVMS_SESSION_PROP));
                    f_test_navms_properties_list = 0;

                    test_session_prop.reqt_type         = NAV_DEVICE_INFO_COMPLETE;
                    test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING;
                    test_session_prop.discovery_handle  = discovery_handle;
                    test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
                    test_session_prop.num_of_propt_req  = 1;
                    test_session_prop.query_status      = NAV_QUERY_STATUS_OK;
                    strcpy((char *)test_session_prop.udn_str, (char *)udn_str);

                    /* Function to get the session properties from the dev UDN str */
                    navigator_status = Test_NAVMS_DiscGetDeviceInfoReqtStr(&test_session_prop);
                }
                break;

                case 4:
                {
                    memset(&test_session_prop, 0x00, sizeof(TEST_NAVMS_SESSION_PROP));
                    f_test_navms_properties_list = 0;

                    test_session_prop.reqt_type         = NAV_DEVICE_INFO_PARTIAL;
                    test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
                    test_session_prop.discovery_handle  = discovery_handle;
                    test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
                    test_session_prop.num_of_propt_req  = 1;
                    test_session_prop.start_indx        = 0;
                    test_session_prop.query_status      = NAV_QUERY_STATUS_OK;
                    test_session_prop.req_count         = f_test_navms_device_count;

                    /* Function to get the session properties for the list of devices */
                    navigator_status = Test_NAVMS_DiscGetDeviceListReqt(&test_session_prop);
                }
                break;

                case 5:
                {
                    memset(&test_session_prop, 0x00, sizeof(TEST_NAVMS_SESSION_PROP));
                    f_test_navms_properties_list = 0;

                    test_session_prop.reqt_type         = NAV_DEVICE_INFO_COMPLETE;
                    test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
                    test_session_prop.discovery_handle  = discovery_handle;
                    test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
                    test_session_prop.num_of_propt_req  = 1;
                    test_session_prop.start_indx        = 0;
                    test_session_prop.query_status      = NAV_QUERY_STATUS_OK;
                    test_session_prop.req_count         = f_test_navms_device_count;

                    /* Function to get the session properties for the list of devices */
                    navigator_status = Test_NAVMS_DiscGetDeviceListReqt(&test_session_prop);
                }
                break;
            }

            if(NAV_STATUS_OK != navigator_status)
            {
                ret_status = NOT_OK;
                break;
            }
            ret_status = OK;
        }
    }

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_010_DiscGetPartialAndCompleteListProp
*
*  Description     : Testacse to get both partial & complete information of the
*                    device for the list of devices
*
*                  [Steps]:
*                    1)Initialise global/static variables to the default values
*                      before TC start
*                    2)Discover the Mediashare servers & get the parambag & discovetry
*                      handles using Test_NAVMS_DiscoverMediashareServers()
*                    3)Get botgh partial & complete session properties for List
*                       request using the NAVIGATOR_API_GetSessionProperties()
*                    4)Validate Testcase using
*                       a)Test_NAVMS_DiscDeviceListReqCBValidation
*                       b)Test_NAVMS_DiscDeviceListPropValidation
*                    5)Destroy the parambag & stop the discovery using
*                      Test_NAVMS_DiscDestoryHandles()
*
*                  [PASS Criteria] : Step-4 shall return status OK
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_010_DiscGetPartialAndCompleteListProp()
{
    STATUS                      status                = NOT_OK;
    STATUS                      ret_status            = NOT_OK;
	NAV_USHORT                  dev_cnt 			  = 0;
    NAV_API_STATUS              navigator_status      = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle      = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag             = PARAMBAG_INVALID_HANDLE;
    NAV_DEVICE_LIST_REQUEST     device_info_partial   = {0};
    NAV_DEVICE_LIST_REQUEST     device_info_complete  = {0};
    TEST_NAVMS_SESSION_PROP     test_session_prop     = {0};
    NAV_USHORT                  count                 = 0;
    NAV_SESSION_PROPERTY        session_properties[2];

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_010_DiscGetPartialAndCompleteListProp", "ENTRY"));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* Func to discover the Mediashare servers */
        status = Test_NAVMS_DiscoverMediashareServers(&discovery_handle, &param_bag);
        if(OK != status)
        {
            break;
        }

		dev_cnt = f_test_navms_device_count;

        device_info_partial.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO) * dev_cnt);
        device_info_complete.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_DEVICE) * dev_cnt);
        if((NULL == device_info_partial.application_mem.allocated_memory) ||
           (NULL == device_info_complete.application_mem.allocated_memory))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_010_DiscGetPartialAndCompleteListProp",
                "!!!!! Memory allocation FAILED"));
            break;
        }

        memset(device_info_partial.application_mem.allocated_memory, 0x00, (sizeof(NAV_PARTIAL_DEVICE_INFO) * dev_cnt));
        memset(device_info_complete.application_mem.allocated_memory, 0x00, (sizeof(NAV_DEVICE) * dev_cnt));


        device_info_partial.starting_index  = 0;
        device_info_partial.requested_count = dev_cnt;
        device_info_partial.type_of_request = NAV_DEVICE_INFO_PARTIAL;

        device_info_complete.starting_index  = 0;
        device_info_complete.requested_count = dev_cnt;
        device_info_complete.type_of_request = NAV_DEVICE_INFO_COMPLETE;

        session_properties[0].type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        session_properties[0].data.aggr_data.data     = (void *)&device_info_partial;
        session_properties[0].data.aggr_data.data_len = sizeof(NAV_DEVICE_LIST_REQUEST);

        session_properties[1].type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        session_properties[1].data.aggr_data.data     = (void *)&device_info_complete;
        session_properties[1].data.aggr_data.data_len = sizeof(NAV_DEVICE_LIST_REQUEST);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_010_DiscGetPartialAndCompleteListProp",
            "NAVIGATOR_API_GetSessionProperties() CALLED, discovery_handle=[%u]",
            discovery_handle));

        /* get the complete device info by passing all valid parameters */
        navigator_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                              discovery_handle,
                                                              session_properties,
                                                              2,
                                                              Test_NAVMS_DiscPropertiesCallBack);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_010_DiscGetPartialAndCompleteListProp",
                "!!!!!NAVIGATOR_API_GetSessionProperties---FAILED, navigator_status=[%u], Query_status[0]=[%u], Query_status[1]=[%u]",
                navigator_status, session_properties[0].status, session_properties[1].status));
            break;
        }

        CoreDroidSemPend(TEST_NAVMS_DELAY_IN_TICKS);
        OSTimeDly(50);

        test_session_prop.discovery_handle = discovery_handle;
        test_session_prop.session_type     = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.req_count        = dev_cnt;
        test_session_prop.session_prop_type= NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        test_session_prop.query_status     = NAV_QUERY_STATUS_OK;

        /* Function to validate the testcase from the prop callback values */
        ret_status = Test_NAVMS_DiscDeviceListReqCBValidation(&test_session_prop);
        if(OK != ret_status)
        {
            break;
        }

        for(count = 0; count < 1; count++)
        {
            /* Function to validate the TC by the list property */
            ret_status = Test_NAVMS_DiscDeviceListPropValidation(
                                                &session_properties[count],
                                                dev_cnt);
            if(OK != ret_status)
            {
                break;
            }
        }

    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    if(NULL != device_info_partial.application_mem.allocated_memory)
    {
        NAV_PORT_free(device_info_partial.application_mem.allocated_memory);
    }

    if(NULL != device_info_complete.application_mem.allocated_memory)
    {
        NAV_PORT_free(device_info_complete.application_mem.allocated_memory);
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_011_DiscGetPartialAndCompleteInfoProp
*
*  Description     : Testacse to get both partial & complete information of the
*                    device by passing device number
*
*                  [Steps]:
*                    1)Initialise global/static variables to the default values
*                      before TC start
*                    2)Discover the Mediashare servers & get the parambag & discovetry
*                      handles using Test_NAVMS_DiscoverMediashareServers()
*                    3)Get botgh partial & complete session properties for Info
*                       request using the NAVIGATOR_API_GetSessionProperties()
*                    4)Validate Testcase using Test_NAVMS_DiscDeviceInfoReqValidation
*                    5)Destroy the parambag & stop the discovery using
*                      Test_NAVMS_DiscDestoryHandles()
*
*                  [PASS Criteria] : Step-4 shall return status OK
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_011_DiscGetPartialAndCompleteInfoProp()
{
    STATUS                     status               = NOT_OK;
    STATUS                     ret_status           = NOT_OK;
    NAV_API_STATUS             navigator_status     = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE       discovery_handle     = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG     param_bag            = PARAMBAG_INVALID_HANDLE;
    NAV_DEVICE_INFO_REQUEST    device_info_partial  = {0};
    NAV_DEVICE_INFO_REQUEST    device_info_complete = {0};
    NAV_SESSION_PROPERTY       session_properties[2];
    NAV_USHORT                 count                = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_011_DiscGetPartialAndCompleteInfoProp", "ENTRY"));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        device_info_partial.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        device_info_complete.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_DEVICE));

        if((NULL == device_info_partial.application_mem.allocated_memory) ||
           (NULL == device_info_complete.application_mem.allocated_memory))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_011_DiscGetPartialAndCompleteInfoProp",
                "!!!!! Memory allocation FAILED"));
            break;
        }

        memset(device_info_partial.application_mem.allocated_memory, 0x00, (sizeof(NAV_PARTIAL_DEVICE_INFO)));
        memset(device_info_complete.application_mem.allocated_memory, 0x00, (sizeof(NAV_DEVICE)));


        /* Func to discover the Mediashare servers */
        status = Test_NAVMS_DiscoverMediashareServers(&discovery_handle, &param_bag);
        if(OK != status)
        {
            break;
        }

        device_info_partial.device_number   =  f_test_navms_device_num[0];
        device_info_partial.type_of_request =  NAV_DEVICE_INFO_PARTIAL;

        device_info_complete.device_number   =  f_test_navms_device_num[0];
        device_info_complete.type_of_request =  NAV_DEVICE_INFO_COMPLETE;

        session_properties[0].type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
        session_properties[0].data.aggr_data.data     = (void *)&device_info_partial;
        session_properties[0].data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST);

        session_properties[1].type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
        session_properties[1].data.aggr_data.data     = (void *)&device_info_complete;
        session_properties[1].data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_011_DiscGetPartialAndCompleteInfoProp",
            "NAVIGATOR_API_GetSessionProperties() CALLED, discovery_handle=[%u]",
            discovery_handle));

        /* get the complete device info by passing all valid parameters */
        navigator_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                              discovery_handle,
                                                              session_properties,
                                                              2,
                                                              Test_NAVMS_DiscPropertiesCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_011_DiscGetPartialAndCompleteInfoProp",
                "!!!!!NAVIGATOR_API_GetSessionProperties---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        for(count = 0; count < 2; count++)
        {
            /* Function to validate the testcase from the session props */
            ret_status = Test_NAVMS_DiscDeviceInfoReqValidation(&session_properties[count], f_test_navms_device_num[0]);
            if(OK != ret_status)
            {
                break;
            }
        }

    }while(0);

    if(NULL != device_info_partial.application_mem.allocated_memory)
    {
        NAV_PORT_free(device_info_partial.application_mem.allocated_memory);
    }
    if(NULL != device_info_complete.application_mem.allocated_memory)
    {
        NAV_PORT_free(device_info_complete.application_mem.allocated_memory);
    }

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_012_DiscGetPartialAndCompleteStrProp
*
*  Description     : Testacse to get both partial & complete information of the
*                    device by passing the device UDN.
*
*                  [Steps]:
*                    1)Initialise global/static variables to the default values
*                      before TC start
*                    2)Discover the Mediashare servers & get the parambag & discovetry
*                      handles using Test_NAVMS_DiscGetSystemUDNStr()
*                    3)Get botgh partial & complete session properties for String
*                      info request using the NAVIGATOR_API_GetSessionProperties()
*                    4)Validate Testcase using Test_NAVMS_DiscDeviceInfoStrReqValidation
*                    5)Destroy the parambag & stop the discovery using
*                      Test_NAVMS_DiscDestoryHandles()
*                   
*                   [PASS Criteria] : Step-4 shall return status OK
*
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_012_DiscGetPartialAndCompleteStrProp()
{
    STATUS                         status                  = NOT_OK;
    STATUS                         ret_status              = NOT_OK;
    NAV_API_STATUS                 navigator_status        = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE           discovery_handle        = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG         param_bag               = PARAMBAG_INVALID_HANDLE;
    NAV_DEVICE_INFO_REQUEST_STRING device_info_partial     = {{0}};
    NAV_DEVICE_INFO_REQUEST_STRING device_info_complete    = {{0}};
    NAV_UBYTE                      udn_str[NAV_MAX_UDN_LEN]= {0};
    NAV_USHORT                     count                   = 0;
    NAV_SESSION_PROPERTY           session_properties[2];


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_012_DiscGetPartialAndCompleteStrProp", "ENTRY"));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        device_info_partial.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        device_info_complete.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_DEVICE));

        if((NULL == device_info_partial.application_mem.allocated_memory) ||
           (NULL == device_info_complete.application_mem.allocated_memory))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_012_DiscGetPartialAndCompleteStrProp",
                "!!!!! Memory allocation FAILED"));
            break;
        }

        memset(device_info_partial.application_mem.allocated_memory, 0x00, (sizeof(NAV_PARTIAL_DEVICE_INFO)));
        memset(device_info_complete.application_mem.allocated_memory, 0x00, (sizeof(NAV_DEVICE)));


        /* Func to discover the Mediashare servers & to get the UDN str of the dev */
        status = Test_NAVMS_DiscGetSystemUDNStr(&discovery_handle,
                                                   (UBYTE *)udn_str, &param_bag);
        if(OK != status)
        {
            break;
        }

        strcpy((char *)device_info_partial.device_string, (char *)udn_str);
        device_info_partial.type_of_request = NAV_DEVICE_INFO_PARTIAL;

        strcpy((char *)device_info_complete.device_string, (char *)udn_str);
        device_info_complete.type_of_request = NAV_DEVICE_INFO_COMPLETE;

        session_properties[0].type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING;
        session_properties[0].data.aggr_data.data     = (void *)&device_info_partial;
        session_properties[0].data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST_STRING);

        session_properties[1].type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING;
        session_properties[1].data.aggr_data.data     = (void *)&device_info_complete;
        session_properties[1].data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST_STRING);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_012_DiscGetPartialAndCompleteStrProp",
            "NAVIGATOR_API_GetSessionProperties() CALLED, discovery_handle=[%u]",
            discovery_handle));

        /* get the complete device info by passing all valid parameters */
        navigator_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                              discovery_handle,
                                                              session_properties,
                                                              2,
                                                              Test_NAVMS_DiscPropertiesCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_012_DiscGetPartialAndCompleteStrProp",
                "!!!!!NAVIGATOR_API_GetSessionProperties---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        for(count = 0; count < 2; count++)
        {
            /* Func to validate the TC for its UDN string */
            ret_status = Test_NAVMS_DiscDeviceInfoStrReqValidation(&session_properties[count], udn_str);
            if(OK != ret_status)
            {
                break;
            }
        }

    }while(0);

    if(NULL != device_info_partial.application_mem.allocated_memory)
    {
        NAV_PORT_free(device_info_partial.application_mem.allocated_memory);
    }
	
    if(NULL != device_info_complete.application_mem.allocated_memory)
    {
        NAV_PORT_free(device_info_complete.application_mem.allocated_memory);
    }

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_013_DiscInMultipleSessions
*
*  Description     : Testcase to check the retrieve list notification from the 
*                    devices discovered in multiple sessions
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Create a parambag & set default values for discovery
*                      using Test_NAVMS_DiscSetParambagValues()
*                    3)Start discovery in NAV_MAX_DISC_SESSIONS sessions using
*                       NAVIGATOR_API_DeviceDiscoveryStart()
*                    4)Validate discovery for its cb values using 
*                      Test_NAVMS_DeviceDiscoveryValidation()
*                    5)Check for the NAV_DEV_RETRIEVE_LIST notification from cb
*
*                  [PASS Criteria]: NAV_DEV_RETRIEVE_LIST notification type should 
*                                   be recieved in discovery callback func
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_013_DiscInMultipleSessions()
{
    STATUS                 ret_status        = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status   = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag         = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE   discovery_handle[NAV_MAX_DISC_SESSIONS] = {NAV_INVALID_HANDLE};
    NAV_USHORT             count             = 0;
    NAV_USHORT             del_count         = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_013_DiscInMultipleSessions", "ENTRY"));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* To create the parameter bag & set the default values for discovery */
        parambag_status = Test_NAVMS_DiscSetParambagValues(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "NAVMS_013_DiscInMultipleSessions",
            "<<<<<<<DEVICE DISCOVERY STARTED IN MULTIPLE SESSIONS>>>>>>>"));

        for(count = 0; count < NAV_MAX_DISC_SESSIONS; count++)
        {
            /* Start discovery in 3 sessions */
            navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                                    &discovery_handle[count],
                                                    param_bag,
                                                    Test_NAVMS_DeviceDiscoveryCallBack);

            if(NAV_STATUS_ASYNC == navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_013_DiscInMultipleSessions",
                    "[%u] session started, discovery_handle=[%u]",
                    count, discovery_handle[count]));
                del_count++;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_013_DiscInMultipleSessions",
                    "!!!!!NAVIGATOR_API_DeviceDiscoveryStart---FAILED, count=[%u], navigator_status=[%u]",
                    count, navigator_status));
                navigator_status = NAV_STATUS_NOT_OK;
                break;
            }
        }

        if(navigator_status == NAV_STATUS_NOT_OK)
        {
            break;
        }

        OSTimeDly(TEST_NAVMS_DELAY_IN_TICKS);

        /* Function to validate the testcase */
        navigator_status = Test_NAVMS_DeviceDiscoveryValidation(
                                                    discovery_handle,
                                                    NAV_DEV_ADDED_COMPATIBLE,
                                                    NAV_API_TYPE_DISCOVERY,
                                                    NAV_MAX_DISC_SESSIONS);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        for(count = 0; count < f_test_navms_fail_count; count++)
        {
            if(f_test_navms_fail_notify_type[count] == NAV_DEV_RETRIEVE_LIST)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_013_DiscInMultipleSessions",
                    "CB func getting 'NAV_DEV_RETRIEVE_LIST'"));
                ret_status = OK;
            }
        }

        if(ret_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_013_DiscInMultipleSessions",
                "!!!!!CB func doesn't get 'NAV_DEV_RETRIEVE_LIST' when started the discovery in multiple sessions by same params"));
        }

    }while(0);

    for(count = 0; count < del_count; count++)
    {
        /* To stop the device discovery for all sessions */
        if(OK != Test_NAVMS_DiscDestoryHandles(PARAMBAG_INVALID_HANDLE, discovery_handle[count]))
        {
            ret_status = NOT_OK;
        }
    }

    /* To destory the parambag */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, NAV_INVALID_HANDLE))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_014_DiscGetPropForAllSessionDevices
*
*  Description     : Testcase to get session properties for the list of  
*                    devices which discovered in all sessions
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Create a parambag & set default values for discovery
*                      using Test_NAVMS_DiscSetParambagValues()
*                    3)Start discovery in NAV_MAX_DISC_SESSIONS sessions using
*                       NAVIGATOR_API_DeviceDiscoveryStart()
*                    4)Get the partial/complete sessiom properties for list of
*                      devices using Test_NAVMS_DiscGetDeviceListReqt()
*                    5)Validate the properties for all session values using
*                       Test_NAVMS_DiscDeviceListReqCBValidation()
*
*                  [PASS Criteria]: Test_NAVMS_DiscDeviceListReqCBValidation()
*                                   should return status OK
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_014_DiscGetPropForAllSessionDevices(ULONG testcase_id)
{
    STATUS                      ret_status        = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status   = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status  = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag         = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMS_SESSION_PROP     test_session_prop = {0};
    NAV_OPERATION_HANDLE        discovery_handle[NAV_MAX_DISC_SESSIONS] = {NAV_INVALID_HANDLE};
    NAV_USHORT                  count             = 0;
    NAV_USHORT                  delete_count      = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_014_DiscGetPropForAllSessionDevices", "ENTRY"));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* To create the parameter bag & set the default values for discovery */
        parambag_status = Test_NAVMS_DiscSetParambagValues(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "NAVMS_014_DiscGetPropForAllSessionDevices",
            "<<<<<<<DEVICE DISCOVERY STARTED IN MULTIPLE SESSIONS>>>>>>>"));

        for(count = 0; count < NAV_MAX_DISC_SESSIONS; count++)
        {
			DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
				"NAVMS_014_DiscGetPropForAllSessionDevices",
				"NAVIGATOR_API_DeviceDiscoveryStart, called for count:[%d]", count));
        
            /* Start discovery more than 3 times with all valid parameters */
            navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                                    &discovery_handle[count],
                                                    param_bag,
                                                    Test_NAVMS_DeviceDiscoveryCallBack);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_014_DiscGetPropForAllSessionDevices",
                    "!!!!!NAVIGATOR_API_DeviceDiscoveryStart---FAILED, count=[%u], navigator_status=[%u]",
                    count, navigator_status));
                navigator_status = NAV_STATUS_NOT_OK;
                break;
            }
            delete_count++;
        }

        if(navigator_status == NAV_STATUS_NOT_OK)
        {
            break;
        }

        OSTimeDly(TEST_NAVMS_DELAY_IN_TICKS);

        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.num_of_propt_req  = 1;
        test_session_prop.start_indx        = 0;
        test_session_prop.req_count         = 1;
        test_session_prop.query_status      = NAV_QUERY_STATUS_OK;

        if(testcase_id == NAVMS_TESTCASE_014)
        {
            test_session_prop.reqt_type    = NAV_DEVICE_INFO_PARTIAL;
        }

        if(testcase_id == NAVMS_TESTCASE_015)
        {
            test_session_prop.reqt_type    = NAV_DEVICE_INFO_COMPLETE;
        }

        for(count = 0; count < NAV_MAX_DISC_SESSIONS; count++)
        {
            test_session_prop.discovery_handle = discovery_handle[count];

            /* Function to get the session properties for the list of devices */
            navigator_status = Test_NAVMS_DiscGetDeviceListReqt(&test_session_prop);
            if(NAV_STATUS_OK != navigator_status)
            {
                ret_status = NOT_OK;
                break;
            }

            /* Function to validate the testcase from the prop callback values */
            ret_status = Test_NAVMS_DiscDeviceListReqCBValidation(&test_session_prop);
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "NAVMS_014_DiscGetPropForAllSessionDevices",
        "Stop discovery for all created sessions"));

    for(count = 0; count < delete_count; count++)
    {
        /* to stop the device discovery */
        if(OK != Test_NAVMS_DiscDestoryHandles(PARAMBAG_INVALID_HANDLE, discovery_handle[count]))
        {
            ret_status = NOT_OK;
        }
    }

    /* To destory the parambag */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, NAV_INVALID_HANDLE))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_016_DiscGetPropForRendererDevice
*
*  Description     : Testcase to get session properties for the Renderer device
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Create & set the parambag for RendererDevices using
*                       Test_NAVMS_DiscSetParambagValues()
*                    3)Start discovery using
*                       NAVIGATOR_API_DeviceDiscoveryStart()
*                    4)Get session properties for list of devices using 
*                      Test_NAVMS_DiscGetDeviceListReqt()
*
*                  [PASS Criteria]: All steps shall return status OK
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_016_DiscGetPropForRendererDevice()
{
    STATUS                      ret_status          = NOT_OK;
    NAV_API_STATUS              navigator_status    = NAV_STATUS_NOT_OK;
    PARAMBAG_API_STATUS         parambag_status     = PARAMBAG_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle    = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag           = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMS_SESSION_PROP     test_session_prop   = {0};
    PARAMBAG_BAG_PARAMETER      discovery_params[4] = {{0}};
    NAV_DEVICE_FILTER           device_filter       = {0};
    NAV_USHORT                  indx                = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_016_DiscGetPropForRendererDevice", "ENTRY"));

    ret_status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "NAVMS_016_DiscGetPropForRendererDevice",
        "Currently Media Renderer Functionality is not supported"));

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_016_DiscGetPropForRendererDevice",
                "!!!!!PARAMBAG_API_Create--FAILED, parambag_status:[%u]",
                parambag_status));
            break;
        }

        device_filter.number_of_device_filters        = 1;
        strcpy((char *)device_filter.device_filters[0].string, (char *)TEST_NAVMS_FILTER_STRING);
        device_filter.device_filters[0].string_len    = sizeof(TEST_NAVMS_FILTER_STRING);

        /* add device type */
        discovery_params[indx].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
        discovery_params[indx].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[indx].data.int_value          = (PARAMBAG_ULONG)DLNA_DISCOVER_DMR;
        indx++;

        /* add navigator type */
        discovery_params[indx].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        discovery_params[indx].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[indx].data.int_value          = (PARAMBAG_ULONG)DLNA_DMP;
        indx++;

        /* add timeout value */
        discovery_params[indx].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
        discovery_params[indx].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[indx].data.int_value          = TEST_NAVMS_TIMEOUT_VALUE;
        indx++;

        /* add device filter */
        discovery_params[indx].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_DEVICE_FILTER;
        discovery_params[indx].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        discovery_params[indx].data.aggr_data.data     = (void *)&device_filter;
        discovery_params[indx].data.aggr_data.data_len = sizeof(NAV_DEVICE_FILTER);
        indx++;

        /* Set the parambag with device discovery params */
        parambag_status = PARAMBAG_API_SetParameter(param_bag,
                                                    discovery_params, indx);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_016_DiscGetPropForRendererDevice",
                "!!!!!PARAMBAG_API_SetParameter--FAILED, parambag_status:[%u]",
                parambag_status));
                break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "NAVMS_016_DiscGetPropForRendererDevice",
            "<<<<<<<DEVICE DISCOVERY STARTED>>>>>>> --- NAVIGATOR_API_DeviceDiscoveryStart()"));

        /* API to discover the devices */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                             &discovery_handle,
                                             param_bag,
                                             Test_NAVMS_DeviceDiscoveryCallBack);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_016_DiscGetPropForRendererDevice",
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart---FAILED, navigator_status:[%u]",
                navigator_status));
            break;
        }

        OSTimeDly(TEST_NAVMS_DELAY_IN_TICKS);

        if(f_test_navms_device_count == 0)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_016_DiscGetPropForRendererDevice",
                "!!!!!NO DEVICES DISCOVERED, f_test_device_count=[%u]",
                f_test_navms_device_count));
            break;
        }

        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        test_session_prop.discovery_handle  = discovery_handle;
        test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.num_of_propt_req  = 1;
        test_session_prop.start_indx        = 0;
        test_session_prop.req_count         = f_test_navms_device_count;
        test_session_prop.query_status      = NAV_QUERY_STATUS_OK;

        /* Function to get session properties for the list of devices */
        navigator_status = Test_NAVMS_DiscGetDeviceListReqt(&test_session_prop);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        ret_status = OK;

    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_017_DiscInStandByMode()
*
*  Description     : Testcase to discover the device in standby mode
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Set standby mode using APISetStandby()
*                    3)Discover MS servers And get the parambag & discovery
*                      handles using Test_NAVMS_DiscSetParamBagAndStartDeviceDiscovery()
*                    4)Set to normal-mode using APISetStandby()
*                    3)Validate the testcases using the func
*                      Test_NAVMS_DeviceDiscoveryValidation()
*                    4)Destroy the parambag & stop the discovery using 
*                      Test_NAVMS_DiscDestoryHandles()              
*
*                  [PASS Criteria] : Test_NAVMS_DeviceDiscoveryValidation()
*                                    shall return status NAV_STATUS_OK
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_017_DiscInStandByMode()
{
    STATUS                 status            = NOT_OK;
    STATUS                 ret_status        = NOT_OK;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE   discovery_handle  = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG param_bag         = PARAMBAG_INVALID_HANDLE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_017_DiscInStandByMode", "ENTRY"));
    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_017_DiscInStandByMode",
            "APISetStandby(STANDBY_MODE)---CALLED"));

        /* Api to set standby mode */
        status = APISetStandby(STANDBY_MODE);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_017_DiscInStandByMode",
                "!!!!!APISetStandby(STANDBY_MODE)---FAILED, status=[%d]",
                status));
            break;
        }

        /* Func to discover the Mediashare servers */
        status = Test_NAVMS_DiscoverMediashareServers(&discovery_handle, &param_bag);
        if(OK != status)
        {
            APISetStandby(NORMAL_MODE);
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_017_DiscInStandByMode",
            "APISetStandby(NORMAL_MODE)---CALLED"));

        /* calling Api to set normal mode again */
        status = APISetStandby(NORMAL_MODE);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_017_DiscInStandByMode",
                "!!!!!APISetStandby(NORMAL_MODE)---FAILED, status=[%d]", status));
            break;
        }

        /* Function to validate the testcase */
        navigator_status = Test_NAVMS_DeviceDiscoveryValidation(
                                                    &discovery_handle,
                                                    NAV_DEV_ADDED_COMPATIBLE,
                                                    NAV_API_TYPE_DISCOVERY, 1);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        ret_status = OK;

    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_018_DiscStandbyInMiddleOfDiscovery()
*
*  Description     : Testcase to set standby mode in middle of discovery
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)create a parambag & set the default values for discovery
*                      using Test_NAVMS_DiscSetParambagValues()
*                    3)start the discovery using 
*                      NAVIGATOR_API_DeviceDiscoveryStart()
*                    4)Go to standby mode in middle of the discovery using
*                      APISetStandby()
*                    5)Validate the testcases using the func
*                      Test_NAVMS_DeviceDiscoveryValidation()
*                    6)Destroy the parambag & stop the discovery using 
*                      Test_NAVMS_DiscDestoryHandles()              
*
*                  [PASS Criteria] : Test_NAVMS_DeviceDiscoveryValidation()
*                                    shall return status NAV_STATUS_OK
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_018_DiscStandbyInMiddleOfDiscovery()
{
    STATUS                 status            = NOT_OK;
    STATUS                 ret_status        = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status   = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag         = PARAMBAG_INVALID_HANDLE;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE   discovery_handle  = NAV_INVALID_HANDLE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_018_DiscStandbyInMiddleOfDiscovery", "ENTRY"));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* To create the parameter bag & set the default values for discovery */
        parambag_status = Test_NAVMS_DiscSetParambagValues(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "NAVMS_018_DiscStandbyInMiddleOfDiscovery",
            "<<<<<<<DEVICE DISCOVERY STARTED>>>>>>>"));

        /* API to start device discovery */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle,
                                                              param_bag,
                                                              Test_NAVMS_DeviceDiscoveryCallBack);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_018_DiscStandbyInMiddleOfDiscovery",
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        OSTimeDly(TEST_NAVMS_DELAY_IN_TICKS / 2);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_018_DiscStandbyInMiddleOfDiscovery",
            "APISetStandby(STANDBY_MODE)---CALLED"));

        /* To go standby mode in middle of the discovery */
        status = APISetStandby(STANDBY_MODE);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_018_DiscStandbyInMiddleOfDiscovery",
                "!!!!!APISetStandby(STANDBY_MODE)---FAILED, status=[%d]",
                status));
            break;
        }

        OSTimeDly(TEST_NAVMS_DELAY_IN_TICKS / 2);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_018_DiscStandbyInMiddleOfDiscovery",
            "APISetStandby(NORMAL_MODE)---CALLED"));

        /* Come back normal mode after discovery timeout */
        status = APISetStandby(NORMAL_MODE);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_018_DiscStandbyInMiddleOfDiscovery",
                "!!!!!APISetStandby(NORMAL_MODE)---FAILED, status=[%d]",
                status));
            break;
        }

        /* Function to validate the testcase */
        navigator_status = Test_NAVMS_DeviceDiscoveryValidation(
                                                    &discovery_handle,
                                                    NAV_DEV_ADDED_COMPATIBLE,
                                                    NAV_API_TYPE_DISCOVERY, 1);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        ret_status = OK;

    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_019_DiscStopBeforeGettingList
*
*  Description     : Testcase to stop Mediashare device discovery before get device
*                    list 
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)create a parambag & set the default values for discovery
*                      using Test_NAVMS_DiscSetParambagValues()
*                    3)Discover MS servers using 
*                      NAVIGATOR_API_DeviceDiscoveryStart()
*                    4)Stop the discvery before get response callbck using
*                       NAVIGATOR_API_DeviceDiscoveryStop()          
*                    
*                  [PASS Criteria]: Step-3 shouldn't discover any servers.
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_019_DiscStopBeforeGettingList()
{
    STATUS                 ret_status        = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status   = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag         = PARAMBAG_INVALID_HANDLE;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE   discovery_handle  = NAV_INVALID_HANDLE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_019_DiscStopBeforeGettingList", "ENTRY"));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* To create the parameter bag & set the default values for discovery */
        parambag_status = Test_NAVMS_DiscSetParambagValues(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "NAVMS_019_DiscStopBeforeGettingList",
            "<<<<<<<DEVICE DISCOVERY STARTED>>>>>>>"));

        /* API to start device discovery */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle,
                                                param_bag,
                                                Test_NAVMS_DeviceDiscoveryCallBack);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_019_DiscStopBeforeGettingList",
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "NAVMS_019_DiscStopBeforeGettingList",
            "STOP DISCOVERY BEFORE GETTING LIST"));

        /* API to stop the device discovery */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStop(discovery_handle);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_019_DiscStopBeforeGettingList",
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStop---FAILED, navigator_status=[%u]",
                navigator_status));
        }

		/* delay(1sec) added to give sufficient time to NAV to close all session */
		OSTimeDly(100);

        if(0 != f_test_navms_device_count)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_019_DiscStopBeforeGettingList",
                "!!!!!DEVICES ARE DISCOVERING, f_test_navms_device_count=[%u]",
                (USHORT)f_test_navms_device_count));
            break;
        }

        ret_status = OK;

    }while(0);

    /* To destory the parambag */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, NAV_INVALID_HANDLE))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_020_DiscMultipleSessionsWtDiffParambag
*
*  Description     : Testcase to discover the devices in multiple sessions with
*                    different parambag in each session
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Create TEST_NAVMS_NAV_SESSIONS parambags & set default 
*                      values for discovery using
*                      Test_NAVMS_DiscSetParambagValues()
*                    3)Start discovery in TEST_NAVMS_NAV_SESSIONS sessions using
*                       NAVIGATOR_API_DeviceDiscoveryStart()
*                    4)Check for the NAV_DEV_RETRIEVE_LIST notification from cb
*
*                  [PASS Criteria]: NAV_DEV_RETRIEVE_LIST notification type should 
*                                   be recieved in discovery callback func
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_020_DiscMultipleSessionsWtDiffParambag()
{
    STATUS                 ret_status        = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status   = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
    NAV_USHORT             count             = 0;
    NAV_USHORT             delete_count      = 0;
	NAV_USHORT             delete_param_count      = 0;
    PARAMBAG_PARAMETER_BAG param_bag[TEST_NAVMS_NAV_SESSIONS]      = {PARAMBAG_INVALID_HANDLE};
    NAV_OPERATION_HANDLE   discovery_handle[TEST_NAVMS_NAV_SESSIONS] = {NAV_INVALID_HANDLE};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_020_DiscMultipleSessionsWtDiffParambag", "ENTRY"));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        for(count = 0; count < TEST_NAVMS_NAV_SESSIONS; count++)
        {
            /* To create the parameter bag & set the default values for discovery */
            parambag_status = Test_NAVMS_DiscSetParambagValues(&param_bag[count]);
            if(PARAMBAG_STATUS_OK != parambag_status)
            {
                break;
            }
			delete_param_count++;

            /* Start discovery in TEST_NAVMS_NAV_SESSIONS sessions */
            navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                                    &discovery_handle[count],
                                                    param_bag[count],
                                                    Test_NAVMS_DeviceDiscoveryCallBack);
            if(NAV_STATUS_ASYNC == navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_020_DiscMultipleSessionsWtDiffParambag",
                    "[%u] session started, discovery_handle=[%u]",
                    count, discovery_handle[count]));
                delete_count++;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_020_DiscMultipleSessionsWtDiffParambag",
                    "!!!!!NAVIGATOR_API_DeviceDiscoveryStart---FAILED, count=[%u], navigator_status=[%u]",
                    count, navigator_status));
                navigator_status = NAV_STATUS_NOT_OK;
                break;
            }
        }

        OSTimeDly(TEST_NAVMS_DELAY_IN_TICKS);

        if(navigator_status == NAV_STATUS_NOT_OK)
        {
            break;
        }

        for(count = 0; count < f_test_navms_fail_count; count++)
        {
            if(f_test_navms_fail_notify_type[count] == NAV_DEV_RETRIEVE_LIST)
            {
                ret_status = OK;
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_020_DiscMultipleSessionsWtDiffParambag",
                    "CB func getting 'NAV_DEV_RETRIEVE_LIST' when started the discovery in multiple sessions by different parambag"));
            }
        }

        if(OK != ret_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_020_DiscMultipleSessionsWtDiffParambag",
                "!!!!!CB func getting 'NAV_DEV_RETRIEVE_LIST' when started the discovery in multiple sessions by different parambag"));
        }

    }while(0);

    for(count = 0; count < delete_count; count++)
    {
        /* To stop the device discovery */
        if(OK != Test_NAVMS_DiscDestoryHandles(PARAMBAG_INVALID_HANDLE, discovery_handle[count]))
        {
            ret_status = NOT_OK;
        }
    }

    for(count = 0; count < delete_param_count; count++)
    {
        /* To destory the parambag */
        if(OK != Test_NAVMS_DiscDestoryHandles(param_bag[count], NAV_INVALID_HANDLE))
        {
            ret_status = NOT_OK;
        }
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_021_DiscForVariousInputParams
*
*  Description     : Testcase to perform device discovery by set various
*                    parameters to the Parambag
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                      using Test_NAVMS_DiscSetDefaultValues()
*                    2)create a parameter bag & set values from global structure 
*                       using Test_NAVMS_DiscSetParambagByIndxValues()
*                    3)Start device discovery using 
*                       NAVIGATOR_API_DeviceDiscoveryStart()
*                    4)Destory parambag and stop device discovery using
*                      Test_NAVMS_DiscDestoryHandles()
*
*                 [PASS Criteria] : 
*                   NAVMS_TESTCASE_023- Device discovery should be success
*                   NAVMS_TESTCASE_024- Notify type should be NAV_DEV_DISCOVERY_FAILED
*                   NAVMS_TESTCASE_025- Notify type should be NAV_DEV_DISCOVERY_FAILED
*                   NAVMS_TESTCASE_026- Notify type should be NAV_DEV_DISCOVERY_FAILED
*                   NAVMS_TESTCASE_027- Notify type should be NAV_DEV_DISCOVERY_TIMEOUT
*                   NAVMS_TESTCASE_028- None of the devices should discover
*                   NAVMS_TESTCASE_029- None of the devices should discover
*                   NAVMS_TESTCASE_030- None of the devices should discover
*
*  Parameters      : [IN] UBYTE indx - array index value
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_021_DiscForVariousInputParams(UBYTE indx)
{
    STATUS                   ret_status          = NOT_OK;
    PARAMBAG_API_STATUS      parambag_status     = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER   discovery_params[4] = {{0}};
    NAV_DEVICE_FILTER        device_filter       = {0};
    PARAMBAG_PARAMETER_BAG   param_bag           = PARAMBAG_INVALID_HANDLE;
    NAV_API_STATUS           navigator_status    = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE     discovery_handle    = NAV_INVALID_HANDLE;
    NAV_USHORT               count               = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_021_DiscForVariousInputParams",
        "ENTRY, indx=[%u], testcase_id=[%u]",
        indx, f_test_navms_parambag_values[indx].testcase_id));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_021_DiscForVariousInputParams",
                "!!!!!PARAMBAG_API_Create--FAILED, parambag_status:[%u]",
                parambag_status));
            break;
        }

        device_filter.number_of_device_filters   = f_test_navms_parambag_values[indx].num_of_device_filters;
        device_filter.device_filters->string_len = sizeof(f_test_navms_parambag_values[indx].device_filter_string);
        strcpy((char *)device_filter.device_filters->string, (char *)f_test_navms_parambag_values[indx].device_filter_string);

        /* add the device type */
        discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
        discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[count].data.int_value          = (PARAMBAG_ULONG)f_test_navms_parambag_values[indx].discovery_type_device;
        count++;

        /* add the device type */
        discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[count].data.int_value          = (PARAMBAG_ULONG)f_test_navms_parambag_values[indx].navigator_type_device;
        count++;

        /* add the timeout value */
        discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
        discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[count].data.int_value          = f_test_navms_parambag_values[indx].timeout_value;
        count++;

        /* add the timeout value */
        discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_DEVICE_FILTER;
        discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        discovery_params[count].data.aggr_data.data     = (void *)&device_filter;
        discovery_params[count].data.aggr_data.data_len = sizeof(NAV_DEVICE_FILTER);
        count++;

        parambag_status = PARAMBAG_API_SetParameter(param_bag,
                                                    discovery_params, count);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_021_DiscForVariousInputParams",
                "!!!!!PARAMBAG_API_SetParameter--FAILED, parambag_status:[%u]",
                parambag_status));
                break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "NAVMS_021_DiscForVariousInputParams",
            "<<<<<<<DEVICE DISCOVERY STARTED>>>>>>>"));

        /* API to start device discovery */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle, param_bag,
                                                              Test_NAVMS_DeviceDiscoveryCallBack);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_021_DiscForVariousInputParams",
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        OSTimeDly(TEST_NAVMS_DELAY_IN_TICKS);

        switch(f_test_navms_parambag_values[indx].testcase_id)
        {
        	case NAVMS_TESTCASE_021:
			case NAVMS_TESTCASE_022:
            case NAVMS_TESTCASE_023:
            case NAVMS_TESTCASE_024:
            {
                if(f_test_navms_fail_notify_type[0] == NAV_DEV_DISCOVERY_FAILED)
                {
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "NAVMS_021_DiscForVariousInputParams",
                        "!!!!!Notify Type FAILED, NAV_DEV_DISCOVERY_FAILED != [%u], TcId=[%u]",
                        f_test_navms_fail_notify_type[0],
                        f_test_navms_parambag_values[indx].testcase_id));
                }
            }
            break;

            case NAVMS_TESTCASE_026:
			case NAVMS_TESTCASE_027:
			case NAVMS_TESTCASE_028:
            {
                if(f_test_navms_device_count == 0)
                {
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "NAVMS_021_DiscForVariousInputParams",
                        "!!!!!Getting the Devices [It shouldn't get], device_count=[%u], TcId=[%u]",
                        f_test_navms_device_count,
                        f_test_navms_parambag_values[indx].testcase_id));
                }
            }
            break;

			case NAVMS_TESTCASE_025:
            case NAVMS_TESTCASE_029:
            case NAVMS_TESTCASE_030:
			{
				if(f_test_navms_device_count != 0)
                {
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "NAVMS_021_DiscForVariousInputParams",
                        "!!!!!Not getting the Devices, device_count=[%u], TcId=[%u]",
                        f_test_navms_device_count,
                        f_test_navms_parambag_values[indx].testcase_id));
                }	
			}
        }

    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_031_DiscInfoReqForVariousParams
*
*  Description     : Testcase to get device info request for the invalid parameter
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Discover MS servers And get parambag & discovery
*                      handles using Test_NAVMS_DiscSetParamBagAndStartDeviceDiscovery()
*                    3) NAVMS_TESTCASE_031: Set invalid req type
*                       NAVMS_TESTCASE_032: Set invalid device number
*                    4)Try to get session properties using
*                      Test_NAVMS_DiscGetDeviceInfoReqt()
*                    5)Destroy the parambag & stop the discovery using 
*                      Test_NAVMS_DiscDestoryHandles() 
*
*                  [PASS Criteria]: Step-4 should return
*                           NAVMS_TESTCASE_031: NAV_STATUS_INVALID_PARAMS
*                           NAVMS_TESTCASE_032: NAV_STATUS_NOT_OK
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_031_DiscInfoReqForVariousParams(ULONG testcase_id)
{
    NAV_API_STATUS             navigator_status     = NAV_STATUS_NOT_OK;
    NAV_API_STATUS             exp_navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE       discovery_handle     = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG     param_bag            = PARAMBAG_INVALID_HANDLE;
    STATUS                     status               = NOT_OK;
    STATUS                     ret_status           = NOT_OK;
    TEST_NAVMS_SESSION_PROP    test_session_prop    = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_031_DiscInfoReqForVariousParams",
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* Func to discover the Mediashare servers */
        status = Test_NAVMS_DiscoverMediashareServers(&discovery_handle, &param_bag);
        if(status != OK)
        {
            break;
        }

        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
        test_session_prop.discovery_handle  = discovery_handle;
        test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.num_of_propt_req  = 1;

        if(NAVMS_TESTCASE_031 == testcase_id)
        {
            test_session_prop.reqt_type = (NAV_DEVICE_INFO_REQUEST_TYPE)TEST_NAVMS_INVALID_VALUE;
            test_session_prop.dev_num   = f_test_navms_device_num[0];
            exp_navigator_status        = NAV_STATUS_INVALID_PARAMS;
        }

        if(NAVMS_TESTCASE_032 == testcase_id)
        {
            test_session_prop.reqt_type = NAV_DEVICE_INFO_PARTIAL;
            test_session_prop.dev_num   = 0;
        }

        /* Function to get the session properties from the dev num */
        navigator_status = Test_NAVMS_DiscGetDeviceInfoReqt(&test_session_prop);

        if(exp_navigator_status != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_031_DiscInfoReqForVariousParams",
                "!!!!!NAVIGATOR_API_DiscGetDeviceInfoReq---FAILED, exp_navigator_status=[%u], act_navigator_status=[%u]",
                exp_navigator_status, navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_033_DiscListReqForVariousParams
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Discover Mediashare servers And get parambag & discovery
*                      handles using Test_NAVMS_DiscSetParamBagAndStartDeviceDiscovery()
*                    3) NAVMS_TESTCASE_033: Request prop for devices more than
*                                              discovered 
*                       NAVMS_TESTCASE_034: Pass start indx other than 0
*                       NAVMS_TESTCASE_035: Set invalid start index
*                       NAVMS_TESTCASE_036: Set invalid request type
*                    4)Try to get session properties using
*                      Test_NAVMS_DiscGetDeviceListReqt()
*                    5)Destroy the parambag & stop the discovery using 
*                      Test_NAVMS_DiscDestoryHandles() 
*
*                  [PASS Criteria]: Step-4 should return NAV_STATUS_NOT_OK
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_033_DiscListReqForVariousParams(ULONG testcase_id)
{
    STATUS                      ret_status        = NOT_OK;
    STATUS                      status            = NOT_OK;
    NAV_API_STATUS              navigator_status  = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle  = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag         = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMS_SESSION_PROP     test_session_prop = {0};
    NAV_USHORT                  exp_num_prop      = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_033_DiscListReqForVariousParams",
        "ENTRY, TestcaseId=[%u]", testcase_id));
    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* Func to discover the Mediashare servers */
        status = Test_NAVMS_DiscoverMediashareServers(&discovery_handle, &param_bag);
        if(OK != status)
        {
            break;
        }

        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.num_of_propt_req  = 1;
        test_session_prop.discovery_handle  = discovery_handle;

        if(NAVMS_TESTCASE_033 == testcase_id)
        {
            test_session_prop.reqt_type    = NAV_DEVICE_INFO_PARTIAL;
            test_session_prop.start_indx   = 0;
            test_session_prop.req_count    = f_test_navms_device_count + f_test_navms_device_count;
            test_session_prop.query_status = NAV_QUERY_STATUS_OK;
            exp_num_prop                   = f_test_navms_device_count;
        }

        if(NAVMS_TESTCASE_034 == testcase_id)
        {
            test_session_prop.reqt_type    = NAV_DEVICE_INFO_PARTIAL;
            test_session_prop.start_indx   = f_test_navms_device_count - 1;
            test_session_prop.req_count    = f_test_navms_device_count;
            test_session_prop.query_status = NAV_QUERY_STATUS_OK;
            exp_num_prop                   = 1;
        }

        if(NAVMS_TESTCASE_035 == testcase_id)
        {
            test_session_prop.reqt_type    = NAV_DEVICE_INFO_PARTIAL;
            test_session_prop.start_indx   = f_test_navms_device_count;
            test_session_prop.req_count    = f_test_navms_device_count;
            test_session_prop.query_status = NAV_QUERY_STATUS_NOT_OK;
            exp_num_prop                   = 0;
        }

        if(NAVMS_TESTCASE_036 == testcase_id)
        {
            test_session_prop.reqt_type    = (NAV_DEVICE_INFO_REQUEST_TYPE)TEST_NAVMS_INVALID_VALUE;;
            test_session_prop.start_indx   = 0;
            test_session_prop.req_count    = f_test_navms_device_count;
            test_session_prop.query_status = NAV_QUERY_STATUS_NOT_OK;
            exp_num_prop                   = 0;
        }

        /* Function to get session properties for the list of devices */
        navigator_status = Test_NAVMS_DiscGetDeviceListReqt(&test_session_prop);
        if(NAV_STATUS_NOT_OK == navigator_status)
        {
            break;
        }

        test_session_prop.req_count = exp_num_prop;

        /* Function to validate the testcase from the prop callback values */
        ret_status = Test_NAVMS_DiscDeviceListReqCBValidation(&test_session_prop);

    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_037_DiscInfoReqStrForVariousParams
*
*  Description     : Testcase to get device info str request for the invalid 
*                    parameter
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Discover MS servers And get parambag & discovery
*                      handles using Test_NAVMS_DiscSetParamBagAndStartDeviceDiscovery()
*                    3) NAVMS_TESTCASE_037: Set invalid req type
*                       NAVMS_TESTCASE_038: Set invalid udn string
*                    4)Try to get session properties using
*                      Test_NAVMS_DiscGetDeviceInfoReqtStr()
*                    5)Destroy the parambag & stop the discovery using 
*                      Test_NAVMS_DiscDestoryHandles() 
*
*                  [PASS Criteria]: Step-4 should return
*                           NAVMS_TESTCASE_037: NAV_STATUS_INVALID_PARAMS
*                           NAVMS_TESTCASE_038: NAV_STATUS_NOT_OK
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_037_DiscInfoReqStrForVariousParams(ULONG testcase_id)
{
    STATUS                         ret_status        = NOT_OK;
    STATUS                         status            = NOT_OK;
    NAV_API_STATUS                 navigator_status  = NAV_STATUS_NOT_OK;
    NAV_API_STATUS                 exp_nav_status    = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE           discovery_handle  = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG         param_bag         = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMS_SESSION_PROP        test_session_prop = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_037_DiscInfoReqStrForVariousParams",
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* Func to discover the Mediashare servers & to get the UDN str of the dev */
        status = Test_NAVMS_DiscGetSystemUDNStr(&discovery_handle,
                                                   (UBYTE *)test_session_prop.udn_str,
                                                   &param_bag);
        if(OK != status)
        {
            break;
        }

        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING;
        test_session_prop.discovery_handle  = discovery_handle;
        test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.num_of_propt_req  = 1;

        if(NAVMS_TESTCASE_037 == testcase_id)
        {
            test_session_prop.reqt_type = (NAV_DEVICE_INFO_REQUEST_TYPE)TEST_NAVMS_INVALID_VALUE;
            exp_nav_status = NAV_STATUS_INVALID_PARAMS;
        }

        if(NAVMS_TESTCASE_038 == testcase_id)
        {
            test_session_prop.reqt_type = NAV_DEVICE_INFO_PARTIAL;
            strcpy((char *)test_session_prop.udn_str, (char *)TEST_NAVMS_INVALID_UDN_STR);
        }

        /* Function to get the session properties from the dev UDN str */
        navigator_status = Test_NAVMS_DiscGetDeviceInfoReqtStr(&test_session_prop);

        if(exp_nav_status != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_037_DiscInfoReqStrForVariousParams",
                "!!!!!Test_NAVMS_DiscGetDeviceInfoReqtStr FAILED, exp_nav_status=[%u] navigator_status=[%u]",
                exp_nav_status, navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_039_DiscInvalidParmInOneSession
*
*  Description     : Testcase to pass invalid parambag in one session when start 
*                    the Mediashare discovery in multiple sessions
*
*                  [Steps]:
*                    1)Initialise to the callback values using
*                      Test_NAVMS_DiscSetDefaultValues()
*                    2)Create a parameter bag & set the default values for
*                      discovery Test_NAVMS_DiscSetParambagValues()
*                    3)Create one more parambag and set invalid dev-type using
*                       Test_NAVMS_DiscSetParambagForInvalidDevice()
*                    4)Start discovery in 2 sessions for the above 2 parambags
*                       using NAVIGATOR_API_DeviceDiscoveryStart()
*                    5)Destory parambag & stop device discovery for both 2
*                       sessions using Test_NAVMS_DiscDestoryHandles()
*
*                  [PASS Criteria] : 2nd session shall return notify status
*                                    in the callback as NAV_DEV_DISCOVERY_FAILED
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_039_DiscInvalidParmInOneSession()
{
    STATUS                 ret_status         = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status    = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS         navigator_status   = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag[2]       = {PARAMBAG_INVALID_HANDLE};
    NAV_OPERATION_HANDLE   discovery_handle[2]= {NAV_INVALID_HANDLE};
    PARAMBAG_BAG_PARAMETER discovery_params[4]= {{0}};
    NAV_USHORT             count              = 0;
    NAV_DEVICE_FILTER      device_filter      = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_039_DiscInvalidParmInOneSession", "ENTRY"));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* To create the parameter bag & set the default values for discovery */
        parambag_status = Test_NAVMS_DiscSetParambagValues(&param_bag[0]);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(&param_bag[1]);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_039_DiscInvalidParmInOneSession",
                "!!!!!PARAMBAG_API_Create--FAILED, parambag_status:[%u]",
                parambag_status));
            break;
        }

        device_filter.number_of_device_filters     = 1;
        device_filter.device_filters[0].string_len = sizeof(TEST_NAVMS_FILTER_STRING);
        strcpy((char *)device_filter.device_filters[0].string, (char *)TEST_NAVMS_FILTER_STRING);

        /* add the device type */
        discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
        discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[count].data.int_value          = (PARAMBAG_ULONG)TEST_NAVMS_INVALID_VALUE;
        count++;

        /* add the device type */
        discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[count].data.int_value          = (PARAMBAG_ULONG)DLNA_DMP;
        count++;

        /* add the timeout value */
        discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
        discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[count].data.int_value          = TEST_NAVMS_TIMEOUT_VALUE;
        count++;

        /* add the timeout value */
        discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_DEVICE_FILTER;
        discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        discovery_params[count].data.aggr_data.data     = (void *)&device_filter;
        discovery_params[count].data.aggr_data.data_len = sizeof(NAV_DEVICE_FILTER);
        count++;

        parambag_status = PARAMBAG_API_SetParameter(param_bag[1],
                                                    discovery_params, count);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_039_DiscInvalidParmInOneSession",
                "!!!!!PARAMBAG_API_SetParameter--FAILED, parambag_status:[%u]",
                parambag_status));
                break;
        }


        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "NAVMS_039_DiscInvalidParmInOneSession",
            "<<<<<<<DEVICE DISCOVERY STARTED IN MULTIPLE SESSIONS>>>>>>>"));

        for(count = 0; count < 2; count++) /* To start discovery in 2 sessions */
        {
            /* API to start device discovery */
            navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                                    &discovery_handle[count],
                                                    param_bag[count],
                                                    Test_NAVMS_DeviceDiscoveryCallBack);

            if(NAV_STATUS_ASYNC == navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_039_DiscInvalidParmInOneSession",
                    "[%u] session started, discovery_handle=[%u]",
                    count, discovery_handle[count]));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_039_DiscInvalidParmInOneSession",
                    "!!!!!NAVIGATOR_API_DeviceDiscoveryStart---FAILED, count=[%u], navigator_status=[%u]",
                    count, navigator_status));
                navigator_status = NAV_STATUS_NOT_OK;
                break;
            }
        }

        if(navigator_status == NAV_STATUS_NOT_OK)
        {
            break;
        }

        OSTimeDly(TEST_NAVMS_DELAY_IN_TICKS);

        /* Function to validate the testcase */
        navigator_status = Test_NAVMS_DeviceDiscoveryValidation(
                                                    &discovery_handle[0],
                                                    NAV_DEV_ADDED_COMPATIBLE,
                                                    NAV_API_TYPE_DISCOVERY,
                                                    1);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        for(count = 0; count < f_test_navms_fail_count; count++)
        {
            if((f_test_navms_fail_notify_type[count] == NAV_DEV_DISCOVERY_FAILED) &&
               (f_test_navms_fail_handle[count]      == discovery_handle[1]))
            {
                ret_status = OK;
                break;
            }
            else
            if(count == (f_test_navms_fail_count - 1))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_039_DiscInvalidParmInOneSession",
                    "!!!!!CB func doesn't get 'NAV_DEV_DISCOVERY_FAILED'"));
            }
        }

    }while(0);

    for(count = 0; count < 2; count++)
    {
        /* To destory the parambag & to stop the device discovery */
        if(OK != Test_NAVMS_DiscDestoryHandles(param_bag[count], discovery_handle[count]))
        {
            ret_status = NOT_OK;
        }
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_040_DiscPassInvalidTypeInOneSession
*
*  Description     : Testcase to pass both valid & invalid session type to get
*                    device properties
*
*                  [Steps]:
*                    1)Initialise to the callback values using
*                      Test_NAVMS_DiscSetDefaultValues()
*                    2)Discover Mediashare Servers using
*                      Test_NAVMS_DiscSetParamBagAndStartDeviceDiscovery()
*                    3)Set both valid and invlaid session property type
*                    4)Get session properties for both types using
*                       NAVIGATOR_API_GetSessionProperties()
*                    5)validate results for the valid session property type
*                       using Test_NAVMRDR_DiscDeviceListReqCBValidation() &
*                       Test_NAVMRDR_DiscDeviceListPropValidation()
*                    6)Destory parambag & stop device discovery using
*                       Test_NAVMS_DiscDestoryHandles()
*
*                  [PASS Criteria] : NAVIGATOR_API_GetSessionProperties() shall
*                           return the status as NAV_STATUS_INVALID_PARAMS
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_040_DiscPassInvalidTypeInOneSession()
{
    STATUS                      status                = NOT_OK;
	NAV_USHORT					dev_cnt				  = 0;
    STATUS                      ret_status            = NOT_OK;
    NAV_API_STATUS              navigator_status      = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle      = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag             = PARAMBAG_INVALID_HANDLE;
    NAV_DEVICE_LIST_REQUEST     device_info_partial   = {0};
    NAV_DEVICE_LIST_REQUEST     device_info_complete  = {0};
    NAV_SESSION_PROPERTY        session_properties[2];
    TEST_NAVMS_SESSION_PROP     test_session_prop     = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_040_DiscPassInvalidTypeInOneSession", "ENTRY"));

    /* Func to initialise the callback values */
    Test_NAVMS_DiscSetDefaultValues();

    do
    {
        /* Func to discover the Mediashare servers */
        status = Test_NAVMS_DiscoverMediashareServers(&discovery_handle, &param_bag);
        if(OK != status)
        {
            break;
        }

		dev_cnt = f_test_navms_device_count;

        device_info_partial.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO) * dev_cnt);
        device_info_complete.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_DEVICE) * dev_cnt);
        if((NULL == device_info_partial.application_mem.allocated_memory) ||
           (NULL == device_info_complete.application_mem.allocated_memory))
        {
            break;
        }

        memset(device_info_partial.application_mem.allocated_memory, 0x00, (sizeof(NAV_PARTIAL_DEVICE_INFO) * dev_cnt));
        memset(device_info_complete.application_mem.allocated_memory, 0x00, (sizeof(NAV_DEVICE) * dev_cnt));

        device_info_partial.starting_index   = 0;
        device_info_partial.requested_count  = dev_cnt;
        device_info_partial.type_of_request  = NAV_DEVICE_INFO_PARTIAL;

        device_info_complete.starting_index  = 0;
        device_info_complete.requested_count = dev_cnt;
        device_info_complete.type_of_request = NAV_DEVICE_INFO_COMPLETE;

        session_properties[0].type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        session_properties[0].data.aggr_data.data     = (void *)&device_info_partial;
        session_properties[0].data.aggr_data.data_len = sizeof(NAV_DEVICE_LIST_REQUEST);

        session_properties[1].type                    = (NAV_SESSION_PROPERTY_TYPE)TEST_NAVMS_INVALID_VALUE;
        session_properties[1].data.aggr_data.data     = (void *)&device_info_complete;
        session_properties[1].data.aggr_data.data_len = sizeof(NAV_DEVICE_LIST_REQUEST);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_040_DiscPassInvalidTypeInOneSession",
            "NAVIGATOR_API_GetSessionProperties() CALLED, discovery_handle=[%u]",
            discovery_handle));

        /* get the complete device info by passing all valid parameters */
        navigator_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                              discovery_handle,
                                                              session_properties,
                                                              2,
                                                              Test_NAVMS_DiscPropertiesCallBack);

        if(NAV_STATUS_INVALID_PARAMS != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_040_DiscPassInvalidTypeInOneSession",
                "!!!!!NAVIGATOR_API_GetSessionProperties---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        CoreDroidSemPend(TEST_NAVMS_DELAY_IN_TICKS);
        OSTimeDly(50);

        test_session_prop.discovery_handle  = discovery_handle;
        test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.req_count         = dev_cnt;
        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        test_session_prop.query_status      = NAV_QUERY_STATUS_OK;

        /* Function to validate the testcase from the prop callback values */
        ret_status = Test_NAVMS_DiscDeviceListReqCBValidation(&test_session_prop);
        if(OK != ret_status)
        {
            break;
        }

        /* Function to validate the TC by the list property */
        ret_status = Test_NAVMS_DiscDeviceListPropValidation(&session_properties[0],
                                                             dev_cnt);
        if(OK != ret_status)
        {
            break;
        }

        /* Function to validate the TC by the list property from the callback values */
        ret_status = Test_NAVMS_DiscDeviceListPropValidation(&f_test_navms_properties,
                                                             dev_cnt);

    }while(0);

    if(NULL != device_info_partial.application_mem.allocated_memory)
    {
        NAV_PORT_free(device_info_partial.application_mem.allocated_memory);
    }
    if(NULL != device_info_complete.application_mem.allocated_memory)
    {
        NAV_PORT_free(device_info_complete.application_mem.allocated_memory);
    }

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_041_DiscForIncompleteParams
*
*  Description     : Testcase to start the device discovery by set the incomplete
*                    parameters
*
*                  [Steps]:
*                    1)Initialise to the callback values using
*                      Test_NAVMS_DiscSetDefaultValues()
*                    2)Create a parambag using PARAMBAG_API_Create() 
*                    3) NAVMS_TESTCASE_041: Dont set device type
*                       NAVMS_TESTCASE_042: Dont set navigator type
*                       NAVMS_TESTCASE_043: Dont set any timeout value
*                       NAVMS_TESTCASE_044: Dont set the device filter
*                    4)Set Parameter using PARAMBAG_API_SetParameter()
*                    5)Start device discovery for incomplete params using
*                       NAVIGATOR_API_DeviceDiscoveryStart()
*                    6)Destory parambag & stop device discovery using
*                       Test_NAVMS_DiscDestoryHandles()
*
*                  [PASS Criteria] :
*           NAVMS_TESTCASE_041: Get notify type as NAV_DEV_DISCOVERY_FAILED
*           NAVMS_TESTCASE_042: Get notify type as NAV_DEV_DISCOVERY_FAILED
*           NAVMS_TESTCASE_043: Test_NAVMS_DeviceDiscoveryValidation() shall
*                                   return NAV_STATUS_OK
*           NAVMS_TESTCASE_044: None of the devices shall be discovered
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_041_DiscForIncompleteParams(ULONG testcase_id)
{
    STATUS                 ret_status         = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status    = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER discovery_params[4]= {{0}};
    NAV_DEVICE_FILTER      device_filter      = {0};
    PARAMBAG_PARAMETER_BAG param_bag          = PARAMBAG_INVALID_HANDLE;
    NAV_API_STATUS         navigator_status   = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE   discovery_handle   = NAV_INVALID_HANDLE;
    NAV_USHORT             count              = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_041_DiscForIncompleteParams",
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_041_DiscForIncompleteParams",
                "!!!!!PARAMBAG_API_Create--FAILED, parambag_status:[%u]",
                parambag_status));
            break;
        }

        device_filter.number_of_device_filters     = 1;
        device_filter.device_filters[0].string_len = sizeof(TEST_NAVMS_FILTER_STRING);
        strcpy((char *)device_filter.device_filters[0].string, (char *)TEST_NAVMS_FILTER_STRING);

        if(NAVMS_TESTCASE_041 != testcase_id)
        {
            /* add the discovery device type */
            discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
            discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
            discovery_params[count].data.int_value          = (PARAMBAG_ULONG)DLNA_DISCOVER_DMS;
            count++;
        }

        if(NAVMS_TESTCASE_042 != testcase_id)
        {
            /* add the navigator device type */
            discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
            discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
            discovery_params[count].data.int_value          = (PARAMBAG_ULONG)DLNA_DMP;
            count++;
        }

        if(NAVMS_TESTCASE_043 != testcase_id)
        {
            /* add the timeout value */
            discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
            discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
            discovery_params[count].data.int_value          = TEST_NAVMS_TIMEOUT_VALUE;
            count++;
        }

        if(NAVMS_TESTCASE_044 != testcase_id)
        {
            /* add the device filter */
            discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_DEVICE_FILTER;
            discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
            discovery_params[count].data.aggr_data.data     = (void *)&device_filter;
            discovery_params[count].data.aggr_data.data_len = sizeof(NAV_DEVICE_FILTER);
            count++;
        }

        parambag_status = PARAMBAG_API_SetParameter(param_bag,
                                                    discovery_params, count);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_041_DiscForIncompleteParams",
                "!!!!!PARAMBAG_API_SetParameter--FAILED, parambag_status:[%u]",
                parambag_status));
                break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "NAVMS_041_DiscForIncompleteParams",
            "<<<<<<<DEVICE DISCOVERY STARTED>>>>>>>"));

        /* API to start device discovery */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle,
                                                              param_bag,
                                                              Test_NAVMS_DeviceDiscoveryCallBack);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_041_DiscForIncompleteParams",
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        OSTimeDly(TEST_NAVMS_DELAY_IN_TICKS);

        if((NAVMS_TESTCASE_041 == testcase_id) || (NAVMS_TESTCASE_042 == testcase_id))
        {
            if((NAV_DEV_DISCOVERY_FAILED == f_test_navms_fail_notify_type[0]) &&
               (discovery_handle         == f_test_navms_fail_handle[0]))
            {
                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_041_DiscForIncompleteParams",
                    "!!!!!FAILED, notify_type=[%u], discovery_handle=[%u]",
                    f_test_navms_fail_notify_type[0], f_test_navms_fail_handle[0]));
                break;
            }
        }

        if(NAVMS_TESTCASE_043 == testcase_id)
        {
            /* Function to validate the testcase */
            navigator_status = Test_NAVMS_DeviceDiscoveryValidation(
                                                        &discovery_handle,
                                                        NAV_DEV_ADDED_COMPATIBLE,
                                                        NAV_API_TYPE_DISCOVERY, 1);
            if(NAV_STATUS_OK == navigator_status)
            {
                ret_status = OK;
            }
        }

        if(NAVMS_TESTCASE_044 == testcase_id)
        {
            if(f_test_navms_device_count == 0)
            {
                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_041_DiscForIncompleteParams",
                    "!!!!!FAILED, device_count=[%u]", f_test_navms_device_count));
                break;
            }
        }

    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_045_DiscMoreThanMaxSessions
*
*  Description     : Testcase to start the discovery beyond the maximum session
*                    limit
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)create a parameter bag & set default values for discovery
*                      using Test_NAVMS_DiscSetParambagValues()
*                    3)Start discovery beyond the NAV_MAX_DISC_SESSIONS sessions
*                       using NAVIGATOR_API_DeviceDiscoveryStart()
*                    4)Destroy the parambag & stop the discovery for all started 
*                      sessions using Test_NAVMS_DiscDestoryHandles()  
*
*                  [PASS Criteria] : NAVIGATOR_API_DeviceDiscoveryStart() shall
*                               return NAV_STATUS_NOT_OK when started discovery
*                               beyond NAV_MAX_DISC_SESSIONS limit
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_045_DiscMoreThanMaxSessions()
{
	STATUS				   param_ret_status	 = OK;
    STATUS                 disc_ret_status   = OK;
    STATUS                 ret_status        = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status   = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag         = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE   discovery_handle[NAV_MAX_DISC_SESSIONS + 1] = {NAV_INVALID_HANDLE};
    NAV_USHORT             count             = 0;
    NAV_USHORT             delete_count      = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_045_DiscMoreThanMaxSessions", "ENTRY"));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* To create the parameter bag & set the default values for discovery */
        parambag_status = Test_NAVMS_DiscSetParambagValues(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "NAVMS_045_DiscMoreThanMaxSessions",
            "<<<<<<<DEVICE DISCOVERY STARTED IN MULTIPLE SESSIONS>>>>>>>"));

        for(count = 0; count <= NAV_MAX_DISC_SESSIONS; count++)
        {
            /* Start discovery more than 3 times with all valid parameters */
            navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                                    &discovery_handle[count],
                                                    param_bag,
                                                    Test_NAVMS_DeviceDiscoveryCallBack);
            if(NAV_STATUS_ASYNC == navigator_status)
            {
                delete_count++;
            }
            else
            if((NAV_STATUS_NOT_OK     == navigator_status) &&
               (NAV_MAX_DISC_SESSIONS == count))
            {
                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_045_DiscMoreThanMaxSessions",
                    "!!!!!NAVIGATOR_API_DeviceDiscoveryStart---FAILED, count=[%u], navigator_status=[%u]",
                    count, navigator_status));
                navigator_status = NAV_STATUS_NOT_OK;
                break;
            }
        }

        OSTimeDly(TEST_NAVMS_DELAY_IN_TICKS);

        for(count = 0; count < delete_count; count++)
        {
            /* To stop the device discovery for all craeted sessions */
            if(OK != Test_NAVMS_DiscDestoryHandles(PARAMBAG_INVALID_HANDLE, discovery_handle[count]))
            {
                disc_ret_status = NOT_OK;
            }
        }

    }while(0);

    /* To destory the parambag */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, NAV_INVALID_HANDLE))
    {
        param_ret_status = NOT_OK;
    }

	if((disc_ret_status == OK) && (disc_ret_status == OK))
	{
		ret_status = OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_046_DiscGetPropAfterDiscoveryStop
*
*  Description     : Try to get session prop of the device after stop the device 
*                    discovery
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                       using Test_NAVMS_DiscSetDefaultValues()
*                    2)Discover MS servers And get the parambag & discovery
*                      handles using Test_NAVMS_DiscSetParamBagAndStartDeviceDiscovery()
*                    4)Destroy the parambag & stop the discovery using 
*                      Test_NAVMS_DiscDestoryHandles()
*                    3)Get session properties for the list of devices using
*                      Test_NAVMS_DiscGetDeviceListReqt()             
* 
*                  [PASS Criteria] : Test_NAVMS_DiscGetDeviceListReqt() shall
*                                    return NAV_STATUS_INVALID_PARAMS
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_046_DiscGetPropAfterDiscoveryStop()
{
    STATUS                      ret_status        = NOT_OK;
    STATUS                      status            = NOT_OK;
    NAV_API_STATUS              navigator_status  = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle  = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag         = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMS_SESSION_PROP     test_session_prop = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_046_DiscGetPropAfterDiscoveryStop", "ENTRY"));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* Func to discover the Mediashare servers */
        status = Test_NAVMS_DiscoverMediashareServers(&discovery_handle, &param_bag);
        if(OK != status)
        {
            break;
        }

        /* To destory the parambag & to stop the device discovery */
        status = Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle);
        if(OK != status)
        {
            break;
        }

        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        test_session_prop.reqt_type         = NAV_DEVICE_INFO_COMPLETE;
        test_session_prop.discovery_handle  = discovery_handle;
        test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.num_of_propt_req  = 1;
        test_session_prop.start_indx        = 0;
        test_session_prop.req_count         = f_test_navms_device_count;

        
        /* Function to get session properties for the list of devices */
        navigator_status = Test_NAVMS_DiscGetDeviceListReqt(&test_session_prop);
        if(NAV_STATUS_NOT_OK != navigator_status)
        {
            break;
        }

        ret_status = OK;

    }while(0);

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_047_DiscWithoutSetParambag
*
*  Description     : Testcase to start the device discovery without set any 
*                    parameters to the parambag
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                       using Test_NAVMS_DiscSetDefaultValues()
*                    2)Create a parambag using PARAMBAG_API_Create()
*                    3)Start discovery without set any parameters to the parambag
*                       using NAVIGATOR_API_DeviceDiscoveryStart()
*                    4)Destroy the parambag & stop the discovery using 
*                      Test_NAVMS_DiscDestoryHandles()                 
*
*                  [PASS Criteria] : Should get NAV_DEV_DISCOVERY_FAILED
*                                    notify type in the discovery callback func
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_047_DiscWithoutSetParambag(ULONG testcase_id)
{
    STATUS                 ret_status        = NOT_OK;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
	NAV_API_STATUS         exp_nav_status    = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE   discovery_handle  = NAV_INVALID_HANDLE;
    PARAMBAG_API_STATUS    parambag_status   = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag         = PARAMBAG_INVALID_HANDLE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_047_DiscWithoutSetParambag",
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        if(NAVMS_TESTCASE_047 == testcase_id)
        {
            /* API to create a parameter bag */
            parambag_status =  PARAMBAG_API_Create(&param_bag);
            if(PARAMBAG_STATUS_OK != parambag_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "NAVMS_047_DiscWithoutSetParambag",
                    "!!!!!PARAMBAG_API_Create--FAILED, parambag_status:[%u]",
                    parambag_status));
                break;
            }
			exp_nav_status = NAV_STATUS_ASYNC;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "NAVMS_047_DiscWithoutSetParambag",
            "START DISCOVERY WITHOUT SET PARAMBAG--- NAVIGATOR_API_DeviceDiscoveryStart()"));

        /* API to discover the devices */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                                 &discovery_handle,
                                                 param_bag,
                                                 Test_NAVMS_DeviceDiscoveryCallBack);

		if(NAV_STATUS_ASYNC == navigator_status)
        {
        	OSTimeDly(TEST_NAVMS_DELAY_IN_TICKS);

			if(NAV_DEV_DISCOVERY_FAILED != f_test_navms_fail_notify_type[0])
	        {
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
	                "NAVMS_047_DiscWithoutSetParambag",
	                "!!!!!COMPARISION FAILED, notify_type, Exp=[%u] != Act[%u]",
	                (USHORT)NAV_DEV_DISCOVERY_FAILED,
	                f_test_navms_fail_notify_type[0]));
	            break;
	        }
        }
		else
		if(NAV_STATUS_NOT_OK == navigator_status)
		{
			discovery_handle = NAV_INVALID_HANDLE;
		}

		if(exp_nav_status != navigator_status)
		{
			DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_047_DiscWithoutSetParambag",
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart--FAILED, navigator_status: Exp:%u, Act:%u",
                exp_nav_status, navigator_status));
            break;
		}

        ret_status = OK;

    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_049_DiscStartForInvalidParams
*
*  Description     : Testcase to start the discovery for the NULL parameters
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                       using Test_NAVMS_DiscSetDefaultValues()
*                    2)create a parameter bag & set default values for discovery
*                      using Test_NAVMS_DiscSetParambagValues()
*                    3)Pass NULL parameters to the API
*                       NAVIGATOR_API_DeviceDiscoveryStart()
*                    4)Destroy parambag using Test_NAVMS_DiscDestoryHandles()              
*
*                  [PASS Criteria] : NAVIGATOR_API_DeviceDiscoveryStart shall 
*                                    return NAV_STATUS_INVALID_PARAMS
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_049_DiscStartForInvalidParams(ULONG testcase_id)
{
    STATUS                 ret_status        = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status   = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag         = PARAMBAG_INVALID_HANDLE;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE   discovery_handle  = NAV_INVALID_HANDLE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_049_DiscStartForInvalidParams",
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* To create the parameter bag & set the default values for discovery */
        parambag_status = Test_NAVMS_DiscSetParambagValues(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "NAVMS_049_DiscStartForInvalidParams",
            "Called NAVIGATOR_API_DeviceDiscoveryStart() for invalid params"));

        if(NAVMS_TESTCASE_049 == testcase_id)
        {
            /* API to start device discovery */
            navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(NULL,
                                                                  param_bag,
                                                                  Test_NAVMS_DeviceDiscoveryCallBack);
        }

        if(NAVMS_TESTCASE_050 == testcase_id)
        {
            /* API to start device discovery */
            navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle,
                                                                  param_bag,
                                                                  NULL);
        }

        if(NAV_STATUS_INVALID_PARAMS != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_049_DiscStartForInvalidParams",
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_051_DiscStopForInvalidHandle
*
*  Description     : Testcase to stop the device discovery by passing the invalid
*                    discovery handle
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Discover MS servers And get the parambag & discovery
*                      handles using Test_NAVMS_DiscSetParamBagAndStartDeviceDiscovery()
*                    3)Stop device discovery using
*                      NAVIGATOR_API_DeviceDiscoveryStop()
*                    4)Again stop the discovery for invalid handle using 
*                      NAVIGATOR_API_DeviceDiscoveryStop()  
*                    5)Destroy parambag using Test_NAVMS_DiscDestoryHandles()                 
*
*                  [PASS Criteria]: Step-4 shall return NAV_STATUS_INVALID_PARAMS
*                                                        
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_051_DiscStopForInvalidHandle(ULONG testcase_id)
{
    STATUS                 status            = NOT_OK;
    STATUS                 ret_status        = NOT_OK;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE   discovery_handle  = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG param_bag         = PARAMBAG_INVALID_HANDLE;
	PARAMBAG_API_STATUS parambag_status   = PARAMBAG_STATUS_NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_051_DiscStopForInvalidHandle",
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to discover the Mediashare servers */
        status = Test_NAVMS_DiscoverMediashareServers(&discovery_handle, &param_bag);
        if(status != OK)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_051_DiscStopForInvalidHandle",
            "STOP THE DEVICE DISCOVERY"));

        /* API to stop the device discovery */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStop(discovery_handle);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_051_DiscStopForInvalidHandle",
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStop--FAILED, navigator_status:[%u]",
                navigator_status));
            break;
        }

		/* delay(1sec) added to give sufficient time to NAV to close all session */
		OSTimeDly(100);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_051_DiscStopForInvalidHandle",
            "STOP DEVICE DISCOVERY FOR INVALID HANDLE"));

        if(NAVMS_TESTCASE_052 == testcase_id)
        {
            discovery_handle = NAV_INVALID_HANDLE;
        }

        /* API to stop the device discovery */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStop(discovery_handle);
        if(NAV_STATUS_INVALID_PARAMS != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_051_DiscStopForInvalidHandle",
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStop--FAILED, navigator_status:[%u]",
                navigator_status));
            break;
        }

		/* delay(1sec) added to give sufficient time to NAV to close all session */
		OSTimeDly(100);

        ret_status = OK;

    }while(0);

#if 0
    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }
#else
	if(param_bag != PARAMBAG_INVALID_HANDLE)
	{
		DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
			"NAVMS_051_DiscStopForInvalidHandle",
			"Destroying parambag, Parambag=[%u]", param_bag));

		/* To destroy the PARAMBAG */
		parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
		if(PARAMBAG_STATUS_OK != parambag_status)
		{
			DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
				"NAVMS_051_DiscStopForInvalidHandle",
				"!!!!!PARAMBAG_API_ParameterBagDestroy--FAILED, parambag_status:[%u]",
				parambag_status));
			ret_status = NOT_OK;
		}
	}
#endif

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_053_DiscGetPropertiesForInvalidParam
*
*  Description     : Testcase to pass invalid parameters to get the session
*                    properties
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                       using Test_NAVMS_DiscSetDefaultValues()
*                    2)Discover MS servers And get the parambag & discovery
*                      handles using Test_NAVMS_DiscSetParamBagAndStartDeviceDiscovery()
*                    3)Get session properties for the list of devices for below
*                       mentioned invalid values using
*                       Test_NAVMS_DiscGetDeviceListReqt()
*                          NAVMS_TESTCASE_053: Pass invalid property type
*                          NAVMS_TESTCASE_054: Pass inavlid session type
*                          NAVMS_TESTCASE_055: Pass inavlid discovery handle
*                    4)Stop device discovery & destroy parambag using 
*                      Test_NAVMS_DiscDestoryHandles()     
*
*                  [PASS Criteria]: Step3 shall return NAV_STATUS_INVALID_PARAMS
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_053_DiscGetPropertiesForInvalidParam(ULONG testcase_id)
{
    STATUS                      status            = NOT_OK;
    STATUS                      ret_status        = NOT_OK;
    NAV_API_STATUS              navigator_status  = NAV_STATUS_NOT_OK;
    NAV_API_STATUS              exp_nav_status    = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle  = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag         = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMS_SESSION_PROP     test_session_prop = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_053_DiscGetPropertiesForInvalidParam",
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* Func to discover the Mediashare servers */
        status = Test_NAVMS_DiscoverMediashareServers(&discovery_handle, &param_bag);
        if(OK != status)
        {
            break;
        }

        test_session_prop.num_of_propt_req  = 1;
        test_session_prop.reqt_type         = NAV_DEVICE_INFO_PARTIAL;
        test_session_prop.start_indx        = 0;
        test_session_prop.req_count         = f_test_navms_device_count;

        if(NAVMS_TESTCASE_053 == testcase_id)
        {
            test_session_prop.session_prop_type = (NAV_SESSION_PROPERTY_TYPE)TEST_NAVMS_INVALID_VALUE;
            test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
            test_session_prop.discovery_handle  = discovery_handle;
            exp_nav_status = NAV_STATUS_INVALID_PARAMS;
        }

        if(NAVMS_TESTCASE_054 == testcase_id)
        {
            test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
            test_session_prop.session_type      = (NAV_SESSION_TYPE)TEST_NAVMS_INVALID_VALUE;
            test_session_prop.discovery_handle  = discovery_handle;
            exp_nav_status = NAV_STATUS_INVALID_PARAMS;
        }

        if(NAVMS_TESTCASE_055 == testcase_id)
        {
            test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
            test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
            test_session_prop.discovery_handle  = NAV_INVALID_HANDLE;
            exp_nav_status = NAV_STATUS_NOT_OK;
        }

        /* Function to get session properties for the list of devices */
        navigator_status = Test_NAVMS_DiscGetDeviceListReqt(&test_session_prop);

        if(exp_nav_status != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_053_DiscGetPropertiesForInvalidParam",
                "!!!!!NAVIGATOR_API_GetSessionProperties---FAILED, navigator_status:[%u]!=[%u]",
                exp_nav_status, navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_056_DiscGetPropForNullParam
*
*  Description     : Testcase to get session properties of the device by passing
*                    NULL parameter
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                       using Test_NAVMS_DiscSetDefaultValues()
*                    2)Discover MS servers And get the parambag & discovery
*                      handles using Test_NAVMS_DiscSetParamBagAndStartDeviceDiscovery()
*                    3)Call NAVIGATOR_API_GetSessionProperties() for null params
*                    4)Stop device discovery & destroy parambag using 
*                      Test_NAVMS_DiscDestoryHandles()
*
*                  [PASS Criteria]: Step3 shall return NAV_STATUS_INVALID_PARAMS
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_056_DiscGetPropForNullParam(ULONG testcase_id)
{
    NAV_DEVICE_INFO_REQUEST     *device_info        = NULL;
    NAV_SESSION_PROPERTY        *session_properties = NULL;
    NAV_API_STATUS              navigator_status    = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle    = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag           = PARAMBAG_INVALID_HANDLE;
    STATUS                      status              = NOT_OK;
    STATUS                      ret_status          = NOT_OK;
    TEST_NAVMS_SESSION_PROP     test_session_prop   = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_056_DiscGetPropForNullParam",
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* Func to discover the Mediashare servers */
        status = Test_NAVMS_DiscoverMediashareServers(&discovery_handle, &param_bag);
        if(OK != status)
        {
            break;
        }

        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
        test_session_prop.reqt_type         = NAV_DEVICE_INFO_PARTIAL;

        /* Func to allocate memory to get session prop */
        navigator_status = Test_NAVMS_DiscPropMemeoryAllocation((void *)&device_info, &session_properties, &test_session_prop, 1);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        device_info->device_number   =  f_test_navms_device_num[0];
        device_info->type_of_request =  test_session_prop.reqt_type;

        session_properties->type                    = test_session_prop.session_prop_type;
        session_properties->data.aggr_data.data     = (void *)device_info;
        session_properties->data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_056_DiscGetPropForNullParam",
            "NAVIGATOR_API_GetSessionProperties() CALLED"));

        if(NAVMS_TESTCASE_056 == testcase_id)
        {
            /* get the complete device info by passing all valid parameters */
            navigator_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                                  discovery_handle,
                                                                  NULL,
                                                                  1,
                                                                  Test_NAVMS_DiscPropertiesCallBack);
        }

        if(NAVMS_TESTCASE_057 == testcase_id)
        {
            /* get the complete device info by passing all valid parameters */
            navigator_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                                  discovery_handle,
                                                                  session_properties,
                                                                  1,
                                                                  NULL);
        }

        if(NAV_STATUS_INVALID_PARAMS != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_056_DiscGetPropForNullParam",
                "!!!!!NAVIGATOR_API_GetSessionProperties---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* Free the allocated memory */
    Test_NAVMS_DiscPropMemoryFree(device_info, session_properties);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMS_058_DiscDeviceInfoReqForNullParam
*
*  Description     : Testcase to get device info request for null parameter
*
*                 [Steps]:
*                    1)Initialise global/static variables to its default values
*                       using Test_NAVMS_DiscSetDefaultValues()
*                    2)Discover MS servers And get the parambag & discovery
*                      handles using Test_NAVMS_DiscSetParamBagAndStartDeviceDiscovery()
*                    3)Pass null parameters to NAV_SESSION_PROPERTY struct for
*                      the property DEVICE_INFO_REQUEST.
*                    4)Call NAVIGATOR_API_GetSessionProperties()
*                    5)Stop device discovery & destroy parambag using 
*                      Test_NAVMS_DiscDestoryHandles()
*
*                 [PASS Criteria]: Step4 should return NAV_STATUS_INVALID_PARAMS
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_058_DiscDeviceInfoReqForNullParam(ULONG testcase_id)
{
    STATUS                      status              = NOT_OK;
    STATUS                      ret_status          = NOT_OK;
    NAV_API_STATUS              navigator_status    = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle    = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag           = PARAMBAG_INVALID_HANDLE;
    NAV_DEVICE_INFO_REQUEST     *device_info        = NULL;
    NAV_SESSION_PROPERTY        *session_properties = NULL;
    TEST_NAVMS_SESSION_PROP     test_session_prop   = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_058_DiscDeviceInfoReqForNullParam",
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* Func to discover the Mediashare servers */
        status = Test_NAVMS_DiscoverMediashareServers(&discovery_handle, &param_bag);
        if(OK != status)
        {
            break;
        }

        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
        test_session_prop.reqt_type         = NAV_DEVICE_INFO_PARTIAL;

        /* Func to allocate memory to get session prop */
        navigator_status = Test_NAVMS_DiscPropMemeoryAllocation((void *)&device_info, &session_properties, &test_session_prop, 1);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        device_info->device_number   =  f_test_navms_device_num[0];
        device_info->type_of_request =  test_session_prop.reqt_type;

        if(NAVMS_TESTCASE_058 == testcase_id)
        {
            if(NULL != device_info->application_mem.allocated_memory)
            {
                NAV_PORT_free(device_info->application_mem.allocated_memory);
                device_info->application_mem.allocated_memory = NULL;
            }

            session_properties->type                    = test_session_prop.session_prop_type;
            session_properties->data.aggr_data.data     = (void *)device_info;
            session_properties->data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST);
        }

        if(NAVMS_TESTCASE_059 == testcase_id)
        {
            session_properties->type                    = test_session_prop.session_prop_type;
            session_properties->data.aggr_data.data     = NULL;
            session_properties->data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST);
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_058_DiscDeviceInfoReqForNullParam",
            "NAVIGATOR_API_GetSessionProperties() CALLED"));

        /* get the complete device info by passing all valid parameters */
        navigator_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                              discovery_handle,
                                                              session_properties,
                                                              1,
                                                              Test_NAVMS_DiscPropertiesCallBack);

        if(NAV_STATUS_INVALID_PARAMS != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_058_DiscDeviceInfoReqForNullParam",
                "!!!!!NAVIGATOR_API_GetSessionProperties---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* Free the allocated memory */
    Test_NAVMS_DiscPropMemoryFree(device_info, session_properties);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_060_DiscDeviceListReqForNullParam
*
*  Description     : Testcase to get List info request for the null parameter
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                       using Test_NAVMS_DiscSetDefaultValues()
*                    2)Discover MS servers And get the parambag & discovery
*                      handles using Test_NAVMS_DiscSetParamBagAndStartDeviceDiscovery()
*                    3)Pass null parameters to NAV_SESSION_PROPERTY struct for
*                      the property DEVICE_LIST_REQUEST.
*                    4)Call NAVIGATOR_API_GetSessionProperties()
*                    5)Stop device discovery & destroy parambag using 
*                      Test_NAVMS_DiscDestoryHandles()
*
*                 [PASS Criteria]: Should get NAV_QUERY_STATUS_INVALID_PARAMS
*                                  query status in SessionProperties callback
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_060_DiscDeviceListReqForNullParam(ULONG testcase_id)
{
    NAV_DEVICE_LIST_REQUEST     *device_info        = NULL;
    NAV_SESSION_PROPERTY        *session_properties = NULL;
    NAV_API_STATUS              navigator_status    = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle    = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag           = PARAMBAG_INVALID_HANDLE;
    STATUS                      status              = NOT_OK;
    STATUS                      ret_status          = NOT_OK;
    TEST_NAVMS_SESSION_PROP     test_session_prop   = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_060_DiscDeviceListReqForNullParam",
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* Func to discover the Mediashare servers */
        status = Test_NAVMS_DiscoverMediashareServers(&discovery_handle, &param_bag);
        if(OK != status)
        {
            break;
        }

        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        test_session_prop.reqt_type         = NAV_DEVICE_INFO_PARTIAL;

        /* Func to allocate memory to get session prop */
        navigator_status = Test_NAVMS_DiscPropMemeoryAllocation((void *)&device_info, &session_properties, &test_session_prop, f_test_navms_device_count);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        if(NAVMS_TESTCASE_060 == testcase_id)
        {
            device_info->starting_index  = 0;
            device_info->requested_count = f_test_navms_device_count;
            device_info->type_of_request = test_session_prop.reqt_type;

            if(NULL != device_info->application_mem.allocated_memory)
            {
                NAV_PORT_free(device_info->application_mem.allocated_memory);
                device_info->application_mem.allocated_memory = NULL;
            }

            session_properties->type                    = test_session_prop.session_prop_type;
            session_properties->data.aggr_data.data     = (void *)device_info;
            session_properties->data.aggr_data.data_len = sizeof(NAV_DEVICE_LIST_REQUEST);
        }

        if(NAVMS_TESTCASE_061 == testcase_id)
        {
            device_info->starting_index  = 0;
            device_info->requested_count = f_test_navms_device_count;
            device_info->type_of_request = test_session_prop.reqt_type;

            session_properties->type                    = test_session_prop.session_prop_type;
            session_properties->data.aggr_data.data     = NULL;
            session_properties->data.aggr_data.data_len = sizeof(NAV_DEVICE_LIST_REQUEST);
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "NAVMS_060_DiscDeviceListReqForNullParam",
            "NAVIGATOR_API_GetSessionProperties() CALLED, discovery_handle=[%u]",
            discovery_handle));

        /* get the complete device info by passing all valid parameters */
        navigator_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                              discovery_handle,
                                                              session_properties,
                                                              1,
                                                              Test_NAVMS_DiscPropertiesCallBack);
        CoreDroidSemPend(TEST_NAVMS_DELAY_IN_TICKS);
        OSTimeDly(50);

        if((NAV_STATUS_ASYNC                != navigator_status) ||
           (NAV_QUERY_STATUS_INVALID_PARAMS != session_properties->status))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_060_DiscDeviceListReqForNullParam",
                "!!!!!NAVIGATOR_API_GetSessionProperties---FAILED, navigator_status=[%u], QUERY_STATUS=[%u]",
                navigator_status, session_properties->status));
            break;
        }

        test_session_prop.query_status     = NAV_QUERY_STATUS_INVALID_PARAMS;
        test_session_prop.discovery_handle = discovery_handle;
        test_session_prop.session_type     = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.req_count        = 0;

        /* Function to validate the testcase from the prop callback values */
        ret_status = Test_NAVMS_DiscDeviceListReqCBValidation(&test_session_prop);

    }while(0);

    /* Free the allocated memory */
    Test_NAVMS_DiscPropMemoryFree(device_info, session_properties);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMS_062_DiscDeviceInfoReqStrForNullParam
*
*  Description     : Testcase to get device info from the string for the null
*                    parameter
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                       using Test_NAVMS_DiscSetDefaultValues()
*                    2)Discover Mediashare servers And get the parambag & discovery
*                      handles using Test_NAVMS_DiscGetSystemUdnStr()
*                    3)Pass null parameters to NAV_SESSION_PROPERTY struct for
*                      the property DEVICE_INFO_REQUEST_STRING.
*                    4)Call NAVIGATOR_API_GetSessionProperties()
*                    5)Stop device discovery & destroy parambag using 
*                      Test_NAVMS_DiscDestoryHandles()
*
*                 [PASS Criteria]: Step4 should return NAV_STATUS_INVALID_PARAMS
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_062_DiscDeviceInfoReqStrForNullParam(ULONG testcase_id)
{
    STATUS                          ret_status          = NOT_OK;
    STATUS                          status              = NOT_OK;
    NAV_DEVICE_INFO_REQUEST_STRING  *device_info        = NULL;
    NAV_SESSION_PROPERTY            *session_properties = NULL;
    NAV_API_STATUS                  navigator_status    = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE            discovery_handle    = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG          param_bag           = NAV_INVALID_HANDLE;
    TEST_NAVMS_SESSION_PROP         test_session_prop   = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_062_DiscDeviceInfoReqStrForNullParam",
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING;
        test_session_prop.reqt_type         = NAV_DEVICE_INFO_PARTIAL;

        /* Func to allocate memory to get session prop */
        navigator_status = Test_NAVMS_DiscPropMemeoryAllocation((void *)&device_info, &session_properties, &test_session_prop, 1);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        /* Func to discover the Mediashare servers & to get the UDN str of the dev */
        status = Test_NAVMS_DiscGetSystemUDNStr(&discovery_handle,
                                                   (UBYTE *)device_info->device_string,
                                                   &param_bag);
        if(OK != status)
        {
            break;
        }

        device_info->type_of_request = test_session_prop.reqt_type;

        if(NAVMS_TESTCASE_062 == testcase_id)
        {
            if(NULL != device_info->application_mem.allocated_memory)
            {
                NAV_PORT_free(device_info->application_mem.allocated_memory);
                device_info->application_mem.allocated_memory = NULL;
            }

            session_properties->type                    = test_session_prop.session_prop_type;
            session_properties->data.aggr_data.data     = (void *)device_info;
            session_properties->data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST_STRING);
        }

        if(NAVMS_TESTCASE_063 == testcase_id)
        {
            session_properties->type                    = test_session_prop.session_prop_type;
            session_properties->data.aggr_data.data     = NULL;
            session_properties->data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST_STRING);
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_062_DiscDeviceInfoReqStrForNullParam",
                "NAVIGATOR_API_GetSessionProperties() CALLED"));

        /* get the complete device info by passing all valid parameters */
        navigator_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                              discovery_handle,
                                                              session_properties,
                                                              1,
                                                              Test_NAVMS_DiscPropertiesCallBack);
        if(NAV_STATUS_NOT_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "NAVMS_062_DiscDeviceInfoReqStrForNullParam",
                "!!!!!NAVIGATOR_API_GetSessionProperties---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* Free the allocated memory */
    Test_NAVMS_DiscPropMemoryFree(device_info, session_properties);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}



/*******************************************************************************
*
*  Function Name   : NAVMS_064_DiscStopInOneSession
*
*  Description     : Testcase to stop the descovery in one session
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Create a parambag & set default values for discovery
*                      using Test_NAVMS_DiscSetParambagValues()
*                    3)Start discovery in 2 sessions using
*                       NAVIGATOR_API_DeviceDiscoveryStart()
*                    4)Stop discovery of one session using 
*                       Test_NAVMS_DiscDestoryHandles()
*                    4)start discovery in one more session using 
*                      NAVIGATOR_API_DeviceDiscoveryStart()
*                    5)finally stop all discovery session using
*                       Test_NAVMS_DiscDestoryHandles()
*
*                  [PASS Criteria]: NAV_DEV_RETRIEVE_LIST notification should 
*                                   be recieved in discovery callback func
*
*  Parameters      : None
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMS_064_DiscStopInOneSession()
{
    STATUS                 ret_status        = NOT_OK;
    STATUS                 status            = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status   = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag         = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE   discovery_handle[TEST_NAVMS_THREE_NAV_SESSIONS] = {NAV_INVALID_HANDLE};
    NAV_USHORT             count             = 0;
    NAV_USHORT             del_count         = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMS_064_DiscGetListPropForInSuffMemory", "ENTRY"));

    do
    {
        /* Func to initialise the callback values */
        Test_NAVMS_DiscSetDefaultValues();

        /* To create the parameter bag & set the default values for discovery */
        parambag_status = Test_NAVMS_DiscSetParambagValues(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "NAVMS_064_DiscGetListPropForInSuffMemory",
            "<<<<<<<DEVICE DISCOVERY STARTED IN MULTIPLE SESSIONS>>>>>>>"));

        /* Start discovery in 3 sessions */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                                &discovery_handle[0],
                                                param_bag,
                                                Test_NAVMS_DeviceDiscoveryCallBack);

        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_064_DiscGetListPropForInSuffMemory",
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart[0]---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        /* Start discovery in 3 sessions */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                                &discovery_handle[1],
                                                param_bag,
                                                Test_NAVMS_DeviceDiscoveryCallBack);

        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_064_DiscGetListPropForInSuffMemory",
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart[1]---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        OSTimeDly(TEST_NAVMS_DELAY_IN_TICKS);

        status = Test_NAVMS_DiscDestoryHandles(PARAMBAG_INVALID_HANDLE, discovery_handle[0]);
        if(OK != status)
        {
            break;
        }

        discovery_handle[0] = NAV_INVALID_HANDLE;

        /* Start discovery in 3 sessions */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                                &discovery_handle[2],
                                                param_bag,
                                                Test_NAVMS_DeviceDiscoveryCallBack);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "NAVMS_064_DiscGetListPropForInSuffMemory",
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart[3]---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        OSTimeDly(TEST_NAVMS_DELAY_IN_TICKS);

        ret_status = OK;

    }while(0);

    for(count = 0; count < TEST_NAVMS_THREE_NAV_SESSIONS; count++)
    {
        /* To stop the device discovery for all sessions */
        if(OK != Test_NAVMS_DiscDestoryHandles(PARAMBAG_INVALID_HANDLE, discovery_handle[count]))
        {
            ret_status = NOT_OK;
        }
    }

    /* To destory the parambag */
    if(OK != Test_NAVMS_DiscDestoryHandles(param_bag, NAV_INVALID_HANDLE))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMS_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status);

    return(ret_status);
}

