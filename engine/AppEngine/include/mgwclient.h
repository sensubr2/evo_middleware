/******************************************************************************
*           Copyright (c) 2016       : Cisco                                  *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in Cisco.                          *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Engine interface fot bg discovery of MGW services   *
*  File Name           :  mgwclient.h                                         *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with MGW server discovery         *
*                         and getting the services of it.                     *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*  Last Modification                                                          *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:   $$Date:     $                                   *
*                                                                             *
******************************************************************************/
#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

#ifndef MAX_MGW_DEVICE_DISCOVERED_SUPPORTED
#define MAX_MGW_DEVICE_DISCOVERED_SUPPORTED (5)
#endif

#ifndef MAX_MGW_DEVICE_STR_LEN
#define MAX_MGW_DEVICE_STR_LEN  (256)
#endif

#ifndef MAX_MGW_DEVICE_UDN_LEN
#define MAX_MGW_DEVICE_UDN_LEN  (256)
#endif

#ifndef MAX_MGW_DEVICE_DRM_DEVICE_ID_LEN
#define MAX_MGW_DEVICE_DRM_DEVICE_ID_LEN (36)
#endif

#ifdef ENABLE_IBSI_SUPPORT

#ifndef DB_DOWNLOAD_TIMEOUT
#define DB_DOWNLOAD_TIMEOUT (10) // in seconds
#endif

#ifndef MGW_DCMP_STORAGE_PATH
#define MGW_DCMP_STORAGE_PATH       ("/mhsi/dcmp/")
#endif

#ifndef MGW_TEMP_STORAGE_PATH
#define MGW_TEMP_STORAGE_PATH       ("/tmp")
#endif

#ifndef MGW_RAM_STORAGE_PATH
#define MGW_RAM_STORAGE_PATH        ("/ram/")
#endif

#endif /* ENABLE_IBSI_SUPPORT */

#define MW_API_XMPP_STATUS_CONNECTED    "CONNECTED"

/*Enum containing MGW Client authentication Status Event*/
typedef enum _MGW_CLIENT_AUTH_STATUS_NOTIFICATION_TYPE
{
    MGW_CLIENT_NOTIFICATION_TYPE_DRM_INIT_STATUS,       /* Gateway Client DRM Status */
    MGW_CLIENT_NOTIFICATION_TYPE_DRM_STATUS,            /* Gateway Client DRM Status */
    MGW_CLIENT_NOTIFICATION_TYPE_PROXIMITY_STATUS       /* Gateway Client SAC4/PROXIMITY Status */
} MGW_CLIENT_AUTH_STATUS_NOTIFICATION_TYPE;

/*Enum containing MGW Client SAC4/PROXIMITY Status -
  NAV_DEVICE_AUTH_STATUS/NAV_AUTHENTICATION_STATUS are mapped to MGW_CLIENT_PROXIMITY_STATUS*/
typedef enum _MGW_CLIENT_PROXIMITY_STATUS
{
    MGW_CLIENT_PROXIMITY_STATUS_INITIATED,
    MGW_CLIENT_PROXIMITY_STATUS_AUTHORISED,
    MGW_CLIENT_PROXIMITY_STATUS_NOT_REQUIRED,
    MGW_CLIENT_PROXIMITY_STATUS_ERROR,
    MGW_CLIENT_PROXIMITY_STATUS_USER_CREDENTIALS_ERROR,
    MGW_CLIENT_PROXIMITY_STATUS_COMMUNICATION_ERROR,
    MGW_CLIENT_PROXIMITY_STATUS_INVALID_CREDENTIALS_ERROR,
    MGW_CLIENT_PROXIMITY_STATUS_SEC_DEVICE_ERROR,
    MGW_CLIENT_PROXIMITY_STATUS_DEVICE_PROBLEM_ERROR,
    MGW_CLIENT_PROXIMITY_STATUS_NUM_OF_DEVICES_EXCEED_ERROR,
    MGW_CLIENT_PROXIMITY_STATUS_SECURITY_ERROR,
    MGW_CLIENT_PROXIMITY_STATUS_TIMEOUT_ERROR,
    MGW_CLIENT_PROXIMITY_STATUS_SERVER_ERROR,
    MGW_CLIENT_PROXIMITY_STATUS_OUT_OF_RESOURCE,
    MGW_CLIENT_PROXIMITY_STATUS_SERVER_BUSY,
    MGW_CLIENT_PROXIMITY_STATUS_UNKNOWN_ERROR
}MGW_CLIENT_PROXIMITY_STATUS;

