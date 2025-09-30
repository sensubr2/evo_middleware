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

#include <unistd.h>
#include <pthread.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <stdlib.h>

#include "memman_api.h"
#include "systemutil_thread.h"
#include "systemutil_xml.h"
#include "ssm_upnp_test_common.h"
#include "ssm_upnp_test_debug.h"
#include "systemconfig.h"

#include <mock_UPNP.h>
#include "ssm_upnp.h"
#include "ssm_upnp_private.h"
#include "ssm_upnp_xml_private.h"
#include "ssm_upnp_client.h"
#include "ssm_upnp_client_private.h"
#include "ssm_upnp_device.h"
#include "ssm_upnp_dm.h"
#include "ssm_upnp_test_suite_upnp.h"


extern SYSTEMUTIL_THR_Mutex_t g_SSM_UPNP_Client_mutex;
extern SYSTEMUTIL_THR_Mutex_t g_SSM_UPNP_mutex;

/* For memory check */
extern MEMMAN_API_MemoryPoolHandle *gpSSM_UPNP_MemoryPoolHandle;
extern MEMMAN_API_MemoryPoolHandle *gpSSM_UPNP_XML_MemoryPoolHandle;

int SSM_UPNP_XML_SystemUtil_PrintMsg(const char *msg);
int SSM_UPNP_XML_SystemUtil_PrintError(const char *msg);

int SSM_UPNP_DOWNLOAD_SystemUtil_PrintMsg(const char *msg);
int SSM_UPNP_DOWNLOAD_SystemUtil_PrintError(const char *msg);

int SSM_UPNP_SystemUtil_PrintMsg(const char *msg);
int SSM_UPNP_SystemUtil_PrintError(const char *msg);

int SSM_UPNP_PTHREAD_SystemUtil_PrintMsg(char *msg);
int SSM_UPNP_PTHREAD_SystemUtil_PrintError(char *msg);

void SSM_UPNP_TEST_URLCreation(void);

/** @brief UPNP device callback event handler
*/
extern int SSM_UPNP_DeviceCallbackEventHandler(Upnp_EventType EventType, void *Event, void *Cookie);

#define SSM_UPNP_TEST_SERVER_SID_MAXLEN (44U)

#define SSM_UPNP_TEST_DEVICE_TYPE_MEDIA_SERVER           "<deviceType>urn:schemas-upnp-org:device:MediaServer:2</deviceType>"
#define SSM_UPNP_TEST_DEVICE_TYPE_MEDIA_SERVER_LEN       (sizeof(SSM_UPNP_TEST_DEVICE_TYPE_MEDIA_SERVER) - (size_t)1U)
#define SSM_UPNP_TEST_DEVICE_TYPE_MEDIA_REND             "<deviceType>urn:schemas-upnp-org:device:MediaRenderer:2</deviceType>"
#define SSM_UPNP_TEST_DEVICE_TYPE_MEDIA_REND_LEN         (sizeof(SSM_UPNP_TEST_DEVICE_TYPE_MEDIA_REND) - (size_t)1U)
#define SSM_UPNP_TEST_X_NDS_DEV_TYPE_FUSION_GATEWAY      "<nds:X_NDS_Device_Type xmlns:nds=\"urn:schemas-nds-com:device-1-0\">FusionGateway</nds:X_NDS_Device_Type>"
#define SSM_UPNP_TEST_X_NDS_DEV_TYPE_FUSION_GATEWAY_LEN  (sizeof(SSM_UPNP_TEST_X_NDS_DEV_TYPE_FUSION_GATEWAY) - (size_t)1U)
#define SSM_UPNP_TEST_X_NDS_DEV_TYPE_FUSION_IP           "<nds:X_NDS_Device_Type xmlns:nds=\"urn:schemas-nds-com:device-1-0\">FusionIPClient</nds:X_NDS_Device_Type>"
#define SSM_UPNP_TEST_X_NDS_DEV_TYPE_FUSION_IP_LEN       (sizeof(SSM_UPNP_TEST_X_NDS_DEV_TYPE_FUSION_IP) - (size_t)1U)
#define SSM_UPNP_TEST_X_NDS_CONFIG_MAN_TEXT              "<nds:X_NDS_Configuration_Manifest xmlns:nds=\"urn:schemas-nds-com:device-1-0\">http://test.url.com:456/iam/a/test.xml</nds:X_NDS_Configuration_Manifest>"
#define SSM_UPNP_TEST_X_NDS_CONFIG_MAN_TEXT_LEN          (sizeof(SSM_UPNP_TEST_X_NDS_CONFIG_MAN_TEXT) - (size_t)1U)
#define SSM_UPNP_TEST_X_NDS_CHIP_ID_TEXT                 "<nds:X_NDS_ChipID xmlns:nds=\"urn:schemas-nds-com:device-1-0\">XTOTHEZEXZIBIT</nds:X_NDS_ChipID>"
#define SSM_UPNP_TEST_X_NDS_CHIP_ID_TEXT_LEN             (sizeof(SSM_UPNP_TEST_X_NDS_CHIP_ID_TEXT) - (size_t)1U)

#define SSM_UPNP_TEST_SERVER_SIMULATED_LIB_MEMORY_SIZE    ((uint32_t)1048576U)

static uint16_t f_test_portno;                            /* set in mock upnp init func */

static uint32_t f_test_for_X_Config_Manifest = 0U;

SYSTEM_STATUS SSM_UPNP_TEST_DownloadXMLDoc(const char *url,
                                           SYSTEMUTIL_CTX_Context client_context,
                                           SYSTEMUTIL_XML_Document_t *xmlDoc);


#define SSM_UPNP_TEST_URL_SIZE 200U
#define SSM_UPNP_TEST_MAX_XML_FILES                    ((uint32_t)13U)
#define SSM_UPNP_TEST_CLIENT_MSEARCH_EXPIRY         300U
#define SSM_UPNP_TEST_CLIENT_MSEARCH_TIMEOUT       2000U
#define SSM_UPNP_TEST_DEVICE_SCHEMA_LEN      32U

/* stored information for delayed downloads */
typedef struct
{
    char url[SSM_UPNP_TEST_URL_SIZE];
    SYSTEMUTIL_CTX_Context client_context; /* this will be g_ssm_upnp_xml_ctx in reality */
    UpnpDownloadUrlItemAsyncCallback_t cli_xml_cb;
    void *cookie;
}MOCK_UpnpDownloadAsyncInfo;

#define SSM_UPNP_TEST_MAX_DEVICES 5U

typedef struct
{
    Upnp_FunPtr Fun;
    void *cookie;
    SYSTEMUTIL_XML_Document_t action_request;
} MOCK_UpnpSendActionTimeoutInfo;

extern char g_SSM_UPNP_hostIP[SSM_UPNP_TEST_NETWORK_IP_ADDR_LEN];
extern MEMMAN_API_MemoryPoolHandle *gpSSM_UPNP_XML_MemoryPoolHandle;
extern sem_t g_client_action_sem;
extern sem_t g_upnp_start_sem;
extern sem_t g_upnp_enable_sem;
extern char **g_test_root_device_udn;
extern char *g_SSM_UPNP_TEST_device_udn;
extern char **g_test_client_root_device_udn;
extern bool g_client_device_test;
extern uint32_t g_test_max_services_per_client;


/* Semaphore to sync the alive / byebye events with test code */
sem_t g_SSM_UPNP_test_event_alive_bye_bye_sem;

/* count the events expected, to ensure that they occur */
uint32_t f_SSM_UPNP_TEST_expected_event_count;

/* For Test10, need to introduce a delay in ssm upnp client thread. */
static bool f_delay_needed = false;

static uint32_t f_SSM_UPNP_TEST_client_handle = 1U;
static uint32_t f_SSM_UPNP_TEST_next_device_handle = 1U;
static UpnpDevice_Handle f_SSM_UPNP_TEST_device_handles[SSM_UPNP_TEST_MAX_DEVICES];

/** @brief UPNP device callback function */
static Upnp_FunPtr SSM_UPNP_TEST_Device_cb = NULL ;
static Upnp_FunPtr SSM_UPNP_TEST_Client_cb = NULL;

/* Action response timeout handler*/
static void f_UPNP_ActionResult_Timeout(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data);

/*Media Server device type withversion 1 and version 2*/
static const char *f_SSM_UPNP_TEST_dev_type[] = {"urn:schemas-upnp-org:device:MediaServer:1",
                                                 "urn:schemas-upnp-org:device:MediaServer:2"
                                                };

/*Media Server device on the network*/
static const char *f_SSM_UPNP_TEST_client_device_udn[] = {"uuid:444D5376-324D-6564-6961-123456789001",
                                                          "uuid:444D5376-324D-6564-6961-123456789002"
                                                         };

extern char *g_SSM_UPNP_TEST_service_id[2];

/*UPnP root device type list (for _MultiRootDevice tests), i.e. MediaServer, MediaRenderer device*/
static const char *f_SSM_UPNP_TEST_root_dev_type[] = {"urn:schemas-upnp-org:device:MediaRenderer:2",
                                                      "urn:schemas-upnp-org:device:MediaServer:2"
                                                     };

/*Vendor Device UDN (for SSM_UPNP_Client_DiscoverVendorDevices interface test)*/
static const char *f_SSM_UPNP_TEST_vendor_dev_udn = "uuid:46555349-4F46-5553-494F-010203040507";

/*Embedded device type(for SSM_UPNP_TEST_Client_EmbeddedDevice test)*/
static const char *f_ssm_test_embedded_dev_type[] = {"urn:schemas-upnp-org:device:WANDevice:1",
                                                     "urn:nds.com:device:WANConnectionDevice:1",
                                                     "urn:schemas-upnp-org:device:MediaServer:2"
                                                    };
/*Embedded device udn(for SSM_UPNP_TEST_Client_EmbeddedDevice test)*/
static const char *f_ssm_test_embedded_dev_udn[] = {"uuid:444D5376-324D-6564-6961-123456789003",
                                                    "uuid:444D5376-324D-6564-6961-123456789004",
                                                    "uuid:444D5376-324D-6564-6961-123456789005"
                                                   };

/*Failure calls flags*/
static bool f_action_failure_test = false;
static bool f_deviceDesc_invalid_test = false;
static bool f_mockUPnP_failure_test = false;
static bool f_different_url = false;
static bool f_serviceDesc_download_failure_test = false;
static bool f_unsubscribe_failure_test = false;
static bool f_fusion_gateway_test = false;
static volatile uint32_t f_actions_in_flight = (uint32_t)0U;

/* f_test_msearch_user_data is used to store the client handle for the msearch response */
void       *f_test_msearch_user_data;

static sem_t f_test_msearch_sem;

extern char *g_SSM_UPNP_TEST_service_type[2];

/** @brief Supported xml files */
static const char *f_SSM_UPNP_TEST_xml_files[SSM_UPNP_TEST_MAX_XML_FILES] =
{
    "sampledevicedesc.xml",
    "sampledevicev1desc.xml",
    "scm_cds.xml",
    "sampleservice.xml",
    "invalid_devicedesc.xml",
    "devicedesc_invalidservice.xml",
    "invalid_sampleservice.xml",
    "embedded_devicedesc.xml",
    "wanipconnection_servicedesc.xml",
    "rederingcontrol_servicedesc.xml",
    "mediarenderer_desc.xml",
    "mediaserver_desc.xml",
    "fusiongateway_devicedesc.xml",
};

/** @brief Created xml files */
static const char * f_SSM_UPNP_TEST_Extra_Service_files[] =
{
        "big_devicedesc.xml",
        "Sing.xml",
        "brothersum.xml",
        "Bone.xml",
        "TheBeast.xml",
        "Landlady.xml",
        "AxeGangAdvisor.xml",
        "Harpist.xml",
        "Fong.xml",
        "AxeGangViceGeneral.xml",
        "Beggar.xml",
        "Tailor.xml",
        "CrocodileGangBoss.xml",
        "Donut.xml",
        "Landlord.xml",
        "Canton.xml",
        "China.xml",

        "MightySteelLegSing.xml",
        "GoldenLegFung.xml",
        "Mui.xml",
        "TeamEvilCoachHung.xml",
        "BananaPeelGirl.xml",
        "TeamMoustachePlayer.xml",
        "TeamPumaLeader.xml",
        "IronShirtTin.xml",
        "LightWeight.xml",
        "LightningHands.xml",
        "HookingLeg.xml",
        "LittleHung.xml",
        "LittleFung.xml",
        "TeamEvilCenter.xml",
        "shaolin.xml",
        "soccer.xml"
};

static MOCK_UpnpDownloadAsyncInfo f_downloadasyncinfo[32]; /* not expecting more than 32 needed in any one test */
static uint32_t f_downloadasyncinfo_index; /* rolling number & 0x1f stored in alarm data */
static uint32_t f_downloadasync_pending;   /* bitmap of pending downloads */


extern char g_device_schema[SSM_UPNP_TEST_DEVICE_SCHEMA_LEN];

static SSM_UPNP_DM_HANDLE f_dm_handle;
static SSM_UPNP_DM_DEVICE_HANDLE f_dm_device_handle;
static sem_t f_dm_response_sem;
static bool f_dm_state_var_update;
static bool f_dm_action_success;
static SSM_UPNP_DM_USER_TAG f_dm_user_tag;

MEMMAN_API_MemoryPoolHandle    *g_SSM_UPNP_TEST_Simulate_Lib_MemoryPoolHandle = NULL;
SYSTEMUTIL_CTX_Context          g_SSM_UPNP_TEST_Simulate_Lib_ctx;

static MOCK_UpnpSendActionTimeoutInfo f_timeout_info; /* only one timeout expected to trigger
                                                         in the test so simple static ok */

/*UPNP MOCK functions declaration*/
/*UPNP Initialisation and termination*/

int MOCK_UpnpInitializeStack( void );
int MOCK_UpnpTerminateStack( void );
int MOCK_UpnpInit(IN const char *hostIP);
int MOCK_UpnpInitEx(IN const char *hostIP, unsigned short Port, unsigned short SSDP_Port);
int MOCK_UpnpFinish(void);

/*Client property setting*/
int MOCK_UPnPSetClientProperty(IN UPNP_ClientPropertyType property,
                                            IN int NumOfParams,
                                            IN char **string);
/*Device property setting*/
int MOCK_UPnPSetDeviceProperty(IN UPNP_DevicePropertyType property,
                                            IN int NumOfParams,
                                            IN char **string);

int MOCK_UpnpSetMaxSubscriptionTimeOut(
	/*! The handle of the device for which the maximum subscription
	 * time-out is being set. */
	UpnpDevice_Handle Hnd,
	/*! The maximum subscription time-out to be accepted. */
	int MaxSubscriptionTimeOut);

/*Register and Unregister control point application*/
int MOCK_UpnpRegisterClient(IN Upnp_FunPtr Fun,
                            IN const void *Cookie,
                            OUT UpnpClient_Handle *Hnd);
int MOCK_UpnpUnRegisterClient(IN UpnpClient_Handle Hnd);

/*Register and Unregister device with UPNP library*/
int MOCK_UpnpRegisterRootDevice(IN const char *DescUrl,
                                IN Upnp_FunPtr Fun,
                                IN const void *Cookie,
                                OUT UpnpDevice_Handle *Hnd);

int MOCK_UpnpRegisterRootDevice2(IN Upnp_DescType descriptionType,
                                 IN const char *description_const,
                                 IN size_t bufferLen,
                                 IN int config_baseURL,
                                 IN Upnp_FunPtr Fun,
                                 IN const void *Cookie,
                                 OUT UpnpDevice_Handle *Hnd);

int MOCK_UpnpUnRegisterRootDevice(IN UpnpDevice_Handle Hnd);

int MOCK_UpnpSetWebServerRootDir(IN const char *rootDir);

int MOCK_UpnpSendAdvertisement(IN UpnpDevice_Handle Hnd, IN int Exp);

/*Searches for the devices for the provided maximum time.It is a asynchronous function.*/
int MOCK_UpnpSearchAsync(UpnpClient_Handle Hnd,
                         int Mx,
                         const char *Target,
                         const void *Cookie);
int MOCK_UpnpDownloadXmlDoc(const char *url, SYSTEMUTIL_XML_Document_t *xmlDoc);

int MOCK_UpnpDownloadUrlItemAsync(IN const char *url,
                                  IN SYSTEMUTIL_CTX_Context client_context,
                                  IN UpnpDownloadUrlItemAsyncCallback_t cli_xml_cb,
                                  IN void *cookie);

/*Sends out an event change notification to all control points subscribed to a particular service*/
int MOCK_UpnpNotify(IN UpnpDevice_Handle Hnd,
                    IN const char *DevID_const,
                    IN const char *ServName_const,
                    IN const char **VarName_const,
                    IN const char **NewVal_const,
                    IN int cVariables);

int MOCK_UpnpNotifyExt(IN UpnpDevice_Handle Hnd,
                       IN const char *DevID_const,
                       IN const char *ServName_const,
                       IN SYSTEMUTIL_XML_Document_t PropSet);

int MOCK_UpnpSubscribe(IN UpnpClient_Handle Hnd,
                       IN const char *EvtUrl_const,
                       INOUT int *TimeOut,
                       OUT Upnp_SID SubsId);


/*Registers a control point to receive event notifications from another device.*/
int MOCK_UpnpSubscribeAsync(IN UpnpClient_Handle Hnd,
                            IN const char *EvtUrl_const,
                            IN int TimeOut,
                            IN Upnp_FunPtr Fun,
                            IN const void *Cookie_const);

int MOCK_UpnpAcceptSubscriptionExt(IN UpnpDevice_Handle Hnd,
                                   IN const char *DevID_const,
                                   IN const char *ServName_const,
                                   IN SYSTEMUTIL_XML_Document_t PropSet,
                                   IN Upnp_SID SubsId);

int MOCK_UpnpUnSubscribe(IN UpnpClient_Handle Hnd,
                         IN Upnp_SID SubsId);


int Mock_UpnpSendAction(IN UpnpClient_Handle Hnd,
                        IN const char *ActionURL_const,
                        IN const char *ServiceType_const,
                        IN const char *DevUDN_const,
                        IN SYSTEMUTIL_XML_Document_t Action,
                        OUT SYSTEMUTIL_XML_Document_t *RespNodePtr);

/*Send a message to change a state variable in a service*/
int MOCK_UpnpSendActionAsync(IN UpnpClient_Handle Hnd,
                             IN int SecTimeout,
                             IN const char *ActionURL_const,
                             IN const char *ServiceType_const,
                             IN const char *DevUDN_const,
                             IN SYSTEMUTIL_XML_Document_t Act,
                             IN Upnp_FunPtr Fun,
                             IN const void *Cookie_const);

int MOCK_UpnpGetServiceVarStatusAsync(IN UpnpClient_Handle Hnd,
                                      IN const char *ActionURL_const,
                                      IN const char *VarName_const,
                                      IN Upnp_FunPtr Fun,
                                      IN const void *Cookie_const);

/**@brief Download async delay handler
   @param[in] handle The alarms handle.
   @param[in] data Alarm callback user data (index into array of info).
*/
static void f_UPNP_DownloadAsync(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data);

/* common code */
static void f_WaitForDownloads(void)
{
    int i = 0;
    int j = 0;
    uint32_t steps = g_sync_ssm_upnp_ptr->async_steps-1U;
    SSM_UPNP_TEST_DBG_FN_ENTRY("f_WaitForDownloads");
    /* total wait time 0.5 sec or more if downloads are pending */
    while( steps && (i < 20) )
    {
        i++;
        if( f_downloadasync_pending )
        {
            SSM_UPNP_TEST_DBG_INFO(("Waiting for downloads to complete, pending map %x",f_downloadasync_pending));
            (void)usleep(g_sync_ssm_upnp_ptr->async_time * 1000U);
            steps--;
            j=0;
        }
        else
        {
            j++;
            (void)usleep(25000U); /* 25ms repeated should catch a secondary wait if any */
        }
    }
    SSM_UPNP_TEST_DBG_INFO(("steps %d deadtime %d",steps,j));
}

