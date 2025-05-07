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
*************************************************************************
*
*  Project Name         : NDS Core-Droid
*  Task/Module Name     : Navigator Core-Droid testcases
*  File Name            : nav_mrdvr_discovery_testcase.c
*  Author               : Manjunath B
*  Originated           : 27/03/2012
*
*  Description          : Navigator Core-Droid Testcases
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
#include "nav_mrdvr_testcase.h"
#include "testsuite.h"


/* MACRO DECLERATIONS */
#define     TEST_NAVMRDVR_TIMEOUT_VALUE    (8)           /* Timeout value to find the devices from the network */
#define     TEST_NAVMRDVR_DELAY_IN_TICKS   (10 * 100)     /* Time Delay for 5 Secs in Tickes */
#define     TEST_NAVMRDVR_MAX_DEVICES      (10)           /* The maximum devices */
#define     TEST_NAVMRDVR_INVALID_VALUE    (99)           /* Some invalid value to pass in the TCs */
#define     TEST_NAVMRDVR_FILTER_STRING    ("NDS")        /* Device filter name */
#define     TEST_NAVMRDVR_INVALID_UDN_STR  ("*******")    /* Some invalid UDN string */
#define     TEST_NAVMRDVR_NAV_SESSIONS     (NAV_MAX_DISC_SESSIONS / 2)


/* ENUMS DECLERATIONS */
/* NONE */


/* STRUCTURE & UNION DECLERATIONS */

typedef struct test_navmrdvr_session_prop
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
    
}TEST_NAVMRDVR_SESSION_PROP;

typedef struct test_navmrdvr_parambag_values
{
    NAV_ULONG           testcase_id;                            /* Testcase-id */
    NAV_DISCOVERY_TYPE  discovery_type_device;                  /* Type of the device to discover */
    NAV_DEVICE_TYPE     navigator_type_device;                  /* Type of the navigator */
    NAV_ULONG           timeout_value;                          /* Timeout value */
    NAV_USHORT          num_of_device_filters;                  /* Number of device filter setting */
    NAV_UBYTE           *device_filter_string;//[NAV_MAX_STR_LEN];  /* UDN string */
    
}TEST_NAVMRDVR_PARAMBAG_VALUES;


/* GLOBAL VARIABLE DECLERATIONS */
/* NONE */


/* STATIC VARIABLE DECLERATIONS */

static NAV_OPERATION_HANDLE      f_test_navmrdvr_handle = NAV_INVALID_HANDLE;

static NAV_PARTIAL_DEVICE_INFO   f_test_navmrdvr_partial_info = {0};

static NAV_ULONG                 f_test_navmrdvr_device_num[TEST_NAVMRDVR_MAX_DEVICES];         /* variable to store the device nums from the cb func */

static NAV_USHORT                f_test_navmrdvr_device_count;                                  /* Total num of devices discovered */

static NAV_DEVICE_NOTIFY_TYPE    f_test_navmrdvr_device_notify_type[TEST_NAVMRDVR_MAX_DEVICES]; /* device notify type for the discovered devices */

static NAV_OPERATION_HANDLE      f_test_navmrdvr_discovery_handle[TEST_NAVMRDVR_MAX_DEVICES];   /* discovery handle gets from the cb func */

static NAV_OPERATION_HANDLE      f_test_navmrdvr_fail_handle[TEST_NAVMRDVR_MAX_DEVICES];        /* discovery handle gets from the cb func */

static NAV_DEVICE_NOTIFY_TYPE    f_test_navmrdvr_fail_notify_type[TEST_NAVMRDVR_MAX_DEVICES];   /* device notify type for the discovered devices */
    
static NAV_ULONG                 f_test_navmrdvr_fail_count;                                    /* Total num of failed in discovering devices */

static NAV_API_TYPE              f_test_navmrdvr_api_type[TEST_NAVMRDVR_MAX_DEVICES];           /* navigator type of the device */

static NAV_SESSION_TYPE          f_test_navmrdvr_session_type;                                  /* session type of the device */

static NAV_OPERATION_HANDLE      f_test_navmrdvr_session_handle;                                /* session handle gets from the cb func */
        
static NAV_USHORT                f_test_navmrdvr_properties_list;                               /* Number of devices gets the session properties */

static NAV_SESSION_PROPERTY      f_test_navmrdvr_properties;                                    /* Session prop of the device */

static TEST_NAVMRDVR_PARAMBAG_VALUES    f_test_navmrdvr_parambag_values[] = 
{
        /************* TESTCASE_ID ******/ /*** DISCOVERY_TYPE *********************//**DEVICE_TYPE***/ /*********** TIMEOUT_VALUE **********//********//******** DEVICE_FILTER STRING ********/
        
        {(NAV_ULONG)NAVMRDVR_TESTCASE_021, DLNA_DISCOVER_ALL,                          DLNA_DMP,       (NAV_ULONG)TEST_NAVMRDVR_TIMEOUT_VALUE,    1,  (NAV_UBYTE *)TEST_NAVMRDVR_FILTER_STRING},

        {(NAV_ULONG)NAVMRDVR_TESTCASE_022, (NAV_DISCOVERY_TYPE)TEST_NAVMRDVR_INVALID_VALUE, DLNA_DMP,  (NAV_ULONG)TEST_NAVMRDVR_TIMEOUT_VALUE,    1,  (NAV_UBYTE *)TEST_NAVMRDVR_FILTER_STRING},

        {(NAV_ULONG)NAVMRDVR_TESTCASE_023, DLNA_DISCOVER_DMS,                          DLNA_DMS,       (NAV_ULONG)TEST_NAVMRDVR_TIMEOUT_VALUE,    1,  (NAV_UBYTE *)TEST_NAVMRDVR_FILTER_STRING},

        {(NAV_ULONG)NAVMRDVR_TESTCASE_024, DLNA_DISCOVER_DMS, (NAV_DEVICE_TYPE)TEST_NAVMRDVR_INVALID_VALUE,(NAV_ULONG)TEST_NAVMRDVR_TIMEOUT_VALUE,1,  (NAV_UBYTE *)TEST_NAVMRDVR_FILTER_STRING},

        {(NAV_ULONG)NAVMRDVR_TESTCASE_025, DLNA_DISCOVER_DMS,                          DLNA_DMP,       0,                                         1,  (NAV_UBYTE *)TEST_NAVMRDVR_FILTER_STRING},

        {(NAV_ULONG)NAVMRDVR_TESTCASE_026, DLNA_DISCOVER_DMS,                          DLNA_DMP,       (NAV_ULONG)TEST_NAVMRDVR_TIMEOUT_VALUE,    0,  (NAV_UBYTE *)TEST_NAVMRDVR_FILTER_STRING},

        {(NAV_ULONG)NAVMRDVR_TESTCASE_027, DLNA_DISCOVER_DMS,                          DLNA_DMP,       (NAV_ULONG)TEST_NAVMRDVR_TIMEOUT_VALUE,    1,  (NAV_UBYTE *)"nds"},

        {(NAV_ULONG)NAVMRDVR_TESTCASE_028, DLNA_DISCOVER_DMS,                          DLNA_DMP,       (NAV_ULONG)TEST_NAVMRDVR_TIMEOUT_VALUE,    1,  (NAV_UBYTE *)""},
};


/* GLOBAL FUNCTION DECLERATIONS */
STATUS Test_NAVMRDVR_DiscoveryGetPartialDeviceInfo(
                            NAV_OPERATION_HANDLE    *discovery_handle,
                            NAV_PARTIAL_DEVICE_INFO *partial_device_info);

/* STATIC FUNCTION DECLERATIONS */
static NAV_API_STATUS Test_NAVMRDVR_DeviceDiscoveryCallBack(
                            NAV_OPERATION_HANDLE      discovery_session_handle,
                            NAV_ULONG                 device_number,
                            NAV_DEVICE_NOTIFY_TYPE    ntfy_type,
                            NAV_API_TYPE              api_type,
                            NAV_USHORT                upnp_error_code);

static NAV_API_STATUS Test_NAVMRDVR_DiscPropertiesCallBack(
                            NAV_SESSION_TYPE        session_type,
                            NAV_OPERATION_HANDLE    session_handle,
                            NAV_SESSION_PROPERTY    *properties,
                            NAV_USHORT              num_properties_requested);

static void Test_NAVMRDVR_DiscSetDefaultValues(void);

static void Test_NAVMRDR_DiscTestcaseExitDebug(
                            UBYTE  *func_name,
                            STATUS ret_status,
                            ULONG  testcase_id);

static STATUS Test_NAVMRDVR_DiscDestoryHandles(
                            PARAMBAG_PARAMETER_BAG  param_bag,
                            NAV_OPERATION_HANDLE    discovery_handle);

static NAV_API_STATUS Test_NAVMRDVR_DiscPropMemeoryAllocation(
                            void                       **device_info,
                            NAV_SESSION_PROPERTY       **session_properties,
                            TEST_NAVMRDVR_SESSION_PROP *test_session_prop,
                            NAV_USHORT                 no_of_devices);

static void Test_NAVMRDVR_DiscPropMemoryFree(
                            void                 *device_info,
                            NAV_SESSION_PROPERTY *session_properties);

static void Test_NAVMRDVR_DiscPrintSessionProperties(
                            NAV_DEVICE_INFO_REQUEST_TYPE type_of_request, 
                            void                         *tmp_ptr, 
                            USHORT                       no_of_devices);

static PARAMBAG_API_STATUS Test_NAVMRDVR_DiscSetParambagValues(PARAMBAG_PARAMETER_BAG * param_bag);

static NAV_API_STATUS Test_NAVMRDVR_DeviceDiscoveryValidation(
                            NAV_OPERATION_HANDLE   *discovery_handle,
                            NAV_DEVICE_NOTIFY_TYPE notify_type,
                            NAV_API_TYPE           api_type,
                            NAV_USHORT             num_sessions);

static STATUS Test_NAVMRDR_DiscDeviceInfoReqValidation(
                            NAV_SESSION_PROPERTY  *session_properties,
                            NAV_USHORT            dev_num);

static STATUS Test_NAVMRDR_DiscDeviceListReqCBValidation(TEST_NAVMRDVR_SESSION_PROP *test_session_prop);

static STATUS Test_NAVMRDR_DiscDeviceListPropValidation(
                            NAV_SESSION_PROPERTY *session_properties,
                            NAV_USHORT           req_count);

static STATUS Test_NAVMRDR_DiscDeviceInfoReqStrValidation(
                            NAV_SESSION_PROPERTY *session_properties,
                            NAV_UBYTE            *udn_str);

static NAV_API_STATUS Test_NAVMRDVR_DiscGetDeviceInfoReqt(TEST_NAVMRDVR_SESSION_PROP * test_session_prop);

static NAV_API_STATUS Test_NAVMRDVR_DiscGetDeviceListReqt(TEST_NAVMRDVR_SESSION_PROP * test_session_prop);

static NAV_API_STATUS Test_NAVMRDVR_DiscGetDeviceInfoReqtStr(TEST_NAVMRDVR_SESSION_PROP * test_session_prop);

static STATUS Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery(
                            NAV_OPERATION_HANDLE   *discovery_handle, 
                            PARAMBAG_PARAMETER_BAG *param_bag);

static STATUS Test_NAVMRDVR_DiscGetSystemUdnStr(
                            NAV_OPERATION_HANDLE   *discovery_handle,
                            NAV_UBYTE              *udn_str,
                            PARAMBAG_PARAMETER_BAG *param_bag);


/* STATIC FUNCTION IMPLEMENTATION */
/*lint -e717*/ /*lint -e40*/ /*lint -e64*/ /* These comments is to eliminate PCLint warnings */
/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_DeviceDiscoveryCallBack()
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
static NAV_API_STATUS Test_NAVMRDVR_DeviceDiscoveryCallBack(
                            NAV_OPERATION_HANDLE      discovery_session_handle,
                            NAV_ULONG                 device_number,
                            NAV_DEVICE_NOTIFY_TYPE    ntfy_type,
                            NAV_API_TYPE              api_type,
                            NAV_USHORT                upnp_error_code)
{
    upnp_error_code = upnp_error_code; /* pc lint 830 */

    if(device_number != 0)
    {
    	if(f_test_navmrdvr_device_count < TEST_NAVMRDVR_MAX_DEVICES)
    	{
        f_test_navmrdvr_discovery_handle[f_test_navmrdvr_device_count]   = discovery_session_handle;
        f_test_navmrdvr_api_type[f_test_navmrdvr_device_count]           = api_type;
        f_test_navmrdvr_device_num[f_test_navmrdvr_device_count]         = device_number;
        f_test_navmrdvr_device_notify_type[f_test_navmrdvr_device_count] = ntfy_type;
        f_test_navmrdvr_device_count++;
    }
    }
    else
    {
        f_test_navmrdvr_fail_handle[f_test_navmrdvr_fail_count]      = discovery_session_handle;
        f_test_navmrdvr_fail_notify_type[f_test_navmrdvr_fail_count] = ntfy_type;
        f_test_navmrdvr_fail_count++;
    }

    printf("\n<<<<<<<<<<<<<<<<<<<<<<<< DISCOVERY CALL BACK FUNC >>>>>>>>>>>>>>>>>>>>>>>>>>>>\n");
    printf("\t discovery_session_handle = [%lu]\n", discovery_session_handle);
    printf("\t device_number            = [%lu]\n", device_number);
    printf("\t api_type                 = [%u]\n", api_type);
    printf("\t ntfy_type                = [%u]\n", ntfy_type);
    printf("\t upnp_error_code          = [%u]\n", upnp_error_code);
    printf("<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n");
    
    return(NAV_STATUS_OK);  /* pc lint 533 */
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_DiscPropertiesCallBack()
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
static NAV_API_STATUS Test_NAVMRDVR_DiscPropertiesCallBack(
                            NAV_SESSION_TYPE        session_type,
                            NAV_OPERATION_HANDLE    session_handle,
                            NAV_SESSION_PROPERTY    *properties,
                            NAV_USHORT              num_properties_requested)
{
    f_test_navmrdvr_session_type        =  session_type;
    f_test_navmrdvr_session_handle      =  session_handle;
    f_test_navmrdvr_properties_list     =  num_properties_requested;

    if(NULL != properties)
    {
        memcpy(&f_test_navmrdvr_properties, properties, sizeof(NAV_SESSION_PROPERTY));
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
*  Function Name   : Test_NAVMRDVR_DiscSetDefaultValues()
*
*  Description     : Function to set the default values to the global/static 
*                    variables
*
*  Parameters      : NONE
*
*  Returns         : NONE
*
*******************************************************************************/
static void Test_NAVMRDVR_DiscSetDefaultValues()
{
    /************ Initialising dicovery CB values ***********/
    f_test_navmrdvr_device_count = 0;
    f_test_navmrdvr_fail_count   = 0;
    memset(f_test_navmrdvr_device_num,          0x00, sizeof(f_test_navmrdvr_device_num) * TEST_NAVMRDVR_MAX_DEVICES);
    memset(f_test_navmrdvr_device_notify_type,  0x00, sizeof(f_test_navmrdvr_device_notify_type) * TEST_NAVMRDVR_MAX_DEVICES);
    memset(f_test_navmrdvr_discovery_handle,    0x00, sizeof(f_test_navmrdvr_discovery_handle) * TEST_NAVMRDVR_MAX_DEVICES);
    memset(f_test_navmrdvr_api_type,            0x00, sizeof(f_test_navmrdvr_api_type) * TEST_NAVMRDVR_MAX_DEVICES);
    memset(f_test_navmrdvr_fail_handle,         0x00, sizeof(f_test_navmrdvr_fail_handle) * TEST_NAVMRDVR_MAX_DEVICES);
    memset(f_test_navmrdvr_fail_notify_type,    0x00, sizeof(f_test_navmrdvr_fail_notify_type) * TEST_NAVMRDVR_MAX_DEVICES);

    /************ Initialising properties CB values ***********/
    memset(&f_test_navmrdvr_properties, 0x00, sizeof(NAV_SESSION_PROPERTY));
    f_test_navmrdvr_session_type      = (NAV_SESSION_TYPE)TEST_NAVMRDVR_INVALID_VALUE;
    f_test_navmrdvr_session_handle    = 0;
    f_test_navmrdvr_properties_list   = 0;
    f_test_navmrdvr_properties.status = NAV_QUERY_STATUS_NOT_OK;
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDR_DiscTestcaseExitDebug()
*
*  Description     : Function to print the exit debug
*
*  Parameters      : [IN] UBYTE     *func_name 
*                    [IN] STATUS    ret_status
*
*  Returns         : NONE
*
*******************************************************************************/
static void Test_NAVMRDR_DiscTestcaseExitDebug(UBYTE  *func_name, 
                                               STATUS ret_status,
                                               ULONG  testcase_id)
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
*  Function Name   : Test_NAVMRDVR_DiscDestoryHandles()
*
*  Description     : Fuction to destroy/stop the handles
*
*  Parameters      : [IN] PARAMBAG_PARAMETER_BAG    param_bag
*                    [IN] NAV_OPERATION_HANDLE      discovery_handle
*
*  Returns         : STATUS - OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMRDVR_DiscDestoryHandles(
                                       PARAMBAG_PARAMETER_BAG  param_bag,
                                       NAV_OPERATION_HANDLE    discovery_handle)
{
    STATUS              status            = OK;
    PARAMBAG_API_STATUS parambag_status   = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS      navigator_status  = NAV_STATUS_NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_NAVMRDVR_DiscDestoryHandles", "ENTRY"));
    
    if(param_bag != PARAMBAG_INVALID_HANDLE)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMRDVR_DiscDestoryHandles", 
            "Destroying parambag, Parambag=[%u]", param_bag));
        
        /* To destroy the PARAMBAG */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscDestoryHandles", 
                "!!!!!PARAMBAG_API_ParameterBagDestroy--FAILED, parambag_status:[%u]", 
                parambag_status));
            status = NOT_OK;
        }
    }

    if(discovery_handle != NAV_INVALID_HANDLE)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMRDVR_DiscDestoryHandles", 
            "Stop Device Discovery, discovery_handle=[%u]", discovery_handle));

        /* API to stop the device discovery */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStop(discovery_handle);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscDestoryHandles",
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStop--FAILED, navigator_status:[%u]",
                navigator_status));
            status = NOT_OK;
        }
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMRDVR_DiscDestoryHandles", "EXIT, status=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_DiscPropMemeoryAllocation()
*
*  Description     : Function to Allocate memory to get session properies
*
*  Parameters      : [IN]   void                        **device_info
*                    [IN]   NAV_SESSION_PROPERTY        **session_properties
*                    [IN]   TEST_NAVMRDVR_SESSION_PROP  *test_session_prop
*                    [IN]   NAV_USHORT                  no_of_devices
*
*  Returns         : NAV_API_STATUS -> NAV_STATUS_OK / NAV_STATUS_NOT_OK
*
*******************************************************************************/
static NAV_API_STATUS Test_NAVMRDVR_DiscPropMemeoryAllocation(
                                void                       **device_info,
                                NAV_SESSION_PROPERTY       **session_properties,
                                TEST_NAVMRDVR_SESSION_PROP *test_session_prop,
                                NAV_USHORT                 no_of_devices)
{
    NAV_LONG                        out_size         = 0;
    NAV_API_STATUS                  navigator_status = NAV_STATUS_NOT_OK;
    NAV_DEVICE_INFO_REQUEST         *info_req_ptr    = NULL;
    NAV_DEVICE_LIST_REQUEST         *list_req_ptr    = NULL;
    NAV_DEVICE_INFO_REQUEST_STRING  *info_req_str    = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_NAVMRDVR_DiscPropMemeoryAllocation", 
        "STARTED, no_of_devices=[%u]", no_of_devices));

    do
    {
        if(test_session_prop == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscPropMemeoryAllocation", 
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
                    "Test_NAVMRDVR_DiscPropMemeoryAllocation", 
                    "!!!!!MEMORY ALLOCATION FAILED---info_req_ptr"));
                break;
            }
            memset(info_req_ptr, 0x00, sizeof(NAV_DEVICE_INFO_REQUEST));

            info_req_ptr->application_mem.allocated_memory = (void *) NAV_PORT_malloc(out_size);
            if(NULL == info_req_ptr->application_mem.allocated_memory)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "Test_NAVMRDVR_DiscPropMemeoryAllocation", 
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
                    "Test_NAVMRDVR_DiscPropMemeoryAllocation", 
                    "!!!!!MEMORY ALLOCATION FAILED---info_req_str"));
                break;
            }
            memset(info_req_str, 0x00, sizeof(NAV_DEVICE_INFO_REQUEST_STRING));

            info_req_str->application_mem.allocated_memory = (void *) NAV_PORT_malloc(out_size);
            if(NULL == info_req_str->application_mem.allocated_memory)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "Test_NAVMRDVR_DiscPropMemeoryAllocation", 
                    "!!!!!MEMORY ALLOCATION FAILED---(info_req_str->application_mem.allocated_memory)"));
                break;
            }
            memset((info_req_str->application_mem).allocated_memory, 0x00, out_size);

            *device_info = info_req_str;
            navigator_status = NAV_STATUS_OK;
        }

        if((NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST    == test_session_prop->session_prop_type) ||
           ((NAV_SESSION_PROPERTY_TYPE)TEST_NAVMRDVR_INVALID_VALUE == test_session_prop->session_prop_type))
        {
            list_req_ptr = (NAV_DEVICE_LIST_REQUEST *)NAV_PORT_malloc(sizeof(NAV_DEVICE_LIST_REQUEST));
            if(NULL == list_req_ptr)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "Test_NAVMRDVR_DiscPropMemeoryAllocation", 
                    "!!!!!MEMORY ALLOCATION FAILED---list_req_ptr"));
                break;
            }
            memset(list_req_ptr, 0x00, sizeof(NAV_DEVICE_LIST_REQUEST));

            list_req_ptr->application_mem.allocated_memory = (void *) NAV_PORT_malloc(out_size);
            if(NULL == list_req_ptr->application_mem.allocated_memory)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "Test_NAVMRDVR_DiscPropMemeoryAllocation", 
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
                    "Test_NAVMRDVR_DiscPropMemeoryAllocation", 
                    "!!!!!MEMORY ALLOCATION FAILED---session_properties"));
                navigator_status = NAV_STATUS_NOT_OK;
                break;
            }
            memset(*session_properties, 0x00, sizeof(NAV_SESSION_PROPERTY));
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMRDVR_DiscPropMemeoryAllocation", 
        "FINISHED, navigator_status=[%u]", navigator_status));

    return(navigator_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_DiscPropMemoryFree()
*
*  Description     : Function to free the memory for session prop
*
*  Parameters      : [IN]   void                    *device_info
*                    [IN]   NAV_SESSION_PROPERTY    *session_properties
*
*  Returns         : NONE
*
*******************************************************************************/
static void Test_NAVMRDVR_DiscPropMemoryFree(
                                    void                 *device_info,
                                    NAV_SESSION_PROPERTY *session_properties)
{
    NAV_DEVICE_INFO_REQUEST         *info_req_ptr = NULL;
    NAV_DEVICE_LIST_REQUEST         *list_req_ptr = NULL;
    NAV_DEVICE_INFO_REQUEST_STRING  *info_str_ptr = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_NAVMRDVR_DiscPropMemoryFree", "ENTRY"));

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
              ((NAV_SESSION_PROPERTY_TYPE)TEST_NAVMRDVR_INVALID_VALUE == session_properties->type))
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
        "Test_NAVMRDVR_DiscPropMemoryFree", "EXIT"));
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_DiscPrintSessionProperties()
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
static void Test_NAVMRDVR_DiscPrintSessionProperties(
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
            "Test_NAVMRDVR_DiscPrintSessionProperties", "!!!!!! NULL tmp_ptr"));
    }
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_DiscSetParambagValues()
*
*  Description     : Function to create the parambag & set the default values 
*                    for discovery
*
*  Parameters      : [IN] PARAMBAG_PARAMETER_BAG    *param_bag
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static PARAMBAG_API_STATUS Test_NAVMRDVR_DiscSetParambagValues(PARAMBAG_PARAMETER_BAG * param_bag)
{
    PARAMBAG_API_STATUS     parambag_status     = PARAMBAG_STATUS_NOT_OK;
    UBYTE                   indx                = 0;
    PARAMBAG_BAG_PARAMETER  discovery_params[4] = {{0}};
    NAV_DEVICE_FILTER       device_filter       = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_DiscSetParambagValues", "ENTRY"));

    do
    {
        if(NULL == param_bag)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscSetParambagValues", 
                "!!!!!PASSING NULL param_bag"));
            break;
        }

        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscSetParambagValues", 
                "!!!!!PARAMBAG_API_Create--FAILED, parambag_status:[%u]", 
                parambag_status));
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }

        device_filter.number_of_device_filters     = 1;
        device_filter.device_filters[0].string_len = sizeof(TEST_NAVMRDVR_FILTER_STRING);
        memcpy(device_filter.device_filters[0].string, TEST_NAVMRDVR_FILTER_STRING, sizeof(TEST_NAVMRDVR_FILTER_STRING));
    
        /* To add the device type */
        discovery_params[indx].type            = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
        discovery_params[indx].data_type       = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[indx].data.int_value  = (PARAMBAG_ULONG)DLNA_DISCOVER_DMS;
        indx++;

        /* To add the navigator type */
        discovery_params[indx].type            = (PARAMBAG_ULONG)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        discovery_params[indx].data_type       = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[indx].data.int_value  = (PARAMBAG_ULONG)DLNA_DMP;
        indx++;

        /* To add the timeout value for discovery */
        discovery_params[indx].type            = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
        discovery_params[indx].data_type       = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[indx].data.int_value  = TEST_NAVMRDVR_TIMEOUT_VALUE;
        indx++;

        /* To add the device filters to discover */
        discovery_params[indx].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_DEVICE_FILTER;
        discovery_params[indx].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        discovery_params[indx].data.aggr_data.data     = (void *)&device_filter;
        discovery_params[indx].data.aggr_data.data_len = sizeof(NAV_DEVICE_FILTER);
        indx++;

        /* Api to set parambag */
        parambag_status = PARAMBAG_API_SetParameter(*param_bag, 
                                                    discovery_params, indx);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscSetParambagValues",
                "!!!!!PARAMBAG_API_SetParameter--FAILED, parambag_status:[%u]", 
                parambag_status));
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMRDVR_DiscSetParambagValues", 
        "EXIT, parambag_status=[%u]", parambag_status));

    return(parambag_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_DiscSetParambagForRendererDevice()
*
*  Description     : Function to create a parambag & to set renderer device 
*                    for discovery
*
*  Parameters      : [IN] PARAMBAG_PARAMETER_BAG    *param_bag
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static PARAMBAG_API_STATUS Test_NAVMRDVR_DiscSetParambagForRendererDevice(PARAMBAG_PARAMETER_BAG * param_bag)
{
    PARAMBAG_API_STATUS     parambag_status     = PARAMBAG_STATUS_NOT_OK;
    UBYTE                   indx                = 0;
    PARAMBAG_BAG_PARAMETER  discovery_params[4] = {{0}};
    NAV_DEVICE_FILTER       device_filter       = {0};
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_DiscSetParambagForRendererDevice", "ENTRY"));

    do
    {
        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscSetParambagForRendererDevice", 
                "!!!!!PARAMBAG_API_Create--FAILED, parambag_status:[%u]", 
                parambag_status));
            break;
        }

        device_filter.number_of_device_filters        = 1;
        strcpy((char *)device_filter.device_filters[0].string, (char *)TEST_NAVMRDVR_FILTER_STRING);
        device_filter.device_filters[0].string_len    = sizeof(TEST_NAVMRDVR_FILTER_STRING);

        /* add the device type */
        discovery_params[indx].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
        discovery_params[indx].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[indx].data.int_value          = (PARAMBAG_ULONG)DLNA_DISCOVER_DMR;
        indx++;

        /* add the device type */
        discovery_params[indx].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        discovery_params[indx].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[indx].data.int_value          = (PARAMBAG_ULONG)DLNA_DMP;
        indx++;

        /* add the timeout value */
        discovery_params[indx].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
        discovery_params[indx].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[indx].data.int_value          = TEST_NAVMRDVR_TIMEOUT_VALUE;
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
                "Test_NAVMRDVR_DiscSetParambagForRendererDevice",
                "!!!!!PARAMBAG_API_SetParameter--FAILED, parambag_status:[%u]", 
                parambag_status));
                break;
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMRDVR_DiscSetParambagForRendererDevice", 
        "EXIT, parambag_status=[%u]", parambag_status));

    return(parambag_status);
}