/*DRM init status - for one way DRM, DRM activation will start once Gateway IP is set with verifier*/
typedef enum _MGW_CLIENT_DRM_INIT_STATUS
{
    MGW_CLIENT_DRM_INIT_OK,
    MGW_CLIENT_DRM_INIT_FAILED
}MGW_CLIENT_DRM_INIT_STATUS;

/*Structure contains client authentication status event and corresponding status*/
typedef struct _MGW_CLIENT_AUTHENTICATION_STATUS
{
    MGW_CLIENT_AUTH_STATUS_NOTIFICATION_TYPE    notification_type;

    union
    {
        MGW_CLIENT_DRM_INIT_STATUS              drm_init_status;
        VGDRM_DRMA_STATUS                       drm_status;
        MGW_CLIENT_PROXIMITY_STATUS             proximity_status;
    }status;

}MGW_CLIENT_AUTHENTICATION_STATUS;

typedef struct _Mgw_device_info
{
    UBYTE     friendly_name[MAX_MGW_DEVICE_STR_LEN];           /* friendly name for device */
    UBYTE     device_udn[MAX_MGW_DEVICE_UDN_LEN];
    UBYTE     drm_device_id[MAX_MGW_DEVICE_DRM_DEVICE_ID_LEN];
    BOOLEAN   auth_status; /* device authorisartion status */
} MGW_DEVICE_INFO;

typedef enum _mgw_system_state
{
    MGW_SYSTEM_STATE_INVALID,
    MGW_SYSTEM_STATE_NVRAM_RESET,           /* NVRAM reset is in progress in mgw */
    MGW_SYSTEM_STATE_HDD_FORMAT             /* HDD format is in progress in mgw */
}MGW_SYSTEM_STATE;

/*******************************************************************************
 *  Function Name : MgwConnectCallback
 *  Description   : Callback function to be called when GATEWAY is connected to client
 *
 *  Parameters    : event        : MGW_CONNECTED/MGW_DISCONNECTED
                    mgw_settings : it holds GATEWAY info
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
typedef void
    (*MgwConnectCallback) (_in_ GATEWAY_STATUS event,
                    _in_ MGW_DEVICE_INFO *mgw_info);

/*******************************************************************************
 *  Function Name : MgwClientAuthenticationStatusCallback
 *  Description   : Callback function to be called to update client authentication status (DRM/PROXIMITY).
 *
 *  Parameters    : MGW_CLIENT_AUTHENTICATION_STATUS
 *  Returns       : void
 ******************************************************************************/
typedef void
    (*MgwClientAuthenticationStatusCallback) (_in_ MGW_CLIENT_AUTHENTICATION_STATUS auth_status);

/*******************************************************************************
 *  Function Name : MgwSysStateCallback
 *  Description   : Callback function to be called when GATEWAY system state is changed
 *
 *  Parameters    : mgw_sys_state : enum MGW_SYSTEM_STATE
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
typedef void (*MgwSysStateCallback) (_in_ MGW_SYSTEM_STATE mgw_sys_state);

/*******************************************************************************
 *  Function Name : ENGAPIRegisterTMSMgwConnectHandler
 *  Description   : Function to register gateway connect notification
 *
 *  Parameters    : MgwConnectCallback
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
void
    ENGAPIRegisterTMSMgwConnectHandler(_in_ MgwConnectCallback handler);

/*******************************************************************************
 *  Function Name : ENGAPIRegisterTMSMgwClientAuthenticationStatusHandler
 *  Description   : Function to register gateway client status notification
 *
 *  Parameters    : MgwClientAuthenticationStatusCallback
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
void
    ENGAPIRegisterTMSMgwClientAuthenticationStatusHandler(_in_ MgwClientAuthenticationStatusCallback handler);

typedef void(*GatewayStatusCallbackHandler)(
    _in_ USHORT status, _in_ USHORT reason);

typedef void
    (*ServiceDBUpdateClBk)(USHORT source, USHORT status , USHORT table_mask);

/*******************************************************************************
 *  Function Name : ENGAPIRegisterTMSServiceDBUpdateHandler
 *  Description   : Function to register service db update notification
 *
 *  Parameters    : ServiceDBUpdateClBk
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/

void ENGAPIRegisterTMSServiceDBUpdateHandler(_in_ ServiceDBUpdateClBk handler);

/*******************************************************************************
 *  Function Name : ENGAPIRegisterTMSMgwSysStateHandler
 *  Description   : Function to register gateway system state change notification
 *
 *  Parameters    : MgwSysStateCallback
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
void ENGAPIRegisterTMSMgwSysStateHandler(_in_ MgwSysStateCallback handler);

/*******************************************************************************
 *  Function Name : ENGAPIMGWClientGetDiscoveredDevices
 *  Description   : Read the MGW discovered gateway for ipclient
 *                     [Note] max number of device get is MAX_MGW_DEVICE_DISCOVERED_SUPPORTED
 *  Parameters    : device and decive count
 *  Changes       :
 *  Returns       : Status
 ******************************************************************************/