SYSTEM_STATUS SSM_UPNP_TEST_DM_NotifyDevice_cb(const char *device_type,
                                               const char **service_ids,
                                               uint32_t num_services,
                                               SSM_UPNP_DM_DEVICE_HANDLE device,
                                               SSM_UPNP_DM_TYPE type,
                                               SSM_UPNP_DM_HANDLE dm_handle);

SYSTEM_STATUS SSM_UPNP_TEST_DM_NotifyService_cb(const char *service_id,
                                                const char **action_names,
                                                uint32_t num_actions,
                                                SSM_UPNP_DM_DEVICE_HANDLE device);

SYSTEM_STATUS SSM_UPNP_TEST_DM_ActionResponse_cb(SSM_UPNP_DM_USER_TAG user_tag,
                                                 SYSTEMUTIL_XML_Document_t response,
                                                 const char *error_string);

SYSTEM_STATUS SSM_UPNP_TEST_DM_RemoveDevice_cb(SSM_UPNP_DM_DEVICE_HANDLE device);

SYSTEM_STATUS SSM_UPNP_TEST_DM_NotifyStateVariable_cb(SSM_UPNP_DM_DEVICE_HANDLE device,
                                                      const char *service_id,
                                                      const char **variable_name,
                                                      const char **new_value,
                                                      uint32_t num_variables);

SYSTEM_STATUS SSM_UPNP_TEST_DM_DeviceReady_cb(SSM_UPNP_DM_DEVICE_HANDLE device, bool is_ready);

UpnpDevice_Handle *IsValidDeviceHandle(UpnpDevice_Handle Hnd);

static void *SSM_UPNP_TEST_Simulate_Lib_Alloc(uint32_t size)
{
    return MEMMAN_API_CallocStaticP(g_SSM_UPNP_TEST_Simulate_Lib_MemoryPoolHandle, 1U, size);
}

static SYSTEM_STATUS SSM_UPNP_TEST_Simulate_Lib_Free(void *ptr)
{
    return MEMMAN_API_FreeStaticP(g_SSM_UPNP_TEST_Simulate_Lib_MemoryPoolHandle, ptr);
}


/** @brief Initialises Stack (memory pool) library.*/
int MOCK_UpnpInitializeStack(void)
{
    int upnp_status = UPNP_E_INTERNAL_ERROR;
    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpInitializeStack");

    if (MEMMAN_API_Init() != MEMMAN_API_STATUS_OK)
    {
	SSM_UPNP_TEST_DBG_FATAL(("MEMMAN_API_Init failed"));
    }
    else if (g_SSM_UPNP_TEST_Simulate_Lib_MemoryPoolHandle != NULL || g_SSM_UPNP_TEST_Simulate_Lib_ctx != NULL)
    {
	SSM_UPNP_TEST_DBG_INFO(("MemoryPool Exists"));
    }
    else if (MEMMAN_API_MemoryPoolCreateP(&g_SSM_UPNP_TEST_Simulate_Lib_MemoryPoolHandle,
					  "Simulate_Lib",
					  0U,
					  NULL,
					  SSM_UPNP_TEST_SERVER_SIMULATED_LIB_MEMORY_SIZE,
					  (uint32_t)MEMMAN_API_MEMORY_POOL_NO_CHUNK,
					  0U) != MEMMAN_API_STATUS_OK)
    {
	SSM_UPNP_TEST_DBG_FATAL(("Failure in MEMMAN_API_MemoryPoolCreateP"));
    }
    else if (SYSTEMUTIL_CTX_ContextCreate(&g_SSM_UPNP_TEST_Simulate_Lib_ctx,
					  SSM_UPNP_TEST_Simulate_Lib_Alloc,
					  SSM_UPNP_TEST_Simulate_Lib_Free,
					  NULL, NULL) != SYSTEMUTIL_STATUS_OK)
    {
	SSM_UPNP_TEST_DBG_FATAL(("SYSTEMUTIL_CTX_ContextCreate() Failure!"));
    }
    else
    {
	SSM_UPNP_TEST_DBG_INFO(("MemoryPool Created"));
	upnp_status = UPNP_E_SUCCESS;
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(upnp_status);
    return upnp_status;
}

/** @brief Initialises Upnp library.*/
int MOCK_UpnpInit(IN const char *hostIP)
{
    int status = UPNP_E_SUCCESS;
    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpInit");
    SSM_UPNP_TEST_DBG_INFO(("UpnpInit hostIP = %s", hostIP));

    /* choose a random port to place into URLs */
    f_test_portno = 500U;

    /* UPnP initialisation failure case */
    if (f_mockUPnP_failure_test)
    {
        status = UPNP_E_INVALID_PARAM;
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(status);

    return status;
}

/** @brief Initialises Upnp library.*/
int MOCK_UpnpInitEx(IN const char *hostIP, unsigned short Port, unsigned short SSDP_Port)
{
    int status = UPNP_E_SUCCESS;
    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpInit");
    SSM_UPNP_TEST_DBG_INFO(("UpnpInit hostIP = %s", hostIP));

    /* choose a random port to place into URLs */
    f_test_portno = Port;

    /* UPnP initialisation failure case */
    if (f_mockUPnP_failure_test)
    {
        status = UPNP_E_INVALID_PARAM;
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(status);

    return status;
}

/** @brief Finish Upnp library (memory pool).*/
int MOCK_UpnpTerminateStack(void)
{
    int upnp_status = UPNP_E_SUCCESS;

    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpTerminateStack");

    /* Wipe the memory (to simulate the real library closing) */
    if (g_SSM_UPNP_TEST_Simulate_Lib_ctx != NULL)
    {
	if (SYSTEMUTIL_CTX_ContextDestroy(g_SSM_UPNP_TEST_Simulate_Lib_ctx) != SYSTEMUTIL_STATUS_OK)
	{
	    SSM_UPNP_TEST_DBG_ERROR(("Failed to destroy context"));
	    upnp_status = UPNP_E_INTERNAL_ERROR;
	}
    }
    g_SSM_UPNP_TEST_Simulate_Lib_ctx = NULL;

    /* Destroy the memory pool */
    if (g_SSM_UPNP_TEST_Simulate_Lib_MemoryPoolHandle != NULL)
    {
	/* wipe the contents of memory */
	/*SSM_UPNP_TEST_DBG_INFO(("Wipe g_SSM_UPNP_TEST_Simulate_Lib_MemoryPoolHandle"));
	(void)memset(f_SSM_UPNP_TEST_Simulate_Lib_MemoryPoolHandle_base_ptr, 0x00, SSM_UPNP_TEST_SERVER_SIMULATED_LIB_MEMORY_SIZE);*/

	if (MEMMAN_API_MemoryPoolDestroyP(g_SSM_UPNP_TEST_Simulate_Lib_MemoryPoolHandle) != MEMMAN_API_STATUS_OK)
	{
	    SSM_UPNP_TEST_DBG_ERROR(("Failed to destroy memory pool"));
	    upnp_status = UPNP_E_INTERNAL_ERROR;
	}
    }
    g_SSM_UPNP_TEST_Simulate_Lib_MemoryPoolHandle = NULL;

    SSM_UPNP_TEST_DBG_FN_EXIT(upnp_status);
    return upnp_status;
}


/** @brief Finish Upnp library.*/
int MOCK_UpnpFinish(void)
{
    int upnp_status = UPNP_E_SUCCESS;

    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpFinish");

    SSM_UPNP_TEST_DBG_INFO(("UPnP is finishing"));

    /* We won't finish if actions are in flight */

    /* block here */
    while (f_actions_in_flight > ((uint32_t)0U))
    {
        sleep(1U);
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(upnp_status);

    return upnp_status;
}
/*Client property setting*/
int MOCK_UPnPSetClientProperty(IN UPNP_ClientPropertyType property,
                                            IN int NumOfParams,
                                            IN char **string)
{
    int upnp_status = UPNP_E_INVALID_PARAM;

    SSM_UPNP_TEST_DBG_FN_ENTRY("MOCK_UPnPSetClientProperty");

    if((NumOfParams == 1) && (string[0] != NULL))
    {
        switch(property)
        {
        case UPNP_ClientPropertyType_Device_filter:
            if(strcmp(string[0], "Device Filter") == 0)
            {
                upnp_status = UPNP_E_SUCCESS;
            }
            else
            {
                SSM_UPNP_TEST_DBG_ERROR(("bad param, expected \"Device Filter\" got \"%s\" ", string[0]));
            }
            break;
        case UPNP_ClientPropertyType_User_agent:
            if(strcmp(string[0], "User Agent") == 0)
            {
                upnp_status = UPNP_E_SUCCESS;
            }
            else
            {
                SSM_UPNP_TEST_DBG_ERROR(("bad param, expected \"User Agent\" got \"%s\" ", string[0]));
            }
            break;
        case UPNP_ClientPropertyType_Accept_language:
            if(strcmp(string[0], "ger") == 0)
            {
                upnp_status = UPNP_E_SUCCESS;
            }
            else
            {
                SSM_UPNP_TEST_DBG_ERROR(("bad param, expected \"Accept Language\" got \"%s\" ", string[0]));
            }
            break;
        default:
            SSM_UPNP_TEST_DBG_ERROR(("Invalid property type %d", property));
            break;
        }
    }
    else
    {
        SSM_UPNP_TEST_DBG_ERROR(("Invalid number of params %d or NULL string", NumOfParams));
    }

    /* MISRA */
    string = string;

    SSM_UPNP_TEST_DBG_FN_EXIT(UPNP_E_SUCCESS);

    return UPNP_E_SUCCESS;
}

/*Device property setting*/
int MOCK_UPnPSetDeviceProperty(IN UPNP_DevicePropertyType property,
                                            IN int NumOfParams,
                                            IN char **string)
{
    int upnp_status = UPNP_E_INVALID_PARAM;

    SSM_UPNP_TEST_DBG_FN_ENTRY("MOCK_UPnPSetDeviceProperty");

    if((NumOfParams == 1) && (string[0] != NULL))
    {
        switch(property)
        {
        case UPNP_DevicePropertyType_Server_header:
            if(strcmp(string[0], "Server Header") == 0)
            {
                upnp_status = UPNP_E_SUCCESS;
            }
            else
            {
                SSM_UPNP_TEST_DBG_ERROR(("bad param, expected \"Server Header\" got \"%s\" ", string[0]));
            }
            break;
        case UPNP_DevicePropertyType_Client_filter:
                if(strcmp(string[0], "Client Filters") == 0)
                {
                    upnp_status = UPNP_E_SUCCESS;
                }
                else
                {
                    SSM_UPNP_TEST_DBG_ERROR(("bad param, expected \"Client Filters\" got \"%s\" ", string[0]));
                }
                break;    
        default:
            SSM_UPNP_TEST_DBG_ERROR(("Invalid property type %d", property));
            break;
        }
    }
    else
    {
        SSM_UPNP_TEST_DBG_ERROR(("Invalid number of params %d or NULL string", NumOfParams));
    }

    /* MISRA */
    string = string;

    SSM_UPNP_TEST_DBG_FN_EXIT(UPNP_E_SUCCESS);

    return UPNP_E_SUCCESS;
}

/*Device property setting: Max subscription time out*/
int MOCK_UpnpSetMaxSubscriptionTimeOut( UpnpDevice_Handle Hnd, int MaxSubscriptionTimeOut)
{
    /* the MOCK is not doing anything with this information.
       so just return UPNP_E_SUCCESS
     */
    return UPNP_E_SUCCESS;
}

/** @brief Register Upnp control point*/
int MOCK_UpnpRegisterClient(IN Upnp_FunPtr Fun, IN const void *Cookie, OUT UpnpClient_Handle *Hnd)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpRegisterClient");

    *Hnd = (int)f_SSM_UPNP_TEST_client_handle;
    f_SSM_UPNP_TEST_client_handle++;

    /*Call the callback function*/
    SSM_UPNP_TEST_Client_cb = Fun;

    SSM_UPNP_TEST_DBG_INFO(("Register UPNP client %d", *Hnd));

    SSM_UPNP_TEST_DBG_FN_EXIT(UPNP_E_SUCCESS);

    return UPNP_E_SUCCESS;
}

/** @brief Unregister Upnp control point*/
int MOCK_UpnpUnRegisterClient(IN UpnpClient_Handle Hnd)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpUnRegisterClient");

    SSM_UPNP_TEST_DBG_INFO(("Unregister UPNP client: client handle %d", Hnd));

    if (f_SSM_UPNP_TEST_client_handle > 0U)
    {
        f_SSM_UPNP_TEST_client_handle--;
    }

    if( SSM_UPNP_TEST_FLAG_IS_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_DONT_UNREG_CLIENT))
    {
        SSM_UPNP_TEST_Client_cb =NULL;
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(UPNP_E_SUCCESS);

    return UPNP_E_SUCCESS;
}

UpnpDevice_Handle *IsValidDeviceHandle(UpnpDevice_Handle Hnd)
{
    uint32_t i;
    UpnpDevice_Handle *entry = NULL;

    for (i = 0U; i < SSM_UPNP_TEST_MAX_DEVICES; i++)
    {
        if (f_SSM_UPNP_TEST_device_handles[i] == Hnd)
        {
            entry = &f_SSM_UPNP_TEST_device_handles[i];
            break;
        }
    }

    return entry;
}


/** @brief Register and Register device with UPNP library*/
int MOCK_UpnpRegisterRootDevice(IN const char *DescUrl,
                                IN Upnp_FunPtr Fun,
                                IN const void *Cookie,
                                OUT UpnpDevice_Handle *Hnd)
{
    UpnpDevice_Handle *lp_handle;
    int retval = UPNP_E_SUCCESS;

    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpRegisterRootDevice");

    lp_handle = IsValidDeviceHandle(0);

    if (NULL == lp_handle)
    {
        SSM_UPNP_TEST_DBG_ERROR(("Failed to find free device slot for %s", DescUrl));
        retval = UPNP_E_OUTOF_HANDLE;
    }
    else
    {

        *lp_handle =f_SSM_UPNP_TEST_next_device_handle;
        f_SSM_UPNP_TEST_next_device_handle++;
        *Hnd = *lp_handle;

        /* Misra compliance */
        SSM_UPNP_TEST_Device_cb = Fun;

        SSM_UPNP_TEST_DBG_INFO(("Register UPNP root device %d, XML URL %s", *Hnd, DescUrl));
    }
    SSM_UPNP_TEST_DBG_FN_EXIT(retval);

    return retval;
}

/** @brief Register and Register device with UPNP library*/
int MOCK_UpnpRegisterRootDevice2(IN Upnp_DescType descriptionType,
                                 IN const char *description_const,
                                 IN size_t bufferLen,
                                 IN int config_baseURL,
                                 IN Upnp_FunPtr Fun,
                                 IN const void *Cookie,
                                 OUT UpnpDevice_Handle *Hnd)
{
    UpnpDevice_Handle *lp_handle;
    int upnp_status = UPNP_E_SUCCESS;

    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpRegisterRootDevice2");

    lp_handle = IsValidDeviceHandle(0);

    if (NULL == lp_handle)
    {
        SSM_UPNP_TEST_DBG_ERROR(("Failed to find free device slot for %s", description_const));
        upnp_status = UPNP_E_OUTOF_HANDLE;
    }
    else
    {
        *lp_handle =f_SSM_UPNP_TEST_next_device_handle;
        f_SSM_UPNP_TEST_next_device_handle++;
        *Hnd = *lp_handle;

        /* Misra compliance */
        SSM_UPNP_TEST_Device_cb = Fun;

        SSM_UPNP_TEST_DBG_INFO(("Register UPNP root device %d", *Hnd));
    }

    /* Test the registered xml for the element */
    if (f_test_for_X_Config_Manifest != 0U)
    {
        uint32_t i = 0U;
        bool found_x_nds_conf_man               = false;
        bool found_x_nds_chip_id                = false;
        bool x_nds_device_type_fusiongateway    = false;
        bool x_nds_device_type_fusionipclient   = false;
        bool device_type_mediaserver            = false;
        bool device_type_mediarenderer          = false;

        SSM_UPNP_TEST_DBG_INFO(("Testing Doc for X_NDS headers"));
        SSM_UPNP_TEST_PRINTF(("Testing Doc for X_NDS headers\n"));
        SSM_UPNP_TEST_PRINTF((description_const));

        /* Loop through the test (strstr becomes inifinite) */
        for (i = 0U; i < (uint32_t)(bufferLen - SSM_UPNP_TEST_X_NDS_CHIP_ID_TEXT_LEN); i++)
        {
            if (i < (uint32_t)(bufferLen - SSM_UPNP_TEST_DEVICE_TYPE_MEDIA_SERVER_LEN))
            {
                if (strncmp(&description_const[i], SSM_UPNP_TEST_DEVICE_TYPE_MEDIA_SERVER, SSM_UPNP_TEST_DEVICE_TYPE_MEDIA_SERVER_LEN) == 0)
                {
                    device_type_mediaserver = true;
                    SSM_UPNP_TEST_DBG_INFO(("Found SSM_UPNP_TEST_DEVICE_TYPE_MEDIA_SERVER"));
                }
            }

            if (i < (uint32_t)(bufferLen - SSM_UPNP_TEST_DEVICE_TYPE_MEDIA_REND_LEN))
            {
                if (strncmp(&description_const[i], SSM_UPNP_TEST_DEVICE_TYPE_MEDIA_REND, SSM_UPNP_TEST_DEVICE_TYPE_MEDIA_REND_LEN) == 0)
                {
                    device_type_mediarenderer = true;
                    SSM_UPNP_TEST_DBG_INFO(("Found SSM_UPNP_TEST_DEVICE_TYPE_MEDIA_REND"));
                }
            }

            if (i < (uint32_t)(bufferLen - SSM_UPNP_TEST_X_NDS_DEV_TYPE_FUSION_GATEWAY_LEN))
            {
                if (strncmp(&description_const[i], SSM_UPNP_TEST_X_NDS_DEV_TYPE_FUSION_GATEWAY, SSM_UPNP_TEST_X_NDS_DEV_TYPE_FUSION_GATEWAY_LEN) == 0)
                {
                    x_nds_device_type_fusiongateway = true;
                    SSM_UPNP_TEST_DBG_INFO(("Found SSM_UPNP_TEST_X_NDS_DEV_TYPE_FUSION_GATEWAY"));
                }
            }

            if (i < (uint32_t)(bufferLen - SSM_UPNP_TEST_X_NDS_DEV_TYPE_FUSION_IP_LEN))
            {
                if (strncmp(&description_const[i], SSM_UPNP_TEST_X_NDS_DEV_TYPE_FUSION_IP, SSM_UPNP_TEST_X_NDS_DEV_TYPE_FUSION_IP_LEN) == 0)
                {
                    x_nds_device_type_fusionipclient = true;
                    SSM_UPNP_TEST_DBG_INFO(("Found SSM_UPNP_TEST_X_NDS_DEV_TYPE_FUSION_IP"));
                }
            }

            if (i < (uint32_t)(bufferLen - SSM_UPNP_TEST_X_NDS_CONFIG_MAN_TEXT_LEN))
            {
                if (strncmp(&description_const[i], SSM_UPNP_TEST_X_NDS_CONFIG_MAN_TEXT, SSM_UPNP_TEST_X_NDS_CONFIG_MAN_TEXT_LEN) == 0)
                {
                    found_x_nds_conf_man = true;
                    SSM_UPNP_TEST_DBG_INFO(("Found X_NDS_CONFIG_MANIFEST"));
                }
            }

            if (i < (uint32_t)(bufferLen - SSM_UPNP_TEST_X_NDS_CHIP_ID_TEXT_LEN))
            {
                if (strncmp(&description_const[i], SSM_UPNP_TEST_X_NDS_CHIP_ID_TEXT, SSM_UPNP_TEST_X_NDS_CHIP_ID_TEXT_LEN) == 0)
                {
                    found_x_nds_chip_id = true;
                    SSM_UPNP_TEST_DBG_INFO(("Found X_NDS_ChipID"));
                }
            }
        }

        if (f_test_for_X_Config_Manifest == 1U)
        {
            SSM_UPNP_TEST_DBG_INFO(("Testing Doc for X_NDS_CONFIG_MANIFEST only & Media Server"));
            if ((!found_x_nds_conf_man) ||  (!x_nds_device_type_fusiongateway) || (x_nds_device_type_fusionipclient) || (found_x_nds_chip_id) || (!device_type_mediaserver) || (device_type_mediarenderer))
            {
                upnp_status = UPNP_E_INVALID_DESC;
            }
        }
        else if (f_test_for_X_Config_Manifest == 2U)
        {
            SSM_UPNP_TEST_DBG_INFO(("Testing Doc for X_NDS_Device_Type only & Media Server"));
            if ((found_x_nds_conf_man) ||  (!x_nds_device_type_fusiongateway) || (x_nds_device_type_fusionipclient) || (found_x_nds_chip_id) || (!device_type_mediaserver) || (device_type_mediarenderer))
            {
                upnp_status = UPNP_E_INVALID_DESC;
            }
        }
        else if (f_test_for_X_Config_Manifest == 3U)
        {
            SSM_UPNP_TEST_DBG_INFO(("Testing Doc for X_NDS_chip_id only & MediaRenderer"));
            if ((found_x_nds_conf_man) ||  (x_nds_device_type_fusiongateway) || (!x_nds_device_type_fusionipclient) || (!found_x_nds_chip_id) || (device_type_mediaserver) || (!device_type_mediarenderer))
            {
                upnp_status = UPNP_E_INVALID_DESC;
            }
        }
        else if (f_test_for_X_Config_Manifest == 4U)
        {
            SSM_UPNP_TEST_DBG_INFO(("Testing Doc for All X_NDS & MediaRenderer"));
            if ((!found_x_nds_conf_man) ||  (x_nds_device_type_fusiongateway) || (!x_nds_device_type_fusionipclient) || (!found_x_nds_chip_id) || (device_type_mediaserver) || (!device_type_mediarenderer))
            {
                upnp_status = UPNP_E_INVALID_DESC;
            }
        }
        else
        {
            /* MISRA */
        }
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(upnp_status);

    return upnp_status;
}


/** @brief Unregister Upnp device*/
int MOCK_UpnpUnRegisterRootDevice(IN UpnpDevice_Handle Hnd)
{
    UpnpDevice_Handle *lp_handle;
    struct Upnp_Discovery byebye_event;
    int upnp_status = UPNP_E_SUCCESS;

    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpUnRegisterRootDevice");

    SSM_UPNP_TEST_DBG_INFO(("Unregister UPNP root device %d", Hnd));

    lp_handle = IsValidDeviceHandle(Hnd);

    if (NULL == lp_handle)
    {
        SSM_UPNP_TEST_DBG_ERROR(("Failed to find matching device slot for %d", Hnd));
        upnp_status = UPNP_E_INVALID_HANDLE;
    }
    else
    {
        /*Initialise alive event*/
        byebye_event.ErrCode = UPNP_E_SUCCESS;
        SSM_UPNP_TEST_StringCopy(byebye_event.DeviceType, f_SSM_UPNP_TEST_dev_type[1], (size_t)LINE_SIZE - 1U);
        /*Set device UDN with a different MAC address - for test purpose*/
        SSM_UPNP_TEST_StringCopy(byebye_event.DeviceId, f_SSM_UPNP_TEST_client_device_udn[1], (size_t)LINE_SIZE - 1U);
        if (SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_EMBEDDED_DEVICE_TEST))
        {
            SSM_UPNP_TEST_StringCopy(byebye_event.Location, "/NDS/config/embedded_devicedesc.xml", (size_t)LINE_SIZE - 1U);
        }
        else
        {
            SSM_UPNP_TEST_StringCopy(byebye_event.Location, "/NDS/config/sampledevicedesc.xml", (size_t)LINE_SIZE - 1U);
        }

        if (f_SSM_UPNP_TEST_next_device_handle > 0U)
        {
            f_SSM_UPNP_TEST_next_device_handle--;
        }
        *lp_handle = 0;

        /*Call the callback function*/
        if (SSM_UPNP_TEST_Client_cb != NULL)
        {
            if (SSM_UPNP_TEST_Client_cb(UPNP_DISCOVERY_ADVERTISEMENT_BYEBYE, &byebye_event, NULL) == UPNP_E_SUCCESS)
            {
                /* keep a count of the number of expected callbacks so we can ensure that
                 * they are called */

                f_SSM_UPNP_TEST_expected_event_count++;

                /* the calling test can check this against g_SSM_UPNP_test_event_sem */
            }
        }

        if (SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_EMBEDDED_DEVICE_TEST))
        {
            SSM_UPNP_TEST_DBG_INFO(("Sending BYEBYE message for embedded device: WANDevice"));
            SSM_UPNP_TEST_StringCopy(byebye_event.DeviceType, f_ssm_test_embedded_dev_type[0], (size_t)LINE_SIZE - 1U);
            SSM_UPNP_TEST_StringCopy(byebye_event.DeviceId, f_ssm_test_embedded_dev_udn[0], (size_t)LINE_SIZE - 1U);
            if (SSM_UPNP_TEST_Client_cb(UPNP_DISCOVERY_ADVERTISEMENT_BYEBYE, &byebye_event, NULL) == UPNP_E_SUCCESS)
            {
                f_SSM_UPNP_TEST_expected_event_count++;
            }

            SSM_UPNP_TEST_DBG_INFO(("Sending BYEBYE message for embedded device: WANConnectionDevice"));
            SSM_UPNP_TEST_StringCopy(byebye_event.DeviceType, f_ssm_test_embedded_dev_type[1], (size_t)LINE_SIZE - 1U);
            SSM_UPNP_TEST_StringCopy(byebye_event.DeviceId, f_ssm_test_embedded_dev_udn[1], (size_t)LINE_SIZE - 1U);
            if (SSM_UPNP_TEST_Client_cb(UPNP_DISCOVERY_ADVERTISEMENT_BYEBYE, &byebye_event, NULL) == UPNP_E_SUCCESS)
            {
                f_SSM_UPNP_TEST_expected_event_count++;
            }

            SSM_UPNP_TEST_DBG_INFO(("Sending BYEBYE message for embedded device: MediaServer"));
            SSM_UPNP_TEST_StringCopy(byebye_event.DeviceType, f_ssm_test_embedded_dev_type[2], (size_t)LINE_SIZE - 1U);
            SSM_UPNP_TEST_StringCopy(byebye_event.DeviceId, f_ssm_test_embedded_dev_udn[2], (size_t)LINE_SIZE - 1U);
            if (SSM_UPNP_TEST_Client_cb(UPNP_DISCOVERY_ADVERTISEMENT_BYEBYE, &byebye_event, NULL) == UPNP_E_SUCCESS)
            {
                f_SSM_UPNP_TEST_expected_event_count++;
            }
        }
        SSM_UPNP_TEST_Device_cb = NULL;
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(upnp_status);

    return upnp_status;
}

/** @brief Sets the document root directory for the internal web server. */
int MOCK_UpnpSetWebServerRootDir(IN const char *rootDir)
{
    int upnp_status = UPNP_E_SUCCESS;
    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpSetWebServerRootDir");

    SSM_UPNP_TEST_DBG_INFO(("Set Web Server Root Dir %s...", rootDir));

    if(f_mockUPnP_failure_test == true)
    {
        upnp_status = UPNP_E_INVALID_PARAM;
    }
    SSM_UPNP_TEST_DBG_FN_EXIT(upnp_status);

    return upnp_status;
}

/** @brief Sends the device advertisement to the network*/
int MOCK_UpnpSendAdvertisement(IN UpnpDevice_Handle Hnd, IN int Exp)
{
    struct Upnp_Discovery alive_event;
    struct Upnp_Discovery multi_alive_event;
    int upnp_status = UPNP_E_SUCCESS;
    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpSendAdvertisement");

    SSM_UPNP_TEST_DBG_INFO(("Sending device %d advertisement...", Hnd));

    /*Initialise alive event*/
    alive_event.ErrCode = UPNP_E_SUCCESS;
    alive_event.Expires = Exp;
    SSM_UPNP_TEST_StringCopy(alive_event.DeviceType, f_SSM_UPNP_TEST_dev_type[1], (size_t)LINE_SIZE - 1U);
    /*Set device UDN with a different MAC address - for test purpose*/
    SSM_UPNP_TEST_StringCopy(alive_event.DeviceId, f_SSM_UPNP_TEST_client_device_udn[1], (size_t)LINE_SIZE - 1U);
    if (f_different_url == true)
    {
        (void)snprintf(alive_event.Location, 180U, "http://%s:%d/NDS/config/sampledevicedesc.xml", g_SSM_UPNP_hostIP, f_test_portno+1U);
    }
    else
    {
        (void)snprintf(alive_event.Location, 180U, "http://%s:%d/NDS/config/sampledevicedesc.xml", g_SSM_UPNP_hostIP, f_test_portno);
    }

    if (SSM_UPNP_TEST_Client_cb != NULL)
    {
        /*Send ALIVE notification which does not have device type set*/
        SSM_UPNP_TEST_DBG_INFO(("Send ALIVE event without device type"));
        *alive_event.DeviceType = '\0';
        (void)SSM_UPNP_TEST_Client_cb(UPNP_DISCOVERY_ADVERTISEMENT_ALIVE, &alive_event, NULL);

        SSM_UPNP_TEST_DBG_INFO(("Send ALIVE event with device type"));
        SSM_UPNP_TEST_StringCopy(alive_event.DeviceType, f_SSM_UPNP_TEST_dev_type[1], (size_t)LINE_SIZE - 1U);

        /*Send ALIVE notification with device type*/
        if (SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_MONITOR_SERVICE_EX_TEST))
        {
            (void)snprintf(alive_event.Location, 180U, "http://%s:%d/NDS/config/monitor_ex_test/server1desc.xml", g_SSM_UPNP_hostIP, f_test_portno);
        }
        if (SSM_UPNP_TEST_Client_cb(UPNP_DISCOVERY_ADVERTISEMENT_ALIVE, &alive_event, NULL) == UPNP_E_SUCCESS)
        {
            /* keep a count of the number of expected callbacks so we can ensure that
             * they are called */

            f_SSM_UPNP_TEST_expected_event_count++;
        }

        if (SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_MULTI_DEVICE_TEST))
        {
            /*Initialise alive event*/
            multi_alive_event.ErrCode = UPNP_E_SUCCESS;
            multi_alive_event.Expires = Exp;
            SSM_UPNP_TEST_StringCopy(multi_alive_event.DeviceType, f_SSM_UPNP_TEST_dev_type[0], (size_t)LINE_SIZE - 1U);
            /*Set device UDN with a different MAC address - for test purpose*/
            SSM_UPNP_TEST_StringCopy(multi_alive_event.DeviceId, f_SSM_UPNP_TEST_client_device_udn[0], (size_t)LINE_SIZE - 1U);
            (void)snprintf(multi_alive_event.Location, 180U, "http://%s:%d/NDS/config/sampledevice2desc.xml", g_SSM_UPNP_hostIP, f_test_portno);

            if (SSM_UPNP_TEST_Client_cb(UPNP_DISCOVERY_ADVERTISEMENT_ALIVE, &multi_alive_event, NULL) == UPNP_E_SUCCESS)
            {
                f_SSM_UPNP_TEST_expected_event_count++;
            }
        }
    }

    if(f_mockUPnP_failure_test == true)
    {
        upnp_status = UPNP_E_INVALID_PARAM;
    }
    SSM_UPNP_TEST_DBG_FN_EXIT(upnp_status);

    return upnp_status;
}