/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_DiscSetParambagForInvalidDevice()
*
*  Description     : Function to create a parambag & to set invalid device type
*                    for discovery
*
*  Parameters      : [IN] PARAMBAG_PARAMETER_BAG    *param_bag
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static PARAMBAG_API_STATUS Test_NAVMRDVR_DiscSetParambagForInvalidDevice(PARAMBAG_PARAMETER_BAG * param_bag)
{
    PARAMBAG_API_STATUS     parambag_status     = PARAMBAG_STATUS_NOT_OK;
    UBYTE                   count               = 0;
    PARAMBAG_BAG_PARAMETER  discovery_params[4] = {{0}};
    NAV_DEVICE_FILTER       device_filter       = {0};
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_DiscSetParambagForInvalidDevice", "ENTRY"));

    do
    {
        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscSetParambagForInvalidDevice", 
                "!!!!!PARAMBAG_API_Create--FAILED, parambag_status:[%u]", 
                parambag_status));
            break;
        }

        device_filter.number_of_device_filters     = 1;
        device_filter.device_filters[0].string_len = sizeof(TEST_NAVMRDVR_FILTER_STRING);
        strcpy((char *)device_filter.device_filters[0].string, (char *)TEST_NAVMRDVR_FILTER_STRING);

        /* add the device type */
        discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
        discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[count].data.int_value          = (PARAMBAG_ULONG)TEST_NAVMRDVR_INVALID_VALUE;
        count++;

        /* add the device type */
        discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[count].data.int_value          = (PARAMBAG_ULONG)DLNA_DMP;
        count++;

        /* add the timeout value */
        discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
        discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[count].data.int_value          = TEST_NAVMRDVR_TIMEOUT_VALUE;
        count++;

        /* add the timeout value */
        discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_DEVICE_FILTER;
        discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        discovery_params[count].data.aggr_data.data     = (void *)&device_filter;
        discovery_params[count].data.aggr_data.data_len = sizeof(NAV_DEVICE_FILTER);
        count++;

        parambag_status = PARAMBAG_API_SetParameter(*param_bag, 
                                                    discovery_params, count);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscSetParambagForInvalidDevice",
                "!!!!!PARAMBAG_API_SetParameter--FAILED, parambag_status:[%u]", 
                parambag_status));
                break;
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMRDVR_DiscSetParambagForInvalidDevice", 
        "EXIT, parambag_status=[%u]", parambag_status));

    return(parambag_status);
}


/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_DiscSetParambagByIndxValues()
*
*  Description     : Function to create a parambag & to set global structure
*                    values
*
*  Parameters      : [IN] PARAMBAG_PARAMETER_BAG    *param_bag
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static PARAMBAG_API_STATUS Test_NAVMRDVR_DiscSetParambagByIndxValues(PARAMBAG_PARAMETER_BAG * param_bag,
                                                                     NAV_UBYTE                indx)
{
    PARAMBAG_API_STATUS     parambag_status     = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER  discovery_params[4] = {{0}};
    NAV_DEVICE_FILTER       device_filter       = {0};
    NAV_USHORT              count               = 0;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_DiscSetParambagByIndxValues", "ENTRY"));

    do
    {
        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscSetParambagByIndxValues", 
                "!!!!!PARAMBAG_API_Create--FAILED, parambag_status:[%u]", 
                parambag_status));
            break;
        }

        device_filter.number_of_device_filters   = f_test_navmrdvr_parambag_values[indx].num_of_device_filters;
        device_filter.device_filters->string_len = sizeof(f_test_navmrdvr_parambag_values[indx].device_filter_string);
        strcpy((char *)device_filter.device_filters->string, (char *)f_test_navmrdvr_parambag_values[indx].device_filter_string);

        /* add the device type */
        discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
        discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[count].data.int_value          = (PARAMBAG_ULONG)f_test_navmrdvr_parambag_values[indx].discovery_type_device;
        count++;

        /* add the device type */
        discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[count].data.int_value          = (PARAMBAG_ULONG)f_test_navmrdvr_parambag_values[indx].navigator_type_device;
        count++;

        /* add the timeout value */
        discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
        discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
        discovery_params[count].data.int_value          = f_test_navmrdvr_parambag_values[indx].timeout_value;
        count++;

        /* add the timeout value */
        discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_DEVICE_FILTER;
        discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        discovery_params[count].data.aggr_data.data     = (void *)&device_filter;
        discovery_params[count].data.aggr_data.data_len = sizeof(NAV_DEVICE_FILTER);
        count++;
        
        parambag_status = PARAMBAG_API_SetParameter(*param_bag, 
                                                    discovery_params, count);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscSetParambagByIndxValues",
                "!!!!!PARAMBAG_API_SetParameter--FAILED, parambag_status:[%u]", 
                parambag_status));
                break;
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMRDVR_DiscSetParambagByIndxValues", 
        "EXIT, parambag_status=[%u]", parambag_status));

    return(parambag_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_DeviceDiscoveryValidation()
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
static NAV_API_STATUS Test_NAVMRDVR_DeviceDiscoveryValidation(
                                    NAV_OPERATION_HANDLE   *discovery_handle,
                                    NAV_DEVICE_NOTIFY_TYPE notify_type,
                                    NAV_API_TYPE           api_type,
                                    NAV_USHORT             num_sessions)
{
    NAV_API_STATUS navigator_status = NAV_STATUS_NOT_OK;
    USHORT         count            = 0;
    USHORT         session_count    = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_DeviceDiscoveryValidation", "ENTRY"));

    if(NULL != discovery_handle)
    {
        if(0 == f_test_navmrdvr_device_count)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DeviceDiscoveryValidation", 
                "!!!!!No devices present, device_count=%u",
                f_test_navmrdvr_device_count));
        }
        
        for(count = 0; count < f_test_navmrdvr_device_count; count++)
        {
            for(session_count = 0; session_count < num_sessions; session_count++)
            {
                if(f_test_navmrdvr_discovery_handle[count] == discovery_handle[session_count])
                {   
                    navigator_status = NAV_STATUS_OK;
                    break;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "Test_NAVMRDVR_DeviceDiscoveryValidation", 
                    "!!!!!SESSION HANDLE MISMATCH, f_test_navmrdvr_discovery_handle=[%u], discovery_handle=[%u]",
                    f_test_navmrdvr_discovery_handle[count], 
                    discovery_handle[session_count]));
                    navigator_status = NAV_STATUS_NOT_OK;
                }
            }
            
            if((navigator_status == NAV_STATUS_OK)                        &&
               ((NAV_DEV_ADDED_COMPATIBLE == f_test_navmrdvr_device_notify_type[count]) || (NAV_DEV_RETRIEVE_LIST == f_test_navmrdvr_device_notify_type[count])) &&
               (api_type         == f_test_navmrdvr_api_type[count])      &&
               (0                != f_test_navmrdvr_device_num[count]))
            {
                navigator_status = NAV_STATUS_OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "Test_NAVMRDVR_DeviceDiscoveryValidation", 
                    "<<<<<DEVICE_NUM=[%u]>>>>", 
                    f_test_navmrdvr_device_num[count]));
                
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "Test_NAVMRDVR_DeviceDiscoveryValidation", 
                    "EXP_VALUES, discovery_handle=[%u], notify_type=[%u], api_type=[%u]",
                    discovery_handle, notify_type, api_type));

                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "Test_NAVMRDVR_DeviceDiscoveryValidation", 
                    "ACT_VALUES, discovery_handle=[%u], notify_type=[%u], api_type=[%u]",
                    f_test_navmrdvr_discovery_handle[count],
                    f_test_navmrdvr_device_notify_type[count],
                    f_test_navmrdvr_api_type[count]));
                
                navigator_status = NAV_STATUS_NOT_OK;
                break;
            }
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMRDVR_DeviceDiscoveryValidation", 
            "!!!!!NULL discovery_handle"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMRDVR_DeviceDiscoveryValidation", 
        "EXIT, navigator_status=[%u]", navigator_status));
    
    return(navigator_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDR_DiscDeviceInfoReqValidation()
*
*  Description     : Function to validate the testcase from the session props
*
*  Parameters      : [IN] NAV_SESSION_PROPERTY *session_properties,
*                    [IN] NAV_USHORT           dev_num
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMRDR_DiscDeviceInfoReqValidation(
                                        NAV_SESSION_PROPERTY *session_properties,
                                        NAV_USHORT           dev_num)
{
    NAV_DEVICE_INFO_REQUEST     *device_info        = NULL;
    NAV_DEVICE                  *complete_info_ptr  = NULL;
    NAV_PARTIAL_DEVICE_INFO     *partial_info_ptr   = NULL;
    STATUS                      status              = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_NAVMRDR_DiscDeviceInfoReqValidation", "ENTRY"));

    do
    {
        if(session_properties->status != NAV_QUERY_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDR_DiscDeviceInfoReqValidation",
                "!!!! Query Status Failed, Query_status=[%u]", 
                session_properties->status));
            break;
        }

        device_info = (NAV_DEVICE_INFO_REQUEST *)session_properties->data.aggr_data.data;

        /* Fun to print the session properties */
        Test_NAVMRDVR_DiscPrintSessionProperties(device_info->type_of_request, 
                                    device_info->application_mem.allocated_memory, 
                                    1);

        if(device_info->type_of_request == NAV_DEVICE_INFO_COMPLETE)
        {
            complete_info_ptr = (NAV_DEVICE *)device_info->application_mem.allocated_memory;

            if((complete_info_ptr->device_number == dev_num) &&
               (!strcmp((char *)complete_info_ptr->device.manufacturer_name, (char *)TEST_NAVMRDVR_FILTER_STRING)) &&
               (complete_info_ptr->upnp_wrap_client_handle != 0))
            {
                status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMRDR_DiscDeviceInfoReqValidation",
                    "!!!!!NAV_DEVICE_INFO_COMPLETE: EXP VALUES ===> device_number=[%u], manufacturer_name=[%s], upnp_wrap_client_handle=[!0]",
                    dev_num, (char *)TEST_NAVMRDVR_FILTER_STRING));

                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "Test_NAVMRDR_DiscDeviceInfoReqValidation",
                    "!!!!!NAV_DEVICE_INFO_COMPLETE: ACT VALUES ===> device_number=[%u], manufacturer_name=[%s], upnp_wrap_client_handle=[%u]",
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
               (!strcmp((char *)partial_info_ptr->manufacturer_name, (char *)TEST_NAVMRDVR_FILTER_STRING)) &&
               (partial_info_ptr->upnp_wrap_client_handle != 0))
            {
                status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMRDR_DiscDeviceInfoReqValidation",
                    "NAV_DEVICE_INFO_PARTIAL: EXP VALUES ===> device_number=[%u], manufacturer_name=[%s], upnp_wrap_client_handle=[!0]",
                    dev_num, (char *)TEST_NAVMRDVR_FILTER_STRING));

                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "Test_NAVMRDR_DiscDeviceInfoReqValidation",
                    "NAV_DEVICE_INFO_PARTIAL: ACT VALUES ===> device_number=[%u], manufacturer_name=[%s], upnp_wrap_client_handle=[%u]",
                    partial_info_ptr->device_number, 
                    partial_info_ptr->manufacturer_name,
                    partial_info_ptr->upnp_wrap_client_handle));
                break;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDR_DiscDeviceInfoReqValidation",
                "!!!! Invalid type_of_request, [%u]", 
                device_info->type_of_request));
            break;
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMRDR_DiscDeviceInfoReqValidation", 
        "EXIT, status=[%u]", status));

    return(status);
}


/*******************************************************************************
*
*  Function Name   : Test_NAVMRDR_DiscDeviceListReqCBValidation()
*
*  Description     : Function to validate the testcase from the prop callback 
*                    values
*
*  Parameters      : [IN] TEST_NAVMRDVR_SESSION_PROP *test_session_prop
*
*  Returns         : STATUS -> NOT_OK / OK
*
*******************************************************************************/
static STATUS Test_NAVMRDR_DiscDeviceListReqCBValidation(TEST_NAVMRDVR_SESSION_PROP *test_session_prop)
{
    STATUS                  ret_status   = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDR_DiscDeviceListReqCBValidation", "ENTRY"));

    if(NULL != test_session_prop)
    {
        if((test_session_prop->query_status      == f_test_navmrdvr_properties.status)&&
           (test_session_prop->discovery_handle  == f_test_navmrdvr_session_handle)   &&
           (test_session_prop->session_type      == f_test_navmrdvr_session_type)     &&
           (test_session_prop->req_count         == f_test_navmrdvr_properties_list)  &&
           (test_session_prop->session_prop_type == f_test_navmrdvr_properties.type))
        {
            ret_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDR_DiscDeviceListReqCBValidation", 
                "!!!!!Property validation is failed in CallBack func"));
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "Test_NAVMRDR_DiscDeviceListReqCBValidation",
            "EXP VALUES ===> query_status=[%u], session_prop_type=[%u], discovery_handle=[%u], session_type=[%u], num_of_prop=[%u]",
            (USHORT)test_session_prop->query_status,
            test_session_prop->session_prop_type,
            test_session_prop->discovery_handle, 
            test_session_prop->session_type, 
            test_session_prop->req_count));

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "Test_NAVMRDR_DiscDeviceListReqCBValidation",
            "ACT VALUES ===> query_status=[%u], session_prop_type=[%u], discovery_handle=[%u], session_type=[%u], num_of_prop=[%u]",
            f_test_navmrdvr_properties.status,
            f_test_navmrdvr_properties.type,
            f_test_navmrdvr_session_handle, 
            f_test_navmrdvr_session_type, 
            f_test_navmrdvr_properties_list));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
            "Test_NAVMRDR_DiscDeviceListReqCBValidation", 
            "!!!!!NULL test_session_prop"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDR_DiscDeviceListReqCBValidation", 
        "EXIT, ret_status=[%u]", ret_status));

    return(ret_status);

}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDR_DiscDeviceListPropValidation()
*
*  Description     : Function to validate the TC by the list property
*
*  Parameters      : [IN] NAV_SESSION_PROPERTY         *session_properties
*                    [IN] TEST_NAVMRDVR_SESSION_PROP   *test_session_pro
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMRDR_DiscDeviceListPropValidation(
                                NAV_SESSION_PROPERTY *session_properties,
                                NAV_USHORT           req_count)
{
    NAV_DEVICE_LIST_REQUEST *device_info       = NULL;
    NAV_DEVICE              *complete_info_ptr = NULL;
    NAV_PARTIAL_DEVICE_INFO *partial_info_ptr  = NULL;
    STATUS                  status             = NOT_OK;
    NAV_USHORT              count              = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_NAVMRDR_DiscDeviceListPropValidation", "ENTRY"));

    do
    {
        if(NULL == session_properties)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDR_DiscDeviceListPropValidation",
                "!!!! NULL session_properties"));
            break;
        }

        if(session_properties->status != NAV_QUERY_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDR_DiscDeviceListPropValidation",
                "!!!! Query Status Failed, Query_status=[%u]", 
                session_properties->status));
            break;
        }

        device_info = (NAV_DEVICE_LIST_REQUEST *)(session_properties->data.aggr_data.data);

        if(NULL == device_info)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDR_DiscDeviceListPropValidation",
                "!!!! NULL device_info"));
            break;
        }

        if(NULL == device_info->application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDR_DiscDeviceListPropValidation",
                "!!!! NULL device_info->application_mem.allocated_memory"));
            break;
        }

        /* Fun to print the session properties */
        Test_NAVMRDVR_DiscPrintSessionProperties(device_info->type_of_request, 
                                    device_info->application_mem.allocated_memory, 
                                    req_count);

        if(device_info->type_of_request == NAV_DEVICE_INFO_COMPLETE)
        {
            complete_info_ptr = (NAV_DEVICE *)device_info->application_mem.allocated_memory;

            for(count = 0; count < req_count; count++)
            {
                if((!strcmp((char *)complete_info_ptr->device.manufacturer_name, (char *)TEST_NAVMRDVR_FILTER_STRING)) &&
                   (complete_info_ptr->device_number           != 0) &&
                   (complete_info_ptr->upnp_wrap_client_handle != 0))
                {
                    status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_NAVMRDR_DiscDeviceListPropValidation",
                        "NAV_DEVICE_INFO_COMPLETE: EXP VALUES ===> count=[%u] ==> device_number=[!0], manufacturer_name=[%s], upnp_wrap_client_handle=[!0]",
                        count, (char *)TEST_NAVMRDVR_FILTER_STRING));

                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                        "Test_NAVMRDR_DiscDeviceListPropValidation",
                        "NAV_DEVICE_INFO_COMPLETE: ACT VALUES ===> count=[%u] ==> device_number=[%u], manufacturer_name=[%s], upnp_wrap_client_handle=[%u]",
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
                if((!strcmp((char *)partial_info_ptr->manufacturer_name, (char *)TEST_NAVMRDVR_FILTER_STRING)) &&
                   (partial_info_ptr->device_number           != 0) &&
                   (partial_info_ptr->upnp_wrap_client_handle != 0))
                {
                    status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                        "Test_NAVMRDR_DiscDeviceListPropValidation",
                        "NAV_DEVICE_INFO_PARTIAL: EXP VALUES ===> count=[%u] ==> device_number=[!0], manufacturer_name=[%s], upnp_wrap_client_handle=[!0]",
                        count, (char *)TEST_NAVMRDVR_FILTER_STRING));

                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                        "Test_NAVMRDR_DiscDeviceListPropValidation",
                        "NAV_DEVICE_INFO_PARTIAL: ACT VALUES ===> count=[%u] ==> device_number=[%u], manufacturer_name=[%s], upnp_wrap_client_handle=[%u]",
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
                "Test_NAVMRDR_DiscDeviceListPropValidation",
                "!!!! Invalid type_of_request, [%u]", 
                device_info->type_of_request));
            break;
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMRDR_DiscDeviceListPropValidation", 
        "EXIT, status=[%u]", status));

    return(status);
}