STATUS ENGAPIMGWClientGetDiscoveredDevices(_out_ MGW_DEVICE_INFO *mgw_device_info, _out_ ULONG *device_cnt);

/*******************************************************************************
 *  Function Name : ENGAPIMGWClientConnectToGateway
 *  Description   : Connect to gateway and verify the gateway is ready to serve the request
 *
 *  Parameters    : Mgw device structure
 *  Changes       :
 *  Returns       : Status
 ******************************************************************************/
STATUS ENGAPIMGWClientConnectToGateway(_in_ MGW_DEVICE_INFO *mgw_device_info);

/*******************************************************************************
 *  Function Name : ENGAPIMGWClientGetState
 *  Description   : Provides current state of MGW Client
 *
 *  Parameters    : UBYTE *mgw_client_state
 *  Changes       :
 *  Returns       : STATUS
 ******************************************************************************/
STATUS ENGAPIMGWClientGetState(UBYTE *mgw_client_state);

/*******************************************************************************
 *  Function Name : ENGAPIMGWClientNotifyLangChange
 *  Description   : Notify Lang change to Gateway to fetch fresh DB as per Box lang set
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : STATUS
 ******************************************************************************/

void ENGAPIMGWClientNotifyLangChange(void);

/*To be removed*/
void MGWCLIENT_NotifyGatewayConnected(void);
/*******************************************************************************
 *  Function Name : MGWCLIENT_Init
 *  Description   : Initialises the module specific resources
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
void MGWCLIENT_Init(void);

/*******************************************************************************
 *  Function Name : ENGAPIMGWCLIENT_StartBGDiscovery
 *  Description   : This function as of now discovers only 'videoscape' device,
 *                  can be extended by passing arguments to discover other types of
 *                  MGW devices
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : OK on success, else ERROR.
 ******************************************************************************/
STATUS MGWCLIENT_HandleDiscoveryOperation(void);

/*******************************************************************************
 *  Function Name : MGWCLIENT_EventHandler
 *  Description   : Handles the events specific to MGW discovery. Currently
 *                  1. handles http response of 'xxxx/configuration' query response
 *
 *  Parameters    : [in] event
 *                  [in] payload - http response data
 *  Changes       :
 *  Returns       : OK if success else ERROR
 ******************************************************************************/
STATUS MGWCLIENT_EventHandler(ULONG event, void *payload);

/*******************************************************************************
 *  Function Name : MGWCLIENT_GetMediaServerSettings
 *  Description   : Handles the events specific to MGW discovery. Currently
 *                  1. handles http response of 'xxxx/configuration' query response
 *
 *  Parameters    : [in] event
 *                  [in] payload - http response data
 *  Changes       :
 *  Returns       : OK if success else ERROR
 ******************************************************************************/
STATUS MGWCLIENT_GetMediaServerSettings(MEDIASERVER_SETTINGS *media_server_settings);


STATUS MGWCLIENT_Connect_To_GateWay (_in_ MGW_DEVICE_INFO *mgw_device_info);

/*******************************************************************************
 *  Function Name : ENGAPIMGWClientGetCurrentMgwInfo
 *  Description   : To get Media Gateway information
 *  Parameters    : [out] media_server_settings, mgw_ip_address, mgw_port_no
 *  Returns       : STATUS
 ******************************************************************************/
STATUS ENGAPIMGWClientGetCurrentMgwInfo(MEDIASERVER_SETTINGS *media_server_settings,
                                            UBYTE *mgw_ip_address,USHORT mgw_ip_add_length ,USHORT *mgw_port_no);

/*******************************************************************************
 *  Function Name : MGWCLIENT_UpdateDRMAStatus
 *  Description   : Update DRMA authentication status with mgwclient
 *  Parameters    : [in] VGDRM_DRMA_STATUS drma_status
 *  Returns       : void
 ******************************************************************************/
void MGWCLIENT_UpdateDRMAStatus(VGDRM_DRMA_STATUS drma_status);