void SSM_UPNP_TEST_MSearch_Sem_Init(void)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_MSearch_Sem_Init");

    (void)sem_init(&f_test_msearch_sem, 0, 0U);

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

void SSM_UPNP_TEST_Wait_MSearch(void)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Wait_MSearch");

    if (sem_wait(&f_test_msearch_sem) != 0)
    {
        SSM_UPNP_TEST_DBG_FATAL(("sem_wait(f_test_msearch_sem) failed"));
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

void SSM_UPNP_TEST_MSearch_Sem_Destroy(void)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_MSearch_Sem_Destroy");

    (void)sem_destroy(&f_test_msearch_sem);

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/*MSearch alarm timeout handler*/
void SSM_UPNP_TEST_Client_MSearchAlarm_cb(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Client_MSearchAlarm_cb");

    SSM_UPNP_TEST_DBG_INFO(("data %i", data));

    (void)memcpy(&f_test_msearch_user_data, &data, sizeof(f_test_msearch_user_data));

    (void)sem_post(&f_test_msearch_sem);

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/*MSearch timeout alarm handler*/
void SSM_UPNP_TEST_Client_MSearchTimeoutAlarm_cb(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Client_MSearchTimeoutAlarm_cb");

    SSM_UPNP_TEST_DBG_INFO(("data %i", data));

    (void)memcpy(&f_test_msearch_user_data, &data, sizeof(f_test_msearch_user_data));

    (void)sem_post(&f_test_msearch_sem);

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/*MSearch timeout alarm handler*/
void SSM_UPNP_TEST_Client_MSearchTimeout_send(void)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Client_MSearchTimeout_send");

    /*Call callback function*/
    if (SSM_UPNP_TEST_Client_cb != NULL)
    {

        (void)SSM_UPNP_TEST_Client_cb(UPNP_DISCOVERY_SEARCH_TIMEOUT, NULL, (void *)f_test_msearch_user_data);

        if (SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_MULTI_DEVICE_TEST))
        {
            (void)SSM_UPNP_TEST_Client_cb(UPNP_DISCOVERY_SEARCH_TIMEOUT, NULL, (void *)f_test_msearch_user_data);
        }
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/*Send MSearch response*/
void SSM_UPNP_TEST_Client_MSearchResponse_send(void)
{
    struct Upnp_Discovery search_result_event;
    struct Upnp_Discovery multi_search_result_event;

    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Client_MSearchResponse_send");

    if (g_sync_ssm_upnp_ptr->msearch_count == 0U)
    {
        SSM_UPNP_TEST_DBG_ERROR(("Unexpected Send request"));
    }

    while (g_sync_ssm_upnp_ptr->msearch_count > 0U)
    {
        g_sync_ssm_upnp_ptr->msearch_count--;
        /*Initialise search result event*/
        search_result_event.ErrCode = UPNP_E_SUCCESS;
        search_result_event.Expires = SSM_UPNP_TEST_SERVER_EXPIRES_TIME;
        SSM_UPNP_TEST_StringCopy(search_result_event.DeviceType, f_SSM_UPNP_TEST_dev_type[1], (size_t)LINE_SIZE - 1U);

        if (SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_SEARCH_NOODLE))
        {
            /* Modify the 'a' */
            search_result_event.DeviceType[32] += (char) g_sync_ssm_upnp_ptr->msearch_count;
            SSM_UPNP_TEST_DBG_INFO(("Passing description document %s",search_result_event.DeviceType));
        }

        SSM_UPNP_TEST_StringCopy(search_result_event.DeviceId, f_SSM_UPNP_TEST_client_device_udn[1], (size_t)LINE_SIZE - 1U);
        /*Pass invalid device description doc in failure test*/
        if (f_deviceDesc_invalid_test == true)
        {
            SSM_UPNP_TEST_DBG_INFO(("Passing invalid description document"));
            (void)snprintf(search_result_event.Location, 180U, "http://%s:%d/NDS/etc/invalid_devicedesc.xml", g_SSM_UPNP_hostIP, f_test_portno);
        }
        else if (f_serviceDesc_download_failure_test == true)
        {
            /*Pass invalid service description doc in failure case test*/
            SSM_UPNP_TEST_DBG_INFO(("Passing description document"));
            (void)snprintf(search_result_event.Location, 180U, "http://%s:%d/NDS/etc/devicedesc_invalidservice.xml", g_SSM_UPNP_hostIP, f_test_portno);
        }
        else if (SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_EMBEDDED_DEVICE_TEST))
        {
            SSM_UPNP_TEST_DBG_INFO(("Passing description document for root device"));
            (void)snprintf(search_result_event.Location, 180U, "http://%s:%d/NDS/etc/embedded_devicedesc.xml", g_SSM_UPNP_hostIP, f_test_portno);
        }
        /*Multiple root device tests*/
        else if ( SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_MULTI_ROOTDEVICE0) )
        {
            SSM_UPNP_TEST_DBG_INFO(("Passing description document for Media Renderer device"));
            SSM_UPNP_TEST_StringCopy(search_result_event.DeviceType, f_SSM_UPNP_TEST_root_dev_type[0], (size_t)LINE_SIZE - 1U);
            SSM_UPNP_TEST_StringCopy(search_result_event.DeviceId, g_test_client_root_device_udn[0], (size_t)LINE_SIZE - 1U);
            (void)snprintf(search_result_event.Location, 180U, "http://%s:%d/NDS/etc/mediarenderer_desc.xml", g_SSM_UPNP_hostIP, f_test_portno);
        }
        else if ( SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_MULTI_ROOTDEVICE1) )
        {
            SSM_UPNP_TEST_DBG_INFO(("Passing description document for Media Server device"));
            search_result_event.Expires = SSM_UPNP_TEST_SERVER_EXPIRES_TIME_LONG;
            SSM_UPNP_TEST_StringCopy(search_result_event.DeviceType, f_SSM_UPNP_TEST_root_dev_type[1], (size_t)LINE_SIZE - 1U);
            SSM_UPNP_TEST_StringCopy(search_result_event.DeviceId, g_test_client_root_device_udn[1], (size_t)LINE_SIZE - 1U);
            (void)snprintf(search_result_event.Location, 180U, "http://%s:%d/NDS/config/mediaserver_desc.xml", g_SSM_UPNP_hostIP, f_test_portno);
        }
        else if (SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_MONITOR_SERVICE_EX_TEST))
        {
            uint32_t i = 0U;

            for (i = 0; i < g_test_max_services_per_client+1U; i++)
            {
                /*Make device is not timed out in monitor_service_ex test*/
                search_result_event.Expires = SSM_UPNP_TEST_SERVER_EXPIRES_TIME + 3U;
                SSM_UPNP_TEST_StringCopy(search_result_event.DeviceType, f_SSM_UPNP_TEST_root_dev_type[1], (size_t)LINE_SIZE - 1U);
                SSM_UPNP_TEST_StringCopy(search_result_event.DeviceId, g_SSM_UPNP_TEST_UDNs[i], (size_t)LINE_SIZE - 1U);
                (void)snprintf(search_result_event.Location, 180U, "http://%s:%d/NDS/config/monitor_ex_test/devicedescription.xml", g_SSM_UPNP_hostIP, f_test_portno);

                if (SSM_UPNP_TEST_Client_cb(UPNP_DISCOVERY_SEARCH_RESULT, &search_result_event, (void *)f_test_msearch_user_data) == UPNP_E_SUCCESS)
                {
                }
            }
        }
        else if ( SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_BIG_TEST) )
        {
            SSM_UPNP_TEST_DBG_INFO(("Passing description document for Big device"));

            SSM_UPNP_TEST_StringCopy(search_result_event.DeviceType, "urn:schemas-upnp-org:device:KungFuHustle:1", (size_t)LINE_SIZE - 1U);
            SSM_UPNP_TEST_StringCopy(search_result_event.DeviceId, g_SSM_UPNP_TEST_UDNs[0U], (size_t)LINE_SIZE - 1U);
            (void)snprintf(search_result_event.Location, 180U, "http://%s:%d/NDS/config/big_test/big_devicedesc.xml", g_SSM_UPNP_hostIP, f_test_portno);

            if (SSM_UPNP_TEST_Client_cb(UPNP_DISCOVERY_SEARCH_RESULT, &search_result_event, (void *)f_test_msearch_user_data) == UPNP_E_SUCCESS)
            {
            }
        }
        else if (f_fusion_gateway_test)
        {
            SSM_UPNP_TEST_DBG_INFO(("Passing description document for FusionGateway device"));
            (void)snprintf(search_result_event.Location, 180U, "http://%s:%d/NDS/config/fusiongateway_devicedesc.xml", g_SSM_UPNP_hostIP, f_test_portno);
        }
        else
        {
            SSM_UPNP_TEST_DBG_INFO(("Passing description document for default device"));
            (void)snprintf(search_result_event.Location, 180U, "http://%s:%d/NDS/config/sampledevicedesc.xml", g_SSM_UPNP_hostIP, f_test_portno);
            /*snprintf(search_result_event.Location, 180, "http://%s:1111/", g_SSM_UPNP_hostIP);*/
        }

        /*Call callback function*/
        if (SSM_UPNP_TEST_Client_cb != NULL)
        {
            if (SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_SEARCHASYNC_OVERSLEEP))   /* mimicking a context switch means stealing the mutex */
            {
                (void) SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex);
            }
            if (SSM_UPNP_TEST_Client_cb(UPNP_DISCOVERY_SEARCH_RESULT, &search_result_event, (void *)f_test_msearch_user_data) == UPNP_E_SUCCESS)
            {
            }
            if ( SSM_UPNP_TEST_FLAG_IS_CLEAR(SSM_UPNP_TEST_FLAG_UPNP_SEARCHASYNC_OVERSLEEP)||(f_serviceDesc_download_failure_test == true) )
            {
            }
            if (SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_SEARCHASYNC_OVERSLEEP))
            {
                (void) SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex);
            }

            if (SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_EMBEDDED_DEVICE_TEST))
            {
                SSM_UPNP_TEST_DBG_INFO(("Passing device description document for embedded device: WANDevice"));
                SSM_UPNP_TEST_StringCopy(search_result_event.DeviceType, f_ssm_test_embedded_dev_type[0], (size_t)LINE_SIZE - 1U);
                SSM_UPNP_TEST_StringCopy(search_result_event.DeviceId, f_ssm_test_embedded_dev_udn[0], (size_t)LINE_SIZE - 1U);

                if (SSM_UPNP_TEST_Client_cb(UPNP_DISCOVERY_SEARCH_RESULT, &search_result_event, (void *)f_test_msearch_user_data) == UPNP_E_SUCCESS)
                {
                }

                SSM_UPNP_TEST_DBG_INFO(("Passing device description document for embedded device: WANConnectionDevice"));
                SSM_UPNP_TEST_StringCopy(search_result_event.DeviceType, f_ssm_test_embedded_dev_type[1], (size_t)LINE_SIZE - 1U);
                SSM_UPNP_TEST_StringCopy(search_result_event.DeviceId, f_ssm_test_embedded_dev_udn[1], (size_t)LINE_SIZE - 1U);

                if (SSM_UPNP_TEST_Client_cb(UPNP_DISCOVERY_SEARCH_RESULT, &search_result_event, (void *)f_test_msearch_user_data) == UPNP_E_SUCCESS)
                {
                }

                SSM_UPNP_TEST_DBG_INFO(("Passing device description document for embedded device: MediaServer"));
                SSM_UPNP_TEST_StringCopy(search_result_event.DeviceType, f_ssm_test_embedded_dev_type[2], (size_t)LINE_SIZE - 1U);
                SSM_UPNP_TEST_StringCopy(search_result_event.DeviceId, f_ssm_test_embedded_dev_udn[2], (size_t)LINE_SIZE - 1U);

                if (SSM_UPNP_TEST_Client_cb(UPNP_DISCOVERY_SEARCH_RESULT, &search_result_event, (void *)f_test_msearch_user_data) == UPNP_E_SUCCESS)
                {
                }


            }
            if (SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_MULTI_DEVICE_TEST))
            {
                multi_search_result_event.ErrCode = UPNP_E_SUCCESS;
                multi_search_result_event.Expires = SSM_UPNP_TEST_SERVER_EXPIRES_TIME;
                SSM_UPNP_TEST_StringCopy(multi_search_result_event.DeviceType, f_SSM_UPNP_TEST_dev_type[0], (size_t)LINE_SIZE - 1U);
                SSM_UPNP_TEST_StringCopy(multi_search_result_event.DeviceId, f_SSM_UPNP_TEST_client_device_udn[0], (size_t)LINE_SIZE - 1U);
                (void)snprintf(multi_search_result_event.Location, 180U, "http://%s:%d/NDS/etc/sampledevicev1desc.xml", g_SSM_UPNP_hostIP, f_test_portno);

                if (SSM_UPNP_TEST_Client_cb(UPNP_DISCOVERY_SEARCH_RESULT, &multi_search_result_event, (void *)f_test_msearch_user_data) == UPNP_E_SUCCESS)
                {
                }
            }
        }
    }
    f_WaitForDownloads();

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/*Send MSearch response multiple times without waiting for the sem */
void SSM_UPNP_TEST_Client_MultiMSearchResponse_send(void)
{
    SYSTEMCONFIG_HANDLE fileHandle;
    uint32_t max_concurrent_client_msg = 0U;
    uint32_t i;
    uint32_t max_messages_send = 0U;
    struct Upnp_Discovery search_result_event;

    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Client_MultiMSearchResponse_send");

    /*Read out max_concurrent_client_msg from config file*/
    if (SYSTEMCONFIG_OpenFile(SSM_UPNP_CONFIG_FILENAME, &fileHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        SSM_UPNP_TEST_DBG_FATAL(("unable to open config file."));
    }
    else if (SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                          "FUSION_HOME_NETWORK",
                                          "MAX_CONCURRENT_CLIENT_MSG",
                                          &max_concurrent_client_msg)
             != SYSTEMCONFIG_STATUS_OK)
    {
        SSM_UPNP_TEST_DBG_FATAL(("unable to read MAX_CONCURRENT_CLIENT_MSG"));
    }
    else if (SYSTEMCONFIG_CloseFile(fileHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        SSM_UPNP_TEST_DBG_FATAL(("unable to close the file"));
    }
    else
    {
        /* klockwork */
    }

    max_messages_send = max_concurrent_client_msg + 5U;

    /*Initialise search result event same data OK for each callback since it is simply copied to a payload*/
    search_result_event.ErrCode = UPNP_E_SUCCESS;
    search_result_event.Expires = SSM_UPNP_TEST_SERVER_EXPIRES_TIME;
    SSM_UPNP_TEST_StringCopy(search_result_event.DeviceType, f_SSM_UPNP_TEST_dev_type[1], (size_t)LINE_SIZE - 1U);
    SSM_UPNP_TEST_StringCopy(search_result_event.DeviceId, f_SSM_UPNP_TEST_client_device_udn[1], (size_t)LINE_SIZE - 1U);
    (void)snprintf(search_result_event.Location, 180U, "http://%s:%d/NDS/config/sampledevicedesc.xml", g_SSM_UPNP_hostIP, f_test_portno);
    SSM_UPNP_TEST_DBG_INFO(("MultiMSearchResponse_send max_messages_send %d", max_messages_send));

    /* Before filling up the queue set f_delay_needed to true, to simulate slowing down of
       ssp_upnp_client thread. The idea is to send more MAX_CONCURRENT_CLIENT_MSG message,
       thus making UpNP thread to sleep.  Make multiple callbacks */
    f_delay_needed = true;

    for (i = 0U; i < max_messages_send; i++)
    {

        /*Call callback function*/
        if(SSM_UPNP_TEST_Client_cb != NULL)
        {
            if (SSM_UPNP_TEST_Client_cb(UPNP_DISCOVERY_SEARCH_RESULT, &search_result_event, (void*)f_test_msearch_user_data) != UPNP_E_SUCCESS)
            {
                SSM_UPNP_TEST_DBG_FATAL(("MultiMSearchResponse_send callback failed for index %i", i));
            }
            else
            {
                SSM_UPNP_TEST_DBG_INFO(("MultiMSearchResponse_send sent for index %i", i));
            }
        }
    }


    f_WaitForDownloads();

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/*Send MSearch response for vendor specific device */
void SSM_UPNP_TEST_Client_MSearch_VendorDeviceResponse_send(void)
{
    struct Upnp_Discovery search_result_event;
    static int f_count = 1;
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Client_MSearch_VendorDeviceResponse_send");

    /* Initialise search result event */
    search_result_event.ErrCode = UPNP_E_SUCCESS;
    search_result_event.Expires = SSM_UPNP_TEST_SERVER_EXPIRES_TIME;
    SSM_UPNP_TEST_StringCopy(search_result_event.DeviceType, "urn:agf:device:AGFmeter123456789:1", (size_t)LINE_SIZE - 1U);
    SSM_UPNP_TEST_StringCopy(search_result_event.DeviceId, f_SSM_UPNP_TEST_vendor_dev_udn, (size_t)LINE_SIZE - 1U);

    /* Device description url */
    switch (f_count)
    {
            /* first run */
        case 1:
        case 6:
            /* with port */
            (void)snprintf(search_result_event.Location, (size_t)LINE_SIZE, "http://%s:%d/NDS/etc/agfmeterdevicedesc.xml", g_SSM_UPNP_hostIP, f_test_portno);
            break;

        case 2:
        case 7:
            /* without port */
            (void)snprintf(search_result_event.Location, (size_t)LINE_SIZE, "http://%s/NDS/etc/agfmeterdevicedesc.xml", g_SSM_UPNP_hostIP);
            break;

        case 3:
        case 8:
            /* will fail as its missing "//" */
            (void)snprintf(search_result_event.Location, (size_t)LINE_SIZE, "http:192.168.1.1/NDS/etc/agfmeterdevicedesc.xml");
            break;

        case 4:
        case 9:
            /* will return an invalid ip address because of the ":" in the wrong place - but should not crash or run over buffers */
            (void)snprintf(search_result_event.Location, (size_t)LINE_SIZE, "http://1.1.1.1/NDS/:etc/agfmeterdevicedesc.xml");
            break;

        case 5:
        case 10:
            /* will return an invalid ip address because of the "//" and ":"in the wrong place - but should not crash or run over buffers */
            (void)snprintf(search_result_event.Location, (size_t)LINE_SIZE, "http:1.1.1.1/NDS//etc/agfmeterdevicedesc.xml");
            break;

        default:
            (void)snprintf(search_result_event.Location, (size_t)LINE_SIZE, "http://%s:%d/NDS/etc/agfmeterdevicedesc.xml", g_SSM_UPNP_hostIP, f_test_portno);
            break;
    }

    f_count++;

    /*Call callback function*/
    if (SSM_UPNP_TEST_Client_cb != NULL)
    {
        if (SSM_UPNP_TEST_Client_cb(UPNP_DISCOVERY_SEARCH_RESULT, &search_result_event, (void*)f_test_msearch_user_data) == UPNP_E_SUCCESS)
        {
        }
    }

    f_WaitForDownloads();

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/** @brief Send an alive from the network */
void SSM_UPNP_TEST_Alive_send(void)
{
    struct Upnp_Discovery alive_event;
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Alive_send");

    /*Initialise alive event*/
    alive_event.ErrCode = UPNP_E_SUCCESS;
    alive_event.Expires = SSM_UPNP_TEST_SERVER_EXPIRES_TIME;
    SSM_UPNP_TEST_StringCopy(alive_event.DeviceType, f_SSM_UPNP_TEST_dev_type[1],            (size_t)LINE_SIZE - 1U);
    SSM_UPNP_TEST_StringCopy(alive_event.DeviceId,   f_SSM_UPNP_TEST_client_device_udn[1],   (size_t)LINE_SIZE - 1U);
    (void)snprintf(alive_event.Location, 180U, "http://%s:%d/NDS/config/sampledevicedesc.xml", g_SSM_UPNP_hostIP, f_test_portno);

    if (SSM_UPNP_TEST_Client_cb != NULL)
    {
        /*Send ALIVE notification with device type*/
        if (SSM_UPNP_TEST_Client_cb(UPNP_DISCOVERY_ADVERTISEMENT_ALIVE, &alive_event, NULL) == UPNP_E_SUCCESS)
        {
            f_SSM_UPNP_TEST_expected_event_count++;
        }
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/** @brief Searches for the devices for the provided maximum time*/
int MOCK_UpnpSearchAsync(IN UpnpClient_Handle Hnd,
                         IN int Mx,
                         IN const char *Target,
                         IN const void *Cookie)
{
    SYSTEMALARM_ALARM_INFO searchAlarm;
    SYSTEMALARM_ALARM_INFO search_timeout_alarm;
    SYSTEMALARM_ALARM_HANDLE search_timeout_alarm_handle;
    SYSTEMALARM_ALARM_HANDLE alarm_handle;



    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpSearchAsync");

    SSM_UPNP_TEST_DBG_INFO(("Control point %d is searching for device %s ", Hnd, Target));

    if (SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_SEARCHASYNC_FAILTEST))
    {
        return UPNP_E_INVALID_HANDLE;
    }
    /*Set alarm for MSearch response*/
    searchAlarm.is_absolute = false;
    searchAlarm.alarm_data.rel_info.callback = SSM_UPNP_TEST_Client_MSearchAlarm_cb;
    searchAlarm.alarm_data.rel_info.is_repeating = false;
    searchAlarm.alarm_data.rel_info.timeout = SSM_UPNP_TEST_CLIENT_MSEARCH_EXPIRY;
    memcpy(&searchAlarm.alarm_data.rel_info.user_data, &Cookie,
           sizeof(searchAlarm.alarm_data.rel_info.user_data));

    if (SYSTEMALARM_Set(&searchAlarm,&alarm_handle) != SYSTEMALARM_STATUS_OK)
    {
        SSM_UPNP_TEST_DBG_ERROR(("Failed to set timeout for device alive event"));
    }
    else
    {
        SSM_UPNP_TEST_DBG_INFO(("Successfully set alarm for MSearch response, cookie %p", Cookie));

        /*Set alarm for MSearch response*/
        search_timeout_alarm.is_absolute = false;
        search_timeout_alarm.alarm_data.rel_info.callback = SSM_UPNP_TEST_Client_MSearchTimeoutAlarm_cb;
        search_timeout_alarm.alarm_data.rel_info.is_repeating = false;
        search_timeout_alarm.alarm_data.rel_info.timeout = SSM_UPNP_TEST_CLIENT_MSEARCH_TIMEOUT;
        memcpy(&search_timeout_alarm.alarm_data.rel_info.user_data, &Cookie,
               sizeof(search_timeout_alarm.alarm_data.rel_info.user_data));


        if (SYSTEMALARM_Set(&search_timeout_alarm,&search_timeout_alarm_handle) != SYSTEMALARM_STATUS_OK)
        {
            SSM_UPNP_TEST_DBG_ERROR(("Failed to set timeout for device alive event"));
        }
        else
        {
            SSM_UPNP_TEST_DBG_INFO(("Successfully set alarm for MSearch timeout, cookie %p", Cookie));
        }
    }

    if (SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_SEARCHASYNC_OVERSLEEP))
    {
        SSM_UPNP_TEST_Client_MSearchResponse_send();
    }
    SSM_UPNP_TEST_DBG_FN_EXIT(UPNP_E_SUCCESS);

    return UPNP_E_SUCCESS;
}

SYSTEM_STATUS SSM_UPNP_TEST_DownloadXMLDoc(const char *url,
                                           SYSTEMUTIL_CTX_Context client_context,
                                           SYSTEMUTIL_XML_Document_t *xmlDoc)
{
    uint8_t *p = NULL;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint8_t desc_url[SSM_UPNP_TEST_URL_SIZE] = "";
    bool invalid_url = true;
    const char *xml_file_name = url;
    uint32_t i = 0U;
    char *temp = NULL;

    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_DownloadXMLDoc");

    /* Use base of the process name as the friendly name */
    while (url[i] != '\0')
    {
        if ((url[i] == '/') || (url[i] == '\\'))
        {
            xml_file_name = url+i+1;
        }
        i++;
    }

    /* Try to match this file with the ones that we support */
    for (i=0U; i<SSM_UPNP_TEST_MAX_XML_FILES; i++)
    {
        if (strcmp(xml_file_name, f_SSM_UPNP_TEST_xml_files[i]) == 0)
        {
            (void)snprintf((char *)desc_url, SSM_UPNP_TEST_URL_SIZE, "/NDS/config/%s", xml_file_name);
            SSM_UPNP_TEST_DBG_INFO(("Downloading device description XML from %s", desc_url));
            invalid_url = false;
            break;
        }
    }

    /* If we are requesting one of these XML, we should just return the contents of Sing.xml */
    if (invalid_url)
    {
        for (i = 0U; i < (sizeof(f_SSM_UPNP_TEST_Extra_Service_files) / sizeof(*f_SSM_UPNP_TEST_Extra_Service_files)); i++)
        {
            if (strcmp(xml_file_name, f_SSM_UPNP_TEST_Extra_Service_files[i]) == 0)
            {
                if (i < 1U)
                {
                    (void)snprintf((char *)desc_url, SSM_UPNP_TEST_URL_SIZE, "/NDS/config/big_test/%s", xml_file_name);
                }
                else
                {
                    (void)snprintf((char *)desc_url, SSM_UPNP_TEST_URL_SIZE, "/NDS/config/big_test/%s", "Sing.xml");
                }
                SSM_UPNP_TEST_DBG_INFO(("Downloading device description XML from %s", desc_url));
                invalid_url = false;
                break;
            }
        }
    }


    if (invalid_url == true)
    {
        if (strstr(xml_file_name, "sampleservice") != NULL)
        {
            (void)snprintf((char *)desc_url, SSM_UPNP_TEST_URL_SIZE, "/NDS/config/%s", "sampleservice.xml");
            SSM_UPNP_TEST_DBG_INFO(("Downloading description XML from %s", desc_url));
            invalid_url = false;
        }
        else if (strstr(xml_file_name, "scm_cds") != NULL)
        {
            (void)snprintf((char *)desc_url, SSM_UPNP_TEST_URL_SIZE, "/NDS/config/%s", "scm_cds.xml");
            SSM_UPNP_TEST_DBG_INFO(("Downloading description XML from %s", desc_url));
            invalid_url = false;
        }
        else if (((temp = strstr(xml_file_name, "server")) != NULL) || ((temp = strstr(xml_file_name, "devicedescription")) != NULL))
        {
            (void)snprintf((char *)desc_url, SSM_UPNP_TEST_URL_SIZE, "/NDS/config/monitor_ex_test/%s", temp);
            SSM_UPNP_TEST_DBG_INFO(("Downloading description XML from %s", desc_url));
            invalid_url = false;
        }
        else
        {
            /*No else*/
        }
    }

    if(invalid_url == false)
    {
        if (strcmp(xml_file_name, "invalid_sampleservice.xml") == 0)
        {
            /* Return error if mock upnp calls are forced to fail */
            SSM_UPNP_TEST_DBG_ERROR(("Failed to download service description XML"));
        }
        else
        {
            /* Download description XML doc */
            (void)SYSTEMUTIL_XML_LoadDocument(desc_url, xmlDoc, client_context);
            if (*xmlDoc != NULL)
            {
                status = SSM_UPNP_STATUS_OK;
                p = SYSTEMUTIL_XML_PrintDocument(*xmlDoc);
                if (p != NULL)
                {
                    SSM_UPNP_TEST_PRINTF(("Description XML is downloaded: %s\n", p));
                    SYSTEMUTIL_XML_FreeDOMString(p, client_context);
                    p = NULL;
                }

                /* Set the UDN to allow multiple results with the same xml file */
                if ((strstr(xml_file_name, "big_devicedesc") != NULL) || (strstr(xml_file_name, "devicedescription") != NULL))
                {
                    SYSTEMUTIL_XML_NodeList_t       dev_udn_list;
                    SYSTEMUTIL_XML_Node_t           dev_udn_node;
                    SYSTEMUTIL_XML_Node_t           text_node;

                    dev_udn_list = SYSTEMUTIL_XML_Document_getElementsByTagName((*xmlDoc), (const DOMString)"UDN");
                    dev_udn_node = SYSTEMUTIL_XML_NodeList_item(dev_udn_list, 0U);
                    text_node    = SYSTEMUTIL_XML_Node_getFirstChild(dev_udn_node);

                    if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Node_setNodeValue(text_node, (uint8_t *)g_SSM_UPNP_TEST_UDNs[g_SSM_UPNP_TEST_UDNs_index]))
                    {
                        SSM_UPNP_TEST_DBG_ERROR(("Failed to set UDN"));
                    }

                    SYSTEMUTIL_XML_NodeList_free(dev_udn_list);

                    g_SSM_UPNP_TEST_UDNs_index++;
                }
            }
        }
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
    return status;
}

/** @brief Download XML description document*/
int MOCK_UpnpDownloadXmlDoc(IN const char *url, OUT SYSTEMUTIL_XML_Document_t *xmlDoc)
{
    int l_upnp_status = UPNP_E_INVALID_PARAM;

    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpDownloadXmlDoc");

    /* Test 10 needs the SSM_UpNP_CLIENT thread to sleep till the device message queue gets
       filled up */
    if (f_delay_needed == true)
    {
        (void)sleep(2U);
        f_delay_needed = false;
    }

    /* store the downloaded xml in the test context (it would be in the libraries memory) */
    if (SYSTEM_STATUS_IS_OK(SSM_UPNP_TEST_DownloadXMLDoc(url, g_SSM_UPNP_TEST_Simulate_Lib_ctx, xmlDoc)))
    {
        l_upnp_status = UPNP_E_SUCCESS;
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(l_upnp_status);

    return l_upnp_status;
}

/**@brief Download async delay handler
   @param[in] handle The alarms handle.
   @param[in] data Alarm callback user data (index into array of info).
*/
static void f_UPNP_DownloadAsync(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data)
{
    int l_upnp_status = UPNP_E_INVALID_URL;
    char *url = f_downloadasyncinfo[data].url;
    SYSTEMUTIL_CTX_Context client_context = f_downloadasyncinfo[data].client_context;
    UpnpDownloadUrlItemAsyncCallback_t cli_xml_cb = f_downloadasyncinfo[data].cli_xml_cb;
    void *cookie = f_downloadasyncinfo[data].cookie;
    uint8_t *buffer = NULL;
    uint32_t pending_bit = ((uint32_t)1U) << data;
    SYSTEMUTIL_XML_Document_t xmlDoc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;

    SSM_UPNP_TEST_DBG_FN_ENTRY("f_UPNP_DownloadAsync");

    if( !(f_downloadasync_pending & pending_bit) )
    {
        SSM_UPNP_TEST_DBG_ERROR(("Unexpected alarm index %d pending map %x", data,f_downloadasync_pending ));
    }
    else
    {
        f_downloadasync_pending -= pending_bit;
        if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_TEST_DownloadXMLDoc(url, client_context, &xmlDoc)))
        {
            SSM_UPNP_TEST_DBG_ERROR(("Failed to download item from URL %s", url));
        }
        if (xmlDoc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
        {
            if ((buffer = SYSTEMUTIL_XML_DocumenttoString(xmlDoc, client_context)) != NULL)
            {
                l_upnp_status = UPNP_E_SUCCESS;
            }
            SYSTEMUTIL_XML_Document_free(xmlDoc);
        }
        /*Call callback to pass description document*/
        (void)cli_xml_cb(l_upnp_status, buffer, NULL, cookie);
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/** @brief Download XML description text*/
int MOCK_UpnpDownloadUrlItemAsync(IN const char *url,
                                  IN SYSTEMUTIL_CTX_Context client_context,
                                  IN UpnpDownloadUrlItemAsyncCallback_t cli_xml_cb,
                                  IN void *cookie)
{
    int l_upnp_status = UPNP_E_INVALID_URL;
    SYSTEMUTIL_XML_Document_t xmlDoc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    uint8_t *buffer = NULL;
    uint32_t pending_bit = 0U;
    char* service = strstr( (char*)url, "service" );
    bool servicefail = (SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_SERVICE_DOWNLOAD_FAIL_CB) && (service != NULL));
    bool devicefail  = (SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_DEVICE_DOWNLOAD_FAIL_CB) && (service == NULL));
    bool funcfail    = (SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_DOWNLOAD_FAIL) && (service == NULL));
    /* no delay for fail and special tests */
    bool fail = SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_SEARCH_NOODLE) ||
                servicefail || devicefail || funcfail;

    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpDownloadUrlItemAsync");

    SSM_UPNP_TEST_DBG_INFO(("Downloading file from URL %s", url));

    f_downloadasyncinfo_index++;
    f_downloadasyncinfo_index &= 0x1fU;
    pending_bit = ((uint32_t)1U) << f_downloadasyncinfo_index;
    if( f_downloadasync_pending & pending_bit )
    {
        SSM_UPNP_TEST_DBG_ERROR(("Unexpected alarm index %d pending map %x",
                                   f_downloadasyncinfo_index,f_downloadasync_pending ));
        SSM_UPNP_TEST_DBG_WARN(("Not delaying download, probably ok"));
        fail = true;
    }
    if ((url == NULL) || (cli_xml_cb == NULL) || (client_context == NULL))
    {
        SSM_UPNP_TEST_DBG_ERROR(("Invalid parameters"));
    }
    else if( g_sync_ssm_upnp_ptr->async_time && !fail) /* delay the download */
    {
        SYSTEMALARM_ALARM_HANDLE alarm_handle;
        SYSTEMALARM_ALARM_INFO actionAlarm;
        f_downloadasync_pending |= pending_bit;
        SSM_UPNP_TEST_DBG_INFO(("Async download delay %d ms set, pending map %x flags %x",
                                           g_sync_ssm_upnp_ptr->async_time,f_downloadasync_pending,g_sync_ssm_upnp_ptr->flags));

        f_downloadasyncinfo[f_downloadasyncinfo_index].client_context = client_context;
        f_downloadasyncinfo[f_downloadasyncinfo_index].cli_xml_cb = cli_xml_cb;
        f_downloadasyncinfo[f_downloadasyncinfo_index].cookie = cookie;
        strncpy(f_downloadasyncinfo[f_downloadasyncinfo_index].url, url, SSM_UPNP_TEST_URL_SIZE-1U);
        f_downloadasyncinfo[f_downloadasyncinfo_index].url[SSM_UPNP_TEST_URL_SIZE-1] = '\0';

        /* Set up alarm */
        actionAlarm.is_absolute = false;
        actionAlarm.alarm_data.rel_info.callback = f_UPNP_DownloadAsync;
        actionAlarm.alarm_data.rel_info.is_repeating = false;
        actionAlarm.alarm_data.rel_info.timeout = g_sync_ssm_upnp_ptr->async_time;
        actionAlarm.alarm_data.rel_info.user_data = f_downloadasyncinfo_index;

        if (SYSTEMALARM_Set(&actionAlarm,&alarm_handle) != SYSTEMALARM_STATUS_OK)
        {
            SSM_UPNP_TEST_DBG_INFO(("(0x%x) failed to set Async download delay", cookie));
        }
        else
        {
            l_upnp_status = UPNP_E_SUCCESS;
        }
    }
    else if( funcfail)
    {
        SSM_UPNP_TEST_DBG_ERROR(("Mock fail to download item from URL %s", url));
    }
    /* Download description XML doc */
    else if (SYSTEM_STATUS_IS_OK(SSM_UPNP_TEST_DownloadXMLDoc(url, client_context, &xmlDoc)))
    {
        if ((buffer = SYSTEMUTIL_XML_DocumenttoString(xmlDoc, client_context)) != NULL)
        {
            if (!fail)
            {
                /*Set upnp response status as UPNP_E_SUCCESS in case of success test*/
                l_upnp_status = UPNP_E_SUCCESS;
            }
        }

        SYSTEMUTIL_XML_Document_free(xmlDoc);

        /*Call callback to pass description document*/
        (void)cli_xml_cb(l_upnp_status, buffer, NULL, cookie);

        l_upnp_status = UPNP_E_SUCCESS;
    }
    else
    {
        SSM_UPNP_TEST_DBG_ERROR(("Really failed to download item from URL %s - why?", url));
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(l_upnp_status);
    return l_upnp_status;
}


/** @brief Sends out an event change notification to all control points subscribed to a particular service*/
int MOCK_UpnpNotify(IN UpnpDevice_Handle Hnd,
                    IN const char *DevID_const,
                    IN const char *ServName_const,
                    IN const char **VarName_const,
                    IN const char **NewVal_const,
                    IN int cVariables)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpNotify");

    /* Misra compliance */
    NewVal_const = NewVal_const;
    VarName_const = VarName_const;

    /*Call callback to notify the UPnP client the changed state variables on a specified service*/
    if (SSM_UPNP_TEST_Client_cb != NULL)
    {
        (void)SSM_UPNP_TEST_Client_cb(UPNP_EVENT_RECEIVED, NULL, NULL);
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(UPNP_E_SUCCESS);

    return UPNP_E_SUCCESS;
}


int MOCK_UpnpNotifyExt(IN UpnpDevice_Handle Hnd,
                       IN const char *DevID_const,
                       IN const char *ServName_const,
                       IN SYSTEMUTIL_XML_Document_t PropSet)
{
    DOMString p = NULL;
    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpNotifyExt");

    if (PropSet != NULL)
    {
        p = SYSTEMUTIL_XML_DocumenttoString(PropSet, g_SSM_UPNP_TEST_Simulate_Lib_ctx);
        if (p != NULL)
        {
            SSM_UPNP_TEST_DBG_INFO(("Eventing message: %s", p));
            SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_Simulate_Lib_ctx);
            p = NULL;
        }
    }

    /*Call callback to notify the UPnP client the changed state variables on a specified service*/
    if (SSM_UPNP_TEST_Client_cb != NULL)
    {
        (void)SSM_UPNP_TEST_Client_cb(UPNP_EVENT_RECEIVED, NULL, NULL);
    }

    PropSet = PropSet;

    SSM_UPNP_TEST_DBG_FN_EXIT(UPNP_E_SUCCESS);

    return UPNP_E_SUCCESS;
}


int MOCK_UpnpSubscribe(IN UpnpClient_Handle Hnd,
                       IN const char *EvtUrl_const,
                       INOUT int *TimeOut,
                       OUT Upnp_SID SubsId)
{
    int l_upnp_status = UPNP_E_SUCCESS;
    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpSubscribe");

    if( SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_UNKNOWN) )
    {
        SSM_UPNP_TEST_StringCopy(SubsId, "1st", (size_t)SSM_UPNP_TEST_SERVER_SID_MAXLEN - 1U);
        /* Random, unknown cause */
        if( SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_SUB_FAIL) )
        {
            l_upnp_status = UPNP_E_BAD_HTTPMSG;
        }
    }
    else if( SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_SOCKET) )
    {
        SSM_UPNP_TEST_StringCopy(SubsId, "socket", (size_t)SSM_UPNP_TEST_SERVER_SID_MAXLEN - 1U);
        if( SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_SUB_FAIL) )
        {
            l_upnp_status = UPNP_E_SOCKET_CONNECT;
        }
    }
    else /* original setting */
    {
        SSM_UPNP_TEST_StringCopy(SubsId, "1st", (size_t)SSM_UPNP_TEST_SERVER_SID_MAXLEN - 1U);
    }
    SSM_UPNP_TEST_DBG_INFO(("UPnP client %d sends subscription request to %s, Timeout: %d, SubsId %s",
                              Hnd, EvtUrl_const, *TimeOut, SubsId));
    *TimeOut = 2000;

    SSM_UPNP_TEST_DBG_INFO(("Timeout: %d, SubId: %s", *TimeOut, SubsId));

    if (f_mockUPnP_failure_test == true)
    {
        l_upnp_status = UPNP_E_INVALID_PARAM;
        SSM_UPNP_TEST_DBG_ERROR(("UpnpSubscribe failed"));
    }


    SSM_UPNP_TEST_DBG_FN_EXIT(l_upnp_status);

    return l_upnp_status;
}