/*******************************************************************************
*
*  Function Name   : Test_NAVMRDR_DiscDeviceInfoReqStrValidation()
*
*  Description     : Func to validate the TC for its UDN string
*
*  Parameters      : [IN] NAV_SESSION_PROPERTY          *session_properties,
*                    [IN] TEST_NAVMRDVR_SESSION_PROP    *test_session_prop
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMRDR_DiscDeviceInfoReqStrValidation(
                                NAV_SESSION_PROPERTY *session_properties,
                                NAV_UBYTE            *udn_str)
{
    STATUS                          status             = NOT_OK;
    NAV_DEVICE_INFO_REQUEST_STRING  *device_info       = NULL;
    NAV_DEVICE                      *complete_info_ptr = NULL;
    NAV_PARTIAL_DEVICE_INFO         *partial_info_ptr  = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_NAVMRDR_DiscDeviceInfoReqStrValidation", "ENTRY"));
    
    do
    {
        if((NULL == session_properties) || (NULL == udn_str))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDR_DiscDeviceInfoReqStrValidation",
                "!!!! NULL session_properties (or) udn_str"));
            break;
        }

        if(session_properties->status != NAV_QUERY_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDR_DiscDeviceInfoReqStrValidation",
                "!!!! Query Status Failed, Query_status=[%u]", 
                session_properties->status));
            break;
        }

        device_info = (NAV_DEVICE_INFO_REQUEST_STRING *)(session_properties->data.aggr_data.data);

        if(NULL == device_info)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDR_DiscDeviceInfoReqStrValidation",
                "!!!! NULL device_info"));
            break;
        }

        if(NULL == device_info->application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDR_DiscDeviceInfoReqStrValidation",
                "!!!! NULL device_info->application_mem.allocated_memory"));
            break;
        }

        /* Fun to print the session properties */
        Test_NAVMRDVR_DiscPrintSessionProperties(device_info->type_of_request, 
                                    device_info->application_mem.allocated_memory, 
                                    1);

        if(device_info->type_of_request == NAV_DEVICE_INFO_COMPLETE)
        {
            complete_info_ptr = (NAV_DEVICE *)device_info->application_mem.allocated_memory;

            if((!strcmp((char *)complete_info_ptr->device.udn, (char *)udn_str)) &&
               (!strcmp((char *)complete_info_ptr->device.manufacturer_name, (char *)TEST_NAVMRDVR_FILTER_STRING)) &&
               (complete_info_ptr->device_number           != 0) &&
               (complete_info_ptr->upnp_wrap_client_handle != 0))
            {
                status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMRDR_DiscDeviceInfoReqStrValidation",
                    "NAV_DEVICE_INFO_COMPLETE: EXP VALUES ===> UDN=[%s], device_number=[!0], manufacturer_name=[%s], upnp_wrap_client_handle=[!0]",
                    (char *)udn_str, (char *)TEST_NAVMRDVR_FILTER_STRING));

                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "Test_NAVMRDR_DiscDeviceInfoReqStrValidation",
                    "NAV_DEVICE_INFO_COMPLETE: ACT VALUES ===> UDN=[%s], device_number=[%u], manufacturer_name=[%s], upnp_wrap_client_handle=[%u]",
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
               (!strcmp((char *)partial_info_ptr->manufacturer_name, (char *)TEST_NAVMRDVR_FILTER_STRING)) &&
               (partial_info_ptr->device_number           != 0) &&
               (partial_info_ptr->upnp_wrap_client_handle != 0))
            {
                status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                    "Test_NAVMRDR_DiscDeviceInfoReqStrValidation",
                    "NAV_DEVICE_INFO_PARTIAL: EXP VALUES ===> UDN=[%s], device_number=[!0], manufacturer_name=[%s], upnp_wrap_client_handle=[!0]",
                    (char *)udn_str, (char *)TEST_NAVMRDVR_FILTER_STRING));

                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "Test_NAVMRDR_DiscDeviceInfoReqStrValidation",
                    "NAV_DEVICE_INFO_PARTIAL: ACT VALUES ===> UDN=[%s], device_number=[%u], manufacturer_name=[%s], upnp_wrap_client_handle=[%u]",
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
                "Test_NAVMRDR_DiscDeviceInfoReqStrValidation",
                "!!!! Invalid type_of_request, [%u]", 
                device_info->type_of_request));
            break;
        }

    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMRDR_DiscDeviceInfoReqStrValidation",
        "EXIT, status=[%u]", status));
    
    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_DiscGetDeviceInfoReqt
*
*  Description     : Function to get the session properties from the dev num
*
*  Parameters      : [IN] TEST_NAVMRDVR_SESSION_PROP *test_session_prop
*
*  Returns         : NAV_API_STATUS -> NAV_STATUS_OK / NAV_STATUS_NOT_OK
*
*******************************************************************************/
static NAV_API_STATUS Test_NAVMRDVR_DiscGetDeviceInfoReqt(TEST_NAVMRDVR_SESSION_PROP * test_session_prop)
{
    STATUS                  status              = NOT_OK;
    NAV_DEVICE_INFO_REQUEST *device_info        = NULL;
    NAV_SESSION_PROPERTY    *session_properties = NULL;
    NAV_API_STATUS          navigator_status    = NAV_STATUS_NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_NAVMRDVR_DiscGetDeviceInfoReqt", "ENTRY"));

    do
    {
        if(NULL == test_session_prop)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscGetDeviceInfoReqt",
                "!!!!!NULL test_session_prop"));
            break;
        }

        /* Func to allocate memory to get session prop */
        navigator_status = Test_NAVMRDVR_DiscPropMemeoryAllocation(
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
            "Test_NAVMRDVR_DiscGetDeviceInfoReqt", 
            "NAVIGATOR_API_GetSessionProperties() CALLED"));
        
        /* API to get session properties of the device */
        navigator_status = NAVIGATOR_API_GetSessionProperties(
                                            test_session_prop->session_type,
                                            test_session_prop->discovery_handle, 
                                            session_properties,
                                            test_session_prop->num_of_propt_req, 
                                            Test_NAVMRDVR_DiscPropertiesCallBack);

        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscGetDeviceInfoReqt", 
                "$$$$$ NAVIGATOR_API_GetSessionProperties --- navigator_status=[%u]",
                navigator_status));
            break;
        }

        if(test_session_prop->query_status != session_properties->status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscGetDeviceInfoReqt", 
                "$$$$$ query_status --- Exp:%u, Act:%u",
                test_session_prop->query_status, session_properties->status));
            navigator_status = NAV_STATUS_NOT_OK;
            break;
        }

        if(session_properties->status == NAV_QUERY_STATUS_OK)
        {
            /* Func to validate the TC */
            status = Test_NAVMRDR_DiscDeviceInfoReqValidation(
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
    Test_NAVMRDVR_DiscPropMemoryFree(device_info, session_properties);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMRDVR_DiscGetDeviceInfoReqt", "EXIT, navigator_status=[%u]",
        navigator_status));

    return(navigator_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_DiscGetDeviceListReqt()
*
*  Description     : Function to get session properties for the list of devices
*
*  Parameters      : [IN] TEST_NAVMRDVR_SESSION_PROP *test_session_prop
*
*  Returns         : NAV_API_STATUS -> NAV_STATUS_OK / NAV_STATUS_NOT_OK
*
*******************************************************************************/
static NAV_API_STATUS Test_NAVMRDVR_DiscGetDeviceListReqt(TEST_NAVMRDVR_SESSION_PROP * test_session_prop)
{
    STATUS                  status              = NOT_OK;
    NAV_API_STATUS          navigator_status    = NAV_STATUS_NOT_OK;
    NAV_DEVICE_LIST_REQUEST *device_info        = NULL;
    NAV_SESSION_PROPERTY    *session_properties = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_NAVMRDVR_DiscGetDeviceListReqt", "ENTRY"));

    do
    {
        if(NULL == test_session_prop)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscGetDeviceListReqt",
                "!!!!!NULL test_session_prop"));
            break;
        }

        /* Func to allocate memory to get session prop */
        navigator_status = Test_NAVMRDVR_DiscPropMemeoryAllocation(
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
            "Test_NAVMRDVR_DiscGetDeviceListReqt",
            "NAVIGATOR_API_GetSessionProperties() CALLED"));
        
        /* API to get session properties of the device */
        navigator_status = NAVIGATOR_API_GetSessionProperties(
                                          test_session_prop->session_type,
                                          test_session_prop->discovery_handle, 
                                          session_properties,
                                          test_session_prop->num_of_propt_req, 
                                          Test_NAVMRDVR_DiscPropertiesCallBack);

        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscGetDeviceListReqt", 
                "$$$$$ NAVIGATOR_API_GetSessionProperties---Doesnt return NAV_QUERY_STATUS_ASYNC, navigator_status=[%u]",
                navigator_status));
            break;
        }

        /* Pend semaphore until to get session properties callback */
        CoreDroidSemPend(TEST_NAVMRDVR_DELAY_IN_TICKS);
        OSTimeDly(50);

        if(test_session_prop->query_status != session_properties->status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscGetDeviceListReqt", 
                "$$$$$ Query_status FAILED --- Exp:%u, Act:%u",
                test_session_prop->query_status, session_properties->status));
            navigator_status = NAV_STATUS_NOT_OK;
            break;
        }

        if(session_properties->status == NAV_QUERY_STATUS_OK)
        {
            /* Function to validate the TC by the list property */
            status = Test_NAVMRDR_DiscDeviceListPropValidation(
                                            session_properties,
                                            f_test_navmrdvr_properties_list);
            if(OK != status)
            {
                navigator_status = NAV_STATUS_NOT_OK;
                break;
            }

            /* Function to validate the TC by the list property from the Callback */
            status = Test_NAVMRDR_DiscDeviceListPropValidation(
                                            &f_test_navmrdvr_properties,
                                            f_test_navmrdvr_properties_list);
            if(OK != status)
            {
                navigator_status = NAV_STATUS_NOT_OK;
                break;
            }
        }

        navigator_status = NAV_STATUS_OK;

    }while(0);

    /* Free the allocated memory */
    Test_NAVMRDVR_DiscPropMemoryFree(device_info, session_properties);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMRDVR_DiscGetDeviceListReqt", "EXIT, navigator_status:%u",
        navigator_status));

    return(navigator_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_DiscGetDeviceInfoReqtStr()
*
*  Description     : Function to get the session properties from the dev UDN str
*
*  Parameters      : [IN] TEST_NAVMRDVR_SESSION_PROP *test_session_prop
*
*  Returns         : NAV_API_STATUS -> NAV_STATUS_OK / NAV_STATUS_NOT_OK
*
*******************************************************************************/
static NAV_API_STATUS Test_NAVMRDVR_DiscGetDeviceInfoReqtStr(TEST_NAVMRDVR_SESSION_PROP * test_session_prop)
{
    STATUS                         status              = NOT_OK;
    NAV_API_STATUS                 navigator_status    = NAV_STATUS_NOT_OK;
    NAV_DEVICE_INFO_REQUEST_STRING *device_info        = NULL;
    NAV_SESSION_PROPERTY           *session_properties = NULL;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_NAVMRDVR_DiscGetDeviceInfoReqtStr", "ENTRY"));

    do
    {
        if(NULL == test_session_prop)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscGetDeviceInfoReqtStr", 
                "!!!!!NULL test_session_prop"));
            break;
        }

        /* Func to allocate memory to get session prop */
        navigator_status = Test_NAVMRDVR_DiscPropMemeoryAllocation(
                                                        (void *)&device_info,
                                                        &session_properties,
                                                        test_session_prop, 1);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        memcpy(device_info->device_string, test_session_prop->udn_str, sizeof(test_session_prop->udn_str));
        device_info->type_of_request = test_session_prop->reqt_type;

        session_properties->type                    = test_session_prop->session_prop_type;
        session_properties->data.aggr_data.data     = (void *)device_info;
        session_properties->data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST_STRING);
            
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscGetDeviceInfoReqtStr", 
                "NAVIGATOR_API_GetSessionProperties() CALLED"));
        
        /* API to get session properties of the device */
        navigator_status = NAVIGATOR_API_GetSessionProperties(
                                      test_session_prop->session_type,
                                      test_session_prop->discovery_handle, 
                                      session_properties,
                                      test_session_prop->num_of_propt_req, 
                                      Test_NAVMRDVR_DiscPropertiesCallBack);

        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscGetDeviceInfoReqtStr", 
                "$$$$$ NAVIGATOR_API_GetSessionProperties --- navigator_status=[%u]",
                navigator_status));
            break;
        }

        if(test_session_prop->query_status != session_properties->status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscGetDeviceInfoReqtStr", 
                "!!!!! query_status Failed --- Exp:%u, Act:%u",
                test_session_prop->query_status, session_properties->status));
            navigator_status = NAV_STATUS_NOT_OK;
            break;
        }

        if(test_session_prop->query_status == NAV_QUERY_STATUS_OK)
        {
            /* Func to validate the TC for its UDN string */
            status = Test_NAVMRDR_DiscDeviceInfoReqStrValidation(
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
    Test_NAVMRDVR_DiscPropMemoryFree(device_info,session_properties);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMRDVR_DiscGetDeviceInfoReqtStr", "EXIT, navigator_status=[%u]",
        navigator_status));

    return(navigator_status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery()
*
*  Description     : Function to get the session properties from the dev UDN str
*
*  Parameters      : [IN] NAV_OPERATION_HANDLE     *discovery_handle, 
*                    [IN] PARAMBAG_PARAMETER_BAG   *param_bag
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery(
                                     NAV_OPERATION_HANDLE   *discovery_handle, 
                                     PARAMBAG_PARAMETER_BAG *param_bag)
{
    STATUS                 status            = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status   = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery", "ENTRY"));

    do
    {
        if(NULL == discovery_handle)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery", 
                "!!!!!NULL discovery_handle"));
            break;
        }
        
        /* To create the parameter bag & set the default values for discovery */
        parambag_status = Test_NAVMRDVR_DiscSetParambagValues(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
            "Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery", 
            "<<<<<<<DEVICE DISCOVERY STARTED>>>>>>> --- NAVIGATOR_API_DeviceDiscoveryStart()"));
        
        /* API to start the MRDVR device discovery */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                        discovery_handle,
                                        *param_bag, 
                                        Test_NAVMRDVR_DeviceDiscoveryCallBack);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery",
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart--FAILED, navigator_status:[%u]",
                navigator_status));
            break;
        }

        /* Delay to get server lists */
        OSTimeDly(TEST_NAVMRDVR_DELAY_IN_TICKS);

        /* break from the loop if API is fail to discover MRDVR devices */
        if(f_test_navmrdvr_device_count == 0)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery",
                "!!!!!NO DEVICES DISCOVERED, f_test_device_count=[%u]",
                f_test_navmrdvr_device_count));
            break;
        }

        status = OK;
        
    }while(0);
    
    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery", "EXIT, status=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_DiscGetSystemUdnStr()
*
*  Description     : Function to discover the devices & to get the UDN string
*                    of the device
*
*  Parameters      : [IN]  NAV_OPERATION_HANDLE     *discovery_handle,
*                    [OUT] NAV_UBYTE                *udn_str,
*                    [IN]  PARAMBAG_PARAMETER_BAG   *param_bag
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
static STATUS Test_NAVMRDVR_DiscGetSystemUdnStr(
                                    NAV_OPERATION_HANDLE   * discovery_handle,
                                    NAV_UBYTE              * udn_str,
                                    PARAMBAG_PARAMETER_BAG * param_bag)
{
    STATUS                      ret_status          = NOT_OK;
    STATUS                      status              = NOT_OK;
    NAV_API_STATUS              navigator_status    = NAV_STATUS_NOT_OK;
    USHORT                      count               = 0;
    TEST_NAVMRDVR_SESSION_PROP  test_session_prop   = {0};
    NAV_PARTIAL_DEVICE_INFO     *partial_info_ptr   = NULL;
    NAV_DEVICE_INFO_REQUEST     *device_info        = NULL;
    NAV_SESSION_PROPERTY        *session_properties = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "Test_NAVMRDVR_DiscGetSystemUdnStr", "ENTRY"));

    do
    {
        if(udn_str == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_DiscGetSystemUdnStr", "!!!!!! Null udn_str"));
            break;
        }
        
        /* Func to discover the MRDVR servers */
        status = Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery(discovery_handle, 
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
        test_session_prop.dev_num           = f_test_navmrdvr_device_num[count];

        /* Func to allocate memory to get session prop */
        navigator_status = Test_NAVMRDVR_DiscPropMemeoryAllocation(
                                                (void *)&device_info, 
                                                &session_properties, 
                                                &test_session_prop, 1);
        if(NAV_STATUS_OK != navigator_status)
        {
           break;
        }

        device_info->device_number   =  f_test_navmrdvr_device_num[count];
        device_info->type_of_request =  NAV_DEVICE_INFO_PARTIAL;

        session_properties->type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
        session_properties->data.aggr_data.data     = (void *)device_info;
        session_properties->data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
           "Test_NAVMRDVR_DiscGetSystemUdnStr", 
           "NAVIGATOR_API_GetSessionProperties() Called to get the UDN Str"));

        /* API to get session properties of the device */
        navigator_status = NAVIGATOR_API_GetSessionProperties(
                                         NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                         *discovery_handle,
                                         session_properties,
                                         1,
                                         Test_NAVMRDVR_DiscPropertiesCallBack);
        if((NAV_STATUS_OK != navigator_status) ||
           (NAV_QUERY_STATUS_OK != session_properties->status))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_DiscGetSystemUdnStr", 
                "!!!!!!NAVIGATOR_API_GetSessionProperties Failed, navigator_status=[%u], Query_status=[%u]",
                navigator_status, session_properties->status));
            break;
        }

        device_info = (NAV_DEVICE_INFO_REQUEST *)(session_properties->data.aggr_data.data);
        partial_info_ptr = device_info->application_mem.allocated_memory;

        f_test_navmrdvr_properties_list = 0;
        strcpy((char *)udn_str, (char *)partial_info_ptr->udn);

        ret_status = OK;
         
    }while(0);

    /* Free the allocated memory */
    Test_NAVMRDVR_DiscPropMemoryFree(device_info, session_properties);

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "Test_NAVMRDVR_DiscGetSystemUdnStr", 
        "EXIT, ret_status=[%u]", ret_status));

    return(ret_status);
}

/* GLOBAL FUNCTION IMPLEMENTATIONS */
/*******************************************************************************
*
*  Function Name   : Test_NAVMRDVR_DiscoveryGetPartialDeviceInfo()
*
*  Description     : Global func to discover the MRDVR devices & to get the
*                    Partial device information of the first device
*
*  Parameters      : [OUT] NAV_OPERATION_HANDLE     *discovery_handle,
*                    [OUT] NAV_PARTIAL_DEVICE_INFO  *partial_device_info
*
*  Returns         : STATUS -> OK / NOT_OK
*
*******************************************************************************/
STATUS Test_NAVMRDVR_DiscoveryGetPartialDeviceInfo(
                                NAV_OPERATION_HANDLE    *discovery_handle,
                                NAV_PARTIAL_DEVICE_INFO *partial_device_info)
{

    STATUS                      status            = NOT_OK;
    STATUS                      ret_status        = NOT_OK;
    NAV_API_STATUS              navigator_status  = NAV_STATUS_NOT_OK;
    NAV_DEVICE_INFO_REQUEST     device_info       = {0};
    NAV_DEVICE_INFO_REQUEST     *tmp_dev_info     = NULL;
    NAV_PARTIAL_DEVICE_INFO     *tmp_ptr          = NULL;
    NAV_PARTIAL_DEVICE_INFO     first_dev_info    = {0};
    NAV_UBYTE                   count             = 0;
    PARAMBAG_PARAMETER_BAG      param_bag         = PARAMBAG_INVALID_HANDLE;
    NAV_SESSION_PROPERTY        session_properties;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "Test_NAVMRDVR_DiscoveryGetPartialDeviceInfo", "ENTRY"));

    do
    {
        if((NULL == discovery_handle)  ||
           (NULL == partial_device_info))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscoveryGetPartialDeviceInfo", 
                "!!!!!NULL parameter"));
            break;
        }

		/* 
         *  This below check will be useful when run all MRDVR testcases together
         *  
         */
        if(f_test_navmrdvr_handle != NAV_INVALID_HANDLE)
        {
            *discovery_handle = f_test_navmrdvr_handle;
            memcpy(partial_device_info, &f_test_navmrdvr_partial_info, sizeof(NAV_PARTIAL_DEVICE_INFO));
            ret_status = OK;
            break;
        }

		/* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();

        /* Func to discover the MRDVR servers */
        status = Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery(discovery_handle, &param_bag);
        if(OK != status)
        {
            break;
        }

		f_test_navmrdvr_handle = *discovery_handle;

        device_info.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        if(NULL == device_info.application_mem.allocated_memory)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscoveryGetPartialDeviceInfo", 
                "!!!!!MEMORY ALLOCATION FAILED---(list_req_ptr->application_mem.allocated_memory)"));
            break;
        }

        for(count = 0; count < f_test_navmrdvr_device_count; count++)
        {
        	memset(&session_properties, 0x00, sizeof(NAV_SESSION_PROPERTY));
            memset(device_info.application_mem.allocated_memory, 0x00, sizeof(NAV_PARTIAL_DEVICE_INFO));

            device_info.device_number   =  f_test_navmrdvr_device_num[count];
            device_info.type_of_request =  NAV_DEVICE_INFO_PARTIAL;

            session_properties.type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
            session_properties.data.aggr_data.data     = (void *)&device_info;
            session_properties.data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST);
                
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "Test_NAVMRDVR_DiscoveryGetPartialDeviceInfo",
                "NAVIGATOR_API_GetSessionProperties() CALLED"));
            
            /* API to get session properties of the device */
            navigator_status = NAVIGATOR_API_GetSessionProperties(
                                          NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                          *discovery_handle, 
                                          &session_properties,
                                          1, 
                                          Test_NAVMRDVR_DiscPropertiesCallBack);

            if((NAV_STATUS_OK       == navigator_status)          || 
               (NAV_QUERY_STATUS_OK == session_properties.status) ||
               (0                   != f_test_navmrdvr_properties_list))
            {
                tmp_dev_info = (NAV_DEVICE_INFO_REQUEST *)(session_properties.data.aggr_data.data);
                tmp_ptr  = (NAV_PARTIAL_DEVICE_INFO *)tmp_dev_info->application_mem.allocated_memory;

                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "Test_NAVMRDVR_DiscoveryGetPartialDeviceInfo",
                    "Device_number:%u, Server_name:%s", 
                    count, tmp_ptr->friendly_name));

                /*
                *   This field is added to check CI server.
                *   If this server is not present in the network so taking the first device discovered
                */
                if(!strcmp(tmp_ptr->friendly_name, (UBYTE *)TEST_NAVMRDVR_SERVER))
                {
                    memcpy(partial_device_info, tmp_ptr, sizeof(NAV_PARTIAL_DEVICE_INFO));
					memcpy(&f_test_navmrdvr_partial_info, tmp_ptr, sizeof(NAV_PARTIAL_DEVICE_INFO));
                    
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "Test_NAVMRDVR_DiscoveryGetPartialDeviceInfo",
                        "<<< MY DEVICE IS PRESENT >>> FRIENDLY-NAME:[%s]",
                        partial_device_info->friendly_name));
                    ret_status = OK;
                    break;
                }

                if(0 == count)
                {
                    memcpy(&first_dev_info, tmp_ptr, sizeof(NAV_PARTIAL_DEVICE_INFO));
                }
                
                if((f_test_navmrdvr_device_count - 1) == count)
                {
                    memcpy(partial_device_info, &first_dev_info, sizeof(NAV_PARTIAL_DEVICE_INFO));
					memcpy(&f_test_navmrdvr_partial_info, &first_dev_info, sizeof(NAV_PARTIAL_DEVICE_INFO));
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "Test_NAVMRDVR_DiscoveryGetPartialDeviceInfo",
                        "!!!!!! MY DEVICE IS NOT PRESENT, SO TAKING FIRST DEVICE :%s !!!!!!",
                        partial_device_info->friendly_name));
                    ret_status = OK;
                }
            }
        }

        if(OK != ret_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "Test_NAVMRDVR_DiscoveryGetPartialDeviceInfo",
                "!!!!! Required device not present"));
        }

    }while(0);

    f_test_navmrdvr_device_count = 0;

    if(NULL != device_info.application_mem.allocated_memory)
    {
        NAV_PORT_free(device_info.application_mem.allocated_memory);
    }

    /* To destory the parambag */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, NAV_INVALID_HANDLE))
    {
        ret_status = NOT_OK;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "Test_NAVMRDVR_DiscoveryGetPartialDeviceInfo", 
        "EXIT, ret_status=[%u]", ret_status));

    return(ret_status);
}

            /*******************************************************************
            *               MRDVR - DEVICE DISCOVERY Testcases
            *******************************************************************/

            
