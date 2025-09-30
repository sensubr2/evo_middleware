
/*
    Copyright (c) NDS Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:    This file contains the test code used for SSM Shared Planner test

*************************************************************************/
#include <stdlib.h>
#include <stdbool.h>
#include <pthread.h>
#include <CUnit.h>
#include <unistd.h>
#include <string.h>

#include "upnp.h"
#include "diag_log.h"
#include "system_common.h"
#include "systemconfig.h"
#include "ssm_upnp.h"
#include "ssm_upnp_device.h"
#include "ssm_upnp_client.h"
#include "ssm_upnp_common.h"
#include "ssm_upnp_test_common.h"
#include "ssm_upnp_test_suite_upnp.h"

/*
 calc millisec time difference
*/
#define SSM_UPNP_MSEC_DIFF(s1,ns1,s2,ns2)    ( (((int)(s2)-(int)(s1))*1000) + (((int)(ns2)-(int)(ns1))/1000000) )

/* give any async downloads chance to complete */
#define SEM_WAIT_IF_OK(x) if(status == SSM_UPNP_STATUS_OK) {(void)sem_wait(x);} else { (void)sleep(2U); }

/* defintion of a fixed string size for test purposes */
#define TEST_STRING_SIZE    (1024)

/** @brief SSM UPNP test diagnostics segment id */
DIAG_LOG_uiSegmentId_t g_DiagSsmUpnpTestSegId = 0U;


extern char g_SSM_UPNP_MacAddr[SSM_UPNP_TEST_MAC_ADDR_LEN];

/* Local Definitions */
char g_SSM_UPNP_TEST_ip[] = "172.20.101.178";
static char f_test_invalid_hostIP[] = "000.000.000.000";
static char f_test_action_error_string[] = "Invalid Args";
static bool f_SSM_UPNP_TEST_flag = false;
static bool f_ssm_test_start_upnp_flag = false;
static bool f_ssm_test_start_upnp_current_flag = false;
static bool f_SSM_UPNP_TEST_start_stop_cb_flag = false;
static bool f_ssm_test_enable_upnp_flag = false;
static bool f_ssm_test_enable_upnp_current_flag = false;
static bool f_action_error_response = false;
static char * f_action_error_text = NULL;
static bool f_ssm_test_stop_in_mid_action = false;
static int32_t f_upnp_error_cb_value = 0U;

static SSM_UPNP_STATUS  f_SSM_UPNP_TEST_Listener_upnp_status[2] = {SSM_UPNP_TEST_LISTENER_INVALID_VALUE, SSM_UPNP_TEST_LISTENER_INVALID_VALUE};
static SSM_UPNP_UserTag f_SSM_UPNP_TEST_Listener_user_tag[2]    = {SSM_UPNP_TEST_LISTENER_INVALID_VALUE, SSM_UPNP_TEST_LISTENER_INVALID_VALUE};


static bool f_checks_off = false;
static uint32_t f_num_callback = 0U;
static uint32_t f_num_monitor_services = 1U;
static uint32_t f_test_count_callback;
static bool f_test_unexpected_cb;

/* List of UDNs to use to create multiple devices from the smae document */
char * g_SSM_UPNP_TEST_UDNs[] =
{
        "uuid:444D5376-3242-534B-5942-123456789002",
        "uuid:444D5376-3242-534B-5942-123456789003",
        "uuid:444D5376-3242-534B-5942-123456789004",
        "uuid:444D5376-3242-534B-5942-123456789005",
        "uuid:444D5376-3242-534B-5942-123456789006",
        "uuid:444D5376-3242-534B-5942-123456789007",
        "uuid:444D5376-3242-534B-5942-123456789008",
        "uuid:444D5376-3242-534B-5942-123456789009",
        "uuid:444D5376-3242-534B-5942-12345678900A",
        "uuid:444D5376-3242-534B-5942-12345678900B",
        "uuid:444D5376-3242-534B-5942-12345678900C",
        "uuid:444D5376-3242-534B-5942-12345678900D",
        "uuid:444D5376-3242-534B-5942-12345678900E",
        "uuid:444D5376-3242-534B-5942-12345678900F",
        "uuid:444D5376-3242-534B-5942-123456789010",
        "uuid:444D5376-3242-534B-5942-123456789011",
        "uuid:444D5376-3242-534B-5942-123456789012",
        "uuid:444D5376-3242-534B-5942-123456789013",
        "uuid:444D5376-3242-534B-5942-123456789014",
        "uuid:444D5376-3242-534B-5942-123456789015"
};

uint32_t g_SSM_UPNP_TEST_UDNs_index = 0U;

/*UPnP root device udn list, i.e.Media Service device UDN and Media Renderer device UDN (for Device_MultiRootDevice tests)*/
char** g_test_root_device_udn;

/*UPnP root device udn list, i.e.Media Service device UDN and Media Renderer device UDN (for Client_MultiRootDevice tests)*/
char** g_test_client_root_device_udn;

/*Device UDN*/
char* g_SSM_UPNP_TEST_device_udn;


char g_device_schema[SSM_UPNP_TEST_DEVICE_SCHEMA_LEN];
char * g_device_domain;

char* g_SSM_UPNP_TEST_service_id[2];
char* g_SSM_UPNP_TEST_service_type[2];

uint32_t g_test_max_services_per_client = 0U;

/* stored at each upnp init for checking at each upnp term */
static uint32_t f_ssm_mem_at_init;

static uint32_t f_SSM_UPNP_TEST_service_handle[SSM_UPNP_TEST_SERVICE_COUNT];

uint8_t g_ssm_test_mac_address[6] = {1U, 2U, 3U, 4U, 5U, 6U};

static SSM_UPNP_TEST_Service_Action f_SSM_UPNP_TEST_action_table[4];

/*Sample Upnp device handle mentained by SSM client*/
SSM_UPNP_DeviceHdl g_SSM_UPNP_TEST_dev_handle;
/*Sample Upnp client handle maintained by SSM client*/
static SSM_UPNP_ClientHdl f_SSM_UPNP_TEST_clt_handle;
/*Upnp device handle maintained by SSM client*/
static SSM_UPNP_DeviceHdl f_SSM_UPNP_TEST_dev_sharing_hdl[SSM_UPNP_TEST_DEVICE_COUNT];


/** @brief Default expiry time for advertising*/
int16_t g_test_adv_expire = (int16_t) SSM_UPNP_TEST_DEVICE_EXPIRE_TIME;

/*Listener handle to receive the UPnP library start/stop events*/
static SSM_UPNP_ListenerHdl f_test_scm_upnp_startstop_hdl = 1U;

static SSM_Test_ClientServiceStruct f_test_subscribed_service_info[SSM_UPNP_TEST_SERVICE_MAX_COUNT];

static size_t f_test_subscribed_service_count = 0U;

static sem_t f_test_getInfo_sem;

/* Systemalarm handler used in device re-advertisement and action timeout test*/
static SYSTEMALARM_ALARM_HANDLE f_ssm_test_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
static SYSTEMALARM_ALARM_HANDLE f_ssm_test_alarm_2_handle = SYSTEMALARM_HANDLE_ILLEGAL;

/* for checking callback response is correct type */
static int32_t f_cb_error_code;
static char f_cb_error_text[TEST_STRING_SIZE]="";


/*Device re-advertisement test type*/
typedef enum
{
    TEST_NOT_PRESENT = 0,
    TEST_IF_PASS, /*Refers to device re-advertisement success case*/
    TEST_IF_FAIL, /*Refers to device re-advertisement failure case*/
    TEST_IF_DIFF, /*Refers to device re-advertisement with different URL case */
    TEST_TYPE_LAST_VALUE
} SSM_UPNP_TEST_TYPE;


/*Local variable indicates device re-advertisement test type*/
static SSM_UPNP_TEST_TYPE f_SSM_UPNP_TEST_type = TEST_NOT_PRESENT;

bool g_client_device_test  = false;
/*Semaphore used in test case*/
static sem_t f_ssm_upnp_test_sem;
static sem_t f_upnp_event_sem;
static sem_t f_upnp_error_cb_sem;
static sem_t f_ssm_upnp_async_sem;
static sem_t f_upnp_monitor_services_sem;

MEMMAN_API_MemoryPoolHandle *gpSSM_UPNP_TEST_MemoryPoolHandle = NULL;
SYSTEMUTIL_CTX_Context g_SSM_UPNP_TEST_ctx;
sem_t g_client_action_sem;
sem_t g_upnp_start_sem;
sem_t g_upnp_enable_sem;


char g_MediaServer_type[SSM_UPNP_TEST_DEVICE_TYPE_SIZE];

static  SSM_UPNP_DeviceHdl f_test_common_device_hdl = SSM_UPNP_DEVICE_HDL_INVALID;

/*Local function declaration*/

static SYSTEM_STATUS SSM_UPNP_TEST_Client_Sharing_Common_Reinit(void);

static void SSM_UPNP_TEST_RootDevice_SetProperty_X_NDS(const SSM_UPNP_DevicePropertyType dev_property, const char * tempBuffer);


/*Common function to clean up SSM UPNP device interface*/
void SSM_UPNP_TEST_Device_SetUp(void);
/*Common function to clean up SSM UPNP device interface*/
void SSM_UPNP_TEST_Device_CleanUp(SSM_UPNP_ServiceHdl service_handle);


SYSTEM_STATUS SSM_UPNP_TEST_ActionRequest_Create( const char*action_name,
                                        const char *arg_name,
                                        const char *arg_value,
                                        const char *service_type,
                                        SYSTEMUTIL_XML_Document_t action_request);

void SSM_UPNP_TEST_ActionTable_Init(void);

void SSM_UPNP_TEST_StartStop_callback( SSM_UPNP_ListenerHdl listener_handle, bool upnp_flag);

void SSM_UPNP_TEST_Status_callback( SSM_UPNP_ListenerHdl listener_handle, SSM_UPNP_STATUS upnp_status, SSM_UPNP_UserTag user_tag);

void SSM_UPNP_TEST_Service_Action_Sync_cb( SSM_UPNP_ServiceHdl service_handle,
                                           const char* action_name,
                                           SYSTEMUTIL_XML_Node_t action_request,
                                           SYSTEMUTIL_XML_Node_t action_result,
                                           int32_t *p_error_code,
                                           char **p_error_text );

void SSM_UPNP_TEST_Service_Action_Async_cb( SSM_UPNP_ServiceHdl service_handle,
                                            const char* action_name,
                                            SYSTEMUTIL_XML_Node_t action_request,
                                            SYSTEMUTIL_XML_Node_t action_result,
                                            void* cookie );


void SSM_UPNP_TEST_Device_Action_Poweroff( SSM_UPNP_ServiceHdl service_handle,
                                          const char *action_name,
                                          SYSTEMUTIL_XML_Node_t action_request,
                                          SYSTEMUTIL_XML_Node_t action_result,
                                          int32_t *errorcode,
                                          char **errorString);

void SSM_UPNP_TEST_Device_SyncAction_Failure( SSM_UPNP_ServiceHdl service_handle,
                                              const char *action_name,
                                              SYSTEMUTIL_XML_Node_t action_request,
                                              SYSTEMUTIL_XML_Node_t action_result,
                                              int32_t *errorcode,
                                              char **errorString);

void SSM_UPNP_TEST_Device_Action_LongName( SSM_UPNP_ServiceHdl service_handle,
                                              const char * action_name,
                                              SYSTEMUTIL_XML_Node_t action_request,
                                              SYSTEMUTIL_XML_Node_t action_result,
                                              int32_t *errorcode,
                                              char **errorString);


void SSM_UPNP_TEST_Device_Action_SetChannel( SSM_UPNP_ServiceHdl service_handle,
                                            const char *action_name,
                                            SYSTEMUTIL_XML_Node_t action_request,
                                            SYSTEMUTIL_XML_Node_t action_result,
                                            int32_t *errorcode,
                                            char **errorString);

void SSM_UPNP_TEST_Device_Action_Async_Poweron( SSM_UPNP_ServiceHdl service_handle,
                                         const char * action_name,
                                         SYSTEMUTIL_XML_Node_t action_request,
                                         SYSTEMUTIL_XML_Node_t action_result,
                                         void *cookie);

void SSM_UPNP_TEST_Device_Action_Failure( SSM_UPNP_ServiceHdl service_handle,
                                         const char * action_name,
                                         SYSTEMUTIL_XML_Node_t action_request,
                                         SYSTEMUTIL_XML_Node_t action_result,
                                         void *cookie);

/* DMS 0717_10 Crash test, with action callback*/
void SSM_UPNP_TEST_Client_Stop_Mid_Async_action_withCB(void);
/* DMS 0717_10 Crash test, without action callback */
void SSM_UPNP_TEST_Client_Stop_Mid_Async_action_noCB(void);

/*Client interface*/

void SSM_UPNP_TEST_Client_Action_cb( SSM_UPNP_ClientHdl client_handle,
                                     SSM_UPNP_ServiceHdl service_handle,
                                     SSM_UPNP_UserTag user_tag,
                                     SYSTEM_STATUS ret_status,
                                     int32_t error_code,
                                     const char* error_text,
                                     SYSTEMUTIL_XML_Document_t action_result );


SYSTEM_STATUS SSM_UPNP_TEST_Client_Action_Invoke( const char *action_name,
                                                  char *service_type,
                                                  SSM_UPNP_ClientHdl client_handle,
                                                  SSM_UPNP_ServiceHdl service_handle,
                                                  SSM_UPNP_Client_Action_cb callback);

/*Common function to start up SSM UPNP client interface*/
bool SSM_UPNP_TEST_Client_SetUp( const char *device_type,
                                 const char *service_type,
                                 SSM_UPNP_Client_SubscribeServiceList_cb callback);

/*Common function to clean up SSM UPNP client interface*/
SYSTEM_STATUS SSM_UPNP_TEST_Client_CleanUp(void);

/*Device re-advertisement success case test*/
void SSM_UPNP_TEST_Client_ReAdvertise(void);

/*Device re-advertisement (on different port) success case test*/
void SSM_UPNP_TEST_Client_ReadvertiseWithDifferentPort(void);

/*Device ALIVE alarm timout handler*/
void SSM_UPNP_TEST_Client_DeviceAlarm_cb(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data);

/*MSearch alarm timeout handler*/
void SSM_UPNP_TEST_Client_MSearchAlarm_cb(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data);

/*MSearch timeout alarm handler*/
void SSM_UPNP_TEST_Client_MSearchTimeoutAlarm_cb(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data);

/*Systemalarm callback to send out device re-advertisement message*/
void SSM_UPNP_TEST_Client_DeviceReAdvertise_send(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data);

/*Device re-advertisement failure case test*/
void SSM_UPNP_TEST_Client_Timeout(void);

void SSM_UPNP_TEST_Client_SendEvent(void);

void SSM_UPNP_TEST_Client_Event_cb( SSM_UPNP_ClientHdl client_handle,
                                    SSM_UPNP_ServiceHdl service_handle,
                                    SSM_UPNP_UserTag user_tag,
                                    size_t num_var,
                                    SYSTEMUTIL_XML_Document_t values);

void SSM_UPNP_TEST_Client_Error_cb( SSM_UPNP_ClientHdl client_handle,
                                    SSM_UPNP_ServiceHdl service_handle,
                                    SSM_UPNP_UserTag user_tag,
                                    SYSTEM_EXCEPTION_Type error_code);

void SSM_UPNP_TEST_Client_GetDeviceDesc_cb(SSM_UPNP_ClientHdl client_handle,
                                           SSM_UPNP_ServiceHdl service_handle,
                                           SSM_UPNP_UserTag user_tag,
                                           char *base_url,
                                           char *xml_doc);

void SSM_UPNP_TEST_Client_GetServiceDesc_cb(SSM_UPNP_ClientHdl client_handle,
                                            SSM_UPNP_ServiceHdl service_handle,
                                            SSM_UPNP_UserTag user_tag,
                                            char *xml_doc);

void SSM_UPNP_TEST_Client_SubscribeServiceList_cb( SSM_UPNP_ClientHdl client_handle,
                                                   size_t num_services,
                                                   SSM_UPNP_ClientServiceStruct** service_struct,
                                                   SSM_UPNP_SERVICE_STATUS service_status );

void SSM_UPNP_TEST_Client_SubscribeServiceListEx_cb(SSM_UPNP_ClientHdl client_handle,
                                                    size_t num_services,
                                                    SSM_UPNP_ClientServiceStructEx** service_struct_ex,
                                                    SSM_UPNP_SERVICE_STATUS service_status );

void SSM_UPNP_TEST_Client_SubscribeServiceList_FusionGatewayCalled_cb(SSM_UPNP_ClientHdl client_handle,
                                                                      size_t num_services,
                                                                      SSM_UPNP_ClientServiceStruct** service_struct,
                                                                      SSM_UPNP_SERVICE_STATUS service_status );

void SSM_UPNP_TEST_Client_SubscribeServiceList_FusionGatewayNotCalled_cb(SSM_UPNP_ClientHdl client_handle,
                                                                      size_t num_services,
                                                                      SSM_UPNP_ClientServiceStruct** service_struct,
                                                                      SSM_UPNP_SERVICE_STATUS service_status );

void SSM_UPNP_TEST_Client_SubscribeServiceList_FusionGateway_cb(SSM_UPNP_ClientHdl client_handle,
                                                                size_t num_services,
                                                                SSM_UPNP_ClientServiceStruct** service_struct,
                                                                SSM_UPNP_SERVICE_STATUS service_status );


void SSM_UPNP_TEST_Client_VendorDevices_cb( SSM_UPNP_ClientHdl client_handle,
                                            const SSM_UPNP_ClientVendorDeviceStruct *device_struct );

void SSM_UPNP_TEST_Client_Interface_Failure(void);

void SSM_UPNP_TEST_Client_VendorDevice(void);

void SSM_UPNP_TEST_Client_Sharing_Rescan(SSM_UPNP_ClientHdl client_handle_1,
                                                    SSM_UPNP_ClientHdl client_handle_2);
void SSM_UPNP_TEST_Client_Sharing_Action(void);
void SSM_UPNP_TEST_Client_Sharing_Action_Timeout(void);
void SSM_UPNP_TEST_Client_Sharing_Subscribe(void);
void SSM_UPNP_TEST_Client_Sharing_Limits(void);

void SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore(void);
void SSM_UPNP_TEST_upnp_ResetFlags(void);
void SSM_UPNP_TEST_upnp_Count_MSearchResponse(SSM_UPNP_MSEARCH_EVENT_TYPE event_type);
void SSM_UPNP_TEST_Client_SubscribeExFailure_BAD_HTTPMSG(void);

static void SSM_UPNP_TEST_Client_MultiRootDevice(void);

/* common code to check mem left and give time for all frees to happen */
static int SSM_Test_MemDiff( uint32_t originally,
                             uint32_t now )
{
    uint32_t retval = originally - now;
    if(retval)
    {
        (void)sleep(1U);
        now = SSM_UPNP_TEST_GetUpnPMemorySize();
        retval = originally - now;
    }
    return (int)retval;
}

/* redirection of call to keep a count */
static SYSTEM_STATUS SSM_Test_Client_MonitorServices( SSM_UPNP_ClientHdl client_handle,
                                                      SSM_UPNP_Client_SubscribeServiceList_cb callback,
                                                      const char* device_type,
                                                      uint8_t device_version,
                                                      const char* service_type,
                                                      bool persistent_query )
{
    SYSTEM_STATUS status = SSM_UPNP_Client_MonitorServices(client_handle,callback,device_type,
                                                          device_version,service_type,persistent_query);
    if( status == SSM_UPNP_STATUS_OK)
    {
        g_sync_ssm_upnp_ptr->msearch_count++;
    }
    return status;
}
/* redirection of call to set a default count */
#define SSM_Test_ClientRescanServices( hdl )   (SSM_Test_ClientRescanServices_Count((SSM_UPNP_ClientHdl)(hdl),1U))
static SYSTEM_STATUS SSM_Test_ClientRescanServices_Count( SSM_UPNP_ClientHdl client_handle,
                                                                    uint32_t count)
{
    SYSTEM_STATUS status = SSM_UPNP_ClientRescanServices(client_handle);
    if( status == SSM_UPNP_STATUS_OK)
    {
        g_sync_ssm_upnp_ptr->msearch_count = count;
    }
    return status;
}



void SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_ClientHdl client_handle);

void SSM_test_suite_UPNP_ReadConfig(void);

static SYSTEM_STATUS SSM_UPNP_TEST_Init_RecordMem(void)
{
    uint32_t memfree;
    SYSTEM_STATUS status;
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Init_RecordMem");

    status = SSM_UPNP_Init();
    memfree = SSM_UPNP_TEST_GetUpnPMemorySize();
    if( memfree != f_ssm_mem_at_init )
    {
        SSM_UPNP_TEST_DBG_INFO(("Init may not have finished or first time or cfg change %d %d",memfree,f_ssm_mem_at_init));
        (void)sleep(1U); /* allow initialisations to finish */
        f_ssm_mem_at_init = SSM_UPNP_TEST_GetUpnPMemorySize();
    }
    (void)sem_init(&g_upnp_start_sem, (int32_t)0, 0U);
    (void)sem_init(&g_upnp_enable_sem, 0, 0U);
    (void)sem_init(&f_upnp_monitor_services_sem, 0, 0U);
    (void)sem_init(&f_upnp_event_sem, 0, 0U);
    (void)sem_init(&f_upnp_error_cb_sem, 0, 0U);
    f_test_unexpected_cb = false;
    f_num_callback = 0U;

    SSM_UPNP_TEST_DBG_FN_EXIT(status);

    return status;
}
#define SSM_UPNP_TEST_Term_CheckMem() SSM_UPNP_TEST_Stop_Term_CheckMem(true)
static SYSTEM_STATUS SSM_UPNP_TEST_Stop_Term_CheckMem(bool dostop)
{
    int diff;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Term_CheckMem");

    if( f_test_common_device_hdl != SSM_UPNP_DEVICE_HDL_INVALID )
    {
        status |= SSM_UPNP_Device_Disable(f_test_common_device_hdl);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        status |= SSM_UPNP_Device_Destroy(f_test_common_device_hdl);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        f_test_common_device_hdl = SSM_UPNP_DEVICE_HDL_INVALID;
    }
    if( dostop )
    {
        status |= SSM_UPNP_Stop();
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_STOP_UPNP);
   }

    diff = SSM_Test_MemDiff(f_ssm_mem_at_init,SSM_UPNP_TEST_GetUpnPMemorySize());
    if( diff )
    {
        SSM_UPNP_TEST_DBG_INFO(("diff %d",diff));
        status = SSM_UPNP_STATUS_ERROR;
    }
    CU_ASSERT_EQUAL(diff, 0);
    status |= SSM_UPNP_Term();

    if (f_checks_off == false)
    {
        CU_ASSERT_EQUAL(f_test_unexpected_cb,false);
        if(f_test_unexpected_cb == true)
        {
            SSM_UPNP_TEST_DBG_INFO(("SSM_UPNP_STATUS_ERROR: f_test_unexpected_cb %d",(int)f_test_unexpected_cb));
            status = SSM_UPNP_STATUS_ERROR;
        }
    }
    f_test_count_callback = 0U;
    f_test_unexpected_cb = false;

    g_sync_ssm_upnp_ptr->msearch_count = 0U;
    SSM_UPNP_TEST_upnp_ResetFlags();
    SSM_UPNP_TEST_Data_CleanUp();
    (void)sem_destroy(&g_upnp_start_sem);
    (void)sem_destroy(&g_upnp_enable_sem);
    (void)sem_destroy(&f_upnp_event_sem);
    (void)sem_destroy(&f_upnp_error_cb_sem);
    (void)sem_destroy(&f_upnp_monitor_services_sem);

    SSM_UPNP_TEST_DBG_FN_EXIT(status);

    return status;
}

static void* SSM_UPNP_TEST_XML_Alloc(uint32_t size)
{
    return MEMMAN_API_CallocStaticP(gpSSM_UPNP_TEST_MemoryPoolHandle, 1U, size);
}

static SYSTEM_STATUS SSM_UPNP_TEST_XML_Free(void *ptr)
{
    return MEMMAN_API_FreeStaticP(gpSSM_UPNP_TEST_MemoryPoolHandle, ptr);
}

/* Read values from the SSM config file and any test harness specific files that
we will be using in the test - will need to be called from each process to ensure
that any global variables are populated in each process. */
void SSM_test_suite_UPNP_ReadConfig(void)
{
    SYSTEMCONFIG_HANDLE             fileHandle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t                        i, j, k;
    uint32_t                        UPnP_max_root_devices = 0U;
    char                            value[32] = "";
    uint32_t                        len_type;
    uint32_t                        len_homenetwork_id;
    uint32_t                        len_schema = SSM_UPNP_TEST_DEVICE_SCHEMA_LEN;
    static char                     device_type[SSM_UPNP_TEST_DEVICE_TYPE_SIZE];
    char                            home_network_id[SSM_UPNP_TEST_HOMENETWORK_ID_LEN];
    char                            l_udn[SSM_UPNP_TEST_DEVICE_UDN_SIZE];
    SYSTEMUTIL_XML_Document_t       desc_doc;
    SYSTEMUTIL_XML_NodeList_t       dev_udn_list;
    SYSTEMUTIL_XML_Node_t           dev_udn_node;
    SYSTEMUTIL_XML_Node_t           text_node;
    char                            g_profile[2];
    uint32_t                        len_profile = 2;

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_test_suite_UPNP_ReadConfig"));
    /* Build up the UDNs of the devices we expect to be talking to. */
    /* First, get the UDNs from the SSM config file of the internal devices */
    if (SYSTEMCONFIG_OpenFile(SSM_UPNP_CONFIG_FILENAME, &fileHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        SSM_UPNP_TEST_DBG_FATAL(("unable to open config file"));
    }
    else
    {
        if (SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                         "FUSION_HOME_NETWORK",
                                         "MAX_ROOT_DEVICES",
                                         &UPnP_max_root_devices)
                                         != SYSTEMCONFIG_STATUS_OK)
        {
            SSM_UPNP_TEST_DBG_FATAL(("unable to read the root device count from the config file"));
        }
        else if (SYSTEMCONFIG_GetStringValue(fileHandle,
                                             "FUSION_HOME_NETWORK",
                                             "UPNP_DEVICE_SCHEMA",
                                             &len_schema,
                                             g_device_schema)
                                             != SYSTEMCONFIG_STATUS_OK)
        {
            SSM_UPNP_TEST_DBG_FATAL(("unable to read the device schema from the config file"));
        }
        else if (SYSTEMCONFIG_GetStringValue(fileHandle,
                                                   "FUSION_HOME_NETWORK",
                                                   "X_NDS_PROFILE",
                                                   &len_profile,
                                                   g_profile)
                                                   != SYSTEMCONFIG_STATUS_OK)
        {
             SSM_UPNP_TEST_DBG_FATAL(("unable to read the profile from the config file"));
        }
        else
        {
            /* ensure null terminated */
            g_device_schema[SSM_UPNP_TEST_DEVICE_SCHEMA_LEN - 1U] = '\0';

            g_device_domain = strstr(g_device_schema, "-");
            if (NULL != g_device_domain)
            {
                g_device_domain++;

                g_SSM_UPNP_TEST_service_id[0] = MEMMAN_API_CallocStaticP(gpSSM_UPNP_TEST_MemoryPoolHandle, SSM_UPNP_TEST_SERVICE_DESC_NAME_MAXLEN, sizeof(char));
                g_SSM_UPNP_TEST_service_id[1] = MEMMAN_API_CallocStaticP(gpSSM_UPNP_TEST_MemoryPoolHandle, SSM_UPNP_TEST_SERVICE_DESC_NAME_MAXLEN, sizeof(char));

                snprintf(g_SSM_UPNP_TEST_service_id[0], SSM_UPNP_TEST_SERVICE_DESC_NAME_MAXLEN, "urn:%s:serviceId:sampleservice1", g_device_domain);
                snprintf(g_SSM_UPNP_TEST_service_id[1], SSM_UPNP_TEST_SERVICE_DESC_NAME_MAXLEN, "urn:%s:serviceId:sampleservice2", g_device_domain);

                g_SSM_UPNP_TEST_service_type[0] = MEMMAN_API_CallocStaticP(gpSSM_UPNP_TEST_MemoryPoolHandle, SSM_UPNP_TEST_SERVICE_DESC_NAME_MAXLEN, sizeof(char));
                g_SSM_UPNP_TEST_service_type[1] = MEMMAN_API_CallocStaticP(gpSSM_UPNP_TEST_MemoryPoolHandle, SSM_UPNP_TEST_SERVICE_DESC_NAME_MAXLEN, sizeof(char));


                snprintf(g_SSM_UPNP_TEST_service_type[0], SSM_UPNP_TEST_SERVICE_DESC_NAME_MAXLEN, "urn:%s:service:sampleservice1:1", g_device_schema);
                snprintf(g_SSM_UPNP_TEST_service_type[1], SSM_UPNP_TEST_SERVICE_DESC_NAME_MAXLEN, "urn:%s:service:sampleservice2:1", g_device_schema);

            }

            g_test_root_device_udn = MEMMAN_API_CallocStaticP(gpSSM_UPNP_TEST_MemoryPoolHandle, UPnP_max_root_devices, sizeof(char *));

            for (i = 0U; i < UPnP_max_root_devices; i++)
            {
                len_type = SSM_UPNP_TEST_DEVICE_TYPE_SIZE;
                len_homenetwork_id = SSM_UPNP_TEST_HOMENETWORK_ID_LEN;

                (void)snprintf(value, 32, "FUSION_HOME_NETWORK_DEVICE_%d", i+1U);
                if (SYSTEMCONFIG_GetStringValue(fileHandle,
                                                 value,
                                                "HOME_NETWORK_ID",
                                                 &len_homenetwork_id,
                                                 home_network_id)
                                                 != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_TEST_DBG_FATAL(("unable to read the HOME_NETWORK_ID from the config file"));
                }
                else if (SYSTEMCONFIG_GetStringValue(fileHandle,
                                                     value,
                                                     "DEVICE_TYPE",
                                                     &len_type,
                                                     device_type)
                                                     != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_TEST_DBG_FATAL(("unable to read the UPnP device type from the config file"));
                }
                else
                {
                    /* MISRA */
                }

                if (i == 0U)
                {
                    strncpy(g_MediaServer_type, device_type, SSM_UPNP_TEST_DEVICE_TYPE_SIZE);
                    g_MediaServer_type[SSM_UPNP_TEST_DEVICE_TYPE_SIZE - 1U] = '\0';
                }

                k = 0U;
                /*Append UDN element*/
                for (j=0U; j<5U; j++)
                {
                    value[j] = home_network_id[j];
                }
                /* generating the correct identifier in the UUID string */
                value[5] = g_profile[0];
                for (j=6U; j<10U; j++)
                {
                    value[j] = device_type[k];
                    k++;
                }

                (void)snprintf(l_udn, SSM_UPNP_TEST_DEVICE_UDN_SIZE, "uuid:%02X%02X%02X%02X-%02X%02X-%02X%02X-%02X%02X-010203040506",
                               value[0],
                               value[1],
                               value[2],
                               value[3],
                               value[4],
                               value[5],
                               value[6],
                               value[7],
                               value[8],
                               value[9]);
                l_udn[SSM_UPNP_TEST_DEVICE_UDN_SIZE-1U] = '\0';

                if ((strcmp(home_network_id, "DMRv2")==0) && (UPnP_max_root_devices >= 1U))
                {
                    g_test_root_device_udn[0] = MEMMAN_API_CallocStaticP(gpSSM_UPNP_TEST_MemoryPoolHandle, SSM_UPNP_TEST_DEVICE_UDN_SIZE, sizeof(char));
                    strcpy(g_test_root_device_udn[0], l_udn);
                    SSM_UPNP_TEST_DBG_INFO(("g_test_root_device_udn[0] (%p) = %s", &g_test_root_device_udn[0], g_test_root_device_udn[0]));
                }
                else if ((strcmp(home_network_id, "DMSv2")==0) && (UPnP_max_root_devices >= 2U))
                {
                    g_test_root_device_udn[1] = MEMMAN_API_CallocStaticP(gpSSM_UPNP_TEST_MemoryPoolHandle, SSM_UPNP_TEST_DEVICE_UDN_SIZE, sizeof(char));
                    strcpy(g_test_root_device_udn[1], l_udn);
                    SSM_UPNP_TEST_DBG_INFO(("g_test_root_device_udn[1] (%p) = %s", &g_test_root_device_udn[1], g_test_root_device_udn[1]));

                    g_SSM_UPNP_TEST_device_udn = g_test_root_device_udn[1];
                    SSM_UPNP_TEST_DBG_INFO(("g_SSM_UPNP_TEST_device_udn (%p) = %s", &g_SSM_UPNP_TEST_device_udn, g_SSM_UPNP_TEST_device_udn));
                }
                else
                {
                    /*MISRA*/
                }
            }
        }

        if (SYSTEMCONFIG_CloseFile(fileHandle) != SYSTEMCONFIG_STATUS_OK)
        {
            SSM_UPNP_TEST_DBG_ERROR(("unable to close config file"));
        }

    }

    /* Next get the UDNs from our test XML files of the external devices we pretend to have. */
    g_test_client_root_device_udn = MEMMAN_API_CallocStaticP(gpSSM_UPNP_TEST_MemoryPoolHandle, UPnP_max_root_devices, sizeof(char *));

    g_test_client_root_device_udn[0] = MEMMAN_API_CallocStaticP(gpSSM_UPNP_TEST_MemoryPoolHandle, SSM_UPNP_TEST_DEVICE_UDN_SIZE, sizeof(char));
    (void)SYSTEMUTIL_XML_LoadDocument((uint8_t *) "/NDS/config/mediarenderer_desc.xml",
                                      &desc_doc,
                                      g_SSM_UPNP_TEST_ctx);

    dev_udn_list = SYSTEMUTIL_XML_Document_getElementsByTagName(desc_doc, (const DOMString)"UDN");

    dev_udn_node = SYSTEMUTIL_XML_NodeList_item(dev_udn_list, 0U);
    text_node = SYSTEMUTIL_XML_Node_getFirstChild(dev_udn_node);
    strncpy(g_test_client_root_device_udn[0], (char *)SYSTEMUTIL_XML_Node_getNodeValue(text_node), SSM_UPNP_TEST_DEVICE_UDN_SIZE);
    SSM_UPNP_TEST_DBG_INFO(("g_test_client_root_device_udn[0] = %s", g_test_client_root_device_udn[0]));


    SYSTEMUTIL_XML_NodeList_free(dev_udn_list);
    SYSTEMUTIL_XML_Document_free(desc_doc);

    g_test_client_root_device_udn[1] = MEMMAN_API_CallocStaticP(gpSSM_UPNP_TEST_MemoryPoolHandle, SSM_UPNP_TEST_DEVICE_UDN_SIZE, sizeof(char));
    (void)SYSTEMUTIL_XML_LoadDocument((uint8_t *)"/NDS/config/mediaserver_desc.xml",
                                      &desc_doc,
                                      g_SSM_UPNP_TEST_ctx);

    dev_udn_list = SYSTEMUTIL_XML_Document_getElementsByTagName(desc_doc, (const DOMString)"UDN");

    dev_udn_node = SYSTEMUTIL_XML_NodeList_item(dev_udn_list, 0U);
    text_node = SYSTEMUTIL_XML_Node_getFirstChild(dev_udn_node);
    strncpy(g_test_client_root_device_udn[1], (char *)SYSTEMUTIL_XML_Node_getNodeValue(text_node), SSM_UPNP_TEST_DEVICE_UDN_SIZE);
    SSM_UPNP_TEST_DBG_INFO(("g_test_client_root_device_udn[1] = %s", g_test_client_root_device_udn[1]));


    SYSTEMUTIL_XML_NodeList_free(dev_udn_list);
    SYSTEMUTIL_XML_Document_free(desc_doc);
}

/* initialise the Test Suite */
/* return 0 for success, !0 for error */
int SSM_test_suite_UPNP_Init(void)
{
    uint32_t                        poolSize  = 0U;
    char                            poolName[SSM_UPNP_TEST_MEMORY_POOL_MAX_POOL_NAME_LENGTH + 1U];
    uint32_t                        poolFlags = 0U;

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_test_suite_UPNP_Init"));

    /*Register UPNP mock funtions*/
    SSM_Test_MockReg();

    if (SSM_UPNP_TEST_ReadMemoryPoolConfiguration("ssm_upnp_test.cfg", poolName,
                                        SSM_UPNP_TEST_MEMORY_POOL_SECTION_POOL_NAME_KEY,
                                        SSM_UPNP_TEST_MEMORY_POOL_SECTION_POOL_SIZE_KEY,
                                        SSM_UPNP_TEST_MEMORY_POOL_SECTION_POOL_FLAGS_KEY,
                                        SSM_UPNP_TEST_MEMORY_POOL_MAX_POOL_NAME_LENGTH,
                                        &poolSize,
                                        &poolFlags) != SSM_UPNP_STATUS_OK)
    {
        SSM_UPNP_TEST_DBG_FATAL(("SSM_UPNP_TEST_ReadMemoryPoolConfiguration failed"));
    }
    else if (MEMMAN_API_Init() != MEMMAN_API_STATUS_OK)
    {
        SSM_UPNP_TEST_DBG_FATAL(("MEMMAN_API_Init failed"));
    }
    else if (MEMMAN_API_MemoryPoolCreateP(&gpSSM_UPNP_TEST_MemoryPoolHandle,
                                          poolName, poolFlags, NULL, poolSize,
                                          (uint32_t)MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                          0U) != MEMMAN_API_STATUS_OK)
    {
       SSM_UPNP_TEST_DBG_FATAL(("Failure in MEMMAN_API_MemoryPoolCreateP"));
    }
    else if (SYSTEMUTIL_CTX_ContextCreate(&g_SSM_UPNP_TEST_ctx, SSM_UPNP_TEST_XML_Alloc,
                                          SSM_UPNP_TEST_XML_Free, NULL, NULL) != SYSTEMUTIL_STATUS_OK)
    {
        SSM_UPNP_TEST_DBG_FATAL(("SYSTEMUTIL_CTX_ContextCreate() Failure!"));
    }
    else
    {
        SSM_test_suite_UPNP_ReadConfig();
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(0);

    return 0;   /* success */
}

/* cleanup the Test Suite */
int SSM_test_suite_UPNP_Cleanup(void)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_test_suite_UPNP_Cleanup"));

    (void)SYSTEMUTIL_CTX_ContextDestroy(g_SSM_UPNP_TEST_ctx);

    (void)MEMMAN_API_MemoryPoolDestroyP(gpSSM_UPNP_TEST_MemoryPoolHandle);
    gpSSM_UPNP_TEST_MemoryPoolHandle = NULL;

    (void)MEMMAN_API_Term();

    SSM_UPNP_TEST_DBG_FN_EXIT(0);

    return 0;   /* success */
}

/**
 * @brief SSM_UPNP_TEST_Init
**/
void SSM_UPNP_TEST_Init(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Init"));

    /*Initialise UPNP*/
    SSM_UPNP_TEST_DBG_INFO(("1st Init"));
    status = SSM_UPNP_Init();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("2nd Init"));
    status = SSM_UPNP_Init();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("3rd Init"));
    status = SSM_UPNP_Init();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Terminate UPNP*/
    SSM_UPNP_TEST_DBG_INFO(("1st Term"));
    status = SSM_UPNP_Term();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_ResetFlags();

    SSM_UPNP_TEST_DBG_INFO(("2nd Term"));
    status = SSM_UPNP_Term();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_ResetFlags();

    SSM_UPNP_TEST_DBG_INFO(("3rd Term"));
    status = SSM_UPNP_Term();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_ResetFlags();

    SSM_UPNP_TEST_DBG_INFO(("Test event count"));
    SSM_UPNP_TEST_wait_expected_event_count();

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
}

/**
 * @brief SSM_UPNP_TEST_Term
**/
void SSM_UPNP_TEST_Term(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Term"));

    SSM_UPNP_TEST_DBG_INFO(("Terminate UPNP without initialisation"));
    status = SSM_UPNP_Term();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_ResetFlags();

    SSM_UPNP_TEST_DBG_INFO(("Initialise UPNP successfully"));
    status = SSM_UPNP_Init();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /**/
    SSM_UPNP_TEST_DBG_INFO(("Terminate UPNP"));
    status = SSM_UPNP_Term();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_ResetFlags();

    SSM_UPNP_TEST_DBG_INFO(("Terminate UPNP Again"));
    status = SSM_UPNP_Term();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_ResetFlags();

    SSM_UPNP_TEST_DBG_INFO(("Test event count"));
    SSM_UPNP_TEST_wait_expected_event_count();

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
}

/**
 * @brief SSM_UPNP_TEST_Start_Stop
 **/
void SSM_UPNP_TEST_Start_Stop(void)
{
    SYSTEM_STATUS status;
    uint8_t i = 0U;
    SSM_UPNP_ListenerHdl upnp_listener_hdl_fail;
    SSM_UPNP_ListenerHdl upnp_listener_hdl[SSM_UPNP_TEST_LISTENER_MAX];
    char IPAddress[SSM_UPNP_IP_ADDR_LEN]="";

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Start_Stop"));

    for(i=0U; i<SSM_UPNP_TEST_LISTENER_MAX; i++)
    {
        upnp_listener_hdl[i] = SSM_UPNP_LISTENER_HDL_INVALID;
    }
    i = 0U;
    (void)sem_init(&g_upnp_start_sem, 0, 0U);

    SSM_UPNP_TEST_DBG_INFO(("Test error handling when UPNP has not been initialized - Start"));
    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_DBG_INFO(("Test error handling when UPNP has not been initialized - Stop"));
    status = SSM_UPNP_Stop();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_DBG_INFO(("Register UPNP Listener"));
    status = SSM_UPNP_RegisterUPnPListener(NULL, NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_DBG_INFO(("Unregister UPNP Listener"));
    status = SSM_UPNP_UnRegisterUPnPListener(0U);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_DBG_INFO(("Init"));
    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Test error handling with invalid params"));
    status = SSM_UPNP_UnRegisterUPnPListener(0U);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_DBG_INFO(("Set MAC address"));
    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Fail to start UPNP with no network connection"));
    status = SSM_UPNP_SetNetworkAddress(f_test_invalid_hostIP);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /* failure case: UPnP stack not running*/
    SSM_UPNP_TEST_DBG_INFO(("Retrieve network connection"));
    status = SSM_UPNP_GetNetworkAddress(IPAddress);
    CU_ASSERT_STRING_EQUAL(IPAddress,"");
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);
    /* failure case: NULL provided */
    SSM_UPNP_TEST_DBG_INFO(("Retrieve network connection"));
    status = SSM_UPNP_GetNetworkAddress(NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_DBG_INFO(("Register possible number of listeners"));
    for(i = 0U; i < SSM_UPNP_TEST_LISTENER_MAX; i++)
    {
        status = SSM_UPNP_RegisterUPnPListener(&upnp_listener_hdl[i], SSM_UPNP_TEST_StartStop_callback);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_UPNP_START_STOP_CALLBACK);
    }

    SSM_UPNP_TEST_DBG_INFO(("Failure case"));
    status = SSM_UPNP_RegisterUPnPListener(&upnp_listener_hdl_fail, SSM_UPNP_TEST_StartStop_callback);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_DBG_INFO(("Start UPNP - Expect Error"));
    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_UPNP_NETWORK_UNAVAILABLE_ERROR);
    CU_ASSERT_EQUAL(f_SSM_UPNP_TEST_flag, false);

    SSM_UPNP_TEST_DBG_INFO(("Set valid network address for UPNP interface"));
    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);



    SSM_UPNP_TEST_DBG_INFO(("Start UPNP"));
    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);


    SSM_UPNP_TEST_DBG_INFO(("Start UPNP once more"));
    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    sleep(1U);
    CU_ASSERT_EQUAL(f_SSM_UPNP_TEST_flag, true);

    SSM_UPNP_TEST_DBG_INFO(("Stop UPNP"));
    status = SSM_UPNP_Stop();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_STOP_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("Stop UPNP again"));
    status = SSM_UPNP_Stop();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_STOP_UPNP);

    sleep(1U);
    CU_ASSERT_EQUAL(f_SSM_UPNP_TEST_flag, false);

    SSM_UPNP_TEST_DBG_INFO(("Un-register all the listeners now"));
    for(i = SSM_UPNP_TEST_LISTENER_MAX; i > 0U; i--)
    {
        status = SSM_UPNP_UnRegisterUPnPListener(upnp_listener_hdl[i-1U]);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        f_SSM_UPNP_TEST_start_stop_cb_flag = false;
    }

    SSM_UPNP_TEST_DBG_INFO(("UPnPInit failure test starting"));
    SSM_UPNP_TEST_SetMockUPnPFailureTest(true);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    /*Enable UPNP without starting UPNP*/
    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Stop();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_SetMockUPnPFailureTest(false);
    SSM_UPNP_TEST_DBG_INFO(("UPnPInit failure test finished"));

    /*Terminate UPNP*/
    SSM_UPNP_TEST_DBG_INFO(("Terminate UPNP"));
    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    (void)sem_destroy(&g_upnp_start_sem);

    SSM_UPNP_TEST_DBG_INFO(("Test event count"));
    SSM_UPNP_TEST_wait_expected_event_count();

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
}

/**
 * @brief SSM_Test_SP_Enable_Disable
 **/
void SSM_UPNP_TEST_Enable_Disable(void)
{
    SYSTEM_STATUS status;
    SSM_UPNP_ListenerHdl upnp_listener_hdl[SSM_UPNP_TEST_LISTENER_MAX];
    char IPAddress[SSM_UPNP_IP_ADDR_LEN]="";

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Enable_Disable"));

    f_SSM_UPNP_TEST_flag = false;

    /* Test error handling when UPNP has not been initialized */
    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Register UPnP start/start event and enable/disable event listener"));
    status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_STARTED|SSM_UPNP_STATUS_ENABLED,
            &upnp_listener_hdl[0],
            SSM_UPNP_TEST_Status_callback,
            SSM_UPNP_TEST_LISTENER_TAG_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Set network address for UPNP interface*/
    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Enable UPNP without starting UPNP*/
    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /* Sleep to ensure that the enable has had time to complete */
    sleep(1U);

    SSM_UPNP_TEST_DBG_INFO(("Ensure that nothing was called as the Enable failed"));
    CU_ASSERT_EQUAL(f_SSM_UPNP_TEST_Listener_upnp_status[0], SSM_UPNP_TEST_LISTENER_INVALID_VALUE);
    CU_ASSERT_EQUAL(f_SSM_UPNP_TEST_Listener_user_tag[0],    SSM_UPNP_TEST_LISTENER_INVALID_VALUE);

    /*Start UPNP*/
    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("Register UPnP start/start event listener"));
    status = SSM_UPNP_RegisterUPnPListener(&upnp_listener_hdl[1],
            SSM_UPNP_TEST_StartStop_callback);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_UPNP_START_STOP_CALLBACK);


    SSM_UPNP_TEST_DBG_INFO(("Retrieve network connection"));
    status = SSM_UPNP_GetNetworkAddress(IPAddress);
    CU_ASSERT_STRING_EQUAL(IPAddress,g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Start UPNP again*/
    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    /* Sleep to ensure that the start has had time to complete */
    sleep(1U);

    SSM_UPNP_TEST_DBG_INFO(("Ensure that the callbacks were called"));
    CU_ASSERT_EQUAL(f_SSM_UPNP_TEST_Listener_upnp_status[0],     SSM_UPNP_STATUS_STARTED);
    CU_ASSERT_EQUAL(f_SSM_UPNP_TEST_Listener_user_tag[0],        SSM_UPNP_TEST_LISTENER_TAG_1);
    CU_ASSERT_EQUAL(f_SSM_UPNP_TEST_flag,      true);

    /* reset flags for testing */
    f_SSM_UPNP_TEST_flag  = false;
    f_SSM_UPNP_TEST_Listener_upnp_status[0] = SSM_UPNP_TEST_LISTENER_INVALID_VALUE;
    f_SSM_UPNP_TEST_Listener_user_tag[0]    = SSM_UPNP_TEST_LISTENER_INVALID_VALUE;

    /*Enable UPNP without a valid UPnP device*/
    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
   SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("Add an extra call listener after the enable"));
    status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_STARTED,
                &upnp_listener_hdl[2],
                SSM_UPNP_TEST_Status_callback,
                SSM_UPNP_TEST_LISTENER_TAG_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /* Ensure it has completed */
    (void)sleep(1U);

    SSM_UPNP_TEST_DBG_INFO(("Test callbacks"));
    CU_ASSERT_EQUAL(f_SSM_UPNP_TEST_Listener_upnp_status[0], SSM_UPNP_STATUS_STARTED | SSM_UPNP_STATUS_ENABLED);
    CU_ASSERT_EQUAL(f_SSM_UPNP_TEST_Listener_user_tag[0],    SSM_UPNP_TEST_LISTENER_TAG_1);
    CU_ASSERT_EQUAL(f_SSM_UPNP_TEST_flag,  false); /* false as it should not have been called again */
    CU_ASSERT_EQUAL(f_SSM_UPNP_TEST_Listener_upnp_status[1], SSM_UPNP_STATUS_STARTED | SSM_UPNP_STATUS_ENABLED);
    CU_ASSERT_EQUAL(f_SSM_UPNP_TEST_Listener_user_tag[1],    SSM_UPNP_TEST_LISTENER_TAG_2);

    /* reset flags for testing */
    f_SSM_UPNP_TEST_flag  = true;
    f_SSM_UPNP_TEST_Listener_upnp_status[0] = SSM_UPNP_TEST_LISTENER_INVALID_VALUE;
    f_SSM_UPNP_TEST_Listener_user_tag[0]    = SSM_UPNP_TEST_LISTENER_INVALID_VALUE;
    f_SSM_UPNP_TEST_Listener_upnp_status[1] = SSM_UPNP_TEST_LISTENER_INVALID_VALUE;
    f_SSM_UPNP_TEST_Listener_user_tag[1]    = SSM_UPNP_TEST_LISTENER_INVALID_VALUE;

    /*Disable UPNP without valid UPnP device*/
    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

    (void)sleep(1U);

    SSM_UPNP_TEST_DBG_INFO(("Test callbacks"));
    CU_ASSERT_EQUAL(f_SSM_UPNP_TEST_Listener_upnp_status[0], SSM_UPNP_STATUS_STARTED);
    CU_ASSERT_EQUAL(f_SSM_UPNP_TEST_Listener_user_tag[0],    SSM_UPNP_TEST_LISTENER_TAG_1);
    CU_ASSERT_EQUAL(f_SSM_UPNP_TEST_flag,  true); /* true as it should not have been called again */
    CU_ASSERT_EQUAL(f_SSM_UPNP_TEST_Listener_upnp_status[1], SSM_UPNP_TEST_LISTENER_INVALID_VALUE);
    CU_ASSERT_EQUAL(f_SSM_UPNP_TEST_Listener_user_tag[1],    SSM_UPNP_TEST_LISTENER_INVALID_VALUE);

    /* reset flags for testing */
    f_SSM_UPNP_TEST_flag  = true;
    f_SSM_UPNP_TEST_Listener_upnp_status[0] = SSM_UPNP_TEST_LISTENER_INVALID_VALUE;
    f_SSM_UPNP_TEST_Listener_user_tag[0]    = SSM_UPNP_TEST_LISTENER_INVALID_VALUE;
    f_SSM_UPNP_TEST_Listener_upnp_status[1] = SSM_UPNP_TEST_LISTENER_INVALID_VALUE;
    f_SSM_UPNP_TEST_Listener_user_tag[1]    = SSM_UPNP_TEST_LISTENER_INVALID_VALUE;

    /*Stop UPNP*/
    status = SSM_UPNP_Stop();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_STOP_UPNP);

    /*Stop UPNP/ again*/
    status = SSM_UPNP_Stop();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_STOP_UPNP);

    sleep(1U);

    SSM_UPNP_TEST_DBG_INFO(("Test callbacks"));
    CU_ASSERT_EQUAL(f_SSM_UPNP_TEST_Listener_upnp_status[0], SSM_UPNP_STATUS_UNDEF);
    CU_ASSERT_EQUAL(f_SSM_UPNP_TEST_Listener_user_tag[0],    SSM_UPNP_TEST_LISTENER_TAG_1);
    CU_ASSERT_EQUAL(f_SSM_UPNP_TEST_flag,  false);
    CU_ASSERT_EQUAL(f_SSM_UPNP_TEST_Listener_upnp_status[1], SSM_UPNP_STATUS_UNDEF);
    CU_ASSERT_EQUAL(f_SSM_UPNP_TEST_Listener_user_tag[1],    SSM_UPNP_TEST_LISTENER_TAG_2);

    /*Terminate UPNP*/
    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Test event count"));
    SSM_UPNP_TEST_wait_expected_event_count();

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
}

/**
 * @brief SSM_UPNP_TEST_RootDevice_SetMultipleProperty
 **/

void SSM_UPNP_TEST_RootDevice_SetMultipleProperty(void)
{
    SYSTEM_STATUS status;    
    int i = 0;
    SSM_UPNP_DevicePropertyType param_type[] = {
                                SSM_UPNP_DevicePropertyType_ClientFilters,
                                SSM_UPNP_DevicePropertyType_ServerHeader};
    char *tempBuffer[] = {"Client Filters",
                          "Server Header"};
    SYSTEMSTRING_Handle sys_string_hdl[2] = {SYSTEMSTRING_NULL_HANDLE,
                                             SYSTEMSTRING_NULL_HANDLE};
    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_RootDevice_SetMultipleProperty"));

    /* Test with number of params to be zero */
    status = SSM_UPNP_SetDeviceMultipleProperty(param_type[i], 0U, &sys_string_hdl[i]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);
    
    /* Test with wrong input parameter types */
    status = SSM_UPNP_SetDeviceMultipleProperty(SSM_UPNP_DevicePropertyType_To_UPNP_LastValue, 1U, &sys_string_hdl[i]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    /* Test with NULL input parameter values */
    status = SSM_UPNP_SetDeviceMultipleProperty(param_type[i], 1U, NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    /* Test with Single Input parameter value */
    for (i = 0; i < 2; i++)
    {
        SSM_UPNP_TEST_DBG_INFO(("Creating SYSTEMSTRING, string value %s", tempBuffer[i]));
        if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create((const uint8_t *)tempBuffer[i],
                                                         (uint8_t)(strlen(tempBuffer[i])),
                                                         SYSTEMSTRING_ENCODING_UTF8,
                                                         SYSTEMLANG_ISO639_any,
                                                         true,
                                                         &sys_string_hdl[i]))
        {
            SSM_UPNP_TEST_DBG_ERROR(("Failed to create SYSTEMSTRING"));
        }
        else
        {
            SSM_UPNP_TEST_DBG_INFO(("Set property %d as %s", param_type[i], tempBuffer[i]));
            
            status = SSM_UPNP_SetDeviceMultipleProperty(param_type[i], 1U, &sys_string_hdl[i]);
            CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        }
    }

    /* Test with Multiple Input parameter values */
    status = SSM_UPNP_SetDeviceMultipleProperty(param_type[0], 2U, sys_string_hdl);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    for (i = 0; i < 2; i++)
    {
        (void)SYSTEMSTRING_Destroy(sys_string_hdl[i]);
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}


/* The actual test if the string is UTF8 compliance
   Will do the actual assert when the invalid string is passing
 */
static void SSM_UPNP_TEST_INVALID_UTF8_Helper(const char* string)
{
    SYSTEMSTRING_Handle sys_string_hdl;
    SYSTEM_STATUS status;
    
    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_INVALID_UTF8_Helper"));
    
   if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create((const uint8_t *)string,
                                                    (uint8_t)(strlen(string)),
                                                    SYSTEMSTRING_ENCODING_ASCII,
                                                    SYSTEMLANG_ISO639_any,
                                                    true,
                                                    &sys_string_hdl))
    {
        SSM_UPNP_TEST_DBG_ERROR(("Failed to create SYSTEMSTRING %s",string));
    }
    else
    {
        status = SSM_UPNP_SetDeviceProperty(SSM_UPNP_DevicePropertyType_ModelDesc, sys_string_hdl);

        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);
        (void)SYSTEMSTRING_Destroy(sys_string_hdl);
    }
    
    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}


/* The actual test if the string is UTF8 compliance
   Will do the actual assert when the valid string is rejected
 */
static void SSM_UPNP_TEST_VALID_UTF8_Helper(const char* string)
{
    SYSTEMSTRING_Handle sys_string_hdl;
    SYSTEM_STATUS status;

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_VALID_UTF8_Helper"));

   if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create((const uint8_t *)string,
                                                    (uint8_t)(strlen(string)),
                                                    SYSTEMSTRING_ENCODING_ASCII,
                                                    SYSTEMLANG_ISO639_any,
                                                    true,
                                                    &sys_string_hdl))
    {
        SSM_UPNP_TEST_DBG_ERROR(("Failed to create SYSTEMSTRING %s",string));
    }
    else
    {
        status = SSM_UPNP_SetDeviceProperty(SSM_UPNP_DevicePropertyType_ModelDesc, sys_string_hdl);

        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        (void)SYSTEMSTRING_Destroy(sys_string_hdl);
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}


/* UTF-8  tests (error & valid)*/
static void SSM_UPNP_TEST_UTF8_Properties(void)
{
    char tempBuffer[100];
    
    sprintf(tempBuffer,"AAAA%c%cBBBBB\aCCCC%c%cDDDD\rEEEE%c",195U,40U,255U,255U,254U);
    SSM_UPNP_TEST_INVALID_UTF8_Helper(tempBuffer);
    
    sprintf(tempBuffer,"single char error %c",254U);
    SSM_UPNP_TEST_INVALID_UTF8_Helper(tempBuffer);
    
    /* intentional escape sequence*/
    sprintf(tempBuffer,"Invalid 2 Octet Sequence => \xc3\x28, %c%c",0xc3,0x28);
    SSM_UPNP_TEST_INVALID_UTF8_Helper(tempBuffer);

    /* intentional escape sequence*/
    sprintf(tempBuffer,"Invalid Sequence Identifier => \xa0\xa1, %c%c",0xa0,0xa1);
    SSM_UPNP_TEST_INVALID_UTF8_Helper(tempBuffer);
    
    sprintf(tempBuffer,"Invalid length  2 == 1 %c",0xc3);
    SSM_UPNP_TEST_INVALID_UTF8_Helper(tempBuffer);

    /* intentional escape sequence*/
    sprintf(tempBuffer,"Invalid 3 Octet Sequence (in 2nd Octet) => \xe2\x28\xa1, %c%c%c",0xe2,0x28,0xa1);
    SSM_UPNP_TEST_INVALID_UTF8_Helper(tempBuffer);

    /* intentional escape sequence*/
    sprintf(tempBuffer,"Invalid 3 Octet Sequence (in 3rd Octet) => \xe2\x82\x28, %c%c%c",0xe2,0x82,0x28);
    SSM_UPNP_TEST_INVALID_UTF8_Helper(tempBuffer);

    /* intentional escape sequence*/
    sprintf(tempBuffer,"Invalid length 3 == 2, %c%c",0xe2,0x82);
    SSM_UPNP_TEST_INVALID_UTF8_Helper(tempBuffer);

    /* intentional escape sequence*/
    sprintf(tempBuffer,"Invalid 4 Octet Sequence (in 2nd Octet) => \xf0\x28\x8c\xbc, %c%c%c%c", 0xf0, 0x28, 0x8c, 0xbc);
    SSM_UPNP_TEST_INVALID_UTF8_Helper(tempBuffer);

    /* intentional escape sequence*/
    sprintf(tempBuffer,"Invalid 4 Octet Sequence (in 3nd Octet) => \xf0\x90\x28\xbc, %c%c%c%c", 0xf0, 0x90, 0x28, 0xbc);
    SSM_UPNP_TEST_INVALID_UTF8_Helper(tempBuffer);

    /* intentional escape sequence*/
    sprintf(tempBuffer,"Invalid 4 Octet Sequence (in 4nd Octet) => \xf0\x28\x8c\x28, %c%c%c%c", 0xf0, 0x28, 0x8c, 0x28);
    SSM_UPNP_TEST_INVALID_UTF8_Helper(tempBuffer);

    /* intentional escape sequence*/
    sprintf(tempBuffer,"Invalid length 4 == 3, %c%c%c",0xf0, 0x28, 0x8c);
    SSM_UPNP_TEST_INVALID_UTF8_Helper(tempBuffer);

    /* hebrew test string: 21 bytes*/
    /*                  1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 */
    sprintf(tempBuffer,"%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c",
          0xd7, 0xa8, 0xd7, 0xa6, 0xd7, 0xa1, 0xd7, 0x99, 0xd7, 0x9e, 0xd7, 0x99, 0xd7, 0x95, 0xd7, 0x9e, 0xd7, 0x96, 0xd7, 0xa6, 0x0);
    SSM_UPNP_TEST_VALID_UTF8_Helper(tempBuffer);
}

void SSM_UPNP_TEST_RootDevice_SetProperty(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    char tempBuffer[60];
    SYSTEMSTRING_Handle sys_string_hdl;
    SSM_UPNP_DevicePropertyType ptype = SSM_UPNP_DevicePropertyType_ModelDesc;
    static SSM_UPNP_DevicePropertyType lasttype = SSM_UPNP_DevicePropertyType_X_NDS_HW_Version;
    static int callcount = 0;

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_UPNP_RootDevice_SetProperty"));

    callcount++;

    while( ptype < lasttype)
    {
        sprintf(tempBuffer,"property %02d 3456789012345678901234567890 call id %d",ptype,callcount);
        SSM_UPNP_TEST_DBG_INFO(("Creating SYSTEMSTRING, string value %s", tempBuffer));
        if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create((const uint8_t *)tempBuffer,
                                                         (uint8_t)(strlen(tempBuffer)),
                                                         SYSTEMSTRING_ENCODING_UTF8,
                                                         SYSTEMLANG_ISO639_any,
                                                         true,
                                                         &sys_string_hdl))
        {
            SSM_UPNP_TEST_DBG_ERROR(("Failed to create SYSTEMSTRING %s",tempBuffer));
        }
        else
        {
            status = SSM_UPNP_SetDeviceProperty(ptype, sys_string_hdl);

            CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
            (void)SYSTEMSTRING_Destroy(sys_string_hdl);
        }
        ptype++;
    }
    
    SSM_UPNP_TEST_UTF8_Properties();
    
    /* resend one shorter string */
    sprintf(tempBuffer,"Model Description");
    SSM_UPNP_TEST_DBG_INFO(("Creating SYSTEMSTRING, string value %s", tempBuffer));
    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create((const uint8_t *)tempBuffer,
                                                     (uint8_t)(strlen(tempBuffer)),
                                                     SYSTEMSTRING_ENCODING_UTF8,
                                                     SYSTEMLANG_ISO639_any,
                                                     true,
                                                     &sys_string_hdl))
    {
        SSM_UPNP_TEST_DBG_ERROR(("Failed to create SYSTEMSTRING %s",tempBuffer));
    }
    else
    {
        status = SSM_UPNP_SetDeviceProperty(SSM_UPNP_DevicePropertyType_ModelDesc, sys_string_hdl);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        (void)SYSTEMSTRING_Destroy(sys_string_hdl);
    }
    lasttype = SSM_UPNP_DevicePropertyType_LastValue; /* all subsequent ones do all types */
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /* Check for the properties which are taking multiple values */ 
    SSM_UPNP_TEST_RootDevice_SetMultipleProperty();

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

static void SSM_UPNP_TEST_RootDevice_SetProperty_X_NDS(const SSM_UPNP_DevicePropertyType dev_property, const char * tempBuffer)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMSTRING_Handle sys_string_hdl;

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_RootDevice_SetProperty_X_NDS"));

    SSM_UPNP_TEST_DBG_INFO(("Creating SYSTEMSTRING, string value %s", tempBuffer));
    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create((const uint8_t *)tempBuffer,
                                                     (uint8_t)(strlen(tempBuffer)),
                                                     SYSTEMSTRING_ENCODING_UTF8,
                                                     SYSTEMLANG_ISO639_any,
                                                     true,
                                                     &sys_string_hdl))
    {
        SSM_UPNP_TEST_DBG_ERROR(("Failed to create SYSTEMSTRING"));
    }
    else
    {
        SSM_UPNP_TEST_DBG_INFO(("Set property %d as %s", dev_property, tempBuffer));
        status = SSM_UPNP_SetDeviceProperty(dev_property, sys_string_hdl);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        (void)SYSTEMSTRING_Destroy(sys_string_hdl);
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
}

/*Set device property test*/
static void SSM_UPNP_TEST_Device_SetProperty( SSM_UPNP_DeviceHdl device_handle,
                                              SSM_UPNP_Device_PropertyType property,
                                              const char * buffer)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMSTRING_Handle sys_string_hdl = SYSTEMSTRING_NULL_HANDLE;

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Device_SetProperty"));

    SSM_UPNP_TEST_DBG_INFO(("Creating SYSTEMSTRING, string value %s", buffer));
    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create((const uint8_t *)buffer,
                                                     (uint8_t)(strlen(buffer)),
                                                     SYSTEMSTRING_ENCODING_UTF8,
                                                     SYSTEMLANG_ISO639_any,
                                                     true,
                                                     &sys_string_hdl))
    {
        SSM_UPNP_TEST_DBG_ERROR(("Failed to create SYSTEMSTRING"));
    }
    else
    {
        status = SSM_UPNP_Device_SetProperty(device_handle, property, SYSTEMSTRING_NULL_HANDLE);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        
        SSM_UPNP_TEST_DBG_INFO(("Set property %d as %s", property, buffer));
        status = SSM_UPNP_Device_SetProperty(device_handle, property, sys_string_hdl);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

        status = SSM_UPNP_Device_SetProperty(device_handle, property, sys_string_hdl);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        (void)SYSTEMSTRING_Destroy(sys_string_hdl);

        /*Clear property*/
        status = SSM_UPNP_Device_SetProperty(device_handle, property, SYSTEMSTRING_NULL_HANDLE);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
}

void SSM_UPNP_TEST_Device_SetUp(void)
{
    SYSTEM_STATUS status;
    SSM_UPNP_ListenerHdl upnp_listener_hdl[SSM_UPNP_TEST_LISTENER_MAX];

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Device_SetUp"));

    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Set MAC address*/
    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_RootDevice_SetProperty();

    /*Register listener with SSM to receive UPnP start/stop event*/
    status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Register listener with SSM to receive Enable/Disable event */
    status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
            &upnp_listener_hdl[0],
            SSM_UPNP_TEST_Status_callback,
            SSM_UPNP_TEST_LISTENER_TAG_1);

    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_UPNP_START_STOP_CALLBACK);

    SSM_UPNP_TEST_DBG_INFO(("Case1: Sync action request tests starting..."));

    SSM_UPNP_TEST_DBG_INFO(("Null handle"));
    status = SSM_UPNP_Device_Create(NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_DBG_INFO(("Invalid Device Type - too low"));
    status = SSM_UPNP_Device_CreateEx(SSM_UPNP_DeviceType_Undef, &g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_DBG_INFO(("Invalid Device Type - too high"));
    status = SSM_UPNP_Device_CreateEx(SSM_UPNP_DeviceType_LastValue, &g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_DBG_INFO(("Null string"));
    status = SSM_UPNP_Device_CreateEx2(NULL, &g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_DBG_INFO(("Unknown Device"));
    status = SSM_UPNP_Device_CreateEx2("WetStringElectric", &g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_DBG_INFO(("Overlong string"));
    status = SSM_UPNP_Device_CreateEx2("Without accepting the fact that everything changes, we cannot find perfect composure. But unfortunately, although it is true, it is difficult for us to accept it. Because we cannot accept the truth of transience, we suffer. ~Shunryu Suzuki", &g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    /*Create an UPNP device*/
    status = SSM_UPNP_Device_Create( &g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Set UPnP device property*/
    SSM_UPNP_TEST_Device_SetProperty(g_SSM_UPNP_TEST_dev_handle, 
                                     SSM_UPNP_Device_PropertyType_StbCapability,
                                     "SHARED_PLANNER_SERVER");
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Test event count"));
    SSM_UPNP_TEST_wait_expected_event_count();

    SSM_UPNP_TEST_DBG_FN_EXIT(0);

}

void SSM_UPNP_TEST_Device_CleanUp(SSM_UPNP_ServiceHdl service_handle)
{
    SYSTEM_STATUS status;
    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Device_CleanUp"));

    if (service_handle != SSM_UPNP_SERVICE_HDL_INVALID)
    {
        status = SSM_UPNP_Device_DestroyService(service_handle);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    }

    status = SSM_UPNP_Device_Destroy(g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Stop();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_STOP_UPNP);

    status = SSM_UPNP_UnRegisterUPnPListener(f_test_scm_upnp_startstop_hdl);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    f_SSM_UPNP_TEST_start_stop_cb_flag = false;

    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}


/**
 * @brief SSM UPNP Device interface test: Sync action test
 **/
void SSM_UPNP_TEST_Device_SyncAction(void)
{
    SYSTEM_STATUS status;
    SSM_UPNP_ServiceHdl service_handle_1, service_handle_2, service_handle_3, service_handle;
    char service_file_name[] = "sampleservice.xml";
    char *var_names[] = {"TransportStatus",
                         "CurrentMediaCategory",
                         "PossiblePlaybackStorageMedia"};
    char **var_values;
    char *value_exp[] = {"OK",
                         "TRACK_UNAWARE",
                         "NONE"};
    uint32_t i = 0U;
    SYSTEMUTIL_XML_Document_t p_xml_doc = NULL;
    char *state_variable_name[SSM_UPNP_TEST_STATE_VAR_MAX] = {(char *)"Invalid", NULL};
    char *state_variable_value[SSM_UPNP_TEST_STATE_VAR_MAX] = {(char *)"Invalid", NULL};

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Device_SyncAction"));

    SSM_UPNP_TEST_Device_SetUp();

    SSM_UPNP_TEST_DBG_INFO(("Creating service cm_cds"));

    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            "player_cm_cds.xml",
                                            "cm_cds",
                                            1U,
                                            &service_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Creating servicerc_cds"));

    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            "player_rc_cds.xml",
                                            "rc_cds",
                                            1U,
                                            &service_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Creating service avt_cds"));


    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            "player_avt_cds.xml",
                                            "avt_cds",
                                            1U,
                                            &service_handle_3);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    var_values = (char **)MEMMAN_API_CallocStaticP(gpSSM_UPNP_TEST_MemoryPoolHandle, 3U, sizeof(char *));
    if (var_values == NULL)
    {
        status = SSM_UPNP_STATUS_ERROR;
    }
    else
    {
        for (i = 0U; i < 3U; i++)
        {
            var_values[i] = MEMMAN_API_CallocStaticP(gpSSM_UPNP_TEST_MemoryPoolHandle, 1U, (uint32_t)strlen(value_exp[i])+1U);
            if (var_values[i] == NULL)
            {
                SSM_UPNP_TEST_DBG_ERROR(("ERROR allocating value"));
                status = SSM_UPNP_STATUS_ERROR;
                break;
            }
        }
    }

    /* Set a state variable as XML - should have been given a default string value but this should still succeed.
     *
     * In order to be passed from Client to Server this must be good xml, i.e. there must be a root element
     *
     */

    if (SYSTEMUTIL_XML_Document_createDocument(&p_xml_doc, g_SSM_UPNP_TEST_ctx) == SYSTEMUTIL_STATUS_OK)
    {
        SYSTEMUTIL_XML_Element_t root_element;

        SYSTEMUTIL_XML_Element_t element;
        SYSTEMUTIL_XML_Node_t text_node;

        /* Create root element */
        (void)SYSTEMUTIL_XML_Document_createElement(p_xml_doc, (DOMString)"SetFromXML", &root_element);
        (void)SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)p_xml_doc, (SYSTEMUTIL_XML_Node_t)root_element);

        for (i = 0U; i < 3U; i++)
        {
            (void)SYSTEMUTIL_XML_Document_createElement(p_xml_doc, (DOMString)var_names[i], &element);
            (void)SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)root_element, (SYSTEMUTIL_XML_Node_t)element);
            (void)SYSTEMUTIL_XML_Document_createTextNode(p_xml_doc, (DOMString)value_exp[i], &text_node);
            (void)SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)element, text_node);
        }

        CU_ASSERT_EQUAL(SSM_UPNP_Device_Service_SetStateVariablesFromXML(service_handle_3,
                                                                  3U,
                                                                  (const char **)var_names,
                                                                  p_xml_doc), SSM_UPNP_STATUS_OK);
    }

    if (status == SSM_UPNP_STATUS_OK)
    {
        for (i = 0U; i < 3U; i++)
        {
            /*Set state variables default value*/
            status = SSM_UPNP_Device_Service_SetStateVariablesFromStrings(service_handle_3,
                                                                          3U,
                                                                          (const char **)var_names,
                                                                          (const char **)value_exp);
            CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        }

        status = SSM_UPNP_Device_Service_GetStateVariablesAsStrings(service_handle_3,
                                                                    3U,
                                                                    var_names,
                                                                    var_values);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    }

    if (var_values != NULL)
    {
        for (i = 0U; i < 3U; i++)
        {
            if (var_values[i] != NULL)
            {
                CU_ASSERT_EQUAL(strcmp(var_values[i], value_exp[i]), 0);
                (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_TEST_MemoryPoolHandle, var_values[i]);
            }
        }
        (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_TEST_MemoryPoolHandle, var_values);
    }



    status = SSM_UPNP_Device_DestroyService(service_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_DestroyService(service_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_DestroyService(service_handle_3);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Create a sample service on the sample UPNP device*/
    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            service_file_name,
                                            "sampleservice1",
                                            1U,
                                            &service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Add sync callback on actions*/
    status = SSM_UPNP_Device_ServiceAction_AddSyncCallback(service_handle,
                                                           "PowerOn",
                                                           SSM_UPNP_TEST_Device_Action_Poweron);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_ServiceAction_AddSyncCallback(service_handle,
                                                           "PowerOff",
                                                           SSM_UPNP_TEST_Device_SyncAction_Failure);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_ServiceAction_AddSyncCallback(service_handle,
                                                           "X_NDS_GetBookingConflictSessionHandle",
                                                           SSM_UPNP_TEST_Device_Action_LongName);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    /*Enable UPnP device without starting UPnP lib*/
    status = SSM_UPNP_Device_Enable(g_SSM_UPNP_TEST_dev_handle, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_Disable(g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_Enable(g_SSM_UPNP_TEST_dev_handle, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Start UPNP*/
    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    /*Enable UPNP*/
    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    /*Enable UPnP device*/
    status = SSM_UPNP_Device_Enable(g_SSM_UPNP_TEST_dev_handle, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Testing invoke sync action request: PowerOn"));

    g_SSM_UPNP_TEST_device_udn = (char *)g_test_root_device_udn[1];
    /*Action invoke*/
    (void)SSM_UPNP_TEST_ActionTable_Init();
    (void)SSM_UPNP_TEST_Device_Action_Invoke(SSM_UPNP_TEST_DEVICE_ACTION_POWER_ON);
    (void)SSM_UPNP_TEST_Device_Action_Invoke( SSM_UPNP_TEST_DEVICE_ACTION_POWER_OFF);
    (void)SSM_UPNP_TEST_Device_Action_Invoke( SSM_UPNP_TEST_DEVICE_ACTION_LONG_NAME);

    SSM_UPNP_TEST_DBG_INFO(("Sync action request finished"));

    SSM_UPNP_TEST_DBG_INFO(("Eventing test: stete variable value in XML..."));
    /*Eventing*/
    SSM_UPNP_TEST_Device_Eventing();

    SSM_UPNP_TEST_DBG_INFO(("Add sync action callback when device is enabled"));

    status = SSM_UPNP_Device_ServiceAction_AddSyncCallback(service_handle,
                                                           "PowerOff",
                                                           SSM_UPNP_TEST_Device_Action_Poweroff);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

    status = SSM_UPNP_Device_Disable(g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_Device_CleanUp(service_handle);

    SSM_UPNP_TEST_DBG_INFO(("Invalid service test"));

    /*Invalid service handle test*/
    SSM_UPNP_TEST_Device_SetUp();

    /*Create service with invalid service description xml*/
    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            "invalid_service.xml",
                                            "invalid_service",
                                            1U,
                                            &service_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);
    CU_ASSERT_EQUAL(service_handle_1, SSM_UPNP_SERVICE_HDL_INVALID);

    /*Add action callback to an invalid service*/
    status = SSM_UPNP_Device_ServiceAction_AddSyncCallback(service_handle_1,
                                                           "INVALID",
                                                           SSM_UPNP_TEST_Device_Action_Poweroff);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    /*Get state variables values from invalid service*/
    status = SSM_UPNP_Device_Service_GetStateVariablesAsStrings(service_handle_1,
                                                                1U,
                                                                state_variable_name,
                                                                state_variable_value);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    /*Set state variables on invalid service*/
    status = SSM_UPNP_Device_Service_SetStateVariablesFromStrings(service_handle_1,
                                                                  1U,
                                                                  (const char **)state_variable_name,
                                                                  (const char **)state_variable_value);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    if (SYSTEMUTIL_XML_Document_createDocument(&p_xml_doc, g_SSM_UPNP_TEST_ctx) == SYSTEMUTIL_STATUS_OK)
    {
        status = SSM_UPNP_Device_Service_GetStateVariablesAsXML(service_handle_1,
                                                                1U,
                                                                state_variable_name,
                                                                &p_xml_doc);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

        status = SSM_UPNP_Device_Service_SetStateVariablesFromXML(service_handle_1,
                                                                  1U,
                                                                  (const char **)state_variable_name,
                                                                  p_xml_doc);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);
    }

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Device_DestroyService(service_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_Device_CleanUp(service_handle_1);
    (void)sem_destroy(&g_upnp_start_sem);
    (void)sem_destroy(&g_upnp_enable_sem);
    SSM_UPNP_TEST_DBG_INFO(("Test event count"));
    SSM_UPNP_TEST_wait_expected_event_count();

    SSM_UPNP_TEST_DBG_FN_EXIT(0);

}

void SSM_UPNP_TEST_Device_AsyncAction(void)
{
    SYSTEM_STATUS status;
    SYSTEM_EXCEPTION_Type the_exception = SYSTEM_EXCEPTION_TYPE_UNDEF;
    SSM_UPNP_ServiceHdl service_handle;
    char service_file_name[] = "sampleservice.xml";
    uint32_t mem_left_1, mem_left_2;
    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Device_AsyncAction"));

    /* Test error handling when UPNP has not been initialized */
    status = SSM_UPNP_Device_ServiceActionResults(0U, NULL, NULL, NULL, NULL, NULL, NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Device_Service_SetStateVariablesFromStrings(0U, 0U, NULL, NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Device_Service_SetStateVariablesFromXML(0U, 0U, NULL, NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Device_GetLastUpnpException(0U,NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_Device_SetUp();

    mem_left_1 = SSM_UPNP_TEST_GetUpnPMemorySize();
    SSM_UPNP_TEST_DBG_INFO(("mem_left_1:%d", mem_left_1));

    /*Create a service on the sample UPNP device*/
    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            service_file_name,
                                            "sampleservice1",
                                            1U,
                                            &service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Add Async callback on the action*/
    (void)sem_init(&f_ssm_upnp_async_sem, (int32_t)0, 0U);
    status = SSM_UPNP_Device_ServiceAction_AddAsyncCallback(service_handle,
                                                            "PowerOn",
                                                            SSM_UPNP_TEST_Device_Action_Async_Poweron);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Device_Enable(g_SSM_UPNP_TEST_dev_handle, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_SetMockUPnPFailureTest(true);

    /* Clear any outstanding exceptions */
    status = SSM_UPNP_Device_GetLastUpnpException(g_SSM_UPNP_TEST_dev_handle, &the_exception);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    sleep(2U);

    status = SSM_UPNP_Device_GetLastUpnpException(g_SSM_UPNP_TEST_dev_handle, &the_exception);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_DBG_INFO(("UPNP exception = %d", the_exception));
    CU_ASSERT_EQUAL(the_exception, SYSTEM_EXCEPTION_TYPE_UPNP_INTERNAL_ERROR);
    status = SSM_UPNP_Device_GetLastUpnpException(g_SSM_UPNP_TEST_dev_handle, &the_exception);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_EQUAL(the_exception, SYSTEM_EXCEPTION_TYPE_UNDEF);

    SSM_UPNP_TEST_SetMockUPnPFailureTest(false);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("Invoke async action request: PowerOn"));

    g_SSM_UPNP_TEST_device_udn = (char *)g_test_root_device_udn[1];
    /*Action invoke*/
    (void)SSM_UPNP_TEST_ActionTable_Init();
    (void)SSM_UPNP_TEST_Device_Action_Invoke(SSM_UPNP_TEST_DEVICE_ACTION_POWER_ON);
    (void)sem_wait(&f_ssm_upnp_async_sem);
    (void)sem_destroy(&f_ssm_upnp_async_sem);

    SSM_UPNP_TEST_DBG_INFO(("Async action request finished"));

    SSM_UPNP_TEST_DBG_INFO(("Eventing test..."));
    /*Eventing*/
    SSM_UPNP_TEST_Device_Eventing();

    /*Disable UPnP lib*/
    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

    status = SSM_UPNP_Device_Disable(g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Stop();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    sleep(2U);

    /*Destroy service*/
    status = SSM_UPNP_Device_DestroyService(service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    mem_left_2 = SSM_UPNP_TEST_GetUpnPMemorySize();
    SSM_UPNP_TEST_DBG_INFO(("mem_left_2:%d", mem_left_2));

    CU_ASSERT_EQUAL(SSM_Test_MemDiff(mem_left_1, mem_left_2),0);


    SSM_UPNP_TEST_DBG_INFO(("Async Action invocation failure case test starting..."));

    /*Create a service on the sample UPNP device*/
    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            service_file_name,
                                            "sampleservice1",
                                            1U,
                                            &service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Add Async callback on the action*/
    status = SSM_UPNP_Device_ServiceAction_AddAsyncCallback(service_handle,
                                                           NULL,
                                                           SSM_UPNP_TEST_Device_Action_Failure);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_Enable(g_SSM_UPNP_TEST_dev_handle, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);


    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Action invoke*/
    (void)SSM_UPNP_TEST_ActionTable_Init();

    (void)sem_init(&f_ssm_upnp_test_sem, (int32_t)0, 0U);

    (void)SSM_UPNP_TEST_Device_Action_Invoke(SSM_UPNP_TEST_DEVICE_ACTION_POWER_ON);

    (void)sem_wait(&f_ssm_upnp_test_sem);

    (void)SSM_UPNP_TEST_Device_Action_Invoke(SSM_UPNP_TEST_DEVICE_ACTION_POWER_OFF);

    (void)sem_wait(&f_ssm_upnp_test_sem);

    (void)sem_destroy(&f_ssm_upnp_test_sem);

    SSM_UPNP_TEST_DBG_INFO(("Async action request failure case finished"));

    /*Disable UPnP lib*/
    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

    /*Disable device*/
    status = SSM_UPNP_Device_Disable(g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_Device_CleanUp(service_handle);
    (void)sem_destroy(&g_upnp_start_sem);
    (void)sem_destroy(&g_upnp_enable_sem);

    SSM_UPNP_TEST_DBG_INFO(("Test event count"));
    SSM_UPNP_TEST_wait_expected_event_count();

    SSM_UPNP_TEST_DBG_FN_EXIT(0);

}

void SSM_UPNP_TEST_Stop_Mid_Async_Action(void)
{
    SYSTEM_STATUS status;
    SSM_UPNP_ServiceHdl service_handle;
    char service_file_name[] = "sampleservice.xml";
    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Stop_Mid_Async_Action"));

    (void)sem_init(&g_upnp_start_sem, 0, 0U);
    (void)sem_init(&g_upnp_enable_sem, 0, 0U);
    /* Test error handling when UPNP has not been initialised */
    status = SSM_UPNP_Device_ServiceActionResults(0U, NULL, NULL, NULL, NULL, NULL, NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Device_Service_SetStateVariablesFromStrings(0U, 0U, NULL, NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Device_Service_SetStateVariablesFromXML(0U, 0U, NULL, NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_Device_SetUp();

    /*Create a service on the sample UPNP device*/
    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            service_file_name,
                                            "sampleservice1",
                                            1U,
                                            &service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    f_ssm_test_stop_in_mid_action = true;

    /*Add Async callback on the action*/
    status = SSM_UPNP_Device_ServiceAction_AddAsyncCallback(service_handle,
                                                            "PowerOn",
                                                            SSM_UPNP_TEST_Device_Action_Async_Poweron);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Device_Enable(g_SSM_UPNP_TEST_dev_handle, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("Invoke async action request: PowerOn"));

    g_SSM_UPNP_TEST_device_udn = (char *)g_test_root_device_udn[1];
    /*Action invoke*/
    (void)SSM_UPNP_TEST_ActionTable_Init();
    (void)SSM_UPNP_TEST_Device_Action_Invoke(SSM_UPNP_TEST_DEVICE_ACTION_POWER_ON);

    SSM_UPNP_TEST_DBG_INFO(("Async action request finished"));


    f_ssm_test_stop_in_mid_action = false;

    /* UPNP has been stopped by another thread */
    status = SSM_UPNP_Term();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_ResetFlags();

    SSM_UPNP_TEST_DBG_INFO(("Test event count"));
    SSM_UPNP_TEST_wait_expected_event_count();

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/*Test the client behaviour when stopping the upnp stack, with a callback function*/
/*The test should not crash the stack, we do not care about asserts in this test case, we are fixing a crash*/
void SSM_UPNP_TEST_Client_Stop_Mid_Async_action_withCB(void)
{
    SYSTEM_STATUS status;

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_Stop_Mid_Async_action_withCB"));

    /* Reset */
    SSM_UPNP_TEST_MSearch_Sem_Init();
    g_sync_ssm_upnp_ptr->msearch_count = 0U;

    f_SSM_UPNP_TEST_type = TEST_NOT_PRESENT;

    status = SSM_UPNP_TEST_Client_SetUp("MediaServer",
                                       "sampleservice1",
                                       SSM_UPNP_TEST_Client_SubscribeServiceList_cb);

    CU_ASSERT_EQUAL(status, true);


    SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_STOP_MID_ACTION_TEST);
    /*Do not check the amount of callbacks and memory */
    /*Since the amount of callbacks will be invalid due to removal of the simulate UPnP Memory pool during the test */
    f_checks_off = true;

    SSM_UPNP_TEST_DBG_INFO(("Invoke async action request: PowerOn"));
    status = SSM_UPNP_TEST_Client_Action_Invoke("PowerOn",
                                                    f_test_subscribed_service_info[0].service_type,
                                                    f_SSM_UPNP_TEST_clt_handle,
                                                    f_test_subscribed_service_info[0].service_handle,
                                                    SSM_UPNP_TEST_Client_Action_cb);

    /*Give time to shut down the UPnP library before continuing with the test case */
    SSM_UPNP_TEST_DBG_INFO(("Sleeping..."));
    sleep(10U);
    SSM_UPNP_TEST_DBG_INFO(("Sleeping, done"));

    /*Reset all conditions and clean up for the next test case */
    f_SSM_UPNP_TEST_type = TEST_NOT_PRESENT;
    SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_STOP_MID_ACTION_TEST);
    /* do not check the memory... we already destroyed the memory pool */
    SSM_UPNP_TEST_Client_CleanUp();
    f_checks_off = false;
    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/*Test the client behaviour when stopping the upnp stack, without a callback function*/
/*The test should not crash the stack,  we do not care about asserts in this test case, we are fixing a crash*/
void SSM_UPNP_TEST_Client_Stop_Mid_Async_action_noCB(void)
{
    SYSTEM_STATUS status;

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_Stop_Mid_Async_action_noCB"));

    f_SSM_UPNP_TEST_type = TEST_NOT_PRESENT;
    /* Reset */
    SSM_UPNP_TEST_MSearch_Sem_Init();
    g_sync_ssm_upnp_ptr->msearch_count = 0U;


    status = SSM_UPNP_TEST_Client_SetUp("MediaServer",
                                       "sampleservice1",
                                       SSM_UPNP_TEST_Client_SubscribeServiceList_cb);

    /* do not check the amount of callbacks */
    f_checks_off = true;

    CU_ASSERT_EQUAL(status, true);
    SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_STOP_MID_ACTION_TEST);

    SSM_UPNP_TEST_DBG_INFO(("Invoke async action request: PowerOn"));
    status = SSM_UPNP_TEST_Client_Action_Invoke("PowerOn",
                                                 f_test_subscribed_service_info[0].service_type,
                                                 f_SSM_UPNP_TEST_clt_handle,
                                                 f_test_subscribed_service_info[0].service_handle,
                                                 NULL);

    /*Give time to shut down the UPnP library before continuing with the test case */
    SSM_UPNP_TEST_DBG_INFO(("Sleeping..."));
    sleep(10U);
    SSM_UPNP_TEST_DBG_INFO(("Sleeping, done"));

    /*Reset all conditions and clean up for the next test case */
    f_SSM_UPNP_TEST_type = TEST_NOT_PRESENT;
    SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_STOP_MID_ACTION_TEST);
    /* do not check the memory... we already destroyed the memory pool */
    SSM_UPNP_TEST_Client_CleanUp();
    f_checks_off = false;
    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}


/*test the client behaviour when stopping the upnp stack*/
void SSM_UPNP_TEST_Client_Stop_Mid_Async_action(void)
{

  SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_Stop_Mid_Async_action"));
    SSM_UPNP_TEST_Client_Stop_Mid_Async_action_withCB();
    SSM_UPNP_TEST_Client_Stop_Mid_Async_action_noCB();
    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

void SSM_UPNP_TEST_Alive_Tests(void)
{
    SYSTEM_STATUS status;
    SSM_UPNP_ListenerHdl upnp_listener_hdl[SSM_UPNP_TEST_LISTENER_MAX];

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Alive_Tests"));

    SSM_UPNP_TEST_MSearch_Sem_Init();

    /*Create/destroy client test*/
    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Set network address for UPNP interface*/
    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Set MAC address*/
    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Register listener with SSM to receive UPnP start/stop event*/
    status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Register listener with SSM to receive Enable/Disable event */
    status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
            &upnp_listener_hdl[0],
            SSM_UPNP_TEST_Status_callback,
            SSM_UPNP_TEST_LISTENER_TAG_1);

    SSM_UPNP_TEST_DBG_INFO(("Create Client"));

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("UPnP Enabled"));

    /* Setup two moniter services, one persistant, one not */
    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_FusionGatewayNotCalled_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             false);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice2",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Wait MSearch response"));
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Send Timeout to end search"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_DBG_INFO(("Send Alive"));
    SSM_UPNP_TEST_Alive_send();

    SSM_UPNP_TEST_DBG_INFO(("Wait for callback"));
    f_num_monitor_services = 1U;
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_NUM_MONITOR_SERVICES);
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_NUM_MONITOR_SERVICES);

    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    SSM_UPNP_TEST_DBG_INFO(("Kill em all"));

    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Test event count"));
    SSM_UPNP_TEST_wait_expected_event_count();

    SSM_UPNP_TEST_upnp_ResetFlags();

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/**
 * @brief SSM UPNP Device interface test: Enable device although it is not ready yet
 **/
void SSM_UPNP_TEST_Device_NotReady(void)
{
    SYSTEM_STATUS status;
    SSM_UPNP_ServiceHdl service_handle;

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Device_NotReady"));

    /* Test error handling when UPNP has not been initialized */
    status = SSM_UPNP_Device_Enable(0U, 0);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Device_Disable(0U);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Device_CreateService( 0U, "sampleservice.xml", "sampleservice1",
                                            1U, &service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);
    CU_ASSERT_EQUAL(service_handle, SSM_UPNP_SERVICE_HDL_INVALID);

    status = SSM_UPNP_Device_DestroyService(0U);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_Device_SetUp();

    /* Test error with invalid params */
    status = SSM_UPNP_Device_Enable(0U, 0);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Device_Disable(0U);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    /*Enable UPNP device but it is not ready to be advertised*/
    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            "sampleservice.xml",
                                            "sampleservice1",
                                            1U,
                                            &service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);


    status = SSM_UPNP_Device_ServiceAction_AddAsyncCallback(service_handle,
                                                           "PowerOn",
                                                           SSM_UPNP_TEST_Device_Action_Async_Poweron);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Enable device */
    status = SSM_UPNP_Device_Enable(g_SSM_UPNP_TEST_dev_handle, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    /*Add async action callback when device is enabled*/
    status = SSM_UPNP_Device_ServiceAction_AddAsyncCallback(service_handle,
                                                           "PowerOn",
                                                           SSM_UPNP_TEST_Device_Action_Async_Poweron);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Destroy device while it is enabled"));

    /*Destory device while device is enabled*/
    status = SSM_UPNP_Device_Destroy(g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    /*Disable device*/
    status = SSM_UPNP_Device_Disable(g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Disable UPnP lib*/
    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

    /*Destroy service*/
    status = SSM_UPNP_Device_DestroyService(service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Stop();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_STOP_UPNP);

    status = SSM_UPNP_UnRegisterUPnPListener(f_test_scm_upnp_startstop_hdl);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    f_SSM_UPNP_TEST_start_stop_cb_flag = false;

    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Test event count"));
    SSM_UPNP_TEST_wait_expected_event_count();

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/**
 * @brief SSM UPNP Device interface test: Network loss and resume
 **/
void SSM_UPNP_TEST_Device_NetworkLoss(void)
{
    SYSTEM_STATUS status;
    SSM_UPNP_ServiceHdl service_handle;

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Device_NetworkLoss"));

    SSM_UPNP_TEST_Device_SetUp();

    /*Create a service on the sample UPNP device*/
    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            "sampleservice.xml",
                                            "sampleservice1",
                                            1U,
                                            &service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_ServiceAction_AddAsyncCallback(service_handle,
                                                           "PowerOn",
                                                           SSM_UPNP_TEST_Device_Action_Async_Poweron);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);


    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Device_Enable(g_SSM_UPNP_TEST_dev_handle, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Network loss"));

    /*Network loss*/
    status = SSM_UPNP_Stop();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_STOP_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("Network resuming"));

    /*Set network address*/
    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Start UPNP*/
    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    /*Enable device by SCM*/
    status = SSM_UPNP_Device_Enable(g_SSM_UPNP_TEST_dev_handle, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

    /*Disable device*/
    status = SSM_UPNP_Device_Disable(g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_Device_CleanUp(service_handle);

    SSM_UPNP_TEST_DBG_INFO(("Test event count"));
    SSM_UPNP_TEST_wait_expected_event_count();

    (void)sem_destroy(&g_upnp_start_sem);
    (void)sem_destroy(&g_upnp_enable_sem);
    SSM_UPNP_TEST_DBG_FN_EXIT(0);

}

/**
 * @brief SSM UPNP Device interface test: Multiple services test
 **/
void SSM_UPNP_TEST_Device_MultiServices(void)
{
    SYSTEM_STATUS status;
    SSM_UPNP_ServiceHdl service_handle, sampleservice2_handle, invalid_service;
    uint32_t mem_left_1, mem_left_2;

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Device_MultiServices"));

    SSM_UPNP_TEST_Device_SetUp();

    /*Create a faulty service on the sample UPNP device, service type == NULL*/
    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            "sampleservice.xml",
                                            NULL,
                                            1U,
                                            &service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    /*Create a faulty service on the sample UPNP device, xml file == NULL*/
    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            NULL,
                                            "bla",
                                            1U,
                                            &service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    /*Create a faulty service on the sample UPNP device, no service type*/
    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            "sampleservice.xml",
                                            "",
                                            1U,
                                            &service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);


    /*Create a faulty service on the sample UPNP device, version is 0*/
    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            "sampleservice.xml",
                                            "bla",
                                            0U,
                                            &service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    /*Create a faulty service on the sample UPNP device, xml file empty*/
    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            "",
                                            "bla",
                                            1U,
                                            &service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    /*Create a service on the sample UPNP device*/
    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            "sampleservice.xml",
                                            "sampleservice1",
                                            1U,
                                            &service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    mem_left_1 = SSM_UPNP_TEST_GetUpnPMemorySize();

    SSM_UPNP_TEST_DBG_INFO(("Create sampleservice2"));

    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            "sampleservice.xml",
                                            "sampleservice2",
                                            1U,
                                            &sampleservice2_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Service creation failure test"));

    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            NULL,
                                            NULL,
                                            1U,
                                            NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            "sampleservice.xml",
                                            NULL,
                                            1U,
                                            NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            "sampleservice.xml",
                                            "sampleservice2",
                                            1U,
                                            NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_DBG_INFO(("invalid service description XML: case1"));

    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            "invalid_sampleservice.xml",
                                            "invalid_service",
                                            1U,
                                            &invalid_service);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_DBG_INFO(("invalid service description XML: case2"));

    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            "invalid_sampleservice2.xml",
                                            "invalid_service",
                                            1U,
                                            &invalid_service);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_DBG_INFO(("invalid service description XML: case3"));

    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            "invalid_sampleservice3.xml",
                                            "invalid_service",
                                            1U,
                                            &invalid_service);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Device_DestroyService(sampleservice2_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Stop();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    sleep(2U);

    mem_left_2 = SSM_UPNP_TEST_GetUpnPMemorySize();

    /* Check that allocations for sampleservice2 have been freed*/
    CU_ASSERT_EQUAL(SSM_Test_MemDiff(mem_left_1, mem_left_2),0);

    status = SSM_UPNP_Term();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_ResetFlags();
    (void)sem_destroy(&g_upnp_start_sem);

    SSM_UPNP_TEST_DBG_INFO(("Test event count"));
    SSM_UPNP_TEST_wait_expected_event_count();

    SSM_UPNP_TEST_DBG_FN_EXIT(0);

}

/**
 * @brief SSM UPNP Device interface test: Device sharing test
 **/
void SSM_UPNP_TEST_Device_Sharing(void)
{
    SYSTEM_STATUS status;
    SSM_UPNP_ServiceHdl service_handle_1, service_handle_2, service_handle_3;
    uint32_t mem_left_1, mem_left_2;
    SSM_UPNP_ListenerHdl upnp_listener_hdl[SSM_UPNP_TEST_LISTENER_MAX];
    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Device_Sharing"));

    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_RootDevice_SetProperty();

    SSM_UPNP_TEST_DBG_INFO(("Case1: Enable device2 while device1 is disabled"));

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_UPNP_START_STOP_CALLBACK);

    /*Register listener with SSM to receive Enable/Disable event */
    status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
            &upnp_listener_hdl[0],
            SSM_UPNP_TEST_Status_callback,
            SSM_UPNP_TEST_LISTENER_TAG_1);

    SSM_UPNP_TEST_DBG_INFO(("Create device1"));

    /*Create SSM UPNP device1*/
    status = SSM_UPNP_Device_Create(&f_SSM_UPNP_TEST_dev_sharing_hdl[0]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Create sampleservice1 on device1"));

    /*Create sampleservice11 on device1*/
    status = SSM_UPNP_Device_CreateService( f_SSM_UPNP_TEST_dev_sharing_hdl[0],
                                            "sampleservice.xml",
                                            "sampleservice1",
                                            1U,
                                            &service_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_ServiceAction_AddAsyncCallback(service_handle_1,
                                                           "PowerOn",
                                                           SSM_UPNP_TEST_Device_Action_Async_Poweron);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    mem_left_1 = SSM_UPNP_TEST_GetUpnPMemorySize();

    SSM_UPNP_TEST_DBG_INFO(("Enable device1"));

    status =SSM_UPNP_Device_Enable(f_SSM_UPNP_TEST_dev_sharing_hdl[0], g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Disable device1"));

    status =SSM_UPNP_Device_Disable(f_SSM_UPNP_TEST_dev_sharing_hdl[0]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    mem_left_2 = SSM_UPNP_TEST_GetUpnPMemorySize();

    /* Check that allocations for sampleservice2 have been freed*/
    CU_ASSERT_EQUAL(SSM_Test_MemDiff(mem_left_1, mem_left_2),0);

    /*Create SSM UPNP device2*/
    SSM_UPNP_TEST_DBG_INFO(("Create device2"));

    status = SSM_UPNP_Device_Create(&f_SSM_UPNP_TEST_dev_sharing_hdl[1]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Create sampleservice21 on device1*/
    SSM_UPNP_TEST_DBG_INFO(("Create sampleservice2 on device2"));

    status = SSM_UPNP_Device_CreateService( f_SSM_UPNP_TEST_dev_sharing_hdl[1],
                                            "sampleservice.xml",
                                            "sampleservice2",
                                            1U,
                                            &service_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Enable device2"));

    mem_left_1 = SSM_UPNP_TEST_GetUpnPMemorySize();

    status =SSM_UPNP_Device_Enable(f_SSM_UPNP_TEST_dev_sharing_hdl[1], g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status =SSM_UPNP_Device_Disable(f_SSM_UPNP_TEST_dev_sharing_hdl[1]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    mem_left_2 = SSM_UPNP_TEST_GetUpnPMemorySize();

    CU_ASSERT_EQUAL(SSM_Test_MemDiff(mem_left_1, mem_left_2),0);

    SSM_UPNP_TEST_DBG_INFO(("Destroy sampleservice11 on device1"));

    status = SSM_UPNP_Device_DestroyService(service_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_DestroyService(service_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Case1 finished"));

    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Case2: Create device2 while device1 is enabled"));

    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_RootDevice_SetProperty();

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Device_Create(&f_SSM_UPNP_TEST_dev_sharing_hdl[0]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Create sampleservice11 on device1*/
    SSM_UPNP_TEST_DBG_INFO(("Create sampleservice11 on device1 %d",f_SSM_UPNP_TEST_dev_sharing_hdl[0]));

    status = SSM_UPNP_Device_CreateService( f_SSM_UPNP_TEST_dev_sharing_hdl[0],
                                            "scm_cds.xml",
                                            "sampleservice1",
                                            1U,
                                            &service_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status =SSM_UPNP_Device_Enable(f_SSM_UPNP_TEST_dev_sharing_hdl[0], g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_Create(&f_SSM_UPNP_TEST_dev_sharing_hdl[1]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Create sampleservice21 on device2*/
    SSM_UPNP_TEST_DBG_INFO(("Create sampleservice21 on device2 %d",f_SSM_UPNP_TEST_dev_sharing_hdl[1]));

    status = SSM_UPNP_Device_CreateService( f_SSM_UPNP_TEST_dev_sharing_hdl[1],
                                            "sampleservice.xml",
                                            "sampleservice2",
                                            1U,
                                            &service_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Create sampleservice22 on device2 again*/
    SSM_UPNP_TEST_DBG_INFO(("Create sampleservice22 on device2"));

    status = SSM_UPNP_Device_CreateService( f_SSM_UPNP_TEST_dev_sharing_hdl[1],
                                            "sampleservice.xml",
                                            "sampleservice2",
                                            2U,
                                            &service_handle_3);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_DBG_INFO(("Enable device2"));

    status =SSM_UPNP_Device_Enable(f_SSM_UPNP_TEST_dev_sharing_hdl[1], g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Disable device1"));

    status =SSM_UPNP_Device_Disable(f_SSM_UPNP_TEST_dev_sharing_hdl[0]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Destroy device1 %d",f_SSM_UPNP_TEST_dev_sharing_hdl[0]));
    status = SSM_UPNP_Device_Destroy(f_SSM_UPNP_TEST_dev_sharing_hdl[0]);

    SSM_UPNP_TEST_DBG_INFO(("Destroy sampleservice22 on device2 while device2 is enabled"));

    status = SSM_UPNP_Device_DestroyService(service_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status =SSM_UPNP_Device_Disable(f_SSM_UPNP_TEST_dev_sharing_hdl[1]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    (void)sleep(2U);

    status = SSM_UPNP_Device_DestroyService(service_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Destroy device2 %d",f_SSM_UPNP_TEST_dev_sharing_hdl[1]));
    status = SSM_UPNP_Device_Destroy(f_SSM_UPNP_TEST_dev_sharing_hdl[1]);
    /* CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK); */
    /* This shouldn't be an error - to be investigated */

    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_DBG_INFO(("Case2 finished"));

    SSM_UPNP_TEST_DBG_INFO(("Case3: async action invacation"));

    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_RootDevice_SetProperty();

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    sleep(5U);

    status = SSM_UPNP_Device_Create(&f_SSM_UPNP_TEST_dev_sharing_hdl[0]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_CreateService( f_SSM_UPNP_TEST_dev_sharing_hdl[0],
                                            "sampleservice.xml",
                                            "sampleservice1",
                                            1U,
                                            &service_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    (void)sem_init(&f_ssm_upnp_async_sem, (int32_t)0, 0U);
    status = SSM_UPNP_Device_ServiceAction_AddAsyncCallback(service_handle_1,
                                                           "PowerOn",
                                                           SSM_UPNP_TEST_Device_Action_Async_Poweron);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_Create(&f_SSM_UPNP_TEST_dev_sharing_hdl[1]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Create sampleservice21 on device2*/
    SSM_UPNP_TEST_DBG_INFO(("Create sampleservice21 on device1"));

    status = SSM_UPNP_Device_CreateService( f_SSM_UPNP_TEST_dev_sharing_hdl[1],
                                            "scm_cds.xml",
                                            "sampleservice2",
                                            1U,
                                            &service_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status =SSM_UPNP_Device_Enable(f_SSM_UPNP_TEST_dev_sharing_hdl[0], g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status =SSM_UPNP_Device_Enable(f_SSM_UPNP_TEST_dev_sharing_hdl[1], g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Async action request"));

    g_SSM_UPNP_TEST_device_udn = (char *)g_test_root_device_udn[1];
    /*Action invoke*/
    (void)SSM_UPNP_TEST_Device_Action_Invoke(SSM_UPNP_TEST_DEVICE_ACTION_POWER_ON);
    (void)sem_wait(&f_ssm_upnp_async_sem);
    (void)sem_destroy(&f_ssm_upnp_async_sem);

    status = SSM_UPNP_Term();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_ResetFlags();
    SSM_UPNP_TEST_DBG_INFO(("Case3 finished"));

    SSM_UPNP_TEST_DBG_INFO(("Case4 starting: Mock SPM calls"));

    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_UPNP_START_STOP_CALLBACK);

    /*Register listener with SSM to receive Enable/Disable event */
    status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
            &upnp_listener_hdl[0],
            SSM_UPNP_TEST_Status_callback,
            SSM_UPNP_TEST_LISTENER_TAG_1);

    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_RootDevice_SetProperty();

    status = SSM_UPNP_Device_Create(&f_SSM_UPNP_TEST_dev_sharing_hdl[0]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_CreateService( f_SSM_UPNP_TEST_dev_sharing_hdl[0],
                                            "sampleservice.xml",
                                            "sampleservice1",
                                            1U,
                                            &service_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Enable device1 while upnp is not initialised"));

    status =SSM_UPNP_Device_Enable(f_SSM_UPNP_TEST_dev_sharing_hdl[0], g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Start upnp lib"));

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Device_Create(&f_SSM_UPNP_TEST_dev_sharing_hdl[1]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Create sampleservice21 on device2*/
    SSM_UPNP_TEST_DBG_INFO(("Create sampleservice21 on device1"));

    status = SSM_UPNP_Device_CreateService( f_SSM_UPNP_TEST_dev_sharing_hdl[1],
                                            "scm_cds.xml",
                                            "sampleservice2",
                                            1U,
                                            &service_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Enable device2, upnp is running"));

    status =SSM_UPNP_Device_Enable(f_SSM_UPNP_TEST_dev_sharing_hdl[1], g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("SPM enable device"));

    status =SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("Case 4 finished"));

    SSM_UPNP_TEST_DBG_INFO(("Case 5 starting: Mock SPM, SCM, VRM calls"));

    status =SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

    status =SSM_UPNP_Device_Disable(f_SSM_UPNP_TEST_dev_sharing_hdl[1]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("VRM enables device2"));

    status =SSM_UPNP_Device_Enable(f_SSM_UPNP_TEST_dev_sharing_hdl[1], g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("SPM enable devices"));

    status =SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("SCM disable device1"));

    status =SSM_UPNP_Device_Disable(f_SSM_UPNP_TEST_dev_sharing_hdl[0]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status =SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("SPM enable devices again"));

    status =SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("Case 5 finished"));

    SSM_UPNP_TEST_DBG_INFO(("Case 6 starting: Mock SPM, SCM, VRM calls while upnp is not initialised"));

    status =SSM_UPNP_Stop();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_STOP_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("case6: VRM disable device2"));

    status =SSM_UPNP_Device_Disable(f_SSM_UPNP_TEST_dev_sharing_hdl[1]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("case6: SCM enable device1"));

    status =SSM_UPNP_Device_Enable(f_SSM_UPNP_TEST_dev_sharing_hdl[0], g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("case6: SCM disable device1"));

    status =SSM_UPNP_Device_Disable(f_SSM_UPNP_TEST_dev_sharing_hdl[0]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("case6: SPM start up upnp"));

    status =SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("case6: VRM enable device2"));

    status =SSM_UPNP_Device_Enable(f_SSM_UPNP_TEST_dev_sharing_hdl[1], g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("case6: upnp lib stopped"));

    status =SSM_UPNP_Stop();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_STOP_UPNP);

    status =SSM_UPNP_Device_Disable(f_SSM_UPNP_TEST_dev_sharing_hdl[1]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Disable devices when upnp is not initialised*/
    status =SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status =SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status =SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status =SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    status =SSM_UPNP_Device_Enable(f_SSM_UPNP_TEST_dev_sharing_hdl[1], g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status =SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

    status = SSM_UPNP_Term();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_ResetFlags();

    (void)sem_destroy(&g_upnp_start_sem);
    (void)sem_destroy(&g_upnp_enable_sem);
    SSM_UPNP_TEST_DBG_INFO(("case6 finished"));

    SSM_UPNP_TEST_DBG_INFO(("Test event count"));
    SSM_UPNP_TEST_wait_expected_event_count();

    SSM_UPNP_TEST_DBG_FN_EXIT(0);

}

/**
 * @brief SSM UPNP Device interface test: Multiple UPnP root device
 **/
void SSM_UPNP_TEST_Device_MultiRootDevice(void)
{
    SYSTEM_STATUS status;
    SSM_UPNP_DeviceHdl device_handle_1, device_handle_2, device_handle_3, device_handle_4;
    SSM_UPNP_ServiceHdl d1_service1, d2_service1, d3_service1, d3_service2, invalid_service, d4_service1;
    SSM_UPNP_ListenerHdl upnp_listener_hdl[SSM_UPNP_TEST_LISTENER_MAX];
    char device_uuid[SSM_UPNP_TEST_DEVICE_UDN_SIZE] = "";

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Device_MultiRootDevice"));

    (void)sem_init(&g_upnp_start_sem, 0, 0U);
    (void)sem_init(&g_upnp_enable_sem, 0, 0U);
    status = SSM_UPNP_Init();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /* Tests for the SSM_UPNP_Device_GetDeviceUDN function, device not yet initialised */
    status = SSM_UPNP_Device_GetDeviceUDN( "MediaRenderer", device_uuid );
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_RootDevice_SetProperty();

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_UPNP_START_STOP_CALLBACK);

    /*Register listener with SSM to receive Enable/Disable event */
    status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
            &upnp_listener_hdl[0],
            SSM_UPNP_TEST_Status_callback,
            SSM_UPNP_TEST_LISTENER_TAG_1);

    /*Create device1 on Media Renderer root device*/
    SSM_UPNP_TEST_DBG_INFO(("Create Media Renderer root device"));
    status = SSM_UPNP_Device_CreateEx(SSM_UPNP_DeviceType_MediaRenderer, &device_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_CreateService( device_handle_1,
                                            "sampleservice.xml",
                                            "sampleservice1",
                                            1U,
                                            &d1_service1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Create same service type on Media Renderer device*/
    status = SSM_UPNP_Device_CreateService( device_handle_1,
                                            "sampleservice.xml",
                                            "sampleservice1",
                                            1U,
                                            &invalid_service);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    (void)sem_init(&f_ssm_upnp_async_sem, (int32_t)0, 0U);
    status = SSM_UPNP_Device_ServiceAction_AddAsyncCallback(d1_service1,
                                                            "PowerOn",
                                                            SSM_UPNP_TEST_Device_Action_Async_Poweron);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Create Media Server root device"));
    /*Create device2 on Media Server device*/
    status = SSM_UPNP_Device_CreateEx(SSM_UPNP_DeviceType_MediaServer, &device_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_CreateService( device_handle_2,
                                            "sampleservice.xml",
                                            "sampleservice1",
                                            1U,
                                            &d2_service1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Create same service type on Media Server device*/
    status = SSM_UPNP_Device_CreateService( device_handle_2,
                                            "sampleservice.xml",
                                            "sampleservice1",
                                            1U,
                                            &invalid_service);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Device_ServiceAction_AddAsyncCallback(d2_service1,
                                                            "PowerOn",
                                                            SSM_UPNP_TEST_Device_Action_Async_Poweron);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Enable device1 on Media Renderer device*/
    SSM_UPNP_TEST_DBG_INFO(("Enable Media Renderer device"));
    status = SSM_UPNP_Device_Enable(device_handle_1, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Enable device2 on Media Server device*/
    SSM_UPNP_TEST_DBG_INFO(("Enable Media Server device"));
    status = SSM_UPNP_Device_Enable(device_handle_2, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /* Tests for the SSM_UPNP_Device_GetDeviceUDN function */
    status = SSM_UPNP_Device_GetDeviceUDN( "MediaRenderer", device_uuid );
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_DBG_INFO(("device_type = '%s' device_uuid = '%s'", "MediaRenderer", device_uuid));

    status = SSM_UPNP_Device_GetDeviceUDN( "MediaServer", device_uuid );
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_DBG_INFO(("device_type = '%s' device_uuid = '%s'", "MediaServer", device_uuid));

    status = SSM_UPNP_Device_GetDeviceUDN( "Undefined_DeviceType", device_uuid );
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    /*Invoke action on sampleservice1 on Media Renderer device*/
    g_SSM_UPNP_TEST_device_udn = (char *)g_test_root_device_udn[0];
    (void)SSM_UPNP_TEST_Device_Action_Invoke(SSM_UPNP_TEST_DEVICE_ACTION_POWER_ON);
    (void)sem_wait(&f_ssm_upnp_async_sem);

    /*Disable device1 on Media Renderer device*/
    SSM_UPNP_TEST_DBG_INFO(("Disable Media Renderer device"));
    status = SSM_UPNP_Device_Disable(device_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Device3 shares Media Renderer root device with device1*/
    SSM_UPNP_TEST_DBG_INFO(("Create second virtual device on Media Renderer device"));

    /*Create device3 on Media Renderer root device*/
    status = SSM_UPNP_Device_CreateEx(SSM_UPNP_DeviceType_MediaRenderer, &device_handle_3);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_CreateService( device_handle_3,
                                            "sampleservice.xml",
                                            "sampleservice1",
                                            2U,
                                            &d3_service1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    /*Create RenderingControl service on Media Renderer device*/
    status = SSM_UPNP_Device_CreateService( device_handle_3,
                                            "sampleservice.xml",
                                            "RenderingControl",
                                            2U,
                                            &d3_service2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Enable virtual device %d on Media Renderer device", device_handle_3));

    /*Enable device3 on Media Renderer root device*/
    status = SSM_UPNP_Device_Enable(device_handle_3, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Enable all available UPnP root devices"));
    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("Enable virtual device %d on Media Renderer device", device_handle_1));
    status = SSM_UPNP_Device_Enable(device_handle_1, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Create Remote UI Server*/
    SSM_UPNP_TEST_DBG_INFO(("Create Remote UI Server"));
    status = SSM_UPNP_Device_CreateEx(SSM_UPNP_DeviceType_RemoteUIServer, &device_handle_4);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_CreateService( device_handle_4,
                                            "rui_cds.xml",
                                            "RemoteUI",
                                            1U,
                                            &d4_service1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Enable Remote UI Server"));
    status = SSM_UPNP_Device_Enable(device_handle_4, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_Disable(device_handle_4);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_DestroyService(d4_service1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_Destroy(device_handle_4);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);


    /*Destroy sampleservice1 on device3 while enbaled*/
    status = SSM_UPNP_Device_DestroyService(d3_service2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Device_Disable(device_handle_3);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_DestroyService(d3_service2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_Destroy(device_handle_3);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Disable all UPnP root devices"));
    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

    /*Enable available devices, i.e.device2 on Media Server device and device1 on Media Renderer device*/
    SSM_UPNP_TEST_DBG_INFO(("Enable all available devices"));
    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    /*Enable device1 on Media server device*/
    status = SSM_UPNP_Device_Enable(device_handle_1, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Disable all root devices*/
    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

    /*Enable all root devices*/
    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    /*Invoke action on sampleservice1 on Media Server device*/
    g_SSM_UPNP_TEST_device_udn = (char *)g_test_root_device_udn[1];
    (void)SSM_UPNP_TEST_Device_Action_Invoke(SSM_UPNP_TEST_DEVICE_ACTION_POWER_ON);
    (void)sem_wait(&f_ssm_upnp_async_sem);
    (void)sem_destroy(&f_ssm_upnp_async_sem);

    /*Subscribe sampleservice1 on Media Server device*/
    SSM_UPNP_TEST_Device_Eventing();

    /*Subscribe sampleservice1 on Media Renderer device*/
    g_SSM_UPNP_TEST_device_udn = (char *)g_test_root_device_udn[0];
    SSM_UPNP_TEST_Device_Eventing();

    status = SSM_UPNP_Device_Destroy(device_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Term();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_ResetFlags();

    /*Reset flags*/
    g_SSM_UPNP_TEST_device_udn = (char *)g_test_root_device_udn[1];
    (void)sem_destroy(&g_upnp_enable_sem);
    (void)sem_destroy(&g_upnp_start_sem);

    SSM_UPNP_TEST_DBG_INFO(("Test event count"));
    SSM_UPNP_TEST_wait_expected_event_count();

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}


/*Depend on @SSM_UPNP_TEST_Client_Interface*/
SYSTEM_STATUS SSM_UPNP_TEST_Client_Action_Invoke( const char *action_name,
                                                  char *service_type,
                                                  SSM_UPNP_ClientHdl client_handle,
                                                  SSM_UPNP_ServiceHdl service_handle,
                                                  SSM_UPNP_Client_Action_cb callback)
{
    SYSTEM_STATUS status;
    SYSTEMUTIL_XML_Document_t action_request;
    uint8_t *p;
    SYSTEMUTIL_XML_Element_t child_element;
    char action_name_node[SSM_UPNP_TEST_DEVICE_ACTION_NAME_MAXLEN+2U];

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_Action_Invoke"));

    f_cb_error_code = UPNP_E_INTERNAL_ERROR; /* any number not returned by our test */
    if (SYSTEMUTIL_XML_Document_createDocument(&action_request, g_SSM_UPNP_TEST_ctx) == SYSTEMUTIL_STATUS_OK)
    {
        (void)snprintf(action_name_node, SSM_UPNP_TEST_DEVICE_ACTION_NAME_MAXLEN+2U, "u:%s", action_name);
         if (SSM_UPNP_TEST_XML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) action_request,
                                                   &child_element,
                                                   (const uint8_t*)action_name_node,
                                                   "http://www.w3.org/2000/xmlns/",
                                                   (const uint8_t*)"xmlns:u",
                                                   (const uint8_t*)service_type) == SSM_UPNP_STATUS_OK)
         {
             p = SYSTEMUTIL_XML_DocumenttoString(action_request, g_SSM_UPNP_TEST_ctx);
             if (p != NULL)
             {
                 SSM_UPNP_TEST_PRINTF(("action request xml is %s\n", p));
                 SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);
                 p = NULL;
             }
         }
    }

    p = SYSTEMUTIL_XML_DocumenttoString(action_request, g_SSM_UPNP_TEST_ctx);
    if (p != NULL)
    {
        SSM_UPNP_TEST_PRINTF(("action_request been created is %s\n", p));
        SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);
        p = NULL;
    }

    /*Send action request*/
    status = SSM_UPNP_Client_InvokeAction(client_handle,
                                          service_handle,
                                          100U,
                                          action_name,
                                          action_request,
                                          callback);

    service_type = service_type;

    SSM_UPNP_TEST_DBG_INFO(("Test event count"));
    SSM_UPNP_TEST_wait_expected_event_count();

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
    return status;
}

static void SSM_UPNP_TEST_Client_Interface_Errors(void)
{
    SYSTEM_STATUS status;

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_Interface_Errors"));

    status = SSM_UPNP_Client_Enable(0U);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_Test_ClientRescanServices(0U);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_Test_Client_MonitorServices(0U, NULL, NULL, 0U, NULL, false);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Client_DiscardService(0U, 0U);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Client_SubscribeServiceEvents(0U, 0U, 0U, NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Client_UnSubscribeServiceEvents(0U, 0U);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Client_Disable(0U);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Client_Destroy(0U);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Client_InvokeAction(0U, 0U, 0U, "action_name", NULL, NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Client_Create(NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Client_GetLastUpnpException(0U,NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_DBG_INFO(("Test event count"));
    SSM_UPNP_TEST_wait_expected_event_count();

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
}

void SSM_UPNP_TEST_Client_Interface_Failure(void)
{
    SYSTEM_STATUS status;
    uint32_t mem_left_1, mem_left_2;
    char ip_address[SSM_UPNP_TEST_NETWORK_IP_ADDR_LEN] = "";
    SYSTEM_EXCEPTION_Type the_exception = SYSTEM_EXCEPTION_TYPE_UNDEF;
    SSM_UPNP_ListenerHdl upnp_listener_hdl[SSM_UPNP_TEST_LISTENER_MAX];

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_Interface_Failure"));

    /*Failure test*/
    SSM_UPNP_TEST_DBG_INFO(("Failure case tests starting..."));

    /* Check error cases before initialising */
    SSM_UPNP_TEST_Client_Interface_Errors();

    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Register listener with SSM to receive UPnP start/stop event*/
    status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Register listener with SSM to receive Enable/Disable event */
    status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
            &upnp_listener_hdl[0],
            SSM_UPNP_TEST_Status_callback,
            SSM_UPNP_TEST_LISTENER_TAG_1);

    /* Check error cases after initialising */
    SSM_UPNP_TEST_Client_Interface_Errors();

    /*Set network address for UPNP interface*/
    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Set MAC address*/
    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Monitor sampleservice1 on MediaServer, version 2"));

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Error case: Super-set of service list is already being monitored*/
    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             NULL,
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             NULL,
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             NULL,
                                             2U,
                                             NULL,
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    (void)sleep(5U);

    mem_left_1 = SSM_UPNP_TEST_GetUpnPMemorySize();
    SSM_UPNP_TEST_DBG_INFO(("mem_left_1:%d", mem_left_1));

    /*Pass invalid device description doc*/
    SSM_UPNP_TEST_DBG_INFO(("Invalid device on the network"));
    SSM_UPNP_TEST_SetDeviceDescInvalidTest(true);
    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_Client_MSearchResponse_send();

    /*Wait MSearch timeout*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_SetDeviceDescInvalidTest(false);

    mem_left_2 = SSM_UPNP_TEST_GetUpnPMemorySize();
    SSM_UPNP_TEST_DBG_INFO(("mem_left_1:%d mem_left_2:%d diff: %d", mem_left_1, mem_left_2, mem_left_1 - mem_left_2));

    /*Memory check for failure case handling*/
    CU_ASSERT_EQUAL(SSM_Test_MemDiff(mem_left_1, mem_left_2),0);

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    SSM_UPNP_TEST_DBG_INFO(("Device description XML downloading failure case"));

    SSM_UPNP_TEST_SetMockUPnPFailureTest(true);
    SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_DOWNLOAD_FAIL);
    status = SSM_Test_ClientRescanServices(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_Client_MSearchResponse_send();

    /*Wait MSearch timeout*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();
    SSM_UPNP_TEST_SetMockUPnPFailureTest(false);
    SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_DOWNLOAD_FAIL);

    mem_left_2 = SSM_UPNP_TEST_GetUpnPMemorySize();
    SSM_UPNP_TEST_DBG_INFO(("mem_left_1:%d mem_left_2:%d diff: %d", mem_left_1, mem_left_2, mem_left_1 - mem_left_2));

    /*Memory check for failure case handling*/
    CU_ASSERT_EQUAL(SSM_Test_MemDiff(mem_left_1, mem_left_2),0);

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    SSM_UPNP_TEST_DBG_INFO(("Service description XML downloading failure case"));

    SSM_UPNP_TEST_SetServiceDescDownloadFailureTest(true);
    status = SSM_Test_ClientRescanServices(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_Client_MSearchResponse_send();

    /*Wait MSearch timeout*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_SetServiceDescDownloadFailureTest(false);

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    mem_left_2 = SSM_UPNP_TEST_GetUpnPMemorySize();
    SSM_UPNP_TEST_DBG_INFO(("mem_left_1:%d mem_left_2:%d diff: %d", mem_left_1, mem_left_2, mem_left_1 - mem_left_2));

    /*Memory check for failure case handling*/
    CU_ASSERT_EQUAL(SSM_Test_MemDiff(mem_left_1, mem_left_2),0);

    /*Rescan service*/
    status = SSM_Test_ClientRescanServices(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
     f_num_monitor_services = 1U;

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_RESCAN);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    SSM_UPNP_TEST_DBG_INFO(("Retrieve service IP failure test"));

    /*Service IP retrieval failure tests*/
    status = SSM_UPNP_Client_GetServiceIp( f_SSM_UPNP_TEST_clt_handle,
                                           100U,
                                           ip_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Client_GetServiceIp( 100U,
                                           f_test_subscribed_service_info[0].service_handle,
                                           ip_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_DBG_INFO(("Retrieve device description document failure test"));

    SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_DEVICE_DOWNLOAD_FAIL_CB);
    status = SSM_UPNP_Client_GetDeviceDesc(f_SSM_UPNP_TEST_clt_handle,
                                           f_test_subscribed_service_info[0].service_handle,
                                           g_SSM_UPNP_TEST_ctx,
                                           200U,
                                           SSM_UPNP_TEST_Client_GetDeviceDesc_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SEM_WAIT_IF_OK(&f_test_getInfo_sem)

    /*UPnP async download request failure test*/
    SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_DOWNLOAD_FAIL);
    status = SSM_UPNP_Client_GetDeviceDesc(f_SSM_UPNP_TEST_clt_handle,
                                           f_test_subscribed_service_info[0].service_handle,
                                           g_SSM_UPNP_TEST_ctx,
                                           200U,
                                           SSM_UPNP_TEST_Client_GetDeviceDesc_cb);
    /* API returns OK in this case although a call to UPNP has failed. */
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_DOWNLOAD_FAIL);

    /*Retrieve device description document with invalid parameters tests*/
    status = SSM_UPNP_Client_GetDeviceDesc(f_SSM_UPNP_TEST_clt_handle,
                                           f_test_subscribed_service_info[0].service_handle,
                                           g_SSM_UPNP_TEST_ctx,
                                           200U,
                                           NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Client_GetDeviceDesc(SSM_UPNP_CLIENT_HANDLE_INVALID,
                                           SSM_UPNP_SERVICE_HDL_INVALID,
                                           NULL,
                                           0U,
                                           SSM_UPNP_TEST_Client_GetDeviceDesc_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Client_GetDeviceDesc(f_SSM_UPNP_TEST_clt_handle,
                                           200U,
                                           g_SSM_UPNP_TEST_ctx,
                                           0U,
                                           SSM_UPNP_TEST_Client_GetDeviceDesc_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Client_GetDeviceDesc(200U,
                                           f_test_subscribed_service_info[0].service_handle,
                                           g_SSM_UPNP_TEST_ctx,
                                           0U,
                                           SSM_UPNP_TEST_Client_GetDeviceDesc_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Client_GetDeviceDesc(200U,
                                           f_test_subscribed_service_info[0].service_handle,
                                           NULL,
                                           0U,
                                           SSM_UPNP_TEST_Client_GetDeviceDesc_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_DBG_INFO(("Retrieve service description document failure test"));
    status = SSM_UPNP_Client_GetServiceDesc(f_SSM_UPNP_TEST_clt_handle,
                                            f_test_subscribed_service_info[0].service_handle,
                                            g_SSM_UPNP_TEST_ctx,
                                            256U,
                                            SSM_UPNP_TEST_Client_GetServiceDesc_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SEM_WAIT_IF_OK(&f_test_getInfo_sem)

    /*UPnP async download request failure test*/
    SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_DOWNLOAD_FAIL);
    status = SSM_UPNP_Client_GetServiceDesc(f_SSM_UPNP_TEST_clt_handle,
                                            f_test_subscribed_service_info[0].service_handle,
                                            g_SSM_UPNP_TEST_ctx,
                                            256U,
                                            SSM_UPNP_TEST_Client_GetServiceDesc_cb);
    /* API rturns OK although a call to UPNP has failed. */
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_DOWNLOAD_FAIL);

    /*Retrieve service description document with invalid parameters tests*/
    status = SSM_UPNP_Client_GetServiceDesc(f_SSM_UPNP_TEST_clt_handle,
                                            f_test_subscribed_service_info[0].service_handle,
                                            g_SSM_UPNP_TEST_ctx,
                                            256U,
                                            NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Client_GetServiceDesc(SSM_UPNP_CLIENT_HANDLE_INVALID,
                                            SSM_UPNP_SERVICE_HDL_INVALID,
                                            NULL,
                                            0U,
                                            SSM_UPNP_TEST_Client_GetServiceDesc_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Client_GetServiceDesc(f_SSM_UPNP_TEST_clt_handle,
                                            200U,
                                            g_SSM_UPNP_TEST_ctx,
                                            0U,
                                            SSM_UPNP_TEST_Client_GetServiceDesc_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Client_GetServiceDesc(200U,
                                            f_test_subscribed_service_info[0].service_handle,
                                            g_SSM_UPNP_TEST_ctx,
                                            0U,
                                            SSM_UPNP_TEST_Client_GetServiceDesc_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Client_GetServiceDesc(200U,
                                            f_test_subscribed_service_info[0].service_handle,
                                            NULL,
                                            0U,
                                            SSM_UPNP_TEST_Client_GetServiceDesc_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_DEVICE_DOWNLOAD_FAIL_CB);
    mem_left_1 = SSM_UPNP_TEST_GetUpnPMemorySize();
    SSM_UPNP_TEST_DBG_INFO(("mem_left_1:%d", mem_left_1));

    /*Action invocation failure cases*/
    SSM_UPNP_TEST_DBG_INFO(("Action invocation failure tests"));

    /* Clear any outstanding exceptions */
    status = SSM_UPNP_Client_GetLastUpnpException(f_SSM_UPNP_TEST_clt_handle, &the_exception);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_SetActionFailureTest(true);
    SSM_UPNP_TEST_SetMockUPnPFailureTest(true);

    (void)sem_init(&g_client_action_sem, (int32_t)0, 0U);

    status = SSM_UPNP_TEST_Client_Action_Invoke("Invalid",
                                                f_test_subscribed_service_info[0].service_type,
                                                f_SSM_UPNP_TEST_clt_handle,
                                                f_test_subscribed_service_info[0].service_handle,
                                                SSM_UPNP_TEST_Client_Action_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Client_GetLastUpnpException(f_SSM_UPNP_TEST_clt_handle, &the_exception);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_DBG_INFO(("UPNP exception = %d", the_exception));
    CU_ASSERT_EQUAL(the_exception, SYSTEM_EXCEPTION_TYPE_UPNP_INTERNAL_ERROR);
    status = SSM_UPNP_Client_GetLastUpnpException(f_SSM_UPNP_TEST_clt_handle, &the_exception);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_EQUAL(the_exception, SYSTEM_EXCEPTION_TYPE_UNDEF);

    SSM_UPNP_TEST_SetMockUPnPFailureTest(false);
    {
        struct timespec before;
        struct timespec after;
        int msec;

        status = SSM_UPNP_Client_SetActionTimeout(f_SSM_UPNP_TEST_clt_handle,1U);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        (void)clock_gettime(CLOCK_REALTIME, &before);
        status = SSM_UPNP_TEST_Client_Action_Invoke("Action_Invoke_Timeout1",
                                                    f_test_subscribed_service_info[0].service_type,
                                                    f_SSM_UPNP_TEST_clt_handle,
                                                    f_test_subscribed_service_info[0].service_handle,
                                                    SSM_UPNP_TEST_Client_Action_cb);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

        SEM_WAIT_IF_OK(&g_client_action_sem)
        (void)clock_gettime(CLOCK_REALTIME, &after);
        msec = SSM_UPNP_MSEC_DIFF(before.tv_sec,before.tv_nsec,after.tv_sec,after.tv_nsec);
        SSM_UPNP_TEST_DBG_INFO(("got action timeout semaphore after %d msecs",msec));
        CU_ASSERT_EQUAL(msec/1000, 1);
        CU_ASSERT_EQUAL(f_cb_error_code,SSM_UPNP_SOAP_E_ACTION_TIMEOUT);

        status = SSM_UPNP_Client_SetActionTimeout(f_SSM_UPNP_TEST_clt_handle,SSM_UPNP_CLIENT_TIMEOUT_INVALID);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        (void)clock_gettime(CLOCK_REALTIME, &before);
        status = SSM_UPNP_TEST_Client_Action_Invoke("Action_Invoke_Timeout2",
                                                    f_test_subscribed_service_info[0].service_type,
                                                    f_SSM_UPNP_TEST_clt_handle,
                                                    f_test_subscribed_service_info[0].service_handle,
                                                    SSM_UPNP_TEST_Client_Action_cb);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

        SEM_WAIT_IF_OK(&g_client_action_sem)
        (void)clock_gettime(CLOCK_REALTIME, &after);
        msec = SSM_UPNP_MSEC_DIFF(before.tv_sec,before.tv_nsec,after.tv_sec,after.tv_nsec);
        SSM_UPNP_TEST_DBG_INFO(("got action timeout semaphore after %d msecs",msec));
        CU_ASSERT_EQUAL(msec/1000, SSM_UPNP_TEST_ACTION_RESPONSE_TIME);
        CU_ASSERT_EQUAL(f_cb_error_code,SSM_UPNP_SOAP_E_ACTION_TIMEOUT);
    }

    (void)sem_destroy(&g_client_action_sem);

    SSM_UPNP_TEST_SetActionFailureTest(false);

    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    mem_left_2 = SSM_UPNP_TEST_GetUpnPMemorySize();
    SSM_UPNP_TEST_DBG_INFO(("mem_left_2:%d", mem_left_2));

    /* Memory check for failure case handling */
    CU_ASSERT_EQUAL(SSM_Test_MemDiff(mem_left_1, mem_left_2),0);

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    status = SSM_UPNP_Client_Disable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch timeout*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    status = SSM_UPNP_Stop();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_STOP_UPNP);

    status = SSM_UPNP_Term();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_ResetFlags();
    SSM_UPNP_TEST_Data_CleanUp();

    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Register listener with SSM to receive UPnP start/stop event*/
    status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Register listener with SSM to receive Enable/Disable event */
    status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
            &upnp_listener_hdl[0],
            SSM_UPNP_TEST_Status_callback,
            SSM_UPNP_TEST_LISTENER_TAG_1);

    /*Set network address for UPNP interface*/
    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Monitor sampleservice2 on all devices"));

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             NULL,
                                             2U,
                                             "sampleservice2",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Error case: Sub-set of service list is already being monitored*/
    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice2",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             NULL,
                                             2U,
                                             NULL,
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             NULL,
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);


    SSM_UPNP_TEST_DBG_INFO(("Monitor sampleservice1 on MediaServer, device 2"));

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch timeout*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    SSM_UPNP_TEST_DBG_INFO(("Rescan network"));

    status = SSM_Test_ClientRescanServices(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
     f_num_monitor_services = 2;
    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_RESCAN);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Subscription failure test*/
    SSM_UPNP_TEST_DBG_INFO(("Subscription auto-renew failure case test"));
    status = SSM_UPNP_Client_SubscribeServiceEvents(f_SSM_UPNP_TEST_clt_handle,
                                                    f_test_subscribed_service_info[5].service_handle,
                                                    0U,
                                                    SSM_UPNP_TEST_Client_Event_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Subscription error case*/
    status = SSM_UPNP_Client_SubscribeServiceEvents(f_SSM_UPNP_TEST_clt_handle,
                                                    f_test_subscribed_service_info[5].service_handle,
                                                    0U,
                                                    SSM_UPNP_TEST_Client_Event_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    /*Disable SSM UPnP client while service being subscribed*/
    SSM_UPNP_TEST_DBG_INFO(("Disable SSM UPnP client while service being subscribed"));

    f_num_monitor_services = 2;
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_CB_COUNT);
    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();
    /*Wait MSearch timeout*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    (void)sleep(2U);

    mem_left_1 = SSM_UPNP_TEST_GetUpnPMemorySize();
    CU_ASSERT_EQUAL(SSM_Test_MemDiff(mem_left_1, mem_left_2),0);

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    SSM_UPNP_TEST_DBG_INFO(("Remove all services"));

    f_num_monitor_services = 2;
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_CB_COUNT);
    status = SSM_UPNP_Term();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();
    f_num_monitor_services = 1;

    SSM_UPNP_TEST_upnp_ResetFlags();

    SSM_UPNP_TEST_Data_CleanUp();

    SSM_UPNP_TEST_DBG_INFO(("Monitor all service types on MediaServer, version 2"));

    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Register listener with SSM to receive UPnP start/stop event*/
    status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Register listener with SSM to receive Enable/Disable event */
    status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
            &upnp_listener_hdl[0],
            SSM_UPNP_TEST_Status_callback,
            SSM_UPNP_TEST_LISTENER_TAG_1);

    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             NULL,
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             NULL,
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Error case: Sub-set of service list is already monitored*/
    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             NULL,
                                             2U,
                                             NULL,
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             NULL,
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch response*/
    f_num_monitor_services = 1;
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_NUM_MONITOR_SERVICES);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch timeout*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    status = SSM_UPNP_Client_Disable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Monitor all service type on all devices"));

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             NULL,
                                             2U,
                                             NULL,
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Error case: Sub-set of service list is already being monitored*/
    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             NULL,
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             NULL,
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             NULL,
                                             2U,
                                             NULL,
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch response*/
    f_num_monitor_services = 1;
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_NUM_MONITOR_SERVICES);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch timeout*/

    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    f_num_monitor_services = 1;
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_CB_COUNT);
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Monitor sampleservice1 while upnp client is enabled"));
    SSM_UPNP_TEST_DBG_INFO(("Sampleservice1 description XML downloading failure case"));

    SSM_UPNP_TEST_SetServiceDescDownloadFailureTest(true);
    /*Monitor sampleservice2 on MediaServer:2*/
    (void)SSM_UPNP_TEST_Client_SetUp("MediaServer",
                                     "sampleservice2",
                                     SSM_UPNP_TEST_Client_SubscribeServiceList_cb);

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);


    f_num_monitor_services = 1;
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_CB_COUNT);
    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch timeout*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_SetServiceDescDownloadFailureTest(false);

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    (void)sem_destroy(&f_ssm_upnp_test_sem);

     SSM_UPNP_TEST_DBG_INFO(("Test event count"));
    SSM_UPNP_TEST_wait_expected_event_count();

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

void SSM_UPNP_TEST_Client_VendorDevices_cb( SSM_UPNP_ClientHdl client_handle,
                                            const SSM_UPNP_ClientVendorDeviceStruct *device_struct )
{
    static int f_count = 1;
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Client_VendorDevices_cb");

    SSM_UPNP_TEST_DBG_INFO(("Client %d device_struct %p",
                        client_handle,
                        device_struct));

    CU_ASSERT_EQUAL(client_handle, f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_NOT_EQUAL(device_struct, NULL);

    if (device_struct != NULL)
    {
        SSM_UPNP_TEST_DBG_INFO(("expires %d ip address %s",
                            device_struct->expire,
                            device_struct->ip_address));

        CU_ASSERT_EQUAL(device_struct->expire, SSM_UPNP_TEST_DEVICE_EXPIRE_TIME);

        switch(f_count)
        {
            /* SSM_UPNP_TEST_Client_MSearch_VendorDeviceResponse_send sends backs responses in a specific order */
            case 1:
            case 2:
            case 5:
            case 6:
                CU_ASSERT_EQUAL(strcmp(device_struct->ip_address, g_SSM_UPNP_TEST_ip), 0);
            break;

            case 3:
            case 7:
                CU_ASSERT_EQUAL(strcmp(device_struct->ip_address, "1.1.1.1/NDS/"), 0);
            break;

            case 4:
            case 8:
                CU_ASSERT_EQUAL(strcmp(device_struct->ip_address, "etc"), 0);
            break;

            default:
                CU_FAIL("unexpected callback");
            break;
        }
    }

    f_count++;

    (void)sem_post(&f_ssm_upnp_test_sem);

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

void SSM_UPNP_TEST_Client_VendorDevice(void)
{
    SYSTEM_STATUS status;
    uint32_t mem_left_1, mem_left_2;
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Client_VendorDevice");

    SSM_UPNP_TEST_MSearch_Sem_Init();

    (void)sem_init(&f_ssm_upnp_test_sem, 0, 0U);
    (void)sem_init(&g_upnp_enable_sem, 0, 0U);

    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Set network address for UPNP interface*/
    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Set MAC address*/
    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    mem_left_1 = SSM_UPNP_TEST_GetUpnPMemorySize();
    SSM_UPNP_TEST_DBG_INFO(("mem_left_1:%d", mem_left_1));

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("SSM_UPNP_Client_DiscoverVendorDevices before client and UPNP are enabled"));
    status = SSM_UPNP_Client_DiscoverVendorDevices(f_SSM_UPNP_TEST_clt_handle,
                                                   SSM_UPNP_TEST_Client_VendorDevices_cb,
                                                   "agf",
                                                   "AGFmeter123456789",
                                                   1U);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("SSM_UPNP_Client_DiscoverVendorDevices before client is enabled"));
    status = SSM_UPNP_Client_DiscoverVendorDevices(f_SSM_UPNP_TEST_clt_handle,
                                                   SSM_UPNP_TEST_Client_VendorDevices_cb,
                                                   "agf",
                                                   "AGFmeter123456789",
                                                   1U);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("SSM_UPNP_Client_DiscoverVendorDevices for success"));
    status = SSM_UPNP_Client_DiscoverVendorDevices(f_SSM_UPNP_TEST_clt_handle,
                                                   SSM_UPNP_TEST_Client_VendorDevices_cb,
                                                   "agf",
                                                   "AGFmeter123456789",
                                                   1U);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("SSM_UPNP_Client_DiscoverVendorDevices 1_1 - called while previous search is happening..."));
    status = SSM_UPNP_Client_DiscoverVendorDevices(f_SSM_UPNP_TEST_clt_handle,
                                                   SSM_UPNP_TEST_Client_VendorDevices_cb,
                                                   "agf",
                                                   "AGFmeter123456789",
                                                   1U);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    /* wait for search request */
    SSM_UPNP_TEST_Wait_MSearch();

    SSM_UPNP_TEST_DBG_INFO(("Sending Vendor Device MSearch response 1"));
    SSM_UPNP_TEST_Client_MSearch_VendorDeviceResponse_send();

    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending Vendor Device MSearch response"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    /* wait for SSM_UPNP_TEST_Client_VendorDevices_cb */
    (void)sem_wait(&f_ssm_upnp_test_sem);


    /* Again but wait for device callback before UPNP search timeout */
    SSM_UPNP_TEST_DBG_INFO(("SSM_UPNP_Client_DiscoverVendorDevices success with different response order...."));
    status = SSM_UPNP_Client_DiscoverVendorDevices(f_SSM_UPNP_TEST_clt_handle,
                                                   SSM_UPNP_TEST_Client_VendorDevices_cb,
                                                   "agf",
                                                   "AGFmeter123456789",
                                                   1U);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /* wait for search request */
    SSM_UPNP_TEST_Wait_MSearch();

    SSM_UPNP_TEST_DBG_INFO(("Sending Vendor Device MSearch response 2"));
    SSM_UPNP_TEST_Client_MSearch_VendorDeviceResponse_send();

    /* wait for SSM_UPNP_TEST_Client_VendorDevices_cb */
    (void)sem_wait(&f_ssm_upnp_test_sem);

    SSM_UPNP_TEST_DBG_INFO(("Sending Vendor Device MSearch response 3 - no callback expected"));
    SSM_UPNP_TEST_Client_MSearch_VendorDeviceResponse_send();

    SSM_UPNP_TEST_DBG_INFO(("Sending Vendor Device MSearch response 4 - callback expected with invalid ip"));
    SSM_UPNP_TEST_Client_MSearch_VendorDeviceResponse_send();
    (void)sem_wait(&f_ssm_upnp_test_sem);

    SSM_UPNP_TEST_DBG_INFO(("Sending Vendor Device MSearch response 5 - callback expected with invalid ip"));
    SSM_UPNP_TEST_Client_MSearch_VendorDeviceResponse_send();
    (void)sem_wait(&f_ssm_upnp_test_sem);

    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending Vendor Device MSearch response"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    /* unregister for callbacks */
    SSM_UPNP_TEST_DBG_INFO(("SSM_UPNP_Client_DiscoverVendorDevices - unregister"));
    status = SSM_UPNP_Client_DiscoverVendorDevices(f_SSM_UPNP_TEST_clt_handle,
                                                   NULL,
                                                   "",
                                                   "",
                                                   0U);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Disable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Stop();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    sleep(2U);

    /* Check that all allocations have been freed, and flag a warning if not */
    mem_left_2 = SSM_UPNP_TEST_GetUpnPMemorySize();
    SSM_UPNP_TEST_DBG_INFO(("mem_left_2:%d", mem_left_2));

    CU_ASSERT_EQUAL(SSM_Test_MemDiff(mem_left_1, mem_left_2),0);

    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    (void)sem_destroy(&f_ssm_upnp_test_sem);
    (void)sem_destroy(&g_upnp_enable_sem);

    SSM_UPNP_TEST_MSearch_Sem_Destroy();

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/* Test in a func to allow for repeating */
static void SSM_UPNP_TEST_Client_Interface_Test3(uint32_t steps,
                                                 bool     upnp_disable)
{
    SYSTEM_STATUS status;
    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_Interface_Test3"));
    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    g_sync_ssm_upnp_ptr->async_steps = steps;
    SSM_UPNP_TEST_DBG_INFO(("Test3: async_steps %d ",g_sync_ssm_upnp_ptr->async_steps));

    f_num_callback = (upnp_disable == true) ? 0U : (steps == 0U) ? 2U : 10U;
                           /* this test cannot always guarantee the number callbacks so set it so
                              it has no unexpected callbacks and posts no semaphores */

    /*Set MAC address*/
    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice2",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Failure: Sub-set of service list has already monitored*/
    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             NULL,
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    /*Monitor sampleservice1 on MediaServer:2 while upnp client is enabled*/
    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);


    if( SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_DONT_UNREG_CLIENT))
    {
        status = SSM_UPNP_Disable();
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        f_num_callback = 0U;
    }
    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_Client_MSearchResponse_send();

    if( upnp_disable == true )
    {
        status = SSM_UPNP_Disable();
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    }
    else
    {
        SSM_UPNP_TEST_DBG_INFO(("Disable Client"));
        status = SSM_UPNP_Client_Disable(f_SSM_UPNP_TEST_clt_handle);
    }
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch timeout event - after client is diabled*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
}

static void SSM_Test_UPNP_Client_SetProperty(void)
{
    SYSTEM_STATUS status;
    SSM_UPNP_ClientPropertyType param_type[] = {
                                SSM_UPNP_ClientPropertyType_DeviceFilter,
                                SSM_UPNP_ClientPropertyType_UserAgent,
                                SSM_UPNP_ClientPropertyType_AcceptLanguage};
    char *tempBuffer[] = {"Device Filter",
                          "User Agent",
                          "Accept Language"};

    SYSTEMSTRING_Handle sys_string_hdl[3];
    SYSTEMLANG_ISO639 sys_lang[3];
    int i = 0;

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_Test_UPNP_Client_SetProperty"));

    sys_lang[0] = SYSTEMLANG_ISO639_english;
    sys_lang[1] = SYSTEMLANG_ISO639_french;
    sys_lang[2] = SYSTEMLANG_ISO639_german;

    status = SSM_UPNP_SetClientStringProperty(param_type[i], 0U, &sys_string_hdl[i]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_SetClientStringProperty(param_type[i], 1U, NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);


    for (i = 0; i < 3; i++)
    {
        SSM_UPNP_TEST_DBG_INFO(("Creating SYSTEMSTRING, string value %s", tempBuffer[i]));
        if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create((const uint8_t *)tempBuffer[i],
                                                         (uint8_t)(strlen(tempBuffer[i])),
                                                         SYSTEMSTRING_ENCODING_UTF8,
                                                         SYSTEMLANG_ISO639_any,
                                                         true,
                                                         &sys_string_hdl[i]))
        {
            SSM_UPNP_TEST_DBG_ERROR(("Failed to create SYSTEMSTRING"));
        }
        else
        {
            SSM_UPNP_TEST_DBG_INFO(("Set property %d as %s", param_type[i], tempBuffer[i]));
            status = SSM_UPNP_SetClientStringProperty(param_type[i], 1U, &sys_string_hdl[i]);
            if(param_type[i] == SSM_UPNP_ClientPropertyType_AcceptLanguage)
            {
                CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_BAD_PARAMETER_WARNING);
            }
            else
            {
                CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
            }
            (void)SYSTEMSTRING_Destroy(sys_string_hdl[i]);
        }
    }

    status = SSM_UPNP_SetClientLangProperty(SSM_UPNP_ClientPropertyType_AcceptLanguage, 0U, &sys_lang[0]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_SetClientLangProperty(SSM_UPNP_ClientPropertyType_AcceptLanguage, 1U, NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    for (i = 0; i < 3; i++)
    {
        SSM_UPNP_TEST_DBG_INFO(("Set language property %d as %s", param_type[i], tempBuffer[i]));
        status = SSM_UPNP_SetClientLangProperty(param_type[i], 1U, &sys_lang[i]);
        if(param_type[i] == SSM_UPNP_ClientPropertyType_AcceptLanguage)
        {
            CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        }
        else
        {
            CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_BAD_PARAMETER_WARNING);
        }
    }

    SSM_UPNP_TEST_DBG_INFO(("Test event count"));
    SSM_UPNP_TEST_wait_expected_event_count();

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

void SSM_UPNP_TEST_Client_Interface(void)
{
    SYSTEM_STATUS status;
    uint32_t mem_left_1, mem_left_2, i = 0U;
    SSM_UPNP_ListenerHdl upnp_listener_hdl[SSM_UPNP_TEST_LISTENER_MAX];
    SSM_UPNP_ClientHdl f_SSM_UPNP_TEST_clt_handle_2 = SSM_UPNP_CLIENT_HANDLE_INVALID;
    char ip_address[SSM_UPNP_TEST_NETWORK_IP_ADDR_LEN] = "";
    SSM_UPNP_MacAddress mac_address = {0U,0U,0U,0U,0U,0U};
    SYSTEM_EXCEPTION_Type the_exception = SYSTEM_EXCEPTION_TYPE_UNDEF;

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_Interface"));

    g_SSM_UPNP_TEST_device_udn = (char *)g_test_client_root_device_udn[1];

    SSM_UPNP_TEST_MSearch_Sem_Init();

    (void)sem_init(&f_test_getInfo_sem, 0, 0U);

    /* set to zero initially */
    g_sync_ssm_upnp_ptr->msearch_count = 0U;

    /*Create/destroy client test*/
    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Set network address for UPNP interface*/
    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Set MAC address*/
    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_Test_UPNP_Client_SetProperty();

    SSM_UPNP_TEST_DBG_INFO(("Test1: SSM UPNP client create/destroy test start..."));

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Get SSM UPnP MAC address"));

    /*Get MAC address*/
    status = SSM_UPNP_Client_GetMacAddress(mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    for (i = 0; i < SSM_UPNP_MAC_ADDRESS_LEN; i++)
    {
        CU_ASSERT_EQUAL(mac_address[i], g_ssm_test_mac_address[i]);
    }

    SSM_UPNP_TEST_DBG_INFO(("Test1 finished"));

    SSM_UPNP_TEST_DBG_INFO(("Test2: SSM UPNP client Enable/disable test start..."));

    /* Check that all allocations have been freed, and flag a warning if not */
    mem_left_1 = SSM_UPNP_TEST_GetUpnPMemorySize();
    SSM_UPNP_TEST_DBG_INFO(("mem_left_1:%d", mem_left_1));

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);


    status = SSM_UPNP_Stop();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_STOP_UPNP);

    sleep(2U);

    /* Check that all allocations have been freed, and flag a warning if not */
    mem_left_2 = SSM_UPNP_TEST_GetUpnPMemorySize();
    SSM_UPNP_TEST_DBG_INFO(("mem_left_2:%d", mem_left_2));

    CU_ASSERT_EQUAL(SSM_Test_MemDiff(mem_left_1, mem_left_2),0);

    /*Terminate SSM UPnP interface before destroying client*/
    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_UPNP_START_STOP_CALLBACK);

    /*Register listener with SSM to receive Enable/Disable event */
    status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
            &upnp_listener_hdl[0],
            SSM_UPNP_TEST_Status_callback,
            SSM_UPNP_TEST_LISTENER_TAG_1);

    /*Set MAC address*/
    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Monitor sampleservice1 on all devices*/
    SSM_UPNP_TEST_DBG_INFO(("Monitor sampleservice1 on all devices"));

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             NULL,
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();

    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    SSM_UPNP_TEST_DBG_INFO(("Retrieve service IP address"));
    status = SSM_UPNP_Client_GetServiceIp( f_SSM_UPNP_TEST_clt_handle,
                                           f_test_subscribed_service_info[0].service_handle,
                                           ip_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_EQUAL(0, strncmp(ip_address, g_SSM_UPNP_TEST_ip, SSM_UPNP_TEST_NETWORK_IP_ADDR_LEN));

    status = SSM_UPNP_Client_GetServiceIp( SSM_UPNP_CLIENT_HANDLE_INVALID,
                                           SSM_UPNP_SERVICE_HDL_INVALID,
                                           NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_DBG_INFO(("Retrieve device description document"));
    status = SSM_UPNP_Client_GetDeviceDesc(f_SSM_UPNP_TEST_clt_handle,
                                           f_test_subscribed_service_info[0].service_handle,
                                           g_SSM_UPNP_TEST_ctx,
                                           100U,
                                           SSM_UPNP_TEST_Client_GetDeviceDesc_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SEM_WAIT_IF_OK(&f_test_getInfo_sem)

    SSM_UPNP_TEST_DBG_INFO(("Retrieve service description document"));
    status = SSM_UPNP_Client_GetServiceDesc(f_SSM_UPNP_TEST_clt_handle,
                                            f_test_subscribed_service_info[0].service_handle,
                                            g_SSM_UPNP_TEST_ctx,
                                            100U,
                                            SSM_UPNP_TEST_Client_GetServiceDesc_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SEM_WAIT_IF_OK(&f_test_getInfo_sem)

    /*Error case: sub-set of service list is already monitored*/
    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             NULL,
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    f_num_monitor_services = 1;
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_CB_COUNT);
    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    f_num_monitor_services = 1;
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_CB_COUNT);
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Test2 finished"));

    SSM_UPNP_TEST_DBG_INFO(("Test3: Register sampleservice1 while upnp client is enabled"));
    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_UPNP_START_STOP_CALLBACK);

    /*Register listener with SSM to receive Enable/Disable event */
    status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
            &upnp_listener_hdl[0],
            SSM_UPNP_TEST_Status_callback,
            SSM_UPNP_TEST_LISTENER_TAG_1);

    /*Set MAC address*/
    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice2",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Failure: Sub-set of service list has already monitored*/
    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             NULL,
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    /*Monitor sampleservice1 on MediaServer:2 while upnp client is enabled*/
    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Release XMLs*/
    status = SSM_UPNP_Client_XMLRelease(NULL);

    status = SSM_UPNP_Client_XMLRelease(f_test_subscribed_service_info[0].xml);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_XMLRelease(f_test_subscribed_service_info[1].xml);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_XMLRelease(f_test_subscribed_service_info[2].xml);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_DiscardService(f_SSM_UPNP_TEST_clt_handle,f_test_subscribed_service_info[0].service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_DiscardService(f_SSM_UPNP_TEST_clt_handle,f_test_subscribed_service_info[1].service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_DiscardService(f_SSM_UPNP_TEST_clt_handle,f_test_subscribed_service_info[2].service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Disable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch timeout event - after client is diabled*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_DBG_INFO(("Test3 finished"));

    /*Enable client case test*/
    SSM_UPNP_TEST_DBG_INFO(("Test4: Single service monitoring test"));

    /*Monitor service test*/
    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_UPNP_START_STOP_CALLBACK);

    /*Register listener with SSM to receive Enable/Disable event */
    status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
            &upnp_listener_hdl[0],
            SSM_UPNP_TEST_Status_callback,
            SSM_UPNP_TEST_LISTENER_TAG_1);

    /*Set MAC address*/
    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Monitor sampleservice1 1st..."));

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();

    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    SSM_UPNP_TEST_DBG_INFO(("Discard service..."));

    status = SSM_UPNP_Client_DiscardService(f_SSM_UPNP_TEST_clt_handle,
                                            f_test_subscribed_service_info[0].service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    status = SSM_UPNP_Client_Disable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_Data_CleanUp();

    SSM_UPNP_TEST_DBG_INFO(("Monitor sampleservice1 2nd time..."));

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    SSM_UPNP_TEST_DBG_INFO(("Rescan service while first rescan request is still in process"));
    status = SSM_Test_ClientRescanServices(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    SSM_UPNP_TEST_Data_CleanUp();

    SSM_UPNP_TEST_DBG_INFO(("Rescan service..."));
    status = SSM_Test_ClientRescanServices(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    SSM_UPNP_TEST_DBG_INFO(("Invoke action...."));

    /*Action request timeout test*/
    SSM_UPNP_TEST_SetActionFailureTest(true);

    /* Clear any outstanding exceptions */
    status = SSM_UPNP_Client_GetLastUpnpException(f_SSM_UPNP_TEST_clt_handle, &the_exception);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    (void)sem_init(&g_client_action_sem, (int32_t)0, 0U);
    status = SSM_UPNP_TEST_Client_Action_Invoke("Invalid",
                                                f_test_subscribed_service_info[1].service_type,
                                                f_SSM_UPNP_TEST_clt_handle,
                                                f_test_subscribed_service_info[1].service_handle,
                                                SSM_UPNP_TEST_Client_Action_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SEM_WAIT_IF_OK(&g_client_action_sem)
    (void)sem_destroy(&g_client_action_sem);
    CU_ASSERT_EQUAL(f_cb_error_code,SSM_UPNP_SOAP_E_ACTION_TIMEOUT);

    status = SSM_UPNP_Client_GetLastUpnpException(f_SSM_UPNP_TEST_clt_handle, &the_exception);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_DBG_INFO(("UPNP exception = %d", the_exception));
    CU_ASSERT_EQUAL(the_exception, SYSTEM_EXCEPTION_TYPE_UPNP_TIMEDOUT);
    status = SSM_UPNP_Client_GetLastUpnpException(f_SSM_UPNP_TEST_clt_handle, &the_exception);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_EQUAL(the_exception, SYSTEM_EXCEPTION_TYPE_UNDEF);

    SSM_UPNP_TEST_SetActionFailureTest(false);

    mem_left_1 = SSM_UPNP_TEST_GetUpnPMemorySize();
    SSM_UPNP_TEST_DBG_INFO(("mem_left_1:%d", mem_left_1));

    SSM_UPNP_TEST_DBG_INFO(("Subscription failure test - unkown service handle"));
    status = SSM_UPNP_Client_SubscribeServiceEvents(f_SSM_UPNP_TEST_clt_handle,
                                                    100U,
                                                    0U,
                                                    SSM_UPNP_TEST_Client_Event_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Client_SubscribeServiceEvents(f_SSM_UPNP_TEST_clt_handle,
                                                    f_test_subscribed_service_info[1].service_handle,
                                                    0U,
                                                    SSM_UPNP_TEST_Client_Event_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Send eventing message*/
    (void)SSM_UPNP_TEST_Client_SendEvent();
    (void)sem_wait(&f_upnp_event_sem);

    status = SSM_UPNP_Client_UnSubscribeServiceEvents(f_SSM_UPNP_TEST_clt_handle,
                                                      f_test_subscribed_service_info[1].service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    mem_left_2 = SSM_UPNP_TEST_GetUpnPMemorySize();
    SSM_UPNP_TEST_DBG_INFO(("mem_left_2:%d", mem_left_2));

    /* Check memory allocations for sampleservice1 subscription data has been freed or not */
    CU_ASSERT_EQUAL(SSM_Test_MemDiff(mem_left_1, mem_left_2),0);

    SSM_UPNP_TEST_DBG_INFO(("Disable client..."));

    status = SSM_UPNP_Client_Disable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    SSM_UPNP_TEST_DBG_INFO(("Invoke action when client disabled"));

    status = SSM_UPNP_TEST_Client_Action_Invoke("PowerOn",
                                                f_test_subscribed_service_info[1].service_type,
                                                f_SSM_UPNP_TEST_clt_handle,
                                                f_test_subscribed_service_info[1].service_handle,
                                                SSM_UPNP_TEST_Client_Action_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_DBG_INFO(("Subscribe sampleservice when client disabled"));

    status = SSM_UPNP_Client_SubscribeServiceEvents(f_SSM_UPNP_TEST_clt_handle,
                                                    f_test_subscribed_service_info[1].service_handle,
                                                    0U,
                                                    SSM_UPNP_TEST_Client_Event_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("SPM Enable SSM UPnP client while UPnP client is already enabled"));
    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("Network loss"));
    status = SSM_UPNP_Stop();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_STOP_UPNP);

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();
    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Test4 finished"));

    /*Failure test*/
    SSM_UPNP_TEST_DBG_INFO(("Test5: SSM UPNP client interface failure case tests starting..."));

    SSM_UPNP_TEST_Client_Interface_Failure();

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    SSM_UPNP_TEST_Data_CleanUp();

    SSM_UPNP_TEST_DBG_INFO(("Test5 finished"));

    SSM_UPNP_TEST_DBG_INFO(("Test6: Multiple monitored services test"));

    /*Monitor sampleservice1 then sampleservice2*/
    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_UPNP_START_STOP_CALLBACK);

    /*Register listener with SSM to receive Enable/Disable event */
    status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
            &upnp_listener_hdl[0],
            SSM_UPNP_TEST_Status_callback,
            SSM_UPNP_TEST_LISTENER_TAG_1);

    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Set network address for UPNP interface*/
    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Monitor sampleservice1 on MediaServer, device version 2"));

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();

    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    mem_left_1 = SSM_UPNP_TEST_GetUpnPMemorySize();
    SSM_UPNP_TEST_DBG_INFO(("mem_left_1:%d", mem_left_1));
    CU_ASSERT_EQUAL(f_test_subscribed_service_count,2);
    status = SSM_UPNP_Client_Disable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_DBG_INFO(("Monitor sampleservice1 and sampleservice2 on MediaServer"));

    /*Monitor sampleservice1 on the device*/
    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Monitor sampleservice2 on the device*/
    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice2",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();

    f_num_monitor_services = 1;
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_NUM_MONITOR_SERVICES);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();
    SSM_UPNP_TEST_DBG_INFO(("Got MSearch response"));

    CU_ASSERT_EQUAL(f_test_subscribed_service_count,3U);

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    SSM_UPNP_TEST_DBG_INFO(("About to rescan service"));

    status = SSM_Test_ClientRescanServices_Count(f_SSM_UPNP_TEST_clt_handle,2U);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    f_num_monitor_services = 1;

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    CU_ASSERT_EQUAL(f_test_subscribed_service_count,6U);

    /*Wait MSearch timeout*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_DBG_INFO(("About to rescan service with upnp oversleeping"));
    /* CQ 740587 Msearch response is done on server side to mimic a context switch */

    SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_SEARCHASYNC_OVERSLEEP);

    f_num_monitor_services = 2;
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_CB_COUNT);
    g_sync_ssm_upnp_ptr->msearch_count = 2U; /* special case where responses occur before return of func */
    status = SSM_UPNP_ClientRescanServices(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();
    SSM_UPNP_TEST_Wait_MSearch(); /* clear semaphore */

    /*Wait MSearch timeout*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_SEARCHASYNC_OVERSLEEP);

    (void)sleep(1u);
    CU_ASSERT_EQUAL(f_test_subscribed_service_count,9U);

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    SSM_UPNP_TEST_DBG_INFO(("About to discard service"));

    /*Discard sampleservice2*/
    status = SSM_UPNP_Client_DiscardService(f_SSM_UPNP_TEST_clt_handle,
                                            f_test_subscribed_service_info[5].service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Term();

    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_ResetFlags();
    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    SSM_UPNP_TEST_Data_CleanUp();

    SSM_UPNP_TEST_DBG_INFO(("Test6 finished"));


    SSM_UPNP_TEST_DBG_INFO(("Test7: Multiple devices test"));

    g_sync_ssm_upnp_ptr->msearch_count = 0U;

    status = SSM_UPNP_Init();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_UPNP_START_STOP_CALLBACK);

    /*Register listener with SSM to receive Enable/Disable event */
    status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
            &upnp_listener_hdl[0],
            SSM_UPNP_TEST_Status_callback,
            SSM_UPNP_TEST_LISTENER_TAG_1);

    /*Set MAC address*/
    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Set network address for UPNP interface*/
    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_MULTI_DEVICE_TEST);
    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Monitor device MediaServer with version 2*/
    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Monitor device MediaServer with version 1*/
    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             1U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    g_sync_ssm_upnp_ptr->msearch_count = 1; /* multi device test sends back 2 devices in one response_send */

    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();

    f_num_monitor_services = 2U;
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_NUM_MONITOR_SERVICES);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();
    SSM_UPNP_TEST_DBG_INFO(("Got MSearch response"));

    /*Wait MSearch timeout*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_DBG_INFO(("Multi-device test: rescan network"));
    status = SSM_Test_ClientRescanServices(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    f_num_monitor_services = 2U;

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_NUM_MONITOR_SERVICES);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    /*Multi-device re-advertisement test*/
    SSM_UPNP_TEST_DBG_INFO(("Multi-device re-advertisement test starting..."));

    (void)SSM_UPNP_TEST_MOCK_UpnpSendAdvertisement();

    SSM_UPNP_TEST_DBG_INFO(("Multi-device re-advertisement test finished..."));

    /*Monitor MediaServer, version 1, sampleservice2*/
    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             1U,
                                             "sampleservice2",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    status = SSM_Test_ClientRescanServices(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    f_num_monitor_services = 3U;

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_RESCAN);

    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_MULTI_DEVICE_TEST);

    /*Wait MSearch timeout event*/
    f_num_monitor_services = 3U;
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_CB_COUNT);
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Test7 finished"));

    SSM_UPNP_TEST_DBG_INFO(("Test8: Single device re-advertisement success case test starting..."));
    (void)SSM_UPNP_TEST_Client_ReAdvertise();

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    SSM_UPNP_TEST_Data_CleanUp();
    SSM_UPNP_TEST_DBG_INFO(("Test8 finished"));

    SSM_UPNP_TEST_DBG_INFO(("Test9: Single device removal and reappear with different URL success case test starting..."));

    SSM_UPNP_TEST_SetDifferentPortTest(true);

    (void)SSM_UPNP_TEST_Client_ReadvertiseWithDifferentPort();

    SSM_UPNP_TEST_SetDifferentPortTest(false);

    SSM_UPNP_TEST_Data_CleanUp();

    SSM_UPNP_TEST_DBG_INFO(("Test9 finished"));

    SSM_UPNP_TEST_DBG_INFO(("Test10: Device/action timeout tests starting..."));

    (void)SSM_UPNP_TEST_Client_Timeout();

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    SSM_UPNP_TEST_Data_CleanUp();
    SSM_UPNP_TEST_DBG_INFO(("Test10 finished"));

    SSM_UPNP_TEST_DBG_INFO(("Test11: Multiple invocation of SSM UnMP call back - CQ734749"));
    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_UPNP_START_STOP_CALLBACK);

    /*Register listener with SSM to receive Enable/Disable event */
    status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
            &upnp_listener_hdl[0],
            SSM_UPNP_TEST_Status_callback,
            SSM_UPNP_TEST_LISTENER_TAG_1);

    /*Set MAC address*/
    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);
    status = SSM_UPNP_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice2",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_DBG_INFO(("g_sync_ssm_upnp_ptr->msearch_count %d",g_sync_ssm_upnp_ptr->msearch_count));

    /*Wait MSearch response*/
    f_num_monitor_services = 1;

    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_NUM_MONITOR_SERVICES);
    SSM_UPNP_TEST_Client_MultiMSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    f_num_monitor_services = 1;
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_CB_COUNT);
    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle_2,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             SSM_UPNP_PRODUCT_MEDIA_SERVER_DEVICETYPE,
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    f_num_monitor_services = 1;
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_CB_COUNT);
    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    status = SSM_UPNP_Client_Disable(f_SSM_UPNP_TEST_clt_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    f_num_monitor_services = 1;
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_CB_COUNT);
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Test11 finished"));

    /* Destroy get info semaphore */
    (void)sem_destroy(&f_test_getInfo_sem);

    SSM_UPNP_TEST_MSearch_Sem_Destroy();

    /*Reset flag*/
    g_SSM_UPNP_TEST_device_udn = (char *)g_test_root_device_udn[1];

    SSM_UPNP_TEST_DBG_FN_EXIT(status);

}

void SSM_UPNP_TEST_Client_Sharing_Rescan(SSM_UPNP_ClientHdl client_handle_1,
                                                    SSM_UPNP_ClientHdl client_handle_2)
{
    SYSTEM_STATUS status;
    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_Sharing"));
    (void)sem_init(&f_upnp_monitor_services_sem, 0, 0U);

    status = SSM_Test_ClientRescanServices(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Client2 rescans network while client1's rescan has not finished"));

    status = SSM_Test_ClientRescanServices(client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    /*Send rescan result back*/
    SSM_UPNP_TEST_DBG_INFO(("Send rescan result back for client1"));

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client1"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client1"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_DBG_INFO(("Client2 rescans network again"));

    status = SSM_Test_ClientRescanServices(client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client2"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client2"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_DBG_INFO(("Client2 monitors sampleservice1"));

    /*Monitor device MediaServer with version 2*/
    status = SSM_Test_Client_MonitorServices(client_handle_2,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client2"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client2"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();
    (void)sem_destroy(&f_upnp_monitor_services_sem);

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
}

void SSM_UPNP_TEST_Client_Sharing_Action(void)
{
    SYSTEM_STATUS status;
    SSM_UPNP_ClientHdl client_handle_1 = SSM_UPNP_CLIENT_HANDLE_INVALID;
    SSM_UPNP_ClientHdl client_handle_2 = SSM_UPNP_CLIENT_HANDLE_INVALID;
    SYSTEM_EXCEPTION_Type the_exception = SYSTEM_EXCEPTION_TYPE_UNDEF;

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_Sharing_Action"));

    SSM_UPNP_TEST_MSearch_Sem_Init();

    (void)sem_init(&g_client_action_sem, (int32_t)0, 0U);

    status = SSM_UPNP_Client_Create(&client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Create(&client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Monitor device MediaServer with version 2*/
    status = SSM_Test_Client_MonitorServices(client_handle_1,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Monitor device MediaServer with version 2*/
    status = SSM_Test_Client_MonitorServices(client_handle_2,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice2",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Enable(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    status = SSM_UPNP_Client_Enable(client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    f_num_monitor_services = 2U;
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_NUM_MONITOR_SERVICES);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);
    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch response */
    g_sync_ssm_upnp_ptr->msearch_count = 1U;  /* 2 clients one search */
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client1&2"));
    SSM_UPNP_TEST_Client_MSearchResponse_send();

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client1&2"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    status = SSM_UPNP_TEST_Client_Action_Invoke("PowerOn",
                                                f_test_subscribed_service_info[0].service_type,
                                                client_handle_1,
                                                f_test_subscribed_service_info[0].service_handle,
                                                SSM_UPNP_TEST_Client_Action_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait for action complete*/
    SEM_WAIT_IF_OK(&g_client_action_sem)
    CU_ASSERT_EQUAL(f_cb_error_code, SSM_UPNP_SOAP_E_ACTION_FAILED);
    /*This is a 501 error, without the result XML document, hence the default text generated by ssm_upnp_client.c*/
    CU_ASSERT_STRING_EQUAL("Failed to parse action_result", f_cb_error_text);


    SSM_UPNP_TEST_DBG_INFO(("Client2 invokes action on sampleservice2"));

    status = SSM_UPNP_TEST_Client_Action_Invoke("PowerOn",
                                                f_test_subscribed_service_info[2].service_type,
                                                client_handle_2,
                                                f_test_subscribed_service_info[2].service_handle,
                                                SSM_UPNP_TEST_Client_Action_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait for action complete*/
    SEM_WAIT_IF_OK(&g_client_action_sem)
    CU_ASSERT_EQUAL(f_cb_error_code, SSM_UPNP_SOAP_E_ACTION_FAILED);

    status = SSM_UPNP_TEST_Client_Action_Invoke("PowerOn",
                                                f_test_subscribed_service_info[0].service_type,
                                                client_handle_1,
                                                f_test_subscribed_service_info[0].service_handle,
                                                SSM_UPNP_TEST_Client_Action_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait for action complete*/
    SEM_WAIT_IF_OK(&g_client_action_sem)
    CU_ASSERT_EQUAL(f_cb_error_code, SSM_UPNP_SOAP_E_ACTION_FAILED);

    SSM_UPNP_TEST_DBG_INFO(("Client1 discard service"));

    while( f_test_subscribed_service_info[0].xml_count)
    {
        (void)SSM_UPNP_Client_XMLRelease(f_test_subscribed_service_info[0].xml);
        f_test_subscribed_service_info[0].xml_count--;
    }
    status = SSM_UPNP_Client_DiscardService(client_handle_1,
                                            f_test_subscribed_service_info[0].service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);


    SSM_UPNP_TEST_DBG_INFO(("Client1 invokes action on unknown service"));

    status = SSM_UPNP_TEST_Client_Action_Invoke("PowerOn",
                                                f_test_subscribed_service_info[0].service_type,
                                                client_handle_1,
                                                f_test_subscribed_service_info[0].service_handle,
                                                SSM_UPNP_TEST_Client_Action_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    f_test_subscribed_service_info[0].service_handle = SSM_UPNP_SERVICE_HDL_INVALID;


    SSM_UPNP_TEST_DBG_INFO(("Client2 monitors sampleservice1"));

    /*Monitor device MediaServer with version 2*/
    status = SSM_Test_Client_MonitorServices(client_handle_2,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client2"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client2"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_DBG_INFO(("Client2 invokes action on sampleservice1 - timing out"));

    SSM_UPNP_TEST_SetActionFailureTest(true);

    /* Clear any outstanding exceptions */
    status = SSM_UPNP_Client_GetLastUpnpException(client_handle_2, &the_exception);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_TEST_Client_Action_Invoke("PowerOn",
                                                f_test_subscribed_service_info[1].service_type,
                                                client_handle_2,
                                                f_test_subscribed_service_info[1].service_handle,
                                                SSM_UPNP_TEST_Client_Action_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SEM_WAIT_IF_OK(&g_client_action_sem)
    CU_ASSERT_EQUAL(f_cb_error_code,SSM_UPNP_SOAP_E_ACTION_TIMEOUT);
    /*No result document to pass, generated text by ssm_upnp_client.c*/
    CU_ASSERT_STRING_EQUAL("Failed to parse action_result",f_cb_error_text);

    status = SSM_UPNP_Client_GetLastUpnpException(client_handle_2, &the_exception);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_DBG_INFO(("UPNP exception = %d", the_exception));
    CU_ASSERT_EQUAL(the_exception, SYSTEM_EXCEPTION_TYPE_UPNP_TIMEDOUT);
    status = SSM_UPNP_Client_GetLastUpnpException(client_handle_2, &the_exception);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_EQUAL(the_exception, SYSTEM_EXCEPTION_TYPE_UNDEF);

    SSM_UPNP_TEST_SetActionFailureTest(false);

    SSM_UPNP_TEST_DBG_INFO(("Client1 rescans services on network"));

    f_num_monitor_services = 4U;
    g_sync_ssm_upnp_ptr->msearch_count = 1U;
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_RESCAN);
    status = SSM_Test_ClientRescanServices(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client1"));
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client1"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    status = SSM_UPNP_Client_Destroy(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Destroy(client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    (void)sem_destroy(&g_client_action_sem);

    SSM_UPNP_TEST_MSearch_Sem_Destroy();

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
}
void SSM_UPNP_TEST_Client_Sharing_Action_Timeout(void)
{
    SYSTEM_STATUS status;
    SSM_UPNP_ClientHdl client_handle_1 = SSM_UPNP_CLIENT_HANDLE_INVALID;
    SSM_UPNP_ClientHdl client_handle_2 = SSM_UPNP_CLIENT_HANDLE_INVALID;
    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_Sharing_Action_Timeout"));

    SSM_UPNP_TEST_MSearch_Sem_Init();

    (void)sem_init(&g_client_action_sem, (int32_t)0, 0U);

    status = SSM_UPNP_Client_Create(&client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Create(&client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Monitor device MediaServer with version 2*/
    status = SSM_Test_Client_MonitorServices(client_handle_1,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Monitor device MediaServer with version 2*/
    status = SSM_Test_Client_MonitorServices(client_handle_2,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice2",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Enable(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    status = SSM_UPNP_Client_Enable(client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);
    f_num_monitor_services = 2U;
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_NUM_MONITOR_SERVICES);
    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client1&2"));
    SSM_UPNP_TEST_Client_MSearchResponse_send();

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client1&2"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_DBG_INFO(("Client1 invokes action on sampleservice1"));


   status = SSM_UPNP_TEST_Client_Action_Invoke("PowerOn",
                                              f_test_subscribed_service_info[0].service_type,
                                              client_handle_1,
                                              f_test_subscribed_service_info[0].service_handle,
                                              SSM_UPNP_TEST_Client_Action_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait for action complete*/
    SEM_WAIT_IF_OK(&g_client_action_sem)
    CU_ASSERT_EQUAL(f_cb_error_code, SSM_UPNP_SOAP_E_ACTION_FAILED);

    SSM_UPNP_TEST_DBG_INFO(("Client1 invokes action on sampleservice1"));


    status = SSM_UPNP_TEST_Client_Action_Invoke("X_NDS_GetBookingConflictSessionHandle",
                                              f_test_subscribed_service_info[0].service_type,
                                              client_handle_1,
                                              f_test_subscribed_service_info[0].service_handle,
                                              SSM_UPNP_TEST_Client_Action_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait for action complete*/
    SEM_WAIT_IF_OK(&g_client_action_sem)
    CU_ASSERT_EQUAL(f_cb_error_code, SSM_UPNP_SOAP_E_ACTION_FAILED);



    SSM_UPNP_TEST_DBG_INFO(("Client2 invokes action on sampleservice2"));

    status = SSM_UPNP_TEST_Client_Action_Invoke("PowerOn",
                                                f_test_subscribed_service_info[2].service_type,
                                                client_handle_2,
                                                f_test_subscribed_service_info[2].service_handle,
                                                SSM_UPNP_TEST_Client_Action_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait for action complete*/
    SEM_WAIT_IF_OK(&g_client_action_sem)
    CU_ASSERT_EQUAL(f_cb_error_code, SSM_UPNP_SOAP_E_ACTION_FAILED);

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    status = SSM_UPNP_Client_Destroy(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Destroy(client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    if( f_test_common_device_hdl != SSM_UPNP_DEVICE_HDL_INVALID )
    {
        status |= SSM_UPNP_Device_Disable(f_test_common_device_hdl);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        status |= SSM_UPNP_Device_Destroy(f_test_common_device_hdl);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        f_test_common_device_hdl = SSM_UPNP_DEVICE_HDL_INVALID;
    }

    (void)sem_destroy(&g_client_action_sem);

    SSM_UPNP_TEST_MSearch_Sem_Destroy();

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
}

void SSM_UPNP_TEST_Client_Sharing_Subscribe(void)
{
    SYSTEM_STATUS status;
    SSM_UPNP_ClientHdl client_handle_1 = SSM_UPNP_CLIENT_HANDLE_INVALID;
    SSM_UPNP_ClientHdl client_handle_2 = SSM_UPNP_CLIENT_HANDLE_INVALID;
    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_Sharing_Subscribe"));

    SSM_UPNP_TEST_DBG_INFO(("Clients rescan services"));

    SSM_UPNP_TEST_MSearch_Sem_Init();

    status = SSM_UPNP_Client_Create(&client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Create(&client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Monitor device MediaServer with version 1*/
    status = SSM_Test_Client_MonitorServices(client_handle_1,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Monitor device MediaServer with version 2*/
    status = SSM_Test_Client_MonitorServices(client_handle_2,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice2",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Enable(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    g_sync_ssm_upnp_ptr->msearch_count = 1U; /* since the enable starts a scan only on one client*/

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client1"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client1"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    status = SSM_UPNP_Client_Enable(client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    g_sync_ssm_upnp_ptr->msearch_count = 1U; /* since the enable starts a scan */

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client2"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch response*/
    f_num_monitor_services = 1U;
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client2"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_DBG_INFO(("Client1 subscribe service"));
    status = SSM_UPNP_Client_SubscribeServiceEvents(client_handle_1,
                                                    f_test_subscribed_service_info[0].service_handle,
                                                    0U,
                                                    SSM_UPNP_TEST_Client_Event_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Send eventing message*/
    (void)SSM_UPNP_TEST_Client_SendEvent();
    (void)sem_wait(&f_upnp_event_sem);

    /*Monitor device MediaServer with version 2*/
    status = SSM_Test_Client_MonitorServices(client_handle_2,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client2"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client2"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_DBG_INFO(("Client2 subscribe sampleservice1"));

    status = SSM_UPNP_Client_SubscribeServiceEvents(client_handle_2,
                                                    f_test_subscribed_service_info[0].service_handle,
                                                    0U,
                                                    SSM_UPNP_TEST_Client_Event_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Send eventing message*/
    (void)SSM_UPNP_TEST_Client_SendEvent();
    (void)sem_wait(&f_upnp_event_sem);

    /*Client1 unsubscribe service*/
    SSM_UPNP_TEST_DBG_INFO(("Client1 unsubscribes service"));

    status = SSM_UPNP_Client_UnSubscribeServiceEvents(client_handle_1,
                                                    f_test_subscribed_service_info[0].service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Send eventing message for client2"));

    (void)SSM_UPNP_TEST_Client_SendEvent();
    (void)sem_wait(&f_upnp_event_sem);

    SSM_UPNP_TEST_DBG_INFO(("No-response subscription"));

    status = SSM_UPNP_Client_SubscribeServiceEvents(client_handle_1,
                                                    f_test_subscribed_service_info[0].service_handle,
                                                    0U,
                                                    SSM_UPNP_TEST_Client_Event_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Disable(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Enable client1 again"));

    status = SSM_UPNP_Client_Enable(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_SubscribeServiceEvents(client_handle_1,
                                                    f_test_subscribed_service_info[0].service_handle,
                                                    0U,
                                                    SSM_UPNP_TEST_Client_Event_cb);

    SSM_UPNP_TEST_DBG_INFO(("Remove device while service has active subscription"));

    SSM_UPNP_TEST_SetUnsubscribeFailureTest(true);
    f_num_monitor_services = 3U;
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_CB_COUNT);
    SSM_UPNP_TEST_DBG_INFO(("Sending BYEBYE message"));
    SSM_UPNP_TEST_MOCK_UpnpUnRegisterRootDevice();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

    SSM_UPNP_TEST_SetUnsubscribeFailureTest(false);

    status = SSM_UPNP_Client_Disable(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Enable(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    g_sync_ssm_upnp_ptr->msearch_count = 1U; /* since the enable starts a scan */

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client1"));
    SSM_UPNP_TEST_Client_MSearchResponse_send();

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client1"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    status = SSM_UPNP_Client_Disable(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Destroy(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Destroy(client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_MSearch_Sem_Destroy();

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
}

void SSM_UPNP_TEST_Client_Sharing_Limits(void)
{
    SYSTEM_STATUS status;
    SSM_UPNP_ClientHdl client_handle_1 = SSM_UPNP_CLIENT_HANDLE_INVALID;
    SSM_UPNP_ClientHdl client_handle_2 = SSM_UPNP_CLIENT_HANDLE_INVALID;
    SYSTEMCONFIG_HANDLE fileHandle;
    uint32_t maxnum = 0U;
    uint32_t loop = 0U;
    char device_str[12] = {'M','e','d','i','a','S','e','r','v','e','r',0};
    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_Sharing_Limits"));

    SSM_UPNP_TEST_MSearch_Sem_Init();

    (void)sem_init(&g_client_action_sem, (int32_t)0, 0U);

    status = SSM_UPNP_Client_Create(&client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Create(&client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /* get max num services per client */
    if (SYSTEMCONFIG_OpenFile(SSM_UPNP_CONFIG_FILENAME, &fileHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        SSM_UPNP_TEST_DBG_ERROR(("unable to open config file."));
    }
    else if (SYSTEMCONFIG_GetIntegerValue(fileHandle,"FUSION_HOME_NETWORK","MAX_SERVICES_PER_CLIENT",&maxnum) != SYSTEMCONFIG_STATUS_OK)
    {
        SSM_UPNP_TEST_DBG_ERROR(("unable to read MAX_SERVICES_PER_CLIENT."));
    }
    else
    {
        SSM_UPNP_TEST_DBG_INFO(("MAX_SERVICES_PER_CLIENT %d.",maxnum));
    }
    CU_ASSERT_NOT_EQUAL(maxnum, 0u);


    while( loop <= maxnum )
    {
        /*
         Monitor devices MediaServer MedibServer etc version 2 on each client,
         in the sampledevicedesc.xml there exists
         sampleservice11 sampleservice12 and sampleservice21 but no 22
         client 1 should get all 3 services reported
         client 2 just 21
        */
        status = SSM_Test_Client_MonitorServices(client_handle_1,
                                                 SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                                 device_str,2U,
                                                 "sampleservice1",
                                                 true);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

        status = SSM_Test_Client_MonitorServices(client_handle_2,
                                                 SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                                 device_str,2U,
                                                 "sampleservice2",
                                                 true);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        status = SSM_Test_Client_MonitorServices(client_handle_1,
                                                 SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                                 device_str,2U,
                                                 "sampleservice2",
                                                 true);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

        loop++;
        device_str[4] += (char)1;
    }
    g_sync_ssm_upnp_ptr->msearch_count /= 3U; /* 1 reponse does all services on a device,
                                       3 calls to SSM_Test_Client_MonitorServices
                                       will make count 3 times too much */

    status = SSM_UPNP_Client_Enable(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    status = SSM_UPNP_Client_Enable(client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);
    f_num_monitor_services = 3;
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_CB_COUNT);
    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();
    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for all clients"));
    SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_SEARCH_NOODLE);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_SEARCH_NOODLE);

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for all clients "));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    status = SSM_UPNP_Client_Destroy(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Destroy(client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    (void)sem_destroy(&g_client_action_sem);

    SSM_UPNP_TEST_MSearch_Sem_Destroy();

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
}

/**
 * @brief Common code to reinit things for various tests
 **/
static SYSTEM_STATUS SSM_UPNP_TEST_Client_Sharing_Common_Reinit(void)
{
    SYSTEM_STATUS status;
    SYSTEM_STATUS term_status;  /* propagate for xml file clarity */
    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_Sharing_Common_Reinit"));
    /* re init things to create circumstances of CQ739758 where
       things are a set up before the global enable */
    term_status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(term_status, SSM_UPNP_STATUS_OK);
    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /* The following sequence is purely to setup a DeviceCB func so that
       some actions in the action invoke test do not timeout */
    {
        SSM_UPNP_ServiceHdl temp_service_hdl;

        status = SSM_UPNP_Device_Create(&f_test_common_device_hdl);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        SSM_UPNP_TEST_DBG_INFO(("Create sampleservice11 on device1"));
        status = SSM_UPNP_Device_CreateService( f_test_common_device_hdl,
                                            "sampleservice.xml",
                                            "sampleservice1",
                                            1U,
                                            &temp_service_hdl);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        status = SSM_UPNP_Device_ServiceAction_AddAsyncCallback(temp_service_hdl,"PowerOn",
                                                                SSM_UPNP_TEST_Device_Action_Async_Poweron);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        SSM_UPNP_TEST_DBG_INFO(("Enable device1, upnp is running"));
        status = SSM_UPNP_Device_Enable(f_test_common_device_hdl, g_test_adv_expire);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(term_status);

    return term_status;
}
/**
 * @brief SSM UPNP Client interface test: Client sharing test
 **/
void SSM_UPNP_TEST_Client_Sharing(void)
{
    SYSTEM_STATUS status;
    SSM_UPNP_ClientHdl client_handle_1 = SSM_UPNP_CLIENT_HANDLE_INVALID;
    SSM_UPNP_ClientHdl client_handle_2 = SSM_UPNP_CLIENT_HANDLE_INVALID;
    SSM_UPNP_ListenerHdl upnp_listener_hdl[SSM_UPNP_TEST_LISTENER_MAX];
    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_Sharing"));

    g_SSM_UPNP_TEST_device_udn = (char *)g_test_client_root_device_udn[1];
    g_sync_ssm_upnp_ptr->msearch_count = 0;

    SSM_UPNP_TEST_MSearch_Sem_Init();

    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Register listener with SSM to receive UPnP start/stop event*/
    status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Register listener with SSM to receive Enable/Disable event */
    status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
            &upnp_listener_hdl[0],
            SSM_UPNP_TEST_Status_callback,
            SSM_UPNP_TEST_LISTENER_TAG_1);

    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Test1: multi-clients creation and destroy"));

    SSM_UPNP_TEST_DBG_INFO(("Create client1"));

    status = SSM_UPNP_Client_Create(&client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Create client2"));

    status = SSM_UPNP_Client_Create(&client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Destroy client1"));

    status = SSM_UPNP_Client_Destroy(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Destroy client2"));

    status = SSM_UPNP_Client_Destroy(client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Test1 finished"));

    SSM_UPNP_TEST_DBG_INFO(("Test2: Create client2 when client1 enabled"));

    status = SSM_UPNP_Client_Create(&client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    status = SSM_UPNP_Client_Enable(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Creating client 2"));

    status = SSM_UPNP_Client_Create(&client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Enable(client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Test2 finished"));

    SSM_UPNP_TEST_DBG_INFO(("Test3: Clients monitor services test"));

    /*Monitor device MediaServer with version 2*/
    status = SSM_Test_Client_MonitorServices(client_handle_1,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client1"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client1"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    /*Monitor device MediaServer with version 2*/
    status = SSM_Test_Client_MonitorServices(client_handle_2,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice2",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client2"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client2"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    /*
     at this point service info 0,1,2 are on the device 0,1 are on client1
     first check that you can't subscribe twice on 0
     then that you can subscribe and unsubscribe then subscribe on 1
     subscribe to 2
     generate the unknown error this can really only be checked by looking at the log file
         the sleep allows callbacks if they were going to happen
     generate the unaccepted error on 1
     generate the bad response error on 2
     generate the socket error with 0
     each should have one call back
    */

    /*##########################################################################################*/
    SSM_UPNP_TEST_DBG_INFO(("Test subscribing twice fails"));
    status = SSM_UPNP_Client_SubscribeServiceEventsEx(client_handle_1, f_test_subscribed_service_info[0].service_handle,
            0U, SSM_UPNP_TEST_Client_Event_cb, SSM_UPNP_TEST_Client_Error_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_SubscribeServiceEventsEx(client_handle_1, f_test_subscribed_service_info[0].service_handle,
            0U, SSM_UPNP_TEST_Client_Event_cb, SSM_UPNP_TEST_Client_Error_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    SSM_UPNP_TEST_DBG_INFO(("Test unsubscribe"));
    status = SSM_UPNP_Client_UnSubscribeServiceEvents(client_handle_1, f_test_subscribed_service_info[0].service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_SubscribeServiceEventsEx(client_handle_1, f_test_subscribed_service_info[0].service_handle,
            0U, SSM_UPNP_TEST_Client_Event_cb, SSM_UPNP_TEST_Client_Error_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_UnSubscribeServiceEvents(client_handle_1, f_test_subscribed_service_info[0].service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    /*##########################################################################################*/


    /*
     rescan client1 and get service info 3,4
     subscribe to 3
     check you can subscribe to 4
     generate the socket error
     subscribe to 4 which should fail because it will have been removed
    */
    SSM_UPNP_TEST_DBG_INFO(("Test3: Client1 rescans network"));
    SSM_UPNP_TEST_Client_ReleaseXML(client_handle_1);

    status = SSM_Test_ClientRescanServices(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch response*/
    f_num_monitor_services = 1U;
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client1"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_RESCAN);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_SOCKET);
    SSM_UPNP_TEST_DBG_INFO(("Test3: subscribe 3"));
    status = SSM_UPNP_Client_SubscribeServiceEvents(client_handle_1,
                                                    f_test_subscribed_service_info[3].service_handle,
                                                    0U,
                                                    SSM_UPNP_TEST_Client_Event_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Test3: check subscribe 4"));
    status = SSM_UPNP_Client_SubscribeServiceEvents(client_handle_1,
                                                    f_test_subscribed_service_info[4].service_handle,
                                                    0U,
                                                    SSM_UPNP_TEST_Client_Event_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    status = SSM_UPNP_Client_UnSubscribeServiceEvents(client_handle_1,
                                                      f_test_subscribed_service_info[4].service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Test3: socket error again"));
    f_num_callback = 2;
    (void)SSM_UPNP_TEST_Client_SendEvent();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    status = SSM_UPNP_Client_SubscribeServiceEvents(client_handle_1,
                                                    f_test_subscribed_service_info[4].service_handle,
                                                    0U,
                                                    SSM_UPNP_TEST_Client_Event_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);
    SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_SOCKET);

    SSM_UPNP_TEST_DBG_INFO(("Test3 finished"));

    SSM_UPNP_TEST_DBG_INFO(("Test4: Client1 rescans network"));

    SSM_UPNP_TEST_Client_ReleaseXML(client_handle_1);

    status = SSM_Test_ClientRescanServices(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    f_num_monitor_services = 1U;

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client1"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_RESCAN);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    SSM_UPNP_TEST_DBG_INFO(("Client2 rescans network while client1's rescan has not finished"));

    SSM_UPNP_TEST_Client_ReleaseXML(client_handle_2);

    /* returns ok but does nothing */
    status = SSM_Test_ClientRescanServices(client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client1"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_DBG_INFO(("Client2 rescans network again"));

    SSM_UPNP_TEST_Client_ReleaseXML(client_handle_2);

    status = SSM_Test_ClientRescanServices(client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client2"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client2"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_DBG_INFO(("Client2 monitors sampleservice1"));

    /*Monitor device MediaServer with version 2*/
    status = SSM_Test_Client_MonitorServices(client_handle_2,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client2"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client2"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_DBG_INFO(("Disable client2"));
    status = SSM_UPNP_Client_Disable(client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Enable client2 again"));
    status = SSM_UPNP_Client_Enable(client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    g_sync_ssm_upnp_ptr->msearch_count = 1U; /* since the enable starts a scan */

    SSM_UPNP_TEST_DBG_INFO(("Client2 rescans network when one MSearch request is in process"));

    SSM_UPNP_TEST_Client_ReleaseXML(client_handle_2);

    status = SSM_Test_ClientRescanServices(client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    /*Wait MSearch response*/
    f_num_monitor_services = 3U;
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client2"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_RESCAN);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client2"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_DBG_INFO(("Destroy client2"));

    SSM_UPNP_TEST_Client_ReleaseXML(client_handle_2);

    /*Destroy client2*/
    status = SSM_UPNP_Client_Destroy(client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Disable client1"));

    status = SSM_UPNP_Client_Disable(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Destroy client1"));

    SSM_UPNP_TEST_Client_ReleaseXML(client_handle_1);

    /*Destroy client2*/
    status = SSM_UPNP_Client_Destroy(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_MSearch_Sem_Destroy();

    SSM_UPNP_TEST_DBG_INFO(("Test4 finished"));

    SSM_UPNP_TEST_DBG_INFO(("Test5: Action invoke test"));
    CU_ASSERT_EQUAL(SSM_UPNP_TEST_Client_Sharing_Common_Reinit(),SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_Client_Sharing_Action();

    /* repeat first part of sharing action test with timeouts */
    CU_ASSERT_EQUAL(SSM_UPNP_TEST_Client_Sharing_Common_Reinit(),SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_Client_Sharing_Action_Timeout();

    SSM_UPNP_TEST_Data_CleanUp();
    SSM_UPNP_TEST_DBG_INFO(("Test5 finished"));

    SSM_UPNP_TEST_DBG_INFO(("Test6: Eventing test"));

    SSM_UPNP_TEST_Client_Sharing_Subscribe();

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    SSM_UPNP_TEST_DBG_INFO(("Test6 finished"));

    SSM_UPNP_TEST_DBG_INFO(("Test7: Limits test"));
    CU_ASSERT_EQUAL(SSM_UPNP_TEST_Client_Sharing_Common_Reinit(),SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_Client_Sharing_Limits();
    SSM_UPNP_TEST_DBG_INFO(("Test7 finished"));

    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    g_SSM_UPNP_TEST_device_udn = (char *)g_test_root_device_udn[1];
    SSM_UPNP_TEST_DBG_FN_EXIT(0);

}

/**
 * @brief SSM UPNP Client subscribe test
 **/
void SSM_UPNP_TEST_Client_SubscribeExFailure(void)
{
    SYSTEM_STATUS status;
      SSM_UPNP_ClientHdl client_handle_1 = SSM_UPNP_CLIENT_HANDLE_INVALID;
      SSM_UPNP_ClientHdl client_handle_2 = SSM_UPNP_CLIENT_HANDLE_INVALID;
      SSM_UPNP_ListenerHdl upnp_listener_hdl[SSM_UPNP_TEST_LISTENER_MAX];
      SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_SubscribeExFailure"));

      g_SSM_UPNP_TEST_device_udn = (char *)g_test_client_root_device_udn[1];
      g_sync_ssm_upnp_ptr->msearch_count = 0;

      SSM_UPNP_TEST_MSearch_Sem_Init();

      status = SSM_UPNP_TEST_Init_RecordMem();
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      /*Register listener with SSM to receive UPnP start/stop event*/
      status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      /*Register listener with SSM to receive Enable/Disable event */
      status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
              &upnp_listener_hdl[0],
              SSM_UPNP_TEST_Status_callback,
              SSM_UPNP_TEST_LISTENER_TAG_1);

      status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      SSM_UPNP_TEST_DBG_INFO(("Test1: multi-clients creation and destroy"));

      SSM_UPNP_TEST_DBG_INFO(("Create client1"));

      status = SSM_UPNP_Client_Create(&client_handle_1);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      SSM_UPNP_TEST_DBG_INFO(("Create client2"));

      status = SSM_UPNP_Client_Create(&client_handle_2);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      SSM_UPNP_TEST_DBG_INFO(("Destroy client1"));

      status = SSM_UPNP_Client_Destroy(client_handle_1);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      SSM_UPNP_TEST_DBG_INFO(("Destroy client2"));

      status = SSM_UPNP_Client_Destroy(client_handle_2);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      SSM_UPNP_TEST_DBG_INFO(("Test1 finished"));

      SSM_UPNP_TEST_DBG_INFO(("Test2: Create client2 when client1 enabled"));

      status = SSM_UPNP_Client_Create(&client_handle_1);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_Start();
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
      SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

      status = SSM_UPNP_Enable();
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
      SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

      status = SSM_UPNP_Client_Enable(client_handle_1);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      SSM_UPNP_TEST_DBG_INFO(("Creating client 2"));

      status = SSM_UPNP_Client_Create(&client_handle_2);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_Client_Enable(client_handle_2);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      SSM_UPNP_TEST_DBG_INFO(("Test2 finished"));

      SSM_UPNP_TEST_DBG_INFO(("Test3: Clients monitor services test"));

      /*Monitor device MediaServer with version 2*/
      status = SSM_Test_Client_MonitorServices(client_handle_1,
                                               SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                               "MediaServer",
                                               2U,
                                               "sampleservice1",
                                               true);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      /*Wait MSearch response*/
      SSM_UPNP_TEST_Wait_MSearch();
      SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client1"));
      SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
      SSM_UPNP_TEST_Client_MSearchResponse_send();
      SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

      /*Wait MSearch timeout event*/
      SSM_UPNP_TEST_Wait_MSearch();
      SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client1"));
      SSM_UPNP_TEST_Client_MSearchTimeout_send();

      /*Monitor device MediaServer with version 2*/
      status = SSM_Test_Client_MonitorServices(client_handle_2,
                                               SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                               "MediaServer",
                                               2U,
                                               "sampleservice2",
                                               true);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      /*Wait MSearch response*/
      SSM_UPNP_TEST_Wait_MSearch();
      SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client2"));
      SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
      SSM_UPNP_TEST_Client_MSearchResponse_send();
      SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

      /*Wait MSearch timeout event*/
      SSM_UPNP_TEST_Wait_MSearch();
      SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client2"));
      SSM_UPNP_TEST_Client_MSearchTimeout_send();

      /*
       at this point service info 0,1,2 are on the device 0,1 are on client1
       first check that you can't subscribe twice on 0
       then that you can subscribe and unsubscribe then subscribe on 1
       subscribe to 2
       generate the unknown error this can really only be checked by looking at the log file
           the sleep allows callbacks if they were going to happen
       generate the unaccepted error on 1
       generate the bad response error on 2
       generate the socket error with 0
       each should have one call back
      */

      /*##########################################################################################*/
      SSM_UPNP_TEST_DBG_INFO(("Test subscribing twice fails"));
      status = SSM_UPNP_Client_SubscribeServiceEventsEx(client_handle_1, f_test_subscribed_service_info[0].service_handle,
              0U, SSM_UPNP_TEST_Client_Event_cb, SSM_UPNP_TEST_Client_Error_cb);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_Client_SubscribeServiceEventsEx(client_handle_1, f_test_subscribed_service_info[0].service_handle,
              0U, SSM_UPNP_TEST_Client_Event_cb, SSM_UPNP_TEST_Client_Error_cb);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);
      /*##########################################################################################*/
      SSM_UPNP_TEST_DBG_INFO(("Test unsubscribe"));
      status = SSM_UPNP_Client_UnSubscribeServiceEvents(client_handle_1, f_test_subscribed_service_info[0].service_handle);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_Client_SubscribeServiceEventsEx(client_handle_1, f_test_subscribed_service_info[0].service_handle,
              0U, SSM_UPNP_TEST_Client_Event_cb, SSM_UPNP_TEST_Client_Error_cb);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_Client_UnSubscribeServiceEvents(client_handle_1, f_test_subscribed_service_info[0].service_handle);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      /*##########################################################################################*/
      SSM_UPNP_TEST_DBG_INFO(("Here the subscription attempt will succeed"));
      SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_SOCKET);

      /* each client should receive a callback, as all services are removed */
      f_num_callback = 2;

      status = SSM_UPNP_Client_SubscribeServiceEventsEx(client_handle_1, f_test_subscribed_service_info[0].service_handle,
              0U, SSM_UPNP_TEST_Client_Event_cb, SSM_UPNP_TEST_Client_Error_cb);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      SSM_UPNP_TEST_DBG_INFO(("The subscription itself however will fail, causing the device (and therefore all services) to be removed"));

      SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

      SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_SOCKET);
      /*##########################################################################################*/
      f_SSM_UPNP_TEST_type = TEST_NOT_PRESENT;
      SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_SUB_FAIL);
      /*##########################################################################################*/
      SSM_UPNP_TEST_DBG_INFO(("Shutdown"));

      status = SSM_UPNP_Client_Disable(client_handle_1);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_Client_Destroy(client_handle_1);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_Client_Disable(client_handle_2);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_Client_Destroy(client_handle_2);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

      status = SSM_UPNP_TEST_Term_CheckMem();
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      /* call the Bad message test */
      SSM_UPNP_TEST_Client_SubscribeExFailure_BAD_HTTPMSG();
}

/**
 * @brief SSM UPNP Client subscribe failure test.
 * BAD HTTP message is removing device.
 **/
void SSM_UPNP_TEST_Client_SubscribeExFailure_BAD_HTTPMSG(void)
{
    SYSTEM_STATUS status;
      SSM_UPNP_ClientHdl client_handle_1 = SSM_UPNP_CLIENT_HANDLE_INVALID;
      SSM_UPNP_ListenerHdl upnp_listener_hdl[SSM_UPNP_TEST_LISTENER_MAX];
      SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_SubscribeExFailure_BAD_HTTPMSG"));

      g_SSM_UPNP_TEST_device_udn = (char *)g_test_client_root_device_udn[1];
      g_sync_ssm_upnp_ptr->msearch_count = 0;

      SSM_UPNP_TEST_MSearch_Sem_Init();

      status = SSM_UPNP_TEST_Init_RecordMem();
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      /*Register listener with SSM to receive UPnP start/stop event*/
      status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      /*Register listener with SSM to receive Enable/Disable event */
      status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
              &upnp_listener_hdl[0],
              SSM_UPNP_TEST_Status_callback,
              SSM_UPNP_TEST_LISTENER_TAG_1);

      status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);


      printf("Waiting on client create\n");
      status = SSM_UPNP_Client_Create(&client_handle_1);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);


      printf("Waiting on upnp start\n");
      status = SSM_UPNP_Start();
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
      SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

      status = SSM_UPNP_Enable();
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
      SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);


      printf("Waiting on upnp enable\n");
      status = SSM_UPNP_Client_Enable(client_handle_1);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);


      SSM_UPNP_TEST_DBG_INFO(("Clients monitor services test"));

      /*Monitor device MediaServer with version 2*/
      status = SSM_Test_Client_MonitorServices(client_handle_1,
                                               SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                               "MediaServer",
                                               2U,
                                               "sampleservice1",
                                               true);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      /*Wait MSearch response*/

      printf("===> Waiting on m-search\n");
      SSM_UPNP_TEST_Wait_MSearch();
      SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client1"));
      SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
      SSM_UPNP_TEST_Client_MSearchResponse_send();

      printf("===> Waiting on monitor search\n");
      SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

      /*
       at this point service info 0,1,2 are on the device 0,1 are on client1
      */

      /*##########################################################################################*/
      SSM_UPNP_TEST_DBG_INFO(("Subscription autorenewal_failure case test "));
      SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_SUB_FAIL);
      /*##########################################################################################*/
      f_num_callback = 1;

      SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_UNKNOWN);
      status = SSM_UPNP_Client_SubscribeServiceEventsEx(client_handle_1, f_test_subscribed_service_info[1].service_handle,
                                                      0U, SSM_UPNP_TEST_Client_Event_cb, SSM_UPNP_TEST_Client_Error_cb);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      SSM_UPNP_TEST_DBG_INFO(("The subscription itself however will fail, causing the device (and therefore all services) to be removed"));

      printf("==> The subscription itself however will fail, causing the device (and therefore all services) to be removed");

      SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();


      printf("==> done");

      SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_SOCKET);
      /*##########################################################################################*/
      f_SSM_UPNP_TEST_type = TEST_NOT_PRESENT;
      SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_SUB_FAIL);
      /*##########################################################################################*/
      SSM_UPNP_TEST_DBG_INFO(("Shutdown"));

      status = SSM_UPNP_Client_Disable(client_handle_1);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_Client_Destroy(client_handle_1);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

      status = SSM_UPNP_TEST_Term_CheckMem();
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
}


/**
 * @brief SSM UPNP Client subscribe test
 **/
void SSM_UPNP_TEST_Client_Subscribe2ndFailure(void)
{
    SYSTEM_STATUS status;
      SSM_UPNP_ClientHdl client_handle_1 = SSM_UPNP_CLIENT_HANDLE_INVALID;
      SSM_UPNP_ClientHdl client_handle_2 = SSM_UPNP_CLIENT_HANDLE_INVALID;
      SSM_UPNP_ListenerHdl upnp_listener_hdl[SSM_UPNP_TEST_LISTENER_MAX];
      SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_Subscribe2ndFailure"));

      g_SSM_UPNP_TEST_device_udn = (char *)g_test_client_root_device_udn[1];
      g_sync_ssm_upnp_ptr->msearch_count = 0;

      SSM_UPNP_TEST_MSearch_Sem_Init();

      status = SSM_UPNP_TEST_Init_RecordMem();
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      /*Register listener with SSM to receive UPnP start/stop event*/
      status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      /*Register listener with SSM to receive Enable/Disable event */
      status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
              &upnp_listener_hdl[0],
              SSM_UPNP_TEST_Status_callback,
              SSM_UPNP_TEST_LISTENER_TAG_1);

      status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      SSM_UPNP_TEST_DBG_INFO(("Test1: multi-clients creation and destroy"));

      SSM_UPNP_TEST_DBG_INFO(("Test2: Create client2 when client1 enabled"));

      status = SSM_UPNP_Client_Create(&client_handle_1);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_Client_Create(&client_handle_2);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_Start();
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
      SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

      status = SSM_UPNP_Enable();
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
      SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

      status = SSM_UPNP_Client_Enable(client_handle_1);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_Client_Enable(client_handle_2);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      SSM_UPNP_TEST_DBG_INFO(("Test2 finished"));

      SSM_UPNP_TEST_DBG_INFO(("Test3: Clients monitor services test"));

      /*Monitor device MediaServer with version 2*/
      status = SSM_Test_Client_MonitorServices(client_handle_1,
                                               SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                               "MediaServer",
                                               2U,
                                               "sampleservice1",
                                               true);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      /*Wait MSearch response*/
      SSM_UPNP_TEST_Wait_MSearch();
      SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client1"));
      SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
      SSM_UPNP_TEST_Client_MSearchResponse_send();
      SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

      /*Wait MSearch timeout event*/
      SSM_UPNP_TEST_Wait_MSearch();
      SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client1"));
      SSM_UPNP_TEST_Client_MSearchTimeout_send();

      /*Monitor device MediaServer with version 2*/
      status = SSM_Test_Client_MonitorServices(client_handle_2,
                                               SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                               "MediaServer",
                                               2U,
                                               "sampleservice1",
                                               true);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      /*Wait MSearch response*/
      SSM_UPNP_TEST_Wait_MSearch();
      SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client2"));
      SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
      SSM_UPNP_TEST_Client_MSearchResponse_send();
      SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

      /*Wait MSearch timeout event*/
      SSM_UPNP_TEST_Wait_MSearch();
      SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client2"));
      SSM_UPNP_TEST_Client_MSearchTimeout_send();

      /*##########################################################################################*/
      SSM_UPNP_TEST_DBG_INFO(("Test callback are called for other services"));
      SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_UNKNOWN);

      status = SSM_UPNP_Client_SubscribeServiceEventsEx(client_handle_1, f_test_subscribed_service_info[0].service_handle,
              0U, SSM_UPNP_TEST_Client_Event_cb, SSM_UPNP_TEST_Client_Error_cb);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_Client_SubscribeServiceEventsEx(client_handle_2, f_test_subscribed_service_info[0].service_handle,
              0U, SSM_UPNP_TEST_Client_Event_cb, SSM_UPNP_TEST_Client_Error_cb);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      SSM_UPNP_TEST_DBG_INFO(("Test3: generate autorenewal unknown"));
      SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_UNKNOWN);
      (void)SSM_UPNP_TEST_Client_SendEvent();

      SSM_UPNP_TEST_DBG_INFO(("Test3: should get a callback for each client"));
      (void)sem_wait(&f_upnp_error_cb_sem);
      (void)sem_wait(&f_upnp_error_cb_sem);
      CU_ASSERT_EQUAL(f_upnp_error_cb_value, SYSTEM_EXCEPTION_TYPE_UPNP_INTERNAL_ERROR);

      SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_UNKNOWN);
      /*##########################################################################################*/
      SSM_UPNP_TEST_DBG_INFO(("Shutdown"));

      status = SSM_UPNP_Client_Disable(client_handle_1);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_Client_Destroy(client_handle_1);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_Client_Disable(client_handle_2);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_Client_Destroy(client_handle_2);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

      status = SSM_UPNP_TEST_Term_CheckMem();
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
}

/**
 * @brief SSM UPNP Client subscribe test
 **/
void SSM_UPNP_TEST_Client_SubscribeAutorenewFailure(void)
{
    SYSTEM_STATUS status;
      SSM_UPNP_ClientHdl client_handle_1 = SSM_UPNP_CLIENT_HANDLE_INVALID;
      SSM_UPNP_ClientHdl client_handle_2 = SSM_UPNP_CLIENT_HANDLE_INVALID;
      SSM_UPNP_ListenerHdl upnp_listener_hdl[SSM_UPNP_TEST_LISTENER_MAX];
      SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_SubscribeAutorenewFailure"));

      g_SSM_UPNP_TEST_device_udn = (char *)g_test_client_root_device_udn[1];
      g_sync_ssm_upnp_ptr->msearch_count = 0;

      SSM_UPNP_TEST_MSearch_Sem_Init();

      status = SSM_UPNP_TEST_Init_RecordMem();
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      /*Register listener with SSM to receive UPnP start/stop event*/
      status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      /*Register listener with SSM to receive Enable/Disable event */
      status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
              &upnp_listener_hdl[0],
              SSM_UPNP_TEST_Status_callback,
              SSM_UPNP_TEST_LISTENER_TAG_1);

      status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      SSM_UPNP_TEST_DBG_INFO(("Create clients"));

      status = SSM_UPNP_Client_Create(&client_handle_1);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
      status = SSM_UPNP_Client_Create(&client_handle_2);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_Client_Enable(client_handle_1);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
      status = SSM_UPNP_Client_Enable(client_handle_2);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_Start();
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
      SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

      status = SSM_UPNP_Enable();
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
      SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

      SSM_UPNP_TEST_DBG_INFO(("Monitor services"));

      /*Monitor device MediaServer with version 2*/
      status = SSM_Test_Client_MonitorServices(client_handle_1,
                                               SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                               "MediaServer",
                                               2U,
                                               "sampleservice1",
                                               true);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      /*Wait MSearch response*/
      SSM_UPNP_TEST_Wait_MSearch();
      SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client1"));
      SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
      SSM_UPNP_TEST_Client_MSearchResponse_send();
      SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

      /*Wait MSearch timeout event*/
      SSM_UPNP_TEST_Wait_MSearch();
      SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client1"));
      SSM_UPNP_TEST_Client_MSearchTimeout_send();

      /*Monitor device MediaServer with version 2*/
      status = SSM_Test_Client_MonitorServices(client_handle_2,
                                               SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                               "MediaServer",
                                               2U,
                                               "sampleservice2",
                                               true);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      /*Wait MSearch response*/
      SSM_UPNP_TEST_Wait_MSearch();
      SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response for client2"));
      SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
      SSM_UPNP_TEST_Client_MSearchResponse_send();
      SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

      /*Wait MSearch timeout event*/
      SSM_UPNP_TEST_Wait_MSearch();
      SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client2"));
      SSM_UPNP_TEST_Client_MSearchTimeout_send();

      /*
       at this point service info 0,1,2 are on the device 0,1 are on client1
       first check that you can't subscribe twice on 0
       then that you can subscribe and unsubscribe then subscribe on 1
       subscribe to 2
       generate the unknown error this can really only be checked by looking at the log file
           the sleep allows callbacks if they were going to happen
       generate the unaccepted error on 1
       generate the bad response error on 2
       generate the socket error with 0
       each should have one call back
      */
      /*##########################################################################################*/
      SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_UNKNOWN);
      status = SSM_UPNP_Client_SubscribeServiceEventsEx(client_handle_2,
              f_test_subscribed_service_info[2].service_handle,
              0U,
              SSM_UPNP_TEST_Client_Event_cb, SSM_UPNP_TEST_Client_Error_cb);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      SSM_UPNP_TEST_DBG_INFO(("Test3: generate autorenewal unknown"));
      (void)SSM_UPNP_TEST_Client_SendEvent();

      (void)sem_wait(&f_upnp_error_cb_sem);
      CU_ASSERT_EQUAL(f_upnp_error_cb_value, SYSTEM_EXCEPTION_TYPE_UPNP_INTERNAL_ERROR);

      SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_UNKNOWN);

      status = SSM_UPNP_Client_UnSubscribeServiceEvents(client_handle_2, f_test_subscribed_service_info[2].service_handle);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
      /*##########################################################################################*/
      SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_SOCKET);
      status = SSM_UPNP_Client_SubscribeServiceEventsEx(client_handle_1,
              f_test_subscribed_service_info[0].service_handle,
              0U,
              SSM_UPNP_TEST_Client_Event_cb, SSM_UPNP_TEST_Client_Error_cb);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      SSM_UPNP_TEST_DBG_INFO(("Test3: generate autorenewal socket"));

      /* each client should receive a callback, as all services are removed */
      f_num_callback = 2;
      (void)SSM_UPNP_TEST_Client_SendEvent();

      SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

      SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_SOCKET);
      f_SSM_UPNP_TEST_type = TEST_NOT_PRESENT;
      /*##########################################################################################*/
      SSM_UPNP_TEST_DBG_INFO(("Shutdown"));

      status = SSM_UPNP_Client_Disable(client_handle_1);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_Client_Destroy(client_handle_1);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_Client_Disable(client_handle_2);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      status = SSM_UPNP_Client_Destroy(client_handle_2);
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

      SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

      status = SSM_UPNP_TEST_Term_CheckMem();
      CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
}

void SSM_UPNP_TEST_Client_EmbeddedDevice(void)
{
    SYSTEM_STATUS status;
    SSM_UPNP_ClientHdl client_handle_1 = SSM_UPNP_CLIENT_HANDLE_INVALID;
    SSM_UPNP_ListenerHdl upnp_listener_hdl[SSM_UPNP_TEST_LISTENER_MAX];

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_EmbeddedDevice"));
    SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_EMBEDDED_DEVICE_TEST);

    SSM_UPNP_TEST_MSearch_Sem_Init();

    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Register listener with SSM to receive UPnP start/stop event*/
    status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Register listener with SSM to receive Enable/Disable event */
    status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
            &upnp_listener_hdl[0],
            SSM_UPNP_TEST_Status_callback,
            SSM_UPNP_TEST_LISTENER_TAG_1);

    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Set MAC address*/
    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Create(&client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Enable(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    status = SSM_Test_Client_MonitorServices(client_handle_1,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_Test_Client_MonitorServices(client_handle_1,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "WANDevice",
                                             1U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_Test_Client_MonitorServices(client_handle_1,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "WANConnectionDevice",
                                             1U,
                                             "WANIPConnection",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    g_sync_ssm_upnp_ptr->msearch_count = 1U; /* All 3 are done in one response send
                                      since "f_client_embedded_device_test == true" */
    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_DBG_INFO(("Discard service on embedded device"));
    status = SSM_UPNP_Client_DiscardService(client_handle_1,
                                            f_test_subscribed_service_info[1].service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Rescan service: 1st"));

    status = SSM_Test_ClientRescanServices(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    f_num_monitor_services = 1U;

    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_RESCAN);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_DBG_INFO(("Sending BYEBEY message"));
    f_num_monitor_services = 1;
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_CB_COUNT);
    SSM_UPNP_TEST_MOCK_UpnpUnRegisterRootDevice();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();
    (void) sleep(1U);
    SSM_UPNP_TEST_Client_ReleaseXML(client_handle_1);
    SSM_UPNP_TEST_Data_CleanUp();

    SSM_UPNP_TEST_DBG_INFO(("Rescan service: 2nd"));

    status = SSM_Test_ClientRescanServices(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
     f_num_monitor_services = 1;

    SSM_UPNP_TEST_Wait_MSearch();

    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_RESCAN);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_DBG_INFO(("Invoke action on embedded device"));

    (void)sem_init(&g_client_action_sem, (int32_t)0, 0U);

    status = SSM_UPNP_TEST_Client_Action_Invoke("PowerOn",
                                                f_test_subscribed_service_info[1].service_type,
                                                client_handle_1,
                                                f_test_subscribed_service_info[1].service_handle,
                                                SSM_UPNP_TEST_Client_Action_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SEM_WAIT_IF_OK(&g_client_action_sem)
    (void)sem_destroy(&g_client_action_sem);
    CU_ASSERT_EQUAL(f_cb_error_code,SSM_UPNP_SOAP_E_ACTION_SUCCESS);
    g_SSM_UPNP_TEST_device_udn = (char *)g_test_root_device_udn[1];


    SSM_UPNP_TEST_DBG_INFO(("Subscribe sampleservice1 on embedded device"));


    status = SSM_UPNP_Client_SubscribeServiceEvents(client_handle_1,
                                                    f_test_subscribed_service_info[1].service_handle,
                                                    0U,
                                                    SSM_UPNP_TEST_Client_Event_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Send eventing message*/
    (void)SSM_UPNP_TEST_Client_SendEvent();
    (void)sem_wait(&f_upnp_event_sem);


    f_num_monitor_services = 1;
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_CB_COUNT);
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();
    status = SSM_UPNP_Client_Destroy(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_Client_ReleaseXML(client_handle_1);

    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_EMBEDDED_DEVICE_TEST);

    SSM_UPNP_TEST_MSearch_Sem_Destroy();

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/**
 * @brief SSM UPNP Client interface test: Multiple UPnP root device discovery
 **/
static void SSM_UPNP_TEST_Client_MultiRootDevice(void)
{
    SYSTEM_STATUS status;
    SSM_UPNP_ClientHdl client_handle_1 = SSM_UPNP_CLIENT_HANDLE_INVALID;
    SSM_UPNP_ListenerHdl upnp_listener_hdl[SSM_UPNP_TEST_LISTENER_MAX];

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_MultiRootDevice"));

    SSM_UPNP_TEST_MSearch_Sem_Init();

    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Register listener with SSM to receive UPnP start/stop event*/
    status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Register listener with SSM to receive Enable/Disable event */
    status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
            &upnp_listener_hdl[0],
            SSM_UPNP_TEST_Status_callback,
            SSM_UPNP_TEST_LISTENER_TAG_1);

    f_num_callback = 10U;  /* this test cannot guarantee the number callbacks so set it so
                              it has no unexpected callbacks and posts no semaphores */

    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Client_Create(&client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_Test_Client_MonitorServices(client_handle_1,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             NULL, /* 3 services to fill up download array */
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    status = SSM_UPNP_Client_Enable(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MediaServer MSearch response for client1 returning after device download"));

    g_sync_ssm_upnp_ptr->async_steps = 2U;
    SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_MULTI_ROOTDEVICE1);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_MULTI_ROOTDEVICE1);

    status = SSM_Test_Client_MonitorServices(client_handle_1,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaRenderer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    g_sync_ssm_upnp_ptr->async_steps = 0U;
    SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_MULTI_ROOTDEVICE0);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_MULTI_ROOTDEVICE0);

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MediaRenderer MSearch timeout event for client1"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    status = SSM_UPNP_TEST_Client_Action_Invoke("PowerOn",
                                                f_test_subscribed_service_info[0].service_type,
                                                client_handle_1,
                                                f_test_subscribed_service_info[0].service_handle,
                                                SSM_UPNP_TEST_Client_Action_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Disable(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_Client_ReleaseXML(client_handle_1);

    status = SSM_UPNP_Client_Destroy(client_handle_1);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_MSearch_Sem_Destroy();

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/*
 reducing the number of messages available forces the tests to use the pending download list
 the multi root device test will generate a rare message when a device gets added to this list
 by reducing g_sync_ssm_upnp_ptr->async_steps the client_disable will happen at different stages of the download process

 currently this test is simply to check no memory is lost and that things are done gracefully
*/
void SSM_UPNP_TEST_StressAsyncDownload(void)
{
    uint32_t steps;
    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_StressAsyncDownload"));

    SSM_UPNP_TEST_DBG_INFO(("Stress test max 4 concurrent messages"));
    strcpy(g_sync_ssm_upnp_ptr->ssm_upnp_cfg,"async_download4.cfg");

    SSM_UPNP_TEST_Client_Interface_Test3(0U,false);    /* check test is working */
    SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_DONT_UNREG_CLIENT);
    SSM_UPNP_TEST_Client_Interface_Test3(0U,false);    /* repeat but with special upnp disable */
    SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_DONT_UNREG_CLIENT);

    steps = 4U;
    while( --steps )
    {
        SSM_UPNP_TEST_Client_Interface_Test3(steps,false);
    }

    SSM_UPNP_TEST_DBG_INFO(("Stress test max 3 concurrent messages"));
    strcpy(g_sync_ssm_upnp_ptr->ssm_upnp_cfg,"async_download3.cfg");
    SSM_UPNP_TEST_Client_MultiRootDevice();

    steps = 4U;
    while( --steps )
    {
        SSM_UPNP_TEST_Client_Interface_Test3(steps,false);
    }

    SSM_UPNP_TEST_DBG_INFO(("Stress test max 2 concurrent messages"));
    strcpy(g_sync_ssm_upnp_ptr->ssm_upnp_cfg,"async_download2.cfg");
    SSM_UPNP_TEST_Client_MultiRootDevice();

    SSM_UPNP_TEST_Client_Interface_Test3(2U,true); /* chosen as a failing example */

    steps = 4U;
    while( --steps )
    {
        SSM_UPNP_TEST_Client_Interface_Test3(steps,false);
    }

    SSM_UPNP_TEST_DBG_INFO(("Stress test max 1 concurrent messages"));
    strcpy(g_sync_ssm_upnp_ptr->ssm_upnp_cfg,"async_download1.cfg");
    SSM_UPNP_TEST_Client_MultiRootDevice();

    steps = 4U;
    while( --steps )
    {
        SSM_UPNP_TEST_Client_Interface_Test3(steps,false);
    }

    strcpy(g_sync_ssm_upnp_ptr->ssm_upnp_cfg,"ssm_upnp.cfg");
    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/*Clean up service information mentained in internal data structure for testing*/
void SSM_UPNP_TEST_Data_CleanUp(void)
{
    size_t i;
    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Data_CleanUp"));

    for (i = 0U; i < f_test_subscribed_service_count; i++)
    {
        f_test_subscribed_service_info[i].xml_count = 0U;
        f_test_subscribed_service_info[i].xml = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
        f_test_subscribed_service_info[i].client_handle = SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID;
        f_test_subscribed_service_info[i].service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
        *f_test_subscribed_service_info[i].service_type = '\0';
        *f_test_subscribed_service_info[i].device_udn = '\0';
    }

    f_test_subscribed_service_count = 0U;

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

void SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_ClientHdl client_handle)
{
    size_t i;
    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_XML_Release"));

    for (i = 0U; i < f_test_subscribed_service_count; i++)
    {
        if ((f_test_subscribed_service_info[i].xml_count) &&
            ((client_handle == SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL) || (f_test_subscribed_service_info[i].client_handle == client_handle)))
        {
            SSM_UPNP_TEST_DBG_INFO(("client %d service %d xml count %d ",f_test_subscribed_service_info[i].client_handle,
                                                                    f_test_subscribed_service_info[i].service_handle,
                                                                    f_test_subscribed_service_info[i].xml_count));
            while( f_test_subscribed_service_info[i].xml_count-- )
            {
                (void)SSM_UPNP_Client_XMLRelease(f_test_subscribed_service_info[i].xml);
            }
            f_test_subscribed_service_info[i].xml_count = 0U;
        }
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/*Set up and enable an upnp client instance*/
bool SSM_UPNP_TEST_Client_SetUp(const char *device_type,
                                const char *service_type,
                                SSM_UPNP_Client_SubscribeServiceList_cb callback)
{
    SYSTEM_STATUS status;
    bool return_value = true;
    SSM_UPNP_ListenerHdl upnp_listener_hdl[SSM_UPNP_TEST_LISTENER_MAX];

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_SetUp"));

    if (sem_init(&f_ssm_upnp_test_sem, (int32_t)0, 0U) == 0)
    {
        status = SSM_UPNP_TEST_Init_RecordMem();
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

        /*Register listener with SSM to receive UPnP start/stop event*/
        status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

        /*Register listener with SSM to receive Enable/Disable event */
        status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
                &upnp_listener_hdl[0],
                SSM_UPNP_TEST_Status_callback,
                SSM_UPNP_TEST_LISTENER_TAG_1);

        status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

        status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

        status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

        status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                                 callback,
                                                 device_type,
                                                 2U,
                                                 service_type,
                                                 true);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

        status = SSM_UPNP_Start();
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

        status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

        status = SSM_UPNP_Enable();
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

        SSM_UPNP_TEST_DBG_INFO(("Wait MSearch response"));
        SSM_UPNP_TEST_Wait_MSearch();
        SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
        SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
        SSM_UPNP_TEST_Client_MSearchResponse_send();
        SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

        SSM_UPNP_TEST_DBG_INFO(("Wait MSearch timeout event"));
        SSM_UPNP_TEST_Wait_MSearch();
        SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
        SSM_UPNP_TEST_Client_MSearchTimeout_send();
    }
    else
    {
        return_value = false;
        CU_FAIL("Failed to create semaphore");
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(0);

    return return_value;
}

/*Unregister upnp client instance and terminate SSM UPNP interface*/
SYSTEM_STATUS SSM_UPNP_TEST_Client_CleanUp(void)
{
    SYSTEM_STATUS status;

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_CleanUp"));

    status = SSM_UPNP_Client_Disable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_Client_ReleaseXML(f_SSM_UPNP_TEST_clt_handle);

    status |= SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);


    status |= SSM_UPNP_TEST_Term_CheckMem();
    if (f_checks_off == false)
    {
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    }
    (void)sem_destroy(&f_ssm_upnp_test_sem);

    SSM_UPNP_TEST_DBG_FN_EXIT(status);

    return status;
}

/*Device re-advertisement success case test*/
void SSM_UPNP_TEST_Client_ReAdvertise(void)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_ReAdvertise"));

    f_SSM_UPNP_TEST_type = TEST_IF_PASS;

    /*Set up an UPNP client*/
    if (SSM_UPNP_TEST_Client_SetUp("MediaServer",
                                   "sampleservice1",
                                   SSM_UPNP_TEST_Client_SubscribeServiceList_cb) == true)
    {
        /*Wait to send out device re-advertisement message*/
        (void)sem_wait(&f_ssm_upnp_test_sem);
        SSM_UPNP_TEST_DBG_INFO(("got device re-advertisement semaphore!"));

        /*Send advertisement again*/
        SSM_UPNP_TEST_DBG_INFO(("Re-advertise device"));
        (void)SSM_UPNP_TEST_MOCK_UpnpSendAdvertisement();

        (void)sem_wait(&f_ssm_upnp_test_sem);
        SSM_UPNP_TEST_DBG_INFO(("got semaphore"));

        /*Clean up client registrations*/
        CU_ASSERT_EQUAL(SSM_UPNP_TEST_Client_CleanUp(),SSM_UPNP_STATUS_OK);
    }
    else
    {
        CU_FAIL("SSM_UPNP_TEST_Client_ReAdvertise test - FAILED");
    }

    f_SSM_UPNP_TEST_type = TEST_NOT_PRESENT;

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/* Device removal / reappearance success case */
void SSM_UPNP_TEST_Client_ReadvertiseWithDifferentPort(void)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_ReadvertiseWithDifferentPort"));

    f_SSM_UPNP_TEST_type = TEST_IF_DIFF;

    /*Set up an UPNP client*/
    if (SSM_UPNP_TEST_Client_SetUp("MediaServer",
                                   "sampleservice1",
                                   SSM_UPNP_TEST_Client_SubscribeServiceList_cb) == true)
    {
        /*Wait to send out device re-advertisement message*/
        (void)sem_wait(&f_ssm_upnp_test_sem);
        SSM_UPNP_TEST_DBG_INFO(("got device re-advertisement semaphore!"));


        SSM_UPNP_TEST_DBG_INFO(("Removing device"));
        f_num_monitor_services = 1U;
        SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_CB_COUNT);
        (void )SSM_UPNP_TEST_MOCK_UpnpUnRegisterRootDevice();
        SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

        /*Wait for that to be done */

        (void)sem_wait(&f_ssm_upnp_test_sem);
        SSM_UPNP_TEST_DBG_INFO(("got device removed semaphore!"));

        SSM_UPNP_TEST_DBG_INFO(("Readvertise with different URL"));
        f_num_monitor_services = 1U;
        SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_CB_COUNT);
        (void)SSM_UPNP_TEST_MOCK_UpnpSendAdvertisement();
        SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

        (void)sem_wait(&f_ssm_upnp_test_sem);
        SSM_UPNP_TEST_DBG_INFO(("got semaphore"));

        /*Clean up client registrations*/
        CU_ASSERT_EQUAL(SSM_UPNP_TEST_Client_CleanUp(),SSM_UPNP_STATUS_OK);
    }
    else
    {
        CU_FAIL("SSM_UPNP_TEST_Client_ReAdvertise test - FAILED");
    }

    f_SSM_UPNP_TEST_type = TEST_NOT_PRESENT;

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}


/*Device/action response timeout test*/
void SSM_UPNP_TEST_Client_Timeout(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SYSTEM_EXCEPTION_Type the_exception = SYSTEM_EXCEPTION_TYPE_UNDEF;
    struct timespec before_actions;
    struct timespec before;
    struct timespec after;
    int msec;

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Client_Timeout"));

    SSM_UPNP_TEST_DBG_INFO(("Device timeout test starting..."));

    f_SSM_UPNP_TEST_type = TEST_IF_FAIL;

    if (SSM_UPNP_TEST_Client_SetUp("MediaServer",
                                   "sampleservice1",
                                   SSM_UPNP_TEST_Client_SubscribeServiceList_cb) == true)

    {
        f_num_monitor_services = 1;
        SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_CB_COUNT);
        SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();
        (void)sem_wait(&f_ssm_upnp_test_sem);
        SSM_UPNP_TEST_DBG_INFO(("got device timeout semaphore!"));

        /*Reset test type*/
        f_SSM_UPNP_TEST_type = TEST_NOT_PRESENT;

        /*Rescan network*/
        status = SSM_Test_ClientRescanServices(f_SSM_UPNP_TEST_clt_handle);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

        /*Wait MSearch response*/
         f_num_monitor_services = 1;
        SSM_UPNP_TEST_Wait_MSearch();
        SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
        (void)clock_gettime(CLOCK_REALTIME, &before_actions);
        /* Response_send causes device timeout to be set */
        SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_RESCAN);
        SSM_UPNP_TEST_Client_MSearchResponse_send();
        SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

        /*Wait MSearch timeout event*/
        SSM_UPNP_TEST_Wait_MSearch();
        SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
        SSM_UPNP_TEST_Client_MSearchTimeout_send();

        /*Action timeout test*/
        (void)sem_init(&g_client_action_sem, (int32_t)0, 0U);
        SSM_UPNP_TEST_SetActionFailureTest(true);

        /* Clear any outstanding exceptions */
        status = SSM_UPNP_Client_GetLastUpnpException(f_SSM_UPNP_TEST_clt_handle, &the_exception);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

        /* device timeout is 10 but async download now means it gets set earlier
           so action timeout is reduced from originally 9 to 7                     */
        status = SSM_UPNP_Client_SetActionTimeout(f_SSM_UPNP_TEST_clt_handle,7U);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        (void)clock_gettime(CLOCK_REALTIME, &before);
        status = SSM_UPNP_TEST_Client_Action_Invoke("Action_Invoke_Timeout3",
                                                    f_test_subscribed_service_info[2].service_type,
                                                    f_SSM_UPNP_TEST_clt_handle,
                                                    f_test_subscribed_service_info[2].service_handle,
                                                    SSM_UPNP_TEST_Client_Action_cb);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

        SEM_WAIT_IF_OK(&g_client_action_sem)
        (void)clock_gettime(CLOCK_REALTIME, &after);
        msec = SSM_UPNP_MSEC_DIFF(before.tv_sec,before.tv_nsec,after.tv_sec,after.tv_nsec);
        SSM_UPNP_TEST_DBG_INFO(("got action timeout semaphore after %d msecs",msec));
        CU_ASSERT_EQUAL(msec/1000, 7);
        CU_ASSERT_EQUAL(f_cb_error_code,SSM_UPNP_SOAP_E_ACTION_TIMEOUT);

        f_num_monitor_services = 1;
        SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_NUM_MONITOR_SERVICES);
        status = SSM_UPNP_Client_SetActionTimeout(f_SSM_UPNP_TEST_clt_handle,SSM_UPNP_CLIENT_TIMEOUT_INVALID);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        (void)clock_gettime(CLOCK_REALTIME, &before);
        status = SSM_UPNP_TEST_Client_Action_Invoke("Action_Invoke_Timeout4",
                                                    f_test_subscribed_service_info[2].service_type,
                                                    f_SSM_UPNP_TEST_clt_handle,
                                                    f_test_subscribed_service_info[2].service_handle,
                                                    SSM_UPNP_TEST_Client_Action_cb);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();


        status = SSM_UPNP_Client_GetLastUpnpException(f_SSM_UPNP_TEST_clt_handle, &the_exception);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        SSM_UPNP_TEST_DBG_INFO(("UPNP exception = %d", the_exception));
        CU_ASSERT_EQUAL(the_exception, SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_501_ACTION_FAILED);
        status = SSM_UPNP_Client_GetLastUpnpException(f_SSM_UPNP_TEST_clt_handle, &the_exception);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        CU_ASSERT_EQUAL(the_exception, SYSTEM_EXCEPTION_TYPE_UNDEF);

        SSM_UPNP_TEST_SetActionFailureTest(false);

        SEM_WAIT_IF_OK(&g_client_action_sem)
        (void)clock_gettime(CLOCK_REALTIME, &after);
        msec = SSM_UPNP_MSEC_DIFF(before.tv_sec,before.tv_nsec,after.tv_sec,after.tv_nsec);
        SSM_UPNP_TEST_DBG_INFO(("got action timeout semaphore after %d msecs",msec));
        /* this should happen on device timeout and not invoke timeout */
        msec = SSM_UPNP_MSEC_DIFF(before_actions.tv_sec,before_actions.tv_nsec,after.tv_sec,after.tv_nsec);
        SSM_UPNP_TEST_DBG_INFO(("device timeout after %d msecs",msec));
        CU_ASSERT_TRUE(msec/1000 >= SSM_UPNP_TEST_DEVICE_TIMEOUT_TIME);
        CU_ASSERT_EQUAL(f_cb_error_code,SSM_UPNP_SOAP_E_ACTION_FAILED);

        (void)sem_destroy(&g_client_action_sem);

        SSM_UPNP_TEST_DBG_INFO(("Action timeout test finished"));

        CU_ASSERT_EQUAL(SSM_UPNP_TEST_Client_CleanUp(),SSM_UPNP_STATUS_OK);
    }

    f_SSM_UPNP_TEST_type = TEST_NOT_PRESENT;

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}


void SSM_UPNP_TEST_Device_Client_Interface(void)
{
    SYSTEM_STATUS status;
    SYSTEM_EXCEPTION_Type the_exception = SYSTEM_EXCEPTION_TYPE_UNDEF;
    SSM_UPNP_ServiceHdl service_handle;
    SSM_UPNP_ServiceHdl sampleservice2_handle;
    char service_file_name[] = "sampleservice.xml";
    uint32_t poolfree_1, poolfree_2;
    char *names[] = { "name" };
    SSM_UPNP_ListenerHdl upnp_listener_hdl[SSM_UPNP_TEST_LISTENER_MAX];

    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Device_Client_Interface");


    g_client_device_test = true;
    SSM_UPNP_TEST_MSearch_Sem_Init();
    (void)sem_init(&g_client_action_sem, (int32_t)0, 0U);

    /* Test error handling when UPNP has not been initialized */
    status = SSM_UPNP_Device_Service_GetStateVariablesAsStrings(0U, 1U, names, NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Device_Destroy(0U);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_Service_GetStateVariablesAsXML(0U, 1U, names, NULL);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    /*Set network address for UPNP interface*/
    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Set MAC address*/
    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_RootDevice_SetProperty();

    /*Register listener with SSM to receive UPnP start/stop event*/
    status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_UPNP_START_STOP_CALLBACK);

    /*Register listener with SSM to receive Enable/Disable event */
    status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
            &upnp_listener_hdl[0],
            SSM_UPNP_TEST_Status_callback,
            SSM_UPNP_TEST_LISTENER_TAG_1);

    SSM_UPNP_TEST_DBG_INFO(("Test1: Single service/client test"));

    SSM_UPNP_TEST_DBG_INFO(("Create device and service..."));

    /*Create an UPNP device*/
    status = SSM_UPNP_Device_Create(&g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Create a sample service on the sample UPNP device*/
    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            "scm_cds.xml",
                                            "sampleservice1",
                                            1U,
                                            &service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_DBG_INFO(("Create second service, sampleservice2"));

    status = SSM_UPNP_Device_CreateServiceEx( g_SSM_UPNP_TEST_dev_handle,
                                            service_file_name,
                                            g_device_domain,
                                            "sampleservice2",
                                            1U,
                                            &sampleservice2_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Add sync callback on action PowerOn*/
    status = SSM_UPNP_Device_ServiceAction_AddSyncCallback(sampleservice2_handle,
                                                           NULL,
                                                           SSM_UPNP_TEST_Device_Action_Poweron);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Create client..."));

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);


    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice2",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Start UPnP stack..."));

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("SPM enables device and client..."));

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("SCM enables client"));
    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("SCM enables device"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_SEND);
    status = SSM_UPNP_Device_Enable(g_SSM_UPNP_TEST_dev_handle, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_Client_MSearchResponse_send();

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    (void)SSM_UPNP_TEST_MOCK_UpnpSendAdvertisement();

    SSM_UPNP_TEST_DBG_INFO(("Invoke action..."));

    SSM_UPNP_TEST_SetActionFailureTest(false);
    SSM_UPNP_TEST_StringCopy(f_SSM_UPNP_TEST_action_table[0].service_type, "urn:schemas-upnp-org:service:sampleservice2:1", (size_t)SSM_UPNP_TEST_SERVICE_TYPE_MAXLEN - 1U);

    poolfree_1 = SSM_UPNP_TEST_GetUpnPMemorySize();
    SSM_UPNP_TEST_DBG_INFO(("poolfree_1:%d", poolfree_1));

    /*Set device UDN for action request*/
    g_SSM_UPNP_TEST_device_udn = (char *)g_test_client_root_device_udn[1];

    status = SSM_UPNP_TEST_Client_Action_Invoke("PowerOn",
                                                f_test_subscribed_service_info[0].service_type,
                                                f_SSM_UPNP_TEST_clt_handle,
                                                f_test_subscribed_service_info[0].service_handle,
                                                SSM_UPNP_TEST_Client_Action_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SEM_WAIT_IF_OK(&g_client_action_sem)
    CU_ASSERT_EQUAL(f_cb_error_code,SSM_UPNP_SOAP_E_ACTION_SUCCESS);

    poolfree_2 = SSM_UPNP_TEST_GetUpnPMemorySize();
    SSM_UPNP_TEST_DBG_INFO(("poolfree_2:%d", poolfree_2));

    /*Check memory pool*/
    /* CU_ASSERT_EQUAL(poolfree_1, poolfree_2); */

    SSM_UPNP_TEST_DBG_INFO(("Error action response test"));
    f_action_error_response = true;

    SSM_UPNP_TEST_SetActionFailureTest(false);
    SSM_UPNP_TEST_StringCopy(f_SSM_UPNP_TEST_action_table[0].service_type, "urn:schemas-upnp-org:service:sampleservice2:1", (size_t)SSM_UPNP_TEST_SERVICE_TYPE_MAXLEN - 1U);

    poolfree_1 = SSM_UPNP_TEST_GetUpnPMemorySize();
    SSM_UPNP_TEST_DBG_INFO(("poolfree_1:%d", poolfree_1));

    status = SSM_UPNP_TEST_Client_Action_Invoke("PowerOn",
                                                f_test_subscribed_service_info[0].service_type,
                                                f_SSM_UPNP_TEST_clt_handle,
                                                f_test_subscribed_service_info[0].service_handle,
                                                SSM_UPNP_TEST_Client_Action_cb);

    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SEM_WAIT_IF_OK(&g_client_action_sem)
    CU_ASSERT_EQUAL(f_cb_error_code,SSM_UPNP_SOAP_E_INVALID_ARGS);
    /*Parsed text from the result document*/
    CU_ASSERT_STRING_EQUAL("Invalid Args", f_cb_error_text);

    /*Free error text */
    (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_TEST_MemoryPoolHandle, f_action_error_text);

    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    poolfree_2 = SSM_UPNP_TEST_GetUpnPMemorySize();
    SSM_UPNP_TEST_DBG_INFO(("poolfree_2:%d", poolfree_2));

    /*Check memory pool*/
    CU_ASSERT_EQUAL(poolfree_1, poolfree_2);

    f_action_error_response = false;

    SSM_UPNP_TEST_DBG_INFO(("Discard all services"));

    status = SSM_UPNP_Client_DiscardService(f_SSM_UPNP_TEST_clt_handle,
                                            f_test_subscribed_service_info[0].service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Test1 finished"));

    SSM_UPNP_TEST_DBG_INFO(("Test2: Multiple services and single client test"));

    SSM_UPNP_TEST_DBG_INFO(("Monitor sampleservice1"));

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Monitor sampleservice2"));

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice2",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Monitor sampleservice2 again"));

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice2",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    f_num_monitor_services = 2;
    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_CB_COUNT);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_Client_ReleaseXML(f_SSM_UPNP_TEST_clt_handle);

    SSM_UPNP_TEST_DBG_INFO(("Rescan service..."));

    status = SSM_Test_ClientRescanServices(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

     f_num_monitor_services = 2;
    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_RESCAN);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_Client_ReleaseXML(f_SSM_UPNP_TEST_clt_handle);

    /*Discard 2nd service*/
    SSM_UPNP_TEST_DBG_INFO(("Discard all services on sample device..."));

    status = SSM_UPNP_Client_DiscardService(f_SSM_UPNP_TEST_clt_handle,
                                            f_test_subscribed_service_info[4].service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);


    status = SSM_UPNP_Client_DiscardService(f_SSM_UPNP_TEST_clt_handle,
                                            f_test_subscribed_service_info[5].service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_DiscardService(f_SSM_UPNP_TEST_clt_handle,
                                            f_test_subscribed_service_info[6].service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    poolfree_1 = SSM_UPNP_TEST_GetUpnPMemorySize();
    SSM_UPNP_TEST_DBG_INFO(("poolfree_1:%d", poolfree_1));


    SSM_UPNP_TEST_DBG_INFO(("Monitor services again"));

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice1",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             "sampleservice2",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    poolfree_2 = SSM_UPNP_TEST_GetUpnPMemorySize();
    SSM_UPNP_TEST_DBG_INFO(("poolfree_2:%d", poolfree_2));

    CU_ASSERT_EQUAL(poolfree_1, poolfree_2);

    SSM_UPNP_TEST_DBG_INFO(("Rescan services 2nd round..."));

    status = SSM_Test_ClientRescanServices(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    f_num_monitor_services = 2;

    /*Wait MSearch response*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_RESCAN);
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_Client_ReleaseXML(f_SSM_UPNP_TEST_clt_handle);

    SSM_UPNP_TEST_DBG_INFO(("SSM Client unregister monitor service list callback"));

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             NULL,
                                             "MediaServer",
                                             2U,
                                             "sampleservice2",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             NULL,
                                             "MediaServer",
                                             2U,
                                             "sampleservice2",
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Action PowerOn request test timing out"));

    SSM_UPNP_TEST_SetActionFailureTest(true);
    /* Clear any outstanding exceptions */
    status = SSM_UPNP_Client_GetLastUpnpException(f_SSM_UPNP_TEST_clt_handle, &the_exception);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_TEST_Client_Action_Invoke("PowerOn",
                                                f_test_subscribed_service_info[9].service_type,
                                                f_SSM_UPNP_TEST_clt_handle,
                                                f_test_subscribed_service_info[9].service_handle,
                                                SSM_UPNP_TEST_Client_Action_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SEM_WAIT_IF_OK(&g_client_action_sem)
    CU_ASSERT_EQUAL(f_cb_error_code,SSM_UPNP_SOAP_E_ACTION_TIMEOUT);

    status = SSM_UPNP_Client_GetLastUpnpException(f_SSM_UPNP_TEST_clt_handle, &the_exception);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_DBG_INFO(("UPNP exception = %d", the_exception));
    CU_ASSERT_EQUAL(the_exception, SYSTEM_EXCEPTION_TYPE_UPNP_TIMEDOUT);
    status = SSM_UPNP_Client_GetLastUpnpException(f_SSM_UPNP_TEST_clt_handle, &the_exception);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_EQUAL(the_exception, SYSTEM_EXCEPTION_TYPE_UNDEF);

    SSM_UPNP_TEST_SetActionFailureTest(false);

    /*Reset flag*/
    g_SSM_UPNP_TEST_device_udn = (char *)g_test_root_device_udn[1];

    /*Memory check*/
    CU_ASSERT_EQUAL(poolfree_1, poolfree_2);

    SSM_UPNP_TEST_DBG_INFO(("Disable device and client while action invoking"));

    f_num_monitor_services = 2U;
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_CB_COUNT);
    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();
    SSM_UPNP_TEST_Client_ReleaseXML(f_SSM_UPNP_TEST_clt_handle);
    status = SSM_UPNP_Stop();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_STOP_UPNP);

    status = SSM_UPNP_UnRegisterUPnPListener(f_test_scm_upnp_startstop_hdl);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    f_SSM_UPNP_TEST_start_stop_cb_flag = false;

    status = SSM_UPNP_Device_Disable(g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Destroy service*/
    status = SSM_UPNP_Device_DestroyService(service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_DestroyService(sampleservice2_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_Destroy(g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Disable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_Client_ReleaseXML(f_SSM_UPNP_TEST_clt_handle);

    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    (void)sem_destroy(&g_client_action_sem);
    SSM_UPNP_TEST_MSearch_Sem_Destroy();

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
}

void SSM_UPNP_TEST_X_Config_Manifest_Element(void)
{
    SYSTEM_STATUS status;
    SSM_UPNP_ServiceHdl service_handle;
    SSM_UPNP_ServiceHdl sampleservice2_handle;
    char service_file_name[] = "sampleservice.xml";
    char device_uuid[SSM_UPNP_TEST_DEVICE_UDN_SIZE] = "";

    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_X_Config_Manifest_Element");

    /* Init uPNP */
    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Set network address for UPNP interface*/
    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Set MAC address*/
    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /* Set Properties */
    SSM_UPNP_TEST_RootDevice_SetProperty();

    /*Create an UPNP device*/
    status = SSM_UPNP_Device_CreateEx2(SSM_UPNP_DEVICETYPE_xNDS_PRODUCT_REMOTE_UI_SERVER, &g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    /*Destroy*/
    status = SSM_UPNP_Device_Destroy(g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Create a different one*/
    status = SSM_UPNP_Device_CreateEx2(SSM_UPNP_DEVICETYPE_xNDS_PRODUCT_MEDIA_SERVER, &g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Create a sample service on the sample UPNP device*/
    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            "scm_cds.xml",
                                            "sampleservice1",
                                            1U,
                                            &service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_DBG_INFO(("Create second service, sampleservice2"));

    status = SSM_UPNP_Device_CreateServiceEx( g_SSM_UPNP_TEST_dev_handle,
                                            service_file_name,
                                            g_device_domain,
                                            "sampleservice2",
                                            1U,
                                            &sampleservice2_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Start UPnP stack..."));
    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("SPM enables device and client..."));
    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    /*********************************/
    /* test that X Mafifest is added */
    SSM_UPNP_TEST_SetTestForX_NDS(1U);
    SSM_UPNP_TEST_RootDevice_SetProperty_X_NDS(SSM_UPNP_DevicePropertyType_X_NDS_Configuration_Manifest, "http://test.url.com:456/iam/a/test.xml");
    /* SSM_UPNP_DevicePropertyType_X_NDS_Device_Type should have been set to FusionGateway */

    status = SSM_UPNP_Device_Enable(g_SSM_UPNP_TEST_dev_handle, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /* disable device */
    status = SSM_UPNP_Device_Disable(g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*****************************/
    /* Test that dev type is added */
    SSM_UPNP_TEST_SetTestForX_NDS(2U);
    SSM_UPNP_TEST_RootDevice_SetProperty_X_NDS(SSM_UPNP_DevicePropertyType_X_NDS_Configuration_Manifest, "");
    /* SSM_UPNP_DevicePropertyType_X_NDS_Device_Type should have been set to FusionGateway */

    status = SSM_UPNP_Device_Enable(g_SSM_UPNP_TEST_dev_handle, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*******************************************************/
    /* Tests for the SSM_UPNP_Device_GetDeviceUDN function */
    status = SSM_UPNP_Device_GetDeviceUDN( SSM_UPNP_DEVICETYPE_xNDS_PRODUCT_MEDIA_SERVER, device_uuid );
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_DBG_INFO(("device_type = '%s' device_uuid = '%s'", SSM_UPNP_DEVICETYPE_xNDS_PRODUCT_MEDIA_RENDERER, device_uuid));

    status = SSM_UPNP_Device_GetDeviceUDN( "Undefined_DeviceType", device_uuid );
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    /* disable device */
    status = SSM_UPNP_Device_Disable(g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /********************************/
    /* Destroy FusionGateway Device */
    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

    status = SSM_UPNP_Stop();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_DestroyService(service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_DestroyService(sampleservice2_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_Destroy(g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Create an UPNP device*/
    status = SSM_UPNP_Device_CreateEx2(SSM_UPNP_DEVICETYPE_xNDS_PRODUCT_MEDIA_RENDERER, &g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Create a sample service on the sample UPNP device*/
    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            "scm_cds.xml",
                                            "sampleservice1",
                                            1U,
                                            &service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_DBG_INFO(("Create second service, sampleservice2"));

    status = SSM_UPNP_Device_CreateServiceEx( g_SSM_UPNP_TEST_dev_handle,
                                            service_file_name,
                                            g_device_domain,
                                            "sampleservice2",
                                            1U,
                                            &sampleservice2_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Start UPnP stack..."));
    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("SPM enables device and client..."));
    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /******************************/
    /* Test that chip id is added */
    SSM_UPNP_TEST_SetTestForX_NDS(3U);
    SSM_UPNP_TEST_RootDevice_SetProperty_X_NDS(SSM_UPNP_DevicePropertyType_X_NDS_Configuration_Manifest, "");
    /* SSM_UPNP_DevicePropertyType_X_NDS_Device_Type should have been set to FusionGateway */
    SSM_UPNP_TEST_RootDevice_SetProperty_X_NDS(SSM_UPNP_DevicePropertyType_X_NDS_Chip_ID, "XTOTHEZEXZIBIT");

    status = SSM_UPNP_Device_Enable(g_SSM_UPNP_TEST_dev_handle, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*******************************************************/
    /* Tests for the SSM_UPNP_Device_GetDeviceUDN function */
    status = SSM_UPNP_Device_GetDeviceUDN( SSM_UPNP_DEVICETYPE_xNDS_PRODUCT_MEDIA_RENDERER, device_uuid );
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_DBG_INFO(("device_type = '%s' device_uuid = '%s'", SSM_UPNP_DEVICETYPE_xNDS_PRODUCT_MEDIA_RENDERER, device_uuid));

    status = SSM_UPNP_Device_GetDeviceUDN( "Undefined_DeviceType", device_uuid );
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    /* disable device */
    status = SSM_UPNP_Device_Disable(g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*****************************/
    /* Test that all are a is not added */
    SSM_UPNP_TEST_SetTestForX_NDS(4U);
    SSM_UPNP_TEST_RootDevice_SetProperty_X_NDS(SSM_UPNP_DevicePropertyType_X_NDS_Configuration_Manifest, "http://test.url.com:456/iam/a/test.xml");
    /* SSM_UPNP_DevicePropertyType_X_NDS_Device_Type should have been set to FusionGateway */
    SSM_UPNP_TEST_RootDevice_SetProperty_X_NDS(SSM_UPNP_DevicePropertyType_X_NDS_Chip_ID, "XTOTHEZEXZIBIT");

    status = SSM_UPNP_Device_Enable(g_SSM_UPNP_TEST_dev_handle, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /* Dont test any more */
    SSM_UPNP_TEST_RootDevice_SetProperty_X_NDS(SSM_UPNP_DevicePropertyType_X_NDS_Configuration_Manifest, "");
    SSM_UPNP_TEST_RootDevice_SetProperty_X_NDS(SSM_UPNP_DevicePropertyType_X_NDS_Chip_ID, "");
    SSM_UPNP_TEST_SetTestForX_NDS(0U);

    /* Clean up */
    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

    status = SSM_UPNP_Stop();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_STOP_UPNP);

    status = SSM_UPNP_Device_Disable(g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_DestroyService(service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_DestroyService(sampleservice2_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_Destroy(g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
}


void SSM_UPNP_TEST_FusionGateway_Only(void)
{
    SYSTEM_STATUS status;
    SSM_UPNP_ClientHdl f_SSM_UPNP_TEST_clt_handle_2 = SSM_UPNP_CLIENT_HANDLE_INVALID;

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_FusionGateway_Only"));

    g_SSM_UPNP_TEST_device_udn = (char *)g_test_client_root_device_udn[1];
    g_sync_ssm_upnp_ptr->msearch_count = 0U;
    SSM_UPNP_TEST_MSearch_Sem_Init();

    /*Create/destroy client test*/
    status = SSM_UPNP_TEST_Init_RecordMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Set network address for UPNP interface*/
    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Set MAC address*/
    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /************************************************************************/
    /* Test 1 - search then enable                                          */
    SSM_UPNP_TEST_DBG_INFO(("Test 1 - Create 2 Clients"));

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Start UPNP"));
    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("Enable both clients"));
    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Monitor All services on gateway device"));
    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_FusionGatewayNotCalled_cb,
                                             "FusionGateway",
                                             2U,
                                             NULL,
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle_2,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             NULL,
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    f_num_monitor_services = 1U;
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_NUM_MONITOR_SERVICES);

    SSM_UPNP_TEST_DBG_INFO(("Enable UPNP"));
    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);
    /* This enable will only fire a single search */
    g_sync_ssm_upnp_ptr->msearch_count = 1;

    /* There will only be one response */
    SSM_UPNP_TEST_DBG_INFO(("Wait MSearch response"));
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_Client_MSearchResponse_send();

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client 1 & 2"));
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_DBG_INFO(("Wait for callback"));
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /* usage count is 2 */
    SSM_UPNP_TEST_DBG_INFO(("Release XML"));
    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    SSM_UPNP_TEST_DBG_INFO(("Disable Clients"));
    status = SSM_UPNP_Client_Disable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Disable(f_SSM_UPNP_TEST_clt_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Destroy Clients"));
    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Disable UPNP"));
    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

    SSM_UPNP_TEST_Data_CleanUp();

    /*************************************************************************/
    /* Test 2 - enable then search                                           */
    SSM_UPNP_TEST_DBG_INFO(("Test 2 - Create 2 Clients"));

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Enable UPNP"));
    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("Enable both clients"));
    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    f_num_monitor_services = 1U;
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_NUM_MONITOR_SERVICES);

    SSM_UPNP_TEST_DBG_INFO(("Monitor All services on gateway device"));
    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_FusionGatewayNotCalled_cb,
                                             "FusionGateway",
                                             2U,
                                             NULL,
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Wait MSearch response Client 1"));
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Send MSearch response Client 1"));
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client 1"));
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle_2,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                             "MediaServer",
                                             2U,
                                             NULL,
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Wait MSearch response Client 2"));
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response Client 2"));
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client 2"));
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_DBG_INFO(("Wait for 1 callback"));
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /* usage count is 2 */
    SSM_UPNP_TEST_DBG_INFO(("Release XML"));
    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    SSM_UPNP_TEST_DBG_INFO(("SSending BYEBYE message"));
    SSM_UPNP_TEST_MOCK_UpnpUnRegisterRootDevice();

    SSM_UPNP_TEST_DBG_INFO(("Disable Clients"));
    status = SSM_UPNP_Client_Disable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Disable(f_SSM_UPNP_TEST_clt_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Destroy Clients"));
    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Disable UPNP"));
    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

    SSM_UPNP_TEST_Data_CleanUp();

    /**************************************************************************/
    /* Test 3 with FusionGateway                                              */
    SSM_UPNP_TEST_SetFusionGatewayTest(true);

    SSM_UPNP_TEST_DBG_INFO(("Test 3 - Create 2 Clients"));

   status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

   status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle_2);
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

   SSM_UPNP_TEST_DBG_INFO(("Enable both clients"));
   status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

   status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle_2);
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

   SSM_UPNP_TEST_DBG_INFO(("Monitor All services on gateway device"));
   status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                            SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                            "FusionGateway",
                                            2U,
                                            NULL,
                                            true);
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

   status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle_2,
                                            SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                            "MediaServer",
                                            2U,
                                            NULL,
                                            true);
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

   f_num_monitor_services = 2U;
   SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_NUM_MONITOR_SERVICES);

   SSM_UPNP_TEST_DBG_INFO(("Enable UPNP"));
   status = SSM_UPNP_Enable();
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
   SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

   /* This enable will only fire a single search */
   g_sync_ssm_upnp_ptr->msearch_count = 1U;

   SSM_UPNP_TEST_DBG_INFO(("Wait MSearch response"));
   SSM_UPNP_TEST_Wait_MSearch();
   SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
   SSM_UPNP_TEST_Client_MSearchResponse_send();

   /*Wait MSearch timeout event*/
   SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client 1 & 2"));
   SSM_UPNP_TEST_Wait_MSearch();
   SSM_UPNP_TEST_Client_MSearchTimeout_send();

   SSM_UPNP_TEST_DBG_INFO(("Wait for 2 callbacks"));
   SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

   /* usage count is 3 */
   SSM_UPNP_TEST_DBG_INFO(("Release XML"));
   SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

   SSM_UPNP_TEST_DBG_INFO(("Disable Clients"));
   status = SSM_UPNP_Client_Disable(f_SSM_UPNP_TEST_clt_handle);
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

   status = SSM_UPNP_Client_Disable(f_SSM_UPNP_TEST_clt_handle_2);
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

   SSM_UPNP_TEST_DBG_INFO(("Destroy Clients"));
   status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

   status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle_2);
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

   SSM_UPNP_TEST_DBG_INFO(("Disable UPNP"));
   status = SSM_UPNP_Disable();
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
   SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

   /**************************************************************************/
   SSM_UPNP_TEST_DBG_INFO(("Term UPNP"));
   status = SSM_UPNP_TEST_Term_CheckMem();
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

   status = SSM_UPNP_TEST_Init_RecordMem();
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

   /**************************************************************************/
   /* Test 4 -                                                          */
   SSM_UPNP_TEST_DBG_INFO(("Test 4 - Create 2 Clients"));

   status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

   status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle_2);
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

   SSM_UPNP_TEST_DBG_INFO(("Start UPNP"));
   status = SSM_UPNP_Start();
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
   SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_START_UPNP);

   SSM_UPNP_TEST_DBG_INFO(("Enable UPNP"));
   status = SSM_UPNP_Enable();
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
   SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

   SSM_UPNP_TEST_DBG_INFO(("Enable both clients"));
   status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

   status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle_2);
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

   SSM_UPNP_TEST_DBG_INFO(("Wait for 2 callbacks"));
   f_num_monitor_services = 1U;
   SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_NUM_MONITOR_SERVICES);

   SSM_UPNP_TEST_DBG_INFO(("Monitor All services on gateway device"));
   status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                            SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                            "FusionGateway",
                                            2U,
                                            NULL,
                                            true);
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

   /* Need to set the clients MSearch responses are sent to get one to each MSearch - Client 1*/
   SSM_UPNP_TEST_DBG_INFO(("Wait MSearch response Client 1"));
   SSM_UPNP_TEST_Wait_MSearch();
   SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response Client 1"));
   SSM_UPNP_TEST_Client_MSearchResponse_send();
   SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client 1"));
   SSM_UPNP_TEST_Wait_MSearch();
   SSM_UPNP_TEST_Client_MSearchTimeout_send();
   SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();


   f_num_monitor_services = 1U;
   SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_NUM_MONITOR_SERVICES);

   status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle_2,
                                            SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
                                            "MediaServer",
                                            2U,
                                            NULL,
                                            true);
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

   SSM_UPNP_TEST_DBG_INFO(("Wait MSearch response Client 2"));
   SSM_UPNP_TEST_Wait_MSearch();
   SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response Client 2"));
   SSM_UPNP_TEST_Client_MSearchResponse_send();
   SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client 2"));
   SSM_UPNP_TEST_Wait_MSearch();
   SSM_UPNP_TEST_Client_MSearchTimeout_send();

   SSM_UPNP_TEST_DBG_INFO(("Wait for 2 callbacks"));
   SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

   SSM_UPNP_TEST_DBG_INFO(("Release XML"));
   SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

   SSM_UPNP_TEST_DBG_INFO(("Disable Clients"));
   status = SSM_UPNP_Client_Disable(f_SSM_UPNP_TEST_clt_handle);
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

   status = SSM_UPNP_Client_Disable(f_SSM_UPNP_TEST_clt_handle_2);
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

   SSM_UPNP_TEST_DBG_INFO(("Destroy Clients"));
   status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

   status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle_2);
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

   SSM_UPNP_TEST_DBG_INFO(("Disable UPNP"));
   status = SSM_UPNP_Disable();
   CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
   SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

   SSM_UPNP_TEST_Data_CleanUp();

    /**************************************************************************/
    /* Test 5 - Alone                                                         */
    SSM_UPNP_TEST_DBG_INFO(("Create 1 Clients"));

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Start UPNP"));
    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_START_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("Enable clients"));
    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Monitor All services on gateway device"));
    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
           SSM_UPNP_TEST_Client_SubscribeServiceList_cb,
           "FusionGateway",
           2U,
           NULL,
           true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    f_num_monitor_services = 1U;
    SSM_UPNP_TEST_upnp_Count_MSearchResponse(TEST_MSEARCH_NUM_MONITOR_SERVICES);

    SSM_UPNP_TEST_DBG_INFO(("Enable UPNP"));
    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("Wait MSearch response"));
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_Client_MSearchResponse_send();

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client 1"));
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_DBG_INFO(("Wait for callback"));
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    SSM_UPNP_TEST_DBG_INFO(("Release XML"));
    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    SSM_UPNP_TEST_DBG_INFO(("Disable Client"));
    status = SSM_UPNP_Client_Disable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Destroy Client"));
    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Disable UPNP"));
    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

    /*************************************************************************/
    /* Test 6 - Alone no response                                            */
    SSM_UPNP_TEST_SetFusionGatewayTest(false);

    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Start UPNP"));
    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_START_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("Enable clients"));
    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("Monitor All services on gateway device"));
    status = SSM_Test_Client_MonitorServices(f_SSM_UPNP_TEST_clt_handle,
                                             SSM_UPNP_TEST_Client_SubscribeServiceList_FusionGatewayNotCalled_cb,
                                             "FusionGateway",
                                             2U,
                                             NULL,
                                             true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Enable UPNP"));
    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Wait MSearch response"));
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_Client_MSearchResponse_send();

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event for client 1"));
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    /* usage is 1 */
    SSM_UPNP_TEST_DBG_INFO(("Release XML"));
    SSM_UPNP_TEST_Client_ReleaseXML(SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL);

    SSM_UPNP_TEST_DBG_INFO(("Disable Client"));
    status = SSM_UPNP_Client_Disable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Destroy Client"));
    status = SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Disable UPNP"));
    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);

    /**************************************************************************/
    /* Clear down
     *                                              */

    SSM_UPNP_TEST_DBG_INFO(("Term UPNP"));
    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Test over"));

    /* Destroy get info semaphore */
    SSM_UPNP_TEST_MSearch_Sem_Destroy();

    /*Reset flag*/
    g_SSM_UPNP_TEST_device_udn = (char *)g_test_root_device_udn[1];

    SSM_UPNP_TEST_DBG_FN_EXIT(status);

}


void SSM_UPNP_TEST_Big(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_ServiceHdl service_handle;

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Big"));

    /* Reset */
    SSM_UPNP_TEST_MSearch_Sem_Init();
    g_sync_ssm_upnp_ptr->msearch_count = 0U;
    strcpy(g_sync_ssm_upnp_ptr->ssm_upnp_cfg,"big_xml_file_tests.cfg");

    SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_BIG_TEST);
    SSM_UPNP_TEST_SetUdnIndex();

    status = SSM_UPNP_TEST_Client_SetUp(NULL,
                                   NULL,
                                   SSM_UPNP_TEST_Client_SubscribeServiceList_cb);

    CU_ASSERT_EQUAL(status, true);

    status = SSM_UPNP_TEST_Client_Action_Invoke("PowerOn",
                                                f_test_subscribed_service_info[0].service_type,
                                                f_SSM_UPNP_TEST_clt_handle,
                                                f_test_subscribed_service_info[0].service_handle,
                                                SSM_UPNP_TEST_Client_Action_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    CU_ASSERT_EQUAL(SSM_UPNP_TEST_Client_CleanUp(),SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_Device_SetUp();

    status = SSM_UPNP_Device_CreateService( g_SSM_UPNP_TEST_dev_handle,
                                            "big_test/Sing.xml",
                                            "Sing",
                                            1U,
                                            &service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Add Async callback on the action*/
    status = SSM_UPNP_Device_ServiceAction_AddAsyncCallback(service_handle,
                                                            "PowerOn",
                                                            SSM_UPNP_TEST_Device_Action_Async_Poweron);

    status = SSM_UPNP_Device_ServiceAction_AddSyncCallback(service_handle,
                                                            "PowerOff",
                                                            SSM_UPNP_TEST_Device_Action_Poweroff);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    /*Enable UPNP device but it is not ready to be advertised*/
    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    status = SSM_UPNP_Device_Enable(g_SSM_UPNP_TEST_dev_handle, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Action invoke*/
    SSM_UPNP_TEST_DBG_INFO(("Invoke action with Large request"));
    (void)SSM_UPNP_TEST_ActionTable_Init();
    (void)SSM_UPNP_TEST_Device_Action_Invoke(SSM_UPNP_TEST_DEVICE_ACTION_BIG);

    SSM_UPNP_TEST_DBG_INFO(("Invoke action with Large response"));
    (void)SSM_UPNP_TEST_Device_Action_Invoke(SSM_UPNP_TEST_DEVICE_ACTION_BIG_REPLY);

    /*Disable device*/
    status = SSM_UPNP_Device_Disable(g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_Device_CleanUp(service_handle);

    SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_BIG_TEST);

    strcpy(g_sync_ssm_upnp_ptr->ssm_upnp_cfg,"ssm_upnp.cfg");

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

void SSM_UPNP_TEST_MonitorServiceEx(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_ListenerHdl upnp_listener_hdl[SSM_UPNP_TEST_LISTENER_MAX];
    SSM_UPNP_ClientHdl client_handle_2 = SSM_UPNP_CLIENT_HANDLE_INVALID;
    SYSTEMCONFIG_HANDLE fileHandle;
    char buffer[] = "SHARED_PLANNER_SERVER";
    SYSTEMSTRING_Handle string_handle = SYSTEMSTRING_NULL_HANDLE, property_handle = SYSTEMSTRING_NULL_HANDLE, property_handle_2 = SYSTEMSTRING_NULL_HANDLE;

    SSM_UPNP_Client_MonitorServicesFilter_DeviceType device_type          = { "MediaServer",    2U};
    SSM_UPNP_Client_MonitorServicesFilter_ServiceType service_type        = { "sampleservice1", 1U};
    SSM_UPNP_Client_MonitorServicesFilter_DeviceProperty device_property  = { SSM_UPNP_Device_PropertyType_StbCapability, SYSTEMSTRING_NULL_HANDLE };
    SSM_UPNP_Client_MonitorServicesFilter ms_filters[4];

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_MonitorServiceEx"));

    ms_filters[0].type                      = SSM_UPNP_Client_MonitorServicesFilterType_DeviceType;
    ms_filters[0].filter.device_type        = device_type;
    ms_filters[1].type                      = SSM_UPNP_Client_MonitorServicesFilterType_ServiceType;
    ms_filters[1].filter.service_type       = service_type;
    ms_filters[2].type                      = SSM_UPNP_Client_MonitorServicesFilterType_DeviceProperty;
    ms_filters[2].filter.device_property    = device_property;
    ms_filters[3].type                      = SSM_UPNP_Client_MonitorServicesFilterType_DeviceProperty;
    ms_filters[3].filter.device_property    = device_property;

    SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_MONITOR_SERVICE_EX_TEST);
    SSM_UPNP_TEST_SetUdnIndex();

    /* Reset */
    SSM_UPNP_TEST_MSearch_Sem_Init();
    g_sync_ssm_upnp_ptr->msearch_count = 0U;
    strcpy(g_sync_ssm_upnp_ptr->ssm_upnp_cfg,"wp790_tests.cfg");

    SSM_UPNP_TEST_FLAG_SET(SSM_UPNP_TEST_FLAG_UPNP_BIG_TEST);

    /*#################### S E T U P #########################################*/
    CU_ASSERT_EQUAL(sem_init(&f_ssm_upnp_test_sem, (int32_t)0, 0U), 0);

    CU_ASSERT_EQUAL(SSM_UPNP_TEST_Init_RecordMem(), SSM_UPNP_STATUS_OK);

    /* get max num services per client */
    if (SYSTEMCONFIG_OpenFile(SSM_UPNP_CONFIG_FILENAME, &fileHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        SSM_UPNP_TEST_DBG_ERROR(("unable to open config file."));
    }
    else if (SYSTEMCONFIG_GetIntegerValue(fileHandle,"FUSION_HOME_NETWORK","MAX_SERVICES_PER_CLIENT",&g_test_max_services_per_client) != SYSTEMCONFIG_STATUS_OK)
    {
        SSM_UPNP_TEST_DBG_ERROR(("unable to read MAX_SERVICES_PER_CLIENT."));
    }
    else
    {
        SSM_UPNP_TEST_DBG_INFO(("MAX_SERVICES_PER_CLIENT %d.",g_test_max_services_per_client));
    }

    SSM_UPNP_TEST_RootDevice_SetProperty();

    /*Register listener with SSM to receive UPnP start/stop event*/
    status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_UPNP_START_STOP_CALLBACK);


    /*Register listener with SSM to receive Enable/Disable event */
    status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
            &upnp_listener_hdl[0],
            SSM_UPNP_TEST_Status_callback,
            SSM_UPNP_TEST_LISTENER_TAG_1);

    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Create an UPNP device*/
    status = SSM_UPNP_Device_CreateEx2(SSM_UPNP_DEVICETYPE_xNDS_PRODUCT_MEDIA_SERVER, &g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /* Create Services */
    status = SSM_UPNP_Device_CreateServiceEx( g_SSM_UPNP_TEST_dev_handle,
                                            "monitor_ex_test/scm_cds.xml",
                                            g_device_domain,
                                            "scm_cds",
                                            1U,
                                            &f_SSM_UPNP_TEST_service_handle[0]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_CreateServiceEx( g_SSM_UPNP_TEST_dev_handle,
                                            "monitor_ex_test/scm_srs.xml",
                                            g_device_domain,
                                            "scm_srs",
                                            1U,
                                            &f_SSM_UPNP_TEST_service_handle[1]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);


    /*Set device property*/
    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create((const uint8_t *)buffer,
                                                     (uint8_t)(strlen(buffer)),
                                                     SYSTEMSTRING_ENCODING_UTF8,
                                                     SYSTEMLANG_ISO639_any,
                                                     true,
                                                     &string_handle))
    {
        CU_FAIL("Failed to create system_string for stbCapability");
    }
    else
    {
        status = SSM_UPNP_Device_SetProperty(g_SSM_UPNP_TEST_dev_handle,
                                             SSM_UPNP_Device_PropertyType_StbCapability,
                                             string_handle);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

        status = SSM_UPNP_Device_SetProperty(g_SSM_UPNP_TEST_dev_handle,
                                             SSM_UPNP_Device_PropertyType_StbCapability,
                                             string_handle);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
        
        (void)SYSTEMSTRING_Destroy(string_handle);
    }

    /* Create a client */
    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create((const uint8_t *)"SHARED_PLANNER_SERVER",
                                                     (uint8_t)(strlen("SHARED_PLANNER_SERVER")),
                                                     SYSTEMSTRING_ENCODING_UTF8,
                                                     SYSTEMLANG_ISO639_any,
                                                     true,
                                                     &property_handle))
    {
        CU_FAIL("Failed to create system_string for stbCapability");
    }
    else
    {
        ms_filters[2U].filter.device_property.string_handle = property_handle;
    }

    /* Call monitor services */
    status = SSM_UPNP_Client_MonitorServicesEx(f_SSM_UPNP_TEST_clt_handle,
                                               SSM_UPNP_TEST_Client_SubscribeServiceListEx_cb,
                                               3U,
                                               ms_filters,
                                               true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    (void)SYSTEMSTRING_Destroy(string_handle);



    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    /*######## M S E A R C H #################################################*/

    g_sync_ssm_upnp_ptr->msearch_count = 1;
    f_num_callback = g_test_max_services_per_client;

    SSM_UPNP_TEST_DBG_INFO(("Wait MSearch response"));
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_Client_MSearchResponse_send();

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    /*Wait till we finish process (g_test_max_services_per_client + 1U) service*/
    sleep(1U);

    /*######## G E T   S E R V I C E   DE S C ################################*/
    status = SSM_UPNP_Client_GetServiceDesc(f_SSM_UPNP_TEST_clt_handle,
                                            f_test_subscribed_service_info[0].service_handle,
                                            g_SSM_UPNP_TEST_ctx,
                                            256U,
                                            SSM_UPNP_TEST_Client_GetServiceDesc_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_GetServiceDesc(f_SSM_UPNP_TEST_clt_handle,
                                            f_test_subscribed_service_info[1].service_handle,
                                            g_SSM_UPNP_TEST_ctx,
                                            500U,
                                            SSM_UPNP_TEST_Client_GetServiceDesc_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_GetServiceDesc(f_SSM_UPNP_TEST_clt_handle,
                                            f_test_subscribed_service_info[15].service_handle,
                                            g_SSM_UPNP_TEST_ctx,
                                            500U,
                                            SSM_UPNP_TEST_Client_GetServiceDesc_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_GetServiceDesc(f_SSM_UPNP_TEST_clt_handle,
                                            f_test_subscribed_service_info[16].service_handle,
                                            g_SSM_UPNP_TEST_ctx,
                                            500U,
                                            SSM_UPNP_TEST_Client_GetServiceDesc_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

    status = SSM_UPNP_Device_Enable(g_SSM_UPNP_TEST_dev_handle, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*######## 2 nd Client M S E A R C H ##########################################*/

    SSM_UPNP_TEST_DBG_INFO(("Creating 2nd client"));

    status = SSM_UPNP_Client_Create(&client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Client_MonitorServicesEx(client_handle_2,
                                               SSM_UPNP_TEST_Client_SubscribeServiceListEx_cb,
                                               2U,
                                               ms_filters,
                                               true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);


    status = SSM_UPNP_Client_Enable(client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    g_sync_ssm_upnp_ptr->msearch_count = 1;
    f_num_callback = g_test_max_services_per_client;
    SSM_UPNP_TEST_SetUdnIndex();

    SSM_UPNP_TEST_DBG_INFO(("Wait MSearch response"));
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_Client_MSearchResponse_send();
    SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore();

    status = SSM_UPNP_Client_GetServiceDesc(client_handle_2,
                                            f_test_subscribed_service_info[15].service_handle,
                                            g_SSM_UPNP_TEST_ctx,
                                            500U,
                                            SSM_UPNP_TEST_Client_GetServiceDesc_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*######## A C T I O N S #################################################*/
    status = SSM_UPNP_TEST_Client_Action_Invoke("PowerOn",
                                                f_test_subscribed_service_info[0].service_type,
                                                f_SSM_UPNP_TEST_clt_handle,
                                                f_test_subscribed_service_info[0].service_handle,
                                                SSM_UPNP_TEST_Client_Action_cb);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Add Async callback on the action*/
    status = SSM_UPNP_Device_ServiceAction_AddAsyncCallback(f_SSM_UPNP_TEST_service_handle[0],
                                                            "PowerOn",
                                                            SSM_UPNP_TEST_Device_Action_Async_Poweron);

    status = SSM_UPNP_Device_ServiceAction_AddSyncCallback(f_SSM_UPNP_TEST_service_handle[0],
                                                            "PowerOff",
                                                            SSM_UPNP_TEST_Device_Action_Poweroff);
    /*Action invoke*/
    SSM_UPNP_TEST_DBG_INFO(("Invoke action with Large request"));
    (void)SSM_UPNP_TEST_ActionTable_Init();
    (void)SSM_UPNP_TEST_Device_Action_Invoke(SSM_UPNP_TEST_DEVICE_ACTION_BIG);

    SSM_UPNP_TEST_DBG_INFO(("Invoke action with Large response"));
    (void)SSM_UPNP_TEST_Device_Action_Invoke(SSM_UPNP_TEST_DEVICE_ACTION_BIG_REPLY);

    SSM_UPNP_TEST_Client_ReleaseXML(client_handle_2);

    status = SSM_UPNP_Client_Disable(client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status |= SSM_UPNP_Client_Destroy(client_handle_2);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*#################### S H U T D O W N #########################################*/
    status = SSM_UPNP_Client_Disable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_Disable(g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Clear device property*/
    status = SSM_UPNP_Device_SetProperty(g_SSM_UPNP_TEST_dev_handle,
                                         SSM_UPNP_Device_PropertyType_StbCapability,
                                         SYSTEMSTRING_NULL_HANDLE);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_DestroyService(f_SSM_UPNP_TEST_service_handle[0]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_DestroyService(f_SSM_UPNP_TEST_service_handle[1]);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_Destroy(g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_Client_ReleaseXML(f_SSM_UPNP_TEST_clt_handle);

    status |= SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Stop();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_STOP_UPNP);

    status = SSM_UPNP_UnRegisterUPnPListener(f_test_scm_upnp_startstop_hdl);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    f_SSM_UPNP_TEST_start_stop_cb_flag = false;

    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    (void)sem_destroy(&f_ssm_upnp_test_sem);

    SSM_UPNP_TEST_DBG_INFO(("Device property not match test"));

    SSM_UPNP_TEST_MSearch_Sem_Init();

    CU_ASSERT_EQUAL(SSM_UPNP_TEST_Init_RecordMem(), SSM_UPNP_STATUS_OK);

    /*Register listener with SSM to receive UPnP start/stop event*/
    status = SSM_UPNP_RegisterUPnPListener(&f_test_scm_upnp_startstop_hdl, SSM_UPNP_TEST_StartStop_callback);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_UPNP_START_STOP_CALLBACK);


    /*Register listener with SSM to receive Enable/Disable event */
    status = SSM_UPNP_RegisterUPnPListenerEx(SSM_UPNP_STATUS_ENABLED,
            &upnp_listener_hdl[0],
            SSM_UPNP_TEST_Status_callback,
            SSM_UPNP_TEST_LISTENER_TAG_1);

    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /* Create a client */
    status = SSM_UPNP_Client_Create(&f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create((const uint8_t *)"SHARED_PLANNER_SERVER",
                                                     (uint8_t)(strlen("SHARED_PLANNER_SERVER")),
                                                     SYSTEMSTRING_ENCODING_UTF8,
                                                     SYSTEMLANG_ISO639_any,
                                                     true,
                                                     &property_handle))
    {
        CU_FAIL("Failed to create system_string for stbCapability");
    }
    else
    {
        ms_filters[2U].filter.device_property.string_handle = property_handle;
    }

    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create((const uint8_t *)"SHARED_PLANNER_SERVER_INVALID",
                                                     (uint8_t)(strlen("SHARED_PLANNER_SERVER_INVALID")),
                                                     SYSTEMSTRING_ENCODING_UTF8,
                                                     SYSTEMLANG_ISO639_any,
                                                     true,
                                                     &property_handle_2))
    {
        CU_FAIL("Failed to create system_string for stbCapability");
    }
    else
    {
        ms_filters[3U].filter.device_property.string_handle = property_handle_2;
    }

    /* Call monitor services */
    status = SSM_UPNP_Client_MonitorServicesEx(f_SSM_UPNP_TEST_clt_handle,
                                               SSM_UPNP_TEST_Client_SubscribeServiceListEx_cb,
                                               4U,
                                               ms_filters,
                                               true);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    (void)SYSTEMSTRING_Destroy(string_handle);
    (void)SYSTEMSTRING_Destroy(property_handle);
    (void)SYSTEMSTRING_Destroy(property_handle_2);

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    status = SSM_UPNP_Client_Enable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);

    /*######## M S E A R C H #################################################*/

    g_sync_ssm_upnp_ptr->msearch_count = 1;
    f_num_callback = 0U;
    SSM_UPNP_TEST_SetUdnIndex();

    SSM_UPNP_TEST_DBG_INFO(("Wait MSearch response"));
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch response"));
    SSM_UPNP_TEST_Client_MSearchResponse_send();

    /*Wait MSearch timeout event*/
    SSM_UPNP_TEST_DBG_INFO(("Sending MSearch timeout event"));
    SSM_UPNP_TEST_Wait_MSearch();
    SSM_UPNP_TEST_Client_MSearchTimeout_send();

    /*#################### S H U T D O W N #########################################*/
    status = SSM_UPNP_Client_Disable(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    
    status |= SSM_UPNP_Client_Destroy(f_SSM_UPNP_TEST_clt_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Stop();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_STOP_UPNP);

    status = SSM_UPNP_TEST_Term_CheckMem();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    (void)sem_destroy(&f_ssm_upnp_test_sem);

    /*##############################################################################*/

    SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_MONITOR_SERVICE_EX_TEST);
    SSM_UPNP_TEST_FLAG_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_BIG_TEST);

    strcpy(g_sync_ssm_upnp_ptr->ssm_upnp_cfg,"ssm_upnp.cfg");

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/*Poweron action request response: */
void SSM_UPNP_TEST_Device_Action_Poweron( SSM_UPNP_ServiceHdl service_handle,
                                         const char * action_name,
                                         SYSTEMUTIL_XML_Node_t action_request,
                                         SYSTEMUTIL_XML_Node_t action_result,
                                         int32_t *errorcode,
                                         char **errorString)
{
    SYSTEMUTIL_XML_Document_t state_var_set = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    const char *state_variable_name[SSM_UPNP_TEST_STATE_VAR_MAX] = {(const char *)"Power", NULL};
    /*const char *state_variable_value[SSM_UPNP_TEST_STATE_VAR_MAX] = {"1"};*/
    uint8_t *p;

    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Device_Action_Poweron");

    p = SYSTEMUTIL_XML_NodetoString(action_request, g_SSM_UPNP_TEST_ctx);
    if (p != NULL)
    {
        SSM_UPNP_TEST_PRINTF(("Action request node is %s\n", p));
        SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);
        p = NULL;
    }

    p = SYSTEMUTIL_XML_DocumenttoString(SYSTEMUTIL_XML_Node_getOwnerDocument(action_request),
                                        g_SSM_UPNP_TEST_ctx);
    if (p != NULL)
    {
        SSM_UPNP_TEST_PRINTF(("Action request XML is %s\n", p));
        SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);
        p = NULL;
    }

    if (f_action_error_response == false)
    {
        /*Call action result creation to construct action result xml file*/
        if (SSM_UPNP_TEST_ActionResult_Create( (const char *)f_SSM_UPNP_TEST_action_table[0].ActionNames,
                                               "Power",
                                               "1",
                                               (const uint8_t *)f_SSM_UPNP_TEST_action_table[0].service_type,
                                               action_result) != SSM_UPNP_STATUS_OK)
        {
            SSM_UPNP_TEST_DBG_INFO(("SSM_UPNP_TEST_Device_Action_Poweron failed"));
        }
        else
        {
            *errorcode = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
            errorString = errorString;
            SSM_UPNP_TEST_DBG_INFO(("Action response is built up successfully by SSM client"));

            /*Case1: Set state variable from string*/
            #if 0
            SSM_UPNP_TEST_PRINTF(("About to set state variable from string : poweron- sync action\n"));
            if ((status = SSM_UPNP_Device_Service_SetStateVariablesFromStrings(service_handle,
                                                                               1,
                                                                               (const char**)&state_variable_name,
                                                                               (const char**)&state_variable_value)) != SSM_UPNP_STATUS_ERROR)
            {
                status = SSM_UPNP_STATUS_OK;
            }
            else
            {
                SSM_UPNP_TEST_DBG_ERROR(("Failed to set state variable: state variable %s, value to be set %s",
                                    state_variable_name,
                                    state_variable_value));
            }
            #endif

            /*Case2: Set state variable from XML*/
            SSM_UPNP_TEST_DBG_INFO(("Set state varaible from XML"));
            if (SYSTEMUTIL_XML_Document_createDocument(&state_var_set, g_SSM_UPNP_TEST_ctx) == SYSTEMUTIL_STATUS_OK)
            {
                if (SSM_UPNP_TEST_XML_AppendChildElementAndText((SYSTEMUTIL_XML_Node_t)state_var_set,
                                                            "Power",
                                                            (const uint8_t*)"1") == SSM_UPNP_STATUS_OK)
                {
                    /*SYSTEMUTIL_XML_ParseBuffer failed if buffer passes with more then one node, to be fixed by SYSTEMUTIL*/
                    /*if (SSM_UPNP_TEST_XML_AppendChildElementAndText((SYSTEMUTIL_XML_Node_t)state_var_set,
                                                            "Invalid",
                                                            (const uint8_t*)"Invalid") == SSM_UPNP_STATUS_OK)
                    {*/
                        p = SYSTEMUTIL_XML_DocumenttoString(state_var_set, g_SSM_UPNP_TEST_ctx);
                        if (p != NULL)
                        {
                            SSM_UPNP_TEST_DBG_INFO(("Set state variable as XML: %s", p));
                            SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);
                            p = NULL;
                        }
                        if (g_client_device_test == false)
                        {
                            SSM_UPNP_TEST_DBG_INFO(("About to set state variable from XML"));
                            if (SSM_UPNP_Device_Service_SetStateVariablesFromXML(service_handle,
                                                                                 1U,
                                                                                 (const char**)state_variable_name,
                                                                                 state_var_set) != SSM_UPNP_STATUS_ERROR)
                            {
                                SSM_UPNP_TEST_DBG_INFO(("Successfully set state variable from XML"));
                            }
                        }
                    /*}*/
                }
            }
        }
    }
    else
    {
        if (SSM_UPNP_TEST_Action_ErrorResponse_Create(action_result,
                                                      SSM_UPNP_SOAP_E_INVALID_ARGS,
                                                      "Invalid Args") != SSM_UPNP_STATUS_OK)
        {
            SSM_UPNP_TEST_DBG_ERROR(("Failed to create action error response xml"));
        }
        else
        {
            SSM_UPNP_TEST_DBG_INFO(("Set error code and error text"));
            *errorcode = SSM_UPNP_SOAP_E_INVALID_ARGS;
            *errorString = MEMMAN_API_CallocStaticP(gpSSM_UPNP_TEST_MemoryPoolHandle, 1U, sizeof(f_test_action_error_string));
            SSM_UPNP_TEST_StringCopy(*errorString, f_test_action_error_string, sizeof(f_test_action_error_string));
            f_action_error_text = *errorString;
        }
    }

    /*Free xml doc*/
    /*SYSTEMUTIL_XML_Document_free(state_var_set);*/

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/*Poweron async action request response: */
void SSM_UPNP_TEST_Device_Action_Async_Poweron( SSM_UPNP_ServiceHdl service_handle,
                                         const char * action_name,
                                         SYSTEMUTIL_XML_Node_t action_request,
                                         SYSTEMUTIL_XML_Node_t action_result,
                                         void *cookie)
{
    const char *state_variable_name[SSM_UPNP_TEST_STATE_VAR_MAX] = {(const char *)"Power", NULL};
    const char *state_variable_value[SSM_UPNP_TEST_STATE_VAR_MAX] = {(const char *)"1", NULL};
    uint8_t *p;

    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Device_Action_Async_Poweron");

    if (f_ssm_test_stop_in_mid_action)
    {
        /* Stop request while waiting for the response */
        g_sync_ssm_upnp_ptr->second_client_control = SSM_UPNP_TEST_SECOND_CLIENT_STOP_SSM;
        (void)sem_post(&g_sync_ssm_upnp_ptr->second_client_control_sem);

        /* ensure that this is called first */
        (void)sleep(10U);
    }

    p = SYSTEMUTIL_XML_NodetoString(action_request, g_SSM_UPNP_TEST_ctx);

    if (p != NULL)
    {
        SSM_UPNP_TEST_PRINTF(("Action request node is %s\n", p));
        SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);
        p = NULL;
    }

    p = SYSTEMUTIL_XML_DocumenttoString(SYSTEMUTIL_XML_Node_getOwnerDocument(action_request),
                                        g_SSM_UPNP_TEST_ctx);

    if (p != NULL)
    {
        SSM_UPNP_TEST_PRINTF(("Action request XML is %s\n", p));
        SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);
        p = NULL;
    }

    /*Call action result creation to construct action result xml file*/
    if (SSM_UPNP_TEST_ActionResult_Create( action_name,
                                           "Power",
                                           "1",
                                           (const uint8_t *)g_SSM_UPNP_TEST_service_type[0],
                                           action_result) != SSM_UPNP_STATUS_OK)
    {
        SSM_UPNP_TEST_DBG_INFO(("Failed to create action response"));
    }
    else
    {
        /*Case1: success case*/
        /*Set state variable from strings*/
        SSM_UPNP_TEST_DBG_INFO(("Setting state variable from strings"));
        (void)SSM_UPNP_Device_Service_SetStateVariablesFromStrings(service_handle,
                                                                   1U,
                                                                   (const char**)state_variable_name,
                                                                   (const char**)state_variable_value);

        if (SSM_UPNP_Device_ServiceActionResults(service_handle,
                                             action_name,
                                             action_request,
                                             action_result,
                                             NULL,
                                             NULL,
                                             cookie) == SSM_UPNP_STATUS_OK)
        {
            SSM_UPNP_TEST_DBG_INFO(("SSM client successfully sends back async action result"));
        }
    }
    (void)sem_post(&f_ssm_upnp_async_sem);

    SSM_UPNP_TEST_DBG_FN_EXIT(0);

}

/*Failure case of async action request*/
void SSM_UPNP_TEST_Device_Action_Failure( SSM_UPNP_ServiceHdl service_handle,
                                         const char * action_name,
                                         SYSTEMUTIL_XML_Node_t action_request,
                                         SYSTEMUTIL_XML_Node_t action_result,
                                         void *cookie)
{
    SYSTEM_STATUS status;
    const char *state_variable_name[SSM_UPNP_TEST_STATE_VAR_MAX] = {(const char *)"Power", (const char *)"Invalid"};
    const char *state_variable_value[SSM_UPNP_TEST_STATE_VAR_MAX] = {(const char *)"0", (const char *)"Invalid"};
    int32_t error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
    char *error_text= "SSM_UPNP_SOAP_E_ACTION_FAILED";
    uint8_t *p;

    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Device_Action_Failure");

    p = SYSTEMUTIL_XML_NodetoString(action_request, g_SSM_UPNP_TEST_ctx);
    if (p != NULL)
    {
        SSM_UPNP_TEST_PRINTF(("Action request node is %s\n", p));
        SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);
        p = NULL;
    }

    p = SYSTEMUTIL_XML_DocumenttoString(SYSTEMUTIL_XML_Node_getOwnerDocument(action_request),
                                        g_SSM_UPNP_TEST_ctx);
    if (p != NULL)
    {
        SSM_UPNP_TEST_PRINTF(("Action request XML is %s\n", p));
        SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);
        p = NULL;
    }

    if (strcmp(action_name, "PowerOn") == 0)
    {
        /*Call action result creation to construct action result xml file*/
        if (SSM_UPNP_TEST_ActionResult_Create( action_name,
                                               "Power",
                                               "0",
                                               (const uint8_t *)g_SSM_UPNP_TEST_service_type[0],
                                               action_result) != SSM_UPNP_STATUS_OK)
        {
            SSM_UPNP_TEST_DBG_INFO(("Failed to create action response"));
        }
        else
        {
            /*Set state variable from strings*/
            SSM_UPNP_TEST_DBG_INFO(("Setting state variable from strings"));
            (void)SSM_UPNP_Device_Service_SetStateVariablesFromStrings(service_handle,
                                                                       2U,
                                                                       (const char**)state_variable_name,
                                                                       (const char**)state_variable_value);

            SSM_UPNP_TEST_DBG_INFO(("Failure case: SSM Client returns action result with error code"));
            /*Case2: Failure case, if SSM client returns action result with error*/
            if (SSM_UPNP_Device_ServiceActionResults(service_handle,
                                                     action_name,
                                                     action_request,
                                                     action_result,
                                                     &error_code,
                                                     &error_text,
                                                     cookie) == SSM_UPNP_STATUS_OK)
            {
                SSM_UPNP_TEST_DBG_INFO(("SSM client successfully sends back async action result"));
            }
        }
    }
    else
    {
        /* Report an error on PowerOff case */
        SYSTEMUTIL_XML_Document_free(SYSTEMUTIL_XML_Node_getOwnerDocument(action_result));

        status = SSM_UPNP_Device_ServiceActionResults(service_handle, action_name, action_request, NULL,
                                                      &error_code, &error_text, cookie);
        CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    }

    (void)sem_post(&f_ssm_upnp_test_sem);

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}


void SSM_UPNP_TEST_Device_Action_Poweroff( SSM_UPNP_ServiceHdl service_handle,
                                          const char * action_name,
                                          SYSTEMUTIL_XML_Node_t action_request,
                                          SYSTEMUTIL_XML_Node_t action_result,
                                          int32_t *errorcode,
                                          char **errorString)
{
    const char *state_variable_name[SSM_UPNP_TEST_STATE_VAR_MAX] = {(const char *)"Power", NULL};
    const char *state_variable_value[SSM_UPNP_TEST_STATE_VAR_MAX] = {(const char *)"0", NULL};
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;

    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Device_Action_Poweroff");

    if (SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_BIG_TEST))
    {
        SSM_UPNP_TEST_DBG_INFO(("Load very large action result"));
        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_LoadDocument((const uint8_t *)"/NDS/config/big_test/BuddhistPalm.xml", (SYSTEMUTIL_XML_Document_t *)&action_result, g_SSM_UPNP_TEST_ctx))
        {
            SSM_UPNP_TEST_DBG_INFO(("Failed to Load very large action result"));
        }
        else
        {
            status = SSM_UPNP_STATUS_OK;
        }
    }
    /*Call action result creation to construct action result xml file*/
    else if (SSM_UPNP_TEST_ActionResult_Create( (const char *)f_SSM_UPNP_TEST_action_table[1].ActionNames,
                                           "Power",
                                           "0",
                                           (const uint8_t *)f_SSM_UPNP_TEST_action_table[1].service_type,
                                           action_result) != SSM_UPNP_STATUS_OK)
    {
        SSM_UPNP_TEST_DBG_INFO(("SSM_UPNP_TEST_Device_Action_Poweroff failed"));
    }
    else
    {
        status = SSM_UPNP_STATUS_OK;
    }

    if (SSM_UPNP_STATUS_OK == status)
    {
        SSM_UPNP_TEST_DBG_INFO(("SSM_UPNP_TEST_Device_Action_Poweroff success"));

        /*Set state variable from strings*/
        SSM_UPNP_TEST_DBG_INFO(("About to set state variable from string : poweroff- sync action"));

        if (SSM_UPNP_Device_Service_SetStateVariablesFromStrings(f_SSM_UPNP_TEST_action_table[1].service_handle,
                                                                 1U,
                                                                 (const char**)state_variable_name,
                                                                 (const char**)state_variable_value) == SSM_UPNP_STATUS_ERROR)
        {
            SSM_UPNP_TEST_DBG_ERROR(("Failed to set state variable: state variable %s, value to be set %s",
                                state_variable_name[0],
                                state_variable_value[0]));
        }
    }

    errorcode = errorcode;
    errorString = errorString;
    action_result = action_result;
    action_request = action_request;

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

void SSM_UPNP_TEST_Device_SyncAction_Failure( SSM_UPNP_ServiceHdl service_handle,
                                              const char * action_name,
                                              SYSTEMUTIL_XML_Node_t action_request,
                                              SYSTEMUTIL_XML_Node_t action_result,
                                              int32_t *errorcode,
                                              char **errorString)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Device_SyncAction_Failure");

    *errorcode = SSM_UPNP_SOAP_E_ACTION_FAILED;
    *errorString = "SSM_UPNP_SOAP_E_ACTION_FAILED";

    action_result = action_result;
    action_request = action_request;

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

void SSM_UPNP_TEST_Device_Action_LongName( SSM_UPNP_ServiceHdl service_handle,
                                              const char * action_name,
                                              SYSTEMUTIL_XML_Node_t action_request,
                                              SYSTEMUTIL_XML_Node_t action_result,
                                              int32_t *errorcode,
                                              char **errorString)
{
   SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Device_Action_LongName");

    /*check if  action name has been shortened*/
    if (strcmp(action_name, "X_NDS_GetBookingConflictSessionHandle") == 0)
     {
         /*Call action result creation to construct action result xml file*/
        if (SSM_UPNP_TEST_ActionResult_Create( (const char *)f_SSM_UPNP_TEST_action_table[3].ActionNames,
                                               "X_NDS_GetBookingConflictSessionHandle",
                                               "0",
                                               (const uint8_t *)f_SSM_UPNP_TEST_action_table[3].service_type,
                                               action_result) != SSM_UPNP_STATUS_OK)
        {
            SSM_UPNP_TEST_DBG_INFO(("SSM_UPNP_TEST_Device_Action_LongName failed"));
        }
        else
        {
            SSM_UPNP_TEST_DBG_INFO(("SSM_UPNP_TEST_Device_Action_LongName success"));

        }

    }

    errorcode = errorcode;
    errorString = errorString;

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}


void SSM_UPNP_TEST_Device_Action_SetChannel( SSM_UPNP_ServiceHdl service_handle,
                                            const char * action_name,
                                            SYSTEMUTIL_XML_Node_t action_request,
                                            SYSTEMUTIL_XML_Node_t action_result,
                                            int32_t *errorcode,
                                            char **errorString)
{
    SYSTEMUTIL_XML_Node_t arg_node = NULL;
    const uint8_t *arg_value;
    const char *state_variable_name[SSM_UPNP_TEST_STATE_VAR_MAX] = {(const char*)"Channel", NULL};
    char *state_variable_value[SSM_UPNP_TEST_STATE_VAR_MAX] = {(char*)"", NULL};

    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Device_Action_SetChannel");

    /*Read out action argument from action request xml node */
    arg_node = SYSTEMUTIL_XML_Node_getFirstChild(action_request);
    arg_value = SYSTEMUTIL_XML_Node_getNodeValue(arg_node);
    SSM_UPNP_TEST_StringCopy(state_variable_value[0], (const char*)arg_value, (size_t)SSM_UPNP_TEST_STATE_VAR_MAX - 1U);

    /*Call action result creation to construct action result xml file*/
    if (SSM_UPNP_TEST_ActionResult_Create( (const char *)f_SSM_UPNP_TEST_action_table[2].ActionNames,
                                           "NewChannel",
                                           (const char *)arg_value,
                                           (const uint8_t *)f_SSM_UPNP_TEST_action_table[2].service_type,
                                           action_result) != SSM_UPNP_STATUS_OK)
    {
        SSM_UPNP_TEST_DBG_INFO(("SSM_UPNP_TEST_Device_Action_SetChannel failed"));
    }
    else
    {
        SSM_UPNP_TEST_DBG_INFO(("SSM_UPNP_TEST_Device_Action_SetChannel success"));
        /*Set state variable from strings*/
        if (SSM_UPNP_Device_Service_SetStateVariablesFromStrings(f_SSM_UPNP_TEST_action_table[2].service_handle,
                                                                 1U,
                                                                 state_variable_name,
                                                                 (const char **)state_variable_value) == SSM_UPNP_STATUS_ERROR)
        {
            SSM_UPNP_TEST_DBG_ERROR(("Failed to set state variable: state variable %s, value to be set %s",
                                state_variable_name[0],
                                state_variable_value[0]));
        }
    }

    errorcode = errorcode;
    errorString = errorString;

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/*Initialise the sync action table*/
void SSM_UPNP_TEST_ActionTable_Init(void)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_ActionTable_Init");

    SSM_UPNP_TEST_StringCopy(f_SSM_UPNP_TEST_action_table[0].ActionNames, "PowerOn", (size_t)SSM_UPNP_TEST_ACTION_ARG_NAME_MAXLEN - 1U);
    f_SSM_UPNP_TEST_action_table[0].Action = SSM_UPNP_TEST_Device_Action_Poweron;
    f_SSM_UPNP_TEST_action_table[0].service_handle = f_SSM_UPNP_TEST_service_handle[0];
    SSM_UPNP_TEST_StringCopy(f_SSM_UPNP_TEST_action_table[0].service_type, g_SSM_UPNP_TEST_service_type[0], (size_t)SSM_UPNP_TEST_SERVICE_TYPE_MAXLEN - 1U);

    SSM_UPNP_TEST_StringCopy(f_SSM_UPNP_TEST_action_table[1].ActionNames, "Poweroff", (size_t)SSM_UPNP_TEST_ACTION_ARG_NAME_MAXLEN - 1U);
    f_SSM_UPNP_TEST_action_table[1].Action = SSM_UPNP_TEST_Device_Action_Poweroff;
    f_SSM_UPNP_TEST_action_table[1].service_handle = f_SSM_UPNP_TEST_service_handle[0];
    SSM_UPNP_TEST_StringCopy(f_SSM_UPNP_TEST_action_table[1].service_type, g_SSM_UPNP_TEST_service_type[0], (size_t)SSM_UPNP_TEST_SERVICE_TYPE_MAXLEN - 1U);

    SSM_UPNP_TEST_StringCopy(f_SSM_UPNP_TEST_action_table[2].ActionNames, "SetChannel", (size_t)SSM_UPNP_TEST_ACTION_ARG_NAME_MAXLEN - 1U);
    f_SSM_UPNP_TEST_action_table[2].Action = SSM_UPNP_TEST_Device_Action_SetChannel;
    f_SSM_UPNP_TEST_action_table[2].service_handle = f_SSM_UPNP_TEST_service_handle[1];
    SSM_UPNP_TEST_StringCopy(f_SSM_UPNP_TEST_action_table[2].service_type, g_SSM_UPNP_TEST_service_type[1], (size_t)SSM_UPNP_TEST_SERVICE_TYPE_MAXLEN - 1U);


    SSM_UPNP_TEST_StringCopy(f_SSM_UPNP_TEST_action_table[3].ActionNames, "X_NDS_GetBookingConflictSessionHandle", (size_t)SSM_UPNP_TEST_ACTION_ARG_NAME_MAXLEN - 1U);
    f_SSM_UPNP_TEST_action_table[3].Action = SSM_UPNP_TEST_Device_Action_LongName;
    f_SSM_UPNP_TEST_action_table[3].service_handle = f_SSM_UPNP_TEST_service_handle[0];
    SSM_UPNP_TEST_StringCopy(f_SSM_UPNP_TEST_action_table[3].service_type, g_SSM_UPNP_TEST_service_type[0], (size_t)SSM_UPNP_TEST_SERVICE_TYPE_MAXLEN - 1U);

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

void SSM_UPNP_TEST_StartStop_callback( SSM_UPNP_ListenerHdl listener_handle, bool upnp_flag)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_Test_UNNP_StartStop_callback");
    SSM_UPNP_TEST_DBG_INFO(("SSM_Test_UNNP_StartStop_callback"));

    f_SSM_UPNP_TEST_flag = upnp_flag;

    SSM_UPNP_TEST_DBG_INFO(("UPNP start/stop event listener %d, upnp flag %d", listener_handle, f_SSM_UPNP_TEST_flag));

    (void)sem_post(&g_upnp_start_sem);

    f_SSM_UPNP_TEST_flag = f_SSM_UPNP_TEST_flag;

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

void SSM_UPNP_TEST_Status_callback( SSM_UPNP_ListenerHdl listener_handle, SSM_UPNP_STATUS upnp_status, SSM_UPNP_UserTag user_tag)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Status_callback");

    SSM_UPNP_TEST_DBG_INFO(("UPNP status event listener %d, upnp status 0x%x, user_tag %d", listener_handle, upnp_status, user_tag));

    switch(user_tag)
    {
    case SSM_UPNP_TEST_LISTENER_TAG_1:
        f_SSM_UPNP_TEST_Listener_upnp_status[0]  = upnp_status;
        f_SSM_UPNP_TEST_Listener_user_tag[0]     = user_tag;
        break;
    case SSM_UPNP_TEST_LISTENER_TAG_2:
        f_SSM_UPNP_TEST_Listener_upnp_status[1]  = upnp_status;
        f_SSM_UPNP_TEST_Listener_user_tag[1]     = user_tag;
        break;
    default:
        SSM_UPNP_TEST_DBG_INFO(("unexpected user_tag %d", user_tag));
        break;
    }

    (void)sem_post(&g_upnp_enable_sem);

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/*Build up action request xml node*/
SYSTEM_STATUS SSM_UPNP_TEST_ActionRequest_Create( const char*action_name,
                                        const char *arg_name,
                                        const char *arg_value,
                                        const char *service_type,
                                        SYSTEMUTIL_XML_Document_t action_request)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_XML_Element_t child_element;
    char action_name_node[SSM_UPNP_TEST_DEVICE_ACTION_NAME_MAXLEN+2U];
    uint8_t *p;

    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_ActionRequest_Create");

    if ((action_name != NULL) && (service_type != NULL))
    {
        (void)snprintf(action_name_node, SSM_UPNP_TEST_DEVICE_ACTION_NAME_MAXLEN+2U, "u:%s", action_name);
         if (SSM_UPNP_TEST_XML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) action_request,
                                                   &child_element,
                                                   (const uint8_t*)action_name_node,
                                                   "http://www.w3.org/2000/xmlns/",
                                                   (const uint8_t*)"xmlns:u",
                                                   (const uint8_t*)service_type) == SSM_UPNP_STATUS_OK)
         {
             if ((arg_name != NULL) && (arg_value != NULL))
             {
                 if (SSM_UPNP_TEST_XML_AppendChildElementAndText((SYSTEMUTIL_XML_Node_t)child_element,
                                                             arg_name,
                                                             (const uint8_t*)arg_value) == SSM_UPNP_STATUS_OK)
                 {
                     p = SYSTEMUTIL_XML_DocumenttoString(action_request, g_SSM_UPNP_TEST_ctx);
                     if (p != NULL)
                     {
                         SSM_UPNP_TEST_PRINTF(("action request xml is %s\n", p));
                         status = SSM_UPNP_STATUS_OK;
                         SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);
                         p = NULL;
                     }
                 }
                 else
                 {
                     SSM_UPNP_TEST_DBG_ERROR(("Failed to create action request xml reference"));
                 }
             }
             else
             {
                 p = SYSTEMUTIL_XML_DocumenttoString(action_request, g_SSM_UPNP_TEST_ctx);
                 if (p != NULL)
                 {
                     SSM_UPNP_TEST_PRINTF(("action request xml is %s\n", p));
                     SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);
                     p = NULL;
                 }
                 status = SSM_UPNP_STATUS_OK;
                 SSM_UPNP_TEST_DBG_INFO(("No input arguments applied on the action %s", action_name));
             }
         }

         action_request = action_request;
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
    return status;

}

/*Build up action request xml document*/
SYSTEM_STATUS SSM_UPNP_TEST_ActionResult_Create( const char *action_name,
                                       const char *arg_name,
                                       const char *arg_value,
                                       const uint8_t *service_type,
                                       SYSTEMUTIL_XML_Node_t action_result)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_XML_Element_t child_element = NULL;
    uint8_t actionResponse[SSM_UPNP_TEST_ACTION_RESPONSE_SIZE];
    uint8_t *p;

    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_ActionResult_Create");

    /*Add header to action result XML*/
    (void)snprintf((char*)actionResponse, SSM_UPNP_TEST_ACTION_RESPONSE_SIZE, "u:%sResponse", action_name);
    if (SYSTEMUTIL_XML_Document_createElement(SYSTEMUTIL_XML_Node_getOwnerDocument(action_result),
                                              actionResponse,
                                              &child_element) == SYSTEMUTIL_STATUS_OK)
    {
        if (SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)action_result,(SYSTEMUTIL_XML_Node_t) child_element) == SYSTEMUTIL_STATUS_OK)
        {
            if (SYSTEMUTIL_XML_Element_setAttribute(child_element,
                                         (const DOMString)"xmlns:u",
                                         (const DOMString)service_type) == SYSTEMUTIL_STATUS_OK)
            {
                /*Append argument node to action result xml*/
                if (SSM_UPNP_TEST_XML_AppendChildElementAndText((SYSTEMUTIL_XML_Node_t) child_element, arg_name, (const uint8_t*)arg_value) != SSM_UPNP_STATUS_OK)
                {
                    SSM_UPNP_TEST_DBG_ERROR(("Failed to append argument node to action result xml"));
                }
                else
                {
                    status = SSM_UPNP_STATUS_OK;
                    p = SYSTEMUTIL_XML_DocumenttoString(SYSTEMUTIL_XML_Node_getOwnerDocument(action_result),
                                                        g_SSM_UPNP_TEST_ctx);
                    if (p != NULL)
                    {
                        SSM_UPNP_TEST_PRINTF(("action result xml is created as %s", p));
                        SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);
                        p = NULL;
                    }
                }
            }
        }
    }

    action_result = action_result;

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
    return status;
}

/*Build up error action response xml document*/
SYSTEM_STATUS SSM_UPNP_TEST_Action_ErrorResponse_Create( SYSTEMUTIL_XML_Node_t action_result,
                                                         int32_t error_code,
                                                         const char *error_text)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint8_t errorCode[SSM_UPNP_TEST_ACTION_RESPONSE_SIZE];
    SYSTEMUTIL_XML_Element_t child_element;
    DOMString p = NULL;
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Action_ErrorResponse");

    (void)snprintf((char*)errorCode, SSM_UPNP_TEST_ACTION_RESPONSE_SIZE, "%d", (int)error_code);

    if (SYSTEMUTIL_XML_Document_createElement(SYSTEMUTIL_XML_Node_getOwnerDocument(action_result),
                                              (const DOMString)"UPnPError",
                                              &child_element) == SYSTEMUTIL_STATUS_OK)
    {
        if (SYSTEMUTIL_XML_Node_appendChild(action_result,(SYSTEMUTIL_XML_Node_t) child_element) == SYSTEMUTIL_STATUS_OK)
        {
            if (SYSTEMUTIL_XML_Element_setAttribute(child_element,
                                                    (const DOMString)"xmlns",
                                                    (const DOMString)"urn:schemas-upnp-org:control-1-0") == SYSTEMUTIL_STATUS_OK)
            {
                /*Append argument node to action result xml*/
                if (SSM_UPNP_TEST_XML_AppendChildElementAndText((SYSTEMUTIL_XML_Node_t) child_element, "errorCode", (const uint8_t*)errorCode) != SSM_UPNP_STATUS_OK)
                {
                    SSM_UPNP_TEST_DBG_ERROR(("Failed to append argument node to action result xml"));
                }
                else if (SSM_UPNP_TEST_XML_AppendChildElementAndText((SYSTEMUTIL_XML_Node_t) child_element, "errorDescription", (const uint8_t*)error_text) != SSM_UPNP_STATUS_OK)
                {
                    SSM_UPNP_TEST_DBG_ERROR(("Failed to append argument node to action result xml"));
                }
                else
                {
                    status = SSM_UPNP_STATUS_OK;
                    p = SYSTEMUTIL_XML_DocumenttoString(SYSTEMUTIL_XML_Node_getOwnerDocument(action_result),
                                                        g_SSM_UPNP_TEST_ctx);
                    if (p != NULL)
                    {
                        SSM_UPNP_TEST_PRINTF(("action result xml is created as %s", p));
                        SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);
                        p = NULL;
                    }
                }
            }
        }
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
    return status;

}

void SSM_UPNP_TEST_Service_Action_Sync_cb( SSM_UPNP_ServiceHdl service_handle,
                                           const char* action_name,
                                           SYSTEMUTIL_XML_Node_t action_request,
                                           SYSTEMUTIL_XML_Node_t action_result,
                                           int32_t *p_error_code,
                                           char **p_error_text )
{
    uint8_t *action_request_buf = NULL;
    uint8_t *action_result_buf = NULL;
    uint8_t i;

    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Service_Action_Sync_cb");

    /*Get action index from action table*/
    for (i = 0U; i < SSM_UPNP_TEST_SERVICE_COUNT; i++)
    {
        if (strcmp (action_name, f_SSM_UPNP_TEST_action_table[i].ActionNames) == 0)
        {
            /*Call action handler function*/
            f_SSM_UPNP_TEST_action_table[i].Action(service_handle, action_name, action_request, action_result, p_error_code, p_error_text);
            /*Print action request node*/
            action_request_buf = SYSTEMUTIL_XML_NodetoString(action_request, g_SSM_UPNP_TEST_ctx);
            action_result_buf = SYSTEMUTIL_XML_NodetoString(action_result, g_SSM_UPNP_TEST_ctx);

            if (action_request_buf != NULL)
            {
                SSM_UPNP_TEST_DBG_INFO(("Action request is added: action requst %s, action_name %s, service_handle %d",
                                    action_result_buf,
                                    action_name,
                                    service_handle));
            }
            /*Print out action result node*/
            if (action_result_buf != NULL)
            {
                SSM_UPNP_TEST_DBG_INFO(("Action response %s", action_result_buf));
            }

            SYSTEMUTIL_XML_FreeDOMString(action_request_buf, g_SSM_UPNP_TEST_ctx);
            SYSTEMUTIL_XML_FreeDOMString(action_result_buf, g_SSM_UPNP_TEST_ctx);
            break;
        }
    }

    p_error_code = p_error_code;
    p_error_text = p_error_text;

    SSM_UPNP_TEST_DBG_FN_EXIT(0);

}


/** @brief Asynchronous action request on a service. Action request node
  * will contain the body of the action and is owned by SSM. Action reply is sent
  * by the client via call to #SSM_UPNP_Device_ServiceActionResults.
  */
void SSM_UPNP_TEST_Service_Action_Async_cb( SSM_UPNP_ServiceHdl service_handle,
                                            const char* action_name,
                                            SYSTEMUTIL_XML_Node_t action_request,
                                            SYSTEMUTIL_XML_Node_t action_result,
                                            void* cookie )
{
    uint8_t *action_request_buf = NULL;
    uint8_t *action_result_buf = NULL;
    int32_t error_code;
    char *error_text = NULL;
    uint8_t i;

    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Service_Action_Async_cb");

    /*Print action request*/
    action_request_buf = SYSTEMUTIL_XML_NodetoString(action_request, g_SSM_UPNP_TEST_ctx);
    if (action_request_buf != NULL)
    {
        SSM_UPNP_TEST_DBG_INFO(("Action request is added: action requst %s, action_name %s, service_handle %d",
                            action_request_buf,
                            action_name,
                            service_handle));
    }
    SYSTEMUTIL_XML_FreeDOMString(action_request_buf, g_SSM_UPNP_TEST_ctx);

    /*Add action response*/
    for (i = 0U; i < SSM_UPNP_TEST_ACTION_MAX; i++)
    {
        /*Get action index from action table*/
        if (strcmp (action_name, f_SSM_UPNP_TEST_action_table[i].ActionNames) == 0)
        {
            /*Call action handler function*/
            f_SSM_UPNP_TEST_action_table[i].Action(service_handle, action_name, action_request, action_result, &error_code, &error_text);
            break;
        }
    }

    /*Call #SSM_UPNP_Device_ServiceActionResults*/
    if (SSM_UPNP_Device_ServiceActionResults(service_handle,
                                             action_name,
                                             action_request,
                                             action_result,
                                             &error_code,
                                             &error_text,
                                             NULL) == SSM_UPNP_STATUS_OK)
    {
        /*Print action request*/
        action_result_buf = SYSTEMUTIL_XML_NodetoString(action_result, g_SSM_UPNP_TEST_ctx);
        if (action_result_buf != NULL)
        {
            SSM_UPNP_TEST_DBG_INFO(("Async action response %s", action_result_buf));
        }
        SYSTEMUTIL_XML_FreeDOMString(action_result_buf, g_SSM_UPNP_TEST_ctx);
    }
    else
    {
        SSM_UPNP_TEST_DBG_ERROR(("Failed to get action result"));
    }

    cookie = cookie;

    SSM_UPNP_TEST_DBG_FN_EXIT(0);

}


void SSM_UPNP_TEST_Client_Event_cb( SSM_UPNP_ClientHdl client_handle,
                                    SSM_UPNP_ServiceHdl service_handle,
                                    SSM_UPNP_UserTag user_tag,
                                    size_t num_var,
                                    SYSTEMUTIL_XML_Document_t values)
{
    uint8_t *xmlbuf = NULL;
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Client_Event_cb");

    SSM_UPNP_TEST_DBG_INFO(("Received event notification: client handle %d, service handle %d, num_var: %d",
                        client_handle,
                        service_handle,
                        num_var));

    xmlbuf = SYSTEMUTIL_XML_NodetoString((SYSTEMUTIL_XML_Node_t) values, g_SSM_UPNP_TEST_ctx);
    if (xmlbuf != NULL)
    {
        SSM_UPNP_TEST_DBG_INFO(("Changed state variables: %s\n", xmlbuf));
        SYSTEMUTIL_XML_FreeDOMString(xmlbuf, g_SSM_UPNP_TEST_ctx);
        xmlbuf = NULL;
    }

    /* Free the xml document */
    if (values != NULL)
    {
        SYSTEMUTIL_XML_Document_free(values);
    }
    sem_post(&f_upnp_event_sem);

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

void SSM_UPNP_TEST_Client_Error_cb( SSM_UPNP_ClientHdl client_handle,
                                    SSM_UPNP_ServiceHdl service_handle,
                                    SSM_UPNP_UserTag user_tag,
                                    SYSTEM_EXCEPTION_Type error_code)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Client_Error_cb");


    SSM_UPNP_TEST_DBG_INFO(("error_code %u", error_code));
    f_upnp_error_cb_value = error_code;
    sem_post(&f_upnp_error_cb_sem);

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}


void SSM_UPNP_TEST_Client_GetDeviceDesc_cb(SSM_UPNP_ClientHdl client_handle,
                                           SSM_UPNP_ServiceHdl service_handle,
                                           SSM_UPNP_UserTag user_tag,
                                           char *base_url,
                                           char *xml_doc)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Client_GetDeviceDesc_cb");

    SSM_UPNP_TEST_DBG_INFO(("Client %d service %d user_tag %d",
                        client_handle,
                        service_handle,
                        user_tag));

    if (xml_doc != NULL)
    {
        SSM_UPNP_TEST_DBG_INFO(("Device description XML is %s", xml_doc));
        (void)g_SSM_UPNP_TEST_ctx->freeFn(xml_doc);
    }
    else
    {
        SSM_UPNP_TEST_DBG_INFO(("Device description XML is NULL" ));
    }

    if (base_url != NULL)
    {
        SSM_UPNP_TEST_DBG_INFO(("Device baseURL is %s", base_url));

        if(strncmp("http://", base_url, 7U) != 0)
        {
            CU_FAIL("base_url invalid, doesn't start http://");
        }

        (void)g_SSM_UPNP_TEST_ctx->freeFn(base_url);
    }
    else
    {
         SSM_UPNP_TEST_DBG_INFO(("Device baseURL is NULL" ));
    }

    (void)sem_post(&f_test_getInfo_sem);

    base_url = base_url;
    xml_doc = xml_doc;

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}
void SSM_UPNP_TEST_Client_GetServiceDesc_cb(SSM_UPNP_ClientHdl client_handle,
                                            SSM_UPNP_ServiceHdl service_handle,
                                            SSM_UPNP_UserTag user_tag,
                                            char *xml_doc)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Client_GetServiceDesc_cb");


    SSM_UPNP_TEST_DBG_INFO(("Client %d service %d user_tag %d",
                        client_handle,
                        service_handle,
                        user_tag));

    if (xml_doc != NULL)
    {
        SSM_UPNP_TEST_DBG_INFO(("Service description XML is %s", xml_doc));
        (void)g_SSM_UPNP_TEST_ctx->freeFn(xml_doc);
    }
    else
    {
        SSM_UPNP_TEST_DBG_INFO(("Service description document is NULL"));
    }

    (void)sem_post(&f_test_getInfo_sem);

    xml_doc = xml_doc;

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}
void SSM_UPNP_TEST_Client_SubscribeServiceListEx_cb(SSM_UPNP_ClientHdl client_handle,
                                                    size_t num_services,
                                                    SSM_UPNP_ClientServiceStructEx** service_struct_ex,
                                                    SSM_UPNP_SERVICE_STATUS service_status )
{
    /* Call with old service_struct */
    SSM_UPNP_ClientServiceStruct **p_service_struct_pointer_array;
    SSM_UPNP_ClientServiceStruct *p_service_struct_array;

    uint32_t i = 0;

    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Client_SubscribeServiceListEx_cb");

    /* An array of pointers */
    p_service_struct_pointer_array = MEMMAN_API_CallocStaticP(gpSSM_UPNP_TEST_MemoryPoolHandle, num_services, sizeof(SSM_UPNP_ClientServiceStruct *));
    /* The array */
    p_service_struct_array         = MEMMAN_API_CallocStaticP(gpSSM_UPNP_TEST_MemoryPoolHandle, num_services, sizeof(SSM_UPNP_ClientServiceStructEx));


    for(i = 0; i < num_services; i++)
    {

        p_service_struct_pointer_array[i] = &p_service_struct_array[i];

        p_service_struct_pointer_array[i]->device_udn            = service_struct_ex[i]->device_udn;
        p_service_struct_pointer_array[i]->device_friendly_name  = service_struct_ex[i]->device_friendly_name;
        p_service_struct_pointer_array[i]->dlna_info             = service_struct_ex[i]->dlna_info;
        p_service_struct_pointer_array[i]->dlna_info_count       = service_struct_ex[i]->dlna_info_count;
        p_service_struct_pointer_array[i]->service_type          = service_struct_ex[i]->service_type;
        p_service_struct_pointer_array[i]->service_handle        = service_struct_ex[i]->service_handle;
        p_service_struct_pointer_array[i]->service_description   = NULL;
        SSM_UPNP_TEST_DBG_INFO(("Service index %d handle %d status 0x%x", i, p_service_struct_pointer_array[i]->service_handle, service_status));
    }

    /* MISRA */
    service_struct_ex = service_struct_ex;

    SSM_UPNP_TEST_Client_SubscribeServiceList_cb(client_handle, num_services, p_service_struct_pointer_array, service_status);

    MEMMAN_API_FreeStaticP(gpSSM_UPNP_TEST_MemoryPoolHandle, p_service_struct_pointer_array);
    MEMMAN_API_FreeStaticP(gpSSM_UPNP_TEST_MemoryPoolHandle, p_service_struct_array);

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}



void SSM_UPNP_TEST_Client_SubscribeServiceList_cb( SSM_UPNP_ClientHdl client_handle,
                                                   size_t num_services,
                                                   SSM_UPNP_ClientServiceStruct** service_struct,
                                                   SSM_UPNP_SERVICE_STATUS service_status )
{
    size_t i, j, p;
    static uint32_t total_count_callback = 0U;
    static uint32_t total_posted_semaphore = 0U;

    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Client_SubscribeServiceList_cb");

    SSM_UPNP_TEST_DBG_INFO(("Client %d subscribes service list: num_services %d, service_status %d",
                        client_handle,
                        num_services,
                        service_status));

    if ((service_struct != NULL) /*&& (service_status == SSM_UPNP_SERVICE_STATUS_ACTIVE)*/)
    {
        for (i = 0U; i < num_services; i++)
        {
            bool service_found = false;
            SSM_UPNP_TEST_DBG_INFO(("Service information: device UDN %s, device friendly name %s, service type %s, service handle %d, XML 0x%x",
                               service_struct[i]->device_udn,
                               service_struct[i]->device_friendly_name,
                               service_struct[i]->service_type,
                               service_struct[i]->service_handle,
                               service_struct[i]->service_description));

            if (strstr(service_struct[i]->service_type, "urn:") == NULL)
            {
                SSM_UPNP_TEST_DBG_ERROR(("Unexpected service type %s", service_struct[i]->service_type));
                CU_FAIL("Unexpected service type");
            }

            if ((service_struct[i]->dlna_info_count != 0U) && (service_struct[i]->dlna_info != NULL))
            {
                for (p = 0U; p < service_struct[i]->dlna_info_count; p++)
                {
                    SSM_UPNP_TEST_DBG_INFO(("DLNA information: device class %s, major version %d, minor version %d",
                                       service_struct[i]->dlna_info[p].device_class,
                                       service_struct[i]->dlna_info[p].version_major,
                                       service_struct[i]->dlna_info[p].version_minor));
                }
            }

            for (j = 0U; j < f_test_subscribed_service_count; j++)
            {
                if (service_struct[i]->service_handle == f_test_subscribed_service_info[j].service_handle)
                {
                    service_found = true;
                    SSM_UPNP_TEST_DBG_INFO(("Service %d is already known by client %d", service_struct[i]->service_handle,
                                                                                   f_test_subscribed_service_info[j].client_handle));
                    break;
                }
            }

            if (service_found == true)                          /*  at the moment we don't care which client we are counting for   */
            {                                                   /*  usually all clients xml is freed in tests so it doesn't matter */
                if(f_test_subscribed_service_info[j].xml != service_struct[i]->service_description)
                {
                    SSM_UPNP_TEST_DBG_INFO(("XML change for f_service_info[%d] hdl %d xml count is %d XML was %p now %p", j, f_test_subscribed_service_info[j].service_handle, f_test_subscribed_service_info[j].xml_count, f_test_subscribed_service_info[j].xml, service_struct[i]->service_description));
                    while( f_test_subscribed_service_info[j].xml_count-- )
                    {
                        (void)SSM_UPNP_Client_XMLRelease(f_test_subscribed_service_info[j].xml);
                    }
                    f_test_subscribed_service_info[j].xml_count = 0U;
                    f_test_subscribed_service_info[j].xml = service_struct[i]->service_description;
                }
                f_test_subscribed_service_info[j].xml_count++;
                SSM_UPNP_TEST_DBG_INFO(("f_service_info[%d] hdl %d xml count is %d", j, f_test_subscribed_service_info[j].service_handle, f_test_subscribed_service_info[j].xml_count));
            }
            else
            {
                SSM_UPNP_TEST_DBG_INFO(("Maintion a copy of service information in the test code client %d service %d",client_handle,service_struct[i]->service_handle));

                SSM_UPNP_TEST_StringCopy(f_test_subscribed_service_info[f_test_subscribed_service_count].service_type, service_struct[i]->service_type, (size_t)SSM_UPNP_TEST_SERVICE_TYPE_MAXLEN - 1U);
                SSM_UPNP_TEST_StringCopy(f_test_subscribed_service_info[f_test_subscribed_service_count].device_udn, service_struct[i]->device_udn, (size_t)SSM_UPNP_TEST_DEVICE_UDN_SIZE - 1U);
                f_test_subscribed_service_info[f_test_subscribed_service_count].client_handle = client_handle;
                f_test_subscribed_service_info[f_test_subscribed_service_count].service_handle = service_struct[i]->service_handle;
                f_test_subscribed_service_info[f_test_subscribed_service_count].xml = service_struct[i]->service_description;
                SSM_UPNP_TEST_DBG_INFO(("f_service_info[%d] is %d", f_test_subscribed_service_count, f_test_subscribed_service_info[f_test_subscribed_service_count].service_handle));
                f_test_subscribed_service_info[f_test_subscribed_service_count].xml_count = 1U;

                f_test_subscribed_service_count++;

            }
        }
    }

    switch(f_SSM_UPNP_TEST_type)
    {
        case TEST_NOT_PRESENT:
        {
            break;
        }

        case TEST_IF_FAIL:
        case TEST_IF_PASS:
        case TEST_IF_DIFF:
        {
            SYSTEMALARM_ALARM_INFO aliveAlarm;
            SYSTEMALARM_ALARM_INFO ReAdertiseAlarm;
            if (service_status == SSM_UPNP_SERVICE_STATUS_ACTIVE)
            {
                if (f_ssm_test_alarm_handle == SYSTEMALARM_HANDLE_ILLEGAL)
                {
                    /*Set alarm for device ALIVE message*/
                    aliveAlarm.is_absolute = false;
                    aliveAlarm.alarm_data.rel_info.callback = SSM_UPNP_TEST_Client_DeviceAlarm_cb;
                    aliveAlarm.alarm_data.rel_info.is_repeating = false;
                    aliveAlarm.alarm_data.rel_info.timeout = SSM_UPNP_TEST_DEVICE_EXPIRE_TIME_PLUS*1000U;
                    aliveAlarm.alarm_data.rel_info.user_data = (uint32_t)f_SSM_UPNP_TEST_type;

                    if (SYSTEMALARM_Set(&aliveAlarm,&f_ssm_test_alarm_handle) != SYSTEMALARM_STATUS_OK)
                    {
                        SSM_UPNP_TEST_DBG_ERROR(("Failed to set timeout for device alive event"));
                    }
                    else
                    {
                        SSM_UPNP_TEST_DBG_INFO(("Successfully set alarm for device timeout"));

                        /*Device re-advertisement success case test*/
                        if ((f_SSM_UPNP_TEST_type == TEST_IF_PASS) || (f_SSM_UPNP_TEST_type == TEST_IF_DIFF))
                        {
                             SSM_UPNP_TEST_DBG_INFO(("Set alarm to send out device advertisement second time"));

                             /*Set alarm to send ALIVE message again*/
                             ReAdertiseAlarm.is_absolute = false;
                             ReAdertiseAlarm.alarm_data.rel_info.callback = SSM_UPNP_TEST_Client_DeviceReAdvertise_send;
                             ReAdertiseAlarm.alarm_data.rel_info.is_repeating = false;
                             ReAdertiseAlarm.alarm_data.rel_info.timeout = SSM_UPNP_TEST_DEVICE_EXPIRE_TIME_MINUS*1000U;

                             if (SYSTEMALARM_Set(&ReAdertiseAlarm,&f_ssm_test_alarm_2_handle) != SYSTEMALARM_STATUS_OK)
                             {
                                 SSM_UPNP_TEST_DBG_ERROR(("Failed to set re-advertisement alarm"));
                                 /*Free device ALIVE alarm if error occurred*/
                                 if (SYSTEMALARM_Cancel(f_ssm_test_alarm_handle) != SYSTEMALARM_STATUS_OK)
                                 {
                                     SSM_UPNP_TEST_DBG_ERROR(("Failed to cancel device alive event"));
                                 }
                             }
                        }
                    }
                }
                else
                {
                    if (SYSTEMALARM_Cancel(f_ssm_test_alarm_handle) != SYSTEMALARM_STATUS_OK)
                    {
                        SSM_UPNP_TEST_DBG_ERROR(("Failed to cancel device alive event"));
                    }
                    else
                    {
                        SSM_UPNP_TEST_DBG_INFO(("Cancel device ALIVE alarm"));
                        f_ssm_test_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
                    }
                }
            }
            else if ((service_status == SSM_UPNP_SERVICE_STATUS_INACTIVE) && (f_ssm_test_alarm_handle != SYSTEMALARM_HANDLE_ILLEGAL))
            {
                if (SYSTEMALARM_Cancel(f_ssm_test_alarm_handle) != SYSTEMALARM_STATUS_OK)
                {
                    SSM_UPNP_TEST_DBG_ERROR(("Failed to cancel device alive event"));
                }
                else
                {
                    /*Invalidate alarm handle*/
                    SSM_UPNP_TEST_DBG_INFO(("Cancel device ALIVE alarm"));
                    f_ssm_test_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
                }

                if (f_SSM_UPNP_TEST_type == TEST_IF_FAIL)
                {
                    CU_PASS("Device timeout test - PASSED");
                }
                else if (f_SSM_UPNP_TEST_type == TEST_IF_PASS)
                {
                    CU_FAIL("Device re-advertisement test - FAILED");
                }
                else if (f_SSM_UPNP_TEST_type == TEST_IF_DIFF)
                {
                    SSM_UPNP_TEST_DBG_INFO(("Got requested BYEBYE event"));
                }
                else
                {
                    /*MISRA*/
                }

                (void)sem_post(&f_ssm_upnp_test_sem);
            }
            else
            {
                /* MISRA */
            }

            break;
        }

        default:
            SSM_UPNP_TEST_DBG_INFO(("default"));
            break;
    }


    /*Free service xml*/
    if (service_struct != NULL)
    {
        for (i = 0U; i < num_services; i++)
        {
            if ((service_struct[i]->service_description == NULL) &&
                (!SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_MONITOR_SERVICE_EX_TEST)))
            {
                CU_FAIL("Service XML is null");
            }
        }
    }

    if (f_test_count_callback >= f_num_callback)
    {
        SSM_UPNP_TEST_DBG_INFO(("unexpected callback f_test_count_callback %u, f_num_callback %u",f_test_count_callback, f_num_callback));
        if ((f_checks_off == false) &&
            (f_test_count_callback > 0))
        {
            CU_FAIL("unexpected callback SSM_UPNP_TEST_Client_SubscribeServiceList_cb");
            SSM_UPNP_TEST_DBG_ERROR(("unexpected callback SSM_UPNP_TEST_Client_SubscribeServiceList_cb"));
            f_test_unexpected_cb = true;
        }
    }
    else
    {
        f_test_count_callback++;
        SSM_UPNP_TEST_DBG_INFO(("count_callback %d",f_test_count_callback));
        SSM_UPNP_TEST_DBG_INFO(("expected_callback %d",f_num_callback));
        if (f_test_count_callback == f_num_callback)
        {
            SSM_UPNP_TEST_DBG_INFO(("posted semaphore "));
            (void)sem_post(&f_upnp_monitor_services_sem);
            f_test_count_callback = 0U;
            f_num_callback = 0U;
            total_posted_semaphore++;
        }
    }

    service_struct = service_struct;

    total_count_callback ++;
    SSM_UPNP_TEST_DBG_INFO(("total_count_callback %d,g_sync_ssm_upnp_ptr->msearch_count %d,total_posted_semaphore %d",total_count_callback, g_sync_ssm_upnp_ptr->msearch_count,total_posted_semaphore));
    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

void SSM_UPNP_TEST_Client_SubscribeServiceList_FusionGatewayNotCalled_cb(SSM_UPNP_ClientHdl client_handle,
                                                                      size_t num_services,
                                                                      SSM_UPNP_ClientServiceStruct** service_struct,
                                                                      SSM_UPNP_SERVICE_STATUS service_status )
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Client_SubscribeServiceList_FusionGatewayNotCalled_cb");

    SSM_UPNP_TEST_Client_SubscribeServiceList_cb(client_handle, num_services, service_struct, service_status);

    SSM_UPNP_TEST_DBG_INFO(("We should be ingnoring this MSearch result"));
    CU_FAIL("We should be ignoring this MSearch result");
}

/*Device ALIVE alarm timeout handler*/
void SSM_UPNP_TEST_Client_DeviceAlarm_cb(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data)
{
    SSM_UPNP_TEST_TYPE test_type = (SSM_UPNP_TEST_TYPE) data;
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Client_DeviceAlarm_cb");

    /*Invalidate alarm handle*/
    f_ssm_test_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;

    switch(test_type)
    {
        case TEST_IF_FAIL:
        {
            CU_FAIL("Device timeout test - FAILED");
            break;
        }
        case TEST_IF_PASS:
        {
            CU_PASS("Device re-advertisement test - PASSED");
            break;
        }

        case TEST_IF_DIFF:
        {
            CU_PASS("Device re-advertisement w/diff URL test - PASSED");
            break;
        }

        default:
            CU_FAIL("test type: default - FAILED");
            break;
    }
    (void)sem_post(&f_ssm_upnp_test_sem);

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/*Device re-advertisement alarm timeout handler*/
void SSM_UPNP_TEST_Client_DeviceReAdvertise_send(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Client_DeviceReAdvertise_send");

    SSM_UPNP_TEST_DBG_INFO(("alarm handle 0x%x", handle));

    f_ssm_test_alarm_2_handle = SYSTEMALARM_HANDLE_ILLEGAL;
    (void)sem_post(&f_ssm_upnp_test_sem);

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

void SSM_UPNP_TEST_Client_Action_cb( SSM_UPNP_ClientHdl client_handle,
                                     SSM_UPNP_ServiceHdl service_handle,
                                     SSM_UPNP_UserTag user_tag,
                                     SYSTEM_STATUS ret_status,
                                     int32_t error_code,
                                     const char* error_text,
                                     SYSTEMUTIL_XML_Document_t action_result )
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Client_Action_cb");

    SSM_UPNP_TEST_DBG_INFO(("Client_handle: %d, service_handle: %d, user_tag %d, ret_status: %d, error_code: %d, error_text: %s",
                        client_handle,
                        service_handle,
                        user_tag,
                        ret_status,
                        error_code,
                        error_text));

    f_cb_error_code = error_code;
    if (error_text != NULL)
    {
        /*Copy the error text, so that it can be verified*/
        strncpy(f_cb_error_text,error_text,TEST_STRING_SIZE-1);
    }
    else
    {
        /*No text, blank the reporting */
        strncpy(f_cb_error_text,"",TEST_STRING_SIZE-1);
    }

    /* Free the action result document */
    if ((action_result != NULL) && (!SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_MONITOR_SERVICE_EX_TEST)))
    {
        uint8_t *xmlbuf = NULL;

        xmlbuf = SYSTEMUTIL_XML_DocumenttoString(action_result, g_SSM_UPNP_TEST_ctx);
        if (xmlbuf != NULL)
        {
            SSM_UPNP_TEST_DBG_INFO(("Action result is %s", xmlbuf));
            SYSTEMUTIL_XML_FreeDOMString(xmlbuf, g_SSM_UPNP_TEST_ctx);
            xmlbuf = NULL;
        }
        SYSTEMUTIL_XML_Document_free(action_result);
    }

    if (SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_EMBEDDED_DEVICE_TEST))
    {
        if (service_handle != f_test_subscribed_service_info[1].service_handle)
        {
            CU_FAIL("Embedded device action test failed");
        }
    }

    (void)sem_post(&g_client_action_sem);

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}


void SSM_UPNP_TEST_upnp_start_WaitingSemaphore(SSM_UPNP_START_STOP_TEST_TYPE start_stop_cb)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_upnp_start_WaitingSemaphore");
    SSM_UPNP_TEST_DBG_INFO(("start_stop_cb %d ", start_stop_cb));
    switch(start_stop_cb)
    {
        case TEST_START_UPNP:
        {
            f_ssm_test_start_upnp_flag = true;
            break;
        }
        case TEST_STOP_UPNP:
        {
            f_ssm_test_start_upnp_flag = false;
            f_ssm_test_enable_upnp_flag = false;
            break;
        }
        case TEST_UPNP_START_STOP_CALLBACK:
        {
            f_SSM_UPNP_TEST_start_stop_cb_flag = true;
            break;
        }
        default:
            break;
    }
    SSM_UPNP_TEST_DBG_INFO(("f_ssm_test_start_upnp_flag %d, f_ssm_test_start_upnp_current_flag is %d, f_SSM_UPNP_TEST_start_stop_cb_flag %d", f_ssm_test_start_upnp_flag,
        f_ssm_test_start_upnp_current_flag, f_SSM_UPNP_TEST_start_stop_cb_flag));
    if(f_SSM_UPNP_TEST_start_stop_cb_flag == true)
    {
        if(f_ssm_test_start_upnp_flag != f_ssm_test_start_upnp_current_flag)
        {
            if (sem_wait(&g_upnp_start_sem) == -1)
            {
                SSM_UPNP_TEST_DBG_INFO(("sem_wait(g_upnp_start_sem) failed"));
            }
            else
            {
                f_ssm_test_start_upnp_current_flag = f_ssm_test_start_upnp_flag;
            }
        }
    }
    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}


void SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(SSM_UPNP_ENABLE_DISABLE_TEST_TYPE enable_disable_cb)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_upnp_enable_WaitingSemaphore");
    SSM_UPNP_TEST_DBG_INFO(("enable_disable_cb %d ", enable_disable_cb));

    switch(enable_disable_cb)
    {
        case TEST_ENABLE_UPNP:
        {
            f_ssm_test_enable_upnp_flag = true;
            break;
        }
        case TEST_DISABLE_UPNP:
        {
            f_ssm_test_enable_upnp_flag = false;
            break;
        }
        default:
            break;
    }
    SSM_UPNP_TEST_DBG_INFO(("f_ssm_test_enable_upnp_flag %d, f_ssm_test_enable_upnp_current_flag is %d, f_ssm_test_start_upnp_current_flag %d",
    		f_ssm_test_enable_upnp_flag, f_ssm_test_enable_upnp_current_flag, f_ssm_test_start_upnp_current_flag));

    /* Only Wait when we go from (ENABLE to DISABLE) or (DISABLE to ENABLE )*/
    if(f_ssm_test_start_upnp_current_flag &&
            (f_ssm_test_enable_upnp_current_flag != f_ssm_test_enable_upnp_flag))
    {
        SSM_UPNP_TEST_DBG_INFO(("WAITING", enable_disable_cb));

        if (sem_wait(&g_upnp_enable_sem) == -1)
        {
            SSM_UPNP_TEST_DBG_INFO(("sem_wait(g_upnp_enable_sem) failed"));
        }
        f_ssm_test_enable_upnp_current_flag = f_ssm_test_enable_upnp_flag;
    }
    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}


void SSM_UPNP_TEST_upnp_Count_MSearchResponse(SSM_UPNP_MSEARCH_EVENT_TYPE event_type)
{
    uint32_t count_callback = 0U;
    uint32_t number_services = 1U;
    static uint32_t total_callback = 0U;
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_upnp_Count_MSearchResponse");

    /* count expected callbacks*/
    count_callback++;
    if ( SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_EMBEDDED_DEVICE_TEST))
    {
        count_callback += 3U;
    }
    SSM_UPNP_TEST_DBG_INFO((" f_num_monitor_services %d, count_callback %d, f_num_callback %d, g_sync_ssm_upnp_ptr->msearch_count %u", f_num_monitor_services, count_callback, f_num_callback, g_sync_ssm_upnp_ptr->msearch_count));

    if((event_type == TEST_MSEARCH_SEND)||(event_type == TEST_MSEARCH_RESCAN))
    {
        if(event_type == TEST_MSEARCH_RESCAN)
        {
            number_services = f_num_monitor_services;
        }
        f_num_callback += count_callback * g_sync_ssm_upnp_ptr->msearch_count * number_services;
    }
    else if((event_type == TEST_MSEARCH_NUM_MONITOR_SERVICES))
    {
        f_num_callback += f_num_monitor_services;
    }
    else
    {
        f_num_callback += count_callback *f_num_monitor_services;
    }
    total_callback += f_num_callback;
    SSM_UPNP_TEST_DBG_INFO((" f_num_callback %d, total_callback %d, g_sync_ssm_upnp_ptr->msearch_count %d ",f_num_callback, total_callback,g_sync_ssm_upnp_ptr->msearch_count ));

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}


void SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore(void)
{
    static uint32_t semaphore_pend = 0U;
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_upnp_monitor_service_WaitingSemaphore");

    semaphore_pend ++;
    SSM_UPNP_TEST_DBG_INFO((" semaphore_pend %d ",semaphore_pend));

    if (sem_wait(&f_upnp_monitor_services_sem) == -1)
    {
        SSM_UPNP_TEST_DBG_INFO(("sem_wait(g_upnp_enable_sem) failed"));
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}



void SSM_UPNP_TEST_upnp_ResetFlags(void)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_upnp_ResetFlags");

    f_ssm_test_start_upnp_flag = false;
    f_ssm_test_start_upnp_current_flag = false;
    f_SSM_UPNP_TEST_start_stop_cb_flag = false;
    f_ssm_test_enable_upnp_flag = false;
    f_ssm_test_enable_upnp_current_flag = false;

    SSM_UPNP_TEST_DBG_INFO(("f_ssm_test_enable_upnp_flag %d, f_ssm_test_enable_upnp_current_flag is %d",
            f_ssm_test_enable_upnp_flag, f_ssm_test_enable_upnp_current_flag));
}


/**@brief Append new child element and text node
   @param[in] parent_xml_node Parent xml node
   @param[in] child_element_name
   @param[in] text
*/
SYSTEM_STATUS SSM_UPNP_TEST_XML_AppendChildElementAndText(SYSTEMUTIL_XML_Node_t parent_xml_node,
                                       const char* child_element_name,
                                       const uint8_t* text)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_XML_Element_t child_element = NULL;
    SYSTEMUTIL_XML_Text_t text_node = NULL;
    uint8_t *p = NULL;

    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_XML_AppendChildElementAndText");

    if (SYSTEMUTIL_XML_Document_createElement(SYSTEMUTIL_XML_Node_getOwnerDocument(parent_xml_node),
                                              (const DOMString)child_element_name,
                                              &child_element) == SYSTEMUTIL_STATUS_OK)
    {
        SSM_UPNP_TEST_DBG_INFO(("Create child element"));
        if (SYSTEMUTIL_XML_Node_appendChild(parent_xml_node,(SYSTEMUTIL_XML_Node_t)child_element) == SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_TEST_DBG_INFO(("Append child element"));
            if (SYSTEMUTIL_XML_Document_createTextNode(SYSTEMUTIL_XML_Node_getOwnerDocument(parent_xml_node),
                                                       text,
                                                       (SYSTEMUTIL_XML_Node_t *)&text_node) == SYSTEMUTIL_STATUS_OK)
            {
                SSM_UPNP_TEST_DBG_INFO(("Create text node"));
                if (SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)child_element, (SYSTEMUTIL_XML_Node_t)text_node)== SYSTEMUTIL_STATUS_OK)
                {
                    SSM_UPNP_TEST_DBG_INFO(("Append text node"));

                    p = SYSTEMUTIL_XML_NodetoString((SYSTEMUTIL_XML_Node_t) child_element, g_SSM_UPNP_TEST_ctx);
                    SSM_UPNP_TEST_DBG_INFO(("SSM_UPNP_TEST_XML_AppendChildElementAndText %s", p));
                    SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);

                    status = SSM_UPNP_STATUS_OK;
                }
            }
        }
        else
        {
            SYSTEMUTIL_XML_Element_free(child_element);
        }
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
    return status;
}

/**@brief Append new child element
   @param[in] parent_xml_node Parent xml node
   @param[in] child_element_name Child element name
   @param[out] child_element
*/
SYSTEM_STATUS SSM_UPNP_TEST_XML_AppendNewChildElement(SYSTEMUTIL_XML_Node_t parent_xml_node,
                                    SYSTEMUTIL_XML_Element_t *child_element,
                                    const uint8_t* child_element_name)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_XML_Element_t new_element = NULL;
    uint8_t *p = NULL;

    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_XML_AppendNewChildElement");

    /*Create child element*/
    if (SYSTEMUTIL_XML_Document_createElement(SYSTEMUTIL_XML_Node_getOwnerDocument(parent_xml_node),
                                              child_element_name,
                                              &new_element) == SYSTEMUTIL_STATUS_OK)
    {
        if (SYSTEMUTIL_XML_Node_appendChild(parent_xml_node,(SYSTEMUTIL_XML_Node_t) new_element) == SYSTEMUTIL_STATUS_OK)
        {
            p = SYSTEMUTIL_XML_NodetoString((SYSTEMUTIL_XML_Node_t) new_element, g_SSM_UPNP_TEST_ctx);
            SSM_UPNP_TEST_DBG_INFO(("Appended new child element %s", p));
            SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);

            status = SSM_UPNP_STATUS_OK;
            *child_element = new_element;
        }
    }


    SSM_UPNP_TEST_DBG_FN_EXIT(status);
    return status;
}

/**@brief Append new child element with namespace
   @param[in] parent_xml_node Parent xml node
   @param[in] child_element_name Child element name
   @param[in] namespaceURI namespace URI
   @param[in] attribute_name name of the attribute to be created
   @param[in] attribute_value attribute value
   @param[out] child_element
*/
SYSTEM_STATUS SSM_UPNP_TEST_XML_AppendNewChildElementNS(SYSTEMUTIL_XML_Node_t parent_xml_node,
                                    SYSTEMUTIL_XML_Element_t *child_element,
                                    const uint8_t* child_element_name,
                                    const char* namespaceURI,
                                    const uint8_t* attribute_name,
                                    const uint8_t* attribute_value)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_XML_Element_t new_element = NULL;
    uint8_t *p = NULL;

    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_XML_AppendNewChildElementNS");

    /*Create child element*/
    if (SYSTEMUTIL_XML_Document_createElement(SYSTEMUTIL_XML_Node_getOwnerDocument(parent_xml_node),
                                              child_element_name,
                                              &new_element) == SYSTEMUTIL_STATUS_OK)
    {
        if (SYSTEMUTIL_XML_Node_appendChild(parent_xml_node,(SYSTEMUTIL_XML_Node_t) new_element) == SYSTEMUTIL_STATUS_OK)
        {
            if (SYSTEMUTIL_XML_Element_setAttribute(new_element,
                                         attribute_name,
                                         attribute_value) == SYSTEMUTIL_STATUS_OK)
            {
                p = SYSTEMUTIL_XML_NodetoString((SYSTEMUTIL_XML_Node_t) new_element, g_SSM_UPNP_TEST_ctx);
                SSM_UPNP_TEST_DBG_INFO(("Appended new child element %s", p));
                SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);

                status = SSM_UPNP_STATUS_OK;
                *child_element = new_element;
            }
            else
            {
                SSM_UPNP_TEST_DBG_ERROR(("Failed to set attribute %s", attribute_name));
            }
        }
    }


    SSM_UPNP_TEST_DBG_FN_EXIT(status);
    return status;
}

/** @brief This function returns an SSM pool name and its size
  * @param[out] name SSM_UPNP pool name read from the config file (can be NULL)
  * @param[in] name_key Memory pool name key in config file
  * @param[in] size_key Memory pool size key in config file
  * @param[in] flags_key Memory pool flags key in config file
  * @param[in] maxNameLength maximum length for the SSM pool name
  * @param[out] size SSM pool size in byte
  * @param[out] flags Memory pool flags
  * @return SSM_API_STATUS_OK or SSM_UPNP_STATUS_ERROR
  */
SYSTEM_STATUS SSM_UPNP_TEST_ReadMemoryPoolConfiguration(const char *filename,
                                              char *name,
                                              const char* name_key,
                                              const char* size_key,
                                              const char* flags_key,
                                              uint32_t maxNameLength,
                                              uint32_t* size,
                                              uint32_t* flags)
{
    SYSTEM_STATUS       status = SSM_UPNP_STATUS_OK;
    SYSTEMCONFIG_HANDLE fileHandle;
    bool                configFileOpened = false;
    char                poolName[SSM_UPNP_TEST_MEMORY_POOL_MAX_POOL_NAME_LENGTH + 1U];
    uint32_t           poolNameLen = SSM_UPNP_TEST_MEMORY_POOL_MAX_POOL_NAME_LENGTH;

    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_ReadMemoryPoolConfiguration");

    /* try to open the config file */
    if (SYSTEMCONFIG_OpenFile(filename, &fileHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        SSM_UPNP_TEST_DBG_ERROR(("unable to open config file."));
        status = SSM_UPNP_STATUS_ERROR;
    }
    else
    {
        configFileOpened = true;
        SSM_UPNP_TEST_DBG_INFO(("config file opened!"));

        if (SYSTEMCONFIG_GetStringValue(fileHandle,
                                        SSM_UPNP_TEST_MEMORY_POOL_SECTION_NAME,
                                        name_key,
                                        &poolNameLen,
                                        poolName)
                                        != SYSTEMCONFIG_STATUS_OK)
        {
            SSM_UPNP_TEST_DBG_ERROR(("unable to read the pool name from the config file."));
            status = SSM_UPNP_STATUS_ERROR;
        }
        /* store the name in the returned string */
        else if ((name != NULL) && (maxNameLength > poolNameLen))
        {
            /* The 3rd parameter is supposed to be the max lengh of "name",
             * which is defined by the caller of this interface. Be careful it
             * CAN vary. */
            SSM_UPNP_TEST_StringCopy(name, poolName, (size_t)SSM_UPNP_TEST_MEMORY_POOL_MAX_POOL_NAME_LENGTH);

            if (SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                             SSM_UPNP_TEST_MEMORY_POOL_SECTION_NAME,
                                             size_key,
                                             size)
                                             != SYSTEMCONFIG_STATUS_OK)
            {
                SSM_UPNP_TEST_DBG_ERROR(("unable to read the pool size from the config file."));
                status = SSM_UPNP_STATUS_ERROR;
            }
            else
            {
                SSM_UPNP_TEST_DBG_INFO(("Pool name: %s", poolName));
                SSM_UPNP_TEST_DBG_INFO(("Pool size: %lu", *size));

                if (SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                                 SSM_UPNP_TEST_MEMORY_POOL_SECTION_NAME,
                                                 flags_key,
                                                 flags)
                                                 != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_TEST_DBG_ERROR(("unable to read the pool flags from the config file."));
                    status = SSM_UPNP_STATUS_ERROR;
                }
                else
                {
                    SSM_UPNP_TEST_DBG_INFO(("Pool flags: %lu", *flags));
                }
            }
        }
        else
        {
            SSM_UPNP_TEST_DBG_ERROR(("unable to return the pool name"));
            status = SSM_UPNP_STATUS_ERROR;
        }
    }

    /* Close the file if succesfully opened */
    if (configFileOpened == true)
    {
        if (SYSTEMCONFIG_CloseFile(fileHandle) != SYSTEMCONFIG_STATUS_OK)
        {
            SSM_UPNP_TEST_DBG_ERROR(("unable to close config file"));
            status = SSM_UPNP_STATUS_ERROR;
        }
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(status);

    return status;
}

/** @brief Copy source string to target string.*/
void SSM_UPNP_TEST_StringCopy(char * str_dst,
                           const char * str_src,
                           size_t n)

{
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_StringCopy");

    (void)strncpy(str_dst, str_src, n);

    str_dst[n] = '\0';/* Add a terminator anyway. */

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}


void SSM_UPNP_TEST_SetTestDiagSegId(DIAG_LOG_uiSegmentId_t segmentId)
{
    g_DiagSsmUpnpTestSegId = segmentId;
}