/** @brief Registers a control point to receive event notifications from another device.*/
int MOCK_UpnpSubscribeAsync(IN UpnpClient_Handle Hnd,
                            IN const char *EvtUrl_const,
                            IN int TimeOut,
                            IN Upnp_FunPtr Fun,
                            IN const void *Cookie_const)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpSubscribeAsync");

    SSM_UPNP_TEST_DBG_INFO(("UPnP client %d sends subscription request to %s",
                        Hnd, EvtUrl_const));

    /*Call device callback to handle the subscription request*/
    if (SSM_UPNP_TEST_Device_cb != NULL)
    {
        (void)SSM_UPNP_TEST_Device_cb(UPNP_EVENT_SUBSCRIPTION_REQUEST, NULL, NULL);
        if (Fun != NULL)
        {
            /*Call callback to send out subscription complete event*/
            (void)Fun(UPNP_EVENT_SUBSCRIBE_COMPLETE, NULL, NULL);
        }
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(UPNP_E_SUCCESS);

    return UPNP_E_SUCCESS;
}

/** @brief Accept a subscription request for a specific service and sends out the current state of the variables for a service*/
int MOCK_UpnpAcceptSubscriptionExt(IN UpnpDevice_Handle Hnd,
                                   IN const char *DevID_const,
                                   IN const char *ServName_const,
                                   IN SYSTEMUTIL_XML_Document_t PropSet,
                                   IN Upnp_SID SubsId)
{
    uint8_t *p;
    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpAcceptSubscriptionExt");

    SSM_UPNP_TEST_DBG_INFO(("Device %d accepts subscription request: DeviceId %s, Service name %s",
                              Hnd, DevID_const, ServName_const));

    if (PropSet != NULL)
    {
        p = SYSTEMUTIL_XML_DocumenttoString(PropSet, g_SSM_UPNP_TEST_Simulate_Lib_ctx);
        if (p != NULL)
        {
            SSM_UPNP_TEST_PRINTF(("PropSet xml is %s\n", p));
            SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_Simulate_Lib_ctx);
            p = NULL;
        }
    }

    SubsId = SubsId;

    SSM_UPNP_TEST_DBG_FN_EXIT(UPNP_E_SUCCESS);

    return UPNP_E_SUCCESS;

}