/*******************************************************************************
*
*  Function Name   : NAVMRDVR_001_DiscoverMrdvrServers
*
*  Description     : Testcase to discover the MRDVR devices
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Discover MRDVR servers And get the parambag & discovery
*                      handles using Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery()
*                    3)Validate the testcases using the func
*                      Test_NAVMRDVR_DeviceDiscoveryValidation()
*                    4)Destroy the parambag & stop the discovery using 
*                      Test_NAVMRDVR_DiscDestoryHandles()              
*
*                  [PASS Criteria] : Test_NAVMRDVR_DeviceDiscoveryValidation()
*                                    shall return status NAV_STATUS_OK
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_001_DiscoverMrdvrServers(ULONG testcase_id)
{
    STATUS                 ret_status        = NOT_OK;
    STATUS                 status            = NOT_OK;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag         = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE   discovery_handle  = NAV_INVALID_HANDLE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_001_DiscoverMrdvrServers", "ENTRY"));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();

        /* Func to discover the MRDVR servers */
        status = Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery(
                                                            &discovery_handle, 
                                                            &param_bag);
        if(OK != status)
        {
            break;
        }
        
        /* Function to validate the testcase */
        navigator_status = Test_NAVMRDVR_DeviceDiscoveryValidation(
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
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);
        
    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_002_DiscGetDeviceInfoReq
*
*  Description     : Testcase to get the device information (Partial & Complete)
*                    from the device number to the all devices discovered
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Discover the MRDVR servers And get parambag & discovery
*                      handles using Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery()
*                    3)Get session properties by passing its dev num using
*                      Test_NAVMRDVR_DiscGetDeviceInfoReqt()
*                    4)Destroy the parambag & stop the discovery using 
*                      Test_NAVMRDVR_DiscDestoryHandles() 
*
*                  [PASS Criteria] : Test_NAVMRDVR_DiscGetDeviceInfoReqt()
*                                    shall return NAV_STATUS_OK
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_002_DiscGetDeviceInfoReq(ULONG testcase_id)
{
    TEST_NAVMRDVR_SESSION_PROP  session_prop      = {0};
    NAV_OPERATION_HANDLE        discovery_handle  = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag         = PARAMBAG_INVALID_HANDLE;
    STATUS                      ret_status        = NOT_OK;
    STATUS                      status            = NOT_OK;
    NAV_API_STATUS              navigator_status  = NAV_STATUS_NOT_OK;
    USHORT                      count             = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_002_DiscGetDeviceInfoReq",
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();
        
        /* Func to start the MRDVR device discovery */
        status = Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery(&discovery_handle, 
                                                    &param_bag);
        if(OK != status)
        {
            break;
        }

        if(NAVMRDVR_TESTCASE_002 == testcase_id)
        {
            session_prop.reqt_type = NAV_DEVICE_INFO_PARTIAL;
        }

        if(NAVMRDVR_TESTCASE_003 == testcase_id)
        {
            session_prop.reqt_type = NAV_DEVICE_INFO_COMPLETE;
        }
        
        session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
        session_prop.discovery_handle  = discovery_handle;
        session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        session_prop.num_of_propt_req  = 1;
        session_prop.query_status      = NAV_QUERY_STATUS_OK;

        for(count = 0; count < f_test_navmrdvr_device_count; count++)
        {
            session_prop.dev_num = f_test_navmrdvr_device_num[count];
            
            /* Function to get the session properties from the dev num */ 
            navigator_status = Test_NAVMRDVR_DiscGetDeviceInfoReqt(&session_prop);
            if(NAV_STATUS_OK != navigator_status)
            {
                ret_status = NOT_OK;
                break;
            }

            ret_status = OK;
            f_test_navmrdvr_properties_list = 0;
        }
                
    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);
    
    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_004_DiscGetDeviceInfoReqStr
*
*  Description     : Testcase to get the device information (Partial & Complete)
*                    from the device string(UDN str) 
* 
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Discover the MRDVR servers And get parambag & discovery
*                      handles using Test_NAVMRDVR_DiscGetSystemUdnStr()
*                    3)Get session properties by passing dev UDN string using
*                      Test_NAVMRDVR_DiscGetDeviceInfoReqtStr()
*                    4)Destroy the parambag & stop the discovery using 
*                      Test_NAVMRDVR_DiscDestoryHandles() 
*                    
*                  [PASS Criteria] : Test_NAVMRDVR_DiscGetDeviceInfoReqtStr()
*                                    shall return NAV_STATUS_OK
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_004_DiscGetDeviceInfoReqStr(ULONG testcase_id)
{
    STATUS                      ret_status          = NOT_OK;
    STATUS                      status              = NOT_OK;
    NAV_API_STATUS              navigator_status    = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle    = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag           = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMRDVR_SESSION_PROP  test_session_prop   = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_004_DiscGetDeviceInfoReqStr", 
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();

        /* Func to discover the MRDVR servers & to get the UDN str of the dev */
        status = Test_NAVMRDVR_DiscGetSystemUdnStr(&discovery_handle,
                                                   (UBYTE *)test_session_prop.udn_str,
                                                   &param_bag);
        if(OK != status)
        {
            break;
        }

        /* To get partail device info */
        if(NAVMRDVR_TESTCASE_004 == testcase_id)
        {
            test_session_prop.reqt_type = NAV_DEVICE_INFO_PARTIAL;
        }

        /* To get complete device info */
        if(NAVMRDVR_TESTCASE_005 == testcase_id)
        {
            test_session_prop.reqt_type = NAV_DEVICE_INFO_COMPLETE;
        }
        
        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING;
        test_session_prop.discovery_handle  = discovery_handle;
        test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.num_of_propt_req  = 1;
        test_session_prop.query_status      = NAV_QUERY_STATUS_OK;

        /* Function to get the session properties from the dev UDN str */
        navigator_status = Test_NAVMRDVR_DiscGetDeviceInfoReqtStr(&test_session_prop);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }
        
        ret_status = OK;
                
    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_006_DiscGetDeviceListReq
*
*  Description     : Testcase to get the device information (Partial & Complete)
*                    for the list of devices 
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Discover MRDVR servers And get parambag & discovery
*                      handles using Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery()
*                    3)Get session properties for the list of devices using
*                      Test_NAVMRDVR_DiscGetDeviceListReqt()
*                    4)Validate TC by its callback values using 
*                      Test_NAVMRDR_DiscDeviceListReqCBValidation()
*                    5)Destroy the parambag & stop the discovery using 
*                      Test_NAVMRDVR_DiscDestoryHandles() 
*                    
*                  [PASS Criteria] : Test_NAVMRDR_DiscDeviceListReqCBValidation()
*                                   shall return OK.
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_006_DiscGetDeviceListReq(ULONG testcase_id)
{
    STATUS                      ret_status        = NOT_OK;
    STATUS                      status            = NOT_OK;
    NAV_API_STATUS              navigator_status  = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle  = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag         = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMRDVR_SESSION_PROP  test_session_prop = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_006_DiscGetDeviceListReq",
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();
        
        /* Func to discover the MRDVR servers */
        status = Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery(&discovery_handle, 
                                                    &param_bag);
        if(OK != status)
        {
            break;
        }

        if(NAVMRDVR_TESTCASE_006 == testcase_id)
        {
            test_session_prop.reqt_type = NAV_DEVICE_INFO_PARTIAL;
        }

        if(NAVMRDVR_TESTCASE_007 == testcase_id)
        {
            test_session_prop.reqt_type = NAV_DEVICE_INFO_COMPLETE;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            "NAVMRDVR_006_DiscGetDeviceListReq", 
            "No. of devices, f_test_navmrdvr_device_count=[%u]", 
            f_test_navmrdvr_device_count));
        
        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        test_session_prop.discovery_handle  = discovery_handle;
        test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.num_of_propt_req  = 1;
        test_session_prop.start_indx        = 0;
        test_session_prop.req_count         = f_test_navmrdvr_device_count;
        test_session_prop.query_status      = NAV_QUERY_STATUS_OK;
            
        /* Function to get the session properties for the list of devices */
        navigator_status = Test_NAVMRDVR_DiscGetDeviceListReqt(&test_session_prop);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        /* Function to validate the testcase */
        ret_status = Test_NAVMRDR_DiscDeviceListReqCBValidation(&test_session_prop);
        
    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }
    
    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);
    
    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_008_DiscGetPartialAndCompleteListProp()
