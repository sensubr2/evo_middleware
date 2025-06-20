
/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Application Manager
*  Task/Module Name    :
*  File Name           :  appmgr.c
*  Author              :  James Wilson
*  Originated          :
*
*  Description         :  Generic interface between the NDS iPG/iADK applications
*                         and interactive application engines. Note the terms:
*                         'Application' : Content that is to be executed on the STB (e.g. Java)
*                         'Engine' : The software that executes the application (e.g. JVM)
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.45  $$Author:   amits  $$Date:   Feb 06 2007 16:26:10  $
*
******************************************************************************/
#ifdef FEATURE_MULTI_PROC_SYSTEM
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <stdint.h>
#endif

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "appmgrevent.h"
#include "apiofs.h"
#include "apiinit.h"
#include "api_ieng.h"
#include "apiscrmn.h"
#include "apigui32.h"
#ifdef FEATURE_HID_SUPPORT
#include "apidev.h"
#endif /* FEATURE_HID_SUPPORT */
#include "davinciapi_type.h"
#include "api_dvci.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>
/* For prototype of debugmessage() */
#include "applog.h"
#ifdef FAETURE_CLEAR_VIEW_MODE_WEBKIT
#include "apicagen.h"
#endif
#ifdef FEATURE_MULTI_PROC_SYSTEM
#include "tv_core.h"
#include "appbase.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#include "appmgr_rpc.h"
#include "systemutil_common.h"
#include "systemconfig_common.h"
#include "process.h"
#include "dv_multiclient_services.h"
#endif

#include "systemstring.h"
#include "systemutil_handle.h"
#include "appmgr_mutex.h"
#ifdef FEATURE_APPSTORE
#if (defined (FEATURE_NGBH_SUPPORT) || defined(FEATURE_CMAF))
#include "string.h"
#include "type.h"
#include "apitype.h"
#include "api_ieng.h"
#include "apiofs.h"
#include "datasource.h"
#include "appcatalog.h"
#include "downloadmanager.h"

#endif
#endif

#include "applist.h"
#include "appmgr_client_internal.h"
#include "appmgrintent.h"

#ifdef ENABLED_WATER_MARKING_SUPPORT
#include "system_common.h"
#include "wm_api.h"
#endif /* ENABLED_WATER_MARKING_SUPPORT */

#if (defined (FEATURE_CMAF) && defined (FEATURE_GENIE_SUPPORT))
#include "apievent.h"
#include "apioig.h"
#include "apierror.h"
#include "apiprov.h"
#include "appip.h"
#include "systemtime.h"
/* object tag associated with trigger http request on every webkit start */
OBJ_TAG f_file_object_tag = 0;

static void ConvertIPv4AddrToByteArray(_in_ ULONG address, _out_ UBYTE* byte_array);
static void ConvertIPv4AddrToString(_in_ UBYTE *ip_addr, _out_ UBYTE *ip_str);
static void SendJavaToHTMLTransitionTrigger(void);
#endif /*FEATURE_GENIE_SUPPORT*/


#if (defined _DEBUG  || defined WIN32)
    #define APPMGR_DBG(params)  APPMGR_APPMGR_DBG(params)
#else
    #define APPMGR_DBG(params)
#endif

#ifdef FEATURE_APPSTORE
#ifdef FEATURE_NGBH_SUPPORT
#define APPID_DEFAULT_PAGE 0xFFFF
#define APPID_DEFAULT_EPG 0x0
/*wx test purpose for boot up scenario, will remove when appstore is ready*/
ApplicationInfo TestStructure[10] = {{0}};
ULONG App_num = 0;

static BOOLEAN fBootstate= FALSE;
static ApplicationInfo *f_epgAppInfo = NULL;
static BOOLEAN IsBootSequenceOver();
static void SetBootSequenceState(BOOLEAN value);
static void APPMGRSetEPGApplicationInfo();
static ApplicationInfo *APPMGRGetEPGApplicationInfo();
void PushApplicationTostack(void);
STATUS GetTeststure(void);

#endif
#endif

#ifdef FEATURE_MULTI_PROC_SYSTEM
/* Graphics client handle used to pass as start param for the engine start callback */
static LONG f_gfx_client_handle = INVALID_GFX_HANDLE;

#ifdef FEATURE_CMAF
/* This char array is used to store the latest application url that is launched.
 * This is required to workaround an issue which STARTUP process is having with
 * respect to Stoping the Engine.
 */
#ifdef ENABLE_DIAL_SERVER
    static UBYTE f_latest_launch_url[5120] = {'\0'};   /* URL through DIAL-Launch can be upto 5K Bytes */
    static UBYTE f_app_suspended_url[5120] = {'\0'};   /* URL through DIAL-Launch can be upto 5K Bytes */
#else
    static UBYTE f_latest_launch_url[1024] = {'\0'};
    static UBYTE f_app_suspended_url[1024] = {'\0'};   /* URL through DIAL-Launch can be upto 5K Bytes */
#endif
#endif /* FEATURE_CMAF */

#endif

static APPMGR_GFX_PLANE_VISIBILITY_CHANGE_CALLBACK_FUNC f_visibility_change_callback_fn = NULL;

#ifdef FEATURE_CMAF
static ApplicationInfo f_epg_appinfo = {0};

static APPMGR_ConfigureKeysRequestListener f_configure_keys_listener = NULL;

static STATUS AppMgr_Install_App_Server_AppCatalogPageEventHandler(ULONG event, void* payload);
static STATUS AppMgr_Install_App_Server_DownloadManagerEventHandler(ULONG event, void* payload);
static BOOLEAN isVersionIdentical(ApplicationInfo *listAppInfo, ApplicationInfo *payloadAppInfo);
static STATUS AppMgr_Internal_App_Server_catalogCacheEventHandler(ULONG event, void* payload);
static STATUS AppMgr_Internal_AddAppToList(ApplicationInfo *appInfo, ApplicationInfo **addedAppInfo, ULONG *appHandle);
static STATUS AppMgrcomponent_DownloadManagerEventHandler(ULONG event, void* payload);
static STATUS AppMgr_HandleEPGManifest(void);
static int32_t AppMgr_FindAppUsingLaunchURL( const void *data, const void *key );
static int32_t AppMgr_FindEpgApp( const void *listitem, const void *appinfo );
#ifdef FEATURE_OVERLAY_APP
static void AppMgr_UpdateAppInfoUsingLaunchURL(APPMGR_CB_OVERLAY_PROPERTIES* overlay_properties);
static void AppMgr_HandleManifestFileURL(APPMGR_CB_OVERLAY_PROPERTIES* overlay_properties);
static STATUS AppMgr_ExtractAppInfoFromManifestFileURL(_in_ APPMGR_CB_OVERLAY_PROPERTIES* overlay_properties, _out_ ULONG *app_id, _out_ ULONG *org_id);
#endif /*FEATURE_OVERLAY_APP*/

#endif

/*wx test purpose for boot up scenario, will remove when appstore is ready*/
/* Maximum depth of application stack. TODO - make dynamic */
#define MAX_APPLICATION_STACK_DEPTH (10)

#define TOS (-1)

#ifdef MHDK_STBS
/* stores URL on iApp lanch from STBS UI */
extern UBYTE *g_itv_start_url;
#define MIN_URL_LEN (4)
#endif
#ifdef WIN32
extern APPMGR_ENGINE_TYPE Sim_GetPreferredEngine(APPMGR_CONTENT_TYPE contentType,APPMGR_ENGINE_TYPE engineType);
#endif

typedef struct {
    BOOLEAN                         used;
    APPMGR_CONTENT_TYPE             contentType;
    APPMGR_VERSION_CALLBACK         version;
    APPMGR_STATE_CALLBACK           state;
    APPMGR_START_CALLBACK           start;
    APPMGR_HIDE_CALLBACK            hide;
    APPMGR_REDRAW_CALLBACK          redraw;
    APPMGR_HANDLE_TRIGGER_CALLBACK  handleTrigger;
    APPMGR_HANDLE_ERROR_CODE_CALLBACK errorCode;
    APPMGR_ENGINE_TYPE             engineType;
    APPMGR_HANDLE_LOW_MEMORY_CALLBACK    lowMemoryHandler;
    APPMGR_MESSAGE_RECEIVED_CALLBACK messageReceived;
    APPMGR_SHOWVIEW_CALLBACK         showView;
    APPMGR_HIDEVIEW_CALLBACK         hideView;
} ENGINE;

typedef struct {
    const int errorNumber;
    const char *msg;
} ERROR_CODE_MAP;

typedef struct {
    void* fg_plane_id;
    void* bg_plane_id;
    TAG fg_area;
    TAG bg_area;
}APPMGR_OSD_INFO;

/* The type of bootjava "A_"pplication currently running */
typedef enum
{
    A_NONE  = 0,
    A_EPG   = 1,
    A_ITV   = 2
} APPLICATION_TYPE;

#ifdef FEATURE_OVERLAY_APP
typedef struct _APPMGR_OVERLAY_APPLICATION
{
    BOOLEAN                                 externalEngine;
    APPMGR_APP_STATE                        state;
    APPMGR_APP_STATE                        prev_state;
    BOOLEAN                                 overlay_start_focus_state;
    APPMGR_OVERLAY_PROPERTIES               property;
    union
    {
        APP_TAG                                 overlay_app_tag;
        APPTAG                                  overlay_app_handle;
    }tag;
    UBYTE*                                  url;
    void*                                     overlay_fg_plane;
    void*                                   overlay_bg_plane;
    TAG                                     overlay_fg_area;
    TAG                                     overlay_bg_area;
    APPMGR_APPLICATION_HANDLE              app_handle;
    LONG                                    gfx_clnt_hndl;/*MPF support*/
} APPMGR_OVERLAY_APPLICATION;

#define OVERLAY_ONSCREEN_PLANENAME "VIRTUAL_ONSCREEN"
#define OVERLAY_OFFSCREEN_PLANENAME "VIRTUAL_OFFSCREEN"

#define OVERLAY_ONSCREEN_ZORDER 2 /* z order just needs to be a positive int */
#define OVERLAY_OFFSCREEN_ZORDER 1 /* z order just needs to be a positive int */

#endif /* FEATURE_OVERLAY_APP */

static APPMGR_OSD_INFO  appmgr_osd_info = {0};
#ifdef FEATURE_ANIMAGIK
STATUS APPMGRCreateAnimatedLoadingIcon(void);
STATUS APPMGRDestroyAnimatedLoadingIcon(void);
extern STATUS APPMGRAnimationOFSHandler(ULONG event, void *payload);
#endif

/* App Manager wide static variables */
static APP_TAG curAppTag = INVALID_APP_TAG;

static ENGINE registeredEngines[MAX_REGISTERED_ENGINES] = {{FALSE}, {FALSE}};

static APP_STACK_ENTRY appStack[MAX_APPLICATION_STACK_DEPTH];

static SHORT   fAppStackLevel=TOS;

static BOOLEAN  fHidingAll = FALSE;

static BOOLEAN  fClearAppStack = FALSE;

static BOOLEAN fProtectStillPlane;

static BOOLEAN fVideoShown;

static APPMGR_EXIT_CALLBACK fIPGExitCallback = NULL;
#ifdef FEATURE_MULTI_PROC_SYSTEM
static APPMGR_EXIT_CALLBACK fIPGExitCompletedCallback = NULL;
static BOOLEAN fIsApplicationProcessInitiatedOnBootUp = FALSE;
static APPTAG fApplicationTag = NULL;
STATUS AppMgr_ClientCreated_Handler(APPTAG client_tag);
static ULONG rpc_timer_id = 0xFFFFFFFF;

static BOOLEAN fAppfinished = FALSE;
static UBYTE* previousURL = NULL;

typedef struct _APPMGR_DELAYED_BOOTUP_DATA_
{
    UBYTE   appType;
    UBYTE   engineType;
}APPMGR_DELAYED_BOOTUP_DATA;

static COMP_HANDLER_NODE* f_CompHandlrList = NULL;

/* This is just to hold the EPG url, so that when we pass the
 *  application type to Browser, we can determine whether
 * its ITV or EPG application.
 */
static UBYTE * fEpgUrl;

#endif

static APPMGR_APPLICATION_LAUNCH_INFO f_application_launch_info = {NULL, 0,NULL,APPMGR_CONTENT_TYPE_UNKNOWN,0};

static STATUS GetOSDTags(APP_TAG appTag);

static STATUS DestroyPlanes(void);


#ifdef FEATURE_OVERLAY_APP

/* Used to store the new requested URL which is used for pending launch */
static APPMGR_CB_OVERLAY_PROPERTIES f_new_req_overlay_properties = {0};



/*!<  Application information of the master/default application running */
static APPMGR_APPLICATION_INFO f_default_application = {{0}, 0};

static APPENG_STATE_CHANGE_HANDLER f_notify_app_state_handler[MAX_REGISTERED_ENGINES] = {NULL};

/*!<  @brief Stores the active applications communication message information
The receiving application/application Engine should destroy the message after usage.
*/
static APPMGR_APP_MESSAGE_DATA f_app_message_data[MAX_ALLOWED_MESSAGE_COMMUNICATION] ;

/*!<  Stores the application message notify handler for Engines. */
static APPENG_MESSAGE_NOTIFY_HANDLER f_app_message_notify_handler[MAX_REGISTERED_ENGINES] = {NULL};

static APPMGR_OVERLAY_APPLICATION           f_overlay_app = {0};

static APPMGR_PROPERTY_CHANGE_HANDLER f_notify_app_property_handler[MAX_REGISTERED_ENGINES] = {NULL};

#endif /* FEATURE_OVERLAY_APP */

/* App Manager wide globals variables */
UBYTE       g_appmgr_comp_id = 0;
TAG gOSDFgArea = 0;
TAG gOSDBgArea = 0;

/* These variable is declared in \iengine\browser\code\browser.c */
extern BOOLEAN gLaunchingIAppFromWithinIApp;

extern char *AppManager_GetVersion(void);

#ifdef ITV_EXCLUSIVE_FONT
extern STATUS ENGAPIRegisterEPGFonts(void);
extern STATUS ENGAPIRegisterITVFonts(void);
extern STATUS ENGAPIUnRegisterEPGFonts(void);
extern STATUS ENGAPIUnRegisterITVFonts(void);
#endif /* ITV_EXCLUSIVE_FONT */

#ifdef FEATURE_OVERLAY_APP

static APPMGR_APPLICATION_HANDLE f_app_suspended_handle = APPMGR_ILLEGAL_APPLICATION_HANDLE;
static APPTAG f_suspended_overlay_app_handle = NULL;

/* This function is defined in apputil.c */
extern APPMGR_APPLICATION_HANDLE APPUTIL_GenerateApplicationHandle(_in_ BOOLEAN is_default_app);

/* This function is defined in apputil.c */
extern APPMGR_APPLICATION_MESSAGE_ID APPUTIL_GenerateApplicationMessageId(void);

/* static functions */
static APPMGR_APPLICATION_HANDLE GetOverlayApplicationHandle(void);

static STATUS GetOverlayApplicationInfo(_out_ APPMGR_APPLICATION_INFO *app_info);

static STATUS SetOverlayApplicationState(_in_ APPMGR_APP_STATE state );

static STATUS FindEmptySlotInMessageData(_out_ USHORT *message_index);

static STATUS FindIndexInMessageData(_in_ APPMGR_APPLICATION_MESSAGE_ID message_id,
                                     _out_ USHORT *message_index);

static void SetApplicationState(_in_ APPMGR_APPLICATION_HANDLE application_handle , _in_ APPMGR_APP_STATE state );

static void SetDefaultApplicationInfo(_in_ APPMGR_START_DATA *start, _in_ APP_TAG *app_tag);

static STATUS GetDefaultApplicationInfo(_out_ APPMGR_APPLICATION_INFO *app_info);

static APPMGR_APPLICATION_HANDLE GetDefaultApplicationHandle(void);

static STATUS SendApplicationStateChangeEvent(_in_ APPMGR_APPLICATION_HANDLE application_handle);

static STATUS SetDefaultApplicationState(_in_ APPMGR_APP_STATE state );

static STATUS MinimizeDefaultApplication(_in_ APPMGR_APPLICATION_HANDLE application_handle);

static STATUS SetFocusForDefaultApplication(_in_ APPMGR_APPLICATION_HANDLE application_handle,
                                            BOOLEAN focus);

static STATUS RestoreDefaultApplication(_in_ APPMGR_APPLICATION_HANDLE application_handle,
                                        BOOLEAN is_focussed);

/* Function which does the filtering of application list according to the required criteria */
static BOOLEAN ProcessApplicationFilter(_in_ APPMGR_APPLICATION_HANDLE application_handle,
                                        _in_ APPMGR_APPLICATION_FILTER *application_filter);

static BOOLEAN ProcessApplicationTypeFilter(_in_ APPMGR_APPLICATION_HANDLE application_handle,
                                            _in_ APPMGR_APP_TYPE_MASK app_type);

static BOOLEAN ProcessApplicationExecutionModeFilter(_in_ APPMGR_APPLICATION_HANDLE application_handle,
                                                     _in_ APPMGR_APP_EXECUTION_MODE_MASK execution_mode_mask);

static BOOLEAN ProcessApplicationStateFilter(_in_ APPMGR_APPLICATION_HANDLE application_handle,
                                             _in_ APPMGR_APP_STATE_MASK state_mask);

static APPMGR_APP_STATE_MASK GetApplicationStateMask(_in_ APPMGR_APPLICATION_HANDLE application_handle);

static APPMGR_APP_EXECUTION_MODE_MASK GetApplicationExecutionModeMask(_in_ APPMGR_APPLICATION_HANDLE application_handle);

static APPMGR_APP_TYPE_MASK GetApplicationTypeMask(_in_ APPMGR_APPLICATION_HANDLE application_handle);

/* Function used to set the pending URL */
static void SetPendingOverlayApplicationURL(_in_ APPMGR_CB_OVERLAY_PROPERTIES* overlay_properties);


#endif /* FEATURE_OVERLAY_APP */

/* static functions declarations cont... */

#if (defined (FEATURE_CMAF) && defined (FEATURE_GENIE_SUPPORT))
/* Convert UBYTE array to IPv4 string based on the version */
static void ConvertIPv4AddrToString(_in_ UBYTE *ip_addr, _out_ UBYTE *ip_str)
{
    APISprintf(0, ip_str, (UBYTE*)"%d.%d.%d.%d", ip_addr[0],
        ip_addr[1], ip_addr[2], ip_addr[3]);

    APPMGR_DBG(("ConvertIPv4AddrToString str = %s ", ip_str));
}

/* Convert ULONG address (IPv4) to IP Address (byte array) */
static void ConvertIPv4AddrToByteArray(_in_ ULONG address, _out_ UBYTE* byte_array)
{
    /* Get the diagnostic parameters from CORE if source is DHCP
       CHECK: A.B.C.D => in ULONG => DCBA --- MSB = D (lower address) */
    byte_array[3] = (UBYTE)((address >> 24) & 0xff);
    byte_array[2] = (UBYTE)((address >> 16) & 0xff);
    byte_array[1] = (UBYTE)((address >> 8) & 0xff);
    byte_array[0] = (UBYTE) (address & 0xff);

    APPMGR_DBG((" IP Params = %d.%d.%d.%d ", byte_array[0], byte_array[1] ,
        byte_array[2], byte_array[3]));
}
static void SendJavaToHTMLTransitionTrigger(void)
{
    STATUS status = ERROR;
    APPMGR_CB_IP_GET_DIAGNOSTICS_INFO_DATA  diag_data = {0};
    UBYTE  ipaddressByte[10] ={0};
    UBYTE  ipaddressStr[10]= {0};
    UBYTE requestURL[64] = {0};
    UBYTE cmafTestAutomationServerAddress[255] = {0};

    diag_data.nwDevType = INVALID_DEV;

    /* Retrieve configured cmaf automation server ip address and notify */
    status = CLIENT_GetCmafTestAutomationServerAddress(cmafTestAutomationServerAddress);
    if(status != OK )
    {
        APPMGR_DBG(("SendJavaToHTMLTransitionTrigger ignores to notify cmaf automation server as CLIENT_GetCmafTestAutomationServerAddress returned status %d ",status));
        /* Ignore notifying cmaf automation server address as its not configured */
        return;
    }

    if(f_file_object_tag == 0 )
    {

        diag_data.diagInfoType = STB_NI_IP_ADDRESS;
        status = APPMGRIPInvokeOperation(APPMGR_CB_IP_GET_DIAGNOSTICS, (void*)&diag_data);
        if (status == OK)
        {
            APPMGR_DBG(("JavaToHTMLTransitionTrigger got type [%d]  ipaddress as [%x ]\n",diag_data.info.ip_address.type, diag_data.info.ip_address.address.IPv4_Address));

            ConvertIPv4AddrToByteArray(diag_data.info.ip_address.address.IPv4_Address,ipaddressByte);

            ConvertIPv4AddrToString(ipaddressByte,ipaddressStr);
            APPMGR_DBG(("JavaToHTMLTransitionTrigger ip address as string  [%s] \n",ipaddressStr));

            APISprintf(0, requestURL, (UBYTE*)"%s%s%s", cmafTestAutomationServerAddress,"launch?box_ip=",ipaddressStr);
            APPMGR_DBG(("JavaToHTMLTransitionTrigger constructed request URL as string  [%s] \n",requestURL));

            APIOfsObjectOpen (requestURL, (UBYTE *)"r", 0, &f_file_object_tag);
            APPMGR_DBG(("JavaToHTMLTransitionTrigger sent http request with object_tag[%x] \n",f_file_object_tag));
        }
        else
        {
            APPMGR_DBG(("JavaToHTMLTransitionTrigger failed in  APPMGR_CB_IP_GET_DIAGNOSTICS with status [%d] \n",status));
        }

    }
    else
    {
        APPMGR_DBG(("Error in JavaToHTMLTransitionTrigger as pending object_tag[%x] http response  \n",f_file_object_tag));
    }
}


#endif /*FEATURE_GENIE_SUPPORT*/



#ifdef FEATURE_MULTI_PROC_SYSTEM
APPTAG AppMgrGetExternalEngineTAG(void);
static void APPMGRRPC_SetUrlInSharedMemory (_in_out_ uint8_t *shm_key, _in_ uint16_t shm_key_len,
                                            _in_out_ uint32_t *p_unique_key,
                                            _in_ uint8_t* url, _in_ uint16_t url_len, _in_ int msg_id);
#endif

#if (defined FEATURE_MULTIPLE_SURFACE_PLANES || defined FEATURE_MULTIPLE_SURFACE_CANVAS)
static STATUS SetupInteractiveOSD(void);
#endif

#ifdef FEATURE_MULTI_PROC_SYSTEM
static STATUS AppMgrRPCDelayedBootUpHandler(TAG user_data)
{
    IPCUtil_Message msg = {0};
    USHORT msg_len = 0;
    USHORT out_msg_len = 0;
    APPMGR_DELAYED_BOOTUP_DATA *data = (APPMGR_DELAYED_BOOTUP_DATA *)user_data;

    APPMGR_DBG(("AppMgrRPCDelayedBootUpHandler \n"));

    msg_len += sizeof(uint16_t);/*for url_len*/
    /*Space for url not needed here. No URL at this point...*/
    msg_len += sizeof(uint16_t);/*for appType*/
    msg_len += sizeof(uint16_t);/*for engineType*/

    out_msg_len += sizeof(uint32_t); /* for status*/

    IPCUtil_AllocateMessage(&msg, msg_len, out_msg_len);

    *(msg.msg_id) = APPMGR_RPC_MSG_ID_ENGINE_STARTUP;

    IPCUtil_SerializeUint16(&msg, 0);/*No URL.. url length is 0*/

    IPCUtil_SerializeUint16(&msg, data->appType);/*application type*/
    APPMGR_DBG(("AppMgrRPCDelayedBootUpHandler appType[%d]\n", data->appType));

    IPCUtil_SerializeUint16(&msg, data->engineType);/*engine type*/
    APPMGR_DBG(("AppMgrRPCDelayedBootUpHandler engineType[%d]\n", data->engineType));

    fIsApplicationProcessInitiatedOnBootUp = TRUE;/*prevent handler to cache client tag in this case*/
    APISendMsgToStartUpProc(&msg ,IPC_MSG_TYPE_ASYNC);
    IPCUtil_FreeMessage(&msg);
    return OK;
}



static void StartApplicationProcesses()
{
    SYSTEM_STATUS       status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE cfg_file;
    UBYTE            key[4*MAX_IPC_NAME_LENGTH];
    UBYTE            section[4*MAX_IPC_NAME_LENGTH];
    uint32_t        bufferlen;
    uint32_t        keyvalue = 0;
    int32_t         count;
    uint32_t        numOfProcess = 0;
    status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
    if( SYSTEMCONFIG_STATUS_OK == status)
    {
        /* Read number of process info configured in process.cfg */
        status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                              PROCESS_INFO_CONFIG_SECTION_ID,
                                              "NUMBER_OF_PROCESS",
                                              &keyvalue);
        if ((SYSTEMCONFIG_STATUS_OK == status))
        {
            APPMGR_DBG(("No of Processes - %d", keyvalue));
            numOfProcess = keyvalue;
            for( count=0; count < numOfProcess; count++ )
            {
                UBYTE   processName[MAX_IPC_NAME_LENGTH];
                snprintf(key, 4*MAX_IPC_NAME_LENGTH, "PROCESS_%d_NAME", count );
                bufferlen = MAX_IPC_NAME_LENGTH;
                status = SYSTEMCONFIG_GetStringValue( cfg_file,(const char *)PROCESS_INFO_CONFIG_SECTION_ID,
                    (const char *)key, &bufferlen,(char *)processName );
                APPMGR_DBG(("No of Process name - %s", processName));
                if( SYSTEMCONFIG_STATUS_OK == status)
                {
                    snprintf(section, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_CONFIG", processName );
                    snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_TYPE", processName );
                    status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                                          section,
                                                          key,
                                                          &keyvalue);
                    if( SYSTEMCONFIG_STATUS_OK == status)
                    {
                        if(keyvalue == PROCESS_TYPE_APPLICATION)
                        {
                            APPMGR_DBG(("Process Type is PROCESS_TYPE_APPLICATION"));
                            snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_START_TIME", processName );
                            status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                                                  section,
                                                                  key,
                                                                  &keyvalue);
                            APPMGR_DBG(("PROCESS_START_TIME = %d", keyvalue));
                            if( SYSTEMCONFIG_STATUS_OK == status)
                            {
                                if(keyvalue == ON_BOOTUP)
                                {
                                    IPCUtil_Message msg = {0};
                                    USHORT msg_len = 0;
                                    USHORT out_msg_len = 0;

                                    msg_len += sizeof(uint16_t);/*for url_len*/
                                    /*Space for url not needed here. No URL at this point...*/
                                    msg_len += sizeof(uint16_t);/*for appType*/
                                    msg_len += sizeof(uint16_t);/*for engineType*/

                                    out_msg_len += sizeof(uint32_t); /* for status*/

                                    IPCUtil_AllocateMessage(&msg, msg_len, out_msg_len);

                                    *(msg.msg_id) = APPMGR_RPC_MSG_ID_ENGINE_STARTUP;

                                    IPCUtil_SerializeUint16(&msg, 0);/*No URL.. url length is 0*/

                                    snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_CONTENT_TYPE", processName );
                                    status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                                                          section,
                                                                          key,
                                                                          &keyvalue);
                                    APPMGR_DBG(("application type = %d", keyvalue));
                                    IPCUtil_SerializeUint16(&msg, keyvalue);/*application type*/
                                    snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_ENGINE_TYPE", processName );
                                    status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                                                          section,
                                                                          key,
                                                                          &keyvalue);
                                    APPMGR_DBG(("engine type = %d", keyvalue));
                                    IPCUtil_SerializeUint16(&msg, keyvalue);/*engine type*/

                                    fIsApplicationProcessInitiatedOnBootUp = TRUE;/*prevent handler to cache client tag in this case*/
                                    APISendMsgToStartUpProc(&msg ,IPC_MSG_TYPE_ASYNC);
                                    IPCUtil_FreeMessage(&msg);
                                }
                                else if(keyvalue == ON_BOOTUP_DELAY)
                                {
                                    APPMGR_DELAYED_BOOTUP_DATA *data = (APPMGR_DELAYED_BOOTUP_DATA *)APIMalloc(sizeof(APPMGR_DELAYED_BOOTUP_DATA));

                                    snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_CONTENT_TYPE", processName );
                                    status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                                                          section,
                                                                          key,
                                                                          &keyvalue);
                                    APPMGR_DBG(("application type = %d", keyvalue));
                                    data->appType = keyvalue;
                                    snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_ENGINE_TYPE", processName );
                                    status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                                                          section,
                                                                          key,
                                                                          &keyvalue);
                                    APPMGR_DBG(("engine type = %d", keyvalue));
                                    data->engineType = keyvalue;

                                    snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_START_DELAY_TIME_SECONDS", processName );
                                    status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                                                          section,
                                                                          key,
                                                                          &keyvalue);
                                    if(keyvalue)
                                    {
                                        TIMERUTIL_StartTimer(&rpc_timer_id , (keyvalue*1000), AppMgrRPCDelayedBootUpHandler, data);
                                    }
                                    else
                                    {
                                        APPMGR_DBG(("Timer will not be started for process trigger ON_BOOTUP_DELAY as the keyvalue is configured as 0!!!!!"));
                                    }
                                }
                            }
                            else
                            {
                                APPMGR_ERROR_DBG(("Can't Read PROCESS_START_TIME \n"));
                            }
                        }
                        else
                        {
                            APPMGR_DBG(("Process Type is not PROCESS_TYPE_APPLICATION!!!!!"));
                        }
                    }
                    else
                    {
                        APPMGR_ERROR_DBG(("Can't Read PROCESS_TYPE \n"));
                    }

                }
                else
                {
                    APPMGR_ERROR_DBG(("Can't Read PROCESS_NAME process name \n"));
                }
            }
        }
        else
        {
            APPMGR_ERROR_DBG(("Can't Read Number of process configured \n"));
        }
        (void)SYSTEMCONFIG_CloseFile(cfg_file);
    }
    else
    {
        APPMGR_ERROR_DBG(("Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
    }
}
#endif

#ifdef FEATURE_CMAF
STATUS APPMGR_Internal_SetApplicationLaunchInfo(APPMGR_APPLICATION_LAUNCH_INFO *app_launch_info)
{
    STATUS status = ERROR;

    if(app_launch_info != NULL)
    {
        memset(&f_application_launch_info, 0, sizeof(APPMGR_APPLICATION_LAUNCH_INFO));

        APPMGR_DBG(("APPMGR_Internal_SetApplicationLaunchInfo updating launch info"));

        f_application_launch_info.newShowURL = app_launch_info->newShowURL;
        f_application_launch_info.engineType = app_launch_info->engineType;
        f_application_launch_info.nextApplicationName = app_launch_info->nextApplicationName;
        f_application_launch_info.appType = app_launch_info->appType;
        f_application_launch_info.appHandle = app_launch_info->appHandle;

        status = OK;
    }

    return status;

}

#ifdef FEATURE_MULTI_PROC_SYSTEM
void* APPMGR_Internal_GetClientTag(void)
{
    return fApplicationTag;
}
#endif

#endif /* FEATURE_CMAF */

/*Call at IPG initialisation (system startup). Called by IPG */
STATUS APPMGRInit (void)
{
    STATUS status;
#ifdef FEATURE_MULTI_PROC_SYSTEM
    MW_INTERFACE_INFO intf_info = {{0}};
    SYSTEMCONFIG_HANDLE cfg_file;
    SYSTEM_STATUS       sys_status = SYSTEMUTIL_STATUS_FAILED;
    ULONG bufferlen = 0;
    APPMGRMUTEX_Initalise();

    sys_status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
    if( SYSTEMCONFIG_STATUS_OK != sys_status)
    {
        APPMGR_ERROR_DBG(("Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
    }
    else
    {
        bufferlen = MAX_IPC_NAME_LENGTH;
        sys_status = SYSTEMCONFIG_GetStringValue( cfg_file, MW_PROCESS_CONFIG_SECTION_ID,
            "MW_SERVER_APP_MGR_INTERFACE", &bufferlen, intf_info.intf_name );
        if( SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            APPMGR_ERROR_DBG(("Can't Read MW_SERVER_APP_MGR_INTERFACE process name \n"));
        }
        else
        {
            intf_info.client_handler = AppMgr_RPC_Server_ClientHandler;
            intf_info.req_handler = AppMgr_RPC_Server_RequestHandler;
            intf_info.event_listener = AppMgr_RPC_Server_EventListener;
            status = APIRegisterInterfaceWithIPCServer(&intf_info);
            if(status == OK)
            {
                status = APIRegisterWithStartUpClient(APP_MNGR_COMPONENT, AppMgr_RPC_Server_StartUpRequestHandler, AppMgr_RPC_Server_StartUpEventListener);
                if(status != OK)
                {
                    APPMGR_ERROR_DBG(("APIRegisterWithStartUpClient for APP_MNGR_COMPONENT failed"));
                }
            }
            else
            {
                APPMGR_ERROR_DBG(("APIRegisterInterfaceWithIPCServer failed"));
            }

            if(status == OK)
            {
                status = APPMGRRegisterForEventNotify(APPMGR_EV_APPLICATION_HIDE_COMPLETE, APPMGRApplicationHideCompleteHandler);
                if(status == OK)
                {
                    //status = APPMGRRegisterForEventNotify(APPMGR_EV_APPLICATION_HIDE, APPMGRApplicationHideHandler);
                    //if(status == OK)
                    {
                        status = APPMGRRegisterForEventNotify(APPMGR_EV_APPLICATION_START, APPMGRApplicationStartHandler);
                        if(status == OK)
                        {
                            status = APPMGRRegisterForEventNotify(APPMGR_EV_APPLICATION_FINISHED, APPMGRApplicationFinishHandler);
                            if(status == OK)
                            {
                                status = APPMGRRegisterForEventNotify(APPMGR_EV_APPLICATION_ENGINE_STOPPED, APPMGRApplicationEngineStoppedHandler);
                                if(status == OK)
                                {
#ifdef FEATURE_CMAF
                                    status = APPMGRRegisterForEventNotify(APPMGR_EV_APPLICATION_LAUNCH, APPMGRApplicationLaunchHandler);
                                    if(status != OK)
                                    {
                                        APPMGR_ERROR_DBG(("APPMGRRegisterForEventNotify for APPMGR_EV_APPLICATION_LAUNCH failed"));
                                    }
#endif /* FEATURE_CMAF */
                                    status = APPMGRRegisterForEventNotify(APPMGR_EV_APPLICATION_REGISTER_GRAPHICS_CALLBACK, APPMGR_RegisterGraphicsCallbackHandler);
                                    if(status != OK)
                                    {
                                        APPMGR_ERROR_DBG(("APPMGRRegisterForEventNotify for APPMGR_EV_APPLICATION_GRAPHICS_PLANE_VISIBILITY_CHANGE failed"));
                                    }
                                }
                                else
                                {
                                    APPMGR_ERROR_DBG(("APPMGRRegisterForEventNotify for APPMGR_EV_APPLICATION_ENGINE_STOPPED failed"));
                                }
                            }
                            else
                            {
                                APPMGR_ERROR_DBG(("APPMGRRegisterForEventNotify for APPMGR_EV_APPLICATION_FINISHED failed"));
                            }
                        }
                        else
                        {
                            APPMGR_ERROR_DBG(("APPMGRRegisterForEventNotify for APPMGR_EV_APPLICATION_START failed"));
                        }
                    }
                    /*
                    else
                    {
                        APPMGR_ERROR_DBG(("APPMGRRegisterForEventNotify for APPMGR_EV_APPLICATION_HIDE failed"));
                    }*/
                }
                else
                {
                    APPMGR_ERROR_DBG(("APPMGRRegisterForEventNotify for APPMGR_EV_APPLICATION_HIDE_COMPLETE failed"));
                }
            }
        }
    }
    (void)SYSTEMCONFIG_CloseFile(cfg_file);
    StartApplicationProcesses();
#endif
#ifdef FEATURE_CMAF
            SYSTEMSTRING_Init();
//            APPMGR_InitAppList();
			APPMGR_RestoreAppList();
			APPMGRWebIntent_Init();
            AppCatalog_SetEventCache(AppMgr_Internal_App_Server_catalogCacheEventHandler);
			DownloadManager_SetComponetHandler(AppMgrcomponent_DownloadManagerEventHandler);
#endif

#if defined(FEATURE_CMAF) || defined(FEATURE_MULTI_PROC_SYSTEM)
    status = APPMGRRegisterForEventNotify(APPMGR_EV_APPLICATION_HIDE, APPMGRApplicationHideHandler);
    if(status != OK )
    {
        APPMGR_ERROR_DBG(("APPMGRRegisterForEventNotify for APPMGR_EV_APPLICATION_HIDE failed"));
    }

#endif /*  defined(FEATURE_CMAF) || defined(FEATURE_MULTI_PROC_SYSTEM) */


    APPMGR_ENTRY_DBG((" APPMGRInit "));

    APPDebugRegisterCompXDebug("APPMGRR", &g_appmgr_comp_id);
    APPMGRClearLastEPGServiceViewed();
#ifdef FEATURE_OVERLAY_APP
    APPMGRRegisterForEventNotify(APPMGR_EV_APPLICATION_STATE_TRANSITION, APPMGRNotifyApplicationStateChange);
    APPMGRRegisterForEventNotify(APPMGR_EV_APPLICATION_PROPERTY_CHANGE, APPMGRNotifyApplicationPropertyChange);
#endif /* FEATURE_OVERLAY_APP */
    /* Ensure that the version reporting function is included in link */
    if (AppManager_GetVersion() != NULL)
    {
        status = OK;
    }
    else
    {
        status = ERROR;
    }
#ifdef FEATURE_ANIMAGIK
    APPMGRCreateAnimatedLoadingIcon();
#endif

#if (defined (FEATURE_CMAF_2_0) && defined (ENABLED_WATER_MARKING_SUPPORT) && defined (RWM_WATER_MARKING_USED))
    APPMGR_DBG(("APPMGRInit -> WaterMark_API_Trigger_Wm calling"));
    WaterMark_API_Trigger_Wm(TRUE);
#endif /* ENABLED_WATER_MARKING_SUPPORT */

    APPMGR_DBG(("APPMGRInit -> status = %d ", status));
    APPMGR_EXIT_DBG((" APPMGRInit "));

    return status;
}

STATUS APPMGRHandleLowMemory (void)
{
    USHORT eng_index;
    STATUS status = ERROR;
    APPMGR_APP_LOW_MEMORY_PARAMS lowMemoryParams = {0};
    APPMGR_ENTRY_DBG((" APPMGRHandleLowMemory "));
    for (eng_index = 0; eng_index < MAX_REGISTERED_ENGINES; eng_index++)
    {
        if (registeredEngines[eng_index].lowMemoryHandler != NULL)
        {
            status = (*registeredEngines[eng_index].lowMemoryHandler)(&lowMemoryParams);
        }
    }
#ifdef FEATURE_MULTI_PROC_SYSTEM
    {
        APPTAG tag = NULL;
        IPCUtil_Message msg = {0};
        tag = AppMgrGetExternalEngineTAG();

        if(tag != NULL)
        {
            APPMGR_DBG(("APPMGRHandleLowMemory -> calling IPCUtil_AllocateMessage..."));
            IPCUtil_AllocateMessage(&msg, 0, 0);
            /*TODO :: uncomment me :: *(msg.msg_id) = APPMGR_RPC_MSG_HANDLE_LOW_MEMORY;*/

            APPMGR_DBG(("APPMGRHandleLowMemory -> calling APISendMsgToClient (ASYNC) for APPMGR_RPC_MSG_HANDLE_LOW_MEMORY"));
            status = APISendMsgToClient(tag, &msg, IPC_MSG_TYPE_ASYNC);
            IPCUtil_FreeMessage(&msg);
        }
    }
#endif /* FEATURE_MULTI_PROC_SYSTEM */
    APPMGR_DBG(("APPMGRHandleLowMemory -> status = %d ", status));
    APPMGR_EXIT_DBG((" APPMGRHandleLowMemory "));
    return status;
}
/* Call by iTV Engine - register the engine with APP manager. Called by iTV Engine during initialisation phase*/
STATUS APPMGRRegister (APPMGR_CONTENT_TYPE contentType,APPMGR_ENGINE_TYPE engineType, APP_TAG *appTag)
{
    USHORT appCnt;
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRRegister "));

    for (appCnt=0; appCnt < MAX_REGISTERED_ENGINES; appCnt++)
    {
        if (registeredEngines[appCnt].used == FALSE)
        {
            *appTag = (APP_TAG)appCnt;
            registeredEngines[appCnt].used = TRUE;
            registeredEngines[appCnt].contentType = contentType;
            registeredEngines[appCnt].engineType = engineType;
            status = OK;
            break;
        }
    }
    if (status != OK)
    {
        *appTag = INVALID_APP_TAG;
    }

    APPMGR_DBG(("APPMGRRegister -> contentType = %d, app_tag = %ld, status = %d ",
                contentType, *appTag, status));
    APPMGR_EXIT_DBG((" APPMGRRegister "));

    return status;
}

/* called by itv app to get the engines registered at startup */
USHORT APPMGRGetRegisteredEngines(APPMGR_REGISTERED_ENGINE* enginelist)
{
    USHORT appCnt =0;
    USHORT regCnt = 0;

    APPMGR_ENTRY_DBG((" APPMGRGetRegisteredEngines "));

    if(enginelist != NULL)
    {
        for (appCnt=0; appCnt < MAX_REGISTERED_ENGINES; appCnt++)
        {
            if (registeredEngines[appCnt].used == TRUE)
            {
                enginelist[regCnt].contentType = registeredEngines[appCnt].contentType;
                enginelist[regCnt].engineType = registeredEngines[appCnt].engineType;
                regCnt++;
            }
        }
#if (defined (FEATURE_WEBKIT_BROWSER) && defined (INCLUDE_EXTERNAL_WEBKIT_ENGINE_FOR_LISTING))
            enginelist[regCnt].contentType = APPMGR_CONTENT_TYPE_HTML;
            enginelist[regCnt].engineType = APPMGR_ENGINE_TYPE_ADVANCED;
            regCnt++;
#endif
    }
    else
    {
        APPMGR_DBG(("APPMGRGetRegisteredEngines -> invalid input"));
    }

    APPMGR_EXIT_DBG((" APPMGRGetRegisteredEngines "));

    return regCnt;
}

/* This API returns the default HTML browser to be used based on the
     project configuration */
APPMGR_ENGINE_TYPE APPMGRGetConfiguredHTMLAppEngine(void)
{
    USHORT engine_type = APPMGR_ENGINE_TYPE_LEGACY;

    #ifdef FEATURE_LEGACY_AND_ADV_BROWSER_SUPPORT
        engine_type =  APPMGR_ENGINE_TYPE_LEGACY;
    #elif FEATURE_NETFRONT_BROWSER
        engine_type =  APPMGR_ENGINE_TYPE_ADVANCED;
    #elif FEATURE_WEBKIT_BROWSER
        engine_type =  APPMGR_ENGINE_TYPE_ADVANCED;
    #else
        engine_type =  APPMGR_ENGINE_TYPE_LEGACY;
    #endif
        return engine_type;
}

/* returns number of engines registered at startup */
USHORT APPMGRGetNumOfRegisteredEngines(void)
{
    USHORT appCnt =0;
    USHORT regCnt = 0;

    APPMGR_ENTRY_DBG((" APPMGRGetNumOfRegisteredEngines "));

    for (appCnt=0; appCnt < MAX_REGISTERED_ENGINES; appCnt++)
    {
        if (registeredEngines[appCnt].used == TRUE)
        {
            regCnt++;
        }
    }
#if (defined (FEATURE_WEBKIT_BROWSER) && defined (INCLUDE_EXTERNAL_WEBKIT_ENGINE_FOR_LISTING))
    regCnt++;
#endif
    APPMGR_EXIT_DBG((" APPMGRGetNumOfRegisteredEngines "));

    return regCnt;
}

/*Associate the specified callback routines with the specified
iTV Engine. Called by iTV Engine during initialization phase */
STATUS APPMGRSetCallbacks (APP_TAG appTag, APPMGR_ENGINE_CALLBACKS *engineCallbacks )
{
    STATUS status;

    APPMGR_ENTRY_DBG((" APPMGRSetCallbacks "));

    if ((USHORT)appTag < MAX_REGISTERED_ENGINES && engineCallbacks != NULL )
    {
        registeredEngines[(USHORT)appTag].version           = engineCallbacks->version;
        registeredEngines[(USHORT)appTag].state             = engineCallbacks->state;
        registeredEngines[(USHORT)appTag].start             = engineCallbacks->start;
        registeredEngines[(USHORT)appTag].hide              = engineCallbacks->stop;
        registeredEngines[(USHORT)appTag].redraw            = engineCallbacks->redraw;
        registeredEngines[(USHORT)appTag].handleTrigger     = engineCallbacks->handleTrigger;
        registeredEngines[(USHORT)appTag].errorCode         = engineCallbacks->errorCode;
        registeredEngines[(USHORT)appTag].lowMemoryHandler  = engineCallbacks->lowMemoryHandler;
        registeredEngines[(USHORT)appTag].messageReceived   = engineCallbacks->messageReceived;
        registeredEngines[(USHORT)appTag].showView          = engineCallbacks->showView;
        registeredEngines[(USHORT)appTag].hideView          = engineCallbacks->hideView;
        status = OK;
    }
    else
    {
        status = ERROR;
    }

    APPMGR_DBG(("APPMGRSetCallbacks -> status = %d ", status));
    APPMGR_EXIT_DBG((" APPMGRSetCallbacks "));

    return status;
}

/*  App manager will return the tag of the iTV Engine that has
*                   registered itself as being able to handle the specified
*                   content type.Called by IPG
*/
STATUS APPMGRGetApplicationTag (APPMGR_CONTENT_TYPE contentType,APPMGR_ENGINE_TYPE engineType,APP_TAG *appTag)
{
    USHORT appCnt;
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRGetApplicationTag "));
#ifdef WIN32
      engineType = Sim_GetPreferredEngine(contentType, engineType);
#endif

    for (appCnt=0; appCnt < MAX_REGISTERED_ENGINES; appCnt++)
    {
        if (registeredEngines[appCnt].used == TRUE)
        {
            if (registeredEngines[appCnt].contentType == contentType)
            {

#if (defined FEATURE_LEGACY_AND_ADV_BROWSER_SUPPORT || defined FEATURE_NETFLIX_APP || defined FEATURE_COBALT_APP)
                if (registeredEngines[appCnt].engineType == engineType)
#endif
                {
                    *appTag = (APP_TAG)appCnt;
                    status = OK;
                    break;

                }
            }
        }
    }
    if (status != OK)
    {
        *appTag = INVALID_APP_TAG;
    }

    APPMGR_DBG(("APPMGRGetApplicationTag -> contentType = %d, app_tag = %ld, status = %d ",
                contentType, *appTag, status));
    APPMGR_EXIT_DBG((" APPMGRGetApplicationTag "));

    return status;
}

/*Called to show the application.Called by iTV engine*/

STATUS APPMGRShowApplication (APPMGR_SHOW_DATA appmgr_data)
{
    STATUS              status = ERROR;
    APPMGR_CONTENT_TYPE contentType;
    APP_TAG             app_tag;
    APP_STACK_ENTRY     *tos;

    LOCK_APPMGR_MUTEX;
    APPMGR_ENTRY_DBG((" APPMGRShowApplication "));

    APPMGR_DBG(("APPMGRShowApplication -> calling APPMGRDetermineContentType "));


     if(appmgr_data.appType == APPMGR_CONTENT_TYPE_UNKNOWN)
     {
            status = APPMGRDetermineContentType (appmgr_data.url, NULL, &contentType);
     }
     else
     {
            contentType = appmgr_data.appType;
            status = OK;
     }
    if (status == OK)
    {
        /* Check we have space on the app stack */
        if (APPMGRSpaceOnApplicationStack())
        {

#ifdef FEATURE_MULTI_PROC_SYSTEM
            IPCUtil_Message msg = {0};
            uint8_t shm_key [APPMGR_SHARED_MEM_KEY_SIZE] = {0};
            uint16_t url_len = 0;
            uint32_t unique_key = 0;
            USHORT msg_len = 0;
            BOOLEAN isExternal = FALSE;
#endif
            APPMGR_DBG(("APPMGRShowApplication -> calling APPMGRGetApplicationTag "));

            memset(&f_application_launch_info, 0, sizeof(APPMGR_APPLICATION_LAUNCH_INFO));
            f_application_launch_info.newShowURL      = APPMGRStrDup (appmgr_data.url);
            f_application_launch_info.engineType      = appmgr_data.engineType;
            f_application_launch_info.appType     = contentType;
            f_application_launch_info.nextApplicationName = NULL;
            #ifdef FEATURE_CMAF
            f_application_launch_info.appHandle = APPMGR_CMAF_DEFAULT_APP_HANDLE;
            #endif
            APPMGR_DBG(("APPMGRShowApplication with url [%s] engineType [%d]  appType[%d]",f_application_launch_info.newShowURL, f_application_launch_info.engineType, f_application_launch_info.appType));
#ifdef FEATURE_NGBH_SUPPORT
            f_application_launch_info.appID = appmgr_data.appId;
            f_application_launch_info.providerID = appmgr_data.providerID;
            if(appmgr_data.extraInfo)
            {
                APPMGR_DBG(("Extra info found\n"));
                f_application_launch_info.extraInfo = APPMGRStrDup(appmgr_data.extraInfo);
            }
            else
            {
                APPMGR_DBG(("APPMGRShowApplication:No extra info found \n"));
            }
#endif
#ifdef FEATURE_MULTI_PROC_SYSTEM

            url_len = strlen((char*)f_application_launch_info.newShowURL);
            msg_len += sizeof(USHORT);/*for url_len*/
            if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
            {
                msg_len += sizeof(uint32_t); /* for unique key */
            }
            else
            {
                msg_len += (url_len + 1);/*for url + space for null termination*/
            }
            msg_len += sizeof(USHORT);/*for appType*/
            msg_len += sizeof(USHORT);/*for engineType*/
#ifdef ENABLE_LP64_SUPPORT
            msg_len += sizeof(uintptr_t);/*for appHandle*/
#else
            msg_len += sizeof(ULONG);/*for appHandle*/
#endif /* ENABLE_LP64_SUPPORT */
            APPMGR_DBG(("APPMGRShowApplication -> calling IPCUtil_AllocateMessage..."));
            IPCUtil_AllocateMessage(&msg, msg_len, 0);

            *(msg.msg_id) = APPMGR_RPC_MSG_ID_IS_ENGINE_AVAILABLE;
            IPCUtil_SerializeUint16(&msg, url_len);
            if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
            {
                APPMGR_DBG(("APPMGRShowApplication -> URL Length: %d is big; using shared memory.",url_len));

                /* Msg-ID is APPMGR_RPC_MSG_ID_ENGINE_STARTUP as the same payload is used for
                   subsequently used for APPMGR_RPC_MSG_ID_ENGINE_STARTUP call. */
                APPMGRRPC_SetUrlInSharedMemory(shm_key, APPMGR_SHARED_MEM_KEY_SIZE, &unique_key,
                                               f_application_launch_info.newShowURL, url_len,
                                               APPMGR_RPC_MSG_ID_ENGINE_STARTUP);

                /* Unmap and unlink of shared-memory is done based on APPMGR_RPC_MSG_ID_IS_ENGINE_AVAILABLE
                   response. */
                IPCUtil_SerializeUint32(&msg, unique_key);
            }
            else
            {
                IPCUtil_SerializeString(&msg, f_application_launch_info.newShowURL);
            }
            IPCUtil_SerializeUint16(&msg, contentType);
            IPCUtil_SerializeUint16(&msg, f_application_launch_info.engineType);
#ifdef ENABLE_LP64_SUPPORT
            IPCUtil_SerializeUintptr_t(&msg, f_application_launch_info.appHandle);
#else
            IPCUtil_SerializeUint32(&msg, f_application_launch_info.appHandle);
#endif /* ENABLE_LP64_SUPPORT */


            /* Check we have an engine to handle this content type */
            APPMGR_DBG(("APPMGRShowApplication -> calling APISendMsgToClient with APPMGR_RPC_MSG_ID_IS_ENGINE_AVAILABLE url : %s contentType : %d engineType : %d",f_application_launch_info.newShowURL, contentType, f_application_launch_info.engineType));
            isExternal = APISendMsgToStartUpProc(&msg , IPC_MSG_TYPE_SYNC);

            /* Free the shared memory used for URL */
            if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
            {
                APPMGRRPC_FreeSharedMemory(shm_key);
            }
            IPCUtil_FreeMessage(&msg);
            if(isExternal == TRUE)
            {
#ifdef FEATURE_OVERLAY_APP
                /* Hide the overlay application before showing any other interactive application */
                if (f_overlay_app.state != APPMGR_APP_STATE_DESTROYED &&
                f_overlay_app.state != APPMGR_APP_STATE_UNDEF)
                {
                    status = APPMGRExitOverlayApplication();
                }
#endif /* FEATURE_OVERLAY_APP */

                /*Current is external*/
                tos = APPMGR_Internal_Peek();
                if(tos->externalEngine == TRUE)
                {
                    STATUS st = ERROR;
                    IPCUtil_Message msg = {0};
                    ULONG appHandle = tos->appHandle;
                    BOOLEAN launchPrevApp = TRUE; /*set to TRUE to trigger launching another application after current application STOP*/

#ifdef ENABLE_LP64_SUPPORT
                    msg_len += sizeof(uintptr_t);    /* appHandle */
#else
                    msg_len += sizeof(ULONG);    /* appHandle */
#endif /* ENABLE_LP64_SUPPORT */
                    msg_len += sizeof(BOOLEAN); /* launchPrevApp */

                    APPMGR_DBG(("APPMGRShowApplication -> calling IPCUtil_AllocateMessage..."));
                    IPCUtil_AllocateMessage(&msg, msg_len, sizeof(USHORT));
                    *(msg.msg_id) = APPMGR_RPC_MSG_ID_APP_STOP;
                    APPMGR_DBG(("APPMGRShowApplication -> calling APISendMsgToClient with APPMGR_RPC_MSG_ID_APP_STOP... for appHandle[%d] launchPrevApp[%d] ",appHandle, launchPrevApp));
#ifdef ENABLE_LP64_SUPPORT
                    IPCUtil_SerializeUintptr_t(&msg, appHandle);
#else
                    IPCUtil_SerializeUint32(&msg, appHandle);
#endif /* ENABLE_LP64_SUPPORT */

                    IPCUtil_SerializeUint32(&msg, launchPrevApp);

                    st = APISendMsgToClient(tos->tag.tag, &msg, IPC_MSG_TYPE_SYNC);
                    if(st != OK)
                    {
                        APPMGR_APP_DESTROY_PARAMS appDestroyParams = {0};
                        /*Communication path broken means external engien crashed/hanged..*/
                        appDestroyParams.isEngineStopNeeded = FALSE;
                        AppMgr_Handle_Hide_complete(&appDestroyParams);/*Engine already killed.. No need of stopping engine again*/
                    }

#ifdef FEATURE_CMAF
                    else
                    {
                        APPMGR_SetApplicationState(appHandle, ApplicationStateStopped);
                    }
#endif

                    IPCUtil_FreeMessage(&msg);
                }
                else
                {
                    APPMGR_APP_HIDE_PARAMS appHideParams = {0};
                    appHideParams.requestId = 0;
                    appHideParams.appHandle = 0;
                    appHideParams.popStack = FALSE;
                    APPMGRPostSelfEvent(APPMGR_EV_APPLICATION_HIDE, (void *)&appHideParams, sizeof(APPMGR_APP_HIDE_PARAMS));
                }
            }
            else/*Current is internal*/
#endif
            {
                status = APPMGRGetApplicationTag (contentType, appmgr_data.engineType, &app_tag);
                if (status == OK)
                {
                    /* Check the application has registered a start callback */
                    if (registeredEngines[(USHORT)app_tag].start != NULL)
                    {

                        if((appmgr_data.appType == APPMGR_CONTENT_TYPE_JAVA)&&(appmgr_data.appName != NULL))
                        {
                            f_application_launch_info.nextApplicationName = APPMGRStrDup (appmgr_data.appName);
                        }

#ifdef FEATURE_OVERLAY_APP
                        /* Hide the overlay application before showing any other interactive application */
                        if (f_overlay_app.state != APPMGR_APP_STATE_DESTROYED &&
                        f_overlay_app.state != APPMGR_APP_STATE_UNDEF)
                        {
                            status = APPMGRExitOverlayApplication();
                        }
#endif /* FEATURE_OVERLAY_APP */

                        APPMGR_DBG(("APPMGRShowApplication -> calling peek "));

                        /* Hide the current app */
                        tos = APPMGR_Internal_Peek();
                        if (tos != NULL)
                        {
                            APPMGR_DBG(("APPMGRShowApplication -> calling hide "));
#ifdef FEATURE_MULTI_PROC_SYSTEM
                            if(tos->externalEngine == TRUE)
                            {
                                IPCUtil_Message msg = {0};
                                ULONG appHandle = tos->appHandle;
                                BOOLEAN launchPrevApp = TRUE; /*set to TRUE to trigger launching another application after current application STOP*/
#ifdef ENABLE_LP64_SUPPORT
                                msg_len += sizeof(uintptr_t);    /* appHandle */
#else
                                msg_len += sizeof(ULONG);    /* appHandle */
#endif /* ENABLE_LP64_SUPPORT */
                                msg_len += sizeof(BOOLEAN); /* launchPrevApp */

                                APPMGR_DBG(("APPMGRShowApplication -> calling IPCUtil_AllocateMessage..."));
                                IPCUtil_AllocateMessage(&msg, msg_len, sizeof(USHORT));
                                *(msg.msg_id) = APPMGR_RPC_MSG_ID_APP_STOP;
                                APPMGR_DBG(("APPMGRShowApplication -> calling APISendMsgToClient with APPMGR_RPC_MSG_ID_APP_STOP... for appHandle[%d] launchPrevApp[%d] ",appHandle, launchPrevApp));
#ifdef ENABLE_LP64_SUPPORT
                                IPCUtil_SerializeUintptr_t(&msg, appHandle);
#else
                                IPCUtil_SerializeUint32(&msg, appHandle);
#endif /* ENABLE_LP64_SUPPORT */

                                IPCUtil_SerializeUint32(&msg, launchPrevApp);

                                status = APISendMsgToClient(tos->tag.tag, &msg, IPC_MSG_TYPE_SYNC);
#ifdef FEATURE_CMAF
                                if(status == OK )
                                {
                                    APPMGR_SetApplicationState(appHandle, ApplicationStateStopped);
                                }
#endif
                                IPCUtil_FreeMessage(&msg);
                            }
                            else
#endif
                            {
#ifndef FEATURE_MULTI_PROC_SYSTEM
                                    APPMGR_APP_DESTROY_PARAMS appDestroyParams={0};
                                    appDestroyParams.appHandle = tos->appHandle;
                                    appDestroyParams.launchPrevApp = TRUE;
                                    APPMGR_Internal_hide((USHORT)tos->tag.appTag, &appDestroyParams);
#else
                                    {
                                        APPMGR_APP_HIDE_PARAMS appHideParams = {0};
                                        appHideParams.requestId = 0;
                                        appHideParams.appHandle = 0;
                                        appHideParams.popStack = FALSE;
                                        APPMGRPostSelfEvent(APPMGR_EV_APPLICATION_HIDE, (void *)&appHideParams, sizeof(APPMGR_APP_HIDE_PARAMS));
                                    }
#endif /*FEATURE_MULTI_PROC_SYSTEM*/
                            }

                        }
                    }
                    else
                    {
                    APPMGR_ERROR_DBG(("APPMGRShowApplication -> start callback not registered, status = ERROR "));
                    status = ERROR; /* engine has no start callback!! */
                    }
                }
            }
        }
        else
        {
            APPMGR_ERROR_DBG(("APPMGRShowApplication -> No space on stack, status = ERROR "));
            status = ERROR; /* no space on stack */
        }
    }

    APPMGR_DBG(("APPMGRShowApplication -> status = %d ", status));
    APPMGR_EXIT_DBG((" APPMGRShowApplication "));

    UNLOCK_APPMGR_MUTEX;
    return status;
}

/*Called to clear the application stack. Use if starting an
*                   application on a new service, in which case previous applications
*                   may no longer be valid.Called by iTV engine*/
STATUS APPMGRClearApplicationStack(void)
{
    LOCK_APPMGR_MUTEX;
    APPMGR_ENTRY_DBG((" APPMGRClearApplicationStack "));

    /* Note that the stack cannot be cleared straight away as the current app needs
       to stay on the stack until the new app is ready to be shown. Therefore do the
       actual stack clear just before showing the new app - in effect the new app
       replaces the current one. */
    fClearAppStack = TRUE;

    APPMGR_DBG(("APPMGRClearApplicationStack -> fClearAppStack = TRUE"));

    APPMGR_EXIT_DBG((" APPMGRClearApplicationStack "));
    UNLOCK_APPMGR_MUTEX;

    return OK;
}
#ifdef FEATURE_MULTI_PROC_SYSTEM
STATUS APPMGRStopEngine(UBYTE *url)
{
    STATUS status = ERROR;
    IPCUtil_Message msg = {0};
    USHORT msg_len = 0;
    uint8_t *ipc_url = NULL;
    uint8_t shm_key [APPMGR_SHARED_MEM_KEY_SIZE] = {0};
    uint16_t url_len = 0;
    uint32_t unique_key = 0;

    APPMGR_ENTRY_DBG((" APPMGRStopEngine "));
    msg_len += sizeof(UBYTE);
    msg_len += sizeof(USHORT);/*for url_len*/

#ifdef FEATURE_CMAF
    /* STARTUP process expects same url which was launced last, f_latest_launch_url is updated in
     * AppMgr_Launch_Application_Externally function while launching external engine applications
     */
    url_len = strlen((char*)f_latest_launch_url);
    ipc_url = f_latest_launch_url;
    APPMGR_DBG(("APPMGRStopEngine  -> calling IPCUtil_AllocateMessage... with url[%s] \n",f_latest_launch_url));
#else
    url_len = strlen((char*)url);
    ipc_url = url;
#endif

    if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
    {
        msg_len += sizeof(uint32_t);/* for unique-id */
    }
    else
    {
        msg_len += (url_len + 1);/*for url + space for null termination*/
    }

    APPMGR_DBG(("APPMGRStopEngine  -> calling IPCUtil_AllocateMessage..."));
    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    *(msg.msg_id) = APPMGR_RPC_MSG_ID_ENGINE_STOP;
    /*URL has to be checked and then appropriate value has to be sent in future*/
    IPCUtil_SerializeUint8(&msg, PROCESS_TYPE_APPLICATION);
    IPCUtil_SerializeUint16(&msg, url_len);
    if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
    {
        APPMGR_DBG(("APPMGRStopEngine -> URL Length: %d is big; using shared memory.",url_len));
        APPMGRRPC_SetUrlInSharedMemory(shm_key, APPMGR_SHARED_MEM_KEY_SIZE, &unique_key,
                                       ipc_url, url_len,APPMGR_RPC_MSG_ID_ENGINE_STOP);

        /* This is an ASYNC Call; Only unmap is done here; unlink is done by Start-Up Process */
        APPMGRRPC_UnmapSharedMemory(shm_key);
        IPCUtil_SerializeUint32(&msg, unique_key);
    }
    else
    {
        IPCUtil_SerializeString(&msg, ipc_url);
    }

    APPMGR_DBG(("APPMGRStopEngine  -> calling APISendMsgToStartUpProc with APISendMsgToStartUpProc for BROWSER process..."));
    status = APISendMsgToStartUpProc(&msg ,IPC_MSG_TYPE_ASYNC);

    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG((" APPMGRStopEngine "));

    return status;
}

STATUS APPMGRForceStopEngine(UBYTE *url)
{
    STATUS status = ERROR;
    IPCUtil_Message msg = {0};
    USHORT msg_len = 0;
    uint8_t *ipc_url = NULL;
    uint8_t shm_key [APPMGR_SHARED_MEM_KEY_SIZE] = {0};
    uint16_t url_len = 0;
    uint32_t unique_key = 0;

    APPMGR_ENTRY_DBG((" APPMGRForceStopEngine "));
    msg_len += sizeof(UBYTE);
    msg_len += sizeof(USHORT);/*for url_len*/

#ifdef FEATURE_CMAF
    /* STARTUP process expects same url which was launced last, f_latest_launch_url is updated in
     * AppMgr_Launch_Application_Externally function while launching external engine applications
     */
    url_len = strlen((char*)f_latest_launch_url);
    ipc_url = f_latest_launch_url;
    APPMGR_DBG(("APPMGRForceStopEngine  -> calling IPCUtil_AllocateMessage... with url[%s] \n",f_latest_launch_url));
#else
    url_len = strlen((char*)url);
    ipc_url = url;
#endif

    if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
    {
        msg_len += sizeof(uint32_t);/* for unique-id */
    }
    else
    {
        msg_len += (url_len + 1);/*for url + space for null termination*/
    }

    APPMGR_DBG(("APPMGRForceStopEngine  -> calling IPCUtil_AllocateMessage..."));
    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    *(msg.msg_id) = APPMGR_RPC_MSG_ID_ENGINE_FORCE_STOP;
    /*URL has to be checked and then appropriate value has to be sent in future*/
    IPCUtil_SerializeUint8(&msg, PROCESS_TYPE_APPLICATION);
    IPCUtil_SerializeUint16(&msg, url_len);
    if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
    {
        APPMGR_DBG(("APPMGRForceStopEngine -> URL Length: %d is big; using shared memory.",url_len));
        APPMGRRPC_SetUrlInSharedMemory(shm_key, APPMGR_SHARED_MEM_KEY_SIZE, &unique_key,
                                       ipc_url, url_len,APPMGR_RPC_MSG_ID_ENGINE_STOP);

        /* This is an ASYNC Call; Only unmap is done here; unlink is done by Start-Up Process */
        APPMGRRPC_UnmapSharedMemory(shm_key);
        IPCUtil_SerializeUint32(&msg, unique_key);
    }
    else
    {
        IPCUtil_SerializeString(&msg, ipc_url);
    }

    APPMGR_DBG(("APPMGRForceStopEngine  -> calling APISendMsgToStartUpProc with APISendMsgToStartUpProc for BROWSER process..."));
    status = APISendMsgToStartUpProc(&msg ,IPC_MSG_TYPE_ASYNC);

    IPCUtil_FreeMessage(&msg);
    APPMGR_EXIT_DBG((" APPMGRForceStopEngine "));

#ifdef FEATURE_CMAF
#ifdef FEATURE_OVERLAY_APP
    memset(f_app_suspended_url,0x00,sizeof(f_app_suspended_url));
    f_app_suspended_handle = APPMGR_ILLEGAL_APPLICATION_HANDLE;
    f_suspended_overlay_app_handle = NULL;
#endif
#endif
    return status;
}

STATUS APPMGRKillSupendedApplication(void)
{
    BOOLEAN is_same_url         = FALSE;
    BOOLEAN exit_flag = TRUE;
    STATUS status = ERROR;
    USHORT msg_len = 0;
    BOOLEAN launchPrevApp = TRUE;

    #ifdef FEATURE_MULTI_PROC_SYSTEM
    #ifdef FEATURE_CMAF
	#ifdef FEATURE_OVERLAY_APP
    if(f_suspended_overlay_app_handle != NULL)
    {
        APIStrCmp(f_app_suspended_url, f_overlay_app.url, &is_same_url);

        /* APPMGR_RPC_MSG_ID_APP_STOP will be sent if the last overlay app is netflix and is in suspended state or the current overlay app
        is WK and the netflix is in suspended mode */
        if(((f_overlay_app.property.engine_type == APPMGR_ENGINE_TYPE_NETFLIX) &&
            (f_overlay_app.state == APPMGR_APP_STATE_DESTROYED || f_overlay_app.state == APPMGR_APP_STATE_UNDEF)) ||
            ((is_same_url == FALSE) && (f_overlay_app.property.engine_type != APPMGR_ENGINE_TYPE_NETFLIX)))
        {

            IPCUtil_Message msg = {0};

            msg_len += sizeof(ULONG);    /* appHandle */
            msg_len += sizeof(BOOLEAN); /* launchPrevApp */
            msg_len += sizeof(BOOLEAN);

            APPMGR_DBG(("APPMGRKillSupendedApplication -> calling IPCUtil_AllocateMessage..."));

            IPCUtil_AllocateMessage(&msg, msg_len, sizeof(USHORT));
            *(msg.msg_id) = APPMGR_RPC_MSG_ID_APP_STOP;
            IPCUtil_SerializeUint32(&msg, f_app_suspended_handle);
            IPCUtil_SerializeUint32(&msg, launchPrevApp);
            IPCUtil_SerializeUint32(&msg, exit_flag);

            APPMGR_DBG(("APPMGRKillSupendedApplication -> calling APISendMsgToClient with APPMGR_RPC_MSG_ID_APP_STOP..."));
            status = APISendMsgToClient(f_suspended_overlay_app_handle, &msg, IPC_MSG_TYPE_SYNC);
            IPCUtil_FreeMessage(&msg);
        }
    }
	#endif
    #endif /* FEATURE_CMAF */
    #endif /* FEATURE_MULTI_PROC_SYSTEM */
    return status;
}
#endif

/* Called to start the supplied URL. Subsequent apps that are
*                   started will inherit the same start information, only the
*                   URL is different.Called by IPG*/
STATUS APPMGRStartApplication (APPMGR_START_DATA *start)
{
    STATUS              status = ERROR;
    APP_TAG             app_tag;
    APPMGR_CONTENT_TYPE contentType;
#ifdef FEATURE_APPSTORE
#ifdef FEATURE_NGBH_SUPPORT
    ApplicationInfo *appInfo = NULL;
#endif
#endif

    APPMGR_ENTRY_DBG((" APPMGRStartApplication "));

    APPMGRSetUserMuteStatus(TRUE);
    APPMGRClearInteractiveRunningStatus();

    if (start != NULL)
    {
        /* 1st iTV engine to be called by iPG so update some globals */
        gOSDFgArea = start->area_tag;
        gOSDBgArea = start->offscreen_area_tag;
        fProtectStillPlane = start->protect_still_plane;
        fVideoShown = start->video_shown;
        fIPGExitCallback = start->onExit;
#ifdef FEATURE_MULTI_PROC_SYSTEM
        fIPGExitCompletedCallback = start->onExitCompleted;
        /* Since there is only one EPG url, we can safely ignore
         * second time onwards */
        if (!fEpgUrl)
            fEpgUrl = APPMGRStrDup (start->szStartURL);
#endif

        f_application_launch_info.newShowURL = APPMGRStrDup (start->szStartURL);

#ifdef FEATURE_APPSTORE
#ifdef FEATURE_NGBH_SUPPORT
        appInfo = APPMGRGetEPGApplicationInfo();
        if(appInfo)
        {
            f_application_launch_info.appID = appInfo->appID;
            f_application_launch_info.providerID = appInfo->providerID;
        }
        else /*Its a local app*/
        {
            if(IsBootSequenceOver())
            {
                f_application_launch_info.appID = APPID_DEFAULT_EPG;
            }
            else
            {
                f_application_launch_info.appID = APPID_DEFAULT_PAGE;
            }
            f_application_launch_info.providerID = INVALID_ORGID;
        }
#endif
#endif

        APPMGR_DBG(("APPMGRStartApplication -> szStartURL = 0x%x, onExit = 0x%x, area_tag = 0x%x, off_area_tag = 0x%x, protect_still_plane = %d, video_shown = %d, engine_type = %d",
                    start->szStartURL, start->onExit, start->area_tag, start->offscreen_area_tag, start->protect_still_plane, start->video_shown, start->engine_type));

        APPMGR_DBG(("APPMGRStartApplication -> calling APPMGRRevertToDefaultHourGlass "));
#ifdef FEATURE_CMAF
		AppMgr_HandleEPGManifest();
#endif /*FEATURE_CMAF*/
        /* Calling this now ensures that the defaukt hour glass is used on startup of interactive */
        APPMGRRevertToDefaultHourGlass();

        APPMGR_DBG(("APPMGRStartApplication -> calling APPMGRDetermineContentType "));

        status = APPMGRDetermineContentType (start->szStartURL, NULL, &contentType);

    if(start->engine_type == APPMGR_ENGINE_TYPE_NONE)
    {
        if  ((contentType == APPMGR_CONTENT_TYPE_HTML) || (contentType == APPMGR_CONTENT_TYPE_QML))
        {
            start->engine_type = APPMGR_ENGINE_TYPE_ADVANCED;
        }
        else
        {
            start->engine_type = APPMGR_ENGINE_TYPE_LEGACY;
        }
    }

        f_application_launch_info.engineType = start->engine_type;
        start->appHandle = 0;

        if (status == OK)
        {
            f_application_launch_info.appType = contentType;
            f_application_launch_info.appHandle = start->appHandle;
            /* Check we have space on the app stack */
            if (APPMGRSpaceOnApplicationStack())
            {
#ifdef FEATURE_MULTI_PROC_SYSTEM
                IPCUtil_Message msg = {0};
                uint8_t shm_key [APPMGR_SHARED_MEM_KEY_SIZE] = {0};
                uint16_t url_len = 0;
                uint32_t unique_key = 0;
                USHORT msg_len = 0;
                BOOLEAN isExtarnal = FALSE;

                url_len = (uint16_t) strlen((char*)start->szStartURL);
                msg_len += sizeof(uint16_t);/*for url_len*/
                if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
                {
                    msg_len += sizeof(uint32_t);   /* Unique Key */
                }
                else
                {
                    msg_len += (url_len + 1);/*for url + space for null termination*/
                }
                msg_len += sizeof(uint16_t);/*for appType*/
                msg_len += sizeof(uint16_t);/*for engineType*/

                APPMGR_DBG(("APPMGRStartApplication -> calling IPCUtil_AllocateMessage..."));
                IPCUtil_AllocateMessage(&msg, msg_len, 0);

                *(msg.msg_id) = APPMGR_RPC_MSG_ID_IS_ENGINE_AVAILABLE;
                IPCUtil_SerializeUint16(&msg, url_len);
                if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
                {
                    APPMGR_DBG(("APPMGRStartApplication -> URL Length: %d is big; using shared memory.",url_len));

                    /* Msg-ID is APPMGR_RPC_MSG_ID_ENGINE_STARTUP as the same payload is used for
                       subsequently used for APPMGR_RPC_MSG_ID_ENGINE_STARTUP call. */
                    APPMGRRPC_SetUrlInSharedMemory(shm_key, APPMGR_SHARED_MEM_KEY_SIZE, &unique_key,
                                                   start->szStartURL, url_len,
                                                   APPMGR_RPC_MSG_ID_ENGINE_STARTUP);
                    /* Unmap and unlink of shared-memory is done based on APPMGR_RPC_MSG_ID_IS_ENGINE_AVAILABLE
                       response. */

                    IPCUtil_SerializeUint32(&msg, unique_key);
                }
                else
                {
                    IPCUtil_SerializeString(&msg, start->szStartURL);
                }
                IPCUtil_SerializeUint16(&msg, contentType);
                IPCUtil_SerializeUint16(&msg, start->engine_type);

                /* Check we have an engine to handle this content type */
                APPMGR_DBG(("APPMGRStartApplication -> calling APISendMsgToStartUpProc with APPMGR_RPC_MSG_ID_IS_ENGINE_AVAILABLE url : %s contentType : %d engineType : %d",start->szStartURL, contentType, start->engine_type));
                isExtarnal = APISendMsgToStartUpProc(&msg , IPC_MSG_TYPE_SYNC);
                if(isExtarnal == TRUE)
                {
                    /* This is ASYNC Call; Only Unmap is done; Unlink is done by Start-up Process*/
                    if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
                    {
                        APPMGRRPC_UnmapSharedMemory(shm_key);
                    }
                    *(msg.msg_id) = APPMGR_RPC_MSG_ID_ENGINE_STARTUP;
                    APPMGR_DBG(("APPMGRStartApplication -> calling APISendMsgToStartUpProc with APPMGR_RPC_MSG_ID_ENGINE_STARTUP url : %s contentType : %d engineType : %d",start->szStartURL, contentType, start->engine_type));
                    APISendMsgToStartUpProc(&msg ,IPC_MSG_TYPE_ASYNC);
                    IPCUtil_FreeMessage(&msg);
                }
                else
            {
                /* SYNC Call was done; Free Shared Memory */
                if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
                {
                    APPMGRRPC_FreeSharedMemory(shm_key);
                }
                IPCUtil_FreeMessage(&msg);
#endif
                APPMGR_DBG(("APPMGRStartApplication -> calling APPMGRGetApplicationTag "));

                /* Check we have an engine to handle this content type */
                status = APPMGRGetApplicationTag (contentType, start->engine_type, &app_tag);
                if (status == OK)
                {
                    /* Check the application has registered a show callback */
                    if (registeredEngines[(USHORT)app_tag].start != NULL)
                    {
                        APP_STACK_ENTRY stack_entry = {0};
                        stack_entry.externalEngine = FALSE;
                        stack_entry.tag.appTag = app_tag;
                        stack_entry.szURL = start->szStartURL;
                        stack_entry.appName = start->appName;
                        stack_entry.appType = contentType;
                        stack_entry.engineType = start->engine_type;
#ifdef FEATURE_CMAF
                        stack_entry.appHandle = start->appHandle;
#endif /* FEATURE_CMAF */

                        APPMGR_DBG(("APPMGRStartApplication -> calling push "));

                        /* Push the app */
                        status = APPMGR_Internal_Push(&stack_entry);
                        if (status == OK)
                        {
                            /* Show the app */
                            gLaunchingIAppFromWithinIApp = FALSE;

                            APPMGR_DBG(("APPMGRStartApplication -> calling start "));
#ifdef ITV_EXCLUSIVE_FONT
                            ENGAPIUnRegisterITVFonts();
                            ENGAPIRegisterEPGFonts();
#endif /* ITV_EXCLUSIVE_FONT */
                            status = (*registeredEngines[(USHORT)app_tag].start)(start->appHandle, start);
                            if (status == OK)
                            {
                                /* Update the current application tag */
                                curAppTag = app_tag;
#ifdef FEATURE_OVERLAY_APP
                                SetDefaultApplicationInfo(start, &app_tag);
#endif /* FEATURE_OVERLAY_APP */
                            }
                            else
                            {
                                APPMGR_DBG(("APPMGRStartApplication -> calling pop "));

                                /* Failed to show app, remove entry */
                                APPMGR_Internal_Pop();
                            }
                        }
                    }
                    else
                    {
                        APPMGR_ERROR_DBG(("APPMGRStartApplication -> start callback not registered, status = ERROR "));
                        status = ERROR; /* no start callback for engine!! */
                    }
                }

                if(f_application_launch_info.newShowURL != NULL)
                {
                    APPMGR_DBG(("Exiting APPMGRStartApplication  newShowURL is [%s] \n",f_application_launch_info.newShowURL));
                    APIFree(f_application_launch_info.newShowURL);
                    f_application_launch_info.newShowURL = NULL;
                }

#ifdef FEATURE_MULTI_PROC_SYSTEM
            }
#endif
            }
            else
            {
                APPMGR_ERROR_DBG(("APPMGRStartApplication -> start callback not registered, status = ERROR "));
                status = ERROR; /* no space on stack! what!! */
            }
        }
    }

    APPMGR_DBG(("APPMGRStartApplication -> status = %d ", status));

    APPMGR_EXIT_DBG((" APPMGRStartApplication "));

    return status;
}

/* Called to hide any and all iTV engines so that control may be returned to the iPG.Called by IPG */
STATUS APPMGRHide (void)
{
    STATUS  status = OK;
    APP_TAG app_tag;
    APPLICATION_TYPE apptype = A_NONE;
    APP_STACK_ENTRY *tos = NULL;
    APPMGR_APP_DESTROY_PARAMS appDestroyParams={0};
#ifdef FEATURE_MULTI_PROC_SYSTEM
    BOOLEAN exitingInternal = FALSE;
#endif
    APPMGR_ENTRY_DBG((" APPMGRHide "));

    /* Ignore this request if there are no iTV engines to hide */
    if (fAppStackLevel > TOS)
    {

        APPMGR_DBG(("APPMGRHide -> fAppStackLevel = %d ", fAppStackLevel));

        /* Descend the stack, killing apps as we go */
        /* TODO If we implement private state info for each app we
           will need to kill this for each app entry on the stack. */
        if (f_application_launch_info.newShowURL != NULL)
        {
            APIFree(f_application_launch_info.newShowURL);
            f_application_launch_info.newShowURL = NULL;
        }
        if (f_application_launch_info.nextApplicationName != NULL)
        {
            APIFree(f_application_launch_info.nextApplicationName);
            f_application_launch_info.nextApplicationName = NULL;
        }

     f_application_launch_info.appType = APPMGR_CONTENT_TYPE_UNKNOWN;
        fHidingAll = TRUE;  /* Prevent APPMGRHideComplete() from attempting to start any other engines */

        APPMGR_DBG(("APPMGRHide -> calling pop "));

        tos = APPMGR_Internal_Peek();
#ifdef FEATURE_MULTI_PROC_SYSTEM
        if(tos->externalEngine == FALSE)
        {
            exitingInternal = TRUE;
#endif /* FEATURE_MULTI_PROC_SYSTEM */
            app_tag = tos->tag.appTag;
            APPMGR_Internal_Pop();
            if (app_tag != INVALID_APP_TAG)
            {
                /* Hide the current application */
                    if (app_tag < MAX_REGISTERED_ENGINES && registeredEngines[app_tag].used == TRUE)
                {
                    APPMGR_DBG(("APPMGRHide -> calling APPMGR_Internal_hide, app_tag = %ld ", app_tag));

                    APPMGR_DBG(("APPMGRHide -> calling APPMGR_Internal_hide "));

                    appDestroyParams.appHandle = tos->appHandle;
                    appDestroyParams.launchPrevApp = TRUE;

                    APPMGR_Internal_hide(app_tag, &appDestroyParams);
                }
            }
#ifdef FEATURE_MULTI_PROC_SYSTEM
        }
        else
        {
#ifdef FEATURE_CMAF

           /* On System Events like CA Error and Signal Loss, AppEngine will call this function.
            * CMAF shuts down all the webviews running and calls StopEngine. On Stop Engine, Java EPG will be launched
            * This API kills only External engine applications
            */

            APPMGR_DBG((" Killing all apps to launch EPG "));
            APPMGR_Internal_KillEngine();
#else

            IPCUtil_Message msg = {0};
            USHORT msg_len = 0;
            ULONG appHandle = tos->appHandle;
            BOOLEAN launchPrevApp = TRUE; /*set to TRUE to trigger launching another application after current application STOP*/
#ifdef ENABLE_LP64_SUPPORT
            msg_len += sizeof(uintptr_t);    /* appHandle */
#else
            msg_len += sizeof(ULONG);    /* appHandle */
#endif /* ENABLE_LP64_SUPPORT*/
            msg_len += sizeof(BOOLEAN); /* launchPrevApp */

            APPMGR_DBG(("APPMGRHide -> calling IPCUtil_AllocateMessage..."));
            IPCUtil_AllocateMessage(&msg, msg_len, sizeof(USHORT));
            *(msg.msg_id) = APPMGR_RPC_MSG_ID_APP_STOP;
            APPMGR_DBG(("APPMGRHide -> calling APISendMsgToClient with APPMGR_RPC_MSG_ID_APP_STOP... for appHandle[%d] launchPrevApp[%d] ",appHandle, launchPrevApp));
#ifdef ENABLE_LP64_SUPPORT
            IPCUtil_SerializeUintptr_t(&msg, appHandle);
#else
            IPCUtil_SerializeUint32(&msg, appHandle);
#endif /* ENABLE_LP64_SUPPORT*/

            IPCUtil_SerializeUint32(&msg, launchPrevApp);

            status = APISendMsgToClient(tos->tag.tag, &msg, IPC_MSG_TYPE_SYNC);
            IPCUtil_FreeMessage(&msg);
#ifdef FEATURE_CMAF
            if(status == OK )
            {
                APPMGR_SetApplicationState(appHandle, ApplicationStateStopped);
            }
#endif

#endif
            fAppfinished = TRUE;
            previousURL = APPMGRStrDup(tos->szURL);
        }
#endif /* FEATURE_MULTI_PROC_SYSTEM */

        while (fAppStackLevel != TOS)
        {
            APPMGR_DBG(("APPMGRHide -> calling pop "));
               APPMGR_Internal_Pop();
        }

        /* If Interactive is shutting down, check if ReturnPath is already connected.
            Only if connected, close it.
        */
        APPMGRInvokeOperation(APPMGR_CB_GET_APPLICATION_TYPE, &apptype);

#ifdef RETURN_PATH_SUPPORTED
        if( apptype != A_EPG )
        {
            APPMGR_DBG(("APPMGRHide -> Interactive shutting down"));
#ifndef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
            if(APIGetPSTNConnectionStatus() || APIGetPSTNRequestStatus())
            {
                APPMGR_DBG(("APPMGRHide -> Interactive has used and not closed pstn"));
                APIOfsCloseConnection();

                APPMGRInvokeOperation(APPMGR_CB_CONFIGURE_PSTN,NULL);
            }
            APISetPSTNConnectionStatus(FALSE);
            APISetPSTNRequestStatus(FALSE);
#endif
        }
#endif /* RETURN_PATH_SUPPORTED */

        APPMGRInvokeOperation(APPMGR_CB_RETURNPATH, NULL); /*ULive00867950 */
        APPMGR_DBG(("APPMGRHide -> calling APPMGRRevertToDefaultHourGlass "));

        APPMGRRevertToDefaultHourGlass();   /* Revert to default hour glass on exit of this interactive session */

        APPMGR_DBG(("APPMGRHide -> calling APPMGRSetInteractiveRunningStatus(FALSE) "));

        /* Pass control of fullscreen OSD to the Core */
        APPMGRSetInteractiveRunningStatus(FALSE);
    }
#if (defined FEATURE_MULTIPLE_SURFACE_PLANES || defined FEATURE_MULTIPLE_SURFACE_CANVAS)

        APPMGR_DBG(("APPMGRHide : Destroying Plane\n"));
        APPMGRInvokeOperation(APPMGR_CB_REQUEST_DESTROY_OSD,NULL);
        gOSDFgArea = NULL;
        gOSDBgArea = NULL;
#endif
#ifdef FEATURE_MULTI_PROC_SYSTEM
    if(exitingInternal == TRUE)
    {
        if (fIPGExitCompletedCallback != NULL)
        {
            APPMGR_DBG(("APPMGRHide -> calling registered exitCompleted callback"));
            (*fIPGExitCompletedCallback)();
        }
    }
#endif /* FEATURE_MULTI_PROC_SYSTEM */

    APPMGR_DBG(("APPMGRHide -> status = %d ", status));

    APPMGR_EXIT_DBG((" APPMGRHide "));

    return status;
}

/*   Called to inform App Manager that the (possibly asynchronous) hide call has completed.Called by iTV engine.*/
void APPMGRHideComplete(APPMGR_ApplicationHandle appHandle, APPMGR_APP_DESTROY_PARAMS *appDestroyParams)
{
    APP_TAG             app_tag;
    APPMGR_CONTENT_TYPE contentType;
    STATUS              status = ERROR;
    APPMGR_START_DATA   start;
    APP_STACK_ENTRY     *tos;
#ifdef FEATURE_CMAF
   APPMGR_Request_Reply_Data            replyData = {0};
#endif

    APPMGR_ENTRY_DBG((" APPMGRHideComplete "));

    /* Do we have a pending show request to deal with? This will be the case if
       iTV engine A has called APPMGRShow() to chain in a new iTV engine B. */

       DestroyPlanes();
    if (f_application_launch_info.newShowURL != NULL)
    {
        APPMGR_DBG(("APPMGRHideComplete -> calling APPMGRDetermineContentType for f_application_launch_info.newShowURL = %s",f_application_launch_info.newShowURL));

        if(f_application_launch_info.appType == APPMGR_CONTENT_TYPE_UNKNOWN)
        {
           status = APPMGRDetermineContentType (f_application_launch_info.newShowURL, NULL, &contentType);
        }
        else
        {
           contentType = f_application_launch_info.appType;
           status = OK;
        }

        if (status == OK)
        {

#ifdef FEATURE_MULTI_PROC_SYSTEM
        IPCUtil_Message msg = {0};
        uint8_t shm_key [APPMGR_SHARED_MEM_KEY_SIZE] = {0};
        uint16_t url_len = 0;
        uint32_t unique_key = 0;
        USHORT msg_len = 0;

        url_len = (uint16_t) strlen((char*)f_application_launch_info.newShowURL);
        msg_len += sizeof(USHORT);/*for url_len*/
        if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
        {
            msg_len += sizeof(uint32_t);   /* Unique Key */
        }
        else
        {
            msg_len += (url_len + 1);/*for url + space for null termination*/
        }
        msg_len += sizeof(USHORT);/*for appType*/
        msg_len += sizeof(USHORT);/*for engineType*/

        APPMGR_DBG(("APPMGRHideComplete -> calling IPCUtil_AllocateMessage..."));
        IPCUtil_AllocateMessage(&msg, msg_len, 0);

        *(msg.msg_id) = APPMGR_RPC_MSG_ID_IS_ENGINE_AVAILABLE;
        IPCUtil_SerializeUint16(&msg, url_len);
        if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
        {
            APPMGR_DBG(("APPMGRHideComplete -> URL Length: %d is big; using shared memory.",url_len));

            /* Msg-ID is APPMGR_RPC_MSG_ID_ENGINE_STARTUP as the same payload is used for
               subsequently used for APPMGR_RPC_MSG_ID_ENGINE_STARTUP call. */
            APPMGRRPC_SetUrlInSharedMemory(shm_key, APPMGR_SHARED_MEM_KEY_SIZE, &unique_key,
                                           f_application_launch_info.newShowURL, url_len,
                                           APPMGR_RPC_MSG_ID_ENGINE_STARTUP);
            /* Unmap and unlink of url shared-memory is done based on APPMGR_RPC_MSG_ID_IS_ENGINE_AVAILABLE
               response. */

            IPCUtil_SerializeUint32(&msg, unique_key);
        }
        else
        {
            IPCUtil_SerializeString(&msg, f_application_launch_info.newShowURL);
        }
        IPCUtil_SerializeUint16(&msg, contentType);
        IPCUtil_SerializeUint16(&msg, f_application_launch_info.engineType);
        if(APISendMsgToStartUpProc(&msg , IPC_MSG_TYPE_SYNC) == TRUE)
        {
            if (fClearAppStack)
            {
                while (fAppStackLevel != TOS)
                {
                    APPMGR_Internal_Pop();
                }
                fClearAppStack = FALSE;
            }

            /* This is ASYNC Call; Only Unmap is done; Unlink is done by Start-up Process*/
            if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
            {
                APPMGRRPC_UnmapSharedMemory(shm_key);
            }
            *(msg.msg_id) = APPMGR_RPC_MSG_ID_ENGINE_STARTUP;
            APPMGR_DBG(("APPMGRHideComplete -> calling APISendMsgToStartUpProc with msgid : %d URL : %s , appType : %d, enginetype : %d",APPMGR_RPC_MSG_ID_ENGINE_STARTUP,f_application_launch_info.newShowURL , contentType, f_application_launch_info.engineType));
            APISendMsgToStartUpProc(&msg ,IPC_MSG_TYPE_ASYNC);
            IPCUtil_FreeMessage(&msg);
        }
        else
        {
            /* SYNC Call was done; Free Shared Memory */
            if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
            {
                APPMGRRPC_FreeSharedMemory(shm_key);
            }
            IPCUtil_FreeMessage(&msg);
#endif /* FEATURE_MULTI_PROC_SYSTEM */
            APPMGR_DBG(("APPMGRHideComplete -> calling APPMGRGetApplicationTag "));

            /* Check we have an engine to handle this content type */
            status = APPMGRGetApplicationTag (contentType, f_application_launch_info.engineType, &app_tag);
            if (status == OK)
            {
                /* Check the application has registered a start callback */
                if (registeredEngines[(USHORT)app_tag].start != NULL)
                {
                    APP_STACK_ENTRY stack_entry = {0};
                    stack_entry.externalEngine = FALSE;
                    stack_entry.tag.appTag = app_tag;
                    stack_entry.szURL = f_application_launch_info.newShowURL;
                    stack_entry.appName = f_application_launch_info.nextApplicationName;
                    stack_entry.appType = f_application_launch_info.appType;
                    stack_entry.engineType = f_application_launch_info.engineType;
#ifdef FEATURE_NGBH_SUPPORT
                    stack_entry.appID = f_application_launch_info.appID;
                    stack_entry.providerID = f_application_launch_info.providerID;
                    stack_entry.extraInfo = f_application_launch_info.extraInfo;
#endif
                    /* push the appHandle into stack, so that it will be available in stack during exit of app */
                    stack_entry.appHandle = f_application_launch_info.appHandle;

                    APPMGR_DBG(("APPMGRHideComplete ->  fClearAppStack = %d, fAppStackLevel = %d", fClearAppStack, fAppStackLevel));

                    if (fClearAppStack)
                    {
                        while (fAppStackLevel != TOS)
                        {
                            APPMGR_Internal_Pop();
                        }
                        fClearAppStack = FALSE;
                    }

                    APPMGR_DBG(("APPMGRHideComplete ->  calling push for f_application_launch_info.newShowURL = %s", f_application_launch_info.newShowURL ));

                    GetOSDTags( app_tag );
                    /* Push the app */
                    status = APPMGR_Internal_Push(&stack_entry);
                    if (status == OK)
                    {
                        /* Show the app */
                        start.szStartURL = f_application_launch_info.newShowURL;
                        start.area_tag = appmgr_osd_info.fg_area;
                        start.offscreen_area_tag = appmgr_osd_info.bg_area;
                        start.onscreen_plane_id = appmgr_osd_info.fg_plane_id;
                        start.offscreen_plane_id = appmgr_osd_info.bg_plane_id;

                        start.protect_still_plane = fProtectStillPlane;
                        start.video_shown = fVideoShown;
                        start.is_overlay_app = FALSE;
                        start.engine_type = f_application_launch_info.engineType;
                        start.appName = f_application_launch_info.nextApplicationName;
#ifdef FEATURE_NGBH_SUPPORT
                        start.extraInfo = f_application_launch_info.extraInfo;
#endif
                        start.appHandle = f_application_launch_info.appHandle; /*appHandle passed to the registered engine start callback */

                        gLaunchingIAppFromWithinIApp = TRUE;

                        APPMGR_DBG(("APPMGRHideComplete -> calling start, szStartURL = 0x%x, area_tag = 0x%x, off_area_tag = 0x%x, protect_still_plane = %d, video_shown = %d",
                                    start.szStartURL, start.area_tag,
                                    start.offscreen_area_tag, start.protect_still_plane, start.video_shown));

#ifdef ITV_EXCLUSIVE_FONT
                        ENGAPIUnRegisterEPGFonts();
                        status = ENGAPIRegisterITVFonts();
                        if(status == OK)
                        {
                            status = (*registeredEngines[(USHORT)app_tag].start)(start.appHandle, &start);
                        }
#else
                        status = (*registeredEngines[(USHORT)app_tag].start)(start.appHandle, &start);
#endif /* ITV_EXCLUSIVE_FONT */
                        if (status == OK)
                        {
                            /* Update the current application tag */
                            curAppTag = app_tag;
#ifdef FEATURE_CMAF
                            /*Update launched application state to Running and focus to TRUE */
                            if(start.appHandle != 0 )
                            {
                                APPMGR_SetApplicationState(start.appHandle,ApplicationStateRunning);
                                APPMGR_SetApplicationFocus(start.appHandle,TRUE);
                                APPMGR_SetApplicationVisibility(start.appHandle,ApplicationVisibilityShown);
                                APPMGR_DBG(("APPMGRHideComplete updated appHandle[%d] with State[%d] and Focus to TRUE  ",start.appHandle, ApplicationStateRunning ));
                            }
#endif
                        }
                        else
                        {
                            APPMGR_ERROR_DBG(("APPMGRHideComplete -> failed to show app, calling pop "));

                            /* Failed to show app, remove entry */
                            APPMGR_Internal_Pop();
                            DestroyPlanes();
                        }
#ifdef FEATURE_CMAF
                        /* Send launch request status Notification to registred engine */
                        if(OK == APPMGR_ListGetRequestId(&replyData.requestId))
                        {
                            replyData.appHandle = start.appHandle;
                            replyData.status = status;
                            APPMGR_Internal_SendCMAFRequestStatus(NULL, APPMGR_CMAF_Launch_Request, &replyData);
                        }
#endif
                    }
                    else /* Push failed - freeup the planes*/
                    {
                        DestroyPlanes();
                    }
                }
                else
                {
                    APPMGR_ERROR_DBG(("APPMGRHideComplete -> start callback not registered, status = ERROR "));
                    status = ERROR; /* new engine has no start callback!! */
            }
        }
        APIFree(f_application_launch_info.newShowURL);
        f_application_launch_info.newShowURL = NULL;
    APIFree(f_application_launch_info.nextApplicationName);
    f_application_launch_info.nextApplicationName = NULL;
    f_application_launch_info.appType = APPMGR_CONTENT_TYPE_UNKNOWN;
    start.appName = NULL;
        f_application_launch_info.engineType = APPMGR_ENGINE_TYPE_NONE;
#ifdef FEATURE_NGBH_SUPPORT
        f_application_launch_info.appID = 0;
        f_application_launch_info.providerID = 0;
        if(f_application_launch_info.extraInfo)
        {
            APPMGR_DBG(("HideComplete -> freeing extraInfo = %s \n", f_application_launch_info.extraInfo));
            APIFree(f_application_launch_info.extraInfo);
            f_application_launch_info.extraInfo = NULL;
        }
#endif
#ifdef FEATURE_MULTI_PROC_SYSTEM
        }
#endif
    }
    }
    else if (!fHidingAll)
    {
        /* No pending URL to show and wer'e not hiding all interactive application
           engines (APPMGRHide has not been called) means that the current app has
           just been hidden and control is returning to the previous app on the stack */

        APPMGR_DBG(("APPMGRHideComplete -> calling peek since fHidingAll == FALSE"));

        tos = APPMGR_Internal_Peek();
        if (tos != NULL)
        {
#ifdef FEATURE_MULTI_PROC_SYSTEM
            if(tos->externalEngine == TRUE)
            {
                IPCUtil_Message msg = {0};
                uint8_t shm_key [APPMGR_SHARED_MEM_KEY_SIZE] = {0};
                uint16_t url_len = 0;
                uint32_t unique_key = 0;
                USHORT msg_len = 0;

#ifdef ENGINE_COEXISTENCE_ALLOWED
                ApplicationInfo *appInfo=NULL;
#endif
                url_len = (uint16_t) strlen((char*)tos->szURL);
                msg_len += sizeof(USHORT);/*for url_len*/
                if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
                {
                    msg_len += sizeof(uint32_t);/*for Unique-key */
                }
                else
                {
                    msg_len += (url_len + 1);/*for url + space for null termination*/
                }
                msg_len += sizeof(USHORT);/*for appType*/
                msg_len += sizeof(USHORT);/*for engineType*/

                GetOSDTags( (APP_TAG)tos->tag.tag );

                /* Show the app */
                gOSDFgArea = appmgr_osd_info.fg_area;
                gOSDBgArea = appmgr_osd_info.bg_area;

                APPMGR_DBG(("APPMGRHideComplete -> calling IPCUtil_AllocateMessage..."));
                IPCUtil_AllocateMessage(&msg, msg_len, 0);

                *(msg.msg_id) = APPMGR_RPC_MSG_ID_IS_ENGINE_AVAILABLE;
                IPCUtil_SerializeUint16(&msg, url_len);
                if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
                {
                    APPMGR_DBG(("APPMGRHideComplete -> URL Length: %d is big; using shared memory.",url_len));

                    /* Msg-ID is APPMGR_RPC_MSG_ID_ENGINE_STARTUP as the same payload is used for
                       subsequently used for APPMGR_RPC_MSG_ID_ENGINE_STARTUP call. */
                    APPMGRRPC_SetUrlInSharedMemory(shm_key, APPMGR_SHARED_MEM_KEY_SIZE, &unique_key,
                                                   tos->szURL, url_len,
                                                   APPMGR_RPC_MSG_ID_ENGINE_STARTUP);
                    /* Unmap and unlink of shared-memory is done based on APPMGR_RPC_MSG_ID_IS_ENGINE_AVAILABLE
                       response. */
                    IPCUtil_SerializeUint32(&msg, unique_key);
                }
                else
                {
                    IPCUtil_SerializeString(&msg, tos->szURL);
                }
                IPCUtil_SerializeUint16(&msg, tos->appType);
                IPCUtil_SerializeUint16(&msg, tos->engineType);

#ifdef ENGINE_COEXISTENCE_ALLOWED
                APPMGR_ListGetApplication(tos->appHandle,&appInfo);

                if(appInfo!=NULL && appInfo->appState != ApplicationStateRunning  )
                {
#endif

                    APPMGR_DBG(("STARTUP APPMGRHideComplete -> calling APISendMsgToStartUpProc with msgid : %d URL : %s , appType : %d, enginetype : %d",APPMGR_RPC_MSG_ID_IS_ENGINE_AVAILABLE,tos->szURL , tos->appType, tos->engineType));
                    if(APISendMsgToStartUpProc(&msg , IPC_MSG_TYPE_SYNC) == TRUE)
                    {
                        /* This is ASYNC Call; Only Unmap is done; Unlink is done by Start-up Process*/
                        if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
                        {
                            APPMGRRPC_UnmapSharedMemory(shm_key);
                        }

                        *(msg.msg_id) = APPMGR_RPC_MSG_ID_ENGINE_STARTUP;
                        APISendMsgToStartUpProc(&msg ,IPC_MSG_TYPE_ASYNC);
                    }
                    else
                    {
                        /* SYNC Call was done; Free Shared Memory */
                        if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
                        {
                            APPMGRRPC_FreeSharedMemory(shm_key);
                        }
                    }
#ifdef ENGINE_COEXISTENCE_ALLOWED
                }
                else
                {
                    if(appInfo!=NULL)
                    {

                        APPMGR_DBG(("APPMGRHideComplete application in running state not launching again appHandle[%d] appState[%d] visbility[%d] ",tos->appHandle,appInfo->appState,appInfo->visibility));

                        status |= DavinciService_setClientVisibility(tos->gfx_clnt_hndl, TRUE);
                        APPMGR_DBG(("APPMGRHideComplete calling DavinciService_setClientVisibility with gfx_clnt_hndl[%d] visiblity as TRUE return status[%d]",tos->gfx_clnt_hndl, status));

                        status |= APPMGR_Server_AppShowView(tos->appHandle, FALSE);
                        APPMGR_DBG(("APPMGRHideComplete calls APPMGR_Server_AppShowView returns with status[%d] for apphandle[%d] stack[FALSE] ",status, tos->appHandle));

                    }
                    else
                    {
                        APPMGR_DBG(("APPMGRHideComplete failed to get appinfo"));
                    }
                }
#endif
                IPCUtil_FreeMessage(&msg);
            }
            else
            {
#endif /* FEATURE_MULTI_PROC_SYSTEM */
                if (registeredEngines[(USHORT)tos->tag.appTag].start != NULL)
                {
                    GetOSDTags( (APP_TAG)tos->tag.appTag );

                    /* Show the app */
                    start.szStartURL = tos->szURL;
                    start.area_tag = appmgr_osd_info.fg_area;
                    start.offscreen_area_tag = appmgr_osd_info.bg_area;
                    start.onscreen_plane_id = appmgr_osd_info.fg_plane_id;
                    start.offscreen_plane_id = appmgr_osd_info.bg_plane_id;

                    start.protect_still_plane = fProtectStillPlane;
                    start.video_shown = fVideoShown;
                    start.is_overlay_app = FALSE;
                        start.engine_type = registeredEngines[(USHORT)tos->tag.appTag].engineType;
                    start.appName = tos->appName;
                    start.appHandle = tos->appHandle;

#ifdef FEATURE_NGBH_SUPPORT
                    start.extraInfo = tos->extraInfo;
#endif
                    gLaunchingIAppFromWithinIApp = TRUE;

                    APPMGR_DBG(("APPMGRHideComplete -> calling start, szStartURL = 0x%x, onExit = 0x%x,  area_tag = 0x%x, off_area_tag = 0x%x, protect_still_plane = %d, video_shown = %d",
                                start.szStartURL, start.onExit, start.area_tag,
                                start.offscreen_area_tag, start.protect_still_plane, start.video_shown));

                    status = (*registeredEngines[(USHORT)tos->tag.appTag].start)(start.appHandle, &start);
                    if (status == OK)
                    {
                        /* Update the current application tag */
                        curAppTag = tos->tag.appTag;
#ifdef FEATURE_CMAF
                        if(start.appHandle != 0 )
                        {
                            /*Update launched application state to Running and focus to TRUE */
                            APPMGR_SetApplicationState(start.appHandle,ApplicationStateRunning);
                            APPMGR_SetApplicationFocus(start.appHandle,TRUE);
                            APPMGR_SetApplicationVisibility(start.appHandle,ApplicationVisibilityShown);
                            APPMGR_DBG(("APPMGRHideComplete updated appHandle[%d] with State[%d] and Focus to TRUE  ",start.appHandle, ApplicationStateRunning ));
                        }
#endif

                    }

#ifdef FEATURE_CMAF
                    /* Send launch request status Notification to registred engine */
                    if(OK == APPMGR_ListGetRequestId(&replyData.requestId) )
                    {
                        replyData.appHandle = start.appHandle;
                        replyData.status = status;
                        APPMGR_Internal_SendCMAFRequestStatus(NULL, APPMGR_CMAF_Launch_Request, &replyData);
                    }
#endif
                }
#ifdef FEATURE_MULTI_PROC_SYSTEM
            }
#endif
        }
        else
        {
            APPMGR_ERROR_DBG(("APPMGRHideComplete -> start callback not registered, status = ERROR "));
            status = ERROR; /* no start callback. my head hurts */
        }
    }
    else if (fHidingAll)
    {
        /* just reset the flag */
        fHidingAll = FALSE;
    }

    APPMGR_EXIT_DBG((" APPMGRHideComplete "));
}

#if !defined(FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION) || defined(WIN32)
/*  Called to inform App Manager that an iTV engine has finished executing. Called by iTV Engine */
STATUS APPMGRApplicationFinished (BOOLEAN exitAllInteractive)
{
    APP_TAG             app_tag;
    STATUS              status = OK;
    APP_STACK_ENTRY *tos = NULL;
    APPMGR_APP_DESTROY_PARAMS appDestroyParams ={0};
    LOCK_APPMGR_MUTEX;

    APPMGR_ENTRY_DBG((" APPMGRApplicationFinished "));
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
    APPMGR_DBG(("calling ApplicationExitInteractive with exitAllInteractive[%d] ",exitAllInteractive));
    ApplicationExitInteractive();
#else
    if ((fAppStackLevel==0) || (exitAllInteractive))
    {
        /* This is the last app left on the stack, OR an iTV engine has decided that
           control needs to return directly to the iPG so inform the iPG that it will be
           regaining control shortly. When the iPG has recovered, it will call
           APPMGRHide() that will cause this last iTV engine to be killed. */
        if (fIPGExitCallback != NULL)
        {
            APPMGR_DBG(("APPMGRApplicationFinished -> calling registered exit callback, fAppStackLevel = %d, exitAllInteractive = %d ",
                            fAppStackLevel, exitAllInteractive));

            (*fIPGExitCallback)();
        }
    }
    else
    {
        APPMGR_DBG(("APPMGRApplicationFinished -> calling pop "));

        /* Hide the application @ TOS */
        tos = APPMGR_Internal_Peek();
        if((tos != NULL))
        {

#ifdef FEATURE_MULTI_PROC_SYSTEM
            if(tos->externalEngine == TRUE)
            {
                IPCUtil_Message msg = {0};
                USHORT msg_len = 0;
                ULONG appHandle = tos->appHandle;
                BOOLEAN launchPrevApp = TRUE; /*set to TRUE to trigger launching another application after current application STOP*/
#ifdef ENABLE_LP64_SUPPORT
                msg_len += sizeof(uintptr_t);    /* appHandle */
#else
                msg_len += sizeof(ULONG);    /* appHandle */
#endif /* ENABLE_LP64_SUPPORT */
                msg_len += sizeof(BOOLEAN); /* launchPrevApp */


                APPMGR_DBG(("APPMGRApplicationFinished -> calling IPCUtil_AllocateMessage..."));
                IPCUtil_AllocateMessage(&msg, msg_len, sizeof(USHORT));
                *(msg.msg_id) = APPMGR_RPC_MSG_ID_APP_STOP;
#ifdef ENABLE_LP64_SUPPORT
                IPCUtil_SerializeUintptr_t(&msg, appHandle);
#else
                IPCUtil_SerializeUint32(&msg, appHandle);
#endif /* ENABLE_LP64_SUPPORT */

                IPCUtil_SerializeUint32(&msg, launchPrevApp);

                APPMGR_DBG(("APPMGRApplicationFinished -> calling APISendMsgToClient with APPMGR_RPC_MSG_ID_APP_STOP... for appHandle[%d] launchPrevApp[%d] ",appHandle, launchPrevApp));

                status = APISendMsgToClient(tos->tag.tag, &msg, IPC_MSG_TYPE_SYNC);
                fAppfinished = TRUE;
                previousURL = APPMGRStrDup(tos->szURL);
#ifdef FEATURE_CMAF
                if(status == OK )
                {
                    APPMGR_SetApplicationState(tos->appHandle, ApplicationStateStopped);
                }
#endif

                APPMGR_Internal_Pop();
                IPCUtil_FreeMessage(&msg);
            }
            else
#endif  /* FEATURE_MULTI_PROC_SYSTEM */

            {
                app_tag = tos->tag.appTag;

                appDestroyParams.appHandle = tos->appHandle;
                appDestroyParams.launchPrevApp = TRUE;
                APPMGR_Internal_Pop();
                APPMGR_Internal_hide(app_tag, &appDestroyParams);
            }
        }
    }
#endif /* FEATURE_CMAF_2_0  FEATURE_JVM_FOR_CMAF*/
    APPMGR_DBG(("APPMGRApplicationFinished -> status = %d ", status));

    APPMGR_EXIT_DBG((" APPMGRApplicationFinished "));
    UNLOCK_APPMGR_MUTEX;

    return status;
}
#endif /*FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION*/

/*   Called to redraw the application screen (e.g. after change of line standard).Called by IPG*/
STATUS APPMGRRedrawApplication (TAG areaTag, TAG offscreenAreaTag)
{
    STATUS status = ERROR;
    APPMGR_APP_REDRAW_PARAMS reDrawParams = {0};

    APPMGR_ENTRY_DBG((" APPMGRRedrawApplication "));

    if (curAppTag!=INVALID_APP_TAG)
    {
        if (registeredEngines[(USHORT)curAppTag].used == TRUE)
        {
            if (registeredEngines[(USHORT)curAppTag].redraw != NULL)
            {

                APPMGR_DBG(("APPMGRRedrawApplication -> calling redraw, areaTag = 0x%x, offscreenAreaTag = 0x%x ",
                                areaTag, offscreenAreaTag));
          reDrawParams.areaTag = areaTag;
          reDrawParams.offscreenAreaTag = offscreenAreaTag;

                status = (*registeredEngines[(USHORT)curAppTag].redraw)(&reDrawParams);
            }
        }
    }

    APPMGR_DBG(("APPMGRRedrawApplication -> status = %d ", status));

    APPMGR_EXIT_DBG((" APPMGRRedrawApplication "));

    return status;
}

/* Get the state of the iTV Engine.Called by IPG*/
STATUS APPMGRGetApplicationState (APPMGR_APPLICATION_STATE *state)
{
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRGetApplicationState "));

    if (curAppTag==INVALID_APP_TAG) /* No valid app launched so assume idle */
    {
        *state = APPMGR_APPLICATION_STATE_IDLE;
    }
    else
    {
        if (registeredEngines[(USHORT)curAppTag].used == TRUE)
        {
            if (registeredEngines[(USHORT)curAppTag].state != NULL)
            {
                APPMGR_DBG(("APPMGRGetApplicationState -> calling state"));

                status = (*registeredEngines[(USHORT)curAppTag].state)(0, state);
            }
        }
    }

    APPMGR_DBG(("APPMGRGetApplicationState -> state = 0x%x, status = %d ", *state, status));

    APPMGR_EXIT_DBG((" APPMGRGetApplicationState "));

    return status;
}

/* Get the version string of specified iTV Engine. Called by IPG*/
STATUS APPMGRGetApplicationVersion (APP_TAG appTag, UBYTE **version)
{
    STATUS status = ERROR;
    APPMGR_ENTRY_DBG((" APPMGRGetApplicationVersion "));

    if (registeredEngines[(USHORT)appTag].used == TRUE)
    {
        if (registeredEngines[(USHORT)appTag].version != NULL)
        {
            APPMGR_DBG(("APPMGRGetApplicationVersion -> calling version"));

            status = (*registeredEngines[(USHORT)appTag].version)(version);
        }
    }

    APPMGR_DBG(("APPMGRGetApplicationState -> version = 0x%x, status = %d ", **version, status));

    APPMGR_EXIT_DBG((" APPMGRGetApplicationVersion "));

    return status;
}

/*  Obtain last known iTV Engine error state Called by IPG*/
STATUS APPMGRGetApplicationErrorCode (USHORT *errorCode)
{
    STATUS status = ERROR;
    APPMGR_APP_ERROR_CODE_PARAMS errorCodeParams = {0};

    APPMGR_ENTRY_DBG((" APPMGRGetApplicationErrorCode "));

    if (curAppTag==INVALID_APP_TAG) /* No valid app launched so assume error free */
    {
        *errorCode = APPMGR_ERROR_NONE;
    }
    else
    {
        if (registeredEngines[(USHORT)curAppTag].used == TRUE)
        {
            if (registeredEngines[(USHORT)curAppTag].errorCode != NULL)
            {
                APPMGR_DBG(("APPMGRGetApplicationErrorCode -> calling errorcode"));
          errorCodeParams.appHandle = 0;
          errorCodeParams.errorCode = errorCode;

                status = (*registeredEngines[(USHORT)curAppTag].errorCode)(0, &errorCodeParams);
            }
        }
    }

    APPMGR_DBG(("APPMGRGetApplicationErrorCode -> errorcode = %d, status = %d ", *errorCode, status));

    APPMGR_EXIT_DBG((" APPMGRGetApplicationErrorCode "));

    return status;
}

/*  The owner application should call this on EV_OFS_TRIGGER events
*                   to allow the iTV Engine to add a new trigger. Called by IPG*/
STATUS APPMGRHandleTriggerEvent (ULONG event, void *payload)
{
    STATUS status = ERROR;
    APPMGR_APP_TRIGGER_PARAMS triggerParams = {0};
    APPMGR_ENTRY_DBG((" APPMGRHandleTriggerEvent "));

    if (curAppTag!=INVALID_APP_TAG)
    {
        if (registeredEngines[(USHORT)curAppTag].used == TRUE)
        {
            if (registeredEngines[(USHORT)curAppTag].handleTrigger != NULL)
            {
                APPMGR_DBG(("APPMGRHandleTriggerEvent -> calling handletrigger, event = %ld",
                                event));
          triggerParams.event = event;
          triggerParams.payload = payload;

                status = (*registeredEngines[(USHORT)curAppTag].handleTrigger)(&triggerParams);

            }
        }
    }

    APPMGR_DBG(("APPMGRGetApplicationErrorCode -> status = %d ", status));

    APPMGR_EXIT_DBG((" APPMGRHandleTriggerEvent "));

    return status;
}

/* Enquire on whether there is any space on the application stack
*                   to enable another application to be launched. Called by iTV Engine*/

BOOLEAN APPMGRSpaceOnApplicationStack(void)
{
    int i = 0;
    /*
     * Fix for CQ#101233. T-Sky is using transition between java iApps.
     * Applications fail to load once application stack is full.
     */

    APPMGR_ENTRY_DBG((" APPMGRSpaceOnApplicationStack "));
    if (fAppStackLevel == MAX_APPLICATION_STACK_DEPTH-1)
    {
        APIFree (appStack[0].szURL);
     if(appStack[0].appName != NULL)
     {
            APIFree (appStack[0].appName);
     }
        for (i = 1; i < MAX_APPLICATION_STACK_DEPTH; i++)
        {
            appStack[i-1].szURL = appStack[i].szURL;
            appStack[i-1].appName = appStack[i].appName;
#ifdef FEATURE_MULTI_PROC_SYSTEM
            appStack[i-1].externalEngine = appStack[i].externalEngine;
            if(appStack[i-1].externalEngine == TRUE)
            {
                appStack[i-1].tag.tag = appStack[i].tag.tag;
            }
            else
#endif /* FEATURE_MULTI_PROC_SYSTEM */

            {
                appStack[i-1].tag.appTag = appStack[i].tag.appTag;
            }
            appStack[i-1].gfx_clnt_hndl = appStack[i].gfx_clnt_hndl;
        }
        appStack[MAX_APPLICATION_STACK_DEPTH-1].szURL = NULL;
        appStack[MAX_APPLICATION_STACK_DEPTH-1].appName = NULL;
        fAppStackLevel--;
    }
    /* Return TRUE if space on app stack for push */
    /* TOS is (MAX_APPLICATION_STACK_DEPTH-1). In order to push the current
       stack depth must be < TOS */
    APPMGR_DBG(("APPMGRSpaceOnApplicationStack -> fAppStackLevel = %d ", fAppStackLevel));

    APPMGR_EXIT_DBG((" APPMGRSpaceOnApplicationStack "));

    return (BOOLEAN)(fAppStackLevel < MAX_APPLICATION_STACK_DEPTH-1);
}

/*  Recreates the OSD (request epg to do the same).Updates the OSD flags.*/

STATUS APPMGRRecreateOsd(USHORT u16DispResolution, TAG *onScreenArea, TAG *offScreenArea)
{
    STATUS      status = ERROR;
    APPMGR_CB_REQUEST_RECREATE_OSD_DATA  rTempData;

    APPMGR_ENTRY_DBG((" APPMGRRecreateOsd "));

    rTempData.u16DisplayResolution = u16DispResolution;

    APPMGR_DBG(("APPMGRRecreateOsd -> calling APPMGRInvokeOperation(APPMGR_CB_REQUEST_RECREATE_OSD), u16DispResolution = %d",
            u16DispResolution));

    status = APPMGRInvokeOperation(APPMGR_CB_REQUEST_RECREATE_OSD, &rTempData);

    if (OK == status)
    {
        *onScreenArea  = rTempData.rNewAreaTag;
        *offScreenArea = rTempData.rNewOffScreenAreaTag;

        gOSDFgArea = rTempData.rNewAreaTag;
        gOSDBgArea = rTempData.rNewOffScreenAreaTag;

        APPMGR_DBG(("APPMGRRecreateOsd -> status = %d, gOSDFgArea = 0x%x, gOSDBgArea = 0x%x ",
                status, gOSDFgArea, gOSDBgArea));
#ifdef WIN32
     {
        /* Updating the simulator with the recreated OSD dimension */
        extern void UpdateSimulatorInputDimension();
        UpdateSimulatorInputDimension();
     }
#endif
#ifdef FEATURE_ANIMAGIK
        APPMGRDestroyAnimatedLoadingIcon();
        APPMGRCreateAnimatedLoadingIcon();
#endif
    }

#ifdef ENABLED_WATER_MARKING_SUPPORT
    APPMGR_DBG(("APPMGRRecreateOsd WaterMark_API_Trigger_Wm calling"));
    WaterMark_API_Trigger_Wm(TRUE);
#endif /* ENABLED_WATER_MARKING_SUPPORT */

    APPMGR_EXIT_DBG((" APPMGRRecreateOsd "));

    return status;
}
#ifdef MHDK_STBS

/* Fetches the iApp URL path from a global variable if an application is opened from Simulator UI else gets the iApp URL
from carousel. */
STATUS APPMGRGetiAppURL(TAG tag, UBYTE *ptr, UBYTE ptr_len)
{
    STATUS status = ERR_OFS_UNSPECIFIED;
    if(0xFFFFFFFF == (unsigned int)tag && NULL!= g_itv_start_url && strlen((char*)g_itv_start_url)>MIN_URL_LEN)
    {
        memcpy(ptr,g_itv_start_url,ptr_len);
        status = OK;
    }
    else
    {
       status = APIOfsReadStartUrlTriggerPayload( tag, ptr, ptr_len);
    }

    return status;
}

#endif

/*  Gets the start URL of the current service.
*/
STATUS APPMGRGetStartURL(UBYTE *startURL)
{
    STATUS status = OK;

    APPMGR_ENTRY_DBG((" APPMGRGetStartURL "));

    if (startURL)
    {
        if (appStack[fAppStackLevel].szURL)
        {
            strcpy((void*)startURL, (void*)appStack[fAppStackLevel].szURL);
            APPMGR_DBG(("APPMGRGetStartURL -> startURL = %s", startURL));
        }
        else
        {
            status = ERROR;
        }
    }
    else
    {
        status = ERROR;
    }
    APPMGR_DBG(("APPMGRGetStartURL -> status = %d", status));

    APPMGR_EXIT_DBG((" APPMGRGetStartURL "));

    return status;
}

/*   Initializes the ENGINES based on the project configuration*/
STATUS AppMgr_Engine_Init(void)
{
    STATUS status = ERROR;

    status  = AppMgr_Microchai_Init();

#ifdef FEATURE_FLASH_ENGINE
    status |= AppMgr_Flash_Init();
#endif /* FEATURE_FLASH_ENGINE */

/*If the multibrowser support is defines then initialise the NDS legacy browser too*/
#ifdef FEATURE_LEGACY_AND_ADV_BROWSER_SUPPORT
    status |= AppMgr_Browser_Init();
    #ifdef FEATURE_NETFRONT_BROWSER
        status |= AppMgr_NetfrontBrowser_Init();
    #elif FEATURE_WEBKIT_BROWSER
        #ifndef FEATURE_MULTI_PROC_SYSTEM
        status |= AppMgr_WebkitBrowser_Init();
        #endif
    #endif
#elif FEATURE_NETFRONT_BROWSER
    status |= AppMgr_NetfrontBrowser_Init();
#elif FEATURE_WEBKIT_BROWSER
    #ifndef FEATURE_MULTI_PROC_SYSTEM
    status |= AppMgr_WebkitBrowser_Init();
    #endif
#else /*FEATURE_NETFRONT_BROWSER*/
    status |= AppMgr_Browser_Init();
#endif /*FEATURE_LEGACY_AND_ADV_BROWSER_SUPPORT*/
#ifdef FEATURE_ANDROID_PROFILE
    status |= AppMgr_Android_Init();
#endif

   return status;
}

#ifdef FEATURE_APPLICATION_SIGNING

BOOLEAN APPMGRIsHashFileValidationRequired (APPMGR_ENGINE_TYPE engineType)
{
    BOOLEAN ret = FALSE;
    APPMGR_ENTRY_DBG((" APPMGRIsHashFileValidationRequired "));

    /* Right now the Application signing is not supported for Netfront Engine */
    ret = (engineType == APPMGR_ENGINE_TYPE_ADVANCED) ? FALSE : TRUE;

    APPMGR_EXIT_DBG((" APPMGRIsHashFileValidationRequired "));
    return ret;
}
#endif

BOOLEAN APPMGRIsEngineAvailableForURL (UBYTE *url,
                                           APPMGR_ENGINE_TYPE engineType)
{
    BOOLEAN ret = FALSE;
    APPMGR_CONTENT_TYPE contentType = 0;
    APP_TAG  appTag = INVALID_APP_TAG;
#ifdef FEATURE_MULTI_PROC_SYSTEM
    IPCUtil_Message msg = {0};
    uint8_t shm_key [APPMGR_SHARED_MEM_KEY_SIZE] = {0};
    uint16_t url_len = 0;
    uint32_t unique_key = 0;
    USHORT msg_len = 0;
    BOOLEAN isExternal = FALSE;
#endif

    APPMGR_ENTRY_DBG((" APPMGRIsEngineAvailableForURL "));

    if (APPMGRDetermineContentType (url, NULL, &contentType) == OK)
    {
#ifdef FEATURE_MULTI_PROC_SYSTEM
        url_len = strlen((char*)url);
        msg_len += sizeof(USHORT);/*for url_len*/
        if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
        {
            msg_len += sizeof(uint32_t);/* for unique_length */
        }
        else
        {
            msg_len += (url_len + 1);/*for url + space for null termination*/
        }
        msg_len += sizeof(USHORT);/*for appType*/
        msg_len += sizeof(USHORT);/*for engineType*/

        IPCUtil_AllocateMessage(&msg, msg_len, 0);

        *(msg.msg_id) = APPMGR_RPC_MSG_ID_IS_ENGINE_AVAILABLE;
        IPCUtil_SerializeUint16(&msg, url_len);
        if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
        {
            APPMGR_DBG(("APPMGRIsEngineAvailableForURL -> URL Length: %d is big; using shared memory.",url_len));

            /* Msg-ID is APPMGR_RPC_MSG_ID_ENGINE_STARTUP as the same payload is used for
               subsequently used for APPMGR_RPC_MSG_ID_ENGINE_STARTUP call. */
            APPMGRRPC_SetUrlInSharedMemory(shm_key, APPMGR_SHARED_MEM_KEY_SIZE, &unique_key,
                                           url, url_len, APPMGR_RPC_MSG_ID_ENGINE_STARTUP);
            /* This is a SYNC call. URL Shared memory is freed after the call is made. */

            IPCUtil_SerializeUint32(&msg, unique_key);
        }
        else
        {
            IPCUtil_SerializeString(&msg, url);
        }
        IPCUtil_SerializeUint16(&msg, contentType);
        IPCUtil_SerializeUint16(&msg, engineType);

        isExternal = APISendMsgToStartUpProc(&msg , IPC_MSG_TYPE_SYNC);

        /* Free the shared memory as this a SYNC message. */
        if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
        {
            APPMGRRPC_FreeSharedMemory(shm_key);
        }
        IPCUtil_FreeMessage(&msg);
        if(isExternal == TRUE)
        {
            ret = TRUE;
        }
        else
#endif
        {
            if (APPMGRGetApplicationTag(contentType,engineType,&appTag)== OK)
            {
                ret = TRUE;
            }
        }
    }

    APPMGR_EXIT_DBG((" APPMGRIsEngineAvailableForURL "));
    return ret;
}

BOOLEAN APPMGRIsEngineAvailableForApp(UBYTE apptype,APPMGR_ENGINE_TYPE engineType)
{
    STATUS status = ERROR;
    BOOLEAN ret = TRUE;
    USHORT appCnt = 0;
    APPMGR_ENTRY_DBG((" APPMGRIsEngineAvailableForApp "));


    for (appCnt=0; appCnt < MAX_REGISTERED_ENGINES; appCnt++)
    {
        if (registeredEngines[appCnt].used == TRUE)
        {
            if (registeredEngines[appCnt].contentType == apptype)
            {
                if (registeredEngines[appCnt].engineType == engineType)
                {
                    status = OK;
                    break;
                }
            }
        }
    }

    if(status != OK)
    {
        APPMGR_ERROR_DBG(("APPMGRIsEngineAvailableForApp ->  ERROR: Unable to get Application Tag"));
        ret = FALSE;
    }
    APPMGR_EXIT_DBG((" APPMGRIsEngineAvailableForApp "));
    return ret;
}

/*To check if a given application can be launched depending on app type, project config and client config(if any).
    Currently, this api checks if NF based app can be launched on a specific STB based on region bit value on smart card   */
BOOLEAN APPMGRIsAppLaunchAllowed(UBYTE* itvUrl, APPMGR_ENGINE_TYPE engineType)
{
    APPMGR_CONTENT_TYPE contentType = APPMGR_ENGINE_TYPE_NONE;
    BOOLEAN is_allowed = FALSE;

    APPMGRDetermineContentType (itvUrl, NULL, &contentType);

    APPMGR_DBG(("Java_com_nds_core_CoreApp_natIsAppLaunchAllowed - itv_url = %s, contentType = %d", itvUrl, contentType));

    if(APPMGR_CONTENT_TYPE_HTML == contentType)
    {
        /* if engine type is not specified, determine default browser based on project config */
        if(engineType ==APPMGR_ENGINE_TYPE_NONE)
        {
            if(APPMGR_ENGINE_TYPE_ADVANCED == APPMGRGetConfiguredHTMLAppEngine())
            {
                /* check smart card region bit for advanced html browser */
                APPMGRInvokeOperation(APPMGR_CB_IS_ADVANCEDENGINE_ENABLED, &is_allowed);
                APPMGR_DBG(("APPMGRIsAppLaunchAllowed -> APPMGRGetConfiguredHTMLAppEngine():APPMGR_ENGINE_TYPE_ADVANCED, is_allowed=%d", is_allowed));
            }
            else
            {
                is_allowed = TRUE;
            }
        }
        else if(engineType == APPMGR_ENGINE_TYPE_ADVANCED)
        {
            /* check smart card region bit for advanced html browser */
            APPMGRInvokeOperation(APPMGR_CB_IS_ADVANCEDENGINE_ENABLED, &is_allowed);
            APPMGR_DBG(("APPMGRIsAppLaunchAllowed -> APPMGR_ENGINE_TYPE_ADVANCED, is_allowed=%d", is_allowed));
        }
        else if(engineType == APPMGR_ENGINE_TYPE_NETFLIX)
        {
            is_allowed = TRUE;
            /* TODO -- Provide option to check personal bits to enable NETFLIX */
            /* check smart card region bit for NETFLIX Application */
            APPMGR_DBG(("APPMGRIsAppLaunchAllowed -> APPMGR_ENGINE_TYPE_NETFLIX, is_allowed=%d", is_allowed));
        }
        else if(engineType == APPMGR_ENGINE_TYPE_COBALT)
        {
            is_allowed = TRUE;
            /* TODO -- Provide option to check personal bits to enable COBALT */
            /* check smart card region bit for COBALT Application */
            APPMGR_DBG(("APPMGRIsAppLaunchAllowed -> APPMGR_ENGINE_TYPE_COBALT, is_allowed=%d", is_allowed));
        }
        else /* if engine type passed is legacy */
        {
            if(APPMGR_ENGINE_TYPE_ADVANCED == APPMGRGetConfiguredHTMLAppEngine())
            {
                /* engine type passed is legacy but box supports advanced as default browser */
                APPMGRInvokeOperation(APPMGR_CB_IS_ADVANCEDENGINE_ENABLED, &is_allowed);
                APPMGR_DBG(("APPMGRIsAppLaunchAllowed -> APPMGRGetConfiguredHTMLAppEngine():APPMGR_ENGINE_TYPE_ADVANCED, is_allowed=%d", is_allowed));
            }
            else
            {
                is_allowed = TRUE;
            }
        }
   }
   else /* allow java app launch without any check */
   {
        is_allowed = TRUE;
   }

   APPMGR_DBG(("APPMGRIsAppLaunchAllowed =%d", is_allowed));

   return is_allowed;
}

#ifdef FEATURE_OVERLAY_APP
/*  Returns the current state of the Overlay Application*/
APPMGR_APP_STATE APPMGRGetOverlayAppState(void)
{
    APPMGR_APP_STATE state = ERROR ;
    APPMGR_ENTRY_DBG((" APPMGRGetOverlayAppState "));
    LOCK_APPMGR_MUTEX;

    state = f_overlay_app.state;

    UNLOCK_APPMGR_MUTEX;
    APPMGR_EXIT_DBG((" APPMGRGetOverlayAppState "));
    return state;
}

/*  Called to show the overlay application.Called by AppEngine*/
STATUS APPMGRShowOverlayApplication(_in_ UBYTE* url, _in_ APPMGR_ENGINE_TYPE engineType,_in_ BOOLEAN isFocus)
{
    STATUS              status              = ERROR ;
    APPMGR_CONTENT_TYPE contentType         = APPMGR_CONTENT_TYPE_UNKNOWN ;
    APP_TAG             app_tag             = INVALID_APP_TAG ;
    APPMGR_START_DATA   start               = {0} ;
    OSDAREA             osd_area            = { 0, 0, 0, 0, NULL /* Palette should not be changed, so passing NULL*/, TWO_FIVE_SIX_COLOURS } ;
    BOOLEAN             is_already_launched = FALSE ;
    BOOLEAN             is_same_url         = FALSE;
    BOOLEAN             is_overlay_app_use_off_screen_canvas         = FALSE;
    BOOLEAN             prev_overlay_start_focus_state               = FALSE;
#ifdef ENABLED_WATER_MARKING_SUPPORT
	WM_STATUS			wm_status			= WM_STATUS_FAILED;
#endif /* ENABLED_WATER_MARKING_SUPPORT */

    DavinciPlaneParams davinci_plane_params = {0};

    APPMGRInvokeOperation(APPMGR_CB_IS_OVERLAY_APP_USE_OFF_SCREEN, &is_overlay_app_use_off_screen_canvas);

    status = APPMGRDetermineContentType (url, NULL, &contentType);

    if (status == OK)
    {
#ifdef FEATURE_MULTI_PROC_SYSTEM
        if(f_overlay_app.externalEngine == TRUE)
        {
            IPCUtil_Message msg = {0};
            uint8_t shm_key [APPMGR_SHARED_MEM_KEY_SIZE] = {0};
            uint16_t url_len = 0;
            uint32_t unique_key = 0;
            USHORT msg_len = 0;

            url_len = (uint16_t) strlen((char*)f_overlay_app.url);
            msg_len += sizeof(USHORT);/*for url_len*/
            if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
            {
                msg_len += sizeof(uint32_t); /*for unique_key*/
            }
            else
            {
                msg_len += (url_len + 1);/*for url + space for null termination*/
            }
            msg_len += sizeof(USHORT);/*for appType*/
            msg_len += sizeof(USHORT);/*for engineType*/

            APPMGR_DBG(("APPMGRShowOverlayApplication -> calling IPCUtil_AllocateMessage..."));
            IPCUtil_AllocateMessage(&msg, msg_len, 0);

            *(msg.msg_id) = APPMGR_RPC_MSG_ID_ENGINE_STARTUP;
            IPCUtil_SerializeUint16(&msg, url_len);
            if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
            {
                APPMGR_DBG(("APPMGRShowOverlayApplication -> URL Length: %d is big; using shared memory.",url_len));

                APPMGRRPC_SetUrlInSharedMemory(shm_key, APPMGR_SHARED_MEM_KEY_SIZE, &unique_key,
                                               f_overlay_app.url, url_len, APPMGR_RPC_MSG_ID_ENGINE_STARTUP);

                /* This is an ASYNC Call; Only unmap is done here; unlink is done by Start-Up Process */
                APPMGRRPC_UnmapSharedMemory(shm_key);
                IPCUtil_SerializeUint32(&msg, unique_key);
            }
            else
            {
                IPCUtil_SerializeString(&msg, f_overlay_app.url);
            }
            IPCUtil_SerializeUint16(&msg, contentType);
            IPCUtil_SerializeUint16(&msg, f_overlay_app.property.engine_type);

#ifdef ENABLED_WATER_MARKING_SUPPORT
			/*Disable watermarking when browser is launched*/
            wm_status = WaterMark_API_Disable_Wm(0);
            if(wm_status == WM_STATUS_SUCCESS)
            {
                APPMGR_DBG(("APPMGRShowOverlayApplication  -> Watermarking Disable is success"));
            }
            else
            {
            	/*At present, WaterMark_API_Enable_Wm always returns failure,so ignore this error until fixed from watermarking api*/
                APPMGR_DBG(("APPMGRShowOverlayApplication  -> Watermarking Disable failed!!"));
            }
#endif /*ENABLED_WATER_MARKING_SUPPORT*/

            /*update isFocus to be used later*/
            prev_overlay_start_focus_state = f_overlay_app.overlay_start_focus_state;
            f_overlay_app.overlay_start_focus_state = isFocus;
            APPMGR_DBG(("Overlay Start Focus State: [%d] Previous Focus State: [%d]",
                        f_overlay_app.overlay_start_focus_state, prev_overlay_start_focus_state));

            APPMGR_DBG(("APPMGRShowOverlayApplication -> calling APISendMsgToStartUpProc with APPMGR_RPC_MSG_ID_ENGINE_STARTUP with url : %s, contentType : %d, engine_type : %d ...",f_overlay_app.url, contentType, f_overlay_app.property.engine_type));
            status = APISendMsgToStartUpProc(&msg ,IPC_MSG_TYPE_ASYNC);
            if (OK != status)
            {
                /* Failed to Send Message to Startup Process, Hence reset Focus State */
                f_overlay_app.overlay_start_focus_state = prev_overlay_start_focus_state;
                APPMGR_ERROR_DBG(("Failed to Send Messsage to Startup Process. Reset Overlay Start Focus State to Previous Value: [%d]", f_overlay_app.overlay_start_focus_state));
            }
            IPCUtil_FreeMessage(&msg);
        }
        else
#endif /* FEATURE_MULTI_PROC_SYSTEM */
        {
            /* Check we have an engine to handle this content type */
            status = APPMGRGetApplicationTag (contentType, engineType, &app_tag);
            if (status == OK)
            {
                /* Check the application has registered a start callback */
                if (registeredEngines[(USHORT)app_tag].start != NULL)
                {
                    /* Check if any application is already launched */
                    if (f_overlay_app.state != APPMGR_APP_STATE_CREATED)
                    {
                        /* Check if we are launching the same application */
                        APIStrCmp(url, f_overlay_app.url, &is_same_url);
                        if (is_same_url == FALSE)
                        {
                            status = APPMGRExitOverlayApplication();
                        }
                        else
                        {
                            /* The same URL is already launched */
                            is_already_launched = TRUE;
                        }
                    }

                    if ((status == OK) && (is_already_launched == FALSE))
                    {
                        davinci_plane_params.name         = (UBYTE *)OVERLAY_ONSCREEN_PLANENAME;
                        davinci_plane_params.zOrder       = OVERLAY_ONSCREEN_ZORDER;
                        davinci_plane_params.appID        = (void *)DAVINCI_APP_ID_OVERLAY;
                        davinci_plane_params.type          = PLANE_TYPE_SURFACE;
                        davinci_plane_params.globalAlpha = 255;
                        davinci_plane_params.size.width   = f_overlay_app.property.overlay_input_rect.width;
                        davinci_plane_params.size.height  = f_overlay_app.property.overlay_input_rect.height;

                        davinci_plane_params.inputWindow.x        = f_overlay_app.property.overlay_input_rect.x;
                        davinci_plane_params.inputWindow.y        = f_overlay_app.property.overlay_input_rect.y;
                        davinci_plane_params.inputWindow.width  = f_overlay_app.property.overlay_input_rect.width;
                        davinci_plane_params.inputWindow.height = f_overlay_app.property.overlay_input_rect.height;

                        davinci_plane_params.outputWindow.x = f_overlay_app.property.overlay_output_rect.x;
                        davinci_plane_params.outputWindow.y = f_overlay_app.property.overlay_output_rect.y;
                        davinci_plane_params.outputWindow.width = f_overlay_app.property.overlay_output_rect.width;
                        davinci_plane_params.outputWindow.height = f_overlay_app.property.overlay_output_rect.height;

                  davinci_plane_params.visible = TRUE;

                  osd_area.x_start    = 0;
                        osd_area.y_start    = 0;
                        osd_area.height     = f_overlay_app.property.overlay_input_rect.height;
                        osd_area.width      = f_overlay_app.property.overlay_input_rect.width;

                        APPMGR_DBG(("APPMGRShowOverlayApplication -> APIDavinci_CreatePlane\n"));
                        APPMGR_DBG(("inputWindow -> \n x = %d\n y = %d\n w = %d\n h = %d\n", davinci_plane_params.inputWindow.x, \
                                                                                             davinci_plane_params.inputWindow.y, \
                                                                                             davinci_plane_params.inputWindow.width, \
                                                                                             davinci_plane_params.inputWindow.height));

                        APPMGR_DBG(("outputWindow -> \n x = %d\n y = %d\n w = %d\n h = %d\n", davinci_plane_params.outputWindow.x, \
                                                                                              davinci_plane_params.outputWindow.y, \
                                                                                              davinci_plane_params.outputWindow.width, \
                                                                                              davinci_plane_params.outputWindow.height));

                        APPMGR_DBG(("size -> w = %d h = %d\n", davinci_plane_params.size.width, davinci_plane_params.size.height));
                        status = APIDavinci_CreatePlane(&davinci_plane_params, &f_overlay_app.overlay_fg_plane);
                          if(status == OK && f_overlay_app.overlay_fg_plane != NULL)
                        {
                    APPMGR_DBG(("APIDavinci_CreatePlane for fg area: status = OK - calling: APIRequestPlaneArea()\n"));

                      if(OK == APIRequestPlaneArea(&osd_area, &f_overlay_app.overlay_fg_area, f_overlay_app.overlay_fg_plane))
                      {
                        APPMGR_DBG(("APIRequestPlaneArea for fg area: status = OK "));
                                   status = OK;
                      }
                      else
                      {
                        APPMGR_DBG(("APIRequestPlaneArea for fg area: status = ERROR "));
                                   status  = ERROR;
                      }
                        }
                        else
                        {
                    APPMGR_DBG(("APIDavinci_CreatePlane for fg area: status = ERROR "));
                            status  = ERROR;
                        }

                        /*If offscreen area for overlay  application is required*/
                        if(is_overlay_app_use_off_screen_canvas)
                        {
                   davinci_plane_params.name    = (UBYTE *)OVERLAY_OFFSCREEN_PLANENAME;
                            davinci_plane_params.zOrder  = OVERLAY_OFFSCREEN_ZORDER;
                   davinci_plane_params.visible = FALSE;
                   status = APIDavinci_CreatePlane(&davinci_plane_params, &f_overlay_app.overlay_bg_plane);
                            if(status == OK && f_overlay_app.overlay_bg_plane != NULL)
                            {
                    APPMGR_DBG(("APIDavinci_CreatePlane for bg area: status = OK - calling: APIRequestPlaneArea()"));

                    if(OK == APIRequestPlaneArea(&osd_area, &f_overlay_app.overlay_bg_area, f_overlay_app.overlay_bg_plane))
                       {
                        APPMGR_DBG(("APIRequestPlaneArea for bg area: status = OK "));
                                   status = OK;
                       }
                       else
                       {
                        APPMGR_DBG(("APIRequestPlaneArea for bg area: status = ERROR "));
                                   status  = ERROR;
                       }
                            }
                   else
                  {
                    APPMGR_DBG(("APIDavinci_CreatePlane for bg area: status = ERROR "));
                    status = ERROR;
                   }
                        }
                        else
                        {
                            f_overlay_app.overlay_bg_area = NULL;
                        }

                        /* Overlay Aplication Show */
                        if (status == OK)
                        {
                            /* Clear the created OSD Areas */
                            APIClearArea(f_overlay_app.overlay_fg_area, 0);
                            if(f_overlay_app.overlay_bg_area != NULL)
                            {
                                APIClearArea(f_overlay_app.overlay_bg_area, 0);
                            }

                            /* Show the Foreground OSD area before starting the browser */
                            APIDavinci_SetVisibility(f_overlay_app.overlay_fg_plane, TRUE);

                            /* Show the app */
                            start.szStartURL            = url;
                            start.area_tag              = f_overlay_app.overlay_fg_area;
                            start.offscreen_area_tag    = f_overlay_app.overlay_bg_area;
                            start.protect_still_plane   = FALSE;
                            start.video_shown           = TRUE;
                            start.is_overlay_app        = TRUE;
                            start.engine_type          = engineType;
                            start.appName           = NULL;
                            start.offscreen_plane_id = f_overlay_app.overlay_bg_plane;
                            start.onscreen_plane_id = f_overlay_app.overlay_fg_plane;

                            status = (*registeredEngines[(USHORT)app_tag].start)(start.appHandle, &start);

                            if (status == OK)
                            {
                                f_overlay_app.tag.overlay_app_tag   = app_tag;
                                if (isFocus == TRUE)
                                {
                                    SetOverlayApplicationState(APPMGR_APP_STATE_ACTIVE_FOCUSSED); /* APPMGR_APP_STATE_ACTIVE_FOCUSSED */
                                }
                                else
                                {
                                    SetOverlayApplicationState(APPMGR_APP_STATE_ACTIVE_UNFOCUSSED); /* APPMGR_APP_STATE_ACTIVE_UNFOCUSSED */
                                }
                            }
                            else
                            {

                    if(f_overlay_app.overlay_fg_area != NULL)
                    {
                        APIDavinci_SetVisibility(f_overlay_app.overlay_fg_plane, FALSE);
                        APIFreeOSDArea(f_overlay_app.overlay_fg_area);
                    }
                    APIDavinci_DestroyPlane(f_overlay_app.overlay_fg_plane);

                    if(f_overlay_app.overlay_bg_plane!= NULL)
                    {
                        if(f_overlay_app.overlay_bg_area != NULL)
                        {
                            APIFreeOSDArea(f_overlay_app.overlay_bg_area);
                        }
                        APIDavinci_DestroyPlane(f_overlay_app.overlay_bg_plane);
                    }


                                memset(&f_overlay_app, 0, sizeof(APPMGR_OVERLAY_APPLICATION));
                                f_overlay_app.state = APPMGR_APP_STATE_DESTROYED; /* Do not notify */
                                f_overlay_app.tag.overlay_app_tag = INVALID_APP_TAG;
                            }
                        }
                        else
                        {
                            APPMGR_ERROR_DBG(("APPMGRShowOverlayApplication -> ERROR: Unable to Create Dynamic OSD Area for Overlay Aplication"));

                   if (f_overlay_app.overlay_fg_plane!= NULL)
                            {
                        if (f_overlay_app.overlay_fg_area != NULL)
                                {
                                    APIFreeOSDArea(f_overlay_app.overlay_fg_area);
                                }
                                APIDavinci_DestroyPlane(f_overlay_app.overlay_fg_plane);
                            }


                            if (f_overlay_app.overlay_bg_plane!= NULL)
                            {
                        if (f_overlay_app.overlay_bg_area != NULL)
                                {
                                    APIFreeOSDArea(f_overlay_app.overlay_bg_area);
                                }
                                APIDavinci_DestroyPlane(f_overlay_app.overlay_bg_plane);
                            }
                            SetOverlayApplicationState(APPMGR_APP_STATE_DESTROYED);

                        }
                    }
                    else
                    {
                        APPMGR_ERROR_DBG(("APPMGRShowOverlayApplication ->  ERROR: Application is not in launchable state"));
                        status = ERROR;
                    }
                }
                else
                {
                    APPMGR_ERROR_DBG(("APPMGRShowOverlayApplication ->  ERROR: Engine Not registered"));
                    status = ERROR;
                }
            }
            else
            {
                APPMGR_ERROR_DBG(("APPMGRShowOverlayApplication ->  ERROR: Unable to get Application Tag"));
            }
        }
    }
    else
    {
        APPMGR_ERROR_DBG(("APPMGRShowOverlayApplication ->  ERROR: Invalid Content"));
    }

    return status;
}

/*  Exits the Overlay Application*/
STATUS APPMGRExitOverlayApplication(void)
{
    STATUS              status      =   ERROR;
    APPMGR_APP_DESTROY_PARAMS appDestroyParams={0};
#ifdef FEATURE_MULTI_PROC_SYSTEM
    BOOLEAN launchPrevApp = TRUE;
    BOOLEAN stopEngine = FALSE;
    USHORT msg_len = 0;
#endif
#ifdef ENABLED_WATER_MARKING_SUPPORT
	WM_STATUS wm_status	= WM_STATUS_FAILED;
#endif /*ENABLED_WATER_MARKING_SUPPORT*/

    LOCK_APPMGR_MUTEX;

    if (f_overlay_app.state == APPMGR_APP_STATE_CREATED || f_overlay_app.state == APPMGR_APP_STATE_LOADING)
    {
        SetOverlayApplicationState(APPMGR_APP_STATE_DESTROYED);
    }
    else if (f_overlay_app.state != APPMGR_APP_STATE_DESTROYED)
    {
#ifdef FEATURE_MULTI_PROC_SYSTEM
        if(f_overlay_app.externalEngine == TRUE)
        {
            IPCUtil_Message msg = {0};
#ifdef ENABLE_LP64_SUPPORT
            msg_len += sizeof(uintptr_t);    /* appHandle */
#else
            msg_len += sizeof(ULONG);    /* appHandle */
#endif /* ENABLE_LP64_SUPPORT */
            msg_len += sizeof(BOOLEAN); /* launchPrevApp */
            msg_len += sizeof(BOOLEAN);

            APPMGR_DBG(("APPMGRExitOverlayApplication -> calling IPCUtil_AllocateMessage..."));
            IPCUtil_AllocateMessage(&msg, msg_len, sizeof(USHORT));
            *(msg.msg_id) = APPMGR_RPC_MSG_ID_APP_STOP;
            IPCUtil_SerializeUint32(&msg, f_overlay_app.app_handle);
            IPCUtil_SerializeUint32(&msg, launchPrevApp);
            IPCUtil_SerializeUint32(&msg, stopEngine);

            APPMGR_DBG(("APPMGRExitOverlayApplication -> calling APISendMsgToClient with APPMGR_RPC_MSG_ID_APP_STOP..."));
            status = APISendMsgToClient(f_overlay_app.tag.overlay_app_handle, &msg, IPC_MSG_TYPE_SYNC);
            IPCUtil_FreeMessage(&msg);
        }
        else
#endif /* FEATURE_MULTI_PROC_SYSTEM */
        {
            if(f_overlay_app.tag.overlay_app_tag != INVALID_APP_TAG)
            {
                if (registeredEngines[(USHORT)f_overlay_app.tag.overlay_app_tag].used == TRUE)
                {
                    if (registeredEngines[f_overlay_app.tag.overlay_app_tag].hide != NULL)
                    {
                        appDestroyParams.appHandle = f_overlay_app.app_handle;
                        appDestroyParams.launchPrevApp = TRUE;
                        status = (*registeredEngines[f_overlay_app.tag.overlay_app_tag].hide)(appDestroyParams.appHandle, &appDestroyParams);
                    }
            SetOverlayApplicationState(APPMGR_APP_STATE_DESTROYED);
#ifdef FEATURE_APPLICATION_SIGNING
                    APPMGRSetHashfileConfiguration(FALSE);
#endif /* FEATURE_APPLICATION_SIGNING */
                }
            }
        }

    }

    UNLOCK_APPMGR_MUTEX;

/* Enable Watermarking on exit of browser */
#ifdef ENABLED_WATER_MARKING_SUPPORT
        wm_status = WaterMark_API_Enable_Wm(0);
        if(wm_status == WM_STATUS_SUCCESS)
        {
            APPMGR_DBG(("APPMGRStopEngine  -> Watermarking enable is success"));
        }
        else
        {
            /*At present, WaterMark_API_Enable_Wm always returns failure,so ignore this error until fixed from watermarking api*/
            APPMGR_DBG(("APPMGRStopEngine  -> Watermarking enable failed!!"));
        }
#endif /* ENABLED_WATER_MARKING_SUPPORT */

    return status;
}

/*  Exits the Overlay Application forcefully based on exit_flag*/
STATUS APPMGRExitOverlayApplicationEx(BOOLEAN exit_flag)
{
    STATUS              status      =   ERROR;
    APPMGR_APP_DESTROY_PARAMS appDestroyParams={0};
#ifdef FEATURE_MULTI_PROC_SYSTEM
    BOOLEAN launchPrevApp = TRUE;
    USHORT msg_len = 0;
#endif

    LOCK_APPMGR_MUTEX;


    if (f_overlay_app.state == APPMGR_APP_STATE_CREATED || f_overlay_app.state == APPMGR_APP_STATE_LOADING)
    {
        SetOverlayApplicationState(APPMGR_APP_STATE_DESTROYED);
    }
    else if (f_overlay_app.state != APPMGR_APP_STATE_DESTROYED)
    {
#ifdef FEATURE_MULTI_PROC_SYSTEM
        if(f_overlay_app.externalEngine == TRUE)
        {
            IPCUtil_Message msg = {0};

            msg_len += sizeof(ULONG);    /* appHandle */
            msg_len += sizeof(BOOLEAN); /* launchPrevApp */
           	msg_len += sizeof(BOOLEAN);

            APPMGR_DBG(("APPMGRExitOverlayApplication -> calling IPCUtil_AllocateMessage..."));

            IPCUtil_AllocateMessage(&msg, msg_len, sizeof(USHORT));
            *(msg.msg_id) = APPMGR_RPC_MSG_ID_APP_STOP;
#ifdef ENABLE_LP64_SUPPORT
            IPCUtil_SerializeUintptr_t(&msg, f_overlay_app.app_handle);
#else
            IPCUtil_SerializeUint32(&msg, f_overlay_app.app_handle);
#endif /* ENABLE_LP64_SUPPORT */
            IPCUtil_SerializeUint32(&msg, launchPrevApp);
            IPCUtil_SerializeUint32(&msg, exit_flag);


            APPMGR_DBG(("APPMGRExitOverlayApplication -> calling APISendMsgToClient with APPMGR_RPC_MSG_ID_APP_STOP..."));
            status = APISendMsgToClient(f_overlay_app.tag.overlay_app_handle, &msg, IPC_MSG_TYPE_SYNC);
            IPCUtil_FreeMessage(&msg);
        }
        else
#endif /* FEATURE_MULTI_PROC_SYSTEM */
        {
            if(f_overlay_app.tag.overlay_app_tag != INVALID_APP_TAG)
            {
                if (registeredEngines[(USHORT)f_overlay_app.tag.overlay_app_tag].used == TRUE)
                {
                    if (registeredEngines[f_overlay_app.tag.overlay_app_tag].hide != NULL)
                    {
                        appDestroyParams.appHandle = f_overlay_app.app_handle;
                        appDestroyParams.launchPrevApp = TRUE;
                        status = (*registeredEngines[f_overlay_app.tag.overlay_app_tag].hide)(appDestroyParams.appHandle, &appDestroyParams);
                    }
            SetOverlayApplicationState(APPMGR_APP_STATE_DESTROYED);
#ifdef FEATURE_APPLICATION_SIGNING
                    APPMGRSetHashfileConfiguration(FALSE);
#endif /* FEATURE_APPLICATION_SIGNING */
                }
            }
        }

    }

    UNLOCK_APPMGR_MUTEX;


    return status;
}

STATUS APPMGRExitApplication(_in_ APPMGR_APPLICATION_HANDLE application_handle)
{
    STATUS status = ERROR;

    status = APPMGRExitOverlayApplication();

    return status;
}

STATUS APPMGRExitApplicationProcess(_in_ APPMGR_APPLICATION_HANDLE application_handle, _in_ BOOLEAN exit_flag)
{
    STATUS status = ERROR;

    status = APPMGRExitOverlayApplicationEx(exit_flag);

    return status;
}

STATUS APPMGRExitSuspendedApplication(void)
{
    STATUS status = ERROR;
#ifdef FEATURE_MULTI_PROC_SYSTEM    
#ifdef FEATURE_CMAF
    APPMGRForceStopEngine(f_app_suspended_url);
#endif
#endif

    return status;
}

/*   Minimizes the Overlay Application*/
STATUS APPMGRMinimizeOverlayApplication(void)
{
    STATUS      status      = ERROR;

    if ((f_overlay_app.state == APPMGR_APP_STATE_ACTIVE_FOCUSSED) ||
        (f_overlay_app.state == APPMGR_APP_STATE_ACTIVE_UNFOCUSSED))

    {
        /* Change the Graphics Blending order.
           Change the state and Notify Browser to swap the handlers */
#ifdef FEATURE_MULTI_PROC_SYSTEM
        if(f_overlay_app.externalEngine == TRUE)
        {
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
            status = APPMGR_SetPlaneVisibility(FALSE);
#else
            status = DavinciService_setClientVisibility(f_overlay_app.gfx_clnt_hndl, FALSE);
#endif
        }
        else
        {
#endif
            status = APIDavinci_SetVisibility(f_overlay_app.overlay_fg_plane, FALSE);
#ifdef FEATURE_MULTI_PROC_SYSTEM
        }
#endif
        status |= SetOverlayApplicationState(APPMGR_APP_STATE_MINIMIZED);
    }

    return status;
}

/*  Restores the Overlay Application*/
STATUS APPMGRRestoreOverlayApplication(_in_ BOOLEAN is_focussed)
{
    STATUS                      status      = ERROR;

    if (f_overlay_app.state == APPMGR_APP_STATE_MINIMIZED)
    {
        /* Change the Graphics Blending order.
           Change the state and Notify Browser to swap the handlers */
#ifdef FEATURE_MULTI_PROC_SYSTEM
        if(f_overlay_app.externalEngine == TRUE)
        {
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
            status = APPMGR_SetPlaneVisibility(TRUE);
#else
            status = DavinciService_setClientVisibility(f_overlay_app.gfx_clnt_hndl, TRUE);
#endif
        }
        else
        {
#endif
            status = APIDavinci_SetVisibility(f_overlay_app.overlay_fg_plane, TRUE);
#ifdef FEATURE_MULTI_PROC_SYSTEM
        }
#endif

        if (is_focussed == TRUE)
        {
            /* Application has to be restored with focus */
            status |= SetOverlayApplicationState(APPMGR_APP_STATE_ACTIVE_FOCUSSED);
        }
        else
        {
            /* Application has to be restored with focus still remaining on EPG */
            status |= SetOverlayApplicationState(APPMGR_APP_STATE_ACTIVE_UNFOCUSSED);
        }
    }
    else if ((f_overlay_app.state == APPMGR_APP_STATE_ACTIVE_UNFOCUSSED) &&
             (is_focussed == TRUE))
    {
        /* In case restore is called for un-focused application,
           change the focus to the application */
        status = APPMGROverlayApplicationSetFocus(TRUE);
    }

    return status;
}

/*Changes the focus of the application*/
STATUS APPMGROverlayApplicationSetFocus(_in_ BOOLEAN focus)
{
    STATUS                      status      = ERROR;

    if (focus == TRUE)
    {
        /* Set the focus to the Overlay Application */
        if (f_overlay_app.state == APPMGR_APP_STATE_ACTIVE_UNFOCUSSED)
        {
            /* No Change to the Graphics Blending order.
               Change the state and Notify Browser to swap the handlers */
            status = SetOverlayApplicationState(APPMGR_APP_STATE_ACTIVE_FOCUSSED);
        }
    }
    else
    {
        /* Remove the focus from the Overlay Application */
        if (f_overlay_app.state == APPMGR_APP_STATE_ACTIVE_FOCUSSED)
        {
            /* No Change to the Graphics Blending order.
               Change the state and Notify Browser to swap the handlers */
            status = SetOverlayApplicationState(APPMGR_APP_STATE_ACTIVE_UNFOCUSSED);
        }
    }

    return status;
}

/* Returns the property of the active Overlay application */
STATUS APPMGRGetOverlayApplicationProperties(_out_ UBYTE** url, _out_ APPMGR_OVERLAY_PROPERTIES* overlay_prop)
{
    STATUS      status      = ERROR;

    if (f_overlay_app.state != APPMGR_APP_STATE_UNDEF)
    {
        if (url != NULL)
        {
            *url = f_overlay_app.url;
        }

        if (overlay_prop != NULL)
        {
            *overlay_prop = f_overlay_app.property;
        }
        status = OK;
    }

    return status;
}

/** @brief Gets the Application Handle for overlay Application
 */
STATUS APPMGROverlayApplicationHandle(_out_ APPMGR_APPLICATION_HANDLE *application_handle)
{
    STATUS status = ERROR;
    APPMGR_APPLICATION_HANDLE app_handle = APPMGR_ILLEGAL_APPLICATION_HANDLE;

    LOCK_APPMGR_MUTEX;
    APPMGR_ENTRY_DBG(("APPMGROverlayApplicationHandle"));

    if (application_handle != NULL)
    {
        app_handle = GetOverlayApplicationHandle();
        if (app_handle != APPMGR_ILLEGAL_APPLICATION_HANDLE)
        {
            status = OK;
            *application_handle = app_handle;
        }
    }
    else
    {
        APPMGR_ERROR_DBG(("APPMGROverlayApplicationHandle -> Invalid params "));
    }

    APPMGR_EXIT_DBG(("APPMGROverlayApplicationHandle"));
    UNLOCK_APPMGR_MUTEX;

    return status;
}

/** @brief Registers Application state change Handler
 */
void APPMGRRegisterApplicationStateChangeHandler(_in_ APP_TAG appTag,
                                                 _in_ APPENG_STATE_CHANGE_HANDLER handler)
{
    APPMGR_ENTRY_DBG(("APPMGRRegisterStateChangeHandler"));
    APPMGR_DBG(("APPMGRRegisterStateChangeHandler: Handler Registered = [%p] & appTag = %d ", handler, appTag));
    f_notify_app_state_handler[appTag] = handler;
    APPMGR_EXIT_DBG(("APPMGRRegisterStateChangeHandler"));
}

/** @brief Notify Application state change notifications
*/
STATUS APPMGRNotifyApplicationStateChange(_in_ ULONG event, _in_ void* payload)
{
    APPMGR_APP_STATE_CHANGE_INFO state_info   = *(APPMGR_APP_STATE_CHANGE_INFO*)payload;
    USHORT eng_index = 0;
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG(("APPMGRNotifyApplicationStateChange"));

    /* Notify all Application Engines abt the state change */
    for (eng_index = 0; eng_index < MAX_REGISTERED_ENGINES; eng_index++)
    {
        if (f_notify_app_state_handler[eng_index] != NULL)
        {
            f_notify_app_state_handler[eng_index](state_info.application_handle, state_info.previous_state, state_info.current_state);
        }
    }

#ifdef FEATURE_MULTI_PROC_SYSTEM
    if( (f_overlay_app.externalEngine == TRUE) && (f_overlay_app.tag.overlay_app_handle != NULL) )
    {
        IPCUtil_Message msg = {0};
        USHORT msg_len = 0;

        msg_len += sizeof(APPMGR_APP_STATE_CHANGE_INFO);

        APPMGR_DBG(("APPMGRNotifyApplicationStateChange -> calling IPCUtil_AllocateMessage..."));
        IPCUtil_AllocateMessage(&msg, msg_len, 0);
        *(msg.msg_id) = APPMGR_RPC_MSG_ID_APP_STATE_CHANGE;

        IPCUtil_SerializeUint32(&msg, state_info.application_handle);
        IPCUtil_SerializeUint32(&msg, state_info.current_state);
        IPCUtil_SerializeUint32(&msg, state_info.previous_state);
        APPMGR_DBG(("APPMGRNotifyApplicationStateChange -> calling IPCUtil_AllocateMessage with application_handle : %d, current_state : %d , previous_state : %d...",state_info.application_handle, state_info.current_state, state_info.previous_state));
        status = APISendMsgToClient(f_overlay_app.tag.overlay_app_handle, &msg, IPC_MSG_TYPE_ASYNC);
        IPCUtil_FreeMessage(&msg);
    }
#endif /* FEATURE_MULTI_PROC_SYSTEM */
    /* After notifying the application as destroyed clear the overlay application sparameters*/
    if (state_info.current_state  == APPMGR_APP_STATE_DESTROYED)
    {
        /*Invoking Call back only on application exit*/
        APPMGRInvokeOperation(APPMGR_CB_OVERLAY_EXIT, NULL);

#ifdef FEATURE_MULTI_PROC_SYSTEM
       if(f_overlay_app.externalEngine == TRUE)
       {
           status = DavinciService_setClientVisibility(f_overlay_app.gfx_clnt_hndl, FALSE);
       }
       else
       {
#endif
           APIClearArea(f_overlay_app.overlay_fg_area, 0);
           APIDavinci_SetVisibility(f_overlay_app.overlay_fg_plane, FALSE);
           if(f_overlay_app.overlay_fg_area != NULL)
           {
               APIFreeOSDArea(f_overlay_app.overlay_fg_area);
           }
           APIDavinci_DestroyPlane(f_overlay_app.overlay_fg_plane);

           if(f_overlay_app.overlay_bg_plane!= NULL)
           {
               if(f_overlay_app.overlay_bg_area != NULL)
               {
                   APIFreeOSDArea(f_overlay_app.overlay_bg_area);
               }
               APIDavinci_DestroyPlane(f_overlay_app.overlay_bg_plane);
           }

#ifdef FEATURE_MULTI_PROC_SYSTEM
       }
#endif


        if (f_overlay_app.url != NULL)
        {
            APIFree(f_overlay_app.url);
            f_overlay_app.url = NULL;
            f_overlay_app.property.engine_type = APPMGR_ENGINE_TYPE_NONE;
        }

        memset(&f_overlay_app, 0, sizeof(APPMGR_OVERLAY_APPLICATION));
        f_overlay_app.tag.overlay_app_tag = INVALID_APP_TAG;
        /* After destroying the existing overlay application if any new overlay application requested is
        pending, launch the new requested overlay application */
        if(f_new_req_overlay_properties.url != NULL)
        {
            APPMGRLaunchOverlayApplication(&f_new_req_overlay_properties, FALSE);
            APIFree(f_new_req_overlay_properties.url);
            f_new_req_overlay_properties.url = NULL;
            f_new_req_overlay_properties.valid_overlay_properties = FALSE;
            f_new_req_overlay_properties.overlay_properties.appData = NULL;
            f_new_req_overlay_properties.overlay_properties.application_id = 0;
            f_new_req_overlay_properties.overlay_properties.is_full_screen = FALSE;
            f_new_req_overlay_properties.overlay_properties.is_service_bound = FALSE;
            f_new_req_overlay_properties.overlay_properties.overlay_input_rect.height = 0;
            f_new_req_overlay_properties.overlay_properties.overlay_input_rect.width = 0;
            f_new_req_overlay_properties.overlay_properties.overlay_input_rect.x = 0;
            f_new_req_overlay_properties.overlay_properties.overlay_input_rect.y = 0;

            f_new_req_overlay_properties.overlay_properties.overlay_active_bounds.x = 0;
            f_new_req_overlay_properties.overlay_properties.overlay_active_bounds.y = 0;
            f_new_req_overlay_properties.overlay_properties.overlay_active_bounds.width = 0;
            f_new_req_overlay_properties.overlay_properties.overlay_active_bounds.height = 0;

            f_new_req_overlay_properties.overlay_properties.overlay_output_rect.x = 0;
            f_new_req_overlay_properties.overlay_properties.overlay_output_rect.y = 0;
            f_new_req_overlay_properties.overlay_properties.overlay_output_rect.width = 0;
            f_new_req_overlay_properties.overlay_properties.overlay_output_rect.height = 0;

            f_new_req_overlay_properties.overlay_properties.provider_id = 0;
            f_new_req_overlay_properties.overlay_properties.engine_type = APPMGR_ENGINE_TYPE_NONE;
        }
#ifdef FEATURE_CMAF
	APPMGRWebIntentCleanup();
#endif

    }
    APPMGR_EXIT_DBG(("APPMGRNotifyApplicationStateChange"));

    return status;
}

/** @brief Synchronously retrieves the number of loaded applications with the corresponding application filter
 *  which are under the control of the App manager.
 *  The caller of this function is responsible for allocating and freeing the memory pointed to by the argument.
 */
STATUS APPMGRGetApplicationList (_in_ APPMGR_APPLICATION_FILTER *application_filter,
                                 _out_ USHORT* count,
                                 _out_ APPMGR_APPLICATION_HANDLE *application_handle_list)
{
    STATUS      status      = ERROR;
    APPMGR_APPLICATION_HANDLE overlay_app_handle = APPMGR_ILLEGAL_APPLICATION_HANDLE;
    APPMGR_APPLICATION_HANDLE default_app_handle = APPMGR_ILLEGAL_APPLICATION_HANDLE;

    APPMGR_ENTRY_DBG(("APPMGRGetApplicationList"));

    if (application_filter != NULL && count != NULL && application_handle_list != NULL)
    {

        default_app_handle = GetDefaultApplicationHandle();
        if (ProcessApplicationFilter(default_app_handle, application_filter))
        {
            application_handle_list[*count] = default_app_handle;
            ++*count;
        }
        overlay_app_handle = GetOverlayApplicationHandle();
        if ( overlay_app_handle != APPMGR_ILLEGAL_APPLICATION_HANDLE &&
             ProcessApplicationFilter(overlay_app_handle, application_filter) )
        {
            application_handle_list[*count] = overlay_app_handle;
            ++*count;
        }
        status = OK;
    }
    else
    {
        APPMGR_ERROR_DBG(("APPMGRGetApplicationList -> Invalid params "));
    }

    APPMGR_EXIT_DBG(("APPMGRGetApplicationList"));

    return status;
}

/** @brief Get the application Information
 */
STATUS APPMGRGetApplicationInfo (_in_ APPMGR_APPLICATION_HANDLE application_handle,
                                 _out_ APPMGR_APPLICATION_INFO* application_info)
{
    STATUS      status      = ERROR;

     LOCK_APPMGR_MUTEX;
    APPMGR_ENTRY_DBG(("APPMGRGetApplicationInfo"));

    if (application_info != NULL)
    {
        if (application_handle == APPMGR_DEFAULT_EPG_APPLICATION_HANDLE)
        {
            /* If master application */
            status = GetDefaultApplicationInfo(application_info);
        }
        else if (GetOverlayApplicationHandle() == application_handle)
        {
            status = GetOverlayApplicationInfo(application_info);
        }
    }
    else
    {
        APPMGR_ERROR_DBG(("APPMGRGetApplicationInfo -> Invalid params "));
    }

    APPMGR_EXIT_DBG(("APPMGRGetApplicationInfo"));

    UNLOCK_APPMGR_MUTEX;
    return status;
}

/** @brief Minimizes the Application
*/
STATUS APPMGRMinimizeApplication(_in_ APPMGR_APPLICATION_HANDLE application_handle)
{
    STATUS      status      = ERROR;
    LOCK_APPMGR_MUTEX;

    APPMGR_ENTRY_DBG(("APPMGRMinimizeApplication"));

    if (application_handle == APPMGR_DEFAULT_EPG_APPLICATION_HANDLE)
    {
        /* If master application */
        status = MinimizeDefaultApplication(application_handle);
    }
    else if (GetOverlayApplicationHandle() == application_handle)
    {
        status = APPMGRMinimizeOverlayApplication();
    }

    APPMGR_EXIT_DBG(("APPMGRMinimizeApplication"));

    UNLOCK_APPMGR_MUTEX;
    return status;
}

/** @brief Restores the Application
*/
STATUS APPMGRRestoreApplication(_in_ APPMGR_APPLICATION_HANDLE application_handle,
                                _in_ BOOLEAN is_focussed)
{
    STATUS      status      = ERROR;
    LOCK_APPMGR_MUTEX;

    APPMGR_ENTRY_DBG(("APPMGRRestoreApplication"));

    if (application_handle == APPMGR_DEFAULT_EPG_APPLICATION_HANDLE)
    {
        /* If master application */
        status = RestoreDefaultApplication(application_handle, is_focussed);
    }
    else if (GetOverlayApplicationHandle() == application_handle)
    {
        status = APPMGRRestoreOverlayApplication(is_focussed);
    }

    APPMGR_EXIT_DBG(("APPMGRRestoreApplication"));

    UNLOCK_APPMGR_MUTEX;
    return status;
}

/** @brief Changes the focus of the application
*/
STATUS APPMGRApplicationSetFocus(_in_ APPMGR_APPLICATION_HANDLE application_handle,
                                 _in_ BOOLEAN focus)
{
    STATUS      status      = ERROR;
    LOCK_APPMGR_MUTEX;

    APPMGR_ENTRY_DBG(("APPMGRApplicationSetFocus"));

    if (application_handle == APPMGR_DEFAULT_EPG_APPLICATION_HANDLE)
    {
        /* If master application */
        status = SetFocusForDefaultApplication(application_handle, focus);
    }
    else if (GetOverlayApplicationHandle() == application_handle)
    {
        status = APPMGROverlayApplicationSetFocus(focus);
    }

    APPMGR_EXIT_DBG(("APPMGRApplicationSetFocus"));
    UNLOCK_APPMGR_MUTEX;

    return status;
}

/** @brief Requests that a message is sent to another application.
*/
STATUS APPMGRApplicationSendMessage(_in_ APPMGR_APPLICATION_HANDLE reciever_app_handle,
                                    _in_ APPMGR_APPLICATION_HANDLE sender_app_handle,
                                    _in_ UBYTE *messge,
                                    _in_ ULONG message_size)
{
    STATUS status = ERROR;
    UBYTE *mess_ptr = NULL;
    USHORT message_index = 0;
    APPMGR_APP_NOTIFY_MESSAGE app_mess_data = {0};
    APPMGR_APPLICATION_INFO sender_application_info = {{0}, 0};
    LOCK_APPMGR_MUTEX;

    APPMGR_ENTRY_DBG(("APPMGRApplicationSendMessage"));

    if ( ((reciever_app_handle == APPMGR_DEFAULT_EPG_APPLICATION_HANDLE) ||
        (GetOverlayApplicationHandle() == reciever_app_handle)) && (messge != NULL) )
    {
        /* Create the message Id & store the data and post it to App Queue */
        status = FindEmptySlotInMessageData(&message_index);
        if (status == OK)
        {
            mess_ptr = (UBYTE *)APIMalloc(message_size);
            if (mess_ptr != NULL)
            {
                /* Copy the data from messge to mess_ptr */
                memcpy(mess_ptr, messge, message_size);

                f_app_message_data[message_index].message_id = APPUTIL_GenerateApplicationMessageId();
                f_app_message_data[message_index].application_handle = reciever_app_handle;
                f_app_message_data[message_index].message_size = message_size;
                f_app_message_data[message_index].message_payload = mess_ptr;

                APPMGRGetApplicationInfo(sender_app_handle, &sender_application_info);
                f_app_message_data[message_index].sender_application_id = sender_application_info.application_id;
                f_app_message_data[message_index].sender_provider_id = sender_application_info.provider_id;

                app_mess_data.message_id = f_app_message_data[message_index].message_id;
                /* Post the message to App Queue */
                status = APPMGRInvokeOperation(APPMGR_CB_NOTIFY_APP_MESSAGE, (void* )&app_mess_data);
            }
            else
            {
                status = ERROR;
                APPMGR_ERROR_DBG(("APPMGRApplicationSendMessage -> Insufficient memory "));
            }
        }
        else
        {
            APPMGR_ERROR_DBG(("APPMGRApplicationSendMessage -> Slots are full "));
        }
    }
    else
    {
        APPMGR_ERROR_DBG(("APPMGRApplicationSendMessage -> Invalid params "));
    }

    APPMGR_EXIT_DBG(("APPMGRApplicationSendMessage"));

    UNLOCK_APPMGR_MUTEX;
    return status;
}

/** @brief Requests to read the message data.
*/
STATUS APPMGRApplicationReadMessage(_in_ APPMGR_APPLICATION_MESSAGE_ID message_id,
                                    _out_ const UBYTE *message_payload,
                                    _out_ ULONG *message_size)
{
    STATUS status = ERROR;
    USHORT message_index = 0;

    APPMGR_ENTRY_DBG(("APPMGRApplicationReadMessage"));

    status = FindIndexInMessageData(message_id, &message_index);
    if (status == OK)
    {
        message_payload = f_app_message_data[message_index].message_payload;
        *message_size = f_app_message_data[message_index].message_size;
    }
    else
    {
        APPMGR_ERROR_DBG(("APPMGRApplicationReadMessage -> Message Queue is full "));
    }

    APPMGR_EXIT_DBG(("APPMGRApplicationReadMessage"));

    return status;
}

/** @brief Requests to destroy the message and free the resources associated with it.
*/
STATUS APPMGRApplicationDestroyMessage(_in_ APPMGR_APPLICATION_MESSAGE_ID message_id)
{
    STATUS status = ERROR;
    USHORT message_index = 0;
    LOCK_APPMGR_MUTEX;

    APPMGR_ENTRY_DBG(("APPMGRApplicationDestroyMessage"));

    status = FindIndexInMessageData(message_id, &message_index);
    if (status == OK)
    {
        f_app_message_data[message_index].message_id = APPMGR_ILLEGAL_MESSAGE_ID;
        APIFree(f_app_message_data[message_index].message_payload);
    }
    else
    {
        APPMGR_ERROR_DBG(("APPMGRApplicationDestroyMessage -> invalid message id"));
    }

    APPMGR_EXIT_DBG(("APPMGRApplicationDestroyMessage"));
    UNLOCK_APPMGR_MUTEX;

    return status;
}

/** @brief Registers Application message notify Handler
*/
void APPMGRRegisterApplicationMessageHandler(_in_ APP_TAG appTag,
                                             _in_ APPENG_MESSAGE_NOTIFY_HANDLER handler)
{
    APPMGR_ENTRY_DBG(("APPMGRRegisterApplicationMessageHandler"));
    APPMGR_DBG(("APPMGRRegisterApplicationMessageHandler: Handler Registered = [%p] & appTag = %d ", handler, appTag));

    f_app_message_notify_handler[appTag] = handler;

    APPMGR_EXIT_DBG(("APPMGRRegisterApplicationMessageHandler"));
}

/** @brief Notify Application message to inform the handling of
messges from App Queue.
*/
void APPMGRNotifyApplicationMessage(_in_ void* payload)
{
    USHORT message_index = 0;
    USHORT eng_index = 0;
    APPMGR_APPLICATION_INFO application_info = {{0}, 0};
    APPMGR_APP_MESSAGE_DATA message_data = {0};
    APPMGR_APP_NOTIFY_MESSAGE notify_data = {0};

    APPMGR_ENTRY_DBG(("APPMGRNotifyApplicationMessage"));

    if (payload != NULL)
    {
        notify_data = *(APPMGR_APP_NOTIFY_MESSAGE* )payload;
        FindIndexInMessageData(notify_data.message_id, &message_index);
        APPMGRGetApplicationInfo(f_app_message_data[message_index].application_handle, &application_info);
#ifdef FEATURE_MULTI_PROC_SYSTEM
        if( (f_app_message_data[message_index].application_handle == f_overlay_app.app_handle) &&
            (f_overlay_app.externalEngine == TRUE) )
        {
            IPCUtil_Message msg = {0};
            USHORT msg_len = 0;
            int        fd;
            void *addr = NULL;

            msg_len += sizeof(ULONG);/*for message id*/
            msg_len += sizeof(ULONG);/*for app handle*/
            msg_len += sizeof(ULONG);/*for sender id*/
            msg_len += sizeof(ULONG);/*for provider id*/
            msg_len += sizeof(ULONG);/*for message size*/
            fd = shm_open(APPMGR_SHM_APPLICATION_SEND_MESSAGE_KEY, O_RDWR | O_CREAT, 0777);
            if (fd == -1)
            {
                APPMGR_ERROR_DBG(("shm_open failed\n"));
            }
            else
            {
                if (ftruncate(fd, f_app_message_data[message_index].message_size) == -1)
                {
                     APPMGR_ERROR_DBG(("ftruncate failed\n"));
                }
                else
                {
                    /* Map memory object */
                    addr = mmap(0, f_app_message_data[message_index].message_size, PROT_READ | PROT_WRITE,
                               MAP_SHARED, fd, 0);
                    if (addr == (void *) -1)
                    {
                        APPMGR_ERROR_DBG(("mmap failed\n"));
                        addr = NULL;
                    }
                }
            }

            if (!addr)
            {
                shm_unlink(APPMGR_SHM_APPLICATION_SEND_MESSAGE_KEY);
            }
            else
            {
                memcpy(addr, f_app_message_data[message_index].message_payload, f_app_message_data[message_index].message_size);
            }

            if(addr != NULL)
            {
                APPMGR_DBG(("APPMGRNotifyApplicationMessage -> calling IPCUtil_AllocateMessage..."));

                IPCUtil_AllocateMessage(&msg, msg_len, 0);
                *(msg.msg_id) = APPMGR_RPC_MSG_ID_APP_MESSAGE;

                IPCUtil_SerializeUint32(&msg, notify_data.message_id);
                IPCUtil_SerializeUint32(&msg, f_app_message_data[message_index].application_handle);
                IPCUtil_SerializeUint32(&msg, f_app_message_data[message_index].sender_application_id);
                IPCUtil_SerializeUint32(&msg, f_app_message_data[message_index].sender_provider_id);
                IPCUtil_SerializeUint32(&msg, f_app_message_data[message_index].message_size);
                APPMGR_DBG(("APPMGRNotifyApplicationMessage -> calling APISendMsgToClient with APPMGR_RPC_MSG_ID_APP_MESSAGE..."));
                APISendMsgToClient(f_overlay_app.tag.overlay_app_handle,& msg, IPC_MSG_TYPE_ASYNC);
                /*Its a async message. Don't unlink shared memory now.. Will be done at client side...*/
            }
            else
            {
                APPMGR_ERROR_DBG(("Some problem with shared memory!!!!!"));
            }

            IPCUtil_FreeMessage(&msg);
        }
        else
#endif /* FEATURE_MULTI_PROC_SYSTEM */
        {
            eng_index = application_info.appTag;

            /* Notify Application Engines abt the state change */
            if (f_app_message_notify_handler[eng_index] != NULL)
            {
                message_data.application_handle = f_app_message_data[message_index].application_handle;
                message_data.message_id = notify_data.message_id;
                message_data.message_payload = f_app_message_data[message_index].message_payload;
                message_data.message_size = f_app_message_data[message_index].message_size;
                message_data.sender_application_id = f_app_message_data[message_index].sender_application_id;
                message_data.sender_provider_id =  f_app_message_data[message_index].sender_provider_id;
                f_app_message_notify_handler[eng_index](&message_data);
            }
        }
    }
    else
    {
        APPMGR_ERROR_DBG(("APPMGRNotifyApplicationMessage -> Invalid params "));
    }

    APPMGR_EXIT_DBG(("APPMGRNotifyApplicationMessage"));

    return;
}

/** @brief Handles the Overlay application created state
*/
void APPMGRCreateOverlayApplication(_in_ UBYTE* str_url,
                                    _in_ APPMGR_OVERLAY_PROPERTIES* property)
{
    APPMGR_APP_STATE_CHANGE_INFO state_info = {0};
#ifdef FEATURE_MULTI_PROC_SYSTEM
    IPCUtil_Message msg = {0};
    uint8_t shm_key [APPMGR_SHARED_MEM_KEY_SIZE] = {0};
    uint16_t url_len = 0;
    uint32_t unique_key = 0;
    USHORT msg_len = 0;
    APPMGR_CONTENT_TYPE contentType;
#endif /* FEATURE_MULTI_PROC_SYSTEM */

    APPMGR_ENTRY_DBG(("APPMGRCreateOverlayApplication"));

    if (str_url != NULL && property != NULL)
    {
        APPMGR_DBG(("APPMGRCreateOverlayApplication appId[%d] ProviderId[%d] url[%s]", property->application_id, property->provider_id, str_url));
        f_overlay_app.url               = APPMGRStrDup(str_url);
        f_overlay_app.property          = *property;
        /*Make output bounds as active bound while creating application first time*/
        f_overlay_app.property.overlay_active_bounds = f_overlay_app.property.overlay_output_rect;
        f_overlay_app.app_handle        = APPUTIL_GenerateApplicationHandle(FALSE);
        f_overlay_app.state = APPMGR_APP_STATE_CREATED;
#ifdef FEATURE_MULTI_PROC_SYSTEM
        url_len = strlen((char*)f_overlay_app.url);
        msg_len += sizeof(USHORT);/*for url_len*/
        if (msg_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
        {
            msg_len += sizeof(uint32_t); /*for unique-key*/
        }
        else
        {
            msg_len += (url_len + 1);/*for url + space for null termination*/
        }
        msg_len += sizeof(USHORT);/*for appType*/
        msg_len += sizeof(USHORT);/*for engineType*/

        APPMGRDetermineContentType(f_overlay_app.url, NULL, &contentType);
        APPMGR_DBG(("APPMGRCreateOverlayApplication -> calling IPCUtil_AllocateMessage..."));
        IPCUtil_AllocateMessage(&msg, msg_len, 0);

        *(msg.msg_id) = APPMGR_RPC_MSG_ID_IS_ENGINE_AVAILABLE;
        IPCUtil_SerializeUint16(&msg, strlen((char*)f_overlay_app.url));
        if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
        {
            APPMGR_DBG(("APPMGRCreateOverlayApplication -> URL Length: %d is big; using shared memory.",url_len));

            /* Msg-ID is APPMGR_RPC_MSG_ID_ENGINE_STARTUP as the same payload is used for
               subsequently used for APPMGR_RPC_MSG_ID_ENGINE_STARTUP call. */
            APPMGRRPC_SetUrlInSharedMemory(shm_key, APPMGR_SHARED_MEM_KEY_SIZE, &unique_key,
                                           f_overlay_app.url, url_len, APPMGR_RPC_MSG_ID_ENGINE_STARTUP);
            /* Unmap and unlink of shared-memory is done based on APPMGR_RPC_MSG_ID_IS_ENGINE_AVAILABLE
               response. */

            IPCUtil_SerializeUint32(&msg, unique_key);
        }
        else
        {
            IPCUtil_SerializeString(&msg, f_overlay_app.url);
        }
        IPCUtil_SerializeUint16(&msg, contentType);
        IPCUtil_SerializeUint16(&msg, f_overlay_app.property.engine_type);
        APPMGR_DBG(("APPMGRCreateOverlayApplication -> calling APISendMsgToStartUpProc with APPMGR_RPC_MSG_ID_IS_ENGINE_AVAILABLE..."));

        if(APISendMsgToStartUpProc(&msg , IPC_MSG_TYPE_SYNC) == TRUE)
        {
            f_overlay_app.externalEngine = TRUE;
            f_overlay_app.tag.overlay_app_handle = NULL;
            /*invalid overlay tag is 0xFFFF*/
            /*to prevent other logic going wrong set it as NULL*/
        }
        else
        {
            f_overlay_app.externalEngine = FALSE;
        }

        /* This is a SYNC Call; so free the shared memory. */
        if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
        {
            APPMGRRPC_FreeSharedMemory(shm_key);
        }
        IPCUtil_FreeMessage(&msg);
#endif /* FEATURE_MULTI_PROC_SYSTEM */

        /* Notify the application created notifcation */
        state_info.application_handle = f_overlay_app.app_handle;
        state_info.current_state = f_overlay_app.state;
        state_info.previous_state = APPMGR_APP_STATE_UNDEF;
        APPMGRPostSelfEvent(APPMGR_EV_APPLICATION_STATE_TRANSITION, (void* )&state_info, sizeof(state_info));
    }
    else
    {
         APPMGR_ERROR_DBG(("APPMGRCreateOverlayApplication -> Invalid params "));
    }

    APPMGR_EXIT_DBG(("APPMGRCreateOverlayApplication"));

    return;
}

/** @brief Handles the Overlay application Launching
*/
STATUS APPMGRLaunchOverlayApplication(_in_ APPMGR_CB_OVERLAY_PROPERTIES* overlay_properties, _in_ BOOLEAN force_create)
{
    STATUS status = ERROR;
    APPMGR_ENTRY_DBG(("APPMGRLaunchingOverlayApplication"));

    if(overlay_properties->url != NULL)
    {
#ifdef FEATURE_CMAF
        /*If EPG has passed a Manifest.json file as url, find a matching AppInfo*/
        AppMgr_HandleManifestFileURL(overlay_properties);
        AppMgr_UpdateAppInfoUsingLaunchURL(overlay_properties);
#endif
        /*If EPG want to launch the overlay application when application is in destroyed state store the url
        for the pending launch, if the application is in non-running state launch the url,
        If force launch is performed by EPG terminate the application and store the url for future launching */
        if (f_overlay_app.state == APPMGR_APP_STATE_UNDEF)
        {
            status = APPMGRInvokeOperation(APPMGR_CB_LAUNCH_OVERLAY_APPLICATION, (void *)overlay_properties);
        }
        else if (f_overlay_app.state == APPMGR_APP_STATE_DESTROYED)
        {
            status = OK;
            SetPendingOverlayApplicationURL(overlay_properties);
        }
        else if(force_create)
        {
            /*This represents application is already running, only if force create is requested
            we will terminate the current application and store the url for future processing   */
            status = APPMGRExitOverlayApplication();
            SetPendingOverlayApplicationURL(overlay_properties);
        }
        else
        {
            APPMGR_ERROR_DBG(("APPMGRLaunchingOverlayApplication -> Invalid overlay application state "));
        }
    }
    else
    {
        APPMGR_ERROR_DBG(("APPMGRLaunchingOverlayApplication -> Invalid URL "));
    }

    APPMGR_EXIT_DBG(("APPMGRLaunchingOverlayApplication"));
    return status;
}

/** @brief Sets the Pending Overlay Application's URL
*/
static void SetPendingOverlayApplicationURL(_in_ APPMGR_CB_OVERLAY_PROPERTIES* overlay_properties)
{
    /*If already another application is requested for launch clear and override new url*/
    if(f_new_req_overlay_properties.url != NULL)
    {
        APIFree(f_new_req_overlay_properties.url);
        f_new_req_overlay_properties.url = NULL;
    }
    f_new_req_overlay_properties.url = APIMalloc(strlen((char*)overlay_properties->url) + 1);
    if(f_new_req_overlay_properties.url != NULL)
    {
        memset(f_new_req_overlay_properties.url, 0, strlen((char*)overlay_properties->url) + 1);
        strcpy((char*)f_new_req_overlay_properties.url, (char*)overlay_properties->url);
    }
    f_new_req_overlay_properties.valid_overlay_properties = overlay_properties->valid_overlay_properties;
    f_new_req_overlay_properties.overlay_properties = overlay_properties->overlay_properties;
}


/** @brief Gets the Overlay Application's handle if running
*/
static APPMGR_APPLICATION_HANDLE GetOverlayApplicationHandle(void)
{
    APPMGR_APPLICATION_HANDLE app_handle = APPMGR_ILLEGAL_APPLICATION_HANDLE;

    if (f_overlay_app.state != APPMGR_APP_STATE_UNDEF)
    {
        app_handle = f_overlay_app.app_handle;
    }

    return app_handle;
}

/** @brief Gets the overlay application information
*/
STATUS APPMGRGetOverlayApplicationInfo(_out_ APPMGR_APPLICATION_INFO *app_info)
{
	return GetOverlayApplicationInfo(app_info);
}
static STATUS GetOverlayApplicationInfo(_out_ APPMGR_APPLICATION_INFO *app_info)
{
    STATUS status = ERROR;

    if (f_overlay_app.state != APPMGR_APP_STATE_UNDEF)
    {
        app_info->application_handle = f_overlay_app.app_handle;
        app_info->is_service_bound = f_overlay_app.property.is_service_bound;
        app_info->default_application = FALSE;
        app_info->current_state = f_overlay_app.state;
        app_info->previous_state = f_overlay_app.prev_state;
        app_info->url = f_overlay_app.url;
        app_info->appTag = f_overlay_app.tag.overlay_app_tag;
        app_info->overlay_rect = f_overlay_app.property.overlay_active_bounds;
        app_info->application_id = f_overlay_app.property.application_id;
        app_info->is_full_screen = f_overlay_app.property.is_full_screen;
        app_info->provider_id = f_overlay_app.property.provider_id;
        app_info->appData = f_overlay_app.property.appData;
        app_info->engine_type = f_overlay_app.property.engine_type;
        app_info->overlay_input_rect = f_overlay_app.property.overlay_input_rect;
        app_info->overlay_output_rect = f_overlay_app.property.overlay_output_rect;
        status = OK;
    }

    return status;
}

/** @brief Requests to find the empty(unused) message slot in message data.
*/
static STATUS FindEmptySlotInMessageData(_out_ USHORT *message_index)
{
    STATUS status = ERROR;
    USHORT out_message_index = 0;

    for (out_message_index = 0; out_message_index < MAX_ALLOWED_MESSAGE_COMMUNICATION; out_message_index++)
    {
        if (f_app_message_data[out_message_index].message_id == APPMGR_ILLEGAL_MESSAGE_ID)
        {
            *message_index = out_message_index;
            status = OK;
            break;
        }
    }

    return status;
}

/** @brief Requests to find the index of message_id in the message data.
*/
static STATUS FindIndexInMessageData(_in_ APPMGR_APPLICATION_MESSAGE_ID message_id,
                                     _out_ USHORT *message_index)
{
    STATUS status = ERROR;
    USHORT out_message_index = 0;

    for (out_message_index = 0; out_message_index < MAX_ALLOWED_MESSAGE_COMMUNICATION; out_message_index++)
    {
        if (f_app_message_data[out_message_index].message_id == message_id)
        {
            *message_index = out_message_index;
            status = OK;
            break;
        }
    }

    return status;
}

static void SetApplicationState(_in_ APPMGR_APPLICATION_HANDLE application_handle, _in_ APPMGR_APP_STATE state )
{
    if (application_handle == APPMGR_DEFAULT_EPG_APPLICATION_HANDLE)
    {
        f_default_application.previous_state = f_default_application.current_state;
        f_default_application.current_state = state;
    }
    else
    {
        f_overlay_app.prev_state = f_overlay_app.state;
        f_overlay_app.state = state;
    }
}

/* Setting the application state for the overlay application and does the corresponding
action items for other effected applications */
static STATUS     SetOverlayApplicationState(_in_ APPMGR_APP_STATE state)
{
    STATUS                      status      = ERROR;

    switch (state)
    {
        case APPMGR_APP_STATE_ACTIVE_FOCUSSED:
            if (f_default_application.current_state == APPMGR_APP_STATE_ACTIVE_FOCUSSED)
            {
                SetApplicationState(f_default_application.application_handle, APPMGR_APP_STATE_ACTIVE_UNFOCUSSED);
                SetApplicationState(f_overlay_app.app_handle, state);
                status = SendApplicationStateChangeEvent( f_default_application.application_handle);
                status = SendApplicationStateChangeEvent( f_overlay_app.app_handle);
            }
            else if (f_default_application.current_state == APPMGR_APP_STATE_MINIMIZED)
            {
                SetApplicationState(f_overlay_app.app_handle, state);
                status = SendApplicationStateChangeEvent( f_overlay_app.app_handle);
            }
            break;

        case APPMGR_APP_STATE_DESTROYED:
        case APPMGR_APP_STATE_MINIMIZED :
            SetApplicationState(f_overlay_app.app_handle, state);
            if (f_default_application.current_state == APPMGR_APP_STATE_ACTIVE_UNFOCUSSED)
            {
                SetApplicationState( f_default_application.application_handle, APPMGR_APP_STATE_ACTIVE_FOCUSSED);
            }
            else if (f_default_application.current_state == APPMGR_APP_STATE_MINIMIZED)
            {
                RestoreDefaultApplication(f_default_application.application_handle, TRUE);
            }
            status = SendApplicationStateChangeEvent( f_overlay_app.app_handle);
            status = SendApplicationStateChangeEvent( f_default_application.application_handle);
            break;

        case APPMGR_APP_STATE_ACTIVE_UNFOCUSSED:
            SetApplicationState(f_overlay_app.app_handle, state);
            status = SendApplicationStateChangeEvent( f_overlay_app.app_handle);
            break;

        default:
            APPMGR_ERROR_DBG(("SetOverlayApplicationState -> This Overlay application   state change doesn't have any impact on EPG  "));
            break;
    }

    return status;
}

/** @brief Sets the default applications information
*/
static void SetDefaultApplicationInfo(_in_ APPMGR_START_DATA *start, _in_ APP_TAG *app_tag)
{
    f_default_application.application_handle = APPMGR_DEFAULT_EPG_APPLICATION_HANDLE;
    f_default_application.is_service_bound = FALSE;
    f_default_application.default_application = TRUE;
    f_default_application.current_state = APPMGR_APP_STATE_ACTIVE_FOCUSSED;
    f_default_application.appTag = *app_tag;
    f_default_application.url = start->szStartURL;
    f_default_application.application_id = 0;
    f_default_application.provider_id = 0;
    f_default_application.engine_type = start->engine_type;
}

/** @brief Gets the default applications information
*/
static STATUS GetDefaultApplicationInfo(_out_ APPMGR_APPLICATION_INFO *app_info)
{
    STATUS status = ERROR;

    if (f_default_application.application_handle != APPMGR_ILLEGAL_APPLICATION_HANDLE)
    {
        app_info->application_handle = f_default_application.application_handle;
        app_info->is_service_bound = f_default_application.is_service_bound;
        app_info->default_application = f_default_application.default_application;
        app_info->current_state = f_default_application.current_state;
        app_info->previous_state = f_default_application.previous_state;
        app_info->url = f_default_application.url;
        app_info->appTag = f_default_application.appTag;
        app_info->application_id = 0;
        app_info->provider_id = 0;
        app_info->is_full_screen = TRUE;
        app_info->engine_type = f_default_application.engine_type;
        status = OK;
    }

    return status;
}

/** @brief Gets the default Application's handle if running
*/
static APPMGR_APPLICATION_HANDLE GetDefaultApplicationHandle(void)
{
    return f_default_application.application_handle;
}



/* Notfiy default EPG/overlay application state change should not be done in the same context. So posting it to the internal application queue */
static STATUS SendApplicationStateChangeEvent(_in_ APPMGR_APPLICATION_HANDLE application_handle)
{
    STATUS                      status      = ERROR;
    APPMGR_APP_STATE_CHANGE_INFO app_state_info = {0};

    app_state_info.application_handle = application_handle;
    if (application_handle == APPMGR_DEFAULT_EPG_APPLICATION_HANDLE)
    {
        app_state_info.current_state = f_default_application.current_state;
        app_state_info.previous_state = f_default_application.previous_state;
    }
    else
    {
        app_state_info.current_state = f_overlay_app.state ;
        app_state_info.previous_state = f_overlay_app.prev_state;
    }
    status = APPMGRPostSelfEvent(APPMGR_EV_APPLICATION_STATE_TRANSITION, (void* )&app_state_info, sizeof(app_state_info));

    return status;
}



/* Setting the application state for the default application and does the corresponding action items for other effected applications */
static STATUS SetDefaultApplicationState(_in_ APPMGR_APP_STATE state )
{
    STATUS                      status      = ERROR;

    switch (state)
    {
        case APPMGR_APP_STATE_ACTIVE_FOCUSSED:
            if (f_overlay_app.state == APPMGR_APP_STATE_ACTIVE_FOCUSSED)
            {
                SetApplicationState(f_overlay_app.app_handle, APPMGR_APP_STATE_ACTIVE_UNFOCUSSED);
                SetApplicationState(f_default_application.application_handle, state);
                status = SendApplicationStateChangeEvent( f_overlay_app.app_handle);
                status = SendApplicationStateChangeEvent(f_default_application.application_handle);
            }
            else if (f_overlay_app.state == APPMGR_APP_STATE_DESTROYED || f_overlay_app.state == APPMGR_APP_STATE_MINIMIZED)
            {
                SetApplicationState(f_default_application.application_handle, state);
                status = SendApplicationStateChangeEvent( f_default_application.application_handle);
            }
            break;
        case APPMGR_APP_STATE_MINIMIZED :
            if (f_overlay_app.state == APPMGR_APP_STATE_MINIMIZED)
            {
                SetApplicationState(f_default_application.application_handle, state);
                APPMGRRestoreOverlayApplication(TRUE);
                status = SendApplicationStateChangeEvent( f_default_application.application_handle);
                status = SendApplicationStateChangeEvent( f_overlay_app.app_handle);
            }
            else
            {
                if (f_default_application.current_state == APPMGR_APP_STATE_ACTIVE_UNFOCUSSED)
                {
                    SetApplicationState(f_default_application.application_handle, state);
                    status = SendApplicationStateChangeEvent( f_default_application.application_handle);
                }
            }
            break;
        default:
            APPMGR_ERROR_DBG(("SetDefaultApplicationState -> This EPG   state change doesn't have any impact on Overlay  "));
            break;
    }

    return status;
}

/** @brief Minimize the default Application
 */
static STATUS MinimizeDefaultApplication(_in_ APPMGR_APPLICATION_HANDLE application_handle)
{
    STATUS      status      = ERROR;

    if (f_default_application.current_state == APPMGR_APP_STATE_ACTIVE_FOCUSSED ||
        f_default_application.current_state == APPMGR_APP_STATE_ACTIVE_UNFOCUSSED)
    {
         /* Application is minimized */
        status = SetDefaultApplicationState(APPMGR_APP_STATE_MINIMIZED);
    }
    else
    {
        APPMGR_ERROR_DBG(("MinimizeDefaultApplication -> Not allowed for this state "));
    }

    return status;
}

/** @brief Set forcus for the default Application
 */
static STATUS SetFocusForDefaultApplication(_in_ APPMGR_APPLICATION_HANDLE application_handle,
                                            BOOLEAN focus)
{
    STATUS      status      = ERROR;

    if (focus == TRUE)
    {
        /* Set the foucs to the Application */
        if (f_default_application.current_state == APPMGR_APP_STATE_ACTIVE_UNFOCUSSED)
        {
            status = SetDefaultApplicationState(APPMGR_APP_STATE_ACTIVE_FOCUSSED);
        }
    }
    else
    {
        /* Remove the focus from the Application */
        if (f_default_application.current_state == APPMGR_APP_STATE_ACTIVE_FOCUSSED)
        {
            status = SetDefaultApplicationState(APPMGR_APP_STATE_ACTIVE_UNFOCUSSED);
        }
    }

    return status;
}

/** @brief Restore the default Application from minimize state
 */
static STATUS RestoreDefaultApplication(_in_ APPMGR_APPLICATION_HANDLE application_handle,
                                        BOOLEAN is_focussed)
{
    STATUS      status      = ERROR;
    APPMGR_APP_STATE app_state = 0;

    if (f_default_application.current_state == APPMGR_APP_STATE_MINIMIZED)
    {
        app_state = (is_focussed == TRUE)? APPMGR_APP_STATE_ACTIVE_FOCUSSED:APPMGR_APP_STATE_ACTIVE_UNFOCUSSED;
         /* Set Application state */
        status = SetDefaultApplicationState(app_state);
    }
    else if ((f_default_application.current_state == APPMGR_APP_STATE_ACTIVE_UNFOCUSSED) &&
             (is_focussed == TRUE))
    {
        /* In case restore is called for un-focussed application,
           change the focus to the application */
        status = SetFocusForDefaultApplication(application_handle, TRUE);
    }

    return status;
}

static APPMGR_APP_STATE_MASK GetApplicationStateMask(_in_ APPMGR_APPLICATION_HANDLE application_handle)
{
    APPMGR_APP_STATE state = APPMGR_APP_STATE_UNDEF;
    APPMGR_APP_STATE_MASK ret_state_mask = APPMGR_APP_STATE_MASK_MAX;

    if ( application_handle == APPMGR_DEFAULT_EPG_APPLICATION_HANDLE)
    {
        state = f_default_application.current_state;
    }
    else if (application_handle == GetOverlayApplicationHandle())
    {
        state = f_overlay_app.state;
    }

    if (state != APPMGR_APP_STATE_UNDEF)
    {
        switch(state)
        {
            case APPMGR_APP_STATE_LOADING:
                ret_state_mask = APPMGR_APP_STATE_LOADING_MASK;
                break;
            case APPMGR_APP_STATE_ACTIVE_FOCUSSED:
                ret_state_mask = APPMGR_APP_STATE_FOCUSSED_MASK;
                break;
            case APPMGR_APP_STATE_ACTIVE_UNFOCUSSED:
                ret_state_mask = APPMGR_APP_STATE_UNFOCUSSED_MASK;
                break;
            case APPMGR_APP_STATE_PAUSED:
                ret_state_mask = APPMGR_APP_STATE_PAUSED_MASK;
                break;
            case APPMGR_APP_STATE_MINIMIZED:
                ret_state_mask = APPMGR_APP_STATE_HIDDEN_MASK;
                break;
            default:
                APPMGR_ERROR_DBG(("GetApplicationStateMask -> Current application state filtering is not allowed "));
                break;
        }
    }

    return ret_state_mask;
}

static BOOLEAN ProcessApplicationStateFilter(_in_ APPMGR_APPLICATION_HANDLE application_handle,
                                             _in_ APPMGR_APP_STATE_MASK state_mask)
{
    BOOLEAN add_to_list = FALSE;
    APPMGR_APP_STATE_MASK application_state_mask = GetApplicationStateMask(application_handle);

    if ((application_state_mask & state_mask) == application_state_mask)

    {
        add_to_list = TRUE;
    }

    return add_to_list;
}

static APPMGR_APP_EXECUTION_MODE_MASK GetApplicationExecutionModeMask(_in_ APPMGR_APPLICATION_HANDLE application_handle)
{
    APPMGR_APP_EXECUTION_MODE_MASK ret_execution_mode_mask = APPMGR_APP_STATE_MASK_MAX;

    if ( application_handle == APPMGR_DEFAULT_EPG_APPLICATION_HANDLE)
    {
        ret_execution_mode_mask = APPMGR_APP_EXECUTION_MODE_STANDALONE_DEFAULT_MASK;
    }
    else if (application_handle == GetOverlayApplicationHandle())
    {
        ret_execution_mode_mask = APPMGR_APP_EXECUTION_MODE_OVERLAY_MASK;
    }

    return ret_execution_mode_mask;

}

static BOOLEAN ProcessApplicationExecutionModeFilter(_in_ APPMGR_APPLICATION_HANDLE application_handle,
                                                     _in_ APPMGR_APP_EXECUTION_MODE_MASK execution_mode_mask)
{
    BOOLEAN add_to_list = FALSE;
    APPMGR_APP_EXECUTION_MODE_MASK application_execution_mask = GetApplicationExecutionModeMask(application_handle);

    if ( (application_execution_mask & execution_mode_mask) == application_execution_mask)
    {
        add_to_list = TRUE;
    }

    return add_to_list;
}

static APPMGR_APP_TYPE_MASK GetApplicationTypeMask(_in_ APPMGR_APPLICATION_HANDLE application_handle)
{
    APPMGR_APP_TYPE_MASK ret_app_type_mask = APPMGR_APP_TYPE_MASK_MAX;
    BOOLEAN is_app_service_bound = FALSE;

    if (application_handle == APPMGR_DEFAULT_EPG_APPLICATION_HANDLE)
    {
        is_app_service_bound = f_default_application.is_service_bound;
    }
    else if (application_handle == GetOverlayApplicationHandle())
    {
        is_app_service_bound = f_overlay_app.property.is_service_bound;
    }

    if (is_app_service_bound == FALSE)
    {
        ret_app_type_mask = APPMGR_APP_TYPE_SERIVCE_UNBOUND_MASK;
    }
    else
    {
        ret_app_type_mask = APPMGR_APP_TYPE_SERIVCE_BOUND_MASK;
    }

    return ret_app_type_mask;
}

static BOOLEAN ProcessApplicationTypeFilter(_in_ APPMGR_APPLICATION_HANDLE application_handle,
                                            _in_ APPMGR_APP_TYPE_MASK app_type)
{
    BOOLEAN add_to_list = FALSE;
    APPMGR_APP_TYPE_MASK application_type_mask = GetApplicationTypeMask(application_handle);

    if ((application_type_mask & app_type) == application_type_mask)
    {
        add_to_list = TRUE;
    }

    return add_to_list;
}

/* @brief filters the loaded applications with the given application filters  */
static BOOLEAN ProcessApplicationFilter(_in_ APPMGR_APPLICATION_HANDLE application_handle,
                                        _in_ APPMGR_APPLICATION_FILTER *application_filter)
{
    BOOLEAN add_to_list = TRUE;

    if (add_to_list == TRUE)
    {
        if ((application_filter->filter_mask & APPMGR_LIST_FILTER_MASK_APP_STATE) == APPMGR_LIST_FILTER_MASK_APP_STATE)
        {
            add_to_list = ProcessApplicationStateFilter(application_handle, application_filter->state_mask);
        }
    }
    if (add_to_list == TRUE)
    {
        if ((application_filter->filter_mask & APPMGR_LIST_FILTER_MASK_APP_MODE) == APPMGR_LIST_FILTER_MASK_APP_MODE)
        {
            add_to_list = ProcessApplicationExecutionModeFilter(application_handle, application_filter->execution_mode_mask);
        }
    }
    if (add_to_list == TRUE)
    {
        if ((application_filter->filter_mask & APPMGR_LIST_FILTER_MASK_APP_TYPE) == APPMGR_LIST_FILTER_MASK_APP_TYPE)
        {
            add_to_list = ProcessApplicationTypeFilter(application_handle, application_filter->type_mask);
        }
    }

    return add_to_list;
}
/** @brief Registers Application property change Handler
 */
void APPMGRRegisterApplicationPropertyChangeHandler(_in_ APP_TAG appTag,
                                                 _in_ APPMGR_PROPERTY_CHANGE_HANDLER handler)
{
    APPMGR_ENTRY_DBG(("APPMGRRegisterApplicationPropertyChangeHandler"));
    APPMGR_DBG(("APPMGRRegisterApplicationPropertyChangeHandler: Handler Registered = [%p] & appTag = %d ", handler, appTag));
    f_notify_app_property_handler[appTag] = handler;
    APPMGR_EXIT_DBG(("APPMGRRegisterApplicationPropertyChangeHandler"));
}

/** @brief Notify Application property change notification
*/
STATUS APPMGRNotifyApplicationPropertyChange(_in_ ULONG event, _in_ void* payload)
{
    STATUS status = ERROR;
    APPMGR_ENTRY_DBG(("APPMGRNotifyApplicationPropertyChange"));

    if((event == APPMGR_EV_APPLICATION_PROPERTY_CHANGE) && (payload != NULL) )
    {
        APPMGR_APP_PROPERTY_CHANGE_INFO property_info   = *(APPMGR_APP_PROPERTY_CHANGE_INFO*)payload;
        USHORT eng_index = 0;
        /* Notify all Application Engines about property change */
        for (eng_index = 0; eng_index < MAX_REGISTERED_ENGINES; eng_index++)
        {
            if (f_notify_app_property_handler[eng_index] != NULL)
            {
                f_notify_app_property_handler[eng_index](property_info.application_handle ,property_info.property_type);
            }
        }
#ifdef FEATURE_MULTI_PROC_SYSTEM
        if(f_overlay_app.externalEngine == TRUE)
        {
            IPCUtil_Message msg = {0};
            USHORT msg_len = 0;

            msg_len += sizeof(APPMGR_APP_PROPERTY_CHANGE_INFO);

            APPMGR_DBG(("APPMGRNotifyApplicationPropertyChange -> calling IPCUtil_AllocateMessage..."));
            IPCUtil_AllocateMessage(&msg, msg_len, 0);
            *(msg.msg_id) = APPMGR_RPC_MSG_ID_APP_PROPERTY_CHANGE;

            IPCUtil_SerializeUint32(&msg, property_info.application_handle);
            IPCUtil_SerializeUint16(&msg, property_info.property_type);
            APPMGR_DBG(("APPMGRNotifyApplicationPropertyChange -> calling APISendMsgToClient with APPMGR_RPC_MSG_ID_APP_PROPERTY_CHANGE..."));
            status = APISendMsgToClient(f_overlay_app.tag.overlay_app_handle, &msg, IPC_MSG_TYPE_ASYNC);
            IPCUtil_FreeMessage(&msg);
        }
#endif /* FEATURE_MULTI_PROC_SYSTEM */
    }
    else
    {
        APPMGR_ERROR_DBG(("Either wrong notification or null payload!!!!"));
    }

    APPMGR_ENTRY_DBG(("APPMGRNotifyApplicationPropertyChange"));
    return status;
}

static STATUS SetApplicationBounds(_in_ APPMGR_RECTANGLE *rect_bounds)
{
    STATUS status = OK;
    APPMGR_APP_PROPERTY_CHANGE_INFO property_info = {0};
    APPMGR_ENTRY_DBG(("SetApplicationBounds"));

    if(rect_bounds != NULL)
    {
        APPMGR_DBG(("Default Bounds [%d %d %d %d]", f_overlay_app.property.overlay_input_rect.x, f_overlay_app.property.overlay_input_rect.y,
        f_overlay_app.property.overlay_input_rect.width, f_overlay_app.property.overlay_input_rect.height));

        APPMGR_DBG(("New Bounds [%d %d %d %d]", rect_bounds->x, rect_bounds->y,
        rect_bounds->width, rect_bounds->height));

        if( (rect_bounds->width != 0) && (rect_bounds->height != 0) &&
            (rect_bounds->x >= f_overlay_app.property.overlay_input_rect.x) &&
            (rect_bounds->y >= f_overlay_app.property.overlay_input_rect.y) &&
            ((rect_bounds->x + rect_bounds->width) <= (f_overlay_app.property.overlay_input_rect.x + f_overlay_app.property.overlay_input_rect.width)) &&
            ((rect_bounds->y + rect_bounds->height) <= (f_overlay_app.property.overlay_input_rect.y + f_overlay_app.property.overlay_input_rect.height)) )
        {
            f_overlay_app.property.overlay_active_bounds.x = rect_bounds->x;
            f_overlay_app.property.overlay_active_bounds.y = rect_bounds->y;
            f_overlay_app.property.overlay_active_bounds.width = rect_bounds->width;
            f_overlay_app.property.overlay_active_bounds.height = rect_bounds->height;
            property_info.property_type = APPMGR_OVERLAY_PROPERTY_BOUNDS;
            property_info.application_handle = f_overlay_app.app_handle;
            APPMGRPostSelfEvent(APPMGR_EV_APPLICATION_PROPERTY_CHANGE, (void* )&property_info, sizeof(property_info));
        }
        else
        {
            status = ERROR;
            APPMGR_ERROR_DBG(("Wrong Bound parameters!!!!"));
        }
    }
    else
    {
        status = ERROR;
        APPMGR_ERROR_DBG(("Overlay rect is Null"));
    }

    APPMGR_EXIT_DBG(("SetApplicationBounds"));
    return status;
}

/** @brief Sets the application bounds
 */
 STATUS APPMGRSetApplicationBounds(_in_ APPMGR_APPLICATION_HANDLE application_handle, _in_ APPMGR_RECTANGLE *rect_bounds)
 {
    STATUS status = ERROR;
    LOCK_APPMGR_MUTEX;
    APPMGR_ENTRY_DBG(("APPMGRSetApplicationBounds"));
    if (application_handle == APPMGR_DEFAULT_EPG_APPLICATION_HANDLE)
    {
        APPMGR_ERROR_DBG(("Trying to set bound for EPG!!! Not Allowed!!!!"));
    }
    else if (GetOverlayApplicationHandle() == application_handle)
    {
        status = SetApplicationBounds(rect_bounds);
    }
    APPMGR_EXIT_DBG(("APPMGRSetApplicationBounds"));
    UNLOCK_APPMGR_MUTEX;
    return status;
 }
#endif /* FEATURE_OVERLAY_APP */

/** @brief Retrieves the HID device Info
*/

#ifdef FEATURE_HID_SUPPORT
STATUS APPMGRGetHIDDeviceInfo(APPMGR_HID_DEVICE_INFO *hid_dev_info,USHORT *num_of_device)
{
    STATUS              status              = ERROR ;
    PNP_DEVICE_INFO_EX dev_info[APPMGR_MAX_HID_DEVICE] = {0};
    USHORT device_index = 0;
    APPMGR_ENTRY_DBG((" APPMGRGetHIDDeviceInfo "));

    status = APIGetPnPDeviceInfoList (&dev_info,num_of_device, BUS_TYPE_ANY, PNP_DEVICE_HID);
    if((status == OK) && (*num_of_device > 0))
    {
        for(device_index = 0; device_index < *num_of_device; device_index++)
        {
            hid_dev_info[device_index].device_class = dev_info[device_index].device_info.usb_device_info.device_class;
            hid_dev_info[device_index].protocol = dev_info[device_index].device_info.usb_device_info.protocol;
            (void)memcpy(&hid_dev_info[device_index].device_name,dev_info[device_index].device_info.usb_device_info.device_name,MAX_LENGTH_DEVICE_NAME);
        }
    }
    else
    {
        APPMGR_ERROR_DBG(("Retrieving HID device info failed status %d num_of_device %d",status,*num_of_device));
    }
    APPMGR_EXIT_DBG(("APPMGRGetHIDDeviceInfo"));
    return status;
}
#endif /* FEATURE_HID_SUPPORT */


STATUS APPMGRApplicationHideHandler(_in_ ULONG event, _in_ void* payload)
{
    APPMGR_ENTRY_DBG((" APPMGRApplicationHideHandler "));
    APP_STACK_ENTRY *tos = NULL;
    APPMGR_APP_DESTROY_PARAMS appDestroyParams ={0};
    APPMGR_APP_HIDE_PARAMS *appHideParams = (APPMGR_APP_HIDE_PARAMS*)payload;
    APP_TAG             app_tag;
    tos = APPMGR_Internal_Peek();
    if(tos != NULL)
    {
        APPMGR_DBG(("APPMGRApplicationHideHandler -> calling APPMGR_Internal_hide... with appHandle[%d] launchPrevApp[%d] ",tos->appHandle, TRUE ));
        appDestroyParams.requestId = 0;
        appDestroyParams.appHandle = tos->appHandle;
        appDestroyParams.launchPrevApp = TRUE;
        app_tag = tos->tag.appTag;
        if(appHideParams != NULL )
        {
            APPMGR_DBG(("APPMGRApplicationHideHandler hide params as requestId[%d] appHandle[%d] popStack[%d] ",appHideParams->requestId, appHideParams->appHandle, appHideParams->popStack));
            appDestroyParams.requestId = appHideParams->requestId;
            appDestroyParams.appHandle = appHideParams->appHandle;

            if(appHideParams->popStack == TRUE )
            {
                APPMGR_DBG((" APPMGRApplicationHideHandler calling  APPMGR_Internal_Pop "));
                APPMGR_Internal_Pop();
            }
        }
        else
        {
            APPMGR_DBG(("APPMGRApplicationHideHandler failed as received null hide params "));
        }
        APPMGR_Internal_hide(app_tag, &appDestroyParams);
    }
    APPMGR_EXIT_DBG((" APPMGRApplicationHideHandler "));
    return OK;
}


#ifdef FEATURE_MULTI_PROC_SYSTEM

STATUS APPMGRApplicationHideCompleteHandler(_in_ ULONG event, _in_ void* payload)
{

    APPMGR_APP_DESTROY_PARAMS *appDestroyParams = (APPMGR_APP_DESTROY_PARAMS *)payload;
    APPMGR_DBG((" Entering APPMGRApplicationHideCompleteHandler fHidingAll [%d] fAppfinished [%d]  ",fHidingAll,fAppfinished));

#ifdef FEATURE_CMAF
    APPMGR_Request_Reply_Data replyData = {0};
#endif

#ifdef FEATURE_OVERLAY_APP
    if(f_overlay_app.state == APPMGR_APP_STATE_UNDEF) /*this is the case of NON_OVERLAY*/
    {
#endif
        /* Notify Application Destroy status to the registered engine */
        if(appDestroyParams != NULL )
        {
#ifdef FEATURE_CMAF
            replyData.appHandle = appDestroyParams->appHandle;
            replyData.requestId = appDestroyParams->requestId;
            replyData.status    = appDestroyParams->status;
            if(fApplicationTag != NULL )
            {
                APPMGR_DBG(("APPMGRApplicationHideCompleteHandler notifying APPMGR_CMAF_Destroy_Request for appHandle[%d] ",appDestroyParams->appHandle));
                APPMGR_Internal_SendCMAFRequestStatus(fApplicationTag, APPMGR_CMAF_Destroy_Request, &replyData);
            }


            if(appDestroyParams->launchPrevApp == FALSE)
            {
                if( fHidingAll )
                    fHidingAll = FALSE;
                APPMGR_DBG(("APPMGRApplicationHideCompleteHandler ignoring HideComplete for requestId[%d] appHandle[%d] launchPrevApp[%d] ",appDestroyParams->requestId, appDestroyParams->appHandle, appDestroyParams->launchPrevApp));
                return OK;
            }
#endif /* FEATURE_CMAF */
            if(fAppfinished == FALSE)
            {
                APP_STACK_ENTRY *tos = APPMGR_Internal_Peek();
                if(appDestroyParams->isEngineStopNeeded == TRUE)
                {
#ifdef FEATURE_CMAF
                    APPMGR_DBG((" APPMGRApplicationHideCompleteHandler APPMGRStopEngine with url[%s]  ",f_latest_launch_url));
                    APPMGRStopEngine(f_latest_launch_url);
#else
                    APPMGRStopEngine(tos->szURL);
#endif

                }

                if(tos != NULL)
                {
                    tos->tag.tag = NULL;

                    AppMgr_TerminateDavinciClient( tos->gfx_clnt_hndl, FALSE );

                    APPMGR_DBG(("APPMGRApplicationHideCompleteHandler -> calling APPMGRHideComplete...destroy gfx_clnt_hndl[%d] appHandle[%d]",tos->gfx_clnt_hndl, tos->appHandle));
                }
                else
                {
                    APPMGR_DBG(("In APPMGRApplicationHideCompleteHandler peek is NULL "));
                }
                   APPMGRHideComplete(appDestroyParams->appHandle, appDestroyParams);

            }
            else
            {
                APPMGR_DBG((" APPMGRApplicationHideCompleteHandler fAppfinished is true "));
                if(appDestroyParams->isEngineStopNeeded == TRUE)
                {
#ifdef FEATURE_CMAF
                     APPMGRStopEngine(f_latest_launch_url);
#else

                     APPMGRStopEngine(previousURL);
#endif

                }

                AppMgr_TerminateDavinciClient( f_gfx_client_handle, FALSE );

                APPMGR_DBG((" APPMGRApplicationHideCompleteHandler -> calling APPMGRHideComplete... destroy f_gfx_client_handle[%d] ",f_gfx_client_handle ) );

                APPMGRHideComplete(appDestroyParams->appHandle, appDestroyParams);

                fAppfinished = FALSE;
                if(previousURL != NULL)
                {
                    APIFree(previousURL);
                    previousURL = NULL;
                }
                else
                {
                    APPMGR_DBG(("In APPMGRApplicationHideCompleteHandler previousURL is NULL "));
                }
            }
        }
        else
        {
            APPMGR_DBG(("APPMGRApplicationHideCompleteHandler called with null appDestroyparams, not notifying status to registered engine "));
        }

#ifdef FEATURE_OVERLAY_APP
    }
    else
    {
        APPMGR_DBG(("In APPMGRApplicationHideCompleteHandler in overlay cleaning up state "));
        f_overlay_app.tag.overlay_app_handle = NULL;
#ifdef FAETURE_CLEAR_VIEW_MODE_WEBKIT
        ApiCaSetTempClearmodeViewingPermission(TEMP_CLEAR_MODE_VIEWING_NOT_ALLOWED);
#endif
        AppMgr_TerminateDavinciClient( f_gfx_client_handle, FALSE );

#ifdef FEATURE_CMAF
        if(appDestroyParams->isForceStopNeeded == TRUE)
        {
            APPMGRForceStopEngine(f_latest_launch_url);
        }
        else
        {
            APPMGRStopEngine(f_latest_launch_url);
        }
#else
        if(appDestroyParams->isForceStopNeeded == TRUE)
        {
            APPMGRForceStopEngine(f_overlay_app.url);
        }
        else
        {
            APPMGRStopEngine(f_overlay_app.url);
        }
#endif

    }
#endif
    APPMGR_EXIT_DBG((" APPMGRApplicationHideCompleteHandler "));
    return OK;
}


STATUS APPMGRApplicationStartHandler(_in_ ULONG event, _in_ void* payload)
{
    return OK;
}

STATUS APPMGRApplicationFinishHandler(_in_ ULONG event, _in_ void* payload)
{
    APPMGR_APP_FINISH_PARAM *app_finish_param = (APPMGR_APP_FINISH_PARAM*)payload;
    APPMGR_ENTRY_DBG(("APPMGRApplicationFinishHandler"));
    if(app_finish_param->launchPrevApp == TRUE)
    {
        APPMGR_DBG(("APPMGRApplicationFinishHandler calling APPMGRApplicationFinished with exitAllInteractive[%d] ",app_finish_param->exitAllInteractive));
        APPMGRApplicationFinished(app_finish_param->exitAllInteractive);
    }
    else
    {
        APPMGR_DBG(("APPMGRApplicationFinishHandler calling APPMGR_Server_AppDestroy with appHandle[%d] launchPrevApp[%d] ",app_finish_param->appHandle, app_finish_param->launchPrevApp));
#ifdef FEATURE_CMAF
        APPMGR_Server_AppDestroy(app_finish_param->requestId, app_finish_param->appHandle, app_finish_param->launchPrevApp);
#endif /* FEATURE_CMAF */
    }
    APPMGR_EXIT_DBG(("APPMGRApplicationFinishHandler"));
	return OK;
}

STATUS APPMGRApplicationEngineStoppedHandler(_in_ ULONG event, _in_ void* payload)
{
    APPMGR_ENTRY_DBG(("APPMGRApplicationEngineStoppedHandler"));
    if ( (fIPGExitCompletedCallback != NULL) && (fAppStackLevel == TOS) )
    {
        APPMGR_DBG(("APPMGRApplicationEngineStoppedHandler -> calling registered exitCompleted callback"));
        (*fIPGExitCompletedCallback)();
    }
    APPMGR_EXIT_DBG(("APPMGRApplicationEngineStoppedHandler"));
	return OK;
}


void AppMgr_Handle_Hide_complete(APPMGR_APP_DESTROY_PARAMS *appDestroyParams )
{
    APPMGR_ENTRY_DBG(("  AppMgr_Handle_Hide_complete"));
    APPMGRPostSelfEvent(APPMGR_EV_APPLICATION_HIDE_COMPLETE, (void *)appDestroyParams, sizeof(APPMGR_APP_DESTROY_PARAMS));
    APPMGR_EXIT_DBG((" AppMgr_Handle_Hide_complete "));
}

STATUS AppMgr_EngineDestroyed_Handler(ULONG event)
{
    APP_STACK_ENTRY *tos = NULL;
    STATUS status = ERROR;
    APPMGR_ENTRY_DBG((" AppMgr_EngineDestroyed_Handler "));
#ifdef FEATURE_OVERLAY_APP
    if((f_overlay_app.state != APPMGR_APP_STATE_UNDEF) && (f_overlay_app.externalEngine == TRUE) && (f_overlay_app.tag.overlay_app_handle != NULL))
    {

        if(event == APPMGR_RPC_MSG_ID_ENGINE_HANGED)
        {
            IPCUtil_Message msg = {0};
            USHORT msg_len = 0;

            msg_len += sizeof(UBYTE);
            msg_len += sizeof(USHORT);/*for url_len*/
            msg_len += (strlen((char*)f_overlay_app.url) + 1);/*for url + space for null termination*/

            IPCUtil_AllocateMessage(&msg, msg_len, 0);
            *(msg.msg_id) = APPMGR_RPC_MSG_ID_KILL_ENGINE;
            /*URL has to be checked and then appropriate value has to be sent in future*/
            IPCUtil_SerializeUint8(&msg, PROCESS_TYPE_APPLICATION);
            IPCUtil_SerializeUint16(&msg, strlen((char*)f_overlay_app.url));
            IPCUtil_SerializeString(&msg, f_overlay_app.url);

            APPMGR_DBG(("APPMGRStopEngine  -> calling APISendMsgToStartUpProc with APISendMsgToStartUpProc for BROWSER process..."));
            APISendMsgToStartUpProc(&msg ,IPC_MSG_TYPE_SYNC);
            IPCUtil_FreeMessage(&msg);
        }
        AppMgr_TerminateDavinciClient( f_overlay_app.gfx_clnt_hndl, TRUE );
        APPENGRPCSERVER_SelfDestroyClient();
        APIClientSelfDestroy(f_overlay_app.tag.overlay_app_handle);

        f_overlay_app.tag.overlay_app_handle = NULL;

        if(fApplicationTag != NULL)
        {
            fApplicationTag = NULL;
            fIsApplicationProcessInitiatedOnBootUp = TRUE;
        }
        f_overlay_app.tag.overlay_app_handle = NULL;

        f_overlay_app.state = APPMGR_APP_STATE_CREATED;
        APPMGR_DBG(("AppMgr_EngineDestroyed_Handler -> unexpected cransh !!! relaunching overlay APP "));

        /*APPMGRShowOverlayApplication might call start of internal. No need of routing start through TaskApp() as It will be a fresh start for engine*/
        APPMGRShowOverlayApplication(f_overlay_app.url,f_overlay_app.property.engine_type,  f_overlay_app.overlay_start_focus_state);
    }
    else
    {
#endif
        tos = APPMGR_Internal_Peek();
        /*tos->tag.tag will be NULL if it were an intentional exit*/
        if( (tos != NULL) && (tos->externalEngine == TRUE) )
        {
            APPMGR_SHOW_DATA appmgr_show_data = {0};
            /*This is the case of unexpected crash in Application Engine */

            if(event == APPMGR_RPC_MSG_ID_ENGINE_HANGED)
            {
                IPCUtil_Message msg = {0};
                USHORT msg_len = 0;

                msg_len += sizeof(UBYTE);
                msg_len += sizeof(USHORT);/*for url_len*/
                msg_len += (strlen((char*)tos->szURL) + 1);/*for url + space for null termination*/

                IPCUtil_AllocateMessage(&msg, msg_len, 0);
                *(msg.msg_id) = APPMGR_RPC_MSG_ID_KILL_ENGINE;
                /*URL has to be checked and then appropriate value has to be sent in future*/
                IPCUtil_SerializeUint8(&msg, PROCESS_TYPE_APPLICATION);
                IPCUtil_SerializeUint16(&msg, strlen((char*)tos->szURL));
                IPCUtil_SerializeString(&msg, tos->szURL);

                APPMGR_DBG(("APPMGRStopEngine  -> calling APISendMsgToStartUpProc with APISendMsgToStartUpProc for BROWSER process..."));
                APISendMsgToStartUpProc(&msg ,IPC_MSG_TYPE_SYNC);
                IPCUtil_FreeMessage(&msg);
            }
            AppMgr_TerminateDavinciClient( tos->gfx_clnt_hndl, TRUE );
            APPENGRPCSERVER_SelfDestroyClient();
            APIClientSelfDestroy(tos->tag.tag);

            if(fApplicationTag != NULL)
            {
                fApplicationTag = NULL;
                fIsApplicationProcessInitiatedOnBootUp = TRUE;
            }

            /* try launching same app again */
            appmgr_show_data.url = APPMGRStrDup(tos->szURL);
            appmgr_show_data.appType = tos->appType;
            appmgr_show_data.engineType = tos->engineType;

            APPMGR_DBG(("AppMgr_EngineDestroyed_Handler -> unexpected crash !!! relaunching APP with URL : %s , appType : %d , engineType : %d ",tos->szURL, tos->appType, tos->engineType));
            APPMGRShowApplication(appmgr_show_data);
            APIFree(appmgr_show_data.url);
        }
#ifdef FEATURE_OVERLAY_APP
    }
#endif
    APPMGR_EXIT_DBG((" AppMgr_EngineDestroyed_Handler "));
    return OK;
}

void AppMgr_EngineStopped_Handler()
{
    APPMGR_ENTRY_DBG((" AppMgr_EngineStopped_Handler "));
#ifdef FEATURE_OVERLAY_APP
    if(f_overlay_app.state == APPMGR_APP_STATE_UNDEF)
    {
#endif
        ULONG dummy_payload = 0x100;
        APPMGRPostSelfEvent(APPMGR_EV_APPLICATION_ENGINE_STOPPED, (void *)&dummy_payload, sizeof(ULONG));
#ifdef FEATURE_OVERLAY_APP
    }
    else
    {
        SetOverlayApplicationState(APPMGR_APP_STATE_DESTROYED);
    }
#endif
    APPMGR_EXIT_DBG((" AppMgr_EngineStopped_Handler "));
}

void AppMgr_Launch_Application_Externally(BOOLEAN startApplication)
{
    IPCUtil_Message msg = {0};
    USHORT msg_len = 0;
    APPMGR_CONTENT_TYPE contentType;
    STATUS status = ERROR;
    APP_STACK_ENTRY *tos = NULL;
    APPMGR_START_DATA start = {0};
    uint32_t unique_key = 0;
    UBYTE appType = 0;
    UBYTE shm_key [APPMGR_SHARED_MEM_KEY_SIZE] = {0};
    USHORT url_len = 0;
#ifdef FEATURE_CMAF
    ULONG curFocusApphandle  = APPMGR_OBJECT_ILLEGAL_HANDLE;
    ULONG appHandle = APPMGR_OBJECT_ILLEGAL_HANDLE;
    APPMGR_Request_Reply_Data            replyData = {0};
#endif


#ifdef FEATURE_APPSTORE
#ifdef FEATURE_NGBH_SUPPORT
    ULONG len = 0;
    APPLICATION_TYPE apptype = A_NONE;
    ApplicationInfo *appInfo = NULL;
#endif
#endif
    APPMGR_ENTRY_DBG((" AppMgr_Launch_Application_Externally "));

#ifdef FEATURE_MULTIPLE_APP_CLIENTS_SUPPORT
    /* Pulling the information based on the engine type and version(processname_CLIENT_VERSION) mentioned in the process.cfg */
    fApplicationTag = APPMGRRPC_GetConnectedClientTag(f_overlay_app.property.engine_type);
    if(f_overlay_app.property.engine_type == APPMGR_ENGINE_TYPE_NETFLIX)
    {
#ifdef FEATURE_CMAF
#ifdef FEATURE_OVERLAY_APP
		strcpy( f_app_suspended_url, f_overlay_app.url);
        f_app_suspended_handle = f_overlay_app.app_handle;
        f_suspended_overlay_app_handle = fApplicationTag;
#endif
#endif
	}
    APPMGR_DBG(("AppMgr_Launch_Application_Externally -> fApplicationTag - %x engine_type - %d",fApplicationTag,f_overlay_app.property.engine_type));
#endif

    if( (fApplicationTag != NULL) && (startApplication == TRUE) )
    {
        AppMgr_ClientCreated_Handler(fApplicationTag);
    }
    if(startApplication == TRUE)
    {
#ifdef FEATURE_OVERLAY_APP
        if(f_overlay_app.state == APPMGR_APP_STATE_CREATED)
        {
            APPMGR_DBG(("AppMgr_Launch_Application_Externally -> launching overlay application..."));
#ifdef FAETURE_CLEAR_VIEW_MODE_WEBKIT
            ApiCaSetTempClearmodeViewingPermission(TEMP_CLEAR_MODE_VIEWING_ALLOWED);
#endif
            APPMGRDetermineContentType(f_overlay_app.url, NULL, &contentType);
            start.szStartURL            = f_overlay_app.url;
            /* onExit & onExitCompleted - Both are NULL as there is no callback */
            start.onExit                = NULL;
            start.onExitCompleted       = NULL;
            start.area_tag              = f_overlay_app.overlay_fg_area;
            start.offscreen_area_tag    = f_overlay_app.overlay_bg_area;
            start.protect_still_plane   = fProtectStillPlane;
            start.video_shown           = fVideoShown;
            start.is_overlay_app        = true;
            start.engine_type           = f_overlay_app.property.engine_type;
            /* As of now App name is not utilized */
            start.appName               = NULL;
            start.onscreen_plane_id     = f_overlay_app.overlay_fg_plane;
            start.offscreen_plane_id    = f_overlay_app.overlay_bg_plane;
            start.client_gfx_hndl         = f_overlay_app.gfx_clnt_hndl;
            /* Overlay app is always an ITV app. */
            start.isItvApp              = true;
            start.appHandle             = f_overlay_app.app_handle;
            /* Use proper App Type */
            appType                     = contentType;
            #ifdef FEATURE_CMAF
            strcpy( f_latest_launch_url, f_overlay_app.url);
            #endif
                }
        else
#endif /* FEATURE_OVERLAY_APP */
        {
            /*Handle stand alone mode*/
            APPMGR_DBG(("AppMgr_Launch_Application_Externally -> launching stand alone  application..."));

            tos = APPMGR_Internal_Peek();
            if(f_application_launch_info.newShowURL != NULL)
            {
                start.szStartURL  = f_application_launch_info.newShowURL;
                start.engine_type = f_application_launch_info.engineType;
                start.appHandle   = f_application_launch_info.appHandle;
                appType           = f_application_launch_info.appType;
            }
            else
            {
                start.szStartURL  = tos->szURL;
                start.engine_type = tos->engineType;
                start.appHandle   = tos->appHandle;
                appType           = tos->appType;
            }

            /*onExit & onExitCompleted - Both are NULL as there is no callback */
            start.onExit                = NULL;
            start.onExitCompleted       = NULL;
            start.area_tag              = gOSDFgArea;
            start.offscreen_area_tag    = gOSDBgArea;
            start.protect_still_plane   = fProtectStillPlane;
            start.video_shown           = fVideoShown;
            start.is_overlay_app        = false;
            /* As of now App name is not utilized */
            start.appName               = NULL;
            start.onscreen_plane_id     = NULL;
            start.offscreen_plane_id    = NULL;
            start.client_gfx_hndl       = tos->gfx_clnt_hndl;
            {
                /* Check whether ITV app is set or EPG app is set.
                 * We have stored the EPG url check if its EPG url.
                 * If so, then its EPG app otherwise, an ITV app. */
                BOOLEAN isEpgUrl;
                APIStrCmp(fEpgUrl,start.szStartURL,&isEpgUrl);
                APPMGR_DBG(("EPG URL=[%s]  Current URL [%s] ",fEpgUrl, start.szStartURL));
                start.isItvApp = !(isEpgUrl);
            }
            /* Use proper App Type */
#ifdef FEATURE_CMAF
            strcpy( f_latest_launch_url, start.szStartURL);
            appHandle = start.appHandle;
#endif

            }
        /* Send IPC to other process. The lenght of message is
         * APPMGR_START_DATA+ URL size + Actual URL + Extra Info Size (NGB) + AppType
         * where URL should be null terminated
         * */
        msg_len += sizeof(APPMGR_START_DATA);
        msg_len += sizeof(USHORT); /* URL Length */
        url_len = strlen((char*)start.szStartURL);
        if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
        {
            msg_len += sizeof(ULONG);  /* unique key */
        }
        else
        {
            msg_len += (url_len+1); /* URL + NUll char */
        }
#ifdef FEATURE_NGBH_SUPPORT
        if(f_application_launch_info.extraInfo)
        {
            APPMGR_DBG(("AppMgr_Launch_Application_Externally: Extra Info = %s \n",f_application_launch_info.extraInfo));
            APIStrLen(f_application_launch_info.extraInfo, &len);
            if(len)
            {
                msg_len += sizeof(ULONG) + len +1 ; /* String Length + string + Null Char */
            }
            else
            {
                msg_len += sizeof(ULONG); /* Specify that string lenght is zero */
            }
        }
#endif
        msg_len += sizeof(UBYTE);/* AppType */

        /* Allocate the Memory for Message */
        IPCUtil_AllocateMessage(&msg, msg_len, sizeof(USHORT));
        *(msg.msg_id) = APPMGR_RPC_MSG_ID_APP_START;

        /* Fill the message */
        IPCUtil_SerializeData(&msg, (uint8_t *)&start, sizeof(APPMGR_START_DATA));
        IPCUtil_SerializeUint16(&msg, url_len);
        if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
        {
            APPMGR_DBG(("AppMgr_Launch_Application_Externally -> URL Length: %d is big; using shared memory.",url_len));
            APPMGRRPC_SetUrlInSharedMemory(shm_key, APPMGR_SHARED_MEM_KEY_SIZE, &unique_key,
                                           start.szStartURL, url_len, APPMGR_RPC_MSG_ID_APP_START);
            /* This is a SYNC call. Shared Memory free is done after the call is made. */

            IPCUtil_SerializeUint32(&msg, unique_key);
        }
        else
        {
            IPCUtil_SerializeString(&msg, start.szStartURL);
        }
#ifdef FEATURE_NGBH_SUPPORT
        IPCUtil_SerializeUint32(&msg, len);
        if(len)
        {
            IPCUtil_SerializeString(&msg, f_application_launch_info.extraInfo);
            if(f_application_launch_info.extraInfo)
            {
                APIFree(f_application_launch_info.extraInfo);
            }

        }
            if(tos->appID == APPID_DEFAULT_PAGE && tos->providerID == INVALID_ORGID)/*default page*/
            {
                apptype = A_NONE;
            }
            else if((tos->appID == APPID_DEFAULT_EPG && tos->providerID == INVALID_ORGID))/*default EPG*/
            {
                apptype = A_EPG;
            }
            else /*Downloaded EPG or interactive or boot up apps*/
            {
                appInfo = APPMGRGetEPGApplicationInfo();
                if(appInfo && appInfo->appID == tos->appID && appInfo->providerID == tos->providerID)
                {
                    apptype = A_EPG;
                }
                else
                {
                    apptype = A_ITV;
                }
            }
            ENGAPIStatesSetApplicationType(apptype);
#endif
        IPCUtil_SerializeUint8(&msg, appType);

#ifdef FEATURE_OVERLAY_APP
        if(f_overlay_app.state == APPMGR_APP_STATE_CREATED)
        {
            status = APISendMsgToClient(f_overlay_app.tag.overlay_app_handle, &msg, IPC_MSG_TYPE_SYNC);
            if(status == OK )
            {
                if(f_default_application.current_state == APPMGR_APP_STATE_ACTIVE_UNFOCUSSED)
                    f_overlay_app.state = APPMGR_APP_STATE_ACTIVE_FOCUSSED;

                if (f_overlay_app.overlay_start_focus_state == TRUE)
                    SetOverlayApplicationState(APPMGR_APP_STATE_ACTIVE_FOCUSSED); /* Focussed state*/
                else
                    SetOverlayApplicationState(APPMGR_APP_STATE_ACTIVE_UNFOCUSSED); /* Unfocusased state*/
            }
            else
            {
                APPMGR_ERROR_DBG(("APISendMsgToClient failed for APPMGR_RPC_MSG_ID_APP_START"));
            }
        }
        else
#endif
        {
            /* TODO: Dont we need to check if its NULL??*/
            APIFree(f_application_launch_info.newShowURL);
            APPMGR_DBG(("APISendMsgToClient with APPMGR_RPC_MSG_ID_APP_START: gfx_clnt_hndl[%d] ",
                        start.client_gfx_hndl));
            status = APISendMsgToClient(tos->tag.tag, &msg, IPC_MSG_TYPE_SYNC);
            if(status != OK)
            {
                APPMGR_ERROR_DBG(("APISendMsgToClient failed for APPMGR_RPC_MSG_ID_APP_START"));
            }
#ifdef FEATURE_CMAF
            if (status == OK)
            {
                /* Get currently focused Application handle */
                APPMGR_GetFocusedApplication(&curFocusApphandle);
                APPMGR_DBG(("AppMgr_Launch_Application_Externally got curFocusApphandle[%d] appHandle[%d]",
                            curFocusApphandle, appHandle));
                if((curFocusApphandle != APPMGR_OBJECT_ILLEGAL_HANDLE) && curFocusApphandle != appHandle)
                {
                    /* Set current application's focus state to false */
                    APPMGR_DBG(("AppMgr_Launch_Application_Externally updating \
                                curFocusApphandle[%d] focus state to FALSE ", curFocusApphandle));
                    APPMGR_SetApplicationFocus(curFocusApphandle,FALSE);
                }
                /*Update launched application state to Running and focus to TRUE */
                APPMGR_SetApplicationState(appHandle,ApplicationStateRunning);
                APPMGR_SetApplicationFocus(appHandle,TRUE);
                APPMGR_SetApplicationVisibility(appHandle,ApplicationVisibilityShown);
                APPMGR_DBG(("AppMgr_Launch_Application_Externally updated \
                            appHandle[%d] with State[%d] and Focus to TRUE  ",
                            appHandle, ApplicationStateRunning ));
            }
            /* Send launch request status Notification to registred engine */
            status = APPMGR_ListGetRequestId(&replyData.requestId);
            if(status == OK )
            {
                replyData.appHandle = appHandle;
                replyData.status = status;
                APPMGR_Internal_SendCMAFRequestStatus(tos->tag.tag, APPMGR_CMAF_Launch_Request, &replyData);
            }
#endif
#if (defined (FEATURE_CMAF) && defined (FEATURE_GENIE_SUPPORT))
            SendJavaToHTMLTransitionTrigger();
#endif /*FEATURE_GENIE_SUPPORT*/
            memset(&f_application_launch_info, 0, sizeof(APPMGR_APPLICATION_LAUNCH_INFO));
        }

        /* Free Shared memory */
        if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
        {
            APPMGRRPC_FreeSharedMemory(shm_key);
        }
        /* Free msg memory */
        IPCUtil_FreeMessage(&msg);
    }
    else
    {
        /*Just engine is started at this point with null url*/
        APPMGR_DBG(("No need of starting application immediately!!!!!!"));
    }
    APPMGR_EXIT_DBG((" AppMgr_Launch_Application_Externally "));
}

STATUS AppMgr_ClientCreated_Handler(APPTAG client_tag)
{
    STATUS status = ERROR;

#ifdef FEATURE_CMAF
    ApplicationInfo *appInfo=NULL;
#endif

    LONG client_hdl = NULL;

    APPMGR_ENTRY_DBG((" AppMgr_ClientCreated_Handler "));

    /* creating handle on client creation - Just create it on process creation */
    AppMgr_CreateDavinciClient( &client_hdl );

    if(fIsApplicationProcessInitiatedOnBootUp == FALSE)
    {
#ifdef FEATURE_OVERLAY_APP
        if(f_overlay_app.state == APPMGR_APP_STATE_CREATED)
        {
            AppMgr_CreateDavinciClient( &f_overlay_app.gfx_clnt_hndl );
            f_overlay_app.tag.overlay_app_handle = client_tag;
            status = OK;
        }
        else
#endif /*FEATURE_OVERLAY_APP*/
        {
            APP_STACK_ENTRY stack_entry = {0};
            APP_STACK_ENTRY *prev = APPMGR_Internal_Peek();
            if(f_application_launch_info.newShowURL == NULL )
            {
                if(prev!= NULL)
                {
                    prev->tag.tag = client_tag;
                    AppMgr_CreateDavinciClient( &prev->gfx_clnt_hndl );
                }

#ifdef FEATURE_CMAF

                APPMGR_DBG(("AppMgr_ClientCreated_Handler with newShowURL as null created gfx_clnt_hndl[%d] for appHandle[%d] ",prev->gfx_clnt_hndl, prev->appHandle));


                status = APPMGR_ListGetApplication(prev->appHandle, &appInfo);
                if(status == OK && appInfo!= NULL )
                {

                    /* since hideView removes the running application details from stack entry,
                        update stack info to AppInfo as runtime information */
                    appInfo->ipcClientHandle = client_tag;
                    appInfo->externalEngine = prev->externalEngine;
                    appInfo->gfx_clnt_hndl = prev->gfx_clnt_hndl;
                    AppMgr_Internal_SetSystemInputResolution(appInfo->resolution);
                    APPMGR_DBG(("AppMgr_ClientCreated_Handler with newShowURL as null, updating appInfo for appHandle[%d] with ipcClientHandle[%d] externalEngine[%d] gfx_clnt_hndl[%d] resolution[%d]", prev->appHandle, appInfo->ipcClientHandle, appInfo->externalEngine, appInfo->gfx_clnt_hndl, appInfo->resolution));
                }
                else
                {
                    APPMGR_ERROR_DBG(("AppMgr_ClientCreated_Handler with newShowURL as null, failed in APPMGR_ListGetApplication for apphandle[%d] with status[%d]",prev->appHandle,status));
                }
#endif /* FEATURE_CMAF */

            }
            else
            {
                stack_entry.externalEngine = TRUE;
                stack_entry.tag.tag = client_tag;
                stack_entry.szURL = f_application_launch_info.newShowURL;
                stack_entry.appName = NULL;
                stack_entry.appType = f_application_launch_info.appType;
                stack_entry.engineType = f_application_launch_info.engineType;

                AppMgr_CreateDavinciClient( &stack_entry.gfx_clnt_hndl );
#ifdef FEATURE_CMAF
                AppMgr_Internal_GetSystemInputResolution(&stack_entry.resolution);
#endif

#ifdef FEATURE_NGBH_SUPPORT
            stack_entry.appID = f_application_launch_info.appID;
            stack_entry.providerID = f_application_launch_info.providerID;
            stack_entry.extraInfo = f_application_launch_info.extraInfo;
#endif
                /* Update the apphandle into stack so that peek() can retrieve all application info */
#ifdef FEATURE_CMAF
                stack_entry.appHandle = f_application_launch_info.appHandle;
                status = APPMGR_ListGetApplication(f_application_launch_info.appHandle, &appInfo);
                if(status == OK && appInfo!= NULL )
                {

                    /* since hideView removes the running application details from stack entry,
                        update stack info to AppInfo as runtime information */
                    appInfo->ipcClientHandle = client_tag;
                    appInfo->externalEngine = stack_entry.externalEngine;
                    appInfo->gfx_clnt_hndl = stack_entry.gfx_clnt_hndl;
                    appInfo->resolution = stack_entry.resolution;
                    APPMGR_DBG(("AppMgr_ClientCreated_Handler updating appInfo for appHandle[%d] with ipcClientHandle[%d] externalEngine[%d] gfx_clnt_hndl[%d] resolution[%d] ", f_application_launch_info.appHandle, appInfo->ipcClientHandle, appInfo->externalEngine, appInfo->gfx_clnt_hndl,appInfo->resolution));
                }
                else
                {
                    APPMGR_ERROR_DBG(("AppMgr_ClientCreated_Handler failed in APPMGR_ListGetApplication for apphandle[%d] with status[%d]",f_application_launch_info.appHandle,status));
                }
#endif /* FEATURE_CMAF */
                APPMGR_DBG((" AppMgr_ClientCreated_Handler -> calling push with URL : %s , appType : %d , engineType : %d ",f_application_launch_info.newShowURL, f_application_launch_info.appType, f_application_launch_info.engineType));
                status = APPMGR_Internal_Push(&stack_entry);
            }
        }
    }
    else
    {
        APPMGR_DBG(("Got notification for client created!!!!!"));
        fIsApplicationProcessInitiatedOnBootUp = FALSE;
        fApplicationTag = client_tag;
    }
    APPMGR_EXIT_DBG((" AppMgr_ClientCreated_Handler "));
    return status;
}

BOOLEAN AppMgrIsOverlay(void)
{
    BOOLEAN is_overlay = FALSE;
    APPMGR_ENTRY_DBG(("  AppMgrIsOverlay "));
#ifdef FEATURE_OVERLAY_APP
    if(f_overlay_app.state != APPMGR_APP_STATE_UNDEF)
        is_overlay = TRUE;
#endif
    APPMGR_EXIT_DBG((" AppMgrIsOverlay "));
    return is_overlay;
}

APPTAG AppMgrGetExternalEngineTAG(void)
{
    APPTAG tag = NULL;
    APP_STACK_ENTRY *tos = APPMGR_Internal_Peek();
    APPMGR_ENTRY_DBG(("  AppMgrGetExternalEngineTAG "));

    if( (tos != NULL) && (tos->externalEngine == TRUE) && (tos->tag.tag != NULL) )
    {
        tag = tos->tag.tag;
    }
#ifdef FEATURE_OVERLAY_APP
    else if( (f_overlay_app.externalEngine) && (f_overlay_app.tag.overlay_app_handle != NULL) )
    {
        tag = f_overlay_app.tag.overlay_app_handle;
    }
#endif
    APPMGR_EXIT_DBG((" AppMgrGetExternalEngineTAG "));
    return tag;
}

static STATUS FillCrashInfo(CRASH_INFO* ci, CRASH_ACTION ca, LONG instanceID)
{
    STATUS status = ERROR;
    APPMGR_ENTRY_DBG((" FillCrashInfo "));

    if(ci != NULL)
    {
        ci->crashed_componentID = ca.crash_componentID;
        ci->crashed_instanceID = instanceID;
        ci->interested_instanceID = ca.interested_instanceID;
        (ca.crash_componentID == WEBKIT_COMP_ID)? (ci->isExternal = 0) : (ci->isExternal = 1);
        status = OK;
    }

    APPMGR_DBG(("FillCrashInfo -> status = %d ", status));
    APPMGR_EXIT_DBG((" FillCrashInfo "));

    return status;
}

STATUS AppMgr_HandleCrashEvent(LONG ComponentID, LONG instanceID)
{
    CrashHandler handler = NULL;
    CRASH_INFO *ci = NULL;
    COMP_HANDLER_NODE* temp = NULL;
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" AppMgr_HandleCrashEvent "));
    APPMGR_ENTRY_DBG((" AppMgr_HandleCrashEvent -> ComponentID = %d, instanceID = %d",ComponentID,instanceID));

    temp = f_CompHandlrList;
    while(temp != NULL)
    {
        if(ComponentID == temp->crashAction.crash_componentID)
        {
            handler = temp->crashAction.handler;
            if(handler != NULL)
            {
                ci = (CRASH_INFO *)APIMalloc(sizeof(CRASH_INFO));
                status = FillCrashInfo(ci,temp->crashAction, instanceID);
                if(status == OK)
                {
                    handler(ci);
                    APIFree(ci);
                }
                else
                {
                    APPMGR_DBG(("AppMgr_HandleCrashEvent -> Failed to create Crash Info, handler is not invoked"));
                }
            }
            else
            {
                APPMGR_DBG(("AppMgr_HandleCrashEvent -> handler is null"));
            }
        }
        temp = temp->next;
    }

    APPMGR_DBG(("AppMgr_HandleCrashEvent -> status = %d ", status));
    APPMGR_EXIT_DBG((" AppMgr_HandleCrashEvent "));

    return status;
}

static STATUS CreateNewCrashHandlerNode(COMP_HANDLER_NODE** node, CRASH_ACTION *CrashAction)
{
    STATUS status = OK;
    APPMGR_ENTRY_DBG((" CreateNewCrashHandlerNode "));
    COMP_HANDLER_NODE* temp_node = NULL;

    temp_node = (COMP_HANDLER_NODE*)APIMalloc(sizeof(COMP_HANDLER_NODE));
    if(temp_node != NULL)
    {
        temp_node->crashAction.interested_componentID = CrashAction->interested_componentID;
        temp_node->crashAction.interested_instanceID = CrashAction->interested_instanceID;
        temp_node->crashAction.crash_componentID = CrashAction->crash_componentID;
        temp_node->crashAction.handler = CrashAction->handler;
        temp_node->next = NULL;
        *node = temp_node;
    }
    else
    {
        APPMGR_DBG(("CreateNewCrashHandlerNode -> Unable to allocate memory for new node"));
        status = ERROR;
    }

    APPMGR_DBG(("CreateNewCrashHandlerNode -> status = %d ", status));
    APPMGR_EXIT_DBG((" CreateNewCrashHandlerNode "));

    return status;
}

STATUS APPMGR_RegisterCrashInfo(CRASH_ACTION *CrashAction)
{
    STATUS status = ERROR;
    COMP_HANDLER_NODE *node = NULL;
    COMP_HANDLER_NODE *temp = NULL;

    APPMGR_ENTRY_DBG((" APPMGR_RegisterCrashInfo "));

    temp = f_CompHandlrList;
    while(temp != NULL)
    {
        if((CrashAction->interested_componentID == temp->crashAction.interested_componentID)
            &&(CrashAction->interested_instanceID  == temp->crashAction.interested_instanceID)
            &&(CrashAction->crash_componentID  == temp->crashAction.crash_componentID))
            {
                temp->crashAction.handler = CrashAction->handler; /* Overwrite the existing handler with new one */

                APPMGR_DBG(("APPMGR_RegisterCrashInfo -> Handler is already registered for interested_componentID = %d crash_componentID = %d", temp->crashAction.interested_componentID,temp->crashAction.crash_componentID));
                break;
            }
            temp = temp->next;
    }

    if(temp == NULL) /* Handler is not available already */
    {
        status = CreateNewCrashHandlerNode(&node, CrashAction);
        if(status == OK)
        {
            node->next = f_CompHandlrList;
            f_CompHandlrList = node;
        }
        else
        {
            APPMGR_DBG(("APPMGR_RegisterCrashInfo -> Unable to add handler for interested componentID = %d crash_componentID = %d", CrashAction->interested_componentID, CrashAction->crash_componentID));
            status = ERROR;
        }
    }

    APPMGR_DBG(("APPMGR_RegisterCrashInfo -> status = %d ", status));
    APPMGR_EXIT_DBG((" APPMGR_RegisterCrashInfo "));
    return status;
}

STATUS APPMGR_DeRegisterCrashInfo(LONG interested_compID, LONG interested_instID, LONG crash_compID)
{
    STATUS status = ERROR;
    COMP_HANDLER_NODE* prev = NULL;
    COMP_HANDLER_NODE* cur = NULL;

    APPMGR_ENTRY_DBG((" APPMGR_DeRegisterCrashInfo "));
    cur = f_CompHandlrList;
    while(cur != NULL)
    {
        if((interested_compID == cur->crashAction.interested_componentID)
            &&(interested_instID == cur->crashAction.interested_instanceID)
            &&(crash_compID == cur->crashAction.crash_componentID))
        {
            if(cur == f_CompHandlrList)
            {
                f_CompHandlrList = f_CompHandlrList->next;
            }
            else
            {
                prev->next = cur->next;
            }
            APIFree(cur);
            status = OK;
            break;
        }
        prev = cur;
        cur = cur->next;
    }

    APPMGR_DBG(("APPMGR_DeRegisterCrashInfo -> status = %d ", status));

    APPMGR_EXIT_DBG((" APPMGR_DeRegisterCrashInfo "));
    return status;
}

#endif /* FEATURE_MULTI_PROC_SYSTEM */




STATUS APPMGR_Internal_Push(APP_STACK_ENTRY *stack_entry)
{
    STATUS status = ERROR;
    APPMGR_ENTRY_DBG((" APPMGR_Internal_Push "));

    if (APPMGRSpaceOnApplicationStack())
    {
        fAppStackLevel++;
        appStack[fAppStackLevel].szURL = APPMGRStrDup(stack_entry->szURL);

        if (appStack[fAppStackLevel].szURL != NULL)
        {
            appStack[fAppStackLevel].externalEngine = stack_entry->externalEngine;
            if(appStack[fAppStackLevel].externalEngine == FALSE)
            {
                appStack[fAppStackLevel].tag.appTag = stack_entry->tag.appTag;
            }
            else
            {
                appStack[fAppStackLevel].tag.tag = stack_entry->tag.tag;
            }
            if(stack_entry->appName != NULL)
            {
                appStack[fAppStackLevel].appName = APPMGRStrDup(stack_entry->appName);
                if(appStack[fAppStackLevel].appName == NULL)
                {
                    APPMGR_DBG(("APPMGR_Internal_Push -> failed to allocate memory for appName "));
                }
                else
                {
                    status = OK;
                }
            }
            else
            {
                appStack[fAppStackLevel].appName = NULL;
                status = OK;
            }
            if(stack_entry->appType != APPMGR_CONTENT_TYPE_UNKNOWN)
            {
                appStack[fAppStackLevel].appType = stack_entry->appType;
            }
            appStack[fAppStackLevel].engineType = stack_entry->engineType;
            appStack[fAppStackLevel].gfx_clnt_hndl = stack_entry->gfx_clnt_hndl;
            appStack[fAppStackLevel].appHandle= stack_entry->appHandle; /* push CMAF application handle into appstack */
#ifdef FEATURE_NGBH_SUPPORT
            appStack[fAppStackLevel].appID = stack_entry->appID;
            appStack[fAppStackLevel].providerID =stack_entry->providerID;
#endif
        }
        else
        {
            fAppStackLevel--;
        }
        APPMGR_DBG(("APPMGR_Internal_Push -> url = %s, fAppStackLevel = %d ", stack_entry->szURL, fAppStackLevel));
    }

    APPMGR_DBG(("APPMGR_Internal_Push -> status = %d ", status));
    APPMGR_EXIT_DBG((" APPMGR_Internal_Push "));

    return status;
}

void APPMGR_Internal_Pop(void)
{
    APPMGR_ENTRY_DBG((" APPMGR_Internal_Pop "));

    if (fAppStackLevel > TOS)
    {

        APPMGR_DBG(("APPMGR_Internal_Pop -> url = %s, fAppStackLevel = %d",
        appStack[fAppStackLevel].szURL, fAppStackLevel));

        if (appStack[fAppStackLevel].szURL != NULL)
        {
            APIFree (appStack[fAppStackLevel].szURL);
            appStack[fAppStackLevel].szURL = NULL;
            appStack[fAppStackLevel].tag.appTag = INVALID_APP_TAG;
            if(appStack[fAppStackLevel].appName != NULL)
            {
                APIFree (appStack[fAppStackLevel].appName);
                appStack[fAppStackLevel].appName = NULL;
            }
        }
        fAppStackLevel--;

    }

    APPMGR_EXIT_DBG((" APPMGR_Internal_Pop "));

}

APP_STACK_ENTRY *APPMGR_Internal_Peek(void)
{
    APP_STACK_ENTRY *ret = NULL;
    APPMGR_ENTRY_DBG((" APPMGR_Internal_Peek "));

    if (fAppStackLevel > TOS)
    {
        ret = &appStack[fAppStackLevel];
    }

    //APPMGR_DBG(("APPMGR_Internal_Peek -> fAppStackLevel = %d, ret = 0x%x ", fAppStackLevel, ret));
    APPMGR_EXIT_DBG((" APPMGR_Internal_Peek "));

    return ret;
}

STATUS APPMGR_Internal_hide(APP_TAG tag, APPMGR_APP_DESTROY_PARAMS *appDestroyParams)
{
    STATUS status = ERROR;
#ifdef FEATURE_CMAF
    APPMGR_CMAF_Request_Type         cmaf_req_type = APPMGR_CMAF_Invalid_Request;
    APPMGR_Request_Reply_Data            replyData = {0};
#endif
    APPMGR_ENTRY_DBG((" APPMGR_Internal_hide "));

    if (tag < MAX_REGISTERED_ENGINES && registeredEngines[tag].hide != NULL)
    {
        APPMGR_DBG(("APPMGR_Internal_hide -> calling APPMGRSetInteractiveRunningStatus(FALSE), tag = %ld with appHandle[%d] launchPrevApp[%d] ", tag, appDestroyParams->appHandle, appDestroyParams->launchPrevApp));

        APPMGRSetInteractiveRunningStatus(FALSE);
        /* Calls registered engine hide callback with application destroy params which can launch another application after
            hide on current application. */
        status = (*registeredEngines[tag].hide)(appDestroyParams->appHandle, appDestroyParams);
#ifdef FEATURE_CMAF
        if(appDestroyParams != NULL && appDestroyParams->appHandle != 0 )
        {
            APPMGR_DBG(("APPMGR_Internal_hide updating appHandle[%d] to stopped state[%d] ",appDestroyParams->appHandle, ApplicationStateStopped));
            (void)APPMGR_SetApplicationState(appDestroyParams->appHandle, ApplicationStateStopped);
            APPMGR_SetApplicationFocus(appDestroyParams->appHandle,FALSE);
            APPMGR_SetApplicationVisibility(appDestroyParams->appHandle,ApplicationVisibilityHidden);
        }
        if(appDestroyParams != NULL && appDestroyParams->requestId != 0 )
        {
            cmaf_req_type = APPMGR_CMAF_Destroy_Request;
            replyData.requestId = appDestroyParams->requestId;
            replyData.appHandle = appDestroyParams->appHandle;
            replyData.status = status;
            APPMGR_Internal_SendCMAFRequestStatus(NULL, cmaf_req_type, &replyData);
        }
#endif
    }

    APPMGR_DBG(("APPMGR_Internal_hide -> status = %d ", status));
    APPMGR_EXIT_DBG((" APPMGR_Internal_hide "));

    return status;
}

/*PLATFORM_GRAPHICS_TWO_SURFACE_MODEL(applicable only for HDI platforms) and FEATURE_MULTI_PROC_SYSTEM are mutually exclusive features*/
/*appTag should not be used in case of FEATURE_MULTI_PROC_SYSTEM*/
static STATUS GetOSDTags(APP_TAG appTag)
{
    STATUS              status = OK;
#if (defined PLATFORM_GRAPHICS_TWO_SURFACE_MODEL  && defined FEATURE_OVERLAY_APP  && !defined FEATURE_MULTI_PROC_SYSTEM)
    DavinciPlaneParams davinci_plane_params = {0};
    OSDAREA             osd_area            = { 0, 0, 0, 0, NULL, TWO_FIVE_SIX_COLOURS } ;
    static int count = 0;
    USHORT x,y,w,h;

    if( (registeredEngines[appTag].contentType == APPMGR_CONTENT_TYPE_HTML) &&
        (registeredEngines[appTag].engineType == APPMGR_ENGINE_TYPE_ADVANCED) )
    {

        APPMGR_DBG(("GetOSDTags -> Creating overlay planes for NetFront"));

        APIGetAreaPos(gOSDFgArea, &x, &y, &w, &h);
        davinci_plane_params.name         = (UBYTE *)OVERLAY_ONSCREEN_PLANENAME;
        davinci_plane_params.zOrder       = OVERLAY_ONSCREEN_ZORDER;
        davinci_plane_params.appID        = (void *)DAVINCI_APP_ID_OVERLAY;
        davinci_plane_params.type         = PLANE_TYPE_SURFACE;
        davinci_plane_params.globalAlpha = 255;

        davinci_plane_params.size.width   = w;
        davinci_plane_params.size.height  = h;

        davinci_plane_params.inputWindow.x        = x;
        davinci_plane_params.inputWindow.y        = y;
        davinci_plane_params.inputWindow.width  = w;
        davinci_plane_params.inputWindow.height = h;

        davinci_plane_params.outputWindow.x = x;
        davinci_plane_params.outputWindow.y = y;
        davinci_plane_params.outputWindow.width = w;
        davinci_plane_params.outputWindow.height = h;

        davinci_plane_params.visible = TRUE;

        osd_area.x_start      = 0;
        osd_area.y_start    = 0;
        osd_area.height     = h;
        osd_area.width      = w;


        APPMGR_DBG(("GetOSDTags -> APIDavinci_CreatePlane\n"));
        APPMGR_DBG(("inputWindow -> \n x = %d\n y = %d\n w = %d\n h = %d\n", davinci_plane_params.inputWindow.x, \
            davinci_plane_params.inputWindow.y, \
            davinci_plane_params.inputWindow.width, \
            davinci_plane_params.inputWindow.height));

        APPMGR_DBG(("outputWindow -> \n x = %d\n y = %d\n w = %d\n h = %d\n", davinci_plane_params.outputWindow.x, \
            davinci_plane_params.outputWindow.y, \
            davinci_plane_params.outputWindow.width, \
            davinci_plane_params.outputWindow.height));

        APPMGR_DBG(("size -> w = %d h = %d\n", davinci_plane_params.size.width, davinci_plane_params.size.height));
        status = APIDavinci_CreatePlane(&davinci_plane_params, &appmgr_osd_info.fg_plane_id);
        if( status == OK && appmgr_osd_info.fg_plane_id != NULL)
        {
            APPMGR_DBG(("APIDavinci_CreatePlane for fg area: status = OK - calling: APIRequestPlaneArea()\n"));

            if(OK == APIRequestPlaneArea(&osd_area, &appmgr_osd_info.fg_area, appmgr_osd_info.fg_plane_id))
            {
                APPMGR_DBG(("APIRequestPlaneArea for fg area: status = OK "));
                status = OK;
            }
            else
            {
                APPMGR_DBG(("APIRequestPlaneArea failed for fg area: status = ERROR "));
                status  = ERROR;
            }
        }
        else
        {
            APPMGR_DBG(("APIDavinci_CreatePlane failed for fg area: status = ERROR "));
            status  = ERROR;
        }

        if(status == OK)
        {
            davinci_plane_params.name   = (UBYTE *)OVERLAY_OFFSCREEN_PLANENAME;
            davinci_plane_params.zOrder  = OVERLAY_OFFSCREEN_ZORDER;
            davinci_plane_params.visible = FALSE;
            status = APIDavinci_CreatePlane(&davinci_plane_params, &appmgr_osd_info.bg_plane_id);
            if(status == OK && appmgr_osd_info.bg_plane_id != NULL)
            {
                APPMGR_DBG(("APIDavinci_CreatePlane for bg area: status = OK - calling: APIRequestPlaneArea()"));

                if(OK == APIRequestPlaneArea(&osd_area, &appmgr_osd_info.bg_area, appmgr_osd_info.bg_plane_id))
                {
                    APPMGR_DBG(("APIRequestPlaneArea for bg area: status = OK "));
                    status = OK;
                }
                else
                {
                    APPMGR_DBG(("APIRequestPlaneArea failed for bg area: status = ERROR "));
                    status  = ERROR;
                }
            }
            else
            {
                APPMGR_DBG(("APIDavinci_CreatePlane failed for bg area: status = ERROR "));
                status = ERROR;
            }
        }

        /* Overlay Aplication Show */
        if (status == OK)
        {
            /* Clear the created OSD Areas */
            APIClearArea(appmgr_osd_info.fg_area, 0);
            if(appmgr_osd_info.bg_area != NULL)
            {
                APIClearArea(appmgr_osd_info.bg_area, 0);
            }

            APIDavinci_SetVisibility(appmgr_osd_info.fg_plane_id, TRUE);
        }

    }
    else
    {
#endif
        APPMGR_DBG(("GetOSDTags -> Passing the area TAGS to application engine"));
#if (defined FEATURE_MULTIPLE_SURFACE_PLANES || defined FEATURE_MULTIPLE_SURFACE_CANVAS)
        APPMGR_DBG(("GetOSDTags -> Setting up OSD for interactives"));
        SetupInteractiveOSD();
#endif

        APIGetPlaneID(gOSDFgArea,&appmgr_osd_info.fg_plane_id);
        APIGetPlaneID(gOSDBgArea,&appmgr_osd_info.bg_plane_id);
        APPMGR_DBG(("GetOSDTags exiting with gOSDFgArea[%p] fg_plane_id[%p] gOSDBgArea[%p] bg_plane_id[%p] ",gOSDFgArea, appmgr_osd_info.fg_plane_id, gOSDBgArea, appmgr_osd_info.bg_plane_id));
        appmgr_osd_info.fg_area = gOSDFgArea;
        appmgr_osd_info.bg_area = gOSDBgArea;
#if (defined PLATFORM_GRAPHICS_TWO_SURFACE_MODEL  && defined FEATURE_OVERLAY_APP  && !defined FEATURE_MULTI_PROC_SYSTEM)
    }
#endif

    return status;
}

static STATUS DestroyPlanes(void)
{
    STATUS              status = OK;
#if (defined PLATFORM_GRAPHICS_TWO_SURFACE_MODEL  && defined FEATURE_OVERLAY_APP)
        if( (appmgr_osd_info.fg_plane_id != NULL) || (appmgr_osd_info.bg_plane_id != NULL) )
        {
            APPMGR_DBG(("DestroyPlanes -> Destroying the planes created"));
            if (appmgr_osd_info.fg_area != NULL)
            {
                APIFreeOSDArea(appmgr_osd_info.fg_area);
                appmgr_osd_info.fg_area = NULL;
            }
            APIDavinci_DestroyPlane(appmgr_osd_info.fg_plane_id);
            appmgr_osd_info.fg_plane_id = NULL;

            if (appmgr_osd_info.bg_area != NULL)
            {
                APIFreeOSDArea(appmgr_osd_info.bg_area);
                appmgr_osd_info.bg_area = NULL;
            }
            APIDavinci_DestroyPlane(appmgr_osd_info.bg_plane_id);
            appmgr_osd_info.bg_plane_id = NULL;
        }
        else
        {
            /*Clean Up the area tags given to previous application*/
            APPMGR_DBG(("DestroyPlanes -> Clearing the areas used by previous application [%x] [%x]", gOSDFgArea, gOSDBgArea ));
            APIClearArea(gOSDFgArea, 0);
            APIClearArea(gOSDBgArea, 0);
        }
#endif
        appmgr_osd_info.fg_area = NULL;
        appmgr_osd_info.bg_area = NULL;
        appmgr_osd_info.fg_plane_id = NULL;
        appmgr_osd_info.bg_plane_id = NULL;
    return status;
}


#if (defined FEATURE_MULTIPLE_SURFACE_PLANES || defined FEATURE_MULTIPLE_SURFACE_CANVAS)
static STATUS SetupInteractiveOSD(void)
{
    STATUS status = ERROR;
    APPMGR_CB_REQUEST_CREATE_OSD_DATA osdData = {0};
    APPMGR_DBG(("setupInteractiveOSD:Start: gOSDFgArea = %u gOSDBgArea = %u \n", gOSDFgArea, gOSDBgArea));
    if(gOSDFgArea == NULL || gOSDBgArea == NULL)
    {
        /* Only offscreen OSD area will be created incase of Multi canvas feature -FEATURE_MULTIPLE_SURFACE_CANVAS
        and Interactive makes reuse of existing onscreen area tag created from EPG.
        Incase of Multi plane feature -FEATURE_MULTIPLE_SURFACE_PLANES both onscreen and offscreen area tags will
        be created.*/
        APPMGRInvokeOperation(APPMGR_CB_REQUEST_CREATE_OSD, &osdData);
        gOSDFgArea = osdData.fgAreaTag;
        gOSDBgArea = osdData.bgAreaTag;
    }
    APPMGR_DBG(("setupInteractiveOSD:Ends: gOSDFgArea = %u gOSDBgArea = %u status = %u\n",gOSDFgArea, gOSDBgArea, status ));
    return status;
}
#endif

STATUS APPMGROFSHandler(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;

#ifdef FEATURE_ANIMAGIK
    status = APPMGRAnimationOFSHandler(event, payload);
#endif
#if (defined (FEATURE_CMAF) && defined (FEATURE_GENIE_SUPPORT))
    if(event == EV_OFS_OBJECT_ACQUIRED || event == EV_OFS_OBJECT_NOT_ACQUIRED )
    {
        if(payload != NULL)
        {
            PL_OFS_OBJECT_ACQUIRED *oa_payload = (PL_OFS_OBJECT_ACQUIRED *)payload;

            if((f_file_object_tag != 0) && (f_file_object_tag == oa_payload->object_tag) )
            {
                 APPMGR_DBG(("APPMGROFSHandler: event - %d -> object tag = %x\n", event, oa_payload->object_tag));
                 status = APIOfsObjectClose(oa_payload->object_tag);
                 f_file_object_tag = 0;
            }
           }
    }
#endif /*FEATURE_GENIE_SUPPORT*/

    return status;
}
#ifdef FEATURE_APPSTORE
#ifdef FEATURE_NGBH_SUPPORT

typedef struct __HotKeyApp
{
    ULONG key;
    ULONG appID;
    ULONG orgID;
    UBYTE * data;
    struct __HotKeyApp *next;
}HotKeyApp;

HotKeyApp *HKAppList = NULL;


static STATUS AddToList(ULONG key, ULONG appID, ULONG orgID, UBYTE *extraInfo) /*Add to head ..always*/
{
    STATUS ret = ERROR;
    HotKeyApp *node = NULL;
    ULONG len = 0;

    APPMGR_DBG(("AddToList-->addin key = %d appID = %d orgID = %d  \n", key, appID, orgID));
    node = APIMalloc(sizeof(HotKeyApp));
    if(node)
    {
        if(extraInfo)
        {
            APIStrLen(extraInfo, &len);
            if(len)
            {
                node->data = APIMalloc(len + 1);
                if(node->data)
                {
                    strncpy(node->data, extraInfo, len);
                    node->data[len] = '\0';
                    APPMGR_DBG(("AddToList-->Extra Info = %s \n", node->data[len]));
                }
            }
        }
        node->key = key;
        node->appID = appID;
        node->orgID = orgID;
        node->next = NULL;

        /*Add to head*/
        node->next = HKAppList;
        HKAppList = node;
        ret = OK;
    }
    return ret;
}

static STATUS searchList(ULONG key, HotKeyApp *hkapp)
{
    STATUS ret = ERROR;
    HotKeyApp *current = HKAppList;

    while(current)
    {
        if(current->key == key)
        {
            APPMGR_DBG(("earchList-->Found key = %d appID = %d orgID = %d \n", current->key, current->appID, current->orgID));
            *hkapp = *current;
            ret = OK;
            break;
        }
        current = current->next;
    }
    return ret;
}

static STATUS removeFromList(ULONG key)
{
    STATUS ret = ERROR;
    HotKeyApp *freeNode = NULL;
    HotKeyApp *current = HKAppList;

    if(HKAppList)
    {
        if(HKAppList->key == key) /*Remove from head*/
        {
            freeNode = HKAppList;
            HKAppList = HKAppList->next;
        }
        else
        {
            while(current->next != NULL) /*search and remove*/
            {
                if(current->next->key == key)
                {
                    freeNode = current->next;
                    current->next = freeNode->next;
                    break;
                }
                current = current->next;
            }
        }
        if(freeNode)
        {
            APPMGR_DBG(("removeFromList-->Freeing key = %d appID = %d orgID = %d \n", key, freeNode->appID, freeNode->orgID));
            if(freeNode->data)
            {
                APIFree(freeNode->data);
            }
            APIFree(freeNode);
            ret = OK;
        }
    }
    return ret;
}


STATUS APPMGR_GetHotKeyApplication(ULONG key, ApplicationInfo **appInfo, UBYTE** extraInfo)
{
    STATUS stat = ERROR;
    HotKeyApp hkapp = {0};
    ApplicationInfo *aInfo = NULL;
    stat = searchList(key, &hkapp);
    if(stat == OK)
    {
        stat = LocalDatasource_GetAppInfo(hkapp.appID, hkapp.orgID, &aInfo);
        if(aInfo)
        {
            *appInfo = aInfo;
            *extraInfo = hkapp.data;
            stat = OK;
        }
    }
    return stat;
}
STATUS APPMGR_RegisterHotKeyApplication(ULONG key, ULONG appID, ULONG orgID, UBYTE  *extraInfo)
{
    APPMGR_DBG(("APPMGR_RegisterHotKeyApplication---->Start\n "));
    STATUS ret = OK;
    HotKeyApp hkapp = {0};
    ApplicationInfo *appInfo = NULL;


    if(appID == INVALID_APPID && orgID == INVALID_ORGID) /*REmove*/
    {
        ret = removeFromList(key);
    }
    else
    {
        if(searchList(key, &hkapp) != OK) /*No duplicate entries*/
        {
            if(appID == 0 && orgID == 0) /*register EPG*/
            {
                if(LocalDataSource_Open() == LOCAL_DATASOURCE_OK);
                {
                    LocalDataSource_HTMLApp(&appInfo);
                    if(appInfo)
                    {
                        ret = AddToList(key, appInfo->appID, appInfo->providerID, extraInfo);
                        ret = OK;
                    }
                    LocalDataSource_Close();
                }
            }
            else/*Add other apps*/
            {
                ret = LocalDatasource_GetAppInfo(appID, orgID, &appInfo); /*Check if such app is available in LDS*/
                if(appInfo)
                {
                    ret = AddToList(key, appID, orgID, extraInfo);
                    AppInfo_Destroy(appInfo);
                    ret = OK;
                }
                else
                {
                    APPMGR_DBG(("APPMGR_RegisterHotKeyApplication-->No valid apps found\n"));
                }
            }
        }
    }
    APPMGR_DBG(("APPMGR_RegisterHotKeyApplication---->Ends\n "));
    return ret;
}

STATUS APPMGR_APPDB_ShowApplication(ApplicationInfo *appInfo, UBYTE *extraInfo)
{
    APPMGR_SHOW_DATA newApp = {0};
    STATUS ret = ERROR;
    ULONG len = 0;
    UBYTE *rootDir = NULL;
    UBYTE *startObject = NULL;
    char *URL = NULL;
    APPMGR_DBG(("APPMGR_APPDB_ShowApplication-->Start\n"));
    printAppInfo(appInfo);
    if(appInfo && appInfo->signallingData.transportData.rootDir && appInfo->signallingData.transportData.startObject)
    {
        rootDir = appInfo->signallingData.transportData.rootDir;
        startObject = appInfo->signallingData.transportData.startObject;
        len = strlen(rootDir);
        len += strlen(startObject);
        URL = APIMalloc(len + 2);/*1 for /*/
        if(URL)
        {
            strcpy(URL, appInfo->signallingData.transportData.rootDir);
            strcat(URL, "/");
            strcat(URL, appInfo->signallingData.transportData.startObject);
            newApp.url = URL;
            newApp.appName = appInfo->editorialData.names[0].name;
            newApp.appType = APPMGR_CONTENT_TYPE_UNKNOWN;
            if(appInfo->type == DVB_HTML || appInfo->type == NGB_H || appInfo->type == APPTYPE_HTML)
            {
                newApp.engineType = APPMGR_ENGINE_TYPE_LEGACY;
            }
            newApp.appId = appInfo->appID;
            newApp.providerID = appInfo->providerID;
            newApp.extraInfo = extraInfo;
             APPMGR_DBG(("APPMGR_APPDB_ShowApplication-->Showing Application = %s \n", newApp.url));
            ret = APPMGRShowApplication(newApp);
            APIFree(URL);
        }
    }
    APPMGR_DBG(("APPMGR_APPDB_ShowApplication-->Ends\n"));
    return ret;
}
STATUS APPMGR_GetCurrentApplication(ULONG *appID, ULONG *providerID)
{
    APP_STACK_ENTRY *tos = NULL;
    STATUS ret = ERROR;
    *appID = -1;
    *providerID = -1;
    tos = APPMGR_Internal_Peek();
    if(tos)
    {
        *appID = tos->appID;
        *providerID = tos->providerID;
        ret = OK;
    }
    return ret;
}

APPTAG getClientTag(ULONG  handle)
{
    APP_STACK_ENTRY *tos = NULL;
    tos = APPMGR_Internal_Peek();
    return tos->tag.tag;
}



static BOOLEAN IsBootSequenceOver()
{
    return fBootstate;
}
static void SetBootSequenceState(BOOLEAN value)
{
    fBootstate = value;
}

static void APPMGRSetEPGApplicationInfo(ApplicationInfo *appInfo)
{
    f_epgAppInfo = appInfo;
}
static ApplicationInfo  *APPMGRGetEPGApplicationInfo()
{
    return f_epgAppInfo;
}
STATUS APPMGR_GetStartupURL(UBYTE *buf, ULONG size)
{
    ApplicationInfo *appInfo = NULL;
    ApplicationInfo *clonedAppInfo = NULL;
    UBYTE *url = NULL;
    ULONG len = 0;
    STATUS ret = ERROR;
    if(IsBootSequenceOver())
    {
        appInfo = APPMGRGetEPGApplicationInfo();
        if(appInfo)
        {
            len = strlen(appInfo->signallingData.transportData.rootDir) + strlen(appInfo->signallingData.transportData.startObject);
            if(len < size)
            {
                strcpy(buf, appInfo->signallingData.transportData.rootDir);
                strcat(buf, "/");
                 strcat(buf, appInfo->signallingData.transportData.startObject);
                url = buf;
            }
        }
        else if(LocalDataSource_Open() == LOCAL_DATASOURCE_OK) /*Look for downloaded EPG*/
        {
            LocalDataSource_HTMLApp(&appInfo);
            if(appInfo && appInfo->signallingData.transportData.rootDir &&
                appInfo->signallingData.transportData.startObject)
            {
                len = strlen(appInfo->signallingData.transportData.rootDir) + strlen(appInfo->signallingData.transportData.startObject);
                if(len < size)
                {
                    strcpy(buf, appInfo->signallingData.transportData.rootDir);
                    strcat(buf, "/");
                     strcat(buf, appInfo->signallingData.transportData.startObject);
                    AppInfo_Clone(appInfo, &clonedAppInfo);
                    if(clonedAppInfo)
                    {
                        APPMGRSetEPGApplicationInfo(clonedAppInfo); /*Set at boot up and use it for ever*/
                    url = buf;
                    }
                }
            }
            else
            {
                APPMGR_DBG(("APPMGR_GetStartupURL: No dnwloaded EPG found...!"));
            }
            LocalDataSource_Close();
        }
        if(!url) /*Get backup EPG*/
        {
            CLIENT_GetDefaultEPGUrl(buf);
        }
        APPMGR_DBG(("APPMGR_GetStartupURL: bootupSequence over. Launching EPG = %s \n", buf));
        ret = OK;
    }
    else
    {
        APPMGR_DBG(("APPMGR_GetStartupURL: Box booting up.Launching default app = %s \n", buf));
    }
    return ret;
}



STATUS APPMbootupProcess(void)
{
    STATUS ret = ERROR;
    APP_STACK_ENTRY *tos = NULL;
    APP_STACK_ENTRY Default_APP = {0};
    ULONG len = 0;
    UBYTE *url = NULL;
    tos=  APPMGR_Internal_Peek();
    if((tos != NULL))
    {
        Default_APP = *tos;
        len = strlen (tos->szURL); /*at least one URL must be there in the stack. no null check needed*/
        url = APIMalloc(len + 1);
        if(url)
        {
            strcpy(url, tos->szURL);
            Default_APP.szURL = url;
            APPMGR_DBG(("APPMbootupProcess entry deafault url %s\n",Default_APP.szURL));
            APPMGR_Internal_Pop();
            PushBootupapp();
            APPMGR_DBG(("APPMbootupProcess exit deafault url %s\n",Default_APP.szURL));
            ret = APPMGR_Internal_Push(&Default_APP);
            SetBootSequenceState(TRUE);
            APIFree(url);
            ret = OK;
        }
        else
        {
            APPMGR_DBG(("APPMbootupProcess-->mem allocation failed\n"));
        }
    }
    return ret;
}

void PushBootupapp(void)
{
    LocalDataSource_Open();
    GetTeststure();
    PushApplicationTostack();
    LocalDataSource_Close();
}

STATUS GetTeststure(void)
{
   ApplicationInfo **Internalapplinfo;
   App_num= LocalDataSource_FindbootupApp(TestStructure);
   APPMGR_DBG(("wx test GetTeststrue App_num %d",App_num));

}
void PushApplicationTostack(void)
{
    int index_add;
    int index_minus;
    ApplicationInfo Internalapplinfo;
    APP_TAG app_tag;
    UBYTE  tempbuffer[100];
    UBYTE  *testURL[10];
    APPMGR_CONTENT_TYPE contentType;
    STATUS  status = ERROR;
    APP_STACK_ENTRY stack_entry = {0};

    if(App_num)
    {
        for (index_add=0;index_add <=App_num-1;index_add++ )
        {
            for(index_minus = App_num-1;index_minus>index_add;index_minus--)
            {
              if( TestStructure[index_add].installDesc.autoRunOrder < TestStructure[index_minus].installDesc.autoRunOrder)
                {
                  Internalapplinfo = TestStructure[index_add];
                  TestStructure[index_add]=TestStructure[index_minus];
                  TestStructure[index_minus] =Internalapplinfo;
                }

            }
          strcpy(tempbuffer, TestStructure[index_add].signallingData.transportData.rootDir);
          APPMGR_DBG(("wx test 8 powerOnRunType %d",TestStructure[index_add].installDesc.powerOnRunType));
          strcat(tempbuffer, "/");
          strcat(tempbuffer, TestStructure[index_add].signallingData.transportData.startObject);
          testURL[index_add] = tempbuffer;
          APPMGR_DBG((" wx TestStructure index_add %d, autoRunOrder %d, testURL %s\n",index_add, TestStructure[index_add].installDesc.autoRunOrder, testURL[index_add]));
          if(strcmp(testURL[index_add], "/") != 0)
           {
             status = APPMGRDetermineContentType (testURL[index_add], NULL, &contentType);
             if (status == OK)
             {        /* Check we have space on the app stack */
                if (APPMGRSpaceOnApplicationStack())
                {
                            APPMGR_DBG(("PushApplicationTostack -> calling push "));
                            /* Push the app */
                            stack_entry.externalEngine = TRUE;
                            stack_entry.szURL = testURL[index_add];
                            stack_entry.appName = NULL;
                            stack_entry.appType = contentType;
                            stack_entry.engineType = APPMGR_ENGINE_TYPE_LEGACY;
                            stack_entry.appID = TestStructure[index_add].appID;
                            stack_entry.providerID = TestStructure[index_add].providerID;
                            APPMGR_DBG(("PushApplicationTostack -> calling push "));
                            /* Push the app */
                            status = APPMGR_Internal_Push(&stack_entry);

            }
          }
        }

        }/*for index_add*/
    }

}
#endif /*FEATURE_NGBH_SUPPORT*/
#endif /*FEATURE_APPSTORE*/

STATUS APPMGR_RegisterGraphicsCallbackHandler (_in_ ULONG event, _in_ void* payload)
{
    STATUS status = OK;
    APPMGR_APP_GFX_CALLBACK_PARAM *app_gfx_callback_param = (APPMGR_APP_GFX_CALLBACK_PARAM*)payload;
	
    if (payload == NULL)
    {
        APPMGR_ERROR_DBG(("APPMGR_RegisterGraphicsCallbackHandler --> payload NULL. failed to register the app graphics callback.\n"));
        return NOT_OK;
    }

    f_visibility_change_callback_fn = app_gfx_callback_param->visibility_change_callback_fn;

    return status;
}

STATUS APPMGR_SetPlaneVisibility (int visibility)
{
    STATUS status = OK;

    if(f_visibility_change_callback_fn != NULL) {
        f_visibility_change_callback_fn(visibility);
    }

    return status;
}

#ifdef FEATURE_MULTI_PROC_SYSTEM

STATUS AppMgr_CreateDavinciClient ( LONG *handle )
{
    STATUS status = OK;

    APPMGR_ENTRY_DBG(( "AppMgr_CreateDavinciClient "));

    if ( handle != NULL )
    {
        if( f_gfx_client_handle == INVALID_GFX_HANDLE )
        {
            if( 0 != DavinciService_createClientHandle( &f_gfx_client_handle ) )
            {
                APPMGR_DBG(("AppMgr_CreateDavinciClient --> failed \n"));
                status = ERROR;
            }
        }
        else
        {
            *handle = f_gfx_client_handle;
            DavinciService_setClientVisibility( f_gfx_client_handle, TRUE );
            APPMGR_DBG(("AppMgr_CreateDavinciClient --> returning the handle [%d]  ", *handle));
        }

    }

    APPMGR_EXIT_DBG((" AppMgr_CreateDavinciClient status [%d] \n", status));


    return status;
}

STATUS AppMgr_TerminateDavinciClient ( LONG handle, BOOLEAN isAbort )
{
    STATUS status = OK;

    APPMGR_ENTRY_DBG(( "AppMgr_TerminateDavinciClient "));


    if( isAbort )
    {
        if( 0 != DavinciService_setClientVisibility( f_gfx_client_handle, FALSE ))
        {
            APPMGR_DBG(("AppMgr_TerminateDavinciClient --> Failed to reset the visibility "));
            status = ERROR;
        }

        if( 0 != DavinciService_destroyClient ( f_gfx_client_handle, isAbort ) )
        {
            APPMGR_DBG(("AppMgr_TerminateDavinciClient --> Failed to destroy the client "));
            status = ERROR;
        }

        f_gfx_client_handle = INVALID_GFX_HANDLE;
    }

    APPMGR_EXIT_DBG((" AppMgr_TerminateDavinciClient status [%d] ", status));

    return status;
}
#endif

#ifdef FEATURE_CMAF
/*Register callback from Browser Engine */
STATUS APPMGR_RegisterConfigureKeysListener(APPMGR_ConfigureKeysRequestListener listener)
{
    f_configure_keys_listener = listener;
    return OK;
}

/*UnRegister callback from Browser Engine */
STATUS APPMGR_UnRegisterConfigureKeysListener(void)
{
    f_configure_keys_listener = NULL;
    return OK;
}

/* Configure Keys request notification from VWS to Appmgr */
STATUS APPMGR_HandleConfigureKeysRequest(APPMGR_CONFIGURE_KEYS_PARAMS *configure_keys)
{
    STATUS status = ERROR;
    if(configure_keys != NULL)
    {
#if (defined (FEATURE_MULTI_PROC_SYSTEM) && defined (FEATURE_OVERLAY_APP))
    {
        if(f_overlay_app.externalEngine == TRUE)
        {
            IPCUtil_Message msg = {0};
            USHORT i, msg_out_len = 0;
            msg_out_len += sizeof(uint16_t);                                /*for keys count*/
            msg_out_len += (sizeof(uint32_t) *  configure_keys ->keys_count); /*for all lkeys*/

            IPCUtil_AllocateMessage(&msg, msg_out_len, 0);
            *(msg.msg_id) = APPMGR_RPC_MSG_ID_SEND_CONFIG_KEYS;
            IPCUtil_SerializeUint16(&msg, configure_keys->keys_count);
            IPCUtil_SerializeData(&msg, configure_keys->keys_list, (sizeof(uint32_t) *  configure_keys ->keys_count));
            for(i = 0; i < configure_keys->keys_count; i++)
            {
                APPMGR_DBG(("APPMGR_HandleConfigureKeysRequest  configure_keys->keys_list[%d] [%d]\n", i, configure_keys->keys_list[i]));
            }
            status = APISendMsgToClient(f_overlay_app.tag.overlay_app_handle, &msg, IPC_MSG_TYPE_ASYNC);
            IPCUtil_FreeMessage(&msg);
        }
    }
#else /* FEATURE_MULTI_PROC_SYSTEM && FEATURE_OVERLAY_APP */
        if(f_configure_keys_listener != NULL && configure_keys != NULL)
        {
            status = f_configure_keys_listener(configure_keys);
        }
#endif
    }
    else
    {
        APPMGR_ERROR_DBG(("Failed due to null pointer listener[%p] configure_keys[%p] ", f_configure_keys_listener, configure_keys));
    }
    APPMGR_DBG(("APPMGR_HandleConfigureKeysRequest: returns with status[%d]", status));

    return status;
}


/* This Function is required to know the stack depth, and is used while
 * Killing the Engine
 */

static int32_t AppMgr_FindEpgApp( const void *listitem, const void *appinfo )
{
	ApplicationInfo *list_appinfo = ((AppListItem*)listitem)->appInfo;

	APPMGR_ENTRY_DBG(("AppMgr_FindEpgApp"));

	if(listitem)
	{
		APPMGR_DBG(("AppMgr_FindEpgApp : list_appinfo->appID = %d, list_appinfo->providerID = %d \n", list_appinfo->appID, list_appinfo->providerID));
		APPMGR_DBG(("AppMgr_FindEpgApp : ((ApplicationInfo*)appinfo)->appID = %d, ((ApplicationInfo*)appinfo)->providerID) = %d \n", ((ApplicationInfo*)appinfo)->appID, ((ApplicationInfo*)appinfo)->providerID));

		if((list_appinfo->appID == ((ApplicationInfo*)appinfo)->appID) &&
			(list_appinfo->providerID == ((ApplicationInfo*)appinfo)->providerID))
		{
			APPMGR_DBG(("AppMgr_FindEpgApp : Found MATCH"));
			return (int32_t)OK;
		}
	}
	APPMGR_DBG(("AppMgr_FindEpgApp : No MATCH Found"));
	return (int32_t)NOT_OK;
}

static int32_t AppMgr_FindAppUsingLaunchURL( const void *data, const void *key )
{
    UBYTE           *url     = NULL;
    ApplicationInfo *appinfo = NULL;
    ULONG            length = 0;

    APPMGR_ENTRY_DBG(("AppMgr_FindAppUsingLaunchURL"));

    if(data && key)
    {
        url     = (UBYTE*)key;
        appinfo = ((AppListItem*)data)->appInfo;

        APPMGR_DBG(("comparing appID[%d] providerID[%d] for url[%s] ",appinfo->appID, appinfo->providerID, url));
        if(appinfo->manifest)
        {
            if(appinfo->manifest->user_interfaces)
            {
                if(appinfo->manifest->user_interfaces[0]->launch_uri)
                {
                    length = strlen((char*)url);
                    if(strncmp((char*)url, (char*)appinfo->manifest->user_interfaces[0]->launch_uri, length) == 0)
                    {
                        APPMGR_DBG(("AppMgr_FindAppUsingLaunchURL : Found MATCH"));
                        return (int32_t)OK;
                    }
                }
            }
        }
    }

    APPMGR_DBG(("AppMgr_FindAppUsingLaunchURL : No MATCH Found"));
    return (int32_t)NOT_OK;

}

#ifdef FEATURE_OVERLAY_APP
/*
*@brief :
*  1. Search applist for matching AppInfo by comparing overlay app_url with launch_uri.
*  2. Update the overlay properties appId and providerId using the appInfo found as match.
*  3. Updation of appInfo details with overlay state enables epg to send web intents to html app,
*     as otherwise appmgr would find that intent serving html app in not alive state
*     and return an error to epg.
*/
static void AppMgr_UpdateAppInfoUsingLaunchURL(_in_ APPMGR_CB_OVERLAY_PROPERTIES* overlay_properties)
{
    ULONG apphandle_match = 0U;
    ApplicationInfo *appinfo_match = NULL;

    APPMGR_DBG(("AppMgr_UpdateAppInfoUsingLaunchURL with appID[%d] providerID[%d] url[%s] ",
        overlay_properties->overlay_properties.application_id,
        overlay_properties->overlay_properties.provider_id, overlay_properties->url));

    if((overlay_properties->overlay_properties.application_id == 0) ||
       (overlay_properties->overlay_properties.provider_id == 0))
    {
        if((OK == APPMGR_ListFindApplicationGeneric( AppMgr_FindAppUsingLaunchURL, overlay_properties->url, &apphandle_match, &appinfo_match))
            && (NULL != appinfo_match))
        {
            overlay_properties->overlay_properties.application_id = appinfo_match->appID;
            overlay_properties->overlay_properties.provider_id = appinfo_match->providerID;
            if(!overlay_properties->valid_overlay_properties)
            {
                overlay_properties->valid_overlay_properties = TRUE;
                APPMGR_DBG(("AppMgr_UpdateAppInfoUsingLaunchURL updates valid_overlay_properties to true"));
            }
            APPMGR_DBG(("AppMgr_UpdateAppInfoUsingLaunchURL updated appinfo with with appID[%d] providerID[%d] for url[%s] valid_properties[%d]",
                appinfo_match->appID, appinfo_match->providerID, overlay_properties->url, overlay_properties->valid_overlay_properties));

        }
        else
        {
            APPMGR_DBG(("AppMgr_UpdateAppInfoUsingLaunchURL failed to find app for url[%s]", overlay_properties->url));
        }
    }
    else
    {
        APPMGR_DBG(("AppMgr_UpdateAppInfoUsingLaunchURL appinfo already present with appID[%d] providerID[%d] for url[%s] ",
            overlay_properties->overlay_properties.application_id,
            overlay_properties->overlay_properties.provider_id, overlay_properties->url));
    }

}

/*
*@brief : 1. Check if the URL is a manifest file with .json extension
*		2.  Extract org_id and app_id fromfile name
*		3.  Search applist for matching AppInfo and get launch_uri from it
*/
static void AppMgr_HandleManifestFileURL(_in_ APPMGR_CB_OVERLAY_PROPERTIES* overlay_properties)
{
	ULONG app_id = 0U;
	ULONG org_id = 0U;
	ApplicationInfo f_html_appinfo = {0};
	ULONG apphandle_match = 0U;
	ApplicationInfo *appinfo_match = NULL;

	/*If URL points to a manifest file, extract the org_id and app_id*/
	if(TRUE == APPMGR_IsJSONFileFormat(overlay_properties->url))
	{
		if(OK == AppMgr_ExtractAppInfoFromManifestFileURL(overlay_properties, &app_id,&org_id))
		{
			memset(&f_html_appinfo, 0U, sizeof(ApplicationInfo));
			f_html_appinfo.appID = app_id;
			f_html_appinfo.providerID = org_id;

			if((OK != APPMGR_ListFindApplicationGeneric( AppMgr_FindEpgApp, &f_html_appinfo, &apphandle_match, &appinfo_match))
				|| (NULL == appinfo_match))
			{
				APPMGR_ERROR_DBG(("APPMGR_ListFindApplicationGeneric failed tofind matching app info"));
			}
			else
			{
				if(NULL != appinfo_match->manifest)
				{
					if(NULL != appinfo_match->manifest->user_interfaces)
					{
						/*Assuming manifest contains only one user interface*/
						overlay_properties->url = appinfo_match->manifest->user_interfaces[0]->launch_uri;
						APPMGR_DBG(("AppMgr_HandleManifestFileURL : Changed URL from %s to %s",overlay_properties->url ,appinfo_match->manifest->user_interfaces[0]->launch_uri));
					}
					else
					{
						APPMGR_ERROR_DBG(("AppMgr_HandleManifestFileURL : appinfo_match->manifest->user_interfaces NULL"));
					}
				}
				else
				{
					APPMGR_ERROR_DBG(("AppMgr_HandleManifestFileURL : appinfo_match->manifest NULL"));
				}
			}
		}
		else
		{
			APPMGR_ERROR_DBG(("AppMgr_HandleManifestFileURL : AppMgr_ExtractAppInfoFromManifestFileURL failed"));
		}
	 }

}

/*
*@brief : Manifest fileis of the format :  file:/STB_FFS/appstore/prividerID.AppID.Version....json
*		This function extracts the AppID and provider ID fromthe file URL
*/
static STATUS AppMgr_ExtractAppInfoFromManifestFileURL(_in_ APPMGR_CB_OVERLAY_PROPERTIES* overlay_properties, _out_ ULONG *app_id, _out_ ULONG *org_id)
{
	STATUS status = ERROR;
	char *token = NULL;
	char *inttoken = NULL;
	USHORT indx=1;
	ULONG appID = 0;
	ULONG orgID = 0;
	char *str = NULL;

	APPMGR_ENTRY_DBG((" AppMgr_ExtractAppInfoFromManifestFileURL "));

	if((NULL != overlay_properties) && (NULL != overlay_properties->url))
	{
		str = (char *)overlay_properties->url;
		/* get the first token */
		token = strtok(str, "/");

		/* walk through other tokens */
		while( token != NULL )
		{
		   token = strtok(NULL, "/");
		   indx++;
		   if(indx == 4)
		   	{
		   		inttoken = token;
		   		break;
		   	}
		}
		if((NULL != app_id) && (NULL != org_id))
		{
			/* get the first token */
			token = strtok(inttoken, ".");
			if(NULL != token)
			{
				orgID = atoi(token);
				*org_id = orgID;

				token = strtok(NULL, ".");
				appID = atoi(token);
				*app_id = appID;
				APPMGR_DBG(("AppMgr_ExtractAppInfoFromManifestFileURL appID = %d, orgID = %d",appID,orgID));
				status = OK;
			}
		}
		else
		{
			APPMGR_ERROR_DBG(("AppMgr_ExtractAppInfoFromManifestFileURL,NULL param %s", (app_id == NULL)?"app_id":"org_id"));
		}
	}
	else
	{
		APPMGR_ERROR_DBG(("AppMgr_ExtractAppInfoFromManifestFileURL,NULL param %s", (overlay_properties == NULL)?"overlay_properties":"overlay_properties->url"));
	}

	APPMGR_EXIT_DBG((" AppMgr_ExtractAppInfoFromManifestFileURL "));
	return status;
}

#endif /*FEATURE_OVERLAY_APP*/

/*
*@brief : 1. Parses the EPG manifest.json file available in /mnt/flash
*		2. Creates and Updates an entry in applist
*/
static STATUS AppMgr_HandleEPGManifest(void)
{
	STATUS status = ERROR;
	ULONG appHandle = 0U;
	ULONG apphandle_match = 0U;
	ApplicationInfo *appinfo_match = NULL;

	APPMGR_ENTRY_DBG(("AppMgr_HandleEPGManifest"));
	f_epg_appinfo.appID = DEFAULT_EPG_APP_ID;
	f_epg_appinfo.providerID = DEFAULT_EPG_PROVIDER_ID;
	f_epg_appinfo.type = APPTYPE_JAVA;

	if(OK != APPMGR_ListFindApplicationGeneric( AppMgr_FindEpgApp, &f_epg_appinfo, &apphandle_match, &appinfo_match)
		|| (NULL == appinfo_match))	/*If an entry for EPG does not exist in Applist, parse manifest and add it*/
	{
		APPMGR_DBG(("AppMgr_HandleEPGManifest: Couldnt find EPG entry in Applist"));
		status = DownloadManager_ParseEPGManifest(&f_epg_appinfo);	/*Parse manifest.json stored in /mnt/flash and populate appInfo */
		if(OK == status)
		{
			status = APPMGR_ListAddApplication(&f_epg_appinfo, &appHandle);
			if(OK == status)
			{
				APPMGR_DBG(("AppMgr_HandleEPGManifest : EPG App Installed with apphandle [%d] ",appHandle));
			}
			else
			{
				APPMGR_ERROR_DBG(("AppMgr_HandleEPGManifest : EPG Default App install failed "));
			}
		}
		else
		{
			APPMGR_ERROR_DBG(("AppMgr_HandleEPGManifest : Manifest Parse Failed"));
		}
	}
	else
	{
		APPMGR_DBG(("AppMgr_HandleEPGManifest : no need to parse manifest"));
	}
	APPMGR_EXIT_DBG(("AppMgr_HandleEPGManifest"));
	return status;
}


static STATUS AppMgrcomponent_DownloadManagerEventHandler(ULONG event, void* payload)
{
    AppDownloadList** appDownloadInfo = (AppDownloadList**)payload;
    ApplicationInfo *appInfo = NULL, *addedAppInfo = NULL;
    STATUS status = ERROR;
    ULONG appHandle = 0U;
	int n = 0;
	int i = 0;
    APPMGR_ENTRY_DBG(("AppMgrcomponent_DownloadManagerEventHandler"));
    APPMGR_DBG(("download status [%d], payload [%p]",(EV_APPDOWNLOAD_FAILED - event),appDownloadInfo));
    if(NULL == appDownloadInfo || NULL == *appDownloadInfo || NULL == ((*appDownloadInfo)->appInfos))
    {
        APPMGR_ERROR_DBG(("Invalid payload, cannot notify client because request ID cannot be identified."));
    }
     else if(EV_APPDOWNLOAD_SUCCESS == event)
    {
		n = (*appDownloadInfo)->numApps;
		for(i = 0; i < n; i ++)
		{
			appInfo = (*appDownloadInfo)->appInfos[i];
			APPMGR_DBG(("download success notification recieved for app [%u.%u.%s], request id [%u], adding it to list...",
				appInfo->providerID,appInfo->appID,appInfo->version,(*appDownloadInfo)->requestID));
			if(OK == (status = AppMgr_Internal_AddAppToList(appInfo, &addedAppInfo, &appHandle)))
			{
				APPMGR_DBG(("added app to global list, notifying success"));
				APPMGR_ListSetLastErrorCode(OK);
			}
			else
			{
				APPMGR_ERROR_DBG(("error adding app to list, notifying failure."));
				APPMGR_ListSetLastErrorCode(APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR);
			}
		}
    }
    else
    {
        APPMGR_ERROR_DBG(("download failed, [%d] notification recieved for request id [%u]. Notifying failure",
                        event,(*appDownloadInfo)->requestID));
    }
    APPMGR_EXIT_DBG(("AppMgrcomponent_DownloadManagerEventHandler"));
    return OK;
}
USHORT APPMGR_Internal_GetAppStackDepth( void )
{
    return fAppStackLevel;
}

STATUS AppMgr_Internal_GetSystemInputResolution ( USHORT *resolution )
{
    STATUS status = ERROR;
    APPMGR_DBG(( "AppMgr_Internal_GetSystemInputResolution "));
    if(resolution != NULL )
    {
        status = APIDavinci_GetInputResolution(resolution);
        APPMGR_DBG(("AppMgr_Internal_GetSystemInputResolution APIDavinci_GetInputResolution got resolution[%d] with status[%d] ",*resolution, status));
    }
    else
    {
        APPMGR_DBG(("AppMgr_Internal_GetSystemInputResolution --> received NULL param "));
        status = ERROR;
    }

    APPMGR_DBG((" AppMgr_Internal_GetSystemInputResolution status [%d] \n", status));
    return status;
}
STATUS AppMgr_Internal_SetSystemInputResolution ( USHORT resolution )
{
    STATUS status = ERROR;
    USHORT current_resolution = 0;
    APPMGR_DBG(( "AppMgr_Internal_SetSystemInputResolution "));
    status = APIDavinci_GetInputResolution(&current_resolution);
    if(status == OK)
    {
        if(current_resolution != resolution)
        {
            status = APIDavinci_SetInputResolution(resolution);
            APPMGR_DBG(("AppMgr_Internal_SetSystemInputResolution changed the sytem input resolution from resolution[%d] to resolution[%d] with status[%d] ",current_resolution, resolution, status));
        }
        else
        {
            status = OK;
            APPMGR_DBG(("AppMgr_Internal_SetSystemInputResolution not setting resolution again as system already in requested resolution[%d] ",resolution));
        }
    }
    else
    {
        APPMGR_DBG(("AppMgr_Internal_SetSystemInputResolution not setting resolution as failed in APIDavinci_GetInputResolution with status[%d] ",status));
    }

    APPMGR_DBG((" AppMgr_Internal_SetSystemInputResolution status [%d] \n", status));
    return status;

}

static STATUS AppMgr_Install_App_Server_AppCatalogPageEventHandler(ULONG event, void* payload)
{
    CatalogPageData* pageData = (CatalogPageData*)payload;

    APPMGR_ENTRY_DBG(("AppMgr_Install_App_Server_AppCatalogPageEventHandler"));

    if(pageData == NULL)
    {
        APPMGR_DBG(("NULL payload, cannot notify client as request handle is not available."));
    }
    else if(event == EV_APPCATALOG_PAGE_NOT_ACQUIRED)
    {
        APPMGR_DBG(("EV_APPCATALOG_PAGE_NOT_ACQUIRED, notifying catalog failure to client."));
        APPMGR_ListSetLastErrorCode(APPMGR_CLIENT_STATUS_LIST_ACQUIRE_METADATA_ERROR);
        APPMGR_Internal_notifyClient(APPMGR_CLIENT_STATUS_LIST_ACQUIRE_METADATA_ERROR, NULL, pageData->reqHandle,0U);
    }
    else if(event == EV_APPCATALOG_PAGE_ACQUIRED)
    {
        APPMGR_DBG(("EV_APPCATALOG_PAGE_ACQUIRED, downloading application."));
        APPMGR_ListSetLastErrorCode(OK);
        if(OK != DownloadManager_Download(pageData->appInfo[0], pageData->reqHandle))
        {
            APPMGR_DBG(("Error in download, notifying failure to client."));
            APPMGR_ListSetLastErrorCode(APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR);
            APPMGR_Internal_notifyClient(APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR, NULL, pageData->reqHandle,0U);
        }
    }
    else if(event == EV_APPCATALOG_PAGE_END)
    {
        APPMGR_DBG(("EV_APPCATALOG_PAGE_END, destroying appcatalog.."));
        AppCatalog_Destroy(pageData->catalog);
    }

    APPMGR_EXIT_DBG(("AppMgr_Install_App_Server_AppCatalogPageEventHandler"));
    return OK;
}

static STATUS AppMgr_Install_App_Server_DownloadManagerEventHandler(ULONG event, void* payload)
{
    AppDownloadList** appDownloadInfo = (AppDownloadList**)payload;
    ApplicationInfo *appInfo = NULL, *addedAppInfo = NULL;
    STATUS status = ERROR;
    ULONG appHandle = 0U;

    APPMGR_ENTRY_DBG(("AppMgr_Install_App_Server_DownloadManagerEventHandler"));
    APPMGR_DBG(("download status [%d], payload [%p]",(EV_APPDOWNLOAD_FAILED - event),appDownloadInfo));

    if(NULL == appDownloadInfo || NULL == *appDownloadInfo || NULL == ((*appDownloadInfo)->appInfos))
    {
        APPMGR_ERROR_DBG(("Invalid payload, cannot notify client because request ID cannot be identified."));
    }
     else if(EV_APPDOWNLOAD_SUCCESS == event)
    {
        appInfo = (*appDownloadInfo)->appInfos[0];
        APPMGR_DBG(("download success notification recieved for app [%u.%u.%s], request id [%u], adding it to list...",
            appInfo->providerID,appInfo->appID,appInfo->version,(*appDownloadInfo)->requestID));
        if(OK == (status = AppMgr_Internal_AddAppToList(appInfo, &addedAppInfo, &appHandle)))
        {
            APPMGR_DBG(("added app to global list, notifying success"));
            APPMGR_ListSetLastErrorCode(OK);
            APPMGR_Internal_notifyClient(OK,addedAppInfo,(*appDownloadInfo)->requestID, appHandle);
        }
        else
        {
            APPMGR_ERROR_DBG(("error adding app to list, notifying failure."));
            APPMGR_ListSetLastErrorCode(APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR);
            APPMGR_Internal_notifyClient(APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR,NULL,(*appDownloadInfo)->requestID, 0U);
        }
    }
    else
    {
        APPMGR_ERROR_DBG(("download failed, [%d] notification recieved for request id [%u]. Notifying failure",
                        event,(*appDownloadInfo)->requestID));
        APPMGR_Internal_notifyClient(APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR,NULL,(*appDownloadInfo)->requestID, 0U);
    }

    APPMGR_EXIT_DBG(("AppMgr_Install_App_Server_DownloadManagerEventHandler"));

    return OK;
}

static BOOLEAN isVersionIdentical(ApplicationInfo *listAppInfo, ApplicationInfo *payloadAppInfo)
{
    BOOLEAN val = FALSE;
    if(strcmp((const char *)listAppInfo->version, (const char *)payloadAppInfo->version) == 0)
    {
        val = TRUE;
        APPMGR_DBG(("application info versions are identical."));
    }

    return val;
}
STATUS APPMGR_Internal_AppInstall(uint8_t *url, ULONG requestId )
{
    STATUS status = ERROR;
       AppCatalog* catalog = NULL;

    APPMGR_ENTRY_DBG(("APPMGR_Internal_AppInstall"));

    APPMGR_DBG(("url [%s]", url));
    if(url == NULL)
    {
    APPMGR_ERROR_DBG(("NULL url passed."));
    APPMGR_Internal_notifyClient(ERROR, NULL, requestId, 0U);
    }
    else
    {
        AppCatalog_SetEventHandler(AppMgr_Install_App_Server_AppCatalogPageEventHandler);
        DownloadManager_SetEventHandler(AppMgr_Install_App_Server_DownloadManagerEventHandler);
        AppCatalog_SetEventCache(NULL);

        if(OK != AppCatalog_Create(&catalog, 1))
        {
            APPMGR_ERROR_DBG(("error in catalog creation."));
            APPMGR_Internal_notifyClient(ERROR, NULL, requestId, 0U);
        }
        else if(OK != AppCatalog_AddSource(catalog, url))
        {
            APPMGR_ERROR_DBG(("error in adding catalog source."));
            APPMGR_Internal_notifyClient(ERROR, NULL, requestId, 0U);
        }
        else if(OK != AppCatalog_Open(catalog, (ULONG)requestId))
        {
            APPMGR_ERROR_DBG(("error in openning catalog."));
            APPMGR_Internal_notifyClient(ERROR, NULL, (ULONG)requestId, 0U);
        }
        else
        {
            APPMGR_DBG(("async application creation is in progress."));
            status = OK;
        }
    }
    APPMGR_EXIT_DBG(("APPMGR_Internal_AppInstall"));
    return status;

}

STATUS APPMGR_Internal_AppUninstall(ULONG appHandle, ULONG requestId )
{
    STATUS status = ERROR;
       ApplicationInfo* appInfo = NULL;
    APPMGR_ENTRY_DBG(("APPMGR_Internal_AppUninstall"));

    APPMGR_ListGetApplication((ULONG)appHandle, &appInfo);
    if(appInfo == NULL)
    {
        APPMGR_DBG(("No application found for appHandle = %u", appHandle));
    }
    else if(OK != (status = DownloadManager_Delete(appInfo)))
    {
        APPMGR_DBG(("deleting app (provider id : %u, app id : %u), appInfo %x, refcount %d",
            appInfo->providerID,appInfo->appID,appInfo,appInfo->refCount));
    }
    else if(OK != (status = APPMGR_ListRemoveApplication((ULONG)appHandle)))
    {
        APPMGR_DBG(("unable to remove application from global list."));
    }
    else
    {
        APPMGR_DBG(("destroying application info."));
        AppInfo_Destroy(appInfo);
        status = OK;
    }

    APPMGR_EXIT_DBG(("APPMGR_Internal_AppUninstall"));
    return status;
}

STATUS APPMGR_Internal_AppGetRuntimeInfo(ULONG appHandle, APPMGR_ApplicationRuntimeInfo* appRuntimeInfo)
{
    STATUS status = ERROR;
       ApplicationInfo* appInfo = NULL;

       APPMGR_ENTRY_DBG(("APPMGR_Internal_AppGetRuntimeInfo"));

    APPMGR_ListGetApplication((ULONG)appHandle, &appInfo);
    if(appInfo == NULL )
    {
        APPMGR_ERROR_DBG((" APPMGR_Internal_AppGetRuntimeInfo failed as No application found for appHandle = %u", appHandle));
    }
    else if (appRuntimeInfo == NULL )
    {
        APPMGR_ERROR_DBG(("APPMGR_Internal_AppGetRuntimeInfo failed on null param "));
    }
    else
    {
            status = OK;
            appRuntimeInfo->state = appInfo->appState;
            appRuntimeInfo->visibility = appInfo->visibility;
            appRuntimeInfo->has_focus = appInfo->focus;
    }

    APPMGR_EXIT_DBG(("APPMGR_Internal_AppGetRuntimeInfo"));
    return status;
}

static STATUS AppMgr_Internal_App_Server_catalogCacheEventHandler(ULONG event, void* payload)
{
    CatalogPageData* pageData = (CatalogPageData*)payload;
    STATUS status = ERROR;
    ApplicationInfo *addedAppInfo = NULL;
    USHORT i = 0U;
    ULONG appHandle = 0U;

       APPMGR_ENTRY_DBG(("AppMgr_Internal_App_Server_catalogCacheEventHandler"));

    APPMGR_DBG(("event [%d], page data [%p]",event, pageData));

    if(pageData != NULL && EV_APPCATALOG_PAGE_ACQUIRED == event)
    {
        APPMGR_ListSetLastErrorCode(OK);
        for(i = 0; i < pageData->length; i++)
        {
            if(OK != (status = AppMgr_Internal_AddAppToList(pageData->appInfo[i], &addedAppInfo,&appHandle)))
            {
                APPMGR_ERROR_DBG(("error adding app to list, aborting."));
                APPMGR_ListSetLastErrorCode(APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR);
                break;
            }
            appHandle = 0U;
        }
    }
    else if(EV_APPCATALOG_PAGE_NOT_ACQUIRED == event)
    {
        APPMGR_ListSetLastErrorCode(APPMGR_CLIENT_STATUS_LIST_ACQUIRE_METADATA_ERROR);
    }

    APPMGR_EXIT_DBG(("AppMgr_Internal_App_Server_catalogCacheEventHandler"));

    return status;
}

static STATUS AppMgr_Internal_AddAppToList(ApplicationInfo *appInfo, ApplicationInfo **addedAppInfo,
                                                ULONG *appHandle)
{
    STATUS status = ERROR;
    ApplicationInfo *clonedApp = NULL, *listApp = NULL;
    BOOLEAN versionCheckResult = FALSE;

       APPMGR_ENTRY_DBG(("AppMgr_Internal_AddAppToList"));

    APPMGR_DBG(("adding appInfo [%p], appHandle [%lu]",appInfo,*appHandle));

    if(OK != APPMGR_ListFindApplication(appInfo,appHandle,&listApp))
    {
        if(OK != AppInfo_Clone(appInfo, &clonedApp))
        {
            APPMGR_ERROR_DBG(("unable to generate handle."));
        }
        else
        {
            clonedApp->refCount = 1;
            status = APPMGR_ListAddApplication(clonedApp,appHandle);
            APPMGR_DBG(("list add status [%d]",status));
            if(OK != status)
            {
                AppInfo_Destroy(clonedApp);
                clonedApp = NULL;
            }
        }
    }
    else if((versionCheckResult = isVersionIdentical(listApp, appInfo)) && listApp->downLoadState == DOWNLOAD_FINISHED)
    {
        APPMGR_DBG(("app already present in global list."));
        status = OK;
        clonedApp = listApp;
    }
    else if(OK != AppInfo_Clone(appInfo, &clonedApp))
    {
        APPMGR_ERROR_DBG(("unable to clone app."));
    }
    else
    {
        clonedApp->refCount = 1;
        clonedApp->appState = listApp->appState;
        clonedApp->visibility = listApp->visibility;
        clonedApp->focus = listApp->focus;
        APPMGR_DBG(("updating app in global list."));
        if(OK != APPMGR_ListUpdateApplication(clonedApp,*appHandle))
        {
            AppInfo_Destroy(clonedApp);
            clonedApp = NULL;
            APPMGR_ERROR_DBG(("unable to update global list."));
        }
        else if(clonedApp->downLoadState == DOWNLOAD_FINISHED &&
            listApp->downLoadState != DOWNLOAD_FINISHED &&
            TRUE == versionCheckResult)
        {
            APIFree(clonedApp->signallingData.transportData.URI);
            clonedApp->signallingData.transportData.URI = NULL;
            /*clone the list app uri to clonedApp uri.*/
            CloneString((char **)&clonedApp->signallingData.transportData.URI,
            (char *)listApp->signallingData.transportData.URI);
            status = OK;
            APPMGR_DBG(("retaining URI [%s]",clonedApp->signallingData.transportData.URI));
            APPMGR_DBG(("global list update successful."));
            AppInfo_Destroy(listApp);
            listApp = NULL;
        }
        else
        {
            status = OK;
            APPMGR_DBG(("global list update successful (URI not retained)."));
            AppInfo_Destroy(listApp);
            listApp = NULL;
        }
    }

    *addedAppInfo = clonedApp;
    APPMGR_EXIT_DBG(("AppMgr_Internal_AddAppToList"));

    return status;
}
#ifdef APPMGR_UNIT_TEST
STATUS test_catalogCache_listener(ULONG event, void* payload)
{
    return AppMgr_Internal_App_Server_catalogCacheEventHandler(event,payload);
}
#endif

#endif

#ifdef FEATURE_MULTI_PROC_SYSTEM
void APPMGRRPC_SetUrlInSharedMemory (_in_out_ uint8_t *shm_key, _in_ uint16_t shm_key_len,
                                         _in_out_ uint32_t *p_unique_key,
                                         _in_ uint8_t* url, _in_ uint16_t url_len, int msg_id)
{
    uint8_t* shm_data  = NULL;

    APPMGRRPC_GetUniqueSharedMemoryKey(p_unique_key);
    APPMGR_SHARED_MEM_KEY_CREATE(shm_key, msg_id, (unsigned int)(*p_unique_key));
    shm_data = (UBYTE*)APPMGRRPC_AllocSharedMemory(shm_key, (uint32_t)(url_len+1));
    strcpy((char*)shm_data, (char*) url);
    APPMGRRPC_FlushSharedMemory(shm_data, (uint32_t) (url_len+1));
}
#endif

/* End of file */