int MOCK_UpnpUnSubscribe(IN UpnpClient_Handle Hnd,
                         IN Upnp_SID SubsId)
{
    int upnp_status = UPNP_E_SUCCESS;

    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpUnSubscribe");


    SSM_UPNP_TEST_DBG_INFO(("Unsubscribe UPnP client %d, SID %s", Hnd, SubsId));

    SubsId = SubsId;

    if (f_unsubscribe_failure_test == true)
    {
        upnp_status = UPNP_E_INVALID_ARGUMENT;
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(upnp_status);

    return upnp_status;
}

/** @brief Send a message to change a state variable in a service. This is a synchronous call that does not return until the action is complete*/
int Mock_UpnpSendAction(IN UpnpClient_Handle Hnd,
                        IN const char *ActionURL_const,
                        IN const char *ServiceType_const,
                        IN const char *DevUDN_const,
                        IN SYSTEMUTIL_XML_Document_t Action,
                        OUT SYSTEMUTIL_XML_Document_t *RespNodePtr)
{
    uint8_t *xmlbuf = NULL;
    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpSendAction");

    SSM_UPNP_TEST_DBG_INFO(("UPnP client %d sends action request to UPnP device %s: ServiceType %s",
                              Hnd,
                              DevUDN_const,
                              ServiceType_const));
    /*Print out the action request*/
    xmlbuf = SYSTEMUTIL_XML_NodetoString((SYSTEMUTIL_XML_Node_t) Action, g_SSM_UPNP_TEST_Simulate_Lib_ctx);
    if (xmlbuf != NULL)
    {
        SSM_UPNP_TEST_DBG_INFO(("Action request %s", xmlbuf));
    }
    SYSTEMUTIL_XML_FreeDOMString(xmlbuf, g_SSM_UPNP_TEST_Simulate_Lib_ctx);

    RespNodePtr = RespNodePtr;

    SSM_UPNP_TEST_DBG_FN_EXIT(UPNP_E_SUCCESS);

    return UPNP_E_SUCCESS;
}

/**@brief Action response timeout handler
   @param[in] handle The alarms handle.
   @param[in] data Alarm callback user data.
*/
static void f_UPNP_ActionResult_Timeout(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data)
{
    struct Upnp_Action_Complete action_complete_event;
    SYSTEMUTIL_XML_Document_t action_result = NULL;

    SSM_UPNP_TEST_DBG_FN_ENTRY("f_UPNP_ActionResult_Timeout");

    action_complete_event.ErrCode       = UPNP_E_TIMEDOUT;

    /* It doesn't make sense for a timeout to contain an action result,
     * but this tests the handling code to ensure that it will be freed
     * in error cases.
     */
    (void)SYSTEMUTIL_XML_Document_createDocument(&action_result, g_SSM_UPNP_TEST_ctx);
    /*Create action result*/
    if (SSM_UPNP_TEST_ActionResult_Create("PowerOn",
                                          "Power",
                                          "1",
                                          (const uint8_t *)"SSMTest",
                                          (SYSTEMUTIL_XML_Node_t)action_result) != SSM_UPNP_STATUS_OK)
    {
        SSM_UPNP_TEST_DBG_INFO(("Failed to create action response"));
    }


    action_complete_event.ActionResult  = action_result;
    action_complete_event.ActionRequest = f_timeout_info.action_request;
    SSM_UPNP_TEST_DBG_INFO(("Passing ActionResult 0x%x, ActionRequest 0x%x", action_complete_event.ActionResult, action_complete_event.ActionRequest));
    (void)f_timeout_info.Fun(UPNP_CONTROL_ACTION_COMPLETE, &action_complete_event, f_timeout_info.cookie);
    (void)data;
}

/** @brief Send a message to change a state variable in a service*/
int MOCK_UpnpSendActionAsync(IN UpnpClient_Handle Hnd,
                             IN int SecTimeout,
                             IN const char *ActionURL_const,
                             IN const char *ServiceType_const,
                             IN const char *DevUDN_const,
                             IN SYSTEMUTIL_XML_Document_t Act,
                             IN Upnp_FunPtr Fun,
                             IN const void *Cookie_const)
{
    uint8_t *xmlbuf = NULL;
    struct Upnp_Action_Request action_request_event;
    struct Upnp_Action_Complete action_complete_event;
    int l_upnp_status = UPNP_E_SUCCESS;
    SYSTEMUTIL_XML_Document_t action_request = NULL;
    SYSTEMUTIL_XML_Document_t action_result = NULL;

    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpSendActionAsync");

    SSM_UPNP_TEST_DBG_INFO(("UPnP client %d sends action request to UPnP device %s: ServiceType %s, ActionURL %s",
                              Hnd,
                              DevUDN_const,
                              ServiceType_const,
                              ActionURL_const));

    action_request_event.ErrCode = UPNP_E_SUCCESS;

    action_complete_event.ActionRequest     = NULL;
    action_complete_event.ActionResult      = NULL;

    /* The upnp lib keeps a copy of the upnp request
     * There is no function to clone an XML doc so convert to a string and back
     * Clone the document in the simulated memory pool from the upnp stack, since the passed up document is still under control of UPnP
     */
    xmlbuf = SYSTEMUTIL_XML_DocumenttoString(Act, g_SSM_UPNP_TEST_ctx);
    if (xmlbuf != NULL)
    {
        /*Print out the action request*/
        SSM_UPNP_TEST_DBG_INFO(("Action request %s", xmlbuf));

        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_ParseBuffer(xmlbuf, &action_request, g_SSM_UPNP_TEST_Simulate_Lib_ctx))
        {
            SSM_UPNP_TEST_DBG_WARN(("Failed to convert ActionRequest"));
        }

        (void)SYSTEMUTIL_XML_FreeDOMString(xmlbuf, g_SSM_UPNP_TEST_ctx);
        xmlbuf = NULL;
    }

    if (f_action_failure_test != true)
    {
        SSM_UPNP_TEST_StringCopy(action_request_event.ServiceID, g_SSM_UPNP_TEST_service_id[1], (size_t)NAME_SIZE - 1U);
        if (g_client_device_test != true)
        {
            SSM_UPNP_TEST_StringCopy(action_request_event.DevUDN, g_SSM_UPNP_TEST_device_udn, (size_t)NAME_SIZE - 1U);
        }
        else
        {
            SSM_UPNP_TEST_StringCopy(action_request_event.DevUDN, g_test_root_device_udn[1], (size_t)NAME_SIZE - 1U);
        }
        SSM_UPNP_TEST_StringCopy(action_request_event.ActionName, "PowerOn", (size_t)NAME_SIZE - 1U);
        action_request_event.ActionRequest  = action_request;
        action_request_event.ActionResult   = NULL;

        if ( SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_STOP_MID_ACTION_TEST) )
        {
            SSM_UPNP_TEST_DBG_INFO(("Stopping UPnP in Mid Action"));
            g_sync_ssm_upnp_ptr->second_client_control = SSM_UPNP_TEST_SECOND_CLIENT_STOP_SSM;
            (void)sem_post(&g_sync_ssm_upnp_ptr->second_client_control_sem);


            SSM_UPNP_TEST_DBG_INFO(("Stopping UPnP in Mid Action: Sleeping"));
            /* ensure that this is called first */
            (void)sleep(1U);
            SSM_UPNP_TEST_DBG_INFO(("Stopping UPnP in Mid Action: Sleeping Done"));
         }

        /* For the BIG test load the action result from file */
        if ( SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_BIG_TEST) )
        {
            SSM_UPNP_TEST_DBG_INFO(("Load very large action result"));
            if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_LoadDocument((const uint8_t *)"/NDS/config/big_test/BuddhistPalm.xml", &action_result, g_SSM_UPNP_TEST_Simulate_Lib_ctx))
            {
                SSM_UPNP_TEST_DBG_INFO(("Failed to Load very large action result"));
            }
        }
        /*Call callback function to send out action request event to UPnP device*/
        else if (SSM_UPNP_TEST_Device_cb != NULL)
        {
            (void)SSM_UPNP_TEST_Device_cb(UPNP_CONTROL_ACTION_REQUEST, &action_request_event, NULL);
            /*Device mock should generate the error XML, since that is what the UPnP stack will do on the device side*/
            if (action_request_event.ErrCode != UPNP_E_SUCCESS)
            {
                SSM_UPNP_TEST_Action_ErrorResponse_Create( (SYSTEMUTIL_XML_Node_t)action_request_event.ActionResult,
                                                         action_request_event.ErrCode,
                                                         action_request_event.ErrStr);
            }

        }
        else
        {
            /*Create action result document*/
            SSM_UPNP_TEST_DBG_INFO(("Creating action result doc"));
            (void)SYSTEMUTIL_XML_Document_createDocument(&action_result, g_SSM_UPNP_TEST_Simulate_Lib_ctx);
            /*Create action result*/
            if (SSM_UPNP_TEST_ActionResult_Create("PowerOn",
                                                  "Power",
                                                  "1",
                                                  (const uint8_t *)ServiceType_const,
                                                  (SYSTEMUTIL_XML_Node_t)action_result) != SSM_UPNP_STATUS_OK)
            {
                SSM_UPNP_TEST_DBG_INFO(("Failed to create action response"));
            }
            else
            {
                xmlbuf = NULL;
                xmlbuf = SYSTEMUTIL_XML_DocumenttoString(action_request_event.ActionResult,
                                                         g_SSM_UPNP_TEST_Simulate_Lib_ctx);
                if (xmlbuf != NULL)
                {
                    SSM_UPNP_TEST_DBG_INFO(("action result xml is created as %s", xmlbuf));
                    SYSTEMUTIL_XML_FreeDOMString(xmlbuf, g_SSM_UPNP_TEST_Simulate_Lib_ctx);
                    xmlbuf = NULL;
                }
            }
        }

        /*Fill in action request/result into action response event*/
        action_complete_event.ActionRequest = action_request_event.ActionRequest;

        if (action_request_event.ActionResult == NULL)
        {
            action_complete_event.ActionResult = action_result;

            if ((!SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_MONITOR_SERVICE_EX_TEST)) &&
                (!SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_BIG_TEST)))
            {
                xmlbuf = SYSTEMUTIL_XML_DocumenttoString(action_complete_event.ActionResult,
                                                         g_SSM_UPNP_TEST_Simulate_Lib_ctx);
                if (xmlbuf != NULL)
                {
                    SSM_UPNP_TEST_DBG_INFO(("action reult xml is created as %s", xmlbuf));
                    SYSTEMUTIL_XML_FreeDOMString(xmlbuf, g_SSM_UPNP_TEST_Simulate_Lib_ctx);
                    xmlbuf = NULL;
                }
            }
        }
        else
        {
            action_complete_event.ActionResult = action_request_event.ActionResult;
        }

        action_complete_event.ErrCode = action_request_event.ErrCode;
        SSM_UPNP_TEST_StringCopy(action_complete_event.CtrlUrl, "/etc/", (size_t)NAME_SIZE - 1U);

        if (Fun != NULL)
        {
            SSM_UPNP_TEST_DBG_INFO(("Passing ActionResult 0x%x, ActionRequest 0x%x", action_complete_event.ActionResult, action_complete_event.ActionRequest));
            (void)Fun(UPNP_CONTROL_ACTION_COMPLETE, &action_complete_event, (void *)Cookie_const);
        }
        else
        {
            /* MISRA */
        }
    }
    else
    {
        l_upnp_status = UPNP_E_INVALID_ACTION;
        if (f_mockUPnP_failure_test == true)
        {
            SSM_UPNP_TEST_DBG_ERROR(("Failed to send action request"));
            /* remove the copy we have made */
            SYSTEMUTIL_XML_Document_free(action_request);
        }
        else
        {
            SYSTEMALARM_ALARM_HANDLE alarm_handle;
            SYSTEMALARM_ALARM_INFO actionAlarm;
            SSM_UPNP_TEST_DBG_INFO(("Action response timeout case - timeout %d set",SecTimeout));
            /* Set up alarm to monitor if action response is timeout*/
            actionAlarm.is_absolute = false;
            actionAlarm.alarm_data.rel_info.callback = f_UPNP_ActionResult_Timeout;
            actionAlarm.alarm_data.rel_info.is_repeating = false;
            actionAlarm.alarm_data.rel_info.timeout = ((uint32_t)SecTimeout*1000U);

            /*Pass structure holding callback and cookie as user data*/
            f_timeout_info.Fun              = Fun;
            f_timeout_info.cookie           = (void *)Cookie_const;
            f_timeout_info.action_request   = action_request;

            actionAlarm.alarm_data.rel_info.user_data = 0U;

            if (SYSTEMALARM_Set(&actionAlarm,&alarm_handle) != SYSTEMALARM_STATUS_OK)
            {
                SSM_UPNP_TEST_DBG_INFO(("(%p) failed to set timeout for action response event", Cookie_const));
            }
            else
            {
                l_upnp_status = UPNP_E_SUCCESS;
            }
        }
    }

    /* Do not free the ActionResult
     * responsibility now lies with SSM/Caller
     */

    SSM_UPNP_TEST_DBG_FN_EXIT(l_upnp_status);

    return l_upnp_status;
}