*
*  Description     : Testcase to get both partial & complete information of the
*                    device for the list of devices
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Discover MRDVR servers & get its discovery & parambag
*                      handles using Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery()
*                    3)Get session prop's for both partial & complete info to 
*                      the list req using NAVIGATOR_API_GetSessionProperties()
*                    4)Validate TC by its callback values using 
*                      Test_NAVMRDR_DiscDeviceListReqCBValidation() &
*                      Test_NAVMRDR_DiscDeviceListPropValidation()
*
*                  [PASS Criteria] : step-4 should return status OK
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_008_DiscGetPartialAndCompleteListProp(ULONG testcase_id)
{
    STATUS                      status                = NOT_OK;
    STATUS                      ret_status            = NOT_OK; 
    NAV_API_STATUS              navigator_status      = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle      = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag             = PARAMBAG_INVALID_HANDLE;
    NAV_DEVICE_LIST_REQUEST     device_info_partial   = {0};
    NAV_DEVICE_LIST_REQUEST     device_info_complete  = {0};
    TEST_NAVMRDVR_SESSION_PROP  test_session_prop     = {0};
    NAV_USHORT                  indx                  = 0;
    NAV_SESSION_PROPERTY        *session_properties   = NULL;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_008_DiscGetPartialAndCompleteListProp", "ENTRY"));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();

        /* Func to discover the MRDVR servers */
        status = Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery(&discovery_handle, &param_bag);
        if(OK != status)
        {
            break;
        }

        device_info_partial.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO) * f_test_navmrdvr_device_count);
        device_info_complete.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_DEVICE) * f_test_navmrdvr_device_count);
        session_properties = (NAV_SESSION_PROPERTY *)NAV_PORT_malloc(sizeof(NAV_SESSION_PROPERTY) * 2);
        if((NULL == device_info_partial.application_mem.allocated_memory)  ||
           (NULL == device_info_complete.application_mem.allocated_memory) ||
           (NULL == session_properties))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_008_DiscGetPartialAndCompleteListProp", 
                "!!!!! Memory allocation FAILED"));
            break;
        }

        memset(device_info_partial.application_mem.allocated_memory,  0x00, sizeof(NAV_PARTIAL_DEVICE_INFO) * f_test_navmrdvr_device_count);
        memset(device_info_complete.application_mem.allocated_memory, 0x00, sizeof(NAV_DEVICE) * f_test_navmrdvr_device_count);
        memset(session_properties, 0x00, sizeof(NAV_SESSION_PROPERTY) * 2);

        device_info_partial.starting_index  = 0;
        device_info_partial.requested_count = f_test_navmrdvr_device_count;
        device_info_partial.type_of_request = NAV_DEVICE_INFO_PARTIAL;

        device_info_complete.starting_index  = 0;
        device_info_complete.requested_count = f_test_navmrdvr_device_count;
        device_info_complete.type_of_request = NAV_DEVICE_INFO_COMPLETE;

        session_properties[indx].type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        session_properties[indx].data.aggr_data.data     = (void *)&device_info_partial;
        session_properties[indx].data.aggr_data.data_len = sizeof(NAV_DEVICE_LIST_REQUEST);
        indx++;
        session_properties[indx].type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        session_properties[indx].data.aggr_data.data     = (void *)&device_info_complete;
        session_properties[indx].data.aggr_data.data_len = sizeof(NAV_DEVICE_LIST_REQUEST);
        indx++;
            
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_008_DiscGetPartialAndCompleteListProp", 
            "NAVIGATOR_API_GetSessionProperties() CALLED, discovery_handle=[%u]",
            discovery_handle));

        /* API to get session properties of the device */
        navigator_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                              discovery_handle, 
                                                              session_properties,
                                                              indx, 
                                                              Test_NAVMRDVR_DiscPropertiesCallBack);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_008_DiscGetPartialAndCompleteListProp", 
                "!!!!!NAVIGATOR_API_GetSessionProperties---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        /* Pend semaphore until to get session properties callback */
        CoreDroidSemPend(TEST_NAVMRDVR_DELAY_IN_TICKS);
        OSTimeDly(50);

        test_session_prop.discovery_handle = discovery_handle;
        test_session_prop.session_type     = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.req_count        = f_test_navmrdvr_device_count;
        test_session_prop.session_prop_type= NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        test_session_prop.query_status     = NAV_QUERY_STATUS_OK;

        /* Function to validate the testcase from the prop callback values */
        ret_status = Test_NAVMRDR_DiscDeviceListReqCBValidation(&test_session_prop);
        if(OK != ret_status)
        {
            break;
        }

        for(indx = 0; indx < 2; indx++)
        {
            /* Function to validate the TC by the list property */
            ret_status = Test_NAVMRDR_DiscDeviceListPropValidation(
                                                session_properties,
                                                f_test_navmrdvr_device_count);
            if(OK != ret_status)
            {
                break;
            }

            session_properties++;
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

    if(NULL != session_properties)
    {
        NAV_PORT_free(session_properties);
    }

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_009_DiscGetPartialAndCompleteInfoProp()
*
*  Description     : Testcase to get both partial & complete information for the
*                    device by passing its device-id
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Discover MRDVR servers & get its discovery & parambag
*                      handles using Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery()
*                    3)Get both partial & complete session prop's by passing
*                      its dev-num using NAVIGATOR_API_GetSessionProperties()
*                    4)Validate TC using 
*                      Test_NAVMRDR_DiscDeviceInfoReqValidation()
*
*                  [PASS Criteria] : Test_NAVMRDR_DiscDeviceInfoReqValidation()
*                                    should return status OK
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_009_DiscGetPartialAndCompleteInfoProp(ULONG testcase_id)
{
    STATUS                   status                = NOT_OK;
    STATUS                   ret_status            = NOT_OK;
    NAV_API_STATUS           navigator_status      = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE     discovery_handle      = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG   param_bag             = PARAMBAG_INVALID_HANDLE;
    NAV_DEVICE_INFO_REQUEST  device_info_partial   = {0};
    NAV_DEVICE_INFO_REQUEST  device_info_complete  = {0};
    NAV_SESSION_PROPERTY     session_properties[2] = {{0}};          
    NAV_USHORT               count                 = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_009_DiscGetPartialAndCompleteInfoProp", "ENTRY"));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();
        
        device_info_partial.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        device_info_complete.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_DEVICE));
        
        if((NULL == device_info_partial.application_mem.allocated_memory) ||
           (NULL == device_info_complete.application_mem.allocated_memory))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_009_DiscGetPartialAndCompleteInfoProp", 
                "!!!!! Memory allocation FAILED"));
            break;
        }

        memset(device_info_partial.application_mem.allocated_memory,  0x00, sizeof(NAV_PARTIAL_DEVICE_INFO));
        memset(device_info_complete.application_mem.allocated_memory, 0x00, sizeof(NAV_DEVICE));

        /* Func to discover the MRDVR servers */
        status = Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery(&discovery_handle, &param_bag);
        if(OK != status)
        {
            break;
        }

        device_info_partial.device_number   =  f_test_navmrdvr_device_num[0];
        device_info_partial.type_of_request =  NAV_DEVICE_INFO_PARTIAL;

        device_info_complete.device_number   =  f_test_navmrdvr_device_num[0];
        device_info_complete.type_of_request =  NAV_DEVICE_INFO_COMPLETE;

        session_properties[0].type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
        session_properties[0].data.aggr_data.data     = (void *)&device_info_partial;
        session_properties[0].data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST);

        session_properties[1].type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
        session_properties[1].data.aggr_data.data     = (void *)&device_info_complete;
        session_properties[1].data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST);
            
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_009_DiscGetPartialAndCompleteInfoProp", 
            "NAVIGATOR_API_GetSessionProperties() CALLED, discovery_handle=[%u]",
            discovery_handle));

        /* API to get session properties of the device */
        navigator_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                              discovery_handle, 
                                                              session_properties,
                                                              2, 
                                                              Test_NAVMRDVR_DiscPropertiesCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_009_DiscGetPartialAndCompleteInfoProp", 
                "!!!!!NAVIGATOR_API_GetSessionProperties---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        for(count = 0; count < 2; count++)
        {
            /* Function to validate the testcase from the session props */
            ret_status = Test_NAVMRDR_DiscDeviceInfoReqValidation(&session_properties[count], f_test_navmrdvr_device_num[0]);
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
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_010_DiscGetPartialAndCompleteStrProp()
*
*  Description     : Testacse to get both partial & complete information for the
*                    device by passing its udn string
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Discover MRDVR servers & get its discovery & parambag
*                      handles using Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery()
*                    3)Get both partial & complete session prop's by passing
*                      its dev-udn using NAVIGATOR_API_GetSessionProperties()
*                    4)Validate TC using 
*                      Test_NAVMRDR_DiscDeviceInfoReqStrValidation()
*
*                 [PASS Criteria]: Test_NAVMRDR_DiscDeviceInfoReqStrValidation()
*                                  should return status OK
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_010_DiscGetPartialAndCompleteStrProp(ULONG testcase_id)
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
    NAV_SESSION_PROPERTY           session_properties[2]   = {{0}};


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_010_DiscGetPartialAndCompleteStrProp", "ENTRY"));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();
        
        device_info_partial.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        device_info_complete.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_DEVICE));

        if((NULL == device_info_partial.application_mem.allocated_memory) ||
           (NULL == device_info_complete.application_mem.allocated_memory))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_010_DiscGetPartialAndCompleteStrProp", 
                "!!!!! Memory allocation FAILED"));
            break;
        }

        memset(device_info_partial.application_mem.allocated_memory,  0x00, sizeof(NAV_PARTIAL_DEVICE_INFO));
        memset(device_info_complete.application_mem.allocated_memory, 0x00, sizeof(NAV_DEVICE));

        /* Func to discover the MRDVR servers & to get the UDN str of the dev */
        status = Test_NAVMRDVR_DiscGetSystemUdnStr(&discovery_handle, 
                                                   (UBYTE *)udn_str, &param_bag);
        if(OK != status)
        {
            break;
        }

        strcpy((char *)device_info_partial.device_string, (char *)udn_str);
        device_info_partial.type_of_request = NAV_DEVICE_INFO_PARTIAL;

        strcpy((char *)device_info_complete.device_string, (char *)udn_str);
        device_info_complete.type_of_request = NAV_DEVICE_INFO_COMPLETE;

        session_properties[count].type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING;
        session_properties[count].data.aggr_data.data     = (void *)&device_info_partial;
        session_properties[count].data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST_STRING);
        count++;
        session_properties[count].type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING;
        session_properties[count].data.aggr_data.data     = (void *)&device_info_complete;
        session_properties[count].data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST_STRING);
        count++;
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_010_DiscGetPartialAndCompleteStrProp", 
            "NAVIGATOR_API_GetSessionProperties() CALLED, discovery_handle=[%u]",
            discovery_handle));

        /* API to get session properties of the device */
        navigator_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                              discovery_handle, 
                                                              session_properties,
                                                              count, 
                                                              Test_NAVMRDVR_DiscPropertiesCallBack);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_010_DiscGetPartialAndCompleteStrProp", 
                "!!!!!NAVIGATOR_API_GetSessionProperties---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        for(count = 0; count < 2; count++)
        {
            /* Func to validate the TC for its UDN string */
            ret_status = Test_NAVMRDR_DiscDeviceInfoReqStrValidation(&session_properties[count], udn_str);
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
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_011_DiscGetAllRequestProp
*
*  Description     : Testcase to get the properties of the device for all request
*                    property types 
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)discover the MRDVR servers & to get the UDN str of the dev
*                      using Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery()
*                    3)Get session properties for all session prop types
*                      using NAVIGATOR_API_GetSessionProperties()
*                    4)validate testcase for propert types using
*                       a) Test_NAVMRDR_DiscDeviceListReqCBValidation()
*                       b) Test_NAVMRDR_DiscDeviceListPropValidation()
*                       c) Test_NAVMRDR_DiscDeviceInfoReqValidation
*                       d) Test_NAVMRDR_DiscDeviceInfoReqStrValidation()
*                    5)Destroy the parambag & stop the discovery using 
*                      Test_NAVMRDVR_DiscDestoryHandles() 
*
*                  [PASS Criteria] : step-4 shall return the status OK
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_011_DiscGetAllRequestProp(ULONG testcase_id)
{
    STATUS                          status                  = NOT_OK;
    STATUS                          ret_status              = NOT_OK;
    NAV_API_STATUS                  navigator_status        = NAV_STATUS_NOT_OK;
    NAV_DEVICE_LIST_REQUEST         device_list             = {0};
    NAV_DEVICE_INFO_REQUEST         device_info             = {0};
    NAV_DEVICE_INFO_REQUEST_STRING  device_infoStr          = {{0}};
    NAV_OPERATION_HANDLE            discovery_handle        = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG          param_bag               = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMRDVR_SESSION_PROP      test_session_prop       = {0};
    NAV_SESSION_PROPERTY            *session_properties     = NULL;
    NAV_UBYTE                       indx                    = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_011_DiscGetAllRequestProp", "ENTRY"));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();

        /* Func to discover the MRDVR servers & to get the UDN str of the dev */
        status = Test_NAVMRDVR_DiscGetSystemUdnStr(&discovery_handle, 
                                                   (UBYTE *)test_session_prop.udn_str, 
                                                   &param_bag);
        if(OK != status)
        {
            break;
        }

        device_list.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO) * f_test_navmrdvr_device_count);
        device_info.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        device_infoStr.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        session_properties = (NAV_SESSION_PROPERTY *)NAV_PORT_malloc(sizeof(NAV_SESSION_PROPERTY) * 3);
        if((NULL == device_list.application_mem.allocated_memory)    ||
           (NULL == device_info.application_mem.allocated_memory)    ||
           (NULL == device_infoStr.application_mem.allocated_memory) ||
           (NULL == session_properties))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_011_DiscGetAllRequestProp", "!!!!! Memory allocation FAILED"));
            break;
        }

        memset(device_list.application_mem.allocated_memory,    0x00, sizeof(NAV_PARTIAL_DEVICE_INFO) * f_test_navmrdvr_device_count);
        memset(device_info.application_mem.allocated_memory,    0x00, sizeof(NAV_PARTIAL_DEVICE_INFO));
        memset(device_infoStr.application_mem.allocated_memory, 0x00, sizeof(NAV_PARTIAL_DEVICE_INFO));
        memset(session_properties, 0x00, sizeof(NAV_SESSION_PROPERTY) * 3);

        device_list.starting_index  = 0;
        device_list.requested_count = f_test_navmrdvr_device_count;
        device_list.type_of_request = NAV_DEVICE_INFO_PARTIAL;
    
        device_info.device_number   =  f_test_navmrdvr_device_num[0];
        device_info.type_of_request =  NAV_DEVICE_INFO_PARTIAL;

        strcpy((char *)device_infoStr.device_string, (char *)test_session_prop.udn_str);
        device_infoStr.type_of_request = NAV_DEVICE_INFO_PARTIAL;

        session_properties[indx].type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        session_properties[indx].data.aggr_data.data     = (void *)&device_list;
        session_properties[indx].data.aggr_data.data_len = sizeof(NAV_DEVICE_LIST_REQUEST);
        indx++;
        session_properties[indx].type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
        session_properties[indx].data.aggr_data.data     = (void *)&device_info;
        session_properties[indx].data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST);
        indx++;
        session_properties[indx].type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING;
        session_properties[indx].data.aggr_data.data     = (void *)&device_infoStr;
        session_properties[indx].data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST_STRING);
        indx++;
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_011_DiscGetAllRequestProp", 
            "NAVIGATOR_API_GetSessionProperties() CALLED, discovery_handle=[%u]",
            discovery_handle));

        /* API to get session properties of the device */
        navigator_status = NAVIGATOR_API_GetSessionProperties(
                                      NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                      discovery_handle, 
                                      session_properties, indx, 
                                      Test_NAVMRDVR_DiscPropertiesCallBack);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_011_DiscGetAllRequestProp", 
                "!!!!!NAVIGATOR_API_GetSessionProperties---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        /* Pend semaphore until to get session properties callback */
        CoreDroidSemPend(TEST_NAVMRDVR_DELAY_IN_TICKS);
        OSTimeDly(50);

        test_session_prop.discovery_handle  = discovery_handle;
        test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.req_count         = f_test_navmrdvr_device_count;
        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        test_session_prop.dev_num           = f_test_navmrdvr_device_num[0];
        test_session_prop.query_status      = NAV_QUERY_STATUS_OK;

        /* Function to validate the testcase from the prop callback values */
        ret_status = Test_NAVMRDR_DiscDeviceListReqCBValidation(&test_session_prop);
        if(OK != ret_status)
        {
            break;
        }

        /* Function to validate the TC by the list property */
        ret_status = Test_NAVMRDR_DiscDeviceListPropValidation(session_properties, f_test_navmrdvr_device_count);
        if(OK != ret_status)
        {
            break;
        }

        /* Function to validate the TC by the list property from the callback */
        ret_status = Test_NAVMRDR_DiscDeviceListPropValidation(&f_test_navmrdvr_properties, f_test_navmrdvr_device_count);
        if(OK != ret_status)
        {
            break;
        }

        session_properties++;

        /* Function to validate the testcase from the session props */
        ret_status = Test_NAVMRDR_DiscDeviceInfoReqValidation(session_properties, f_test_navmrdvr_device_num[0]);
        if(OK != ret_status)
        {
            break;
        }

        session_properties++;

        /* Func to validate the TC for its UDN string */
        ret_status = Test_NAVMRDR_DiscDeviceInfoReqStrValidation(session_properties, test_session_prop.udn_str);
        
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

    if(NULL != session_properties)
    {
        NAV_PORT_free(session_properties);
    }

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_012_DiscGetAllPropsFromSameHandle()
*
*  Description     : Testcase to get the session properties for all session types 
*                    & for all request types  
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Discover MRDVR servers and get the parambag & discovery
*                      handles using Test_NAVMRDVR_DiscGetSystemUdnStr()
*                    3)Get both partial & complete session properties for all
*                       request types by the same discovery handle using the 
*                       below funcs
*                       a) Test_NAVMRDVR_DiscGetDeviceInfoReqt()
*                       b) Test_NAVMRDVR_DiscGetDeviceInfoReqtStr()
*                       c) Test_NAVMRDVR_DiscGetDeviceListReqt()
*                    4)Destroy the parambag & stop the discovery using 
*                      Test_NAVMRDVR_DiscDestoryHandles()                   
*
*                  [PASS Criteria] : Step-3 shall return NAV_STATUS_OK
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_012_DiscGetAllPropsFromSameHandle(ULONG testcase_id)
{
    STATUS                      ret_status              = NOT_OK;
    STATUS                      status                  = NOT_OK;
    NAV_API_STATUS              navigator_status        = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle        = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag               = PARAMBAG_INVALID_HANDLE;
    USHORT                      count                   = 0;
    TEST_NAVMRDVR_SESSION_PROP  test_session_prop       = {0};
    NAV_UBYTE                   udn_str[NAV_MAX_UDN_LEN]= {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_012_DiscGetAllPropsFromSameHandle", "ENTRY"));

    /* Func to initialise to the callback values */
    Test_NAVMRDVR_DiscSetDefaultValues();

    /* Func to discover the MRDVR servers & to get the UDN str of the dev */
    status = Test_NAVMRDVR_DiscGetSystemUdnStr(&discovery_handle, (UBYTE *)udn_str, 
                                               &param_bag);
    if(OK == status)
    {
        for(count = 0; count < 6; count++)
        {
            switch(count)
            {
                case 0:
                {
                    memset(&test_session_prop, 0x00, sizeof(TEST_NAVMRDVR_SESSION_PROP));
                    f_test_navmrdvr_properties_list = 0;
                    
                    test_session_prop.reqt_type         = NAV_DEVICE_INFO_PARTIAL;
                    test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
                    test_session_prop.discovery_handle  = discovery_handle;
                    test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
                    test_session_prop.num_of_propt_req  = 1;
                    test_session_prop.query_status      = NAV_QUERY_STATUS_OK;
                    test_session_prop.dev_num           = f_test_navmrdvr_device_num[0];
                        
                    /* Function to get the session properties from the dev num */ 
                    navigator_status = Test_NAVMRDVR_DiscGetDeviceInfoReqt(&test_session_prop);
                }
                break;

                case 1:
                {
                    memset(&test_session_prop, 0x00, sizeof(TEST_NAVMRDVR_SESSION_PROP));
                    f_test_navmrdvr_properties_list = 0;
                    
                    test_session_prop.reqt_type         = NAV_DEVICE_INFO_COMPLETE;
                    test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
                    test_session_prop.discovery_handle  = discovery_handle;
                    test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
                    test_session_prop.num_of_propt_req  = 1;
                    test_session_prop.query_status      = NAV_QUERY_STATUS_OK;
                    test_session_prop.dev_num           = f_test_navmrdvr_device_num[0];
                        
                    /* Function to get the session properties from the dev num */
                    navigator_status = Test_NAVMRDVR_DiscGetDeviceInfoReqt(&test_session_prop);
                }
                break;

                case 2:
                {
                    memset(&test_session_prop, 0x00, sizeof(TEST_NAVMRDVR_SESSION_PROP));
                    f_test_navmrdvr_properties_list = 0;
                    
                    test_session_prop.reqt_type         = NAV_DEVICE_INFO_PARTIAL;
                    test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING;
                    test_session_prop.discovery_handle  = discovery_handle;
                    test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
                    test_session_prop.num_of_propt_req  = 1;
                    test_session_prop.query_status      = NAV_QUERY_STATUS_OK;
                    strcpy((char *)test_session_prop.udn_str, (char *)udn_str);
                    
                    /* Function to get the session properties from the dev UDN str */
                    navigator_status = Test_NAVMRDVR_DiscGetDeviceInfoReqtStr(&test_session_prop);
                }
                break;

                case 3:
                {
                    memset(&test_session_prop, 0x00, sizeof(TEST_NAVMRDVR_SESSION_PROP));
                    f_test_navmrdvr_properties_list = 0;
                    
                    test_session_prop.reqt_type         = NAV_DEVICE_INFO_COMPLETE;
                    test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING;
                    test_session_prop.discovery_handle  = discovery_handle;
                    test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
                    test_session_prop.num_of_propt_req  = 1;
                    test_session_prop.query_status      = NAV_QUERY_STATUS_OK;
                    strcpy((char *)test_session_prop.udn_str, (char *)udn_str);
                    
                    /* Function to get the session properties from the dev UDN str */
                    navigator_status = Test_NAVMRDVR_DiscGetDeviceInfoReqtStr(&test_session_prop);
                }
                break;

                case 4:
                {
                    memset(&test_session_prop, 0x00, sizeof(TEST_NAVMRDVR_SESSION_PROP));
                    f_test_navmrdvr_properties_list = 0;
                    
                    test_session_prop.reqt_type         = NAV_DEVICE_INFO_PARTIAL;
                    test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
                    test_session_prop.discovery_handle  = discovery_handle;
                    test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
                    test_session_prop.num_of_propt_req  = 1;
                    test_session_prop.start_indx        = 0;
                    test_session_prop.query_status      = NAV_QUERY_STATUS_OK;
                    test_session_prop.req_count         = f_test_navmrdvr_device_count;
                        
                    /* Function to get the session properties for the list of devices */
                    navigator_status = Test_NAVMRDVR_DiscGetDeviceListReqt(&test_session_prop);
                }
                break;

                case 5:
                {
                    memset(&test_session_prop, 0x00, sizeof(TEST_NAVMRDVR_SESSION_PROP));
                    f_test_navmrdvr_properties_list = 0;
                    
                    test_session_prop.reqt_type         = NAV_DEVICE_INFO_COMPLETE;
                    test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
                    test_session_prop.discovery_handle  = discovery_handle;
                    test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
                    test_session_prop.num_of_propt_req  = 1;
                    test_session_prop.start_indx        = 0;
                    test_session_prop.query_status      = NAV_QUERY_STATUS_OK;
                    test_session_prop.req_count         = f_test_navmrdvr_device_count;
                        
                    /* Function to get the session properties for the list of devices */
                    navigator_status = Test_NAVMRDVR_DiscGetDeviceListReqt(&test_session_prop);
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
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_013_DiscInMultipleSessions
*
*  Description     : Testcase to check the retrieve list notification from the 
*                    devices discovered in multiple sessions
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Create a parambag & set default values for discovery
*                      using Test_NAVMRDVR_DiscSetParambagValues()
*                    3)Start discovery in NAV_MAX_DISC_SESSIONS sessions using
*                       NAVIGATOR_API_DeviceDiscoveryStart()
*                    4)Validate discovery for its cb values using 
*                      Test_NAVMRDVR_DeviceDiscoveryValidation()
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
STATUS NAVMRDVR_013_DiscInMultipleSessions(ULONG testcase_id)
{
    STATUS                 ret_status        = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status   = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag         = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE   discovery_handle[NAV_MAX_DISC_SESSIONS] = {NAV_INVALID_HANDLE};
    NAV_USHORT             count             = 0;
    NAV_USHORT             del_count         = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_013_DiscInMultipleSessions", "ENTRY"));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();
        
        /* To create the parameter bag & set the default values for discovery */
        parambag_status = Test_NAVMRDVR_DiscSetParambagValues(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_013_DiscInMultipleSessions", 
            "<<<<<<<DEVICE DISCOVERY STARTED IN MULTIPLE SESSIONS>>>>>>>"));
        
        for(count = 0; count < NAV_MAX_DISC_SESSIONS; count++)
        {
            /* Start discovery in NAV_MAX_DISC_SESSIONS sessions */
            navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                                    &discovery_handle[count], 
                                                    param_bag,
                                                    Test_NAVMRDVR_DeviceDiscoveryCallBack);
    
            if(NAV_STATUS_ASYNC == navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_013_DiscInMultipleSessions", 
                    "[%u] session started, discovery_handle=[%u]",
                    count, discovery_handle[count]));
                del_count++;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_013_DiscInMultipleSessions", 
                    "!!!!!NAVIGATOR_API_DeviceDiscoveryStart---FAILED, count=[%u], navigator_status=[%u]",
                    count, navigator_status));
                navigator_status = NAV_STATUS_NOT_OK;
                break;
            }
        }   

        /* Time dly for device discovery */
        OSTimeDly(TEST_NAVMRDVR_DELAY_IN_TICKS);

        if(navigator_status == NAV_STATUS_NOT_OK)
        {
            break;
        }

        /* Function to validate the testcase */
        navigator_status = Test_NAVMRDVR_DeviceDiscoveryValidation(
                                                    discovery_handle, 
                                                    NAV_DEV_ADDED_COMPATIBLE, 
                                                    NAV_API_TYPE_DISCOVERY, 
                                                    NAV_MAX_DISC_SESSIONS);
        if(NAV_STATUS_OK != navigator_status)
        {   
            break;
        }
        
        for(count = 0; count < f_test_navmrdvr_fail_count; count++)
        {
            /* Other sessions should get NAV_DEV_RETRIEVE_LIST notification */
            if(f_test_navmrdvr_fail_notify_type[count] == NAV_DEV_RETRIEVE_LIST)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_013_DiscInMultipleSessions", 
                    "CB func getting 'NAV_DEV_RETRIEVE_LIST'"));
                ret_status = OK;
            }
        }

        if(ret_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_013_DiscInMultipleSessions", 
                "!!!!!CB func doesn't get 'NAV_DEV_RETRIEVE_LIST' when started the discovery in multiple sessions by same params"));
        }
        
    }while(0);

    for(count = 0; count < del_count; count++)
    {
        /* To stop the device discovery for all sessions */
        if(OK != Test_NAVMRDVR_DiscDestoryHandles(PARAMBAG_INVALID_HANDLE, discovery_handle[count]))
        {
            ret_status = NOT_OK;
        }
    }

    /* To destory the parambag */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, NAV_INVALID_HANDLE))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);
    
    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_014_DiscGetPropForAllSessionDevices
*
*  Description     : Testcase to get session properties for the list of  
*                    devices which discovered in all sessions
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Create a parambag & set default values for discovery
*                      using Test_NAVMRDVR_DiscSetParambagValues()
*                    3)Start discovery in NAV_MAX_DISC_SESSIONS sessions using
*                       NAVIGATOR_API_DeviceDiscoveryStart()
*                    4)Get the partial/complete sessiom properties for list of
*                      devices using Test_NAVMRDVR_DiscGetDeviceListReqt()
*                    5)Validate the properties for all session values using
*                       Test_NAVMRDR_DiscDeviceListReqCBValidation()
*
*                  [PASS Criteria]: Test_NAVMRDR_DiscDeviceListReqCBValidation()
*                                   should return status OK
*
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_014_DiscGetPropForAllSessionDevices(ULONG testcase_id)
{
    STATUS                      ret_status        = NOT_OK;
    PARAMBAG_API_STATUS         parambag_status   = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status  = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG      param_bag         = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMRDVR_SESSION_PROP  test_session_prop = {0};
    NAV_OPERATION_HANDLE        discovery_handle[NAV_MAX_DISC_SESSIONS] = {NAV_INVALID_HANDLE};
    NAV_USHORT                  count             = 0;
    NAV_USHORT                  delete_count      = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_014_DiscGetPropForAllSessionDevices", "ENTRY"));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();
        
        /* To create the parameter bag & set the default values for discovery */
        parambag_status = Test_NAVMRDVR_DiscSetParambagValues(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_014_DiscGetPropForAllSessionDevices", 
            "<<<<<<<DEVICE DISCOVERY STARTED IN MULTIPLE SESSIONS>>>>>>>"));
        
        for(count = 0; count < NAV_MAX_DISC_SESSIONS; count++)
        {
            /* Start discovery more than 3 times with all valid parameters */
            navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                                    &discovery_handle[count], 
                                                    param_bag,
                                                    Test_NAVMRDVR_DeviceDiscoveryCallBack);
            if(NAV_STATUS_ASYNC != navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_014_DiscGetPropForAllSessionDevices", 
                    "!!!!!NAVIGATOR_API_DeviceDiscoveryStart---FAILED, count=[%u], navigator_status=[%u]",
                    count, navigator_status));
                navigator_status = NAV_STATUS_NOT_OK;
                break;
            }
            delete_count++;
        }

        /* Time dly for device discovery */
        OSTimeDly(TEST_NAVMRDVR_DELAY_IN_TICKS);

        if(navigator_status == NAV_STATUS_NOT_OK)
        {
            break;
        }

        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.num_of_propt_req  = 1;
        test_session_prop.start_indx        = 0;
        test_session_prop.req_count         = f_test_navmrdvr_device_count / NAV_MAX_DISC_SESSIONS;
        test_session_prop.query_status      = NAV_QUERY_STATUS_OK;

        if(testcase_id == NAVMRDVR_TESTCASE_014)
        {
            test_session_prop.reqt_type    = NAV_DEVICE_INFO_PARTIAL;
        }

        if(testcase_id == NAVMRDVR_TESTCASE_015)
        {
            test_session_prop.reqt_type    = NAV_DEVICE_INFO_COMPLETE;
        }

        for(count = 0; count < NAV_MAX_DISC_SESSIONS; count++)
        {
            test_session_prop.discovery_handle = discovery_handle[count];
            
            /* Function to get the session properties for the list of devices */
            navigator_status = Test_NAVMRDVR_DiscGetDeviceListReqt(&test_session_prop);
            if(NAV_STATUS_OK != navigator_status)
            {
                ret_status = NOT_OK;
                break;
            }

            /* Function to validate the testcase from the prop callback values */
            ret_status = Test_NAVMRDR_DiscDeviceListReqCBValidation(&test_session_prop);
        }
        
    }while(0);

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
        "NAVMRDVR_014_DiscGetPropForAllSessionDevices", 
        "Stop discovery for all created sessions"));

    for(count = 0; count < delete_count; count++)
    {
        /* to stop the device discovery */
        if(OK != Test_NAVMRDVR_DiscDestoryHandles(PARAMBAG_INVALID_HANDLE, discovery_handle[count]))
        {
            ret_status = NOT_OK;
        }
    }

    /* To destory the parambag */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, NAV_INVALID_HANDLE))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_016_DiscGetPropForRendererDevice
*
*  Description     : Testcase to get session properties for the Renderer device
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Create & set the parambag for RendererDevices using
*                       Test_NAVMRDVR_DiscSetParambagValues()
*                    3)Start discovery using
*                       NAVIGATOR_API_DeviceDiscoveryStart()
*                    4)Get session properties for list of devices using 
*                      Test_NAVMRDVR_DiscGetDeviceListReqt()
*
*                  [PASS Criteria]: All steps shall return status OK
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_016_DiscGetPropForRendererDevice(ULONG testcase_id)
{
    STATUS                      ret_status          = NOT_OK;
    NAV_API_STATUS              navigator_status    = NAV_STATUS_NOT_OK;
    PARAMBAG_API_STATUS         parambag_status     = PARAMBAG_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle    = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag           = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMRDVR_SESSION_PROP  test_session_prop   = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_016_DiscGetPropForRendererDevice", "ENTRY"));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();

        parambag_status = Test_NAVMRDVR_DiscSetParambagForRendererDevice(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }
        
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_016_DiscGetPropForRendererDevice", 
            "<<<<<<<DEVICE DISCOVERY STARTED>>>>>>> --- NAVIGATOR_API_DeviceDiscoveryStart()"));
        
        /* API to discover the devices */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                             &discovery_handle,
                                             param_bag, 
                                             Test_NAVMRDVR_DeviceDiscoveryCallBack);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_016_DiscGetPropForRendererDevice",
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart---FAILED, navigator_status:[%u]",
                navigator_status));
            break;
        }

        /* Time dly for device discovery */
        OSTimeDly(TEST_NAVMRDVR_DELAY_IN_TICKS);

        if(f_test_navmrdvr_device_count == 0)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_016_DiscGetPropForRendererDevice",
                "$$$$$ NO DEVICES DISCOVERED, f_test_device_count=[%u]",
                f_test_navmrdvr_device_count));
            ret_status = OK; /* As of now navigator is not supporting for renderer device */
            break;
        }

        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        test_session_prop.discovery_handle  = discovery_handle;
        test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.num_of_propt_req  = 1;
        test_session_prop.start_indx        = 0;
        test_session_prop.req_count         = f_test_navmrdvr_device_count;
        test_session_prop.query_status      = NAV_QUERY_STATUS_OK;

        /* Function to get session properties for the list of devices */
        navigator_status = Test_NAVMRDVR_DiscGetDeviceListReqt(&test_session_prop);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        ret_status = OK;
                
    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }
    
    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);
    
    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_017_DiscInStandByMode()