int MOCK_UpnpGetServiceVarStatusAsync(IN UpnpClient_Handle Hnd,
                                      IN const char *ActionURL_const,
                                      IN const char *VarName_const,
                                      IN Upnp_FunPtr Fun,
                                      IN const void *Cookie_const)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY("UpnpGetServiceVarStatusAsync");

    SSM_UPNP_TEST_DBG_INFO(("Get service state variable: UPnP client %d, Action URL %s, Variable name %s",
                              Hnd, ActionURL_const, VarName_const));

    if (SSM_UPNP_TEST_Device_cb != NULL)
    {
        /*Call the callback to send out state variable request event*/
        (void)SSM_UPNP_TEST_Device_cb(UPNP_CONTROL_GET_VAR_REQUEST, NULL, NULL);
        if (Fun != NULL)
        {
            /*Call callback to send out service state variable complete message*/
            (void)Fun(UPNP_CONTROL_GET_VAR_COMPLETE, NULL, NULL);
        }
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(UPNP_E_SUCCESS);

    return UPNP_E_SUCCESS;
}

void SSM_UPNP_TEST_Client_SendEvent(void)
{
    struct Upnp_Event eventing;
    SYSTEMUTIL_XML_Element_t propertyset_node;
    SYSTEMUTIL_XML_Element_t property_node;
    uint8_t *p;
    SYSTEMUTIL_XML_NodeList_t nodelist;
    unsigned long num_variables;
    struct Upnp_Event_Subscribe subFail_event;

    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_Client_SendEvent");

    /*Initialise search result event*/
    SSM_UPNP_TEST_StringCopy(eventing.Sid, "1st", (size_t)SSM_UPNP_TEST_SERVER_SID_MAXLEN - 1U);

    /*Create xml doc for eventing message*/

    SSM_UPNP_TEST_DBG_INFO(("About to create event message XML"));
    if (SYSTEMUTIL_XML_Document_createDocument(&eventing.ChangedVariables, g_SSM_UPNP_TEST_ctx) == SYSTEMUTIL_STATUS_OK)
    {
        SSM_UPNP_TEST_DBG_INFO(("Building up header for eventing message"));
        /*Append propertyset node*/
        if (SSM_UPNP_TEST_XML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t)eventing.ChangedVariables,
                                                 &propertyset_node,
                                                 (const uint8_t *)"e:propertyset",
                                                 "http://www.w3.org/2000/xmlns/",
                                                 (const uint8_t *)"xmlns:e",
                                                 (const uint8_t *)"urn:schemas-upnp-org:event-1-0") == SSM_UPNP_STATUS_OK)
        {
            if (SSM_UPNP_TEST_XML_AppendNewChildElement((SYSTEMUTIL_XML_Node_t)propertyset_node,
                                                   &property_node,
                                                   (uint8_t *)"e:property") == SSM_UPNP_STATUS_OK)
            {
                if (SSM_UPNP_TEST_XML_AppendChildElementAndText((SYSTEMUTIL_XML_Node_t)property_node,
                                                           "variableName",
                                                           (const uint8_t *)"new value") == SSM_UPNP_STATUS_OK)
                {
                    SSM_UPNP_TEST_DBG_INFO(("eventing message is formatted"));
                    p = SYSTEMUTIL_XML_DocumenttoString(eventing.ChangedVariables, g_SSM_UPNP_TEST_ctx);
                    if (p != NULL)
                    {
                        SSM_UPNP_TEST_PRINTF(("Eventing xml is %s\n", p));
                        SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);
                        p = NULL;
                    }
                }
            }
        }
    }

    SSM_UPNP_TEST_DBG_INFO(("Getting variable number..."));
    /*Get number of variables*/
    nodelist = SYSTEMUTIL_XML_Document_getElementsByTagName(eventing.ChangedVariables, (const DOMString)"e:property");
    if (nodelist != NULL)
    {
        num_variables = SYSTEMUTIL_XML_NodeList_length(nodelist);
        SSM_UPNP_TEST_DBG_INFO(("Number of variables is %lu", num_variables));
    }
    else
    {
        /*Error case*/
        num_variables = 0U;
        SSM_UPNP_TEST_DBG_INFO(("Error in the XML"));
    }


    /*Call callback function*/
    if (SSM_UPNP_TEST_Client_cb != NULL)
    {
        if( SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_UNKNOWN | SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_SOCKET) )
        {
            SSM_UPNP_TEST_StringCopy(subFail_event.PublisherUrl, "Autorenew subscription failure test", (size_t)NAME_SIZE - 1U);
            if( SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_UNKNOWN) )
            {
                subFail_event.ErrCode = SSM_UPNP_TEST_SUBSCRIBE_FAILURE;
                SSM_UPNP_TEST_StringCopy(subFail_event.Sid, "1st", (size_t)SSM_UPNP_TEST_SERVER_SID_MAXLEN - 1U);
            }
            else  /*( SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_AUTORENEWAL_SOCKET) )*/
            {
                subFail_event.ErrCode = UPNP_E_SOCKET_CONNECT;
                SSM_UPNP_TEST_StringCopy(subFail_event.Sid, "socket", (size_t)SSM_UPNP_TEST_SERVER_SID_MAXLEN - 1U);
            }

            (void)SSM_UPNP_TEST_Client_cb(UPNP_EVENT_AUTORENEWAL_FAILED, &subFail_event, NULL);
        }
        else
        {
            (void)SSM_UPNP_TEST_Client_cb(UPNP_EVENT_RECEIVED, &eventing, NULL);
        }
    }

    num_variables = num_variables;

    /* Free xml documents */
    if (nodelist != NULL)
    {
        SYSTEMUTIL_XML_NodeList_free(nodelist);
    }
    if (eventing.ChangedVariables != NULL)
    {
        SYSTEMUTIL_XML_Document_free(eventing.ChangedVariables);
    }
    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