*
*  Description     : Testcase to discover the device in standby mode
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Set standby mode using APISetStandby()
*                    3)Discover MRDVR servers And get the parambag & discovery
*                      handles using Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery()
*                    4)Set to normal-mode using APISetStandby()
*                    3)Validate the testcases using the func
*                      Test_NAVMRDVR_DeviceDiscoveryValidation()
*                    4)Destroy the parambag & stop the discovery using 
*                      Test_NAVMRDVR_DiscDestoryHandles()              
*
*                  [PASS Criteria] : Test_NAVMRDVR_DeviceDiscoveryValidation()
*                                    shall return status NAV_STATUS_OK
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_017_DiscInStandByMode(ULONG testcase_id)
{
    STATUS                 status            = NOT_OK;
    STATUS                 ret_status        = NOT_OK;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE   discovery_handle  = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG param_bag         = PARAMBAG_INVALID_HANDLE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_017_DiscInStandByMode", "ENTRY"));
    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();
        
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_017_DiscInStandByMode",
            "APISetStandby(STANDBY_MODE)---CALLED"));

        /* Api to set standby mode */
        status = APISetStandby(STANDBY_MODE);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_017_DiscInStandByMode",
                "!!!!!APISetStandby(STANDBY_MODE)---FAILED, status=[%d]",
                status));
            break;
        }

        /* Func to discover the MRDVR servers */
        status = Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery(&discovery_handle, &param_bag);
        if(OK != status)
        {
            APISetStandby(NORMAL_MODE);
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_017_DiscInStandByMode",
            "APISetStandby(NORMAL_MODE)---CALLED"));

        /* calling Api to set normal mode again */
        status = APISetStandby(NORMAL_MODE);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_017_DiscInStandByMode",
                "!!!!!APISetStandby(NORMAL_MODE)---FAILED, status=[%d]", status));
            break;
        }

        /* Function to validate the testcase */
        navigator_status = Test_NAVMRDVR_DeviceDiscoveryValidation(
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
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);
    
    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_018_DiscStandbyInMiddleOfDiscovery()
*
*  Description     : Testcase to set standby mode in middle of discovery
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)create a parambag & set the default values for discovery
*                      using Test_NAVMRDVR_DiscSetParambagValues()
*                    3)start the discovery using 
*                      NAVIGATOR_API_DeviceDiscoveryStart()
*                    4)Go to standby mode in middle of the discovery using
*                      APISetStandby()
*                    5)Validate the testcases using the func
*                      Test_NAVMRDVR_DeviceDiscoveryValidation()
*                    6)Destroy the parambag & stop the discovery using 
*                      Test_NAVMRDVR_DiscDestoryHandles()              
*
*                  [PASS Criteria] : Test_NAVMRDVR_DeviceDiscoveryValidation()
*                                    shall return status NAV_STATUS_OK
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_018_DiscStandbyInMiddleOfDiscovery(ULONG testcase_id)
{
    STATUS                 status            = NOT_OK;
    STATUS                 ret_status        = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status   = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag         = PARAMBAG_INVALID_HANDLE;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE   discovery_handle  = NAV_INVALID_HANDLE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_018_DiscStandbyInMiddleOfDiscovery", "ENTRY"));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();
        
        /* To create the parameter bag & set the default values for discovery */
        parambag_status = Test_NAVMRDVR_DiscSetParambagValues(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_018_DiscStandbyInMiddleOfDiscovery", 
            "<<<<<<<DEVICE DISCOVERY STARTED>>>>>>>"));

        /* API to start device discovery */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle, 
                                                              param_bag,
                                                              Test_NAVMRDVR_DeviceDiscoveryCallBack);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_018_DiscStandbyInMiddleOfDiscovery", 
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        /* Time dly for device discovery */
        OSTimeDly(TEST_NAVMRDVR_DELAY_IN_TICKS / 2);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_018_DiscStandbyInMiddleOfDiscovery",
            "APISetStandby(STANDBY_MODE)---CALLED"));

        /* Go to standby mode in middle of the discovery */
        status = APISetStandby(STANDBY_MODE);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_018_DiscStandbyInMiddleOfDiscovery",
                "!!!!!APISetStandby(STANDBY_MODE)---FAILED, status=[%d]", 
                status));
            break;
        }

        /* Time dly to complete device discovery */
        OSTimeDly(TEST_NAVMRDVR_DELAY_IN_TICKS / 2);

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_018_DiscStandbyInMiddleOfDiscovery",
            "APISetStandby(NORMAL_MODE)---CALLED"));

        /* Come back normal mode after discovery timeout */
        status = APISetStandby(NORMAL_MODE);
        if(OK != status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_018_DiscStandbyInMiddleOfDiscovery",
                "!!!!!APISetStandby(NORMAL_MODE)---FAILED, status=[%d]", 
                status));
            break;
        }

        /* Function to validate the testcase */
        navigator_status = Test_NAVMRDVR_DeviceDiscoveryValidation(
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
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);
    
    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_019_DiscStopBeforeGettingList
*
*  Description     : Testcase to stop MRDVR device discovery before get device
*                    list 
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)create a parambag & set the default values for discovery
*                      using Test_NAVMRDVR_DiscSetParambagValues()
*                    3)Discover MRDVR servers using 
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
STATUS NAVMRDVR_019_DiscStopBeforeGettingList(ULONG testcase_id)
{
    STATUS                 ret_status        = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status   = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag         = PARAMBAG_INVALID_HANDLE;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE   discovery_handle  = NAV_INVALID_HANDLE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_019_DiscStopBeforeGettingList", "ENTRY"));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();
        
        /* To create the parameter bag & set the default values for discovery */
        parambag_status = Test_NAVMRDVR_DiscSetParambagValues(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_019_DiscStopBeforeGettingList", 
            "<<<<<<<DEVICE DISCOVERY STARTED>>>>>>>"));

        /* API to start device discovery */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle, 
                                                param_bag, 
                                                Test_NAVMRDVR_DeviceDiscoveryCallBack);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_019_DiscStopBeforeGettingList", 
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_019_DiscStopBeforeGettingList", 
            "STOP DISCOVERY BEFORE GETTING LIST"));

        /* API to stop the device discovery */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStop(discovery_handle);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_019_DiscStopBeforeGettingList", 
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStop---FAILED, navigator_status=[%u]",
                navigator_status));
        }

        if(0 != f_test_navmrdvr_device_count)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_019_DiscStopBeforeGettingList", 
                "!!!!!DEVICES ARE DISCOVERING, f_test_navmrdvr_device_count=[%u]",
                (USHORT)f_test_navmrdvr_device_count));
            break;
        }

        ret_status = OK;
        
    }while(0);

    /* To destory the parambag */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, NAV_INVALID_HANDLE))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);
    
    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_020_DiscMultipleSessionsWtDiffParambag
*
*  Description     : Testcase to discover the devices in multiple sessions with
*                    different parambag in each session
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Create NAV_MAX_DISC_SESSIONS parambags & set default 
*                      values for discovery using
*                      Test_NAVMRDVR_DiscSetParambagValues()
*                    3)Start discovery in TEST_NAVMRDVR_NAV_SESSIONS sessions using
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
STATUS NAVMRDVR_020_DiscMultipleSessionsWtDiffParambag(ULONG testcase_id)
{
    STATUS                 ret_status        = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status   = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
    NAV_USHORT             count             = 0;
    NAV_USHORT             delete_count      = 0;
    PARAMBAG_PARAMETER_BAG param_bag[NAV_MAX_DISC_SESSIONS]        = {PARAMBAG_INVALID_HANDLE};
    NAV_OPERATION_HANDLE   discovery_handle[NAV_MAX_DISC_SESSIONS] = {NAV_INVALID_HANDLE};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_020_DiscMultipleSessionsWtDiffParambag", "ENTRY"));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();
        
        for(count = 0; count < TEST_NAVMRDVR_NAV_SESSIONS; count++)
        {
            /* To create the parameter bag & set the default values for discovery */
            parambag_status = Test_NAVMRDVR_DiscSetParambagValues(&param_bag[count]);
            if(PARAMBAG_STATUS_OK != parambag_status)
            {
                break;
            }
        
            /* Start discovery in 3 sessions */
            navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                                    &discovery_handle[count], 
                                                    param_bag[count],
                                                    Test_NAVMRDVR_DeviceDiscoveryCallBack);
            if(NAV_STATUS_ASYNC == navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_020_DiscMultipleSessionsWtDiffParambag", 
                    "[%u] session started, discovery_handle=[%u]",
                    count, discovery_handle[count]));
                delete_count++;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_020_DiscMultipleSessionsWtDiffParambag", 
                    "!!!!!NAVIGATOR_API_DeviceDiscoveryStart---FAILED, count=[%u], navigator_status=[%u]",
                    count, navigator_status));
                navigator_status = NAV_STATUS_NOT_OK;
                break;
            }
        } 

        /* Time dly for device discovery */
        OSTimeDly(TEST_NAVMRDVR_DELAY_IN_TICKS);

        if(navigator_status == NAV_STATUS_NOT_OK)
        {
            break;
        }
        
        for(count = 0; count < f_test_navmrdvr_fail_count; count++)
        {
            if(f_test_navmrdvr_fail_notify_type[count] == NAV_DEV_RETRIEVE_LIST)
            {
                ret_status = OK;
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_020_DiscMultipleSessionsWtDiffParambag", 
                    "CB func getting 'NAV_DEV_RETRIEVE_LIST' when started the discovery in multiple sessions by different parambag"));
            }
        }

        if(OK != ret_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_020_DiscMultipleSessionsWtDiffParambag", 
                "!!!!!CB func isn't getting 'NAV_DEV_RETRIEVE_LIST' when started the discovery in multiple sessions by different parambag"));
        }
        
    }while(0);

    for(count = 0; count < delete_count; count++)
    {
        /* To destory the parambag & to stop the device discovery */
        if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag[count], discovery_handle[count]))
        {
            ret_status = NOT_OK;
        }
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_021_DiscForVariousInputParams
*
*  Description     : Testcase to perform device discovery by set various
*                    parameters to the Parambag
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                      using Test_NAVMRDVR_DiscSetDefaultValues()
*                    2)create a parameter bag & set values from global structure 
*                       using Test_NAVMRDVR_DiscSetParambagByIndxValues()
*                    3)Start device discovery using 
*                       NAVIGATOR_API_DeviceDiscoveryStart()
*                    4)Destory parambag and stop device discovery using
*                      Test_NAVMRDVR_DiscDestoryHandles()
*
*                 [PASS Criteria] : 
*                   NAVMRDVR_TESTCASE_023- Device discovery should be success
*                   NAVMRDVR_TESTCASE_024- Notify type should be NAV_DEV_DISCOVERY_FAILED
*                   NAVMRDVR_TESTCASE_025- Notify type should be NAV_DEV_DISCOVERY_FAILED
*                   NAVMRDVR_TESTCASE_026- Notify type should be NAV_DEV_DISCOVERY_FAILED
*                   NAVMRDVR_TESTCASE_027- Notify type should be NAV_DEV_DISCOVERY_TIMEOUT
*                   NAVMRDVR_TESTCASE_028- None of the devices should discover
*                   NAVMRDVR_TESTCASE_029- None of the devices should discover
*                   NAVMRDVR_TESTCASE_030- None of the devices should discover
*
*  Parameters      : [IN] UBYTE indx - array index value
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_021_DiscForVariousInputParams(UBYTE indx)
{
    STATUS                   ret_status          = NOT_OK;
    PARAMBAG_API_STATUS      parambag_status     = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG   param_bag           = PARAMBAG_INVALID_HANDLE;
    NAV_API_STATUS           navigator_status    = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE     discovery_handle    = NAV_INVALID_HANDLE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_021_DiscForVariousInputParams", 
        "ENTRY, indx=[%u], testcase_id=[%u]",
        indx, f_test_navmrdvr_parambag_values[indx].testcase_id));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();

        parambag_status =  Test_NAVMRDVR_DiscSetParambagByIndxValues(&param_bag, indx);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_021_DiscForVariousInputParams", 
            "<<<<<<<DEVICE DISCOVERY STARTED>>>>>>>"));

        /* API to start device discovery */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle, param_bag,
                                                              Test_NAVMRDVR_DeviceDiscoveryCallBack);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_021_DiscForVariousInputParams", 
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        /* Time dly for device discovery */
        OSTimeDly(TEST_NAVMRDVR_DELAY_IN_TICKS);

        switch(f_test_navmrdvr_parambag_values[indx].testcase_id)
        {
            /*case NAVMRDVR_TESTCASE_023:
            {
                if(f_test_navmrdvr_device_count != 0)
                {
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                        "NAVMRDVR_021_DiscForVariousInputParams", 
                        "!!!!!No devices Discovered, device_count=[%u], TcId=[%u]",
                        f_test_navmrdvr_device_count, 
                        f_test_navmrdvr_parambag_values[indx].testcase_id));
                }
            }
            break;*/

            case NAVMRDVR_TESTCASE_021:
            case NAVMRDVR_TESTCASE_022:
            case NAVMRDVR_TESTCASE_023:
            case NAVMRDVR_TESTCASE_024:
            {
                if(f_test_navmrdvr_fail_notify_type[0] == NAV_DEV_DISCOVERY_FAILED)
                {
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                        "NAVMRDVR_021_DiscForVariousInputParams", 
                        "!!!!!Notify Type FAILED, NAV_DEV_DISCOVERY_FAILED != [%u], TcId=[%u]",
                        f_test_navmrdvr_fail_notify_type[0], 
                        f_test_navmrdvr_parambag_values[indx].testcase_id));
                }
            }
            break;

            case NAVMRDVR_TESTCASE_025:
            {
                if(f_test_navmrdvr_fail_notify_type[0] == NAV_DEV_DISCOVERY_TIMEOUT)
                {
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                        "NAVMRDVR_021_DiscForVariousInputParams", 
                        "!!!!!Notify Type FAILED, NAV_DEV_DISCOVERY_TIMEOUT != [%u], TcId=[%u]",
                        f_test_navmrdvr_fail_notify_type[0], 
                        f_test_navmrdvr_parambag_values[indx].testcase_id));
                }
            }
            break;

            case NAVMRDVR_TESTCASE_026:
            case NAVMRDVR_TESTCASE_027:
            case NAVMRDVR_TESTCASE_028:
            {
                if(f_test_navmrdvr_device_count == 0)
                {
                    ret_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                        "NAVMRDVR_021_DiscForVariousInputParams", 
                        "!!!!!Getting the Devices [Should not get], device_count=[%u], TcId=[%u]",
                        f_test_navmrdvr_device_count, 
                        f_test_navmrdvr_parambag_values[indx].testcase_id));
                }
            }
            break;
        }
        
    }while(0);

    /* To destory parambag & to stop the device discovery */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, 
                            f_test_navmrdvr_parambag_values[indx].testcase_id);
    
    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_029_DiscInfoReqForVariousParams
*
*  Description     : Testcase to get device info request for the invalid parameter
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Discover MRDVR servers And get parambag & discovery
*                      handles using Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery()
*                    3) NAVMRDVR_TESTCASE_029: Set invalid req type
*                       NAVMRDVR_TESTCASE_030: Set invalid device number
*                    4)Try to get session properties using
*                      Test_NAVMRDVR_DiscGetDeviceInfoReqt()
*                    5)Destroy the parambag & stop the discovery using 
*                      Test_NAVMRDVR_DiscDestoryHandles() 
*
*                  [PASS Criteria]: Step-4 should return
*                           NAVMRDVR_TESTCASE_029: NAV_STATUS_INVALID_PARAMS
*                           NAVMRDVR_TESTCASE_030: NAV_STATUS_NOT_OK
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_029_DiscInfoReqForVariousParams(ULONG testcase_id)
{
    NAV_API_STATUS             navigator_status     = NAV_STATUS_NOT_OK;
    NAV_API_STATUS             exp_navigator_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE       discovery_handle     = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG     param_bag            = PARAMBAG_INVALID_HANDLE;
    STATUS                     status               = NOT_OK;
    STATUS                     ret_status           = NOT_OK;         
    TEST_NAVMRDVR_SESSION_PROP test_session_prop    = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_029_DiscInfoReqForVariousParams", 
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();

        /* Func to discover the MRDVR servers */
        status = Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery(&discovery_handle, &param_bag);
        if(status != OK)
        {
            break;
        }
        
        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
        test_session_prop.discovery_handle  = discovery_handle;
        test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.num_of_propt_req  = 1;

        if(NAVMRDVR_TESTCASE_029 == testcase_id)
        {
            test_session_prop.reqt_type = (NAV_DEVICE_INFO_REQUEST_TYPE)TEST_NAVMRDVR_INVALID_VALUE;
            test_session_prop.dev_num   = f_test_navmrdvr_device_num[0];
            exp_navigator_status        = NAV_STATUS_INVALID_PARAMS;
        }

        if(NAVMRDVR_TESTCASE_030 == testcase_id)
        {
            test_session_prop.reqt_type = NAV_DEVICE_INFO_PARTIAL;
            test_session_prop.dev_num   = 0;
            exp_navigator_status        = NAV_STATUS_NOT_OK;
        }

        /* Function to get the session properties from the dev num */
        navigator_status = Test_NAVMRDVR_DiscGetDeviceInfoReqt(&test_session_prop);

        if(exp_navigator_status != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_029_DiscInfoReqForVariousParams", 
                "!!!!!NAVIGATOR_API_DiscGetDeviceInfoReq---FAILED, navigator_status==> Exp:%u, Act:%u",
                exp_navigator_status, navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_031_DiscListReqForVariousParams
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Discover MRDVR servers And get parambag & discovery
*                      handles using Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery()
*                    3) NAVMRDVR_TESTCASE_031: Request prop for devices more than
*                                              discovered 
*                       NAVMRDVR_TESTCASE_032: Pass start indx other than 0
*                       NAVMRDVR_TESTCASE_033: Set invalid start index
*                       NAVMRDVR_TESTCASE_034: Set invalid request type
*                    4)Try to get session properties using
*                      Test_NAVMRDVR_DiscGetDeviceListReqt()
*                    5)Destroy the parambag & stop the discovery using 
*                      Test_NAVMRDVR_DiscDestoryHandles() 
*
*                  [PASS Criteria]: Step-4 should return NAV_STATUS_NOT_OK
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_031_DiscListReqForVariousParams(ULONG testcase_id)
{
    STATUS                      ret_status        = NOT_OK;
    STATUS                      status            = NOT_OK;
    NAV_API_STATUS              navigator_status  = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle  = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag         = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMRDVR_SESSION_PROP  test_session_prop = {0};
    NAV_USHORT                  exp_num_prop      = 0;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_031_DiscListReqForVariousParams", 
        "ENTRY, TestcaseId=[%u]", testcase_id));
    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();

        /* Func to discover the MRDVR servers */
        status = Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery(&discovery_handle, &param_bag);
        if(OK != status)
        {
            break;
        }

        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.num_of_propt_req  = 1;
        test_session_prop.discovery_handle  = discovery_handle;

        if(NAVMRDVR_TESTCASE_031 == testcase_id)
        {
            test_session_prop.reqt_type    = NAV_DEVICE_INFO_PARTIAL;
            test_session_prop.start_indx   = 0;
            test_session_prop.req_count    = f_test_navmrdvr_device_count + f_test_navmrdvr_device_count;
            test_session_prop.query_status = NAV_QUERY_STATUS_OK;
            exp_num_prop                   = f_test_navmrdvr_device_count;
        }

        if(NAVMRDVR_TESTCASE_032 == testcase_id)
        {
            test_session_prop.reqt_type    = NAV_DEVICE_INFO_PARTIAL;
            test_session_prop.start_indx   = f_test_navmrdvr_device_count - 1;
            test_session_prop.req_count    = f_test_navmrdvr_device_count;
            test_session_prop.query_status = NAV_QUERY_STATUS_OK;
            exp_num_prop                   = 1;
        }

        if(NAVMRDVR_TESTCASE_033 == testcase_id)
        {
            test_session_prop.reqt_type    = NAV_DEVICE_INFO_PARTIAL;
            test_session_prop.start_indx   = f_test_navmrdvr_device_count;
            test_session_prop.req_count    = f_test_navmrdvr_device_count;
            test_session_prop.query_status = NAV_QUERY_STATUS_NOT_OK;
            exp_num_prop                   = 0;
        }

        if(NAVMRDVR_TESTCASE_034 == testcase_id)
        {
            test_session_prop.reqt_type    = (NAV_DEVICE_INFO_REQUEST_TYPE)TEST_NAVMRDVR_INVALID_VALUE;
            test_session_prop.start_indx   = 0;
            test_session_prop.req_count    = f_test_navmrdvr_device_count;
            test_session_prop.query_status = NAV_QUERY_STATUS_NOT_OK;
            exp_num_prop                   = 0;
        }

        /* Function to get session properties for the list of devices */
        navigator_status = Test_NAVMRDVR_DiscGetDeviceListReqt(&test_session_prop);
        if(NAV_STATUS_NOT_OK == navigator_status)
        {
            break;
        }

        test_session_prop.req_count = exp_num_prop;

        /* Function to validate the testcase from the prop callback values */
        ret_status = Test_NAVMRDR_DiscDeviceListReqCBValidation(&test_session_prop);
                
    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }
    
    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);
    
    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_035_DiscInfoReqStrForVariousParams
*
*  Description     : Testcase to get device info str request for the invalid 
*                    parameter
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Discover MRDVR servers And get parambag & discovery
*                      handles using Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery()
*                    3) NAVMRDVR_TESTCASE_035: Set invalid req type
*                       NAVMRDVR_TESTCASE_036: Set invalid udn string
*                    4)Try to get session properties using
*                      Test_NAVMRDVR_DiscGetDeviceInfoReqtStr()
*                    5)Destroy the parambag & stop the discovery using 
*                      Test_NAVMRDVR_DiscDestoryHandles() 
*
*                  [PASS Criteria]: Step-4 should return
*                           NAVMRDVR_TESTCASE_035: NAV_STATUS_INVALID_PARAMS
*                           NAVMRDVR_TESTCASE_036: NAV_STATUS_NOT_OK
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_035_DiscInfoReqStrForVariousParams(ULONG testcase_id)
{
    STATUS                         ret_status        = NOT_OK;
    STATUS                         status            = NOT_OK;
    NAV_API_STATUS                 navigator_status  = NAV_STATUS_NOT_OK;
    NAV_API_STATUS                 exp_nav_status    = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE           discovery_handle  = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG         param_bag         = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMRDVR_SESSION_PROP     test_session_prop = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_035_DiscInfoReqStrForVariousParams", 
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();

        /* Func to discover the MRDVR servers & to get the UDN str of the dev */
        status = Test_NAVMRDVR_DiscGetSystemUdnStr(&discovery_handle,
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

        if(NAVMRDVR_TESTCASE_035 == testcase_id)
        {
            test_session_prop.reqt_type = (NAV_DEVICE_INFO_REQUEST_TYPE)TEST_NAVMRDVR_INVALID_VALUE;
            exp_nav_status = NAV_STATUS_INVALID_PARAMS;
        }

        if(NAVMRDVR_TESTCASE_036 == testcase_id)
        {
            test_session_prop.reqt_type = NAV_DEVICE_INFO_PARTIAL;
            strcpy((char *)test_session_prop.udn_str, (char *)TEST_NAVMRDVR_INVALID_UDN_STR);
            exp_nav_status = NAV_STATUS_NOT_OK;
        }

        /* Function to get the session properties from the dev UDN str */
        navigator_status = Test_NAVMRDVR_DiscGetDeviceInfoReqtStr(&test_session_prop);

        if(exp_nav_status != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_035_DiscInfoReqStrForVariousParams", 
                "!!!!!Test_NAVMRDVR_DiscGetDeviceInfoReqtStr FAILED, exp_nav_status=[%u] navigator_status=[%u]",
                exp_nav_status, navigator_status));
            break;
        }

        ret_status = OK;
                
    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(PARAMBAG_INVALID_HANDLE, discovery_handle))
    {
        ret_status = NOT_OK;
    }
    
    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_037_DiscStopInOneSession
*
*  Description     : Testcase to stop the descovery in one session
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Create a parambag & set default values for discovery
*                      using Test_NAVMRDVR_DiscSetParambagValues()
*                    3)Start discovery in 2 sessions using
*                       NAVIGATOR_API_DeviceDiscoveryStart()
*                    4)Stop discovery of one session using 
*                       Test_NAVMRDVR_DiscDestoryHandles()
*                    4)start discovery in one more session using 
*                      NAVIGATOR_API_DeviceDiscoveryStart()
*                    5)finally stop all discovery session using
*                       Test_NAVMRDVR_DiscDestoryHandles()
*
*                  [PASS Criteria]: NAV_DEV_RETRIEVE_LIST notification should 
*                                   be recieved in discovery callback func
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_037_DiscStopInOneSession(ULONG testcase_id)
{
    STATUS                 ret_status        = NOT_OK;
    STATUS                 status            = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status   = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag         = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE   discovery_handle[3] = {NAV_INVALID_HANDLE};
    NAV_USHORT             count             = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_037_DiscStopInOneSession", "ENTRY"));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();
        
        /* To create the parameter bag & set the default values for discovery */
        parambag_status = Test_NAVMRDVR_DiscSetParambagValues(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_037_DiscStopInOneSession", 
            "<<<<<<<DEVICE DISCOVERY STARTED IN MULTIPLE SESSIONS>>>>>>>"));
        
        /* Start discovery in one session */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                                &discovery_handle[0], 
                                                param_bag,
                                                Test_NAVMRDVR_DeviceDiscoveryCallBack);

        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_037_DiscStopInOneSession", 
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart[0]---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        } 

        /* Start discovery in 3 sessions */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                                &discovery_handle[1], 
                                                param_bag,
                                                Test_NAVMRDVR_DeviceDiscoveryCallBack);

        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_037_DiscStopInOneSession", 
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart[1]---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        status = Test_NAVMRDVR_DiscDestoryHandles(PARAMBAG_INVALID_HANDLE, discovery_handle[0]);
        if(OK != status)
        {
            break;
        }

        discovery_handle[0] = NAV_INVALID_HANDLE;

        /* Start discovery in 3 sessions */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                                &discovery_handle[2], 
                                                param_bag,
                                                Test_NAVMRDVR_DeviceDiscoveryCallBack);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_037_DiscStopInOneSession", 
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart[3]---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        /* Time dly for device discovery */
        OSTimeDly(TEST_NAVMRDVR_DELAY_IN_TICKS);

        ret_status = OK;

    }while(0);

    for(count = 0; count < 3; count++)
    {
        /* To stop the device discovery for all sessions */
        if(OK != Test_NAVMRDVR_DiscDestoryHandles(PARAMBAG_INVALID_HANDLE, discovery_handle[count]))
        {
            ret_status = NOT_OK;
        }
    }

    /* To destory the parambag */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, NAV_INVALID_HANDLE))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);
    
    return(ret_status);
}



/*******************************************************************************
*
*  Function Name   : NAVMRDVR_038_DiscInvalidParmInOneSession
*
*  Description     : Testcase to pass invalid parambag in one session when start 
*                    the MRDVR discovery in multiple sessions
*
*                  [Steps]:
*                    1)Initialise to the callback values using
*                      Test_NAVMRDVR_DiscSetDefaultValues()
*                    2)Create a parameter bag & set the default values for
*                      discovery Test_NAVMRDVR_DiscSetParambagValues()
*                    3)Create one more parambag and set invalid dev-type using
*                       Test_NAVMRDVR_DiscSetParambagForInvalidDevice()
*                    4)Start discovery in 2 sessions for the above 2 parambags
*                       using NAVIGATOR_API_DeviceDiscoveryStart()
*                    5)Destory parambag & stop device discovery for both 2
*                       sessions using Test_NAVMRDVR_DiscDestoryHandles()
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
STATUS NAVMRDVR_038_DiscInvalidParmInOneSession(ULONG testcase_id)
{
    STATUS                 ret_status         = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status    = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS         navigator_status   = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag[2]       = {PARAMBAG_INVALID_HANDLE};
    NAV_OPERATION_HANDLE   discovery_handle[2]= {NAV_INVALID_HANDLE};
    NAV_USHORT             count              = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_038_DiscInvalidParmInOneSession", "ENTRY"));
    
    do
    {   
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();
        
        /* To create a parameter bag & set the default values for discovery */
        parambag_status = Test_NAVMRDVR_DiscSetParambagValues(&param_bag[0]);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        parambag_status = Test_NAVMRDVR_DiscSetParambagForInvalidDevice(&param_bag[1]);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_038_DiscInvalidParmInOneSession", 
            "<<<<<<<DEVICE DISCOVERY STARTED IN MULTIPLE SESSIONS>>>>>>>"));

        for(count = 0; count < 2; count++) /* To start discovery in 2 sessions */
        {
            /* API to start device discovery */
            navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                                    &discovery_handle[count], 
                                                    param_bag[count],
                                                    Test_NAVMRDVR_DeviceDiscoveryCallBack);
            if(NAV_STATUS_ASYNC == navigator_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_038_DiscInvalidParmInOneSession", 
                    "[%u] session started, discovery_handle=[%u]",
                    count, discovery_handle[count]));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_038_DiscInvalidParmInOneSession", 
                    "!!!!!NAVIGATOR_API_DeviceDiscoveryStart---FAILED, count=[%u], navigator_status=[%u]",
                    count, navigator_status));
                navigator_status = NAV_STATUS_NOT_OK;
                break;
            }
        }

        /* Time dly for device discovery */
        OSTimeDly(TEST_NAVMRDVR_DELAY_IN_TICKS);

        if(navigator_status == NAV_STATUS_NOT_OK)
        {
            break;
        }

        /* Function to validate the testcase */
        navigator_status = Test_NAVMRDVR_DeviceDiscoveryValidation(
                                                    &discovery_handle[0], 
                                                    NAV_DEV_ADDED_COMPATIBLE, 
                                                    NAV_API_TYPE_DISCOVERY, 
                                                    1);
        if(NAV_STATUS_OK != navigator_status)
        {   
            break;
        }
        
        for(count = 0; count < f_test_navmrdvr_fail_count; count++)
        {
            if((f_test_navmrdvr_fail_notify_type[count] == NAV_DEV_DISCOVERY_FAILED) &&
               (f_test_navmrdvr_fail_handle[count]      == discovery_handle[1]))
            {
                ret_status = OK;
                break;
            }
            else
            if(count == (f_test_navmrdvr_fail_count - 1))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_038_DiscInvalidParmInOneSession", 
                    "!!!!!CB func doesn't get 'NAV_DEV_DISCOVERY_FAILED'"));
            }
        }
        
    }while(0);

    for(count = 0; count < 2; count++)
    {
        /* To destory the parambag & to stop the device discovery */
        if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag[count], discovery_handle[count]))
        {
            ret_status = NOT_OK;
        }
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_039_DiscWthInvalidSessPropType
*
*  Description     : Testcase to pass both valid & invalid session type to get
*                    device properties
*
*                  [Steps]:
*                    1)Initialise to the callback values using
*                      Test_NAVMRDVR_DiscSetDefaultValues()
*                    2)Discover MRDVR Servers using
*                      Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery()
*                    3)Set both valid and invlaid session property type
*                    4)Get session properties for both types using
*                       NAVIGATOR_API_GetSessionProperties()
*                    5)validate results for the valid session property type
*                       using Test_NAVMRDR_DiscDeviceListReqCBValidation() &
*                       Test_NAVMRDR_DiscDeviceListPropValidation()
*                    6)Destory parambag & stop device discovery using
*                       Test_NAVMRDVR_DiscDestoryHandles()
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
STATUS NAVMRDVR_039_DiscWthInvalidSessPropType(ULONG testcase_id)
{
    STATUS                      status                = NOT_OK;
    STATUS                      ret_status            = NOT_OK;
    NAV_API_STATUS              navigator_status      = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle      = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag             = PARAMBAG_INVALID_HANDLE;
    NAV_DEVICE_LIST_REQUEST     device_info_partial   = {0};
    NAV_DEVICE_LIST_REQUEST     device_info_complete  = {0};
    NAV_SESSION_PROPERTY        session_properties[2] = {{0}};
    TEST_NAVMRDVR_SESSION_PROP  test_session_prop     = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_039_DiscWthInvalidSessPropType", "ENTRY"));

    /* Func to initialise to the callback values */
    Test_NAVMRDVR_DiscSetDefaultValues();

    do
    {   
        /* Func to discover the MRDVR servers */
        status = Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery(&discovery_handle, &param_bag);
        if(OK != status)
        {
            break;
        }

        device_info_partial.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO) * f_test_navmrdvr_device_count);
        device_info_complete.application_mem.allocated_memory = (void *) NAV_PORT_malloc(sizeof(NAV_DEVICE) * f_test_navmrdvr_device_count);
        if((NULL == device_info_partial.application_mem.allocated_memory) ||
           (NULL == device_info_complete.application_mem.allocated_memory))
        {
            break;
        }

        memset(device_info_partial.application_mem.allocated_memory,  0x00, sizeof(NAV_PARTIAL_DEVICE_INFO) * f_test_navmrdvr_device_count);
        memset(device_info_complete.application_mem.allocated_memory, 0x00, sizeof(NAV_DEVICE) * f_test_navmrdvr_device_count);

        device_info_partial.starting_index   = 0;
        device_info_partial.requested_count  = f_test_navmrdvr_device_count;
        device_info_partial.type_of_request  = NAV_DEVICE_INFO_PARTIAL;

        device_info_complete.starting_index  = 0;
        device_info_complete.requested_count = f_test_navmrdvr_device_count;
        device_info_complete.type_of_request = NAV_DEVICE_INFO_COMPLETE;

        session_properties[0].type                    = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        session_properties[0].data.aggr_data.data     = (void *)&device_info_partial;
        session_properties[0].data.aggr_data.data_len = sizeof(NAV_DEVICE_LIST_REQUEST);

        session_properties[1].type                    = (NAV_SESSION_PROPERTY_TYPE)TEST_NAVMRDVR_INVALID_VALUE;
        session_properties[1].data.aggr_data.data     = (void *)&device_info_complete;
        session_properties[1].data.aggr_data.data_len = sizeof(NAV_DEVICE_LIST_REQUEST);
            
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_039_DiscWthInvalidSessPropType", 
            "NAVIGATOR_API_GetSessionProperties() CALLED, discovery_handle=[%u]",
            discovery_handle));

        /* API to get session properties of the device */
        navigator_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                              discovery_handle, 
                                                              session_properties,
                                                              2, 
                                                              Test_NAVMRDVR_DiscPropertiesCallBack);

        if(NAV_STATUS_INVALID_PARAMS != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_039_DiscWthInvalidSessPropType", 
                "!!!!!NAVIGATOR_API_GetSessionProperties---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        /* Pend semaphore until to get session properties callback */
        CoreDroidSemPend(TEST_NAVMRDVR_DELAY_IN_TICKS);
        OSTimeDly(50);

        test_session_prop.discovery_handle  = discovery_handle;
        test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.req_count         = f_test_navmrdvr_device_count;
        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        test_session_prop.query_status      = NAV_QUERY_STATUS_OK;

        /* Function to validate the testcase from the prop callback values */
        ret_status = Test_NAVMRDR_DiscDeviceListReqCBValidation(&test_session_prop);
        if(OK != ret_status)
        {
            break;
        }

        /* Function to validate the TC by the list property */
        ret_status = Test_NAVMRDR_DiscDeviceListPropValidation(&session_properties[0],
                                                               f_test_navmrdvr_device_count);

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
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_040_DiscForIncompleteParams
*
*  Description     : Testcase to start the device discovery by set the incomplete
*                    parameters
*
*                  [Steps]:
*                    1)Initialise to the callback values using
*                      Test_NAVMRDVR_DiscSetDefaultValues()
*                    2)Create a parambag using PARAMBAG_API_Create() 
*                    3) NAVMRDVR_TESTCASE_040: Dont set device type
*                       NAVMRDVR_TESTCASE_041: Dont set navigator type
*                       NAVMRDVR_TESTCASE_042: Dont set any timeout value
*                       NAVMRDVR_TESTCASE_043: Dont set the device filter
*                    4)Set Parameter using PARAMBAG_API_SetParameter()
*                    5)Start device discovery for incomplete params using
*                       NAVIGATOR_API_DeviceDiscoveryStart()
*                    6)Destory parambag & stop device discovery using
*                       Test_NAVMRDVR_DiscDestoryHandles()
*
*                  [PASS Criteria] :
*           NAVMRDVR_TESTCASE_040: Get notify type as NAV_DEV_DISCOVERY_FAILED
*           NAVMRDVR_TESTCASE_041: Get notify type as NAV_DEV_DISCOVERY_FAILED
*           NAVMRDVR_TESTCASE_042: Test_NAVMRDVR_DeviceDiscoveryValidation() shall
*                                   return NAV_STATUS_OK
*           NAVMRDVR_TESTCASE_043: None of the devices shall be discovered
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_040_DiscForIncompleteParams(ULONG testcase_id)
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
        "NAVMRDVR_040_DiscForIncompleteParams", 
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();
                 
        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_040_DiscForIncompleteParams", 
                "!!!!!PARAMBAG_API_Create--FAILED, parambag_status:[%u]", 
                parambag_status));
            break;
        }

        device_filter.number_of_device_filters     = 1;
        device_filter.device_filters[0].string_len = sizeof(TEST_NAVMRDVR_FILTER_STRING);
        strcpy((char *)device_filter.device_filters[0].string, (char *)TEST_NAVMRDVR_FILTER_STRING);

        if(NAVMRDVR_TESTCASE_040 != testcase_id)
        {
            /* add the discovery device type */
            discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
            discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
            discovery_params[count].data.int_value          = (PARAMBAG_ULONG)DLNA_DISCOVER_DMS;
            count++;
        }

        if(NAVMRDVR_TESTCASE_041 != testcase_id)
        {
            /* add the navigator device type */
            discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
            discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
            discovery_params[count].data.int_value          = (PARAMBAG_ULONG)DLNA_DMP;
            count++;
        }

        if(NAVMRDVR_TESTCASE_042 != testcase_id)
        {
            /* add the timeout value */
            discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
            discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_INT;
            discovery_params[count].data.int_value          = TEST_NAVMRDVR_TIMEOUT_VALUE;
            count++;
        }

        if(NAVMRDVR_TESTCASE_043 != testcase_id)
        {
            /* add the device filter */
            discovery_params[count].type                    = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_DEVICE_FILTER;
            discovery_params[count].data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
            discovery_params[count].data.aggr_data.data     = (void *)&device_filter;
            discovery_params[count].data.aggr_data.data_len = sizeof(NAV_DEVICE_FILTER);
            count++;
        }

        /* To set parametrs */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, 
                                                    discovery_params, count);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_040_DiscForIncompleteParams",
                "!!!!!PARAMBAG_API_SetParameter--FAILED, parambag_status:[%u]", 
                parambag_status));
                break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_040_DiscForIncompleteParams", 
            "<<<<<<<DEVICE DISCOVERY STARTED>>>>>>>"));

        /* API to start device discovery */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle,
                                                              param_bag,
                                                              Test_NAVMRDVR_DeviceDiscoveryCallBack);
        if(NAV_STATUS_ASYNC != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_040_DiscForIncompleteParams", 
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        /* Time dly for device discovery */
        OSTimeDly(TEST_NAVMRDVR_DELAY_IN_TICKS);

        if((NAVMRDVR_TESTCASE_040 == testcase_id) || (NAVMRDVR_TESTCASE_041 == testcase_id))
        {
            if((NAV_DEV_DISCOVERY_FAILED == f_test_navmrdvr_fail_notify_type[0]) &&
               (discovery_handle         == f_test_navmrdvr_fail_handle[0]))
            {
                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_040_DiscForIncompleteParams", 
                    "!!!!!FAILED, notify_type=[%u], discovery_handle=[%u]",
                    f_test_navmrdvr_fail_notify_type[0], f_test_navmrdvr_fail_handle[0]));
                break;
            }
        }

        if(NAVMRDVR_TESTCASE_042 == testcase_id)
        {
            /* Function to validate the testcase */
            navigator_status = Test_NAVMRDVR_DeviceDiscoveryValidation(
                                                        &discovery_handle, 
                                                        NAV_DEV_ADDED_COMPATIBLE, 
                                                        NAV_API_TYPE_DISCOVERY, 1);
            if(NAV_STATUS_OK == navigator_status)
            {
                ret_status = OK;
            }
        }

        if(NAVMRDVR_TESTCASE_043 == testcase_id)
        {
            if(f_test_navmrdvr_device_count == 0)
            {
                ret_status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_040_DiscForIncompleteParams", 
                    "!!!!!FAILED, device_count=[%u]", f_test_navmrdvr_device_count));
                break;
            }
        }

    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);
    
    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_044_DiscMoreThanMaxSessions
*
*  Description     : Testcase to start the discovery beyond the maximum sessions
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)create a parameter bag & set default values for discovery
*                      using Test_NAVMRDVR_DiscSetParambagValues()
*                    3)Start discovery beyond the NAV_MAX_DISC_SESSIONS sessions
*                       using NAVIGATOR_API_DeviceDiscoveryStart()
*                    4)Destroy the parambag & stop the discovery for all started 
*                      sessions using Test_NAVMRDVR_DiscDestoryHandles()  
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
STATUS NAVMRDVR_044_DiscMoreThanMaxSessions(ULONG testcase_id)
{
    STATUS                 ret_status        = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status   = PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag         = PARAMBAG_INVALID_HANDLE;
    NAV_OPERATION_HANDLE   discovery_handle[NAV_MAX_DISC_SESSIONS + 1] = {NAV_INVALID_HANDLE};
    NAV_USHORT             count             = 0;
    NAV_USHORT             delete_count      = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_044_DiscMoreThanMaxSessions", "ENTRY"));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();
        
        /* To create a parameter bag & set the default values for discovery */
        parambag_status = Test_NAVMRDVR_DiscSetParambagValues(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_044_DiscMoreThanMaxSessions", 
            "<<<<<<<DEVICE DISCOVERY STARTED IN MULTIPLE SESSIONS>>>>>>>"));
        
        for(count = 0; count <= NAV_MAX_DISC_SESSIONS; count++)
        {
            /* Start discovery more than NAV_MAX_DISC_SESSIONS times */
            navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                                    &discovery_handle[count], 
                                                    param_bag,
                                                    Test_NAVMRDVR_DeviceDiscoveryCallBack);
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
                    "NAVMRDVR_044_DiscMoreThanMaxSessions", 
                    "!!!!!NAVIGATOR_API_DeviceDiscoveryStart---FAILED, count=[%u], navigator_status=[%u]",
                    count, navigator_status));
                navigator_status = NAV_STATUS_NOT_OK;
                break;
            }
        }

        /* Time dly for device discovery */
        OSTimeDly(TEST_NAVMRDVR_DELAY_IN_TICKS);

        for(count = 0; count <= delete_count; count++)
        {
            /* To stop the device discovery for all craeted sessions */
            if(OK != Test_NAVMRDVR_DiscDestoryHandles(PARAMBAG_INVALID_HANDLE, discovery_handle[count]))
            {
                ret_status = NOT_OK;
            }   
        }
        
    }while(0);

    /* To destory the parambag */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, NAV_INVALID_HANDLE))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_045_DiscGetPropAfterDiscoveryStop
*
*  Description     : Try to get session prop of the device after stop the device 
*                    discovery
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                       using Test_NAVMRDVR_DiscSetDefaultValues()
*                    2)Discover MRDVR servers And get the parambag & discovery
*                      handles using Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery()
*                    4)Destroy the parambag & stop the discovery using 
*                      Test_NAVMRDVR_DiscDestoryHandles()
*                    3)Get session properties for the list of devices using
*                      Test_NAVMRDVR_DiscGetDeviceListReqt()             
* 
*                  [PASS Criteria] : Test_NAVMRDVR_DiscGetDeviceListReqt() shall
*                                    return NAV_STATUS_INVALID_PARAMS
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_045_DiscGetPropAfterDiscoveryStop(ULONG testcase_id)
{
    STATUS                      ret_status        = NOT_OK;
    STATUS                      status            = NOT_OK;
    NAV_API_STATUS              navigator_status  = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle  = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag         = PARAMBAG_INVALID_HANDLE;
    TEST_NAVMRDVR_SESSION_PROP  test_session_prop = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_045_DiscGetPropAfterDiscoveryStop", "ENTRY"));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();

        /* Func to discover the MRDVR servers */
        status = Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery(&discovery_handle, &param_bag);
        if(OK != status)
        {
            break;
        }
      
        /* To destory the parambag & to stop the device discovery */
        status = Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle);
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
        test_session_prop.req_count         = f_test_navmrdvr_device_count;
            
        /* Function to get session properties for the list of devices */ 
        navigator_status = Test_NAVMRDVR_DiscGetDeviceListReqt(&test_session_prop);
        if(NAV_STATUS_NOT_OK != navigator_status)
        {
            break;
        }
        
        ret_status = OK;
                
    }while(0);
    
    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);
    
    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_046_DiscWithoutSetParambag