void SSM_UPNP_TEST_Device_Action_Invoke(SSM_UPNP_TEST_DEVICE_ACTION upnp_device_action)
{
    SYSTEMUTIL_XML_Document_t action_request;
    struct Upnp_Action_Request action_req_event;
    uint8_t *p;
    SYSTEMUTIL_XML_Element_t child_element;
    char action_name_node[SSM_UPNP_TEST_DEVICE_ACTION_NAME_MAXLEN+2U];
    const char *action_name;
    const char *service_type = g_SSM_UPNP_TEST_service_type[0];
    const char *service_id = g_SSM_UPNP_TEST_service_id[0];

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Device_Action_Invoke"));

    switch (upnp_device_action)
    {
        case SSM_UPNP_TEST_DEVICE_ACTION_POWER_ON:
            action_name = "PowerOn";
            break;
        case SSM_UPNP_TEST_DEVICE_ACTION_POWER_OFF:
            action_name = "PowerOff";
            break;
        case SSM_UPNP_TEST_DEVICE_ACTION_LONG_NAME:
            action_name = "X_NDS_GetBookingConflictSessionHandle";
            break;
        case SSM_UPNP_TEST_DEVICE_ACTION_BIG:
            action_name = "PowerOn";
            service_id  = "urn:upnp-org:serviceId:Sing";
            break;
        case SSM_UPNP_TEST_DEVICE_ACTION_BIG_REPLY:
            action_name = "PowerOff";
            service_id  = "urn:upnp-org:serviceId:Sing";
            break;
        default:
            action_name = "PowerOff";
            break;
    }

    if (SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_BIG_TEST))
    {
        SSM_UPNP_TEST_DBG_INFO(("Loading Large XML"));
        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_LoadDocument((uint8_t *) "/NDS/config/big_test/BuddhistPalm.xml",
                                          &action_request,
                                          g_SSM_UPNP_TEST_ctx))
        {
            SSM_UPNP_TEST_DBG_ERROR(("Failed to load XML"));
        }
    }
    else if (SYSTEMUTIL_XML_Document_createDocument(&action_request, g_SSM_UPNP_TEST_ctx) == SYSTEMUTIL_STATUS_OK)
    {
        (void)snprintf(action_name_node, SSM_UPNP_TEST_DEVICE_ACTION_NAME_MAXLEN+2U, "u:%s", action_name);
        if (SSM_UPNP_TEST_XML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) action_request,
                                                 &child_element,
                                                 (const uint8_t *)action_name_node,
                                                 "http://www.w3.org/2000/xmlns/",
                                                 (const uint8_t *)"xmlns:u",
                                                 (const uint8_t *)service_type) == SSM_UPNP_STATUS_OK)
        {
            p = SYSTEMUTIL_XML_DocumenttoString(action_request, g_SSM_UPNP_TEST_ctx);
            if (p != NULL)
            {
                SSM_UPNP_TEST_PRINTF(("action request xml is %s\n", p));
                SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);
                p = NULL;
            }
            SSM_UPNP_TEST_DBG_INFO(("No input arguments applied on the action %s", action_name));
        }
    }
    else
    {
        /* MISRA */
    }

    /*Fill in action request event structure*/
    action_req_event.ActionRequest = action_request;
    SSM_UPNP_TEST_StringCopy(action_req_event.ActionName, action_name, (size_t)NAME_SIZE - 1U);
    SSM_UPNP_TEST_StringCopy(action_req_event.DevUDN, g_SSM_UPNP_TEST_device_udn, (size_t)NAME_SIZE - 1U);
    SSM_UPNP_TEST_StringCopy(action_req_event.ServiceID, service_id, (size_t)NAME_SIZE - 1U);

    if (!SSM_UPNP_TEST_FLAG_IS_SET(SSM_UPNP_TEST_FLAG_UPNP_MONITOR_SERVICE_EX_TEST))
    {
        p = SYSTEMUTIL_XML_DocumenttoString(action_request, g_SSM_UPNP_TEST_ctx);
        if (p != NULL)
        {
            SSM_UPNP_TEST_PRINTF(("action_request been created is %s\n", p));
            SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);
            p = NULL;
        }

        p = SYSTEMUTIL_XML_DocumenttoString(action_req_event.ActionRequest, g_SSM_UPNP_TEST_ctx);
        if (p != NULL)
        {
            SSM_UPNP_TEST_PRINTF(("action_req_event.ActionRequest is %s\n", p));
            SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);
            p = NULL;
        }
    }

    /* Count the actions in flight */
    f_actions_in_flight++;

    /*Call callback function to send out action request event to UPnP device*/
    (void)SSM_UPNP_DeviceCallbackEventHandler(UPNP_CONTROL_ACTION_REQUEST, (void *)&action_req_event, NULL);

    /* Count the actions in flight */
    f_actions_in_flight--;

    /* Free the xml documents */
    if (action_request != NULL)
    {
        SYSTEMUTIL_XML_Document_free(action_request);
    }
    if (action_req_event.ActionResult != NULL)
    {
        SYSTEMUTIL_XML_Document_free(action_req_event.ActionResult);
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

void SSM_UPNP_TEST_Device_Eventing(void)
{
    struct Upnp_Subscription_Request sub_req_event;
    char *service_id = g_SSM_UPNP_TEST_service_id[0];
    const char *subscription_id = "eventing_test";

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Device_Eventing"));

    /*Fill in subscription request event data*/
    sub_req_event.ServiceId = service_id;
    sub_req_event.UDN = (char *)g_SSM_UPNP_TEST_device_udn;
    SSM_UPNP_TEST_StringCopy(sub_req_event.Sid, subscription_id, (size_t)SSM_UPNP_TEST_SERVER_SID_MAXLEN - 1U);

    /*Call callback function to send out subscription request event to UPnP device*/
    (void)SSM_UPNP_DeviceCallbackEventHandler(UPNP_EVENT_SUBSCRIPTION_REQUEST, (void *)&sub_req_event, NULL);

    service_id = service_id;

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

void SSM_UPNP_TEST_MOCK_UpnpSendAdvertisement(void)
{
    (void)MOCK_UpnpSendAdvertisement(1, SSM_UPNP_TEST_SERVER_EXPIRES_TIME);
}

void SSM_UPNP_TEST_MOCK_UpnpUnRegisterRootDevice(void)
{
    (void)MOCK_UpnpUnRegisterRootDevice(1);
}

void SSM_UPNP_TEST_SetActionFailureTest(bool test)
{
    f_action_failure_test = test;
}

void SSM_UPNP_TEST_SetDeviceDescInvalidTest(bool test)
{
    f_deviceDesc_invalid_test = test;
}

void SSM_UPNP_TEST_SetMockUPnPFailureTest(bool test)
{
    f_mockUPnP_failure_test = test;
}

void SSM_UPNP_TEST_SetDifferentPortTest(bool test)
{
    f_different_url = test;
}

void SSM_UPNP_TEST_SetServiceDescDownloadFailureTest(bool test)
{
    f_serviceDesc_download_failure_test = test;
}

void SSM_UPNP_TEST_SetUnsubscribeFailureTest(bool test)
{
    f_unsubscribe_failure_test = test;
}

uint32_t SSM_UPNP_TEST_GetUpnPMemorySize(void)
{
    uint32_t ssm_upnp_pool_size = 0U, ssm_upnp_xml_pool_size = 0U;
    uint32_t memman_api_memstatus_used = MEMMAN_API_MEMSTATUS_USED;

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_GetUpnPMemorySize"));

    ssm_upnp_pool_size = MEMMAN_API_GetMemorySizeP(gpSSM_UPNP_MemoryPoolHandle,
                                                   MEMMAN_API_MemInfoPoolFreeSize);
    ssm_upnp_xml_pool_size = MEMMAN_API_GetMemorySizeP(gpSSM_UPNP_XML_MemoryPoolHandle,
                                                       MEMMAN_API_MemInfoPoolFreeSize);

    SSM_UPNP_TEST_DBG_INFO(("SSM UPNP pool size %u, SSM UPNP XML pool size %u", ssm_upnp_pool_size, ssm_upnp_xml_pool_size));

    (void)MEMMAN_API_CheckMemoryP(gpSSM_UPNP_MemoryPoolHandle, (int32_t)memman_api_memstatus_used);
    (void)MEMMAN_API_CheckMemoryP(gpSSM_UPNP_XML_MemoryPoolHandle, (int32_t)memman_api_memstatus_used);

    SSM_UPNP_TEST_DBG_FN_EXIT(0);

    return (ssm_upnp_pool_size + ssm_upnp_xml_pool_size);
}

void SSM_UPNP_TEST_SetTestForX_NDS(uint32_t value)
{
    f_test_for_X_Config_Manifest = value;
}

void SSM_UPNP_TEST_SetFusionGatewayTest(bool test)
{
    f_fusion_gateway_test = test;
}


void SSM_UPNP_TEST_SetDeviceUdn(void)
{
    g_SSM_UPNP_TEST_device_udn = g_test_root_device_udn[1];
}

void SSM_UPNP_TEST_SetUdnIndex(void)
{
    g_SSM_UPNP_TEST_UDNs_index = 0U;
}

void SSM_Test_MockReg(void)
{
    /* Register Mock UPNP functions */
    Register_Mock_UpnpInitializeStack(MOCK_UpnpInitializeStack);
    Register_Mock_UpnpTerminateStack(MOCK_UpnpTerminateStack);
    Register_Mock_UpnpInit(MOCK_UpnpInit);
    Register_Mock_UpnpInitEx(MOCK_UpnpInitEx);
    Register_Mock_UpnpFinish(MOCK_UpnpFinish);
    Register_Mock_UPnPSetClientProperty(MOCK_UPnPSetClientProperty);
    Register_Mock_UPnPSetDeviceProperty(MOCK_UPnPSetDeviceProperty);
    Register_Mock_UpnpSetMaxSubscriptionTimeOut(MOCK_UpnpSetMaxSubscriptionTimeOut);
    Register_Mock_UpnpRegisterClient(MOCK_UpnpRegisterClient);
    Register_Mock_UpnpUnRegisterClient(MOCK_UpnpUnRegisterClient);
    Register_Mock_UpnpRegisterRootDevice(MOCK_UpnpRegisterRootDevice);
    Register_Mock_UpnpRegisterRootDevice2(MOCK_UpnpRegisterRootDevice2);
    Register_Mock_UpnpUnRegisterRootDevice(MOCK_UpnpUnRegisterRootDevice);
    Register_Mock_UpnpSetWebServerRootDir(MOCK_UpnpSetWebServerRootDir);
    Register_Mock_UpnpSendAdvertisement(MOCK_UpnpSendAdvertisement);
    Register_Mock_UpnpSearchAsync(MOCK_UpnpSearchAsync);
    Register_Mock_UpnpNotify(MOCK_UpnpNotify);
    Register_Mock_UpnpNotifyExt(MOCK_UpnpNotifyExt);
    Register_Mock_UpnpSubscribe(MOCK_UpnpSubscribe);
    Register_Mock_UpnpSubscribeAsync(MOCK_UpnpSubscribeAsync);
    Register_Mock_UpnpAcceptSubscriptionExt(MOCK_UpnpAcceptSubscriptionExt);
    Register_Mock_UpnpUnSubscribe(MOCK_UpnpUnSubscribe);
    Register_Mock_UpnpSendActionAsync(MOCK_UpnpSendActionAsync);
    Register_Mock_UpnpDownloadXmlDoc(MOCK_UpnpDownloadXmlDoc);
    Register_Mock_UpnpDownloadUrlItemAsync(MOCK_UpnpDownloadUrlItemAsync);
    Register_Mock_UpnpGetServiceVarStatusAsync(MOCK_UpnpGetServiceVarStatusAsync);
}


/** @brief

    This callback will be invoked when the device is enabled (as opposed to when it is created) since at this
    point all the necessary services should have been added to the device.
    Note that this callback could be received by a client before the return from the function that registers
    the device manager, hence the DM handle is included as a parameter.

    @param[in] device_type String containing the urn of the device
        e.g. "urn:schemas-upnp-org:MediaServer:2".
    @param[in] service_ids Array of strings containing the urns of services contained in the device
        e.g. "urn:upnp-org:service:seviceId:ContentDirectory2".
    @param[in] num_services The number of services in the array @p service_ids.
    @param[in] device Handle to the device.
    @param[in] type Type of the device.
    @param[in] dm_handle Handle of the device manager this callback is intended for.

    @return Return values will be checked with the SYSTEM_STATUS_IS_OK macro.

*/
SYSTEM_STATUS SSM_UPNP_TEST_DM_NotifyDevice_cb(const char *device_type,
                                               const char **service_ids,
                                               uint32_t num_services,
                                               SSM_UPNP_DM_DEVICE_HANDLE device,
                                               SSM_UPNP_DM_TYPE type,
                                               SSM_UPNP_DM_HANDLE dm_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    uint32_t i;
    char exp_device[SSM_UPNP_TEST_DEVICE_TYPE_SIZE];

    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_DM_NotifyDevice_cb");

    SSM_UPNP_TEST_DBG_INFO(("Notified for dm %d about device %s (type %d)",dm_handle, device_type, type));

    /* We are expecting to get notified about a media server device. */
    CU_ASSERT_EQUAL(SSM_UPNP_DM_TYPE_LOCAL_MEDIA_SERVER, type);
    snprintf(exp_device, SSM_UPNP_TEST_DEVICE_TYPE_SIZE, "urn:%s:device:%s:2", g_device_schema , g_MediaServer_type);
    exp_device[SSM_UPNP_TEST_DEVICE_TYPE_SIZE-1U] = '\0';
    CU_ASSERT_STRING_EQUAL(device_type, exp_device);

    for (i = 0U; i < num_services; i++)
    {
        SSM_UPNP_TEST_DBG_INFO(("Service %d ID %s",i,service_ids[i]));
    }

    /* We expect th e device will have two services. */
    CU_ASSERT_EQUAL(2U, num_services);
    if (num_services == 2U)
    {
        CU_ASSERT_STRING_EQUAL(service_ids[0], g_SSM_UPNP_TEST_service_id[0]);
        CU_ASSERT_STRING_EQUAL(service_ids[1], g_SSM_UPNP_TEST_service_id[1]);
    }

    CU_ASSERT_EQUAL(dm_handle, f_dm_handle);

    f_dm_device_handle = device;

    service_ids = service_ids;

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
    return status;
}

/** @brief  Callback for SSM to notify a registered device manager client about actions available on a service.

    @param[in] service_id String containing the urn of the service
        e.g. "urn:upnp-org:service:seviceId:ContentDirectory2".
    @param[in] action_names Array of strings containing the names of actions available on the service.
    @param[in] num_actions The number of actions in the array @p action_names.
    @param[in] device Handle to the device.

    @return Return values will be checked with the SYSTEM_STATUS_IS_OK macro.

*/
SYSTEM_STATUS SSM_UPNP_TEST_DM_NotifyService_cb(const char *service_id,
                                                const char **action_names,
                                                uint32_t num_actions,
                                                SSM_UPNP_DM_DEVICE_HANDLE device)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    uint32_t i;
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_DM_NotifyService_cb");

    SSM_UPNP_TEST_DBG_INFO(("Notified for device %d about service %s with %d actions",device,service_id,num_actions));

    CU_ASSERT_EQUAL(f_dm_device_handle, device);

    for (i = 0U; i < num_actions; i++)
    {
        SSM_UPNP_TEST_DBG_INFO(("Action %d Name %s",i,action_names[i]));
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
    return status;
}

/** @brief Callback for SSM to notify a registered device manager client the action response
    from a device.

    The device manager client is responsible for freeing the response XML document when it has finished with it.

    @param[in] user_tag Opaque value passed by the client when the action was invoked.
    @param[in] response XML document containing the action response data.
    @param[in] error_string String containing any error code for the action.

    @return Return values will be checked with the SYSTEM_STATUS_IS_OK macro.

*/
SYSTEM_STATUS SSM_UPNP_TEST_DM_ActionResponse_cb(SSM_UPNP_DM_USER_TAG user_tag,
                                                 SYSTEMUTIL_XML_Document_t response,
                                                 const char *error_string)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SYSTEMUTIL_XML_Node_t main_node;
    SYSTEMUTIL_XML_Node_t upnp_error_node;
    const DOMString error_code = NULL ;
    const DOMString error_description = NULL;
    uint8_t *p;
    SYSTEMUTIL_XML_Node_t Error_code_node;
    SYSTEMUTIL_XML_Node_t Error_description_node;


    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_DM_ActionResponse_cb");
    SSM_UPNP_TEST_DBG_INFO(("Action response with tag 0x%x, %s",user_tag, error_string));

    if (f_dm_action_success)
    {
        CU_ASSERT_EQUAL(user_tag, 0xFEEDBEEF);
        CU_ASSERT_EQUAL(0, strcmp("", error_string));
        SYSTEMUTIL_XML_Document_free(response);

        if (user_tag != 0xFEEDBEEF)
        {
            SSM_UPNP_TEST_DBG_WARN(("Action response user_tag incorrect"));
        }
        if (strcmp("", error_string) != 0)
        {
            SSM_UPNP_TEST_DBG_WARN(("Action response error_string incorrect"));
        }
    }
    else
    {
        p = SYSTEMUTIL_XML_DocumenttoString(response, g_SSM_UPNP_TEST_ctx);
        if (p != NULL)
        {
           SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);
           p = NULL;
        }
        main_node = SYSTEMUTIL_XML_Node_getFirstChild( ( SYSTEMUTIL_XML_Node_t  ) response );
        upnp_error_node    = SYSTEMUTIL_XML_Node_getFirstChild(main_node);
        Error_code_node    = SYSTEMUTIL_XML_Node_getFirstChild(upnp_error_node);
        Error_description_node  = SYSTEMUTIL_XML_Node_getNextSibling(Error_code_node);
        error_description = SYSTEMUTIL_XML_Node_getNodeValue( SYSTEMUTIL_XML_Node_getFirstChild(Error_description_node) );
        error_code = SYSTEMUTIL_XML_Node_getNodeValue( SYSTEMUTIL_XML_Node_getFirstChild(Error_code_node) );
        CU_ASSERT_EQUAL(0, strcmp((const char *)error_description, error_string));
        CU_ASSERT_EQUAL(user_tag, 0xDEADDEAD);
        CU_ASSERT_EQUAL(0, strcmp("Invalid action", error_string));

        if (user_tag != 0xDEADDEAD)
        {
            SSM_UPNP_TEST_DBG_WARN(("Action response user_tag incorrect"));
        }

        if (strcmp("Invalid action", error_string) != 0)
        {
            SSM_UPNP_TEST_DBG_WARN(("Action response error_string incorrect"));
        }
    }


    (void)sem_post(&f_dm_response_sem);

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
    return status;
}

/** @brief Callback for SSM to notify a registered device manager client that a device has been removed.

    @param[in] device Handle of the device that has been removed.

    @return Return values will be checked with the SYSTEM_STATUS_IS_OK macro.

*/
SYSTEM_STATUS SSM_UPNP_TEST_DM_RemoveDevice_cb(SSM_UPNP_DM_DEVICE_HANDLE device)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_DM_RemoveDevice_cb");

    CU_ASSERT_EQUAL(f_dm_device_handle, device);

    (void)sem_post(&f_dm_response_sem);

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
    return status;
}


/** @brief Callback for SSM to notify a registered device manager client of state variable changes.

    This callback will be invoked for any change to an evented variable within a service.

    @param[in] device Handle of the device whose state variables have changed.
    @param[in] service_id Service Id of the service whose state variables have changed.
    @param[in] variable_name Array of strings containing the names of variables that have changed.
    @param[in] new_value Array of strings containing the new values of the variables.
    @param[in] num_variables The number of variables that have changed.

    @return Return values will be checked with the SYSTEM_STATUS_IS_OK macro.

*/
SYSTEM_STATUS SSM_UPNP_TEST_DM_NotifyStateVariable_cb(SSM_UPNP_DM_DEVICE_HANDLE device,
                                                      const char *service_id,
                                                      const char **variable_name,
                                                      const char **new_value,
                                                      uint32_t num_variables)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    uint32_t i;
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_DM_NotifyStateVariable_cb");

    /* We should get a notification about all state variables when the devices are enabled - we'll
    just print these out. The test will then give us a specific notification, which we will use to advance the
    test (by posting a semaphore) */
    CU_ASSERT_EQUAL(f_dm_device_handle, device);

    SSM_UPNP_TEST_DBG_INFO(("Notified for device %d about service %s with %d variables",device,service_id,num_variables));

    for (i = 0U; i < num_variables; i++)
    {
        SSM_UPNP_TEST_DBG_INFO(("(Variable) %s : (Value) %s", variable_name[i], new_value[i]));
    }

    if (f_dm_state_var_update)
    {
        CU_ASSERT_STRING_EQUAL(service_id, g_SSM_UPNP_TEST_service_id[1]);
        CU_ASSERT_EQUAL(num_variables, 1U);
        CU_ASSERT_STRING_EQUAL(variable_name[0], "Power");
        CU_ASSERT_STRING_EQUAL(new_value[0], "1");

        (void)sem_post(&f_dm_response_sem);
    }

    variable_name = variable_name;
    new_value = new_value;

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
    return status;
}

/** @brief Callback for SSM to notify a registered device manager client of the state
    of a particular device, indicating whether it is ready for use or not.

    @param[in] device Handle of the device whose status has changed.
    @param[in] is_ready Boolean indicator of whether the device is available for use (true) or not (false).

    @return Return values will be checked with the SYSTEM_STATUS_IS_OK macro.

*/
SYSTEM_STATUS SSM_UPNP_TEST_DM_DeviceReady_cb(SSM_UPNP_DM_DEVICE_HANDLE device, bool is_ready)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_DM_DeviceReady_cb");

    CU_ASSERT_EQUAL(f_dm_device_handle, device);

    (void)sem_post(&f_dm_response_sem);

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
    return status;
}

void SSM_UPNP_TEST_DM_Interface(void)
{
    SYSTEM_STATUS status;
    SSM_UPNP_ServiceHdl service_handle;
    SSM_UPNP_ServiceHdl sampleservice2_handle;
    char service_file_name[] = "sampleservice.xml";
    uint32_t mem_left_1 ;
    SSM_UPNP_DM_METHODS methods = {SSM_UPNP_TEST_DM_NotifyDevice_cb,
                                   SSM_UPNP_TEST_DM_NotifyService_cb,
                                   SSM_UPNP_TEST_DM_ActionResponse_cb,
                                   SSM_UPNP_TEST_DM_RemoveDevice_cb,
                                   SSM_UPNP_TEST_DM_NotifyStateVariable_cb,
                                   SSM_UPNP_TEST_DM_DeviceReady_cb
                                  };
    const char *state_variable_name[SSM_UPNP_TEST_STATE_VAR_MAX] = {(const char *)"Power", NULL};
    const char *state_variable_value[SSM_UPNP_TEST_STATE_VAR_MAX] = {(const char *)"1", NULL};
    SYSTEMUTIL_XML_Document_t action_request;
    uint8_t *p;
    SYSTEMUTIL_XML_Element_t child_element;
    char action_name_node[SSM_UPNP_TEST_DEVICE_ACTION_NAME_MAXLEN+2U];
    char serviceType[SSM_UPNP_TEST_SERVICE_TYPE_SIZE];

    SSM_UPNP_TEST_DBG_FN_ENTRY("SSM_UPNP_TEST_DM_Interface");

    g_client_device_test = true;
    (void)sem_init(&g_client_action_sem, (int32_t)0, 0U);
    (void)sem_init(&f_dm_response_sem, 0, 0U);
    (void)sem_init(&g_upnp_start_sem, 0, 0U);
    (void)sem_init(&g_upnp_enable_sem, 0, 0U);

    SSM_UPNP_TEST_DBG_INFO(("Check API failures"));
    /* Check error responses when interface not initialised. */
    CU_ASSERT_EQUAL(SSM_UPNP_STATUS_ERROR, SSM_UPNP_DM_Register(&methods, SSM_UPNP_DM_TYPE_LOCAL_MEDIA_SERVER, &f_dm_handle));
    CU_ASSERT_EQUAL(SSM_UPNP_STATUS_ERROR, SSM_UPNP_DM_Register(&methods, SSM_UPNP_DM_TYPE_LOCAL_MEDIA_RENDERER, &f_dm_handle));
    CU_ASSERT_EQUAL(SSM_UPNP_STATUS_ERROR, SSM_UPNP_DM_RegisterEx(&methods, SSM_UPNP_DEVICETYPE_xNDS_PRODUCT_MEDIA_SERVER, &f_dm_handle));
    CU_ASSERT_EQUAL(SSM_UPNP_STATUS_ERROR, SSM_UPNP_DM_Unregister(f_dm_handle));
    CU_ASSERT_EQUAL(SSM_UPNP_STATUS_ERROR, SSM_UPNP_DM_InvokeAction(f_dm_handle, 0U, "dummy_service", "dummy_action", NULL, 0U));

    /* Now start UPNP up and check that we are notified of the expected device and services. */
    status = SSM_UPNP_Init();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_DBG_INFO(("Initialise DM API and register client"));
    /* Initialise the interface */
    CU_ASSERT_EQUAL(SSM_UPNP_STATUS_OK, SSM_UPNP_DM_Init());

    /* Do it again just to be sure */
    CU_ASSERT_EQUAL(SSM_UPNP_STATUS_OK, SSM_UPNP_DM_Init());

    /* Register a DM */
    CU_ASSERT_EQUAL(SSM_UPNP_STATUS_OK, SSM_UPNP_DM_RegisterEx(&methods, SSM_UPNP_DEVICETYPE_xNDS_PRODUCT_MEDIA_SERVER, &f_dm_handle));

    mem_left_1 = SSM_UPNP_TEST_GetUpnPMemorySize();
    SSM_UPNP_TEST_DBG_INFO(("mem_left_1:%d", mem_left_1));

    /*Set network address for UPNP interface*/
    status = SSM_UPNP_SetNetworkAddress(g_SSM_UPNP_TEST_ip);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Set MAC address*/
    status = SSM_UPNP_SetMacAddress(g_ssm_test_mac_address);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_RootDevice_SetProperty();

    SSM_UPNP_TEST_DBG_INFO(("Create device and service..."));

    /*Create an UPNP device*/
    status = SSM_UPNP_Device_Create(&g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Create a sample service on the sample UPNP device*/
    status = SSM_UPNP_Device_CreateService(g_SSM_UPNP_TEST_dev_handle,
                                           "scm_cds.xml",
                                           "sampleservice1",
                                           1U,
                                           &service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_DBG_INFO(("Create second service, sampleservice2"));

    status = SSM_UPNP_Device_CreateServiceEx(g_SSM_UPNP_TEST_dev_handle,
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

    SSM_UPNP_TEST_DBG_INFO(("Start UPnP stack..."));

    status = SSM_UPNP_Start();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_START_UPNP);

    SSM_UPNP_TEST_DBG_INFO(("SPM enables device and client..."));

    status = SSM_UPNP_Enable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_ENABLE_UPNP);
    sleep(1);
    SSM_UPNP_TEST_DBG_INFO(("SCM enables device"));

    status = SSM_UPNP_Device_Enable(g_SSM_UPNP_TEST_dev_handle, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /* Here we wait for a semaphore post to tell us that we have received the expected
    device and service callbacks. */
    (void)sem_wait(&f_dm_response_sem);
    if (SYSTEMUTIL_XML_Document_createDocument(&action_request, g_SSM_UPNP_TEST_ctx) == SYSTEMUTIL_STATUS_OK)
    {
        (void)snprintf(action_name_node, SSM_UPNP_TEST_DEVICE_ACTION_NAME_MAXLEN+2U, "u:PowerOn");
        (void)snprintf(serviceType, SSM_UPNP_TEST_SERVICE_TYPE_SIZE, "urn:schemas-upnp-org:service:sampleservice2:1");
        if (SSM_UPNP_TEST_XML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) action_request,
                                                 &child_element,
                                                 (const uint8_t *)action_name_node,
                                                 "http://www.w3.org/2000/xmlns/",
                                                 (const uint8_t *)"xmlns:u",
                                                 (const uint8_t *)serviceType) == SSM_UPNP_STATUS_OK)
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
    f_dm_user_tag = 0xFEEDBEEF;
    f_dm_action_success = true;

    status = SSM_UPNP_DM_InvokeAction(f_dm_handle,
                                      f_dm_device_handle,
                                      g_SSM_UPNP_TEST_service_id[1],
                                      "PowerOn",
                                      action_request,
                                      f_dm_user_tag);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    (void)sem_wait(&f_dm_response_sem);

    if (SYSTEMUTIL_XML_Document_createDocument(&action_request, g_SSM_UPNP_TEST_ctx) == SYSTEMUTIL_STATUS_OK)
    {
        (void)snprintf(action_name_node, SSM_UPNP_TEST_DEVICE_ACTION_NAME_MAXLEN+2U, "u:PowerOn");
        (void)snprintf(serviceType, SSM_UPNP_TEST_SERVICE_TYPE_SIZE, "urn:schemas-upnp-org:service:sampleservice2:1");
        if (SSM_UPNP_TEST_XML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) action_request,
                                                 &child_element,
                                                 (const uint8_t *)action_name_node,
                                                 "http://www.w3.org/2000/xmlns/",
                                                 (const uint8_t *)"xmlns:u",
                                                 (const uint8_t *)serviceType) == SSM_UPNP_STATUS_OK)
        {
            p = SYSTEMUTIL_XML_DocumenttoString(action_request, g_SSM_UPNP_TEST_ctx);
            if (p != NULL)
            {
                printf("action request xml is %s\n", p);
                SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);
                p = NULL;
            }
        }
    }

    p = SYSTEMUTIL_XML_DocumenttoString(action_request, g_SSM_UPNP_TEST_ctx);
    if (p != NULL)
    {
        printf("action_request been created is %s\n", p);
        SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_TEST_ctx);
        p = NULL;
    }
    /* Update a state variable and check that the DM is notified. */
    f_dm_state_var_update = true;
    (void)SSM_UPNP_Device_Service_SetStateVariablesFromStrings(sampleservice2_handle,
                                                               1U,
                                                               (const char **)state_variable_name,
                                                               (const char **)state_variable_value);
    (void)sem_wait(&f_dm_response_sem);
    f_dm_state_var_update = false;

    /* Now try calling an action - expect failure. */
    f_dm_user_tag = 0xDEADDEAD;
    f_dm_action_success = false;
    status = SSM_UPNP_DM_InvokeAction(f_dm_handle,
                                      f_dm_device_handle,
                                      g_SSM_UPNP_TEST_service_id[1],
                                      "NotAnAction",
                                      action_request,
                                      f_dm_user_tag);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    (void)sem_wait(&f_dm_response_sem);

    /* Disable the device - expect notification. */
    SSM_UPNP_TEST_DBG_INFO(("Disable device"));
    status = SSM_UPNP_Device_Disable(g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    (void)sem_wait(&f_dm_response_sem);
    (void)sem_wait(&f_dm_response_sem);

    /* Re-enable - expect notification. */
    SSM_UPNP_TEST_DBG_INFO(("Re-enable device"));
    status = SSM_UPNP_Device_Enable(g_SSM_UPNP_TEST_dev_handle, g_test_adv_expire);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    (void)sem_wait(&f_dm_response_sem);

    /* Remove device - expect notification. */
    status = SSM_UPNP_Disable();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(TEST_DISABLE_UPNP);
    (void)sem_wait(&f_dm_response_sem);
    (void)sem_wait(&f_dm_response_sem);

    status = SSM_UPNP_Device_Disable(g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /*Destroy service*/
    status = SSM_UPNP_Device_DestroyService(service_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_DestroyService(sampleservice2_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    status = SSM_UPNP_Device_Destroy(g_SSM_UPNP_TEST_dev_handle);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    /* Unregister the DM. */
    CU_ASSERT_EQUAL(SSM_UPNP_STATUS_OK, SSM_UPNP_DM_Unregister(f_dm_handle));

    /* Term the interface. */
    CU_ASSERT_EQUAL(SSM_UPNP_STATUS_OK, SSM_UPNP_DM_Term());

    /* Do it again. */
    CU_ASSERT_EQUAL(SSM_UPNP_STATUS_OK, SSM_UPNP_DM_Term());

    /* Expect a failure third time round. */
    CU_ASSERT_EQUAL(SSM_UPNP_STATUS_ERROR, SSM_UPNP_DM_Term());

    SSM_UPNP_TEST_DBG_INFO(("Stop UPNP"));
    status = SSM_UPNP_Stop();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    SSM_UPNP_TEST_upnp_start_WaitingSemaphore(TEST_STOP_UPNP);

    status = SSM_UPNP_Term();
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);

    SSM_UPNP_TEST_Data_CleanUp();

    (void)sem_destroy(&g_client_action_sem);
    (void)sem_destroy(&f_dm_response_sem);
    (void)sem_destroy(&g_upnp_start_sem);
    (void)sem_destroy(&g_upnp_enable_sem);

    SSM_UPNP_TEST_DBG_FN_EXIT(status);
}

/* tests for the Base URL extraction */
/* tests for URL creation */
void SSM_UPNP_TEST_URLCreation(void)
{

    char buffer[1024]="";
    SYSTEM_STATUS status;

    /* base url extraction */
    SSM_UPNP_StringCopy(buffer, "", 4);
    status = SSM_UPNP_PRIV_ClientBaseURLGet("http://192.168.0.1:8080/desc.xml",buffer);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_STRING_EQUAL(buffer, "http://192.168.0.1:8080/");

    SSM_UPNP_StringCopy(buffer, "", 4);
    status = SSM_UPNP_PRIV_ClientBaseURLGet("http://192.168.0.1:8080/bla/desc.xml",buffer);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_STRING_EQUAL(buffer, "http://192.168.0.1:8080/bla/");

    SSM_UPNP_StringCopy(buffer, "", 4);
    status = SSM_UPNP_PRIV_ClientBaseURLGet("http://192.168.0.1:8080",buffer);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_STRING_EQUAL(buffer, "http://192.168.0.1:8080/");

    SSM_UPNP_StringCopy(buffer, "", 4);
    status = SSM_UPNP_PRIV_ClientBaseURLGet("http://192.168.0.1/bla",buffer);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_STRING_EQUAL(buffer, "http://192.168.0.1/");

    SSM_UPNP_StringCopy(buffer, "", 4);
    status = SSM_UPNP_PRIV_ClientBaseURLGet("http://192.168.0.1/bla/bla.xml",buffer);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_STRING_EQUAL(buffer, "http://192.168.0.1/bla/");

    SSM_UPNP_StringCopy(buffer, "", 4);
    status = SSM_UPNP_PRIV_ClientBaseURLGet("http://[FEDC:BA98:7654:3210:FEDC:BA98:7654:3210]:80/index.html",buffer);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_STRING_EQUAL(buffer, "http://[FEDC:BA98:7654:3210:FEDC:BA98:7654:3210]:80/");

    SSM_UPNP_StringCopy(buffer, "", 4);
    status = SSM_UPNP_PRIV_ClientBaseURLGet("http://[::FFFF:129.144.52.38]:80",buffer);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_STRING_EQUAL(buffer, "http://[::FFFF:129.144.52.38]:80/");

    SSM_UPNP_StringCopy(buffer, "", 4);
    status = SSM_UPNP_PRIV_ClientBaseURLGet("http://[::FFFF:129.144.52.38]",buffer);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_STRING_EQUAL(buffer, "http://[::FFFF:129.144.52.38]/");

    /* build url test cases */
    /* relative base url support, relative url */
    SSM_UPNP_StringCopy(buffer, "", 4);
    status = SSM_UPNP_PRIV_ClientURLBuilt(1, "/blahblah.xml","http://192.168.0.1:8080/xxx",buffer,1024);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_STRING_EQUAL(buffer, "http://192.168.0.1:8080/blahblah.xml");

    SSM_UPNP_StringCopy(buffer, "", 4);
    status = SSM_UPNP_PRIV_ClientURLBuilt(1, "/blahblah.xml","http://192.168.0.1:8080/xxx/",buffer,1024);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_STRING_EQUAL(buffer, "http://192.168.0.1:8080/blahblah.xml");

    SSM_UPNP_StringCopy(buffer, "", 4);
    status = SSM_UPNP_PRIV_ClientURLBuilt(1, "/blahblah.xml","http://192.168.0.1:8080/",buffer,1024);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_STRING_EQUAL(buffer, "http://192.168.0.1:8080/blahblah.xml");

    SSM_UPNP_StringCopy(buffer, "", 4);
    status = SSM_UPNP_PRIV_ClientURLBuilt(1, "/blahblah.xml","http://192.168.0.1:8080",buffer,1024);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_STRING_EQUAL(buffer, "http://192.168.0.1:8080/blahblah.xml");

    /* relative base url support, abs url support */
    SSM_UPNP_StringCopy(buffer, "", 4);
    status = SSM_UPNP_PRIV_ClientURLBuilt(1, "blahblah.xml","http://192.168.0.1:8080/xxx",buffer,1024);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_STRING_EQUAL(buffer, "http://192.168.0.1:8080/xxx/blahblah.xml");

    SSM_UPNP_StringCopy(buffer, "", 4);
    status = SSM_UPNP_PRIV_ClientURLBuilt(1, "blahblah.xml","http://192.168.0.1:8080/xxx/",buffer,1024);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_STRING_EQUAL(buffer, "http://192.168.0.1:8080/xxx/blahblah.xml");

    SSM_UPNP_StringCopy(buffer, "", 4);
    status = SSM_UPNP_PRIV_ClientURLBuilt(1, "blahblah.xml","http://192.168.0.1:8080/",buffer,1024);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_STRING_EQUAL(buffer, "http://192.168.0.1:8080/blahblah.xml");

    SSM_UPNP_StringCopy(buffer, "", 4);
    status = SSM_UPNP_PRIV_ClientURLBuilt(1, "blahblah.xml","http://192.168.0.1:8080",buffer,1024);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_STRING_EQUAL(buffer, "http://192.168.0.1:8080/blahblah.xml");

    /* absolute base URL support */
    SSM_UPNP_StringCopy(buffer, "", 4);
    status = SSM_UPNP_PRIV_ClientURLBuilt(0, "http://192.168.0.1:8080/blahblah.xml","http://192.168.0.1:8080/",buffer,1024);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_STRING_EQUAL(buffer, "http://192.168.0.1:8080/blahblah.xml");

    SSM_UPNP_StringCopy(buffer, "", 4);
    status = SSM_UPNP_PRIV_ClientURLBuilt(0, "blahblah.xml","http://192.168.0.1:8080/",buffer,1024);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_OK);
    CU_ASSERT_STRING_EQUAL(buffer, "http://192.168.0.1:8080/blahblah.xml");

    SSM_UPNP_StringCopy(buffer, "", 4);
    status = SSM_UPNP_PRIV_ClientURLBuilt(1, "http://192.168.0.1:8080/blablah.xml","http://192.168.0.1:8080/",buffer,1024);
    CU_ASSERT_EQUAL(status, SSM_UPNP_STATUS_ERROR);

}

/* test internal functions */
void SSM_UPNP_TEST_Coverage(void)
{
    char buf[4] = "";
    SYSTEMUTIL_XML_Document_t xml_doc;

    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_Coverage"));

    SYSTEMUTIL_XML_Init();
    SYSTEMUTIL_XML_Document_createDocument(&xml_doc, g_SSM_UPNP_TEST_ctx);

    SSM_UPNP_TEST_DBG_INFO(("g_SSM_UPNP_TEST_ctx = %d", g_SSM_UPNP_TEST_ctx));

    /* string functions */
    SSM_UPNP_StringCat(buf, "Hello World", 4);

    SSM_UPNP_TEST_URLCreation();

    /* error conversions */
    CU_ASSERT_EQUAL(SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(UPNP_E_SUCCESS), SYSTEM_EXCEPTION_TYPE_UNDEF);
    CU_ASSERT_EQUAL(SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(UPNP_E_INVALID_DESC), SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_DESC);
    CU_ASSERT_EQUAL(SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(UPNP_E_INVALID_URL), SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_URL);
    CU_ASSERT_EQUAL(SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(UPNP_E_INVALID_SID), SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_SID);
    CU_ASSERT_EQUAL(SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(UPNP_E_INVALID_DEVICE), SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_DEVICE);
    CU_ASSERT_EQUAL(SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(UPNP_E_INVALID_SERVICE), SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_SERVICE);
    CU_ASSERT_EQUAL(SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(UPNP_E_BAD_RESPONSE), SYSTEM_EXCEPTION_TYPE_UPNP_BAD_RESPONSE);
    CU_ASSERT_EQUAL(SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(UPNP_E_BAD_HTTPMSG), SYSTEM_EXCEPTION_TYPE_UPNP_BAD_HTTPMSG);
    CU_ASSERT_EQUAL(SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(UPNP_E_INVALID_INTERFACE), SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_INTERFACE);
    CU_ASSERT_EQUAL(SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(UPNP_E_NETWORK_ERROR), SYSTEM_EXCEPTION_TYPE_UPNP_NETWORK_ERROR);
    CU_ASSERT_EQUAL(SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(UPNP_E_TIMEDOUT), SYSTEM_EXCEPTION_TYPE_UPNP_TIMEDOUT);
    CU_ASSERT_EQUAL(SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(UPNP_E_CANCELED), SYSTEM_EXCEPTION_TYPE_UPNP_CANCELED);
    CU_ASSERT_EQUAL(SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(UPNP_E_EVENT_PROTOCOL), SYSTEM_EXCEPTION_TYPE_UPNP_EVENT_PROTOCOL);
    CU_ASSERT_EQUAL(SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(UPNP_E_SUBSCRIBE_UNACCEPTED), SYSTEM_EXCEPTION_TYPE_UPNP_SUBSCRIBE_UNACCEPTED);
    CU_ASSERT_EQUAL(SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(UPNP_E_UNSUBSCRIBE_UNACCEPTED), SYSTEM_EXCEPTION_TYPE_UPNP_UNSUBSCRIBE_UNACCEPTED);
    CU_ASSERT_EQUAL(SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(UPNP_E_NOTIFY_UNACCEPTED), SYSTEM_EXCEPTION_TYPE_UPNP_NOTIFY_UNACCEPTED);
    CU_ASSERT_EQUAL(SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(UPNP_SOAP_E_INVALID_ACTION), SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_401_INVALID_ACTION);
    CU_ASSERT_EQUAL(SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(UPNP_SOAP_E_INVALID_ARGS), SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_402_INVALID_ARGS);
    CU_ASSERT_EQUAL(SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(UPNP_SOAP_E_OUT_OF_SYNC), SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_403_OUT_OF_SYNC);
    CU_ASSERT_EQUAL(SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(UPNP_SOAP_E_INVALID_VAR), SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_404_INVALID_VAR);
    CU_ASSERT_EQUAL(SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(UPNP_SOAP_E_ACTION_FAILED), SYSTEM_EXCEPTION_TYPE_UPNP_SOAP_501_ACTION_FAILED);
    CU_ASSERT_EQUAL(SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(0xFFFFFFFF), SYSTEM_EXCEPTION_TYPE_UPNP_INTERNAL_ERROR);

    CU_ASSERT_EQUAL(SSM_UPNP_XML_SystemUtil_PrintMsg("Test"), 0);
    CU_ASSERT_EQUAL(SSM_UPNP_XML_SystemUtil_PrintError("Test"), 0);

    CU_ASSERT_EQUAL(SSM_UPNP_DOWNLOAD_SystemUtil_PrintMsg("Test"), 0);
    CU_ASSERT_EQUAL(SSM_UPNP_DOWNLOAD_SystemUtil_PrintError("Test"), 0);

    CU_ASSERT_EQUAL(SSM_UPNP_SystemUtil_PrintMsg("Test"), 0);
    CU_ASSERT_EQUAL(SSM_UPNP_SystemUtil_PrintError("Test"), 0);

    CU_ASSERT_EQUAL(SSM_UPNP_PTHREAD_SystemUtil_PrintMsg("Test"), 0);
    CU_ASSERT_EQUAL(SSM_UPNP_PTHREAD_SystemUtil_PrintError("Test"), 0);

    CU_ASSERT_EQUAL(SSM_UPNP_XML_AppendChildElementAndText(SSM_SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, "", (uint8_t*)""), SSM_UPNP_STATUS_ERROR);
    CU_ASSERT_EQUAL(SSM_UPNP_XML_AppendChildElementAndText((SYSTEMUTIL_XML_Node_t)xml_doc, "Test", NULL), SSM_UPNP_STATUS_ERROR);
    CU_ASSERT_EQUAL(SSM_UPNP_XML_AppendNewChildElementNS(SSM_SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, NULL, (uint8_t*)"", "", (uint8_t*)"", (uint8_t*)""), SSM_UPNP_STATUS_ERROR);
    CU_ASSERT_EQUAL(SSM_UPNP_XML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t)xml_doc, NULL, (uint8_t*)"Test", NULL, NULL, NULL), SSM_UPNP_STATUS_ERROR);
    CU_ASSERT_EQUAL(SSM_UPNP_XML_AppendNewChildElementNSWithText(SSM_SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, (uint8_t*)"", "", (uint8_t*)"", (uint8_t*)"", (uint8_t*)""), SSM_UPNP_STATUS_ERROR);
    CU_ASSERT_EQUAL(SSM_UPNP_XML_AppendNewChildElementNSWithText((SYSTEMUTIL_XML_Node_t)xml_doc, (uint8_t*)"Test", NULL, NULL, NULL, NULL), SSM_UPNP_STATUS_ERROR);
    CU_ASSERT_EQUAL(SSM_UPNP_XML_AppendNewChildElementNSWithText((SYSTEMUTIL_XML_Node_t)xml_doc, (uint8_t*)"Test", "test_ns", (uint8_t*)"test", (uint8_t*)"test", NULL), SSM_UPNP_STATUS_ERROR);

    CU_ASSERT_EQUAL(SSM_UPNP_Client_AddMonitorServices(0U, NULL, NULL, 0U, NULL, false, 0U, false), SSM_UPNP_STATUS_ERROR);

    SYSTEMUTIL_XML_Document_free(xml_doc);
    SYSTEMUTIL_XML_Term();

    SSM_UPNP_TEST_DBG_FN_EXIT(0);
}

/* Function to ensure that ByeBye/Advertise have posted */
void SSM_UPNP_TEST_wait_expected_event_count(void)
{
    SSM_UPNP_TEST_DBG_FN_ENTRY(("SSM_UPNP_TEST_expected_event_count"));
    SSM_UPNP_TEST_DBG_INFO(("Waiting for %d events", f_SSM_UPNP_TEST_expected_event_count));

    /* The number of posts should match the number of expected events */
    while(f_SSM_UPNP_TEST_expected_event_count > 0)
    {
        SSM_UPNP_TEST_DBG_INFO(("Still Waiting for %d events", f_SSM_UPNP_TEST_expected_event_count));
        /* Perform the expected number of waits */
        (void)sem_wait(&g_SSM_UPNP_test_event_alive_bye_bye_sem);

        f_SSM_UPNP_TEST_expected_event_count--;
    }

    SSM_UPNP_TEST_DBG_FN_EXIT(0U);
}