*
*  Description     : Testcase to start the device discovery without set any 
*                    parameters to the parambag
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                       using Test_NAVMRDVR_DiscSetDefaultValues()
*                    2)Create a parambag using PARAMBAG_API_Create()
*                    3)Start discovery without set any parameters to the parambag
*                       using NAVIGATOR_API_DeviceDiscoveryStart()
*                    4)Destroy the parambag & stop the discovery using 
*                      Test_NAVMRDVR_DiscDestoryHandles()                 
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
STATUS NAVMRDVR_046_DiscWithoutSetParambag(ULONG testcase_id)
{
    STATUS                 ret_status        = NOT_OK;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
	NAV_API_STATUS         exp_nav_status    = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE   discovery_handle  = NAV_INVALID_HANDLE;
    PARAMBAG_API_STATUS    parambag_status   = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag         = PARAMBAG_INVALID_HANDLE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_046_DiscWithoutSetParambag", 
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();
        
        if(NAVMRDVR_TESTCASE_046 == testcase_id)
        {
            /* API to create a parameter bag */
            parambag_status =  PARAMBAG_API_Create(&param_bag);
            if(PARAMBAG_STATUS_OK != parambag_status)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                    "NAVMRDVR_046_DiscWithoutSetParambag", 
                    "!!!!!PARAMBAG_API_Create--FAILED, parambag_status:[%u]", 
                    parambag_status));
                break;
            }

			exp_nav_status = NAV_STATUS_ASYNC;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_046_DiscWithoutSetParambag", 
            "Started discovery without set any paremeters - NAVIGATOR_API_DeviceDiscoveryStart()"));
            
        /* API to discover the devices */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(
                                                 &discovery_handle,
                                                 param_bag, 
                                                 Test_NAVMRDVR_DeviceDiscoveryCallBack);
		if(NAV_STATUS_ASYNC == navigator_status)
		{
			/* Time dly for device discovery */
	        OSTimeDly(TEST_NAVMRDVR_DELAY_IN_TICKS);

	        if(NAV_DEV_DISCOVERY_FAILED != f_test_navmrdvr_fail_notify_type[0])
	        {
	            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
	                "NAVMRDVR_046_DiscWithoutSetParambag",
	                "!!!!!COMPARISION FAILED, notify_type, Exp=[%u] != Act[%u]",
	                (USHORT)NAV_DEV_DISCOVERY_FAILED,
	                f_test_navmrdvr_fail_notify_type[0]));
	            break;
	        }
		}
		else
		if(NAV_STATUS_NOT_OK == navigator_status)
		{
			discovery_handle = NAV_INVALID_HANDLE;
		}
        
        if(navigator_status != exp_nav_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_046_DiscWithoutSetParambag",
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart--FAILED, navigator_status: Exp:%u, Act:%u",
                exp_nav_status, navigator_status));
            break;
        }

        ret_status = OK;
        
    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);
    
    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_048_DiscStartForInvalidParams
*
*  Description     : Testcase to start the discovery for the NULL parameters
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                       using Test_NAVMRDVR_DiscSetDefaultValues()
*                    2)create a parameter bag & set default values for discovery
*                      using Test_NAVMRDVR_DiscSetParambagValues()
*                    3)Pass NULL parameters to the API
*                       NAVIGATOR_API_DeviceDiscoveryStart()
*                    4)Destroy parambag using Test_NAVMRDVR_DiscDestoryHandles()              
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
STATUS NAVMRDVR_048_DiscStartForInvalidParams(ULONG testcase_id)
{
    STATUS                 ret_status        = NOT_OK;
    PARAMBAG_API_STATUS    parambag_status   = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG param_bag         = PARAMBAG_INVALID_HANDLE;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE   discovery_handle  = NAV_INVALID_HANDLE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_048_DiscStartForInvalidParams", 
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();
        
        /* To create a parameter bag & set the default values for discovery */
        parambag_status = Test_NAVMRDVR_DiscSetParambagValues(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_048_DiscStartForInvalidParams", 
            "Called NAVIGATOR_API_DeviceDiscoveryStart() for invalid params"));

        if(NAVMRDVR_TESTCASE_048 == testcase_id)
        {
            /* API to start device discovery */
            navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(NULL, 
                                                                  param_bag,
                                                                  Test_NAVMRDVR_DeviceDiscoveryCallBack);
        }

        if(NAVMRDVR_TESTCASE_049 == testcase_id)
        {
            /* API to start device discovery */
            navigator_status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle, 
                                                                  param_bag,
                                                                  NULL);
        }

        if(NAV_STATUS_INVALID_PARAMS != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_048_DiscStartForInvalidParams", 
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStart---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        ret_status = OK;
        
    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);
    
    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_050_DiscStopForInvalidHandle
*
*  Description     : Testcase to stop the device discovery by passing the invalid
*                    discovery handle
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                    2)Discover MRDVR servers And get the parambag & discovery
*                      handles using Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery()
*                    3)Stop device discovery using
*                      NAVIGATOR_API_DeviceDiscoveryStop()
*                    4)Again stop the discovery for invalid handle using 
*                      NAVIGATOR_API_DeviceDiscoveryStop()  
*                    5)Destroy parambag using Test_NAVMRDVR_DiscDestoryHandles()                 
*
*                  [PASS Criteria]: Step-4 shall return NAV_STATUS_INVALID_PARAMS
*                                                        
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_050_DiscStopForInvalidHandle(ULONG testcase_id)
{
    STATUS                 status            = NOT_OK;
    STATUS                 ret_status        = NOT_OK;
    NAV_API_STATUS         navigator_status  = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE   discovery_handle  = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG param_bag         = PARAMBAG_INVALID_HANDLE;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "NAVMRDVR_050_DiscStopForInvalidHandle", 
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();
        
        /* Func to discover the MRDVR servers */
        status = Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery(&discovery_handle, &param_bag);
        if(status != OK)
        {
            Test_NAVMRDVR_DiscDestoryHandles(PARAMBAG_INVALID_HANDLE, discovery_handle);
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_050_DiscStopForInvalidHandle", "STOP DEVICE DISCOVERY"));

        /* API to stop the device discovery */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStop(discovery_handle);
        if(NAV_STATUS_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_050_DiscStopForInvalidHandle", 
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStop--FAILED, navigator_status:[%u]",
                navigator_status));
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_050_DiscStopForInvalidHandle", 
            "STOP DEVICE DISCOVERY FOR INVALID HANDLE"));

        if(NAVMRDVR_TESTCASE_051 == testcase_id)
        {
            discovery_handle = NAV_INVALID_HANDLE;
        }
        
        /* API to stop the device discovery */
        navigator_status = NAVIGATOR_API_DeviceDiscoveryStop(discovery_handle);
        if(NAV_STATUS_INVALID_PARAMS != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_050_DiscStopForInvalidHandle", 
                "!!!!!NAVIGATOR_API_DeviceDiscoveryStop--FAILED, navigator_status:[%u]",
                navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, NAV_INVALID_HANDLE))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);
    
    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_052_DiscGetPropertiesForInvalidParam
*
*  Description     : Testcase to pass invalid parameters to get the session
*                    properties
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                       using Test_NAVMRDVR_DiscSetDefaultValues()
*                    2)Discover MRDVR servers And get the parambag & discovery
*                      handles using Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery()
*                    3)Get session properties for the list of devices for below
*                       mentioned invalid values using
*                       Test_NAVMRDVR_DiscGetDeviceListReqt()
*                          NAVMRDVR_TESTCASE_052: Pass invalid property type
*                          NAVMRDVR_TESTCASE_053: Pass inavlid session type
*                          NAVMRDVR_TESTCASE_054: Pass inavlid discovery handle
*                    4)Stop device discovery & destroy parambag using 
*                      Test_NAVMRDVR_DiscDestoryHandles()     
*
*                  [PASS Criteria]: Step3 shall return NAV_STATUS_INVALID_PARAMS
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_052_DiscGetPropertiesForInvalidParam(ULONG testcase_id)
{
    STATUS                      status            = NOT_OK;
    STATUS                      ret_status        = NOT_OK;
    NAV_API_STATUS              navigator_status  = NAV_STATUS_NOT_OK;
    NAV_API_STATUS              exp_nav_status    = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle  = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag         = PARAMBAG_INVALID_HANDLE;        
    TEST_NAVMRDVR_SESSION_PROP  test_session_prop = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_052_DiscGetPropertiesForInvalidParam",
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Initialise global/static variables to its default values */
        Test_NAVMRDVR_DiscSetDefaultValues();

        /* Func to discover the MRDVR servers */
        status = Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery(&discovery_handle, &param_bag);
        if(OK != status)
        {
            break;
        }

        test_session_prop.num_of_propt_req  = 1;
        test_session_prop.reqt_type         = NAV_DEVICE_INFO_PARTIAL;
        test_session_prop.start_indx        = 0;
        test_session_prop.req_count         = f_test_navmrdvr_device_count;

        if(NAVMRDVR_TESTCASE_052 == testcase_id)
        {
            test_session_prop.session_prop_type = (NAV_SESSION_PROPERTY_TYPE)TEST_NAVMRDVR_INVALID_VALUE;
            test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
            test_session_prop.discovery_handle  = discovery_handle;
            exp_nav_status = NAV_STATUS_INVALID_PARAMS;
        }

        if(NAVMRDVR_TESTCASE_053 == testcase_id)
        {
            test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
            test_session_prop.session_type      = (NAV_SESSION_TYPE)TEST_NAVMRDVR_INVALID_VALUE;
            test_session_prop.discovery_handle  = discovery_handle;
            exp_nav_status = NAV_STATUS_INVALID_PARAMS;
        }

        if(NAVMRDVR_TESTCASE_054 == testcase_id)
        {
            test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
            test_session_prop.session_type      = NAV_SESSION_TYPE_DISCOVERY_SESSION;
            test_session_prop.discovery_handle  = NAV_INVALID_HANDLE;
            exp_nav_status = NAV_STATUS_NOT_OK;
        }

        /* Function to get session properties for the list of devices */
        navigator_status = Test_NAVMRDVR_DiscGetDeviceListReqt(&test_session_prop);

        if(exp_nav_status != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_052_DiscGetPropertiesForInvalidParam", 
                "!!!!!NAVIGATOR_API_GetSessionProperties---FAILED, navigator_status=>Exp:%u, Act:%u",
                exp_nav_status, navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_055_DiscGetPropForNullParam
*
*  Description     : Testcase to get session properties of the device by passing
*                    NULL parameter
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                       using Test_NAVMRDVR_DiscSetDefaultValues()
*                    2)Discover MRDVR servers And get the parambag & discovery
*                      handles using Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery()
*                    3)Call NAVIGATOR_API_GetSessionProperties() for null params
*                    4)Stop device discovery & destroy parambag using 
*                      Test_NAVMRDVR_DiscDestoryHandles()
*
*                  [PASS Criteria]: Step3 shall return NAV_STATUS_INVALID_PARAMS
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_055_DiscGetPropForNullParam(ULONG testcase_id)
{
    NAV_DEVICE_INFO_REQUEST     *device_info        = NULL;
    NAV_SESSION_PROPERTY        *session_properties = NULL;
    NAV_API_STATUS              navigator_status    = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle    = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag           = PARAMBAG_INVALID_HANDLE;
    STATUS                      status              = NOT_OK;
    STATUS                      ret_status          = NOT_OK;         
    TEST_NAVMRDVR_SESSION_PROP  test_session_prop   = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_055_DiscGetPropForNullParam", 
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();

        /* Func to discover the MRDVR servers */
        status = Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery(&discovery_handle, &param_bag);
        if(OK != status)
        {
            break;
        }

        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
        test_session_prop.reqt_type         = NAV_DEVICE_INFO_PARTIAL;

        /* Func to allocate memory to get session prop */
        navigator_status = Test_NAVMRDVR_DiscPropMemeoryAllocation((void *)&device_info, &session_properties, &test_session_prop, 1);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }
        
        device_info->device_number   =  f_test_navmrdvr_device_num[0];
        device_info->type_of_request =  test_session_prop.reqt_type;

        session_properties->type                    = test_session_prop.session_prop_type;
        session_properties->data.aggr_data.data     = (void *)device_info;
        session_properties->data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST);
            
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_055_DiscGetPropForNullParam", 
            "NAVIGATOR_API_GetSessionProperties() CALLED"));

        if(NAVMRDVR_TESTCASE_055 == testcase_id)
        {
            /* API to get session properties of the device for NULL parameter */
            navigator_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                                  discovery_handle, 
                                                                  NULL,
                                                                  1, 
                                                                  Test_NAVMRDVR_DiscPropertiesCallBack);
        }

        if(NAVMRDVR_TESTCASE_056 == testcase_id)
        {
            /* API to get session properties of the device for NULL call back */
            navigator_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                                  discovery_handle, 
                                                                  session_properties,
                                                                  1, 
                                                                  NULL);
        }

        if(NAV_STATUS_INVALID_PARAMS != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_055_DiscGetPropForNullParam", 
                "!!!!!NAVIGATOR_API_GetSessionProperties---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* Free the allocated memory */
    Test_NAVMRDVR_DiscPropMemoryFree(device_info, session_properties);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}


/*******************************************************************************
*
*  Function Name   : NAVMRDVR_057_DiscDeviceInfoReqForNullParam
*
*  Description     : Testcase to get device info request for null parameter
*
*                 [Steps]:
*                    1)Initialise global/static variables to its default values
*                       using Test_NAVMRDVR_DiscSetDefaultValues()
*                    2)Discover MRDVR servers And get the parambag & discovery
*                      handles using Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery()
*                    3)Pass null parameters to NAV_SESSION_PROPERTY struct for
*                      the property DEVICE_INFO_REQUEST.
*                    4)Call NAVIGATOR_API_GetSessionProperties()
*                    5)Stop device discovery & destroy parambag using 
*                      Test_NAVMRDVR_DiscDestoryHandles()
*
*                 [PASS Criteria]: Step4 should return NAV_STATUS_INVALID_PARAMS
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_057_DiscDeviceInfoReqForNullParam(ULONG testcase_id)
{
    STATUS                      status              = NOT_OK;
    STATUS                      ret_status          = NOT_OK;
    NAV_API_STATUS              navigator_status    = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle    = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag           = PARAMBAG_INVALID_HANDLE;
    NAV_DEVICE_INFO_REQUEST     *device_info        = NULL;
    NAV_SESSION_PROPERTY        *session_properties = NULL;         
    TEST_NAVMRDVR_SESSION_PROP  test_session_prop   = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_057_DiscDeviceInfoReqForNullParam", 
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();

        /* Func to discover the MRDVR servers */
        status = Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery(&discovery_handle, &param_bag);
        if(OK != status)
        {
            break;
        }

        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
        test_session_prop.reqt_type         = NAV_DEVICE_INFO_PARTIAL;

        /* Func to allocate memory to get session prop */
        navigator_status = Test_NAVMRDVR_DiscPropMemeoryAllocation((void *)&device_info, &session_properties, &test_session_prop, 1);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        device_info->device_number   =  f_test_navmrdvr_device_num[0];
        device_info->type_of_request =  test_session_prop.reqt_type;

        if(NAVMRDVR_TESTCASE_057 == testcase_id)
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

        if(NAVMRDVR_TESTCASE_058 == testcase_id)
        {
            session_properties->type                    = test_session_prop.session_prop_type;
            session_properties->data.aggr_data.data     = NULL;
            session_properties->data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST);
        }
            
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_057_DiscDeviceInfoReqForNullParam",
            "NAVIGATOR_API_GetSessionProperties() CALLED"));

        /* API to get session properties of the device */
        navigator_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                              discovery_handle, 
                                                              session_properties,
                                                              1, 
                                                              Test_NAVMRDVR_DiscPropertiesCallBack);

        if(NAV_STATUS_INVALID_PARAMS != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_057_DiscDeviceInfoReqForNullParam", 
                "!!!!!NAVIGATOR_API_GetSessionProperties---FAILED, navigator_status=[%u]",
                navigator_status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* Free the allocated memory */
    Test_NAVMRDVR_DiscPropMemoryFree(device_info, session_properties);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_059_DiscDeviceListReqForNullParam
*
*  Description     : Testcase to get List info request for the null parameter
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                       using Test_NAVMRDVR_DiscSetDefaultValues()
*                    2)Discover MRDVR servers And get the parambag & discovery
*                      handles using Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery()
*                    3)Pass null parameters to NAV_SESSION_PROPERTY struct for
*                      the property DEVICE_LIST_REQUEST.
*                    4)Call NAVIGATOR_API_GetSessionProperties()
*                    5)Stop device discovery & destroy parambag using 
*                      Test_NAVMRDVR_DiscDestoryHandles()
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
STATUS NAVMRDVR_059_DiscDeviceListReqForNullParam(ULONG testcase_id)
{
    NAV_DEVICE_LIST_REQUEST     *device_info        = NULL;
    NAV_SESSION_PROPERTY        *session_properties = NULL;
    NAV_API_STATUS              navigator_status    = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        discovery_handle    = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG      param_bag           = PARAMBAG_INVALID_HANDLE;
    STATUS                      status              = NOT_OK;
    STATUS                      ret_status          = NOT_OK;         
    TEST_NAVMRDVR_SESSION_PROP  test_session_prop   = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_059_DiscDeviceListReqForNullParam", 
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();

        /* Func to discover the MRDVR servers */
        status = Test_NAVMRDVR_DiscSetParamBagAndStartDeviceDiscovery(&discovery_handle, &param_bag);
        if(OK != status)
        {
            break;
        }

        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        test_session_prop.reqt_type         = NAV_DEVICE_INFO_PARTIAL;

        /* Func to allocate memory to get session prop */
        navigator_status = Test_NAVMRDVR_DiscPropMemeoryAllocation((void *)&device_info, &session_properties, &test_session_prop, f_test_navmrdvr_device_count);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        if(NAVMRDVR_TESTCASE_059 == testcase_id)
        {
            device_info->starting_index  = 0;
            device_info->requested_count = f_test_navmrdvr_device_count;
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

        if(NAVMRDVR_TESTCASE_060 == testcase_id)
        {
            device_info->starting_index  = 0;
            device_info->requested_count = f_test_navmrdvr_device_count;
            device_info->type_of_request = test_session_prop.reqt_type;

            session_properties->type                    = test_session_prop.session_prop_type;
            session_properties->data.aggr_data.data     = NULL;
            session_properties->data.aggr_data.data_len = sizeof(NAV_DEVICE_LIST_REQUEST);
        }
            
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "NAVMRDVR_059_DiscDeviceListReqForNullParam", 
            "NAVIGATOR_API_GetSessionProperties() CALLED, discovery_handle=[%u]",
            discovery_handle));

        /* API to get session properties of the device */
        navigator_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                              discovery_handle, 
                                                              session_properties,
                                                              1, 
                                                              Test_NAVMRDVR_DiscPropertiesCallBack);

        /* Pend semaphore until to get session properties callback */
        CoreDroidSemPend(TEST_NAVMRDVR_DELAY_IN_TICKS);
        OSTimeDly(50);

        if((NAV_STATUS_ASYNC                != navigator_status) ||
           (NAV_QUERY_STATUS_INVALID_PARAMS != session_properties->status))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_059_DiscDeviceListReqForNullParam", 
                "!!!!!NAVIGATOR_API_GetSessionProperties---FAILED, navigator_status=[%u], QUERY_STATUS=[%u]",
                navigator_status, session_properties->status));
            break;
        }

        test_session_prop.query_status     = NAV_QUERY_STATUS_INVALID_PARAMS;
        test_session_prop.discovery_handle = discovery_handle;
        test_session_prop.session_type     = NAV_SESSION_TYPE_DISCOVERY_SESSION;
        test_session_prop.req_count        = 0;

        /* Function to validate the testcase from the prop callback values */
        ret_status = Test_NAVMRDR_DiscDeviceListReqCBValidation(&test_session_prop);

    }while(0);

    /* Free the allocated memory */
    Test_NAVMRDVR_DiscPropMemoryFree(device_info, session_properties);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

/*******************************************************************************
*
*  Function Name   : NAVMRDVR_061_DiscDeviceInfoReqStrForNullParam
*
*  Description     : Testcase to get device info from the string for the null
*                    parameter
*
*                  [Steps]:
*                    1)Initialise global/static variables to its default values
*                       using Test_NAVMRDVR_DiscSetDefaultValues()
*                    2)Discover MRDVR servers And get the parambag & discovery
*                      handles using Test_NAVMRDVR_DiscGetSystemUdnStr()
*                    3)Pass null parameters to NAV_SESSION_PROPERTY struct for
*                      the property DEVICE_INFO_REQUEST_STRING.
*                    4)Call NAVIGATOR_API_GetSessionProperties()
*                    5)Stop device discovery & destroy parambag using 
*                      Test_NAVMRDVR_DiscDestoryHandles()
*
*                 [PASS Criteria]: Step4 should return NAV_STATUS_INVALID_PARAMS
*
*  Parameters      : [IN] ULONG testcase_id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS NAVMRDVR_061_DiscDeviceInfoReqStrForNullParam(ULONG testcase_id)
{
    STATUS                          ret_status          = NOT_OK;
    STATUS                          status              = NOT_OK;
    NAV_DEVICE_INFO_REQUEST_STRING  *device_info        = NULL;
    NAV_SESSION_PROPERTY            *session_properties = NULL;
    NAV_API_STATUS                  navigator_status    = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE            discovery_handle    = NAV_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG          param_bag           = NAV_INVALID_HANDLE;        
    TEST_NAVMRDVR_SESSION_PROP      test_session_prop   = {0};

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "NAVMRDVR_061_DiscDeviceInfoReqStrForNullParam", 
        "ENTRY, TestcaseId=[%u]", testcase_id));

    do
    {
        /* Func to initialise to the callback values */
        Test_NAVMRDVR_DiscSetDefaultValues();

        test_session_prop.session_prop_type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING;
        test_session_prop.reqt_type         = NAV_DEVICE_INFO_PARTIAL;

        /* Func to allocate memory to get session prop */
        navigator_status = Test_NAVMRDVR_DiscPropMemeoryAllocation((void *)&device_info, &session_properties, &test_session_prop, 1);
        if(NAV_STATUS_OK != navigator_status)
        {
            break;
        }

        /* Func to discover the MRDVR servers & to get the UDN str of the dev */
        status = Test_NAVMRDVR_DiscGetSystemUdnStr(&discovery_handle,
                                                   (UBYTE *)device_info->device_string,
                                                   &param_bag);
        if(OK != status)
        {
            break;
        }

        device_info->type_of_request = test_session_prop.reqt_type;

        if(NAVMRDVR_TESTCASE_061 == testcase_id)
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

        if(NAVMRDVR_TESTCASE_062 == testcase_id)
        {
            session_properties->type                    = test_session_prop.session_prop_type;
            session_properties->data.aggr_data.data     = NULL;
            session_properties->data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST_STRING);
        }
            
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_061_DiscDeviceInfoReqStrForNullParam", 
                "NAVIGATOR_API_GetSessionProperties() CALLED"));
        
        /* API to get session properties of the device */
        navigator_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                              discovery_handle, 
                                                              session_properties,
                                                              1, 
                                                              Test_NAVMRDVR_DiscPropertiesCallBack);
        if(NAV_STATUS_NOT_OK != navigator_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "NAVMRDVR_061_DiscDeviceInfoReqStrForNullParam", 
                "!!!!!NAVIGATOR_API_GetSessionProperties---FAILED, navigator_status=[%u], session_properties->status=[%u]",
                navigator_status, session_properties->status));
            break;
        }

        ret_status = OK;

    }while(0);

    /* Free the allocated memory */
    Test_NAVMRDVR_DiscPropMemoryFree(device_info, session_properties);

    /* To destory the parambag & to stop the device discovery */
    if(OK != Test_NAVMRDVR_DiscDestoryHandles(param_bag, discovery_handle))
    {
        ret_status = NOT_OK;
    }

    Test_NAVMRDR_DiscTestcaseExitDebug((UBYTE *)__FUNCTION__, ret_status, testcase_id);

    return(ret_status);
}

