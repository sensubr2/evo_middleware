/*****************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************/
/******************************************************************************
*
*  Project Name        :  Evolution CD
*  Task/Module Name    :  helper utilities for upnp
*  File Name           :  upnp_mgr.c
*  Author              :  Sujit P
*
*  Description         :  Currently only Network related calls for IP / MAC address
*                        This file is compiled currently only under ENABLE_REMOTE_UI_SERVICE and ENABLE_VWS_SUPPORT
*                        which is intrun enabled by FEATURE_UPNP_REMOTE_UI_SERVICE, FEATURE_VWS_SUPPORT.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#if (defined(ENABLE_MEDIA_EXTENDER) || defined(ENABLE_MR_DVR_CLIENT) || defined(ENABLE_MR_DVR_CLIENT_PH2) || defined(ENABLE_MEDIA_GATEWAY_CLIENT) || defined(ENABLE_BG_UPNP_OPERATION))
#define ENABLE_NAVIGATOR_SERVICES   1
#else
#define ENABLE_NAVIGATOR_SERVICES   0
#endif

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e553 */
#include <stdio.h>
#include <stdint.h>
#include <pthread.h>
#include "ucos.h"
#include "ucos_ii.h"
#include "apitype.h"
#include "api_upnp.h"
#include "apievent.h"
#include "apiofs.h"
#include "coretask.h"
#include "initcore.h"
#include "upnp_mgr.h"
#include "apievent.h"
#include "coredbg.h"
#include "ip_util.h"
#include "execreq.h"
#include "cmi_cmm.h"
#ifdef ENABLE_REMOTE_UI_SERVICE
#include "rum_init.h"
#include "rum_common.h"
#endif

#ifdef ENABLE_VWS_SUPPORT
#include "vwsd_init.h"
#include "vwsd_common.h"
#endif


#ifdef ENABLE_UPNP_MEDIASERVER
#include "ums_dm_mw_if.h"
#endif
#include "ssm_upnp.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemutil_xml.h"

#ifdef ENABLE_UPNP_MEDIARENDERER
#include "umr.h"
#endif
#include "netutils.h"
#include "memman.h"
#if ENABLE_NAVIGATOR_SERVICES
#include "parambagtypes.h"
#include "parambagapi.h"
#include "navitypes.h"
#include "naviapi.h"
#endif

#ifdef ENABLE_METADATA_AGGREGATOR
#include "magif.h"
#endif /* ENABLE_METADATA_AGGREGATOR */

#ifdef ENABLE_PROXIMITY_SUPPORT
#include "ca_core.h"
#endif /* ENABLE_PROXIMITY_SUPPORT */


#if  (defined (ENABLE_MEDIA_GATEWAY) || defined (ENABLE_MEDIA_GATEWAY_CLIENT))
#include "hnsm_internal.h"
#include "hnsm_init.h"
#endif


/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e553 */

/*This is added to remove pclint warning. TRUE and FALSE is getting redefined in systemutil_xml_private.h.
  This needs to be removed once system_util_xml header file placements are resolved*/
#undef TRUE
#undef FALSE

/* Define for the maximum address array size */  /*SKP - as taken from NetDiags.c*/
#define MAX_IP_ADDR_CNT     (2)

#ifndef AF_INET
#define AF_INET     2       /*!<  internetwork: UDP, TCP, etc. */
#endif

#ifndef MAC_ADDR_SIZE
#define MAC_ADDR_SIZE 6
#endif


#ifdef FEATURE_HMC_NWMGR_SUPPORTED
#ifndef TIME_DELAY_BEFORE_RESTARTING_UPNP_SERVER
#define TIME_DELAY_BEFORE_RESTARTING_UPNP_SERVER    (200)
#endif
#endif

#define BYTE_0_MASK 0x000000FF
#define BYTE_1_MASK 0x0000FF00
#define BYTE_2_MASK 0x00FF0000
#define BYTE_3_MASK 0xFF000000

/* CQ 1257882 */
#define MEDIA_SERVER_SERVICE_MASK ((ULONG)UPNP_SERVICES_MEDIASERVER_CDS | \
                                   (ULONG)UPNP_SERVICES_MEDIASERVER_SRS | \
                                   (ULONG)UPNP_SERVICES_MEDIASERVER_AVT| \
                                   (ULONG)UPNP_SERVICES_MEDIASERVER_CM)

#define REMOTE_UI_SERVICE_MASK ((ULONG)UPNP_SERVICES_REMOTE_UI_MANAGER_RUI)

#define VSOAPI_SERVICE_MASK ((ULONG)UPNP_SERVICES_VSOAPI_DEVICE)

#define DIAL_DEVICE_MASK ((ULONG)UPNP_SERVICES_DIAL_DEVICE)

#define MEDIA_RENDERER_SERVICE_MASK ((ULONG)UPNP_SERVICES_MEDIARENDERER_RCS | \
                                     (ULONG)UPNP_SERVICES_MEDIARENDERER_AVT | \
                                     (ULONG)UPNP_SERVICES_MEDIARENDERER_CM)

#define MEDIA_GATEWAY_SERVICE_MASK ((ULONG)UPNP_SERVICES_MEDIASERVER_AVT | \
                                     (ULONG)UPNP_SERVICES_MEDIASERVER_CM )

#define UPNP_MGR_MEM_POOL_NAME "UPNP_MGR_POOL"

/* CQ 1467135 */
#ifdef CORE_CONFIG_IFACE_NAME_USED_FOR_UUID
#define DEFAULT_IFACE_NAME_FOR_MAC_ADDR  CORE_CONFIG_IFACE_NAME_USED_FOR_UUID
#else
#define DEFAULT_IFACE_NAME_FOR_MAC_ADDR "eth0"
#endif

/* ULive01257595 : Reducing the UPNP MGR memory pool size as
   UMS_DM will not use this pool for loading the XML anymore
   And reducing the Planner plugin size to 5KB as*/

#ifdef ENABLE_PVR_PLUGIN
#define UMS_DM_PLANNER_PLUGIN_POOL_SIZE (5 * 1024)
#else
#define UMS_DM_PLANNER_PLUGIN_POOL_SIZE (0)
#endif

#ifdef ENABLE_SYNC_AND_GO
#define UMS_DM_TFM_PLUGIN_POOL_SIZE     (200 * 1024)
#else
#define UMS_DM_TFM_PLUGIN_POOL_SIZE     (0)
#endif /* ENABLE_SYNC_AND_GO */

/*POOL SIZE reserved for UMS SRS DM*/
#define UMS_SRS_DM_POOL_SIZE            (2 * 1024)
/*Memory requirement for Tuner container*/
#define UMS_DM_TUNER_PLUGIN_POOL_SIZE   (5 * 1024)

#define UPNP_MGR_MEM_POOL_SIZE (UMS_DM_PLANNER_PLUGIN_POOL_SIZE + UMS_SRS_DM_POOL_SIZE + UMS_DM_TUNER_PLUGIN_POOL_SIZE + UMS_DM_TFM_PLUGIN_POOL_SIZE)

#if (defined (ENABLE_MEDIA_GATEWAY) || defined (ENABLE_MEDIA_GATEWAY_CLIENT) || ENABLE_NAVIGATOR_SERVICES)
#define UPNPMGR_DEFAULT_HANDLE          (0xFF)

#define UPNPMGR_INVALID_HANDLE          (0)
#endif

OS_EVENT *UPNP_MGR_EV_QUEUE = NULL;

static ULONG TaskUPNPMgrStack[UPNP_MGR_STACK_ARRAY_SIZE/4];
static UPNP_MGR_STATE upnpMgrState = UPNP_MGR_STATE_INIT;
static MEMMAN_API_MemoryPoolHandle *f_upnp_mgr_mem_pool = NULL;
static bool f_upnp_mgr_mem_initialised = false;
SYSTEMUTIL_THR_Mutex_t f_upnp_mgr_mem_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE;
static bool f_upnp_mgr_mem_mutex_initialised = false;
static UBYTE UPNPMgrMemPool[UPNP_MGR_MEM_POOL_SIZE];

/* ULive01486106 */
typedef struct ssm_upnp_propety_mapper
{
    UPNP_DEVICE_PROPERTY core_proprty;
    SSM_UPNP_DevicePropertyType ssm_upnp_property;
}SSM_UPNP_PROPERTY_MAPPER;

SSM_UPNP_PROPERTY_MAPPER ssm_property_mapper[] =
{
    {UPNP_DEVICE_PROPERTY_INT_INVALID_LOW,SSM_UPNP_DevicePropertyType_Undef},
    {UPNP_DEVICE_PROPERTY_INT_INVALID_HIGH,SSM_UPNP_DevicePropertyType_Undef},
    {UPNP_DEVICE_PROPERTY_STRING_INVALID_LOW,SSM_UPNP_DevicePropertyType_Undef},
    {UPNP_DEVICE_PROPERTY_STRING_INVALID_HIGH,SSM_UPNP_DevicePropertyType_Undef},
    {UPNP_DEVICE_PROPERTY_SYSTEM_STRING_INVALID_LOW,SSM_UPNP_DevicePropertyType_Undef},
    {UPNP_DEVICE_PROPERTY_CISCO_DEVICE_ID, SSM_UPNP_DevicePropertyType_X_Cisco_DeviceID},
    {UPNP_DEVICE_PROPERTY_VIDEOSCAPE_URL,  SSM_UPNP_DevicePropertyType_VideoscapeURL},
    {UPNP_DEVICE_PROPERTY_FRIENDLY_NAME, SSM_UPNP_DevicePropertyType_FriendlyName},
    {UPNP_DEVICE_PROPERTY_MODELDESC, SSM_UPNP_DevicePropertyType_ModelDesc},
    {UPNP_DEVICE_PROPERTY_MODELNAME, SSM_UPNP_DevicePropertyType_ModelName},
    {UPNP_DEVICE_PROPERTY_MANUFACTURER, SSM_UPNP_DevicePropertyType_Manufacturer},

    {UPNP_DEVICE_PROPERTY_MODEL_NUMBER, SSM_UPNP_DevicePropertyType_ModelNum},
    {UPNP_DEVICE_PROPERTY_PORT_NUMBER, SSM_UPNP_DevicePropertyType_X_NDS_PortNumber},
    {UPNP_DEVICE_PROPERTY_DRM_IDENTITY, SSM_UPNP_DevicePropertyType_X_NDS_Device_Identifier},
    {UPNP_DEVICE_PROPERTY_MODEL_IDENTITY, SSM_UPNP_DevicePropertyType_X_NDS_ModelNum},
    {UPNP_DEVICE_PROPERTY_HOUSEHOLD_TOKEN, SSM_UPNP_DevicePropertyType_X_NDS_HouseholdToken},
    {UPNP_DEVICE_PROPERTY_STB_FEATURE_LIST, SSM_UPNP_DevicePropertyType_X_NDS_STBFeatureList},
    {UPNP_DEVICE_PROPERTY_SC_ID, SSM_UPNP_DevicePropertyType_X_NDS_SC_ID},
    {UPNP_DEVICE_PROPERTY_HOUSEHOLD_ID, SSM_UPNP_DevicePropertyType_X_NDS_HouseholdId},
    {UPNP_DEVICE_PROPERTY_SYSTEM_STRING_INVALID_HIGH,SSM_UPNP_DevicePropertyType_Undef},

    {UPNP_DEVICE_PROPERTY_AGGREGATE_INVALID_LOW,SSM_UPNP_DevicePropertyType_Undef},
    {UPNP_DEVICE_PROPERTY_SERVER_HEADER,SSM_UPNP_DevicePropertyType_ServerHeader},
    {UPNP_DEVICE_PROPERTY_CLIENT_FILTERS,SSM_UPNP_DevicePropertyType_ClientFilters},
    {UPNP_DEVICE_PROPERTY_AGGREGATE_INVALID_HIGH,SSM_UPNP_DevicePropertyType_LastValue}
};

#if (defined (ENABLE_MEDIA_GATEWAY) || defined (ENABLE_MEDIA_GATEWAY_CLIENT) || ENABLE_NAVIGATOR_SERVICES)

ULONG f_listener_handle = UPNPMGR_INVALID_HANDLE;
static BOOLEAN upnpStartFlag = FALSE;
static ULONG f_discovery_handle = UPNPMGR_INVALID_HANDLE;

static BOOLEAN UPNPMgr_GetIPAcquireStatus(void);
static BOOLEAN UPNPMgr_GetUPnPStartStatus(void);
static void UPNPMgr_UpdateUPnPStatus(BOOLEAN upnp_flag);
static void UPNPMgr_RegisterForUPnPUpdates(void);
static void UPNPMgr_UpdateControlPointServices(void);
void UPNPMgr_UPnPUpdatesCallback(SSM_UPNP_ListenerHdl listener_handle, SSM_UPNP_STATUS upnp_status, SSM_UPNP_UserTag user_tag);
static void UPNPMgr_ExecuteCachedDiscoveryUpdateEvent(void);
#endif
#ifdef  ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
extern BOOLEAN IsCoexistenceEnabled(void);
#endif


#if ENABLE_NAVIGATOR_SERVICES
typedef struct _upnp_cp_operation_pl
{
    UPNP_CP_OPERATION_EVENT_MSG_PL *msg_payload;
} UPNP_CP_OPERATION_EVENT_PL;

/*CQ01461482*/
#define UPNP_MGR_MAX_BG_DISCOVERY_SESSIONS      (2)
static UPNP_CP_BG_DISCOVERY_INFO f_bg_discovery_session[UPNP_MGR_MAX_BG_DISCOVERY_SESSIONS];
static UpnpMgrStatusCallBackFn f_upnp_to_app_callback_fn = NULL;
static void NotifyUpnpMGRStatusToClient(void);
static STATUS UPNPMgr_DisableControlPointServices(void);
static ULONG UPNPMgr_GetDiscoverySessionID(void);
static STATUS UPNPMgr_ExecuteDiscoveryStart(PARAMBAG_PARAMETER_BAG config_pbag, ULONG * p_session_id);
static STATUS UPNPMgr_ExecuteDiscoveryStop(ULONG session_id);
static void UPNPMgr_LogOnError(BYTE * p_func_name, STATUS ret_status);
static STATUS UPNPMgr_FuncArgumentSanity(UPNP_CLIENT_OPR_HDLR * p_opr_hdlr);
static STATUS UPNPMgr_OprDataTypeSanity(UPNP_CP_OPERATION * p_opr_data);
static STATUS UPNPMgr_OprCmdParamSanity(UPNP_CLIENT_OPR_HDLR * p_opr_hdlr);
static void UPNPMgr_DestroyDiscoveryConfigParams(PARAMBAG_PARAMETER_BAG config_pbag);
static void UPNPMgr_DestroyEventMsgData(UPNP_CP_OPERATION_EVENT_MSG_PL * p_payload);
static void UPNPMgr_DestroyEventMsgPayload(UPNP_CP_OPERATION_EVENT_MSG_PL * p_payload);
static void UPNPMgr_SetDiscoverySessionID(ULONG session_id);
static void UPNPMgr_AddBgDiscoveryEventInfo(ULONG session_id, PARAMBAG_PARAMETER_BAG config_pbag);
static void UPNPMgr_RemoveBgDiscoveryPBag(PARAMBAG_PARAMETER_BAG config_pbag);
static void UPNPMgr_RemoveBgDiscoveryEventInfo(ULONG session_id);
static STATUS UPNPMgr_StartDiscoveryOperation(UPNP_CP_OPERATION_EVENT_MSG_PL * p_payload);
static BOOLEAN UPNPMgr_IsDeviceDiscoveryInProgress(UPNP_CP_OPERATION_EVENT_MSG_PL * p_payload);
static STATUS UPNPMgr_StopDiscoveryOperation(UPNP_CP_OPERATION_EVENT_MSG_PL * p_payload);
#ifdef ENABLE_BG_UPNP_OPERATION
static UPNP_CP_BG_DISCOVERY_INFO * UPNPMgr_GetBgSessionInfoByHandle(ULONG session_id);
static void UPNPMgr_ExecuteCachedDiscoveryEvent(void);
static void UPNPMgr_FlushBgDiscoveryEvent(void);
#endif
STATUS UPNPMgr_ControlUpnpCPOperation(UPNP_CP_OPERATION_EVENT_PL *payload);
STATUS UPNPMgr_PostEventToWorkerTask(void * p_payload, UBYTE payload_size, ULONG event_id);
STATUS UPNPMgr_ArgParamsSanity(UPNP_CLIENT_OPR_HDLR * p_opr_hdlr);
STATUS UPNPMgr_PrepareEventMsgPayload(UPNP_CLIENT_OPR_HDLR * p_opr_hdlr);
STATUS UPNPMgr_PostEventMsg(UPNP_CLIENT_OPR_HDLR * p_opr_hdlr);
STATUS UPNPMgr_DiscoveryStartEvHdlr(UPNP_CP_OPERATION_EVENT_MSG_PL * p_payload);
STATUS UPNPMgr_DiscoveryStopEvHdlr(UPNP_CP_OPERATION_EVENT_MSG_PL * p_payload);
#ifdef MRDVR_SRS_CLIENT
STATUS UPNPMgr_SetBookingServerHdlr(UPNP_CP_OPERATION_EVENT_MSG_PL * p_payload);
#endif /* MRDVR_SRS_CLIENT */
STATUS UPNPMgr_SetDiscoverySearchType(PARAMBAG_PARAMETER_BAG config_pbag, UPNP_CP_OPERATION_DATA * p_opr_data);
STATUS UPNPMgr_SetHostDeviceType(PARAMBAG_PARAMETER_BAG config_pbag, UPNP_CP_OPERATION_DATA * p_opr_data);
STATUS UPNPMgr_SetDiscoverySearchTimeout(PARAMBAG_PARAMETER_BAG config_pbag, UPNP_CP_OPERATION_DATA * p_opr_data);
STATUS UPNPMgr_SetDeviceFilter(PARAMBAG_PARAMETER_BAG config_pbag, UPNP_CP_OPERATION_DATA * p_opr_data);
STATUS UPNPMgr_DiscoveryStartParamSanity(UPNP_CP_OPERATION * p_opr_data);
#ifdef MRDVR_SRS_CLIENT
STATUS UPNPMgr_SetBookingServerParamSanity(UPNP_CP_OPERATION * p_opr_data);
#endif /* MRDVR_SRS_CLIENT */
STATUS UPNPMgr_DummyOprSanity(UPNP_CP_OPERATION * p_opr_data);
BOOLEAN UPNPMgr_IsOprDataConfigured(UPNP_CP_OPERATION * p_appl_opr);
STATUS UPNPMgr_FrameStartDiscoveryMsg(UPNP_CLIENT_OPR_HDLR * p_opr_hdlr);
STATUS UPNPMgr_FrameStopDiscoveryMsg(UPNP_CLIENT_OPR_HDLR * p_opr_hdlr);
#ifdef MRDVR_SRS_CLIENT
STATUS UPNPMgr_FrameSetBookingServerMsg(UPNP_CLIENT_OPR_HDLR * p_opr_hdlr);
#endif /* MRDVR_SRS_CLIENT */
void UPNPMgr_DestroyStartDiscoveryMsg(UPNP_CP_OPERATION_MSG_DATA * msg_data);
#ifdef MRDVR_SRS_CLIENT
void UPNPMgr_DestroySetBookingServerMsg(UPNP_CP_OPERATION_MSG_DATA * msg_data);
#endif /* MRDVR_SRS_CLIENT */
ULONG UPNPMgr_GetDiscoverySessionIDFromPayload(UPNP_CP_OPERATION_EVENT_MSG_PL * p_payload);
STATUS UPNPMgr_SetDiscoveryConfigParams(PARAMBAG_PARAMETER_BAG * p_pbag, UPNP_CP_OPERATION* p_payload);
PARAMBAG_PARAMETER_BAG UPNPMgr_GetBgPBagIDFromSessionID(ULONG session_id);
PARAMBAG_PARAMETER_BAG UPNPMgr_GetBgDiscoveryPBagCopy(PARAMBAG_PARAMETER_BAG config_pbag);

typedef STATUS (*UPNPMgr_FrameEventMsg)(UPNP_CLIENT_OPR_HDLR * p_opr_hdlr);
typedef STATUS (*UPNPMgr_UpnpCPOprHdlr)(UPNP_CLIENT_OPR_HDLR * p_opr_hdlr);
typedef STATUS (*UPNPMgr_CPOprEventHdlr)(UPNP_CP_OPERATION_EVENT_MSG_PL * p_payload);
typedef STATUS (*UPNPMgr_SetDiscoveryParams)(PARAMBAG_PARAMETER_BAG config_pbag, UPNP_CP_OPERATION_DATA * p_opr_data);
typedef STATUS (*UPNPMgr_OprCmdParamValidator)(UPNP_CP_OPERATION * p_opr_data);
typedef void (*UPNPMgr_DestroyEventMsgHdlr)(UPNP_CP_OPERATION_MSG_DATA * msg_data);

static UPNPMgr_DestroyEventMsgHdlr UPNPMgr_FP_DestroyEventMsgData[UPNP_CP_CMD_MAX] =
        {
            UPNPMgr_DestroyStartDiscoveryMsg,
            NULL,
#ifdef MRDVR_SRS_CLIENT
            UPNPMgr_DestroySetBookingServerMsg,
#endif /* MRDVR_SRS_CLIENT */
            NULL
        };
static UPNPMgr_FrameEventMsg UPNPMgr_FP_FrameEventMsg[UPNP_CP_CMD_MAX] =
        {
            UPNPMgr_FrameStartDiscoveryMsg,
            UPNPMgr_FrameStopDiscoveryMsg,
#ifdef MRDVR_SRS_CLIENT
            UPNPMgr_FrameSetBookingServerMsg,
#endif /* MRDVR_SRS_CLIENT */
            NULL
        };
static UPNPMgr_OprCmdParamValidator UPNPMgr_FP_OprCmdParamValidator[UPNP_CP_CMD_MAX] =
        {
            UPNPMgr_DiscoveryStartParamSanity,
            UPNPMgr_DummyOprSanity,
#ifdef MRDVR_SRS_CLIENT
            UPNPMgr_SetBookingServerParamSanity,
#endif /* MRDVR_SRS_CLIENT */
            NULL
        };

static UPNPMgr_SetDiscoveryParams UPNPMgr_FP_SetConfigParamsHdlr[UPNP_CP_OPR_DATA_MAX] =
        {
            UPNPMgr_SetHostDeviceType,
            UPNPMgr_SetDiscoverySearchType,
            UPNPMgr_SetDiscoverySearchTimeout,
            UPNPMgr_SetDeviceFilter
        };

static UPNPMgr_CPOprEventHdlr UPNPMgr_FP_CPOprEventHdlr[UPNP_CP_CMD_MAX] =
        {
            UPNPMgr_DiscoveryStartEvHdlr,
            UPNPMgr_DiscoveryStopEvHdlr,
#ifdef MRDVR_SRS_CLIENT
            UPNPMgr_SetBookingServerHdlr,
#endif
            NULL
        };

static UPNPMgr_UpnpCPOprHdlr UPNPMgr_FP_UpnpCPOprHdlr[] =
        {
            UPNPMgr_ArgParamsSanity,
            UPNPMgr_PrepareEventMsgPayload,
            UPNPMgr_PostEventMsg,
            NULL
        };

#ifdef MRDVR_SRS_CLIENT
typedef struct _upnp_mgr_booking_server_details_
{
    /*Indicated whether the server details are set from the discovery session*/
    BOOLEAN server_details_set;

    /*Info of the selected booking server*/
    UPNP_CLIENT_BOOKING_SERVER_INFO server_info;
}UPNP_MGR_BOOKING_SERVER_DETAILS;

static UPNP_MGR_BOOKING_SERVER_DETAILS f_srs_booking_server = {0};
static NAV_PARTIAL_DEVICE_INFO f_srs_partial_dev_info = {0};

static void UPNPMgr_DecideSRSBookingServer(UPNP_CLIENT_NAVIGATOR_DISC_CB *disc_pld);
#endif /* MRDVR_SRS_CLIENT */

BOOLEAN upnpMgrDiscoveryReqInProgress = FALSE;
BOOLEAN upnpMgrUpdateDiscoveryPending = FALSE;
BOOLEAN upnpMgrUpdateDiscoveryReqInProgress = FALSE;
#endif

/******************************************************************************
 * Function: UPNPMgr_EnableAllServices
 ******************************************************************************/
 /*!
 *
 * \brief    This function enables all the UPNP services that are running such as
 *           CDS, SRS, RUI ,AVT, RCS and CM
 * \param[in]  - None
 *
 * \return     OK - Success
 *             NOT_OK - Failure
 ******************************************************************************/

static STATUS UPNPMgr_EnableAllServices(void)
{
    STATUS status = OK;
#if (defined (ENABLE_UPNP_MEDIASERVER) || (defined ENABLE_UPNP_MEDIARENDERER))
    UPNP_SERVICES service_flag = UPNP_SERVICES_ALL_SERVICES;
#endif /* ENABLE_UPNP_MEDIASERVER || ENABLE_UPNP_MEDIARENDERER */

#ifdef ENABLE_UPNP_MEDIASERVER
    if (UMS_DM_ControlService(service_flag, TRUE) != OK)
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                  "UPNPMgr_EnableAllServices",
                  "UMS_DM_ControlService failed !!!"));

        status = NOT_OK;
    }
#endif /* ENABLE_UPNP_MEDIASERVER */

#ifdef ENABLE_REMOTE_UI_SERVICE
    if (RUM_API_StartService() != RUM_API_STATUS_OK)
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                  "UPNPMgr_EnableAllServices",
                  "RUM_API_StartService failed !!!"));
        status = NOT_OK;
    }
#endif /* ENABLE_REMOTE_UI_SERVICE */

#ifdef ENABLE_VWS_SUPPORT
if (VWSD_API_StartService() != VWSD_API_STATUS_OK)
{
    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
              "UPNPMgr_EnableAllServices",
              "VWSD_API_StartService failed !!!"));
    status = NOT_OK;
}
#endif /* ENABLE_VWS_SUPPORT */

#ifdef ENABLE_DIAL_SERVER
    if (DIAL_StartService() != SYSTEM_STATUS_OK)
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "UPNPMgr_EnableAllServices",
                "Dial service failed to start !!!"));

        status = NOT_OK;
    }
#endif /* ENABLE_DIAL_SERVER */

#ifdef ENABLE_UPNP_MEDIARENDERER
    if(UMR_ControlServices(service_flag, TRUE) != SYSTEM_STATUS_OK)
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                  "UPNPMgr_EnableAllServices",
                  "UMR_ControlServices failed !!!"));

        status = NOT_OK;
    }
#endif /* ENABLE_UPNP_MEDIARENDERER */

#ifdef ENABLE_MEDIA_GATEWAY
    if (HNSM_ControlServices(TRUE) != OK)
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "UPNPMgr_EnableAllServices",
                "Media Gateway start services failed !!!"));

        status = NOT_OK;
    }
#endif /* ENABLE_MEDIA_GATEWAY */


    return status;
}

/******************************************************************************
 * Function: UPNPMgr_DisableAllServices
 ******************************************************************************/
 /*!
 *
 * \brief    This function disables all the UPNP services that are running such as
 *           CDS, SRS, RUI ,AVT, RCS and CM
 * \param[in]  - None
 *
 * \return     OK - Success
 *             NOT_OK - Failure
 ******************************************************************************/
static STATUS UPNPMgr_DisableAllServices(void)
{
    STATUS status = OK;
#if (defined (ENABLE_UPNP_MEDIASERVER) || (defined ENABLE_UPNP_MEDIARENDERER))
    UPNP_SERVICES service_flag = UPNP_SERVICES_ALL_SERVICES;
#endif /* ENABLE_UPNP_MEDIASERVER || ENABLE_UPNP_MEDIARENDERER */

#ifdef ENABLE_UPNP_MEDIASERVER
    if (UMS_DM_ControlService(service_flag, FALSE) != OK)
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                  "UPNPMgr_DisableAllServices",
                  "UMS_DM_ControlService failed !!!"));
        status = NOT_OK;
    }
#endif /* ENABLE_UPNP_MEDIARENDERER */

#ifdef ENABLE_REMOTE_UI_SERVICE
    if(RUM_API_StopService() != RUM_API_STATUS_OK)
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                  "UPNPMgr_DisableAllServices",
                  "RUM_API_StopService failed !!!"));
        status = NOT_OK;
    }
#endif /* ENABLE_REMOTE_UI_SERVICE */

#ifdef ENABLE_VWS_SUPPORT

if(VWSD_API_StopService() != VWSD_API_STATUS_OK)
{
    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
              "UPNPMgr_DisableAllServices",
              "VWSD_API_StopService failed !!!"));
    status = NOT_OK;
}
#endif /* ENABLE_VWS_SUPPORT */

#ifdef ENABLE_DIAL_SERVER
    if (DIAL_StopService()!= SYSTEM_STATUS_OK)
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "UPNPMgr_DisableAllServices",
                "Dial service failed to stop !!!"));

        status = NOT_OK;
    }
#endif /* ENABLE_DIAL_SERVER */

#ifdef ENABLE_UPNP_MEDIARENDERER
    if(UMR_ControlServices(service_flag, FALSE) != SYSTEM_STATUS_OK)
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                  "UPNPMgr_DisableAllServices",
                  "UMR_ControlServices failed !!!"));

        status = NOT_OK;
    }
#endif /* ENABLE_UPNP_MEDIARENDERER */

#ifdef ENABLE_MEDIA_GATEWAY
    if (HNSM_ControlServices(FALSE) != OK)
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "UPNPMgr_DisableAllServices",
                "Media Gateway stop services failed !!!"));

        status = NOT_OK;
    }
#endif /* ENABLE_MEDIA_GATEWAY */

    return status;
}

/******************************************************************************
 * Function: UPNPMgrControlUpnpService
 ******************************************************************************/
 /*!
 *
 * \brief     This interface is used to control the UPNP services that are currently running in the box.
 *            A serice can be either enabled or disabled when required.
 * \param[in]  UPNP_SERVICES enUPnPService - The UPNP service that has to be enabled/disabled
 *                                           This parameter can be OR'ed with multiple bits to perform the
 *                                           requested action on multiple services
 *             BOOLEAN enable_disable_flag - TRUE to enable the services requested in enUPnPService
 *                                           FALSE to disable the services requested in enUPnPService
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Invalid Parameter passed
 *             NOT_OK - Failure
 ******************************************************************************/
static STATUS UPNPMgrControlUpnpService(UPNP_SERVICES UPnPService, BOOLEAN enable_disable_flag)
{
    STATUS status = OK;

    CORE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UPNPMgrControlUpnpService",
              "UPnPService = %u enable_disable_flag = %u ",UPnPService, enable_disable_flag));

    if (UPnPService == UPNP_SERVICES_ALL_SERVICES)
    {
        if (enable_disable_flag == TRUE)
        {
            status = UPNPMgr_EnableAllServices();
        }
        else
        {
            status = UPNPMgr_DisableAllServices();
        }
    }
    else
    {
#ifdef ENABLE_UPNP_MEDIASERVER
        if (((ULONG)UPnPService & MEDIA_SERVER_SERVICE_MASK) != 0)
        {
            if (UMS_DM_ControlService(UPnPService , enable_disable_flag) != OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "UPNPMgrControlUpnpService",
                          "UMS_DM_ControlService failed !!!"));
                status = NOT_OK;

            }
        }
#endif /* ENABLE_UPNP_MEDIASERVER */

#ifdef ENABLE_REMOTE_UI_SERVICE
        if (((ULONG)UPnPService & REMOTE_UI_SERVICE_MASK) != 0)
        {
            if (enable_disable_flag == TRUE)
            {
                if(RUM_API_StartService() != RUM_API_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                              "UPNPMgrControlUpnpService",
                              "RUM_API_StartService failed !!!"));
                    status = NOT_OK;
                }
            }
            else
            {
                if(RUM_API_StopService() != RUM_API_STATUS_OK)
                {
                    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                              "UPNPMgrControlUpnpService",
                              "RUM_API_StopService failed !!!"));
                    status = NOT_OK;
                }
            }
        }

#endif /* ENABLE_REMOTE_UI_SERVICE */

#ifdef ENABLE_VWS_SUPPORT

    if (((ULONG)UPnPService & VSOAPI_SERVICE_MASK) != 0)
    {
        if (enable_disable_flag == TRUE)
        {

            if(VWSD_API_StartService() != VWSD_API_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "UPNPMgrControlUpnpService",
                          "VWSD_API_StartService failed !!!"));
                status = NOT_OK;
            }
        }
        else
        {

            if(VWSD_API_StopService() != VWSD_API_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "UPNPMgrControlUpnpService",
                          "VWSD_API_StopService failed !!!"));
                status = NOT_OK;
            }
        }
    }

#endif /* ENABLE_VWS_SUPPORT */

#ifdef ENABLE_DIAL_SERVER
    if (((ULONG)UPnPService & DIAL_DEVICE_MASK) != 0)
    {
        if (enable_disable_flag == TRUE)
        {
            if (DIAL_StartService() != SYSTEM_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UPNPMgrControlUpnpService",
                        "Dial service failed to start !!!"));

                status = NOT_OK;
            }
        }
        else
        {
            if (DIAL_StopService() != SYSTEM_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UPNPMgrControlUpnpService",
                        "Dial service failed to stop !!!"));

                status = NOT_OK;
            }
        }
    }
#endif /* ENABLE_DIAL_SERVER */

#ifdef ENABLE_UPNP_MEDIARENDERER
        if (((ULONG)UPnPService & MEDIA_RENDERER_SERVICE_MASK) != 0)
        {
            if(UMR_ControlServices(UPnPService, enable_disable_flag) != SYSTEM_STATUS_OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UPNPMgrControlUpnpService",
                        "UMR_ControlServices failed !!!"));

                status = NOT_OK;
            }
        }
#endif /* ENABLE_UPNP_MEDIARENDERER */

#ifdef ENABLE_MEDIA_GATEWAY
        if (((ULONG)UPnPService & MEDIA_GATEWAY_SERVICE_MASK) != 0)
        {
            if (HNSM_ControlServices(enable_disable_flag) != OK)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UPNPMgrControlUpnpService",
                        "Media Gateway services failed !!!"));

                status = NOT_OK;
            }
        }
#endif /* ENABLE_MEDIA_GATEWAY */
    }

    CORE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UPNPMgrControlUpnpService",
              "return status %u",status));

    return status;
}

/******************************************************************************
 * Function: UpnpMgrSetIpAddressToSSM
 ******************************************************************************/
/*!
 *
 * \brief      Sets the box IP address with SSM
 *
 * \param[in]  None
 *
 *
 * \return     OK  - If successfully disable UPNP stack
 *             NOT_OK - On failure
 ******************************************************************************/
static STATUS UpnpMgrSetIpAddressToSSM(void)
{
    char ipAddressString[20] = {0}; /* IPv4 address only supported */
    STATUS status = OK;

    status = UPNP_MGR_GetIPv4AddressAsString(ipAddressString);/*CQ 1274944 */

    if(status == OK)
    {
        if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_SetNetworkAddress(ipAddressString)))
        {
             CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UpnpMgrSetIpAddressToSSM",
                       "Failed to set IP addr using SSM_UPNP_SetNetworkAddress!!!!!!. "));
             status = NOT_OK;
        }
    }

    return status;
}

/******************************************************************************
 * Function: UpnpMgrSetPreferedIfaceNameToSSM
 ******************************************************************************/
/*!
 *
 * \brief      Sets the box Interface name and size with SSM
 *
 * \param[in]  None
 *
 *
 * ******************************************************************************/
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
static void UpnpMgrSetPreferedIfaceNameToSSM(void)
{
    char interfaceName[16] = {'\0'}; /* Buffer for Preferred Interface name */
    size_t interfaceNameSize=0;
    interfaceNameSize = sizeof(interfaceName);
    if(IsCoexistenceEnabled() == TRUE)
    {
        strcpy(interfaceName, PREFERRED_INTERFACE_UPNP_TRAFFIC);
        if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_SetPreferedInterfaceName(interfaceName, interfaceNameSize)))
        {
            CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"UpnpMgrSetPreferedIfaceNameToSSM",
                       "Failed to set the interface name using SSM_UPNP_SetPreferedInterfaceName!!!!!!. "));
        }
    }
}
#endif
/******************************************************************************
 * Function: UpnpMgrEnableUPNP
 ******************************************************************************/
/*!
 *
 * \brief      Enables the UPNP stack by calling the SSM interfaces
 *
 * \param[in]  None
 *
 *
 * \return     OK  - If successfully enable UPNP stack
 *             NOT_OK - On failure
 ******************************************************************************/
static STATUS UpnpMgrEnableUPNP(void)
{
    STATUS status = NOT_OK;

    if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_Start()))
    {
        CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"UpnpMgrEnableUPNP",
                  "Unable to start SSM_UPNP_Start()!!!!. "));
    }
    else if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_Enable()))
    {
        CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"UpnpMgrEnableUPNP",
                 "Unable to start SSM_UPNP_Enable()!!!!. "));
    }
    else
    {
        status = OK;
    }
    return status;
}

/******************************************************************************
 * Function: UpnpMgrDisableUPNP
 ******************************************************************************/
/*!
 *
 * \brief      Disables the UPNP stack by calling the SSM interfaces
 *
 * \param[in]  None
 *
 *
 * \return     OK  - If successfully disable UPNP stack
 *             NOT_OK - On failure
 ******************************************************************************/

static STATUS UpnpMgrDisableUPNP(void)
{
    STATUS status = NOT_OK;

    if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_Disable()))
    {
        CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"UpnpMgrDisableUPNP",
                  "Unable to Disable SSM_UPNP !!!!. "));
    }
    else if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_Stop()))
    {
        CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"UpnpMgrDisableUPNP",
                  "Unable to stop SSM_UPNP!!!!. "));
    }
    else
    {
        status = OK;
    }

    return status;
}
/******************************************************************************
 * Function: UpnpMgrAdvertiseUPNP
 ******************************************************************************/
/*!
 *
 * \brief      Advertise  by calling the SSM interfaces
 *
 * \param[in]  None
 *
 *
 * \return     OK  - If successfully enable UPNP stack
 *             NOT_OK - On failure
 ******************************************************************************/
static STATUS UpnpMgrAdvertiseUPNP(void)
{
    STATUS status = NOT_OK;

    if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_Advertise()))
    {
        CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"UpnpMgrAdvertiseUPNP",
                  "Unable to Advertise SSM_UPNP_Advertise()!!!!. "));
    }
    else
    {
        status = OK;
    }
    return status;
}
/******************************************************************************
 *  Function Name : UPNP_MGR_Init
 *****************************************************************************/
 /*!
 *  \brief        : create task and queues and all other necessary support
 *
 *  \param[in]    : void
 *
 *  \return       : OK/ NOT_OK.
 *
 *****************************************************************************/
STATUS UPNP_MGR_Init(void)
{
    STATUS ret_status = OK;
    pthread_t   threadid;
    ret_status = OSTaskCreate(UPNPMgrManagerTask, (pthread_t *)&threadid,UPNP_MGR_PRIORITY,NULL,TaskUPNPMgrStack, UPNP_MGR_STACK_SIZE);
    if (ret_status != OK)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_Init", "OSTaskCreate UPNPMgrManagerTask fails"));
    }
    else
    {

        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_Init", "OSaskCreate UPNPMgrManagerTask done"));
        upnpMgrState = UPNP_MGR_STATE_INIT;
        /*Post message to UPNP_MGR_QUEUE*/
        ret_status = OSQEasyPost(NULL,
                       0,
                       UPNP_MGR_EV_QUEUE,
                       OSGetTaskID(),
                       UPNP_MGR_TASK,
                       (ULONG)UPNP_MGR_EV_INIT);
        if (ret_status != OK)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_Init", "OSEasyPost UPNP_MGR_EV_INIT Fails"));
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_Init", "OSEasy post UPNP_MGR_EV_INIT done"));
        }
    }
    return ret_status;
}


/******************************************************************************
 *  Function Name : UPNPMgrManagerTask
 *****************************************************************************/
 /*!
 *  \brief        : task function for UPNP Manager.
 *
 *  \param[in]    : pData (for future use)
 *
 *  \return       :
 *
 *****************************************************************************/

void UPNPMgrManagerTask(void *pdata)
{
    OSMsg *msg;
    UBYTE err;
    ULONG task_event;
    void *payload;
    STATUS ret_status = NOT_OK;
    UPNP_MGR_TASK_SYNC_PL ret_pl;

    pdata = pdata; /*to remove Lint warning 715*/

    /* CQ 1288593 : We need to pend on task sync sem before we can run */
    OSSemPend(task_sync_sem, 0, &err);
    OSSemPost(task_sync_sem);

    for (;;)
    {
        msg = OSQPend(UPNP_MGR_EV_QUEUE, 0, &err);
        if(msg != NULL)
        {
            task_event = msg->msg_ev;
            payload = msg->msg_pl;
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNPMgrManagerTask", "UPNPMgrManagerTask State 0x%x ev 0x%x",upnpMgrState,task_event));
            switch(upnpMgrState)
            {
                case UPNP_MGR_STATE_INIT:
                    ret_status = UPNP_MGR_InitStateHandler(task_event, payload);
                    if (ret_status != OK)
                    {
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNPMgrManagerTask", "UPNP_MGR_InitStateHandler Failsfor ev 0x%x",task_event));
                    }
                    break;
                case UPNP_MGR_STATE_STOPPED:
                    ret_status = UPNP_MGR_StopStateHandler(task_event, payload);
                    if (ret_status != OK)
                    {
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNPMgrManagerTask", "UPNP_MGR_StopStateHandler Fails for ev 0x%x",task_event));
                    }
                    break;
                case UPNP_MGR_STATE_RUNNING: /* CQ 1148736 */
                    ret_status = UPNP_MGR_RunningStateHandler(task_event, payload);
                    if (ret_status != OK)
                    {
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNPMgrManagerTask", "UPNP_MGR_RunningStateHandler Fails for ev 0x%x",task_event));
                    }
                    break;
                default:
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNPMgrManagerTask", "Invalid State"));
                    break;
            }

            /* CQ 1257882 */
            if(msg->mailbox)
            {
                ret_pl.status = ret_status;
                OSSyncResponse(&ret_pl, sizeof(ret_pl),msg->mailbox,
                               UPNP_MGR_TASK, 0,
                               (ULONG)UPNP_MGR_EV_SYNC_RETURN,msg->mb_count);
            }

            OSFreeMsgBuffer(msg);
        }
    }

}


/******************************************************************************
 *  Function Name : UpnpMgrNetworkCB
 *****************************************************************************/
 /*!
 *  \brief        : Callback invoked from network utils to inform of network status change.We will
 *            post message to UPNP_MGR context to process this.
 *  \param[in]    : interface_type - "eth0": for now
 *              new_status - network status as defi ned in netutils.h
 *
 *  \return       :
 *
 *****************************************************************************/

STATUS UpnpMgrNetworkCB(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS new_status)
{
    STATUS ret_status = OK;
    UPNP_MGR_EVENT ip_event = UPNP_MGR_EV_UNDEF;
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpnpMgrNetworkCB", "new status 0x%x",new_status));
    interface_type = interface_type; /*pclint*/

/* In FTI Handling INVALID mode Scenario,
   So that if invalid mode is encountered Network status change will not be posted to UPNP_MGR
   This will not affect other projects as checks are part of EWC switch */
#ifdef  ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    if(GetInstallationMode() == INVALID_MODE)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpnpMgrNetworkCB", "Invalid Mode Check"));
        return OK;
    }
#endif
    switch(new_status)
    {
        case NU_IP_EV_IPADDR_NEW_IP:
            ip_event = UPNP_MGR_EV_IPADDR_NEW_IP;
            break;

        case NU_IP_EV_CARRIER_LOST:
            ip_event = UPNP_MGR_EV_CARRIER_LOSS;
            break;

        case NU_IP_EV_IPADDR_NEW_STATIC_IP:
            ip_event = UPNP_MGR_EV_IPADDR_NEW_STATIC_IP;
            break;

#if 0
        case NU_IP_EV_IPADDR_ACQUISITION_IN_PROGRESS:
            ip_event = UPNP_MGR_EV_IP_ACQ_IN_PROGRESS;
            break;
#endif
        case NU_IP_EV_SUB_CARRIER_DETECTED:
            ip_event = UPNP_MGR_EV_SUB_INTERFACE_DETECTED;
            break;
        default:
            /*do nothing*/
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpnpMgrNetworkCB", "IP Status 0x%x is not handled.",new_status));
            break;

    }
    if (ip_event != UPNP_MGR_EV_UNDEF)
    {
        ret_status = OSQEasyPost(NULL,
                           0,
                           UPNP_MGR_EV_QUEUE,
                           OSGetTaskID(),
                           UPNP_MGR_TASK,
                           (ULONG)ip_event);
        if (ret_status != OK)
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpnpMgrNetworkCB", "OSQEasyPost  ev 0x%x fails",ip_event));
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UpnpMgrNetworkCB", "OSQEasyPost  ev 0x%x succeeds",ip_event));
        }
    }
    return ret_status;

}
/******************************************************************************
 *  Function Name : UPNP_MGR_InitStateHandler
 *****************************************************************************/
 /*!
 *  \brief        : UPNP_MGR_InitStateHandler handles events in INIT state
 *
 *  \param[in]    : task_ev- event to handle
 *              payload - payload for event if any
 *
 *  \return       :
 *
 *****************************************************************************/

STATUS UPNP_MGR_InitStateHandler(ULONG task_ev, void * payload)
{
    STATUS ret_status = NOT_OK;
    ULONG cb_handle = 0;
    payload = payload; /*pclint*/
    switch(task_ev)
    {
        case UPNP_MGR_EV_INIT:
            ret_status = UPNP_MGR_InitUPNPComponents();
            if (ret_status != OK)
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_InitStateHandler", "UPNP_MGR_InitUPNPComponents fails"));
            }
            else
            {
#ifdef  ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
                ret_status = NUGetIPInterfaceStatus(NU_IF_TYPE_WLAN_0, (NU_IP_STATUS_CB)UpnpMgrNetworkCB, &cb_handle);
                ret_status |= NUSetPreferenceForIPStatusNotification(cb_handle);  /*receive IP status ntfns only for Wifi interface (Viasat Requirement)if co-existence enabled. See NotifyStatusCbImpl() */
#else
                ret_status = NUGetIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0, (NU_IP_STATUS_CB)UpnpMgrNetworkCB, &cb_handle);
#endif
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_InitStateHandler","Success handling EV. Change state to STOPPED!!!!. "));
                upnpMgrState = UPNP_MGR_STATE_STOPPED;
            }
            break;
        default:
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_InitStateHandler", "Event 0x%x not handled for state UPNP_MGR_STATE_INIT",task_ev));
            break;
    }
    return ret_status;
}

/******************************************************************************
 *  Function Name : UPNP_MGR_RunningStateHandler
 *****************************************************************************/
 /*!
 *  \brief        : UPNP_MGR_RunningStateHandler handles events in RUNNING state
 *
 *  \param[in]    : task_ev- event to handle
 *              payload - payload for event if any
 *
 *  \return       :
 *
 *****************************************************************************/
STATUS UPNP_MGR_RunningStateHandler(ULONG task_ev, void * payload)
{
    STATUS ret_status = NOT_OK;
    PL_CONTROL_UPNP_SERVICE *control_payload = NULL;
#if ENABLE_NAVIGATOR_SERVICES   /*CQ01461482*/
    UPNP_CP_OPERATION_EVENT_PL *p_opr_payload = NULL;
    PARAMBAG_PARAMETER_BAG temp_param_bag = PARAMBAG_INVALID_HANDLE;
    ULONG session_id = UPNPMGR_INVALID_HANDLE;
#endif
    payload = payload; /*pclint*/

    switch(task_ev)
    {
        case UPNP_MGR_EV_CARRIER_LOSS:
            {
#if ENABLE_NAVIGATOR_SERVICES   /*CQ01461482*/
                if(OK != UPNPMgr_DisableControlPointServices())
                {
                    CORE_DBG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                             "UPNP_MGR_RunningStateHandler",
                             "Failed to disable ControlPoint services!!!!. "));
                }
#endif

#ifdef ENABLE_DIAL_SERVER
                (void)DIAL_SERVER_Stop();
#endif
                ret_status =UpnpMgrDisableUPNP();

                if(ret_status == OK)
                {
                    upnpMgrState = UPNP_MGR_STATE_STOPPED;
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_RunningStateHandler","Success handling EV. Change state to stopped!!!!. "));
#if (defined (ENABLE_MEDIA_GATEWAY) || defined (ENABLE_MEDIA_GATEWAY_CLIENT) || ENABLE_NAVIGATOR_SERVICES)
                    UPNPMgr_UpdateControlPointServices();
#endif
                }
            }
            break;

#if 0
        case UPNP_MGR_EV_IP_ACQ_IN_PROGRESS:
            {
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                     "UPNP_MGR_RunningStateHandler",
                     "UPNP_MGR_EV_IP_ACQ_IN_PROGRESS"));
                /* In case of IP acq in progress we may have to disable UPNP. Before to that need to
                                    set filter options so that once IP is aquired we can get the param bag back*/
#if ENABLE_NAVIGATOR_SERVICES   /*CQ01461482*/
                session_id = UPNPMgr_GetDiscoverySessionID();

                if (UPNPMGR_INVALID_HANDLE != session_id)
                {
                    /* Going to disable the discovery session, hence take a backup before proceeding with so. */
                    temp_param_bag = UPNPMgr_GetBgDiscoveryPBagCopy(
                                        UPNPMgr_GetBgPBagIDFromSessionID(session_id)
                                            );
                }

                if(OK != UPNPMgr_DisableControlPointServices())
                {
                    CORE_DBG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                             "UPNP_MGR_RunningStateHandler",
                             "Failed to disable ControlPoint services!!!!. "));
                }
#endif
                ret_status = UpnpMgrDisableUPNP();

                if(ret_status == OK)
                {
                    upnpMgrState = UPNP_MGR_STATE_STOPPED;
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_RunningStateHandler","Success handling EV. Change state to stopped!!!!. "));
#if  (defined (ENABLE_MEDIA_GATEWAY) || defined (ENABLE_MEDIA_GATEWAY_CLIENT) || ENABLE_NAVIGATOR_SERVICES)
                    UPNPMgr_UpdateControlPointServices();
#endif

#if ENABLE_NAVIGATOR_SERVICES
                    if (UPNPMGR_INVALID_HANDLE != session_id)
                    {
                        /* Control points are disabled and hence add the discovery info again. */
                        UPNPMgr_AddBgDiscoveryEventInfo(UPNPMGR_DEFAULT_HANDLE, temp_param_bag);

                        /* Remove the temporary param bag. */
                        UPNPMgr_RemoveBgDiscoveryPBag(temp_param_bag);
                        UPNPMgr_SetDiscoverySessionID(UPNPMGR_DEFAULT_HANDLE);
                    }
#endif
                }
            }
            break;
#endif

        case UPNP_MGR_EV_IPADDR_NEW_IP: /* CQ 1478572 */
        case UPNP_MGR_EV_IPADDR_NEW_STATIC_IP:
            {
#if ENABLE_NAVIGATOR_SERVICES
                /* Already discovery is started and running and the STB IP has changed
                   hence need to re-start the discovery with previous set filter options. */
                session_id = UPNPMgr_GetDiscoverySessionID();

                if (UPNPMGR_INVALID_HANDLE != session_id)
                {
                    /* Going to disable the discovery session, hence take a backup before proceeding with so. */
                    temp_param_bag = UPNPMgr_GetBgDiscoveryPBagCopy(
                                        UPNPMgr_GetBgPBagIDFromSessionID(session_id)
                                            );
                }

                if(OK != UPNPMgr_DisableControlPointServices())
                {
                    CORE_DBG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                             "UPNP_MGR_RunningStateHandler",
                             "Failed to disable ControlPoint services!!!!. "));
                }
#endif
#ifdef ENABLE_DIAL_SERVER
                (void)DIAL_SERVER_Stop();
#endif
                /* Disable UPNP first */
                if(UpnpMgrDisableUPNP() == OK)
                {
                    upnpMgrState = UPNP_MGR_STATE_STOPPED;
#if  (defined (ENABLE_MEDIA_GATEWAY) || defined (ENABLE_MEDIA_GATEWAY_CLIENT) || ENABLE_NAVIGATOR_SERVICES)
                    UPNPMgr_UpdateControlPointServices();
#endif
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
                    /* Set the Preferred Interface Name to SSM */
                    (void)UpnpMgrSetPreferedIfaceNameToSSM();
#endif

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
                    /* UPNP uses close function to close the socket,before starting the UPNP socket again we need to wait 2MSL
                    as upnp socket will be in TIME_WAIT state until then */
                    OSTimeDly(TIME_DELAY_BEFORE_RESTARTING_UPNP_SERVER);
#endif
                    /* Set the New IP acquired to SSM */
                    (void)UpnpMgrSetIpAddressToSSM();
#ifdef ENABLE_VWS_SUPPORT
             VWSD_API_SetVideoScapeURL();
#endif

#if ENABLE_NAVIGATOR_SERVICES
                    /* Before enabling the UPnP again, set the cached filter informations. */
                    if (UPNPMGR_INVALID_HANDLE != session_id)
                    {
                        /* Control points are disabled and hence add the discovery info again. */
                        UPNPMgr_AddBgDiscoveryEventInfo(UPNPMGR_DEFAULT_HANDLE, temp_param_bag);

                        /* Remove the temporary param bag. */
                        UPNPMgr_RemoveBgDiscoveryPBag(temp_param_bag);
                        UPNPMgr_SetDiscoverySessionID(UPNPMGR_DEFAULT_HANDLE);
                    }
#endif

                    /* Enable the UPNP again */
                    if(UpnpMgrEnableUPNP() == OK)
                    {
                        upnpMgrState = UPNP_MGR_STATE_RUNNING;
#if  (defined (ENABLE_MEDIA_GATEWAY) || defined (ENABLE_MEDIA_GATEWAY_CLIENT) || ENABLE_NAVIGATOR_SERVICES)
                        UPNPMgr_UpdateControlPointServices();
#endif

#ifdef ENABLE_DIAL_SERVER
                        (void)DIAL_SERVER_Start();
#endif
                    }
                    else
                    {
                        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "UPNP_MGR_RunningStateHandler",
                                  "Failed to enable UPNP!!!!. "));
                    }
                }
                else
                {
                    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "UPNP_MGR_RunningStateHandler",
                              "Failed to disable UPNP!!!!. "));
                }
            }
            break;
        case UPNP_MGR_EV_CONTROL_SERVICE: /* CQ 1257882 */
            {
                control_payload = (PL_CONTROL_UPNP_SERVICE *)payload;
                ret_status = UPNPMgrControlUpnpService(control_payload->UPnPService,
                                                         control_payload->enable_disable_flag);
            }
            break;
        /* CQ 1288593 - The below macro expands into a switch case which can be used for context switch
                       from some other task. Check macro definition for more details  */
        case EXECCONTEXT_DELEGATE_HANDLER(payload)
            ret_status = OK;
            break;

#if ENABLE_NAVIGATOR_SERVICES /*CQ01461482*/
        case UPNP_MGR_EV_CONTROL_CP_OPERATION:
        {
            p_opr_payload = (UPNP_CP_OPERATION_EVENT_PL *)payload;
            ret_status = UPNPMgr_ControlUpnpCPOperation(p_opr_payload);
        }break;

#ifdef MRDVR_SRS_CLIENT
        case UPNP_MGR_EV_DECIDE_SRS_BOOKING_SERVER:
        {
            UPNPMgr_DecideSRSBookingServer((UPNP_CLIENT_NAVIGATOR_DISC_CB *)payload);
            ret_status = OK;
            break;
        }
#endif /* MRDVR_SRS_CLIENT */

        case UPNP_MGR_EV_STATUS_UPDATE:
        {
            NotifyUpnpMGRStatusToClient();
            ret_status = OK;
        }
        break;
#endif

        case UPNP_MGR_EV_SUB_INTERFACE_DETECTED:
        {
#if ENABLE_NAVIGATOR_SERVICES
            ULONG local_discovery_handle = UPNPMGR_INVALID_HANDLE;
            if ((upnpMgrDiscoveryReqInProgress == TRUE) || (upnpMgrUpdateDiscoveryReqInProgress == TRUE))
            {
                upnpMgrUpdateDiscoveryPending = TRUE;
            }
            else
            {
                local_discovery_handle = UPNPMgr_GetDiscoverySessionID();
                if( local_discovery_handle != UPNPMGR_INVALID_HANDLE && local_discovery_handle != UPNPMGR_DEFAULT_HANDLE)
                {
                    UpnpMgrAdvertiseUPNP();
                    UPNPMgr_ExecuteCachedDiscoveryUpdateEvent();
                }
            }
#endif
            break;
         }
        default:
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_RunningStateHandler", "Event 0x%x not handled for state UPNP_MGR_START_INIT",task_ev));
            break;
    }

    return ret_status;

}

/******************************************************************************
 *  Function Name : UPNP_MGR_StopStateHandler
 *****************************************************************************/
 /*!
 *  \brief        : UPNP_MGR_StopStateHandler handles events in STOP state
 *
 *  \param[in]    : task_ev- event to handle
 *                  payload - payload for event if any
 *
 *  \return       :
 *
 *****************************************************************************/

STATUS UPNP_MGR_StopStateHandler(ULONG task_ev, void * payload)
{
    STATUS ret_status = NOT_OK;
    PL_CONTROL_UPNP_SERVICE *control_payload = NULL;
#if ENABLE_NAVIGATOR_SERVICES /*CQ01461482*/
    UPNP_CP_OPERATION_EVENT_PL *p_opr_payload = NULL;
#endif

    payload = payload; /*pclint*/
    switch(task_ev)
    {
        case UPNP_MGR_EV_IPADDR_NEW_IP:
        case UPNP_MGR_EV_IPADDR_NEW_STATIC_IP:
        {
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
            /* Set the Preferred Interface Name to SSM */
            (void)UpnpMgrSetPreferedIfaceNameToSSM();
#endif
            (void)UpnpMgrSetIpAddressToSSM(); /* CQ 1478572 */
#ifdef ENABLE_VWS_SUPPORT
         VWSD_API_SetVideoScapeURL();
#endif
            ret_status = UpnpMgrEnableUPNP();

            if(ret_status == OK)
            {
                upnpMgrState = UPNP_MGR_STATE_RUNNING;
#ifdef ENABLE_DIAL_SERVER
                (void)DIAL_SERVER_Start();
#endif
                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_StopStateHandler",
                          "Success handling EV. Change state to RUNNING!!!!. "));

#if (defined (ENABLE_MEDIA_GATEWAY) || defined (ENABLE_MEDIA_GATEWAY_CLIENT) || ENABLE_NAVIGATOR_SERVICES)
                UPNPMgr_UpdateControlPointServices();
#endif
            }
        }
        break;
        case UPNP_MGR_EV_CONTROL_SERVICE: /* CQ 1257882 */
            {
                control_payload = (PL_CONTROL_UPNP_SERVICE *)payload;
                ret_status = UPNPMgrControlUpnpService(control_payload->UPnPService,
                                                         control_payload->enable_disable_flag);
            }
            break;

         /* CQ 1288593 - The below macro expands into a switch case which can be used for context switch
                        from some other task. Check macro definition for more details  */
         case EXECCONTEXT_DELEGATE_HANDLER(payload)
              ret_status = OK;
         break;

#if ENABLE_NAVIGATOR_SERVICES  /*CQ01461482*/
        case UPNP_MGR_EV_CONTROL_CP_OPERATION:
        {
            p_opr_payload = (UPNP_CP_OPERATION_EVENT_PL  *)payload;
            ret_status = UPNPMgr_ControlUpnpCPOperation(p_opr_payload);
        }break;

        case UPNP_MGR_EV_STATUS_UPDATE:
        {
            NotifyUpnpMGRStatusToClient();
            ret_status = OK;
        }
        break;
#endif

        default:
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_StopStateHandler", "Event 0x%x not handled for state UPNP_MGR_STOP_INIT",task_ev));
            break;
    }

    return ret_status;
}

/******************************************************************************
 * Function: UPNP_MGR_InitMemory
 ******************************************************************************/
 /*! CQ 1148736
 *
 * \brief      initialises the UPNP manager memory pool
 *
 * \param[in]  None
 *
 *
 * \return     OK  - If successfully initialised the memory pool
 *             NOT_OK - On failure
 ******************************************************************************/
static STATUS UPNP_MGR_InitMemory(void)
{
    STATUS status = NOT_OK;

    if (f_upnp_mgr_mem_initialised == false)
    {
        do
        {
            if (f_upnp_mgr_mem_mutex_initialised == false)
            {
                if (SYSTEMUTIL_STATUS_OK !=
                                      SYSTEMUTIL_THR_MutexInit(&f_upnp_mgr_mem_mutex,
                                                               NULL,NULL))
                {
                    CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                              "UPNP_MGR_InitMemory",
                              "SYSTEMUTIL_THR_MutexInit failed!!!!!!. "));
                    break;
                }
                else
                {
                    f_upnp_mgr_mem_mutex_initialised = true;
                }
            }

            if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_Init()))
            {
                CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"UPNP_MGR_InitMemory",
                          "MEMMAN_API_Init failed!!!!!!. "));
                break;
            }

            if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_MemoryPoolCreateFixedSizeP(
                                                    &f_upnp_mgr_mem_pool,
                                                    UPNP_MGR_MEM_POOL_NAME,
                                                    (void *)UPNPMgrMemPool,
                                                    UPNP_MGR_MEM_POOL_SIZE)))
            {
                CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"UPNP_MGR_InitMemory",
                          "MEMMAN_API_MemoryPoolCreateFixedSizeP failed!!!!!!. "));
                break;
            }

            f_upnp_mgr_mem_initialised = true;
            status = OK;
        }
        while(FALSE);
    }
    else
    {
        status = OK;
    }
    return status;
}



/******************************************************************************
 *  Function Name : UPNP_MGR_InitUPNPComponents
 *****************************************************************************/
 /*!
 *  \brief        : UPNP_MGR_InitUPNPComponents intiatizes SSM_UPNP, RUM, VWSD
 *
 *  \param[in]    : void
 *
 *  \return       :
 *
 *****************************************************************************/

STATUS UPNP_MGR_InitUPNPComponents(void)
{
    bool cdflag = false;            /*NOTE: Do not alter this flag */
    UBYTE macAddr[6] = {0};         /* MAC length is fixed: 6bytes-48bits */
    STATUS ret_status  = NOT_OK;

    /* CQ 1274944 */

    /* CQ 1467135: Removed the query of default interface name from Engine as this function
    * will be called before the Engine sets the default interface name. Made this as a
    * configurable value also. By default it will be "eth0".
    * Fetch MAC Address string for default ethernet interface to be used for UUID generation */
    UPNP_MGR_GetMACAddress(DEFAULT_IFACE_NAME_FOR_MAC_ADDR, macAddr);

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_InitUPNPComponents","mac %x-%x-%x-%x-%x-%x\n",
              macAddr[0],macAddr[1],macAddr[2],macAddr[3],macAddr[4],macAddr[5]));

    do
    {
        if (OK != UPNP_MGR_InitMemory())
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_InitUPNPComponents","UPNP_MGR_InitMemory failed!!!!!!. "));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_DiagInit()))
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_InitUPNPComponents","Unable to Init Diag for SSM_UPNP!!!!!!. "));
            break;
        }
        /* Initialize SSM UPNP settings */
        if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_Init()))
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_InitUPNPComponents","Unable to Init SSM_UPNP!!!!!!. "));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_SetMacAddress(macAddr)))
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_InitUPNPComponents","Unable to set SSM_UPNP_SetMacAddress!!!!!!. "));
            (void) SSM_UPNP_Term();
            break;
        }

#if ENABLE_NAVIGATOR_SERVICES
        (void)NAVIGATOR_ComponentInit();
#ifdef ENABLE_PROXIMITY_SUPPORT
        CA_UPNPFrameworkInitialized();
#endif /* ENABLE_PROXIMITY_SUPPORT */
#endif /* ENABLE_NAVIGATOR_SERVICES */

#ifdef ENABLE_REMOTE_UI_SERVICE
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_InitUPNPComponents","SSM_UPNP mac / properties success. Proceed to RUM_Init "));

        /* Initialize RUM Component settings */
        RUM_API_RunLevelRequest(RUM_RUN_LEVEL_INITIALISE,0);
        RUM_API_RunLevelRequest(RUM_RUN_LEVEL_PREPARE,0);
        RUM_API_RunLevelRequest(RUM_RUN_LEVEL_ACTIVE,0);
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_InitUPNPComponents","Successfully initialized RUM settings"));
#endif /* ENABLE_REMOTE_UI_SERVICE */

#ifdef ENABLE_VWS_SUPPORT
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_InitUPNPComponents","SSM_UPNP mac / properties success. Proceed to VWSD_Init "));

        /* Initialize VWSD Component settings */
        ret_status = VWSD_API_RunLevelRequest(VWSD_RUN_LEVEL_INITIALISE,0);
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UPNP_MGR_InitUPNPComponents","VWSD_API_RunLevelRequest INITIALISE status! %d", ret_status));
        ret_status = VWSD_API_RunLevelRequest(VWSD_RUN_LEVEL_PREPARE,0);
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UPNP_MGR_InitUPNPComponents","VWSD_API_RunLevelRequest PREPARE  status! %d", ret_status));
        ret_status = VWSD_API_RunLevelRequest(VWSD_RUN_LEVEL_ACTIVE,0);
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UPNP_MGR_InitUPNPComponents","VWSD_API_RunLevelRequest ACTIVE,  status! %d", ret_status));
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_InitUPNPComponents","Successfully initialized VWSD settings"));
#endif /* ENABLE_VWS_SUPPORT */

#ifdef ENABLE_UPNP_MEDIARENDERER
        if (!SYSTEM_STATUS_IS_OK(UMR_Initialize()))
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UPNP_MGR_InitUPNPComponents","Unable to Init UMR!!!!!!. "));
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_InitUPNPComponents","UMR Initialize SUCCESS!!!!!!. "));
        }
#endif /* ENABLE_UPNP_MEDIARENDERER */


#ifdef ENABLE_UPNP_MEDIASERVER
        if (UMS_DM_Init() != OK)
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UPNP_MGR_InitUPNPComponents","Failed to initialise UMS_DM !!!!"));
        }
#endif /* ENABLE_UPNP_MEDIASERVER */

#if  (defined (ENABLE_MEDIA_GATEWAY) || defined (ENABLE_MEDIA_GATEWAY_CLIENT))
    if (OK != HNSM_Init())
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UPNP_MGR_InitUPNPComponents","Failed to initialise HNSM !!!!"));
    }
#endif
#if  (defined (ENABLE_MEDIA_GATEWAY) || defined (ENABLE_MEDIA_GATEWAY_CLIENT) || ENABLE_NAVIGATOR_SERVICES)
        UPNPMgr_RegisterForUPnPUpdates();
#endif

#ifdef ENABLE_METADATA_AGGREGATOR
        MAG_Init();
#endif /* ENABLE_METADATA_AGGREGATOR */

        /* CQ 1288593 : Posting of the event is not required anymore as UPNP Manager
                        is initialised before APP and it is not waiting for this */
        /* OSQEasyPost(NULL, 0 , APP_EV_QUEUE, OSGetTaskID(), APP_TASK,
                    EV_UPNP_SERVICES_INITIALIZED); */

        cdflag = false;
        /*If we reached here, we are OK*/
        ret_status = OK;
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UPNP_MGR_InitUPNPComponents","All compont are intailized  status! %d", ret_status));
    } while(cdflag);
    return ret_status;

}




/******************************************************************************
 *  Function Name : UPNP_MGR_GetIPv4Address
 *****************************************************************************/
 /*!
 *  \brief        : UPNP_MGR_GetIPv4Address - gets ip address into structre
 *  \param[in]    : interface name
 *  \param[in.out]    : ip address structure
 *
 *  \return       : OK/ NOT_OK.
 *
 *****************************************************************************/

STATUS UPNP_MGR_GetIPv4Address(char * iface_name, IPADDRESS *iface_IpAddress)
{
    NW_IP_ADDR if_ip_addresses[MAX_IP_ADDR_CNT];
    NW_INT32_T num_addresses = MAX_IP_ADDR_CNT;
    NW_UINT32_T num_addresses_returned = 0;
    STATUS if_status = NOT_OK;
    NW_UINT32_T if_filter = NW_FILTER_IPV4;
    NW_UINT16_T i =0;
    if ((iface_name != NULL) && (iface_IpAddress != NULL))
    {

        if_status = (STATUS)NWGetIfaceIPAddrs(iface_name,
                                   if_ip_addresses,
                                   num_addresses,
                                   &num_addresses_returned,
                                   if_filter);
        if((if_status == OK) && (0 != num_addresses_returned))
        {

            for(i = 0; i < num_addresses_returned; i++)
            {
                /* Check if IP-v4 address */
                if(AF_INET == if_ip_addresses[i].type)
                {
                    iface_IpAddress->type = IPV4_ADDRESS_TYPE;
                    iface_IpAddress->address.IPv4_Address = (ULONG)if_ip_addresses[i].address.ipv4_addr;
                    if_status = OK;
                    break;
                }
            }
        }
    }

    return if_status;
}


/******************************************************************************
 *  Function Name : UPNP_MGR_GetIPv4AddressAsString
 *****************************************************************************/
 /*!
 *  \brief        : UPNP_MGR_GetIPv4AddressAsString - gets ip address into string
 *                  This interface queries the default interface from treck to get the IP address of it
 *                  Caller must have allocated enough memory for IPv4 address!!
 *  \param[in/out]    : char buffer
 *
 *  \return       : OK/ NOT_OK.
 *
 *****************************************************************************/

STATUS UPNP_MGR_GetIPv4AddressAsString(char *iface_str_IpAddress)
{
    STATUS if_status = NOT_OK;
    IPADDRESS nw_iface_ip = {0};
    unsigned char ipbyte0 = 0, ipbyte1 = 0, ipbyte2 = 0, ipbyte3 = 0;
    UBYTE iface_name[MAX_IFACE_NAME_LENGTH]  = {0};

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    if(IsCoexistenceEnabled() == TRUE)
    {
        strcpy((char *)iface_name, PREFERRED_INTERFACE_UPNP_TRAFFIC);
        if_status=OK;
    }
    else
#endif
    {
        /* CQ 1274944 : Get the default interface name that has been configured
           and get the IP address for that interface */
        if_status = GetDefaultIfaceName(iface_name);
    }

    if ((if_status == OK) && (iface_str_IpAddress != NULL))
    {
        if_status = UPNP_MGR_GetIPv4Address((char *)iface_name, &nw_iface_ip);
        if((if_status == OK))
        {
            ipbyte0 = nw_iface_ip.address.IPv4_Address & BYTE_0_MASK;
            ipbyte1 = (nw_iface_ip.address.IPv4_Address & BYTE_1_MASK) >> 8;
            ipbyte2 = (nw_iface_ip.address.IPv4_Address & BYTE_2_MASK) >> 16;
            ipbyte3 = (nw_iface_ip.address.IPv4_Address & BYTE_3_MASK) >> 24;
            sprintf(iface_str_IpAddress,"%d.%d.%d.%d",ipbyte0,ipbyte1,ipbyte2,ipbyte3);
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                      "UPNP_MGR_GetIPv4AddressAsString",
                      "UPNP_MGR_GetIPv4Address failed !!!"));
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UPNP_MGR_GetIPv4AddressAsString",
                  (iface_str_IpAddress == NULL) ? "NULL input passed !!!" :
                  "Failed to get the default interface name"));
    }
    return if_status;
}

/******************************************************************************
 *  Function Name : UPNP_MGR_GetMACAddress
 *****************************************************************************/
 /*!
 *  \brief        : UPNP_MGR_GetMACAddress - gets mac address into byte array
 *          Caller must have allocated enough memory for mac address!!
 *  \param[in]    : interface name
 *  \param[in/out]    : byte buffer
 *
 *  \return       : OK/ NOT_OK.
 *
 *****************************************************************************/

STATUS UPNP_MGR_GetMACAddress(char * iface_name, UBYTE * iface_mac_address)
{
    STATUS if_status = NOT_OK;
    NW_HW_ADDR hw_address;
    if ((iface_name != NULL) && (iface_mac_address != NULL))
    {
        if(OK == (STATUS)NWGetIfaceHWAddr(iface_name, &hw_address))
        {
            memcpy(iface_mac_address,hw_address.address.ethernet,MAC_ADDR_SIZE);
            if_status = OK;
        }
    }

    return if_status;
}

/******************************************************************************
 * Function: UPNP_MGR_MemoryAllocate
 ******************************************************************************/
 /*!
 *
 * \brief      Allocates memory from the upnp_mgr memory pool
 *
 * \param[in]  size - size in bytes for the amount of memory to be allocated
 *
 *
 * \return     void * - Pointer to the buffer if successfull
 *             NULL - On failure
 ******************************************************************************/
void *UPNP_MGR_MemoryAllocate(ULONG size)
{
    void *ptr = NULL;
    if (f_upnp_mgr_mem_initialised)
    {
        /* CQ 1148736 */
        (void)SYSTEMUTIL_THR_MutexLock(&f_upnp_mgr_mem_mutex);

        ptr = MEMMAN_API_AllocStaticP(f_upnp_mgr_mem_pool, size);

        (void)SYSTEMUTIL_THR_MutexUnlock(&f_upnp_mgr_mem_mutex);
    }
    return ptr;
}

/******************************************************************************
 * Function: UPNP_MGR_MemoryReAllocate
 ******************************************************************************/
 /*!
 *
 * \brief      Re allocates the memory from the upnp_mgr memory pool
 *
 * \param[in]  size - size in bytes for the amount of memory to be allocated
 *
 *
 * \return     void * - Pointer to the buffer if successfull
 *             NULL -   On failure
 ******************************************************************************/
void *UPNP_MGR_MemoryReAllocate(void *old_ptr, ULONG size)
{
    void *ptr = NULL;
    if (f_upnp_mgr_mem_initialised)
    {
        (void)SYSTEMUTIL_THR_MutexLock(&f_upnp_mgr_mem_mutex);

        ptr = MEMMAN_API_ReallocStaticP(f_upnp_mgr_mem_pool, old_ptr, size);

        (void)SYSTEMUTIL_THR_MutexUnlock(&f_upnp_mgr_mem_mutex);
    }
    return ptr;
}

/******************************************************************************
 * Function: UPNP_MGR_MemoryFree
 ******************************************************************************/
 /*!
 *
 * \brief      Frees the memory allocated from the upnp_mgr memory pool
 *
 * \param[in]  ptr - Pointer to the buffer
 *
 *
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Invalid Parameter passed
 *             NOT_OK - Failure
 ******************************************************************************/
STATUS UPNP_MGR_MemoryFree(void *ptr)
{
    STATUS status = NOT_OK;

    if (NULL != ptr)
    {
        /* CQ 1148736 */
        (void)SYSTEMUTIL_THR_MutexLock(&f_upnp_mgr_mem_mutex);

        if (SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(f_upnp_mgr_mem_pool, ptr)))
        {
            status = OK;
        }

        (void)SYSTEMUTIL_THR_MutexUnlock(&f_upnp_mgr_mem_mutex);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return status;
}

/******************************************************************************
 * Function: UPNP_MGR_SetDeviceProperties
 ******************************************************************************/
 /*!
 *
 * \brief      This interface is used to set the Device properties such as Device Name.
 *             Friendly name, Model Name etc
 *             These device properties shall be common for all the UPNP devices in the box
 * \param[in]  UPNP_SET_PROPERTY property - Structure having the property name and value to be set
 *
 *
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Invalid Parameter passed
 *             NOT_OK - Failure
 ******************************************************************************/
STATUS UPNP_MGR_SetDeviceProperties(UPNP_SET_PROPERTY property)
{
    STATUS status = OK;
    UPNP_MULTIVALUED_PROPERTY *multivalued_prop = NULL;

    /* ULive01486106 */

    CORE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UPNP_MGR_SetDeviceProperties", "property.type = %u", property.type));

    if ((property.type > UPNP_DEVICE_PROPERTY_SYSTEM_STRING_INVALID_LOW) &&
        (property.type < UPNP_DEVICE_PROPERTY_SYSTEM_STRING_INVALID_HIGH) )
    {
        SSM_UPNP_SetDeviceProperty(ssm_property_mapper[property.type].ssm_upnp_property, property.data.str_handle);
    }
    else if ((property.type > UPNP_DEVICE_PROPERTY_AGGREGATE_INVALID_LOW) &&
        (property.type < UPNP_DEVICE_PROPERTY_AGGREGATE_INVALID_HIGH) )
    {
        multivalued_prop = (UPNP_MULTIVALUED_PROPERTY *)(property.data.aggr_data.data);

        SSM_UPNP_SetDeviceMultipleProperty(ssm_property_mapper[property.type].ssm_upnp_property, multivalued_prop->number_of_values, multivalued_prop->str_handles);
    }
    else
    {
            status = ILLEGAL_PARAMETER;
    }

    return status;
}

/******************************************************************************
 * Function: UPNP_MGR_ControlUpnpServices
 ******************************************************************************/
 /*!
 *
 * \brief     This interface is used to control the UPNP services that are currently running in the box.
 *            A serice can be either enabled or disabled when required.
 * \param[in]  UPNP_SERVICES enUPnPService - The UPNP service that has to be enabled/disabled
 *                                           This parameter can be OR'ed with multiple bits to perform the
 *                                           requested action on multiple services
 *             BOOLEAN enable_disable_flag - TRUE to enable the services requested in enUPnPService
 *                                           FALSE to disable the services requested in enUPnPService
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Invalid Parameter passed
 *             NOT_OK - Failure
 ******************************************************************************/
STATUS UPNP_MGR_ControlUpnpServices(UPNP_SERVICES enUPnPService, BOOLEAN enable_disable_flag)
{
    PL_CONTROL_UPNP_SERVICE payload;
    STATUS status = NOT_OK;

    payload.UPnPService = enUPnPService;
    payload.enable_disable_flag = enable_disable_flag;

    /* CQ 1288593 - Replacing OSQEasyPostSyncTimeout with OSQEasyPost as controlling
       UPNP services action is time consuimg and APP task need not be blocked because of this */
    status = OSQEasyPost((void *)&payload, sizeof(payload), UPNP_MGR_EV_QUEUE,
                         OSGetTaskID(), UPNP_MGR_TASK,
                         (ULONG)UPNP_MGR_EV_CONTROL_SERVICE);

    if (status == OS_NO_ERR)
    {
        status = OK;
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                  "UPNP_MGR_ControlUpnpServices",
                  "OSQEasyPost failed for UPNP_MGR_EV_CONTROL_SERVICE with status = %u", status));
    }

    return status;
}

#if (defined (ENABLE_MEDIA_GATEWAY) || defined (ENABLE_MEDIA_GATEWAY_CLIENT) || ENABLE_NAVIGATOR_SERVICES)

#ifdef MRDVR_SRS_CLIENT

/******************************************************************************
 * Function: PostEventtoEngine
 ******************************************************************************/
 /*!
 *
 * \brief     This interface is used to post booking server added (EV_SRS_BOOKING_SERVER_ADDED) ,
 *            Booking server removed(EV_SRS_BOOKING_SERVER_REMOVED) event to Engine.
 *
 * \param[in]  ULONG event - EV_SRS_BOOKING_SERVER_ADDED / EV_SRS_BOOKING_SERVER_REMOVED
 *              UPNP_CLIENT_BOOKING_SERVER_INFO *booking_server
 *                                           Booking server info (friendly name & UDN/UUID)
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Invalid Parameter passed
 *             NOT_OK - Failure
 ******************************************************************************/

static STATUS PostEventtoEngine(ULONG event,UPNP_CLIENT_BOOKING_SERVER_INFO *booking_server)
{
    STATUS status = NOT_OK;
    PL_SRS_BOOKING_SERVER_DETAILS payload = {NULL,NULL};

    UMR_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE, "PostEventtoEngine","event: 0x%x",event));

    if(NULL != booking_server)
    {
        payload.udn = UPNP_MGR_MemoryAllocate(MAX_UPNP_DEVICE_UDN_BUF_SIZE);
        if(payload.udn != NULL)
        {
            memcpy(payload.udn,booking_server->udn,MAX_UPNP_DEVICE_UDN_BUF_SIZE);
        }
        payload.friendly_name = UPNP_MGR_MemoryAllocate(MAX_UPNP_DEVICE_FRIENDLY_NAME_BUF_SIZE);
        if(payload.friendly_name != NULL)
        {
            memcpy(payload.friendly_name,booking_server->friendly_name,MAX_UPNP_DEVICE_FRIENDLY_NAME_BUF_SIZE);
        }
    }

    if(OK != (status = OSQEasyPost((void *)&payload,
                      sizeof(PL_SRS_BOOKING_SERVER_DETAILS),
                      APP_EV_QUEUE,
                      OSGetTaskID(),
                      APP_TASK,
                      event)))
    {
        UMR_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE, "PostEventtoEngine","Failed to send command to engine"));
    }

    UMR_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE, "PostEventtoEngine","status: 0x%x",status));
    return status;
}

STATUS UPNPMgr_SetBookingServerHdlr(UPNP_CP_OPERATION_EVENT_MSG_PL * p_payload)
{
    STATUS status = OK;

#ifdef MRDVR_SRS_CLIENT

    UPNP_CP_BOOKING_SERVER_DATA *set_booking_server = (UPNP_CP_BOOKING_SERVER_DATA *)p_payload->msg_data.data_ptr;
    UPNP_MGR_BOOKING_SERVER_DETAILS *booking_server = &f_srs_booking_server;

    CORE_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,"UPNPMgr_SetBookingServerHdlr","UDN of the selected server: %s",
                                                  set_booking_server->device_udn));
    /*Copy the UDN of the selected server*/
    memcpy(booking_server->server_info.udn,set_booking_server->device_udn,MAX_UPNP_DEVICE_UDN_BUF_SIZE);
    memcpy(booking_server->server_info.friendly_name,set_booking_server->friendly_name,MAX_UPNP_DEVICE_FRIENDLY_NAME_BUF_SIZE);
    booking_server->server_details_set = TRUE;

#endif /* MRDVR_SRS_CLIENT */

    return status;
}

static NAV_API_STATUS NavSessionPropertiesClBk(NAV_SESSION_TYPE session_type,
                                               NAV_OPERATION_HANDLE  session_handle,
                                               NAV_SESSION_PROPERTY *properties,
                                               NAV_USHORT num_properties_requested)
{
    STATUS status = NAV_STATUS_OK;

    CORE_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,"NavSessionPropertiesClBk","Called for property: %d",
                                                  properties->type));
    return status;
}

static NAV_API_STATUS GetPartialDevInfoByDeviceNumber(USHORT device_number,ULONG disc_session_hdl,NAV_SESSION_PROPERTY *query_property,
                                                      NAV_PARTIAL_DEVICE_INFO *partial_dev_info)
{
    NAV_API_STATUS nav_status;
    NAV_DEVICE_INFO_REQUEST dev_info_request = {0};
    NAV_USHORT num_of_query_prop = 1;

    dev_info_request.device_number = device_number;
    dev_info_request.type_of_request = NAV_DEVICE_INFO_PARTIAL;
    dev_info_request.application_mem.allocated_memory = partial_dev_info;
    dev_info_request.application_mem.allocate_size = sizeof(*partial_dev_info);

    query_property->type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
    query_property->data.aggr_data.data = &dev_info_request;
    query_property->data.aggr_data.data_len = sizeof(dev_info_request);

    nav_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                    disc_session_hdl,
                                                    query_property,num_of_query_prop,
                                                    NavSessionPropertiesClBk);
    return nav_status;
}

static void PopulateBookingServerInfo(UPNP_CLIENT_BOOKING_SERVER_INFO *server_info,NAV_PARTIAL_DEVICE_INFO *partial_dev_info)
{
    server_info->device_number = partial_dev_info->device_number;
    memcpy(server_info->friendly_name,partial_dev_info->friendly_name,MAX_UPNP_DEVICE_FRIENDLY_NAME_BUF_SIZE);
    if(strlen((char *)server_info->udn) == 0)
    {
        strncpy((char *)server_info->udn,(char *)partial_dev_info->udn,MAX_UPNP_DEVICE_UDN_BUF_SIZE);
    }
}

static void ProcessDeviceAdded(UPNP_CLIENT_NAVIGATOR_DISC_CB *payload)
{
    STATUS status = ERROR;
    UPNP_MGR_BOOKING_SERVER_DETAILS *booking_server = &f_srs_booking_server;
    NAV_PARTIAL_DEVICE_INFO *partial_dev_info = &f_srs_partial_dev_info;
    NAV_SESSION_PROPERTY query_property = {0};
    NAV_API_STATUS nav_status;
    BOOLEAN probable_server = FALSE;

    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ProcessDeviceAdded","Entered"));

    /*Get the UDN of the received device.*/
    nav_status = GetPartialDevInfoByDeviceNumber(payload->device_number,payload->discovery_session_handle,
                                                     &query_property,partial_dev_info);

    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ProcessDeviceAdded","GetPartialDevInfoByDeviceNumber returns: nav_status: 0x%x (%d)",nav_status,nav_status));

    if(booking_server->server_details_set == FALSE)
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ProcessDeviceAdded","Server details of the booking server not yet found"));

        if((nav_status == NAV_STATUS_OK)&&(query_property.status == NAV_QUERY_STATUS_OK))
        {
            if(strlen((char *)booking_server->server_info.udn) == 0)
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ProcessDeviceAdded","Server is not selected by user"));
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ProcessDeviceAdded","Dicovered server might be the booking server"));
                probable_server = TRUE;
            }
            else
            {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ProcessDeviceAdded","Searching for the selected device having UDN: %s",
                                                                                    booking_server->server_info.udn));
                if(strcmp(booking_server->server_info.udn,partial_dev_info->udn) == 0)
                {
                    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ProcessDeviceAdded","Device having same UDN found. "
                                                                                        "This might be the booking server if it supports SRS"));
                    probable_server = TRUE;
                }
                else
                {
                    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ProcessDeviceAdded","Discovered device having UDN: %s",
                                                                                        partial_dev_info->udn));
                }
            }
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ProcessDeviceAdded","Error in fetching Session Properties,"
                                                           " Status: %d, Query Property status: %d",
                                                           nav_status,query_property.status));
        }

        if(probable_server == TRUE)
        {
             if((strstr((char *)partial_dev_info->device_type,"urn:schemas-upnp-org:device:MediaServer:"))&&
                (strstr((char *)partial_dev_info->manufacturer_name,"NDS")) &&
                (partial_dev_info->upnp_wrap_client_handle) && (partial_dev_info->srs_service_handle))
             {
                 CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ProcessDeviceAdded","SRS server found and decided "
                                                                "\nSRS Dev Num:[%d], \nDev Name:[%s] \ncontrol_url:[%s]"
                                                                "\nmodel_number:[%s] \nUDN:[%s] \nauth_status:[%d]",
                                                                partial_dev_info->device_number,partial_dev_info->friendly_name,
                                                                partial_dev_info->control_url,partial_dev_info->model_number,
                                                                partial_dev_info->udn, partial_dev_info->auth_status));
                /*Copy the device info to booking server details*/
                PopulateBookingServerInfo(&booking_server->server_info, partial_dev_info);
                booking_server->server_details_set = TRUE;
                PostEventtoEngine(EV_SRS_BOOKING_SERVER_ADDED, &booking_server->server_info);
             }
             else
             {
                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ProcessDeviceAdded","Not a device supporting SRS. "
                                                                "\nSRS Dev Type:[%s], \nDev Name:[%s] \nManufacturer Name:[%s]"
                                                                "\nmodel_number:[%s]",
                                                                partial_dev_info->device_type,partial_dev_info->friendly_name,
                                                                partial_dev_info->manufacturer_name,partial_dev_info->model_number));

                CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ProcessDeviceAdded"," UDN:[%s] upnp_client_handle:%u, srs service handle: %u",
                                                                partial_dev_info->udn,
                                                                partial_dev_info->upnp_wrap_client_handle,
                                                                partial_dev_info->srs_service_handle));
             }
        }
    }
    else
    {
        /*Check for friendly name updation.*/
        if(strcmp(booking_server->server_info.udn,partial_dev_info->udn) == 0 && strcmp(booking_server->server_info.friendly_name,partial_dev_info->friendly_name)!= 0)
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ProcessDeviceAdded","Device having same UDN found."));
            PopulateBookingServerInfo(&booking_server->server_info, partial_dev_info);
            PostEventtoEngine(EV_SRS_BOOKING_SERVER_ADDED, &booking_server->server_info);
        }
        else
        {
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ProcessDeviceAdded","Discovered device having UDN: %s"
                                                           "\nFriendly Name: %s",
                                                            partial_dev_info->udn,partial_dev_info->friendly_name));
        }
    }
}

static void ProcessDeviceUpdated(UPNP_CLIENT_NAVIGATOR_DISC_CB *payload)
{
    UPNP_MGR_BOOKING_SERVER_DETAILS *booking_server = &f_srs_booking_server;

    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ProcessDeviceUpdated","Entered"));

    if((booking_server->server_info.device_number != 0) && (booking_server->server_info.device_number == payload->device_number))
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ProcessDeviceUpdated","Updating configured SRS server"));
        /*Update the configured server*/
        ProcessDeviceAdded(payload);
    }
}


static void ProcessDeviceRemoved(UPNP_CLIENT_NAVIGATOR_DISC_CB *payload)
{
    UPNP_MGR_BOOKING_SERVER_DETAILS *booking_server = &f_srs_booking_server;

    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ProcessDeviceRemoved","Entered"));

    if((booking_server->server_info.device_number != 0) && (booking_server->server_info.device_number == payload->device_number))
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ProcessDeviceRemoved","Configured SRS server removed"));
        /*Notify to EPG that the selected booking server is removed*/
        booking_server->server_details_set = FALSE;
        PostEventtoEngine(EV_SRS_BOOKING_SERVER_REMOVED,NULL);
    }
}

static void UPNPMgr_DecideSRSBookingServer(UPNP_CLIENT_NAVIGATOR_DISC_CB *disc_pld)
{
    CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UPNPMgr_DecideSRSBookingServer",
              "Discovery payload notification:%d",disc_pld->ntfy_type));

    switch (disc_pld->ntfy_type)
    {
        case NAV_DEV_ADDED_COMPATIBLE:
            ProcessDeviceAdded(disc_pld);
            break;
        case NAV_DEV_REMOVED:
            ProcessDeviceRemoved(disc_pld);
            break;
        case NAV_DEV_UPDATE:
            ProcessDeviceUpdated(disc_pld);
            break;
        default:
            CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UPNPMgr_DecideSRSBookingServer",
                            "Unhandled device notification type: %d",disc_pld->ntfy_type));
            break;
    }
}
#endif  /* MRDVR_SRS_CLIENT */

/******************************************************************************
 * Function:    UPNPMgr_GetIPAcquireStatus
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static BOOLEAN UPNPMgr_GetIPAcquireStatus(void)
{
    BOOLEAN ret_val = FALSE;

    if(UPNP_MGR_STATE_RUNNING == upnpMgrState)
    {
        ret_val = TRUE;
    }
    return ret_val;
}

/******************************************************************************
 * Function:    UPNPMgr_GetUPnPStartStatus
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static BOOLEAN UPNPMgr_GetUPnPStartStatus(void)
{
    return upnpStartFlag;
}

/******************************************************************************
 * Function:    UPNPMgr_UpdateUPnPStatus
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static void UPNPMgr_UpdateUPnPStatus(BOOLEAN upnp_flag)
{
    CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"UPNPMgr_UpdateUPnPStatus",
              "Updating UPNP Start ret_status [From:%d - To:%d]", upnpStartFlag, upnp_flag));

    OS_STATUS ret_status;

    upnpStartFlag = upnp_flag;

    UPNPMgr_UpdateControlPointServices();

#if (defined (ENABLE_MEDIA_GATEWAY_CLIENT))
    ret_status = OSQEasyPost(NULL,
                   0,
                   UPNP_MGR_EV_QUEUE,
                   OSGetTaskID(),
                   UPNP_MGR_TASK,
                   (ULONG)UPNP_MGR_EV_STATUS_UPDATE);
    if (ret_status != OK)
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNPMgr_UpdateUPnPStatus", "OSEasyPost UPNP_MGR_EV_STATUS_UPDATE Fails"));
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNPMgr_UpdateUPnPStatus", "OSEasy post UPNP_MGR_EV_STATUS_UPDATE done"));
    }
#endif
}

/******************************************************************************
 * Function:    UPNPMgr_UPnPUpdatesCallback
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
void UPNPMgr_UPnPUpdatesCallback(SSM_UPNP_ListenerHdl listener_handle,
    SSM_UPNP_STATUS upnp_status, SSM_UPNP_UserTag user_tag)
{
    BOOLEAN upnp_flag = FALSE;
    CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"UPNPMgr_UPnPUpdatesCallback",
              "Received UPNP Update Callback for Handle 0x%x with upnp_status %d", listener_handle, upnp_status));
    if(f_listener_handle == listener_handle)
    {
        upnp_flag = (upnp_status == (SSM_UPNP_STATUS_STARTED | SSM_UPNP_STATUS_ENABLED)) ? TRUE : FALSE;
        UPNPMgr_UpdateUPnPStatus(upnp_flag);
    }
}

/******************************************************************************
 * Function:    UPNPMgr_RegisterForUPnPUpdates
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static void UPNPMgr_RegisterForUPnPUpdates(void)
{
    SYSTEM_STATUS sys_status = SSM_UPNP_STATUS_ERROR;

    sys_status = SSM_UPNP_RegisterUPnPListenerEx((SSM_UPNP_STATUS_STARTED | SSM_UPNP_STATUS_ENABLED),
                        (SSM_UPNP_ListenerHdl *)&f_listener_handle, UPNPMgr_UPnPUpdatesCallback, 0);

    if((SYSTEM_STATUS)SSM_STATUS_OK != sys_status)
    {
        CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"UPNPMgr_RegisterForUPnPUpdates",
                  "Failed to register for UPNP notifications [error:0x%x]",sys_status));
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"UPNPMgr_RegisterForUPnPUpdates",
                  "Successfully registered for UPNP Start/Stop updates [Handle:0x%x]",f_listener_handle));
    }
}

/******************************************************************************
 * Function:    UPNPMgr_UpdateControlPointServices
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static void UPNPMgr_UpdateControlPointServices(void)
{
    BOOLEAN ip_status = UPNPMgr_GetIPAcquireStatus();
    BOOLEAN upnp_status = UPNPMgr_GetUPnPStartStatus();

    CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UPNPMgr_UpdateControlPointServices",
              "Updating NavigatorServices mode...[ip_status:%d, upnp_status:%d]",
              ip_status, upnp_status));

    if((TRUE == ip_status) && (TRUE == upnp_status))
    {
#if ENABLE_NAVIGATOR_SERVICES
        NAVIGATOR_API_EnableServices();
#endif
#if  (defined (ENABLE_MEDIA_GATEWAY) || defined (ENABLE_MEDIA_GATEWAY_CLIENT))
       HNSM_Enable(TRUE);
#endif
#ifdef ENABLE_BG_UPNP_OPERATION /*CQ01461482*/
        UPNPMgr_ExecuteCachedDiscoveryEvent();
#endif

    }
    else
    {
#if ENABLE_NAVIGATOR_SERVICES
        NAVIGATOR_API_DisableServices();
#endif
#if  (defined (ENABLE_MEDIA_GATEWAY) || defined (ENABLE_MEDIA_GATEWAY_CLIENT))
        HNSM_Enable(FALSE);
#endif
    }
}
#endif

#if ENABLE_NAVIGATOR_SERVICES /*CQ01461482*/
/******************************************************************************
 *  Function Name : NotifyUpnpMGRStatusToClient
 *****************************************************************************/
 /*!
 *  \brief        : NotifyUpnpMGRStatusToClient notifies upnp running status to app.
 *
 *  \param[in]    :
 *
 *  \return       :
 *
 *****************************************************************************/
static void NotifyUpnpMGRStatusToClient(void)
{
    UPNP_STATUS upnp_readiness_status = UPNP_STATUS_UNDEF;
    BOOLEAN ip_status   = UPNPMgr_GetIPAcquireStatus();
    BOOLEAN upnp_status = UPNPMgr_GetUPnPStartStatus();

    CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NotifyUpnpMGRStatusToClient",
              "[ip_status:%d, upnp_status:%d]",ip_status, upnp_status));

    if(f_upnp_to_app_callback_fn != NULL)
    {
        if((TRUE == ip_status) && (TRUE == upnp_status))
        {
            upnp_readiness_status = UPNP_STATUS_RUNNING;
        }
        else
        {
            upnp_readiness_status = UPNP_STATUS_STOPPED;
        }

        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NotifyUpnpMGRStatusToClient",
                  "f_upnp_to_app_callback_fn[%p] upnp_readiness_status [%d]",f_upnp_to_app_callback_fn,upnp_readiness_status));

        f_upnp_to_app_callback_fn(upnp_readiness_status);
    }
}

/******************************************************************************
 * Function: UPNP_MGR_RegisterForUpnpMGRStatus
 ******************************************************************************/
 /*!
 *
 * \brief     UPNP_MGR_RegisterForUpnpMGRStatus sets the callback function.
 *             callback will be given to client with UPNP readiness status.
 *
 *
 ******************************************************************************/
STATUS UPNP_MGR_RegisterForUpnpMGRStatus(UpnpMgrStatusCallBackFn callback_fn)
{
    f_upnp_to_app_callback_fn = callback_fn;
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_RegisterForUpnpMGRStatus",
          "f_upnp_to_app_callback_fn[%p] callback_fn [%p]",f_upnp_to_app_callback_fn,callback_fn));
    return OK;
}

/******************************************************************************
 *  Function Name : UPNP_MGR_GetUpnpMgrStatus
 *****************************************************************************/
 /*!
 *  \brief        : UPNP_MGR_GetUpnpMgrStatus returns UPNP readiness status synchronously
 *
 *  \param[in]    : UPNP_STATUS * upnp_readiness_status
 *
 *  \return       :
 *
 *****************************************************************************/
STATUS UPNP_MGR_GetUpnpMgrStatus(UPNP_STATUS * upnp_readiness_status)
{
    BOOLEAN ip_status   = UPNPMgr_GetIPAcquireStatus();
    BOOLEAN upnp_status = UPNPMgr_GetUPnPStartStatus();

    if((TRUE == ip_status) && (TRUE == upnp_status))
    {
        *upnp_readiness_status = UPNP_STATUS_RUNNING;
    }
    else
    {
        *upnp_readiness_status = UPNP_STATUS_STOPPED;
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UPNP_MGR_GetUpnpMgrStatus",
      "*upnp_readiness_status[%d]ip_status[%d]upnp_status[%d]",*upnp_readiness_status,ip_status,upnp_status));

    return OK;
}

/******************************************************************************
 * Function:    UPNPMgr_LogOnError
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static void UPNPMgr_LogOnError(BYTE * p_func_name, STATUS status)
{
    if(status != OK)
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, (const char *)p_func_name,
                  "Error Status Value:0x%x", status));
    }
}

/******************************************************************************
 * Function:    UPNPMgr_FuncArgumentSanity
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static STATUS UPNPMgr_FuncArgumentSanity(UPNP_CLIENT_OPR_HDLR * p_opr_hdlr)
{
    STATUS ret_status = ILLEGAL_PARAMETER;

    if(NULL != p_opr_hdlr->appl_opr_data)
    {
        if(p_opr_hdlr->appl_opr_data->operation_cmd < UPNP_CP_CMD_MAX)
        {
            ret_status = OK;
        }
    }

    UPNPMgr_LogOnError((BYTE *)__FUNCTION__, ret_status);
    return ret_status;
}

/******************************************************************************
 * Function:    UPNPMgr_OprDataTypeSanity
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static STATUS UPNPMgr_OprDataTypeSanity(UPNP_CP_OPERATION * p_opr_data)
{
    STATUS ret_status = OK;
    ULONG p_count = 0;

    for(p_count = 0; ((OK == ret_status) && (p_count < p_opr_data->dataparam_count)); p_count++)
    {
        if(p_opr_data->operation_data[p_count].datatype >= UPNP_CP_OPR_DATA_MAX)
        {
            ret_status = ILLEGAL_PARAMETER;
        }
    }
    return ret_status;
}

/******************************************************************************
 * Function:    UPNPMgr_DiscoveryStartParamSanity
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
STATUS UPNPMgr_DiscoveryStartParamSanity(UPNP_CP_OPERATION * p_opr_data)
{
    STATUS ret_status = ILLEGAL_PARAMETER;

    if(TRUE == UPNPMgr_IsOprDataConfigured(p_opr_data))
    {
        ret_status = UPNPMgr_OprDataTypeSanity(p_opr_data);
    }
    return ret_status;
}

/******************************************************************************
 * Function:    UPNPMgr_SetBookingServerParamSanity
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/

STATUS UPNPMgr_SetBookingServerParamSanity(UPNP_CP_OPERATION * p_opr_data)
{
    STATUS ret_status = ILLEGAL_PARAMETER;

    if((p_opr_data->operation_data != NULL) && (p_opr_data->dataparam_count == 1))
    {
        if(p_opr_data->operation_data->datatype == UPNP_CP_OPR_DATA_SET_BOOKING_SERVER)
        {
            ret_status = OK;
        }
    }
    return ret_status;
}

/******************************************************************************
 * Function:    UPNPMgr_DummyOprSanity
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
STATUS UPNPMgr_DummyOprSanity(UPNP_CP_OPERATION * p_opr_data)
{
    p_opr_data = p_opr_data; /*To avoid PC Lint warnings*/

    /*No parameter validation done in Dummy function*/
    return OK;
}

/******************************************************************************
 * Function:    UPNPMgr_OprCmdParamSanity
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static STATUS UPNPMgr_OprCmdParamSanity(UPNP_CLIENT_OPR_HDLR * p_opr_hdlr)
{
    STATUS ret_status = ILLEGAL_PARAMETER;
    UPNP_CP_OPERATION_CMD opr_cmd = p_opr_hdlr->appl_opr_data->operation_cmd;

    if(NULL != UPNPMgr_FP_OprCmdParamValidator[opr_cmd])
    {
        ret_status = UPNPMgr_FP_OprCmdParamValidator[opr_cmd](p_opr_hdlr->appl_opr_data);
    }
    return ret_status;
}

/******************************************************************************
 * Function:   UPNPMgr_ArgParamsSanity
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
STATUS UPNPMgr_ArgParamsSanity(UPNP_CLIENT_OPR_HDLR * p_opr_hdlr)
{
    STATUS ret_status = ILLEGAL_PARAMETER;

    if(OK == UPNPMgr_FuncArgumentSanity(p_opr_hdlr))
    {
        ret_status = UPNPMgr_OprCmdParamSanity(p_opr_hdlr);
    }
    UPNPMgr_LogOnError((BYTE *)__FUNCTION__, ret_status);
    return ret_status;
}

/******************************************************************************
 * Function:    UPNPMgr_FrameStartDiscoveryMsg
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
STATUS UPNPMgr_FrameStartDiscoveryMsg(UPNP_CLIENT_OPR_HDLR * p_opr_hdlr)
{
    STATUS ret_status = NOT_OK;
    PARAMBAG_PARAMETER_BAG config_pbag = PARAMBAG_INVALID_HANDLE;

    p_opr_hdlr->p_payload->opr_cmd = p_opr_hdlr->appl_opr_data->operation_cmd;

    ret_status = UPNPMgr_SetDiscoveryConfigParams(&config_pbag, p_opr_hdlr->appl_opr_data);
    if(OK == ret_status)
    {
        p_opr_hdlr->p_payload->msg_data.data_ptr = (void *)config_pbag;
        p_opr_hdlr->p_payload->msg_data.data_size = sizeof(PARAMBAG_PARAMETER_BAG);
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UPNPMgr_FrameStartDiscoveryMsg",
                  "UPNPMgr_SetDiscoveryConfigParams() failed..."));
        p_opr_hdlr->p_payload->msg_data.data_ptr = (void *)NULL;
        p_opr_hdlr->p_payload->msg_data.data_size = 0;
    }

    return ret_status;
}

/******************************************************************************
 * Function:    UPNPMgr_FrameStopDiscoveryMsg
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
STATUS UPNPMgr_FrameStopDiscoveryMsg(UPNP_CLIENT_OPR_HDLR * p_opr_hdlr)
{
    p_opr_hdlr->p_payload->opr_cmd = p_opr_hdlr->appl_opr_data->operation_cmd;
    p_opr_hdlr->p_payload->msg_data.data_ptr = (void *)NULL;
    p_opr_hdlr->p_payload->msg_data.data_size = 0;

    return OK;
}

/******************************************************************************
 * Function:    UPNPMgr_FrameSetBookingServerMsg
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
STATUS UPNPMgr_FrameSetBookingServerMsg(UPNP_CLIENT_OPR_HDLR * p_opr_hdlr)
{
    STATUS ret_status = NOT_OK;
    UPNP_CP_BOOKING_SERVER_DATA *dst_booking_server_data = NULL;
    UPNP_CP_BOOKING_SERVER_DATA *src_booking_server_data = p_opr_hdlr->appl_opr_data->operation_data->data.aggr_data.data;

    p_opr_hdlr->p_payload->opr_cmd = p_opr_hdlr->appl_opr_data->operation_cmd;

    dst_booking_server_data = (UPNP_CP_BOOKING_SERVER_DATA *)UPNP_MGR_MemoryAllocate(sizeof(UPNP_CP_BOOKING_SERVER_DATA));
    if(dst_booking_server_data != NULL)
    {
        memcpy(dst_booking_server_data->device_udn,src_booking_server_data->device_udn,MAX_UPNP_DEVICE_UDN_BUF_SIZE);
        memcpy(dst_booking_server_data->friendly_name,src_booking_server_data->friendly_name,MAX_UPNP_DEVICE_FRIENDLY_NAME_BUF_SIZE);

        p_opr_hdlr->p_payload->msg_data.data_ptr = (void *)dst_booking_server_data;
        p_opr_hdlr->p_payload->msg_data.data_size = sizeof(*dst_booking_server_data);
        ret_status = OK;
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UPNPMgr_FrameSetBookingServerMsg",
                  "Memory allocation for dst_booking_server_data failed..."));
        p_opr_hdlr->p_payload->msg_data.data_ptr = (void *)NULL;
        p_opr_hdlr->p_payload->msg_data.data_size = 0;
    }

    return ret_status;
}

/******************************************************************************
 * Function:    UPNPMgr_DestroyDiscoveryConfigParams
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static void UPNPMgr_DestroyDiscoveryConfigParams(PARAMBAG_PARAMETER_BAG config_pbag)
{
    if(PARAMBAG_INVALID_HANDLE != config_pbag)
    {
        (void)PARAMBAG_API_ParameterBagDestroy(config_pbag);
    }
}

/******************************************************************************
 * Function:    UPNPMgr_DestroyStartDiscoveryMsg
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
void UPNPMgr_DestroyStartDiscoveryMsg(UPNP_CP_OPERATION_MSG_DATA * msg_data)
{
    UPNPMgr_DestroyDiscoveryConfigParams((PARAMBAG_PARAMETER_BAG)msg_data->data_ptr);
}


/******************************************************************************
 * Function:    UPNPMgr_DestroySetBookingServerMsg
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
void UPNPMgr_DestroySetBookingServerMsg(UPNP_CP_OPERATION_MSG_DATA * msg_data)
{
    UPNP_MGR_MemoryFree(msg_data->data_ptr);
}

/******************************************************************************
 * Function:    UPNPMgr_DestroyEventMsgData
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static void UPNPMgr_DestroyEventMsgData(UPNP_CP_OPERATION_EVENT_MSG_PL * p_payload)
{
    if(NULL != UPNPMgr_FP_DestroyEventMsgData[p_payload->opr_cmd])
    {
        UPNPMgr_FP_DestroyEventMsgData[p_payload->opr_cmd](&(p_payload->msg_data));
        p_payload->msg_data.data_ptr = NULL;
    }
}

/******************************************************************************
 * Function:    UPNPMgr_DestroyEventMsgPayload
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static void UPNPMgr_DestroyEventMsgPayload(UPNP_CP_OPERATION_EVENT_MSG_PL * p_payload)
{
    if(NULL != p_payload)
    {
        if(NULL != p_payload->msg_data.data_ptr)
        {
            UPNPMgr_DestroyEventMsgData(p_payload);
        }
        UPNP_MGR_MemoryFree((void *)p_payload);
        p_payload = NULL;
    }
}

/******************************************************************************
 * Function:   UPNPMgr_PrepareEventMsgPayload
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
STATUS UPNPMgr_PrepareEventMsgPayload(UPNP_CLIENT_OPR_HDLR * p_opr_hdlr)
{
    STATUS ret_status = NOT_OK;
    UPNP_CP_OPERATION_CMD opr_cmd = p_opr_hdlr->appl_opr_data->operation_cmd;

    p_opr_hdlr->p_payload = UPNP_MGR_MemoryAllocate(sizeof(UPNP_CP_OPERATION_EVENT_MSG_PL));
    if(NULL != p_opr_hdlr->p_payload)
    {
        memset(p_opr_hdlr->p_payload, 0, sizeof(UPNP_CP_OPERATION_EVENT_MSG_PL));
        if(NULL != UPNPMgr_FP_FrameEventMsg[opr_cmd])
        {
            ret_status = UPNPMgr_FP_FrameEventMsg[opr_cmd](p_opr_hdlr);
        }
    }

    UPNPMgr_LogOnError((BYTE *)__FUNCTION__, ret_status);
    return ret_status;
}

/******************************************************************************
 * Function:   UPNPMgr_PostEventMsg
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
STATUS UPNPMgr_PostEventMsg(UPNP_CLIENT_OPR_HDLR * p_opr_hdlr)
{
    STATUS ret_status = NOT_OK;
    UPNP_CP_OPERATION_EVENT_PL event_payload = {0};

    CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"UPNPMgr_PostEventMsg",
              "Posting UPNP ControPoint Operation Command...[%d]",
              p_opr_hdlr->appl_opr_data->operation_cmd));

    event_payload.msg_payload = p_opr_hdlr->p_payload;
    ret_status = UPNPMgr_PostEventToWorkerTask((void *)&event_payload,
                                           (UBYTE)sizeof(UPNP_CP_OPERATION_EVENT_PL),
                                           (ULONG)UPNP_MGR_EV_CONTROL_CP_OPERATION);
    return ret_status;
}

/******************************************************************************
 * Function:   UPNPMgr_IsOprDataConfigured
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
BOOLEAN UPNPMgr_IsOprDataConfigured(UPNP_CP_OPERATION * p_appl_opr)
{
    BOOLEAN b_flag = FALSE;

    if((p_appl_opr->operation_data != NULL) && (p_appl_opr->dataparam_count > 0))
    {
        b_flag = TRUE;
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"UPNPMgr_IsOprDataConfigured",
          "Caller has not configured UPNP Operation Data parameters..."));
    }
    return b_flag;
}

/******************************************************************************
 * Function:   UPNPMgr_PostEventToWorkerTask
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
STATUS UPNPMgr_PostEventToWorkerTask(void * p_payload, UBYTE payload_size, ULONG event_id)
{
    STATUS ret_status = OK;

    ret_status = OSQEasyPost(p_payload, payload_size, UPNP_MGR_EV_QUEUE,
                         OSGetTaskID(), UPNP_MGR_TASK, event_id);
    if (ret_status != OS_NO_ERR)
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UPNPMgr_PostEventToWorkerTask",
                  "OSQEasyPost failed for event=%d with ret_status=%d", event_id, ret_status));
        ret_status = NOT_OK;
    }
    return ret_status;
}

/******************************************************************************
 * Function:   UPNPMgr_DiscoveryCallBackFn
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
USHORT UPNPMgr_DiscoveryCallBackFn(ULONG discovery_handle,ULONG device_number,
                                   USHORT ntfy_type, USHORT api_type, USHORT upnp_error_code)
{
    USHORT status = NAV_STATUS_NOT_OK;
#ifdef MRDVR_SRS_CLIENT
    UPNP_CLIENT_NAVIGATOR_DISC_CB cb_payload = {0};
    OS_STATUS os_status = OS_NO_ERR;
#endif
    CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UPNPMgr_DiscoveryCallBackFn",
              "Discovery Callback Parameters:\r\n\tDiscovery Handle: 0x%x\r\n\tDevice No.:%d",
              discovery_handle, device_number));
    CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UPNPMgr_DiscoveryCallBackFn",
              "Discovery Callback Parameters:\r\n\tOperation Type: %d\r\n\tNotification:%d\r\n\tErrorCode:%d",
              api_type, ntfy_type, upnp_error_code));

#ifdef MRDVR_SRS_CLIENT
    /*This callback should be called only for Discovery session*/
    if((api_type == NAV_API_TYPE_DISCOVERY) && (discovery_handle == UPNPMgr_GetDiscoverySessionID()))
    {
        /*Find out the default SRS server on which to Book the recordings from the Client STB*/
        cb_payload.discovery_session_handle = discovery_handle;
        cb_payload.device_number = device_number;
        cb_payload.ntfy_type = ntfy_type;
        cb_payload.upnp_error_code = upnp_error_code;

        os_status = OSQEasyPost((void *)&cb_payload, sizeof(cb_payload), UPNP_MGR_EV_QUEUE,
                             OSGetTaskID(), UPNP_MGR_TASK,
                             (ULONG)UPNP_MGR_EV_DECIDE_SRS_BOOKING_SERVER);
        if(os_status == OS_NO_ERR)
        {
            status = NAV_STATUS_OK;
        }
    }
#else  /* MRDVR_SRS_CLIENT */
    /*To avoid PC Lint warnings*/
    upnp_error_code = upnp_error_code;
    device_number = device_number;
    api_type = api_type;

    status = NAV_STATUS_OK;
#endif  /* MRDVR_SRS_CLIENT */
    /* Currently once a request is made , UPNP_CLIENT does not allow to abort or reissue
       new request till current request is completed.
       Hence on Discovery time out , check if any requests were made
       if so execute the requests */
    if(ntfy_type == NAV_DEV_DISCOVERY_TIMEOUT)
    {
        if (upnpMgrDiscoveryReqInProgress == TRUE)
        {
            upnpMgrDiscoveryReqInProgress = FALSE;
            CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UPNPMgr_DiscoveryCallBackFn",
              "Discovery TIME OUT "));
        }
        if(upnpMgrUpdateDiscoveryReqInProgress == TRUE)
        {
            upnpMgrUpdateDiscoveryReqInProgress = FALSE;
            CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UPNPMgr_DiscoveryCallBackFn",
              "UPDATE Discovery TIME OUT "));
        }
        if(upnpMgrUpdateDiscoveryPending == TRUE)
        {
              CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UPNPMgr_DiscoveryCallBackFn",
              "Request pending Update query"));
            upnpMgrUpdateDiscoveryPending = FALSE;
            UpnpMgrNetworkCB(NU_IF_TYPE_ETHERNET_0, NU_IP_EV_SUB_CARRIER_DETECTED);

        }
    }

    return status;
}

/******************************************************************************
 * Function:   UPNPMgr_GetDiscoverySessionIDFromPayload
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
ULONG UPNPMgr_GetDiscoverySessionIDFromPayload(UPNP_CP_OPERATION_EVENT_MSG_PL * p_payload)
{
    p_payload = p_payload; /*To avoid PC Lint warnings*/

    return UPNPMgr_GetDiscoverySessionID();
}

/******************************************************************************
 * Function:   UPNPMgr_SetDiscoverySessionID
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static void UPNPMgr_SetDiscoverySessionID(ULONG session_id)
{
    CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UPNPMgr_SetDiscoverySessionID",
              "Setting Background Discovery Session ID to 0x%x", session_id));

    f_discovery_handle = session_id;
}

/******************************************************************************
 * Function:   UPNPMgr_SetDiscoverySearchType
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
STATUS UPNPMgr_SetDiscoverySearchType(PARAMBAG_PARAMETER_BAG config_pbag, UPNP_CP_OPERATION_DATA * p_opr_data)
{
    STATUS ret_status = OK;
    PARAMBAG_BAG_PARAMETER discovery_pbag;
    PARAMBAG_API_STATUS pbag_status = PARAMBAG_STATUS_NOT_OK;

    memset(&discovery_pbag, 0, sizeof(PARAMBAG_BAG_PARAMETER));

    discovery_pbag.type           = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
    discovery_pbag.data_type      = PARAMBAG_PARAM_DATATYPE_INT;
    discovery_pbag.data.int_value = p_opr_data->data.int_value;

    pbag_status = PARAMBAG_API_SetParameter(config_pbag, &discovery_pbag, 1);
    if(PARAMBAG_STATUS_OK != pbag_status)
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UPNPMgr_SetDiscoverySearchType",
                  "PARAMBAG_API_SetParameter failed [error:%d]", pbag_status));
        ret_status = NOT_OK;
    }
    return ret_status;
}

/******************************************************************************
 * Function:   UPNPMgr_SetHostDeviceType
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
STATUS UPNPMgr_SetHostDeviceType(PARAMBAG_PARAMETER_BAG config_pbag,UPNP_CP_OPERATION_DATA * p_opr_data)
{
    STATUS ret_status = OK;
    PARAMBAG_BAG_PARAMETER discovery_pbag;
    PARAMBAG_API_STATUS pbag_status = PARAMBAG_STATUS_NOT_OK;

    memset(&discovery_pbag, 0, sizeof(PARAMBAG_BAG_PARAMETER));

    discovery_pbag.type           = (PARAMBAG_ULONG)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
    discovery_pbag.data_type      = PARAMBAG_PARAM_DATATYPE_INT;
    discovery_pbag.data.int_value = p_opr_data->data.int_value;

    pbag_status = PARAMBAG_API_SetParameter(config_pbag, &discovery_pbag, 1);
    if(PARAMBAG_STATUS_OK != pbag_status)
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UPNPMgr_SetHostDeviceType",
                  "PARAMBAG_API_SetParameter failed [error:%d]", pbag_status));
        ret_status = NOT_OK;
    }
    return ret_status;
}

/******************************************************************************
 * Function:   UPNPMgr_SetDiscoverySearchTimeout
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
STATUS UPNPMgr_SetDiscoverySearchTimeout(PARAMBAG_PARAMETER_BAG config_pbag, UPNP_CP_OPERATION_DATA * p_opr_data)
{
    STATUS ret_status = OK;
    PARAMBAG_BAG_PARAMETER discovery_pbag;
    PARAMBAG_API_STATUS pbag_status = PARAMBAG_STATUS_NOT_OK;

    memset(&discovery_pbag, 0, sizeof(PARAMBAG_BAG_PARAMETER));

    discovery_pbag.type           = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
    discovery_pbag.data_type      = PARAMBAG_PARAM_DATATYPE_INT;
    discovery_pbag.data.int_value = p_opr_data->data.int_value;

    pbag_status = PARAMBAG_API_SetParameter(config_pbag, &discovery_pbag, 1);
    if(PARAMBAG_STATUS_OK != pbag_status)
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UPNPMgr_SetDiscoverySearchTimeout",
                  "PARAMBAG_API_SetParameter failed [error:%d]", pbag_status));
        ret_status = NOT_OK;
    }
    return ret_status;
}

/******************************************************************************
 * Function:   UPNPMgr_SetDeviceFilter
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
STATUS UPNPMgr_SetDeviceFilter(PARAMBAG_PARAMETER_BAG config_pbag, UPNP_CP_OPERATION_DATA * p_opr_data)
{
    STATUS ret_status = OK;
    PARAMBAG_BAG_PARAMETER discovery_pbag;
    PARAMBAG_API_STATUS pbag_status = PARAMBAG_STATUS_NOT_OK;

    memset(&discovery_pbag, 0, sizeof(PARAMBAG_BAG_PARAMETER));

    discovery_pbag.type           = (PARAMBAG_ULONG)NAV_PARAM_TYPE_DISCOVERY_DEVICE_FILTER;
    discovery_pbag.data_type      = PARAMBAG_PARAM_DATATYPE_AGGREGATE;

    discovery_pbag.data.aggr_data.data = p_opr_data->data.aggr_data.data;
    discovery_pbag.data.aggr_data.data_len = p_opr_data->data.aggr_data.data_len;

    pbag_status = PARAMBAG_API_SetParameter(config_pbag, &discovery_pbag, 1);
    if(PARAMBAG_STATUS_OK != pbag_status)
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UPNPMgr_SetDeviceFilter",
                  "PARAMBAG_API_SetParameter failed [error:%d]", pbag_status));
        ret_status = NOT_OK;
    }
    return ret_status;
}

/******************************************************************************
 * Function:  UPNPMgr_SetDiscoveryConfigParams
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
STATUS UPNPMgr_SetDiscoveryConfigParams(PARAMBAG_PARAMETER_BAG * p_pbag, UPNP_CP_OPERATION* p_payload)
{
    STATUS ret_status = NOT_OK;
    USHORT indx = 0;
    UPNP_CP_OPERATION_DATATYPE data_indx = UPNP_CP_OPR_DATA_MAX;

    if(PARAMBAG_STATUS_OK == PARAMBAG_API_Create(p_pbag))
    {
        ret_status = OK;
        for(indx = 0; (OK == ret_status) && (indx < p_payload->dataparam_count); indx++)
        {
            data_indx = p_payload->operation_data[indx].datatype;
            if(UPNPMgr_FP_SetConfigParamsHdlr[data_indx] != NULL)
            {
                ret_status = UPNPMgr_FP_SetConfigParamsHdlr[data_indx](*p_pbag, &(p_payload->operation_data[indx]));
            }
        }

        if(OK != ret_status)
        {
            UPNPMgr_DestroyDiscoveryConfigParams(*p_pbag);
            *p_pbag = PARAMBAG_INVALID_HANDLE;
        }
    }

    UPNPMgr_LogOnError((BYTE *)__FUNCTION__, ret_status);
    return ret_status;
}

/******************************************************************************
 * Function:  UPNPMgr_DestroyDiscoveryConfigParams
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
PARAMBAG_PARAMETER_BAG UPNPMgr_GetBgDiscoveryPBagCopy(PARAMBAG_PARAMETER_BAG config_pbag)
{
    PARAMBAG_PARAMETER_BAG pbag_copy = PARAMBAG_INVALID_HANDLE;

    if(PARAMBAG_INVALID_HANDLE != config_pbag)
    {
        (void)PARAMBAG_API_CopyParamBag(&pbag_copy, config_pbag);
    }

    return pbag_copy;
}

/******************************************************************************
 * Function:    UPNPMgr_AddBgDiscoveryEventInfo
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static void UPNPMgr_AddBgDiscoveryEventInfo(ULONG session_id, PARAMBAG_PARAMETER_BAG config_pbag)
{
    USHORT lcount = 0;

    for(lcount = 0; lcount < UPNP_MGR_MAX_BG_DISCOVERY_SESSIONS; lcount++)
    {
        if(FALSE == f_bg_discovery_session[lcount].in_use)
        {
            f_bg_discovery_session[lcount].in_use = TRUE;
            f_bg_discovery_session[lcount].session_id = session_id;
            f_bg_discovery_session[lcount].pbag_id = UPNPMgr_GetBgDiscoveryPBagCopy(config_pbag);
            break;
        }
    }
}

/******************************************************************************
 * Function:    UPNPMgr_RemoveBgDiscoveryPBag
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static void UPNPMgr_RemoveBgDiscoveryPBag(PARAMBAG_PARAMETER_BAG config_pbag)
{
    if(PARAMBAG_INVALID_HANDLE != config_pbag)
    {
        (void)PARAMBAG_API_ParameterBagDestroy(config_pbag);
    }
}

/******************************************************************************
 * Function:    UPNPMgr_RemoveBgDiscoveryEventInfo
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static void UPNPMgr_RemoveBgDiscoveryEventInfo(ULONG session_id)
{
    USHORT lcount = 0;

    for(lcount = 0; lcount < UPNP_MGR_MAX_BG_DISCOVERY_SESSIONS; lcount++)
    {
        if((TRUE == f_bg_discovery_session[lcount].in_use) &&
           (session_id == f_bg_discovery_session[lcount].session_id))
        {
            CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UPNPMgr_RemoveBgDiscoveryEventInfo",
                      "Removing Background Discovery Event Information for Session 0x%x",

                      session_id));

            f_bg_discovery_session[lcount].in_use = FALSE;
            f_bg_discovery_session[lcount].session_id = UPNPMGR_INVALID_HANDLE;

            UPNPMgr_RemoveBgDiscoveryPBag(f_bg_discovery_session[lcount].pbag_id);
            f_bg_discovery_session[lcount].pbag_id = PARAMBAG_INVALID_HANDLE;
            break;
        }
    }
}

/******************************************************************************
 * Function:    UPNPMgr_GetBgPBagIDFromSessionID
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
PARAMBAG_PARAMETER_BAG UPNPMgr_GetBgPBagIDFromSessionID(ULONG session_id)
{
    PARAMBAG_PARAMETER_BAG pbag_id = PARAMBAG_INVALID_HANDLE;
    USHORT lcount = 0;

    for(lcount = 0; lcount < UPNP_MGR_MAX_BG_DISCOVERY_SESSIONS; lcount++)
    {
        if((TRUE == f_bg_discovery_session[lcount].in_use) &&
           (session_id == f_bg_discovery_session[lcount].session_id))
        {
            pbag_id = f_bg_discovery_session[lcount].pbag_id;
            break;
        }
    }
    return pbag_id;
}

/******************************************************************************
 * Function:  UPNPMgr_StartDiscoveryOperation
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static STATUS UPNPMgr_StartDiscoveryOperation(UPNP_CP_OPERATION_EVENT_MSG_PL * p_payload)
{
    STATUS ret_status = OK;
    ULONG session_id = UPNPMGR_INVALID_HANDLE;
    PARAMBAG_PARAMETER_BAG config_pbag = (PARAMBAG_PARAMETER_BAG)p_payload->msg_data.data_ptr;

    IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSB", "UPNPMgr_StartDiscoveryOperation"));

    ret_status = UPNPMgr_ExecuteDiscoveryStart(config_pbag, &session_id);
    if(OK != ret_status)
    {/*Discovery start failed, Cache the event*/
        session_id = UPNPMGR_DEFAULT_HANDLE;
    }

    UPNPMgr_AddBgDiscoveryEventInfo(session_id, config_pbag);

    UPNPMgr_SetDiscoverySessionID(session_id);

    return ret_status;
}

/******************************************************************************
 * Function:  UPNPMgr_IsDeviceDiscoveryInProgress
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static BOOLEAN UPNPMgr_IsDeviceDiscoveryInProgress(UPNP_CP_OPERATION_EVENT_MSG_PL * p_payload)
{
    BOOLEAN ret_flag = FALSE;
    ULONG session_id = UPNPMGR_INVALID_HANDLE;

    /*Note: Need to update to take the below decision based on configured filter / search targets*/
    session_id = UPNPMgr_GetDiscoverySessionIDFromPayload(p_payload);
    if(UPNPMGR_INVALID_HANDLE != session_id)
    {
        ret_flag = TRUE;
    }

    return ret_flag;
}

/******************************************************************************
 * Function:  UPNPMgr_DiscoveryStartEvHdlr
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
STATUS UPNPMgr_DiscoveryStartEvHdlr(UPNP_CP_OPERATION_EVENT_MSG_PL * p_payload)
{
    STATUS ret_status = OK;

    if(TRUE != UPNPMgr_IsDeviceDiscoveryInProgress(p_payload))
    {
        ret_status = UPNPMgr_StartDiscoveryOperation(p_payload);
    }
    return ret_status;
}

/******************************************************************************
 * Function:  UPNPMgr_StopDiscoveryOperation
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static STATUS UPNPMgr_StopDiscoveryOperation(UPNP_CP_OPERATION_EVENT_MSG_PL * p_payload)
{
    STATUS ret_status = NOT_OK;
    ULONG session_id = UPNPMgr_GetDiscoverySessionIDFromPayload(p_payload);

    if (session_id != UPNPMGR_DEFAULT_HANDLE)
    {
        ret_status = UPNPMgr_ExecuteDiscoveryStop(session_id);
    }

    UPNPMgr_RemoveBgDiscoveryEventInfo(session_id);
    UPNPMgr_SetDiscoverySessionID(UPNPMGR_INVALID_HANDLE);

    return ret_status;
}

/******************************************************************************
 * Function:  UPNPMgr_DiscoveryStopEvHdlr
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
STATUS UPNPMgr_DiscoveryStopEvHdlr(UPNP_CP_OPERATION_EVENT_MSG_PL * p_payload)
{
    STATUS ret_status = OK;

    if(TRUE == UPNPMgr_IsDeviceDiscoveryInProgress(p_payload))
    {
        ret_status = UPNPMgr_StopDiscoveryOperation(p_payload);
    }
    return ret_status;
}

/******************************************************************************
 * Function:   UPNPMgr_ControlUpnpCPOperation
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
STATUS UPNPMgr_ControlUpnpCPOperation(UPNP_CP_OPERATION_EVENT_PL *payload)
{
    STATUS ret_status = NOT_OK;
    UPNP_CP_OPERATION_EVENT_MSG_PL *event_payload = payload->msg_payload;

    CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UPNPMgr_ControlUpnpCPOperation",
              "p_payload->opr_cmd %d p_payload: 0x%x", event_payload->opr_cmd, event_payload));

    if(NULL != UPNPMgr_FP_CPOprEventHdlr[event_payload->opr_cmd])
    {
        ret_status = UPNPMgr_FP_CPOprEventHdlr[event_payload->opr_cmd](event_payload);
    }

    UPNPMgr_DestroyEventMsgPayload(event_payload);

    return ret_status;
}

#ifdef ENABLE_BG_UPNP_OPERATION
/******************************************************************************
 * Function:   UPNPMgr_GetBgSessionInfoByHandle
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static UPNP_CP_BG_DISCOVERY_INFO * UPNPMgr_GetBgSessionInfoByHandle(ULONG session_id)
{
    USHORT lcount = 0;
    UPNP_CP_BG_DISCOVERY_INFO * p_bg_session = NULL;

    for(lcount = 0; lcount < UPNP_MGR_MAX_BG_DISCOVERY_SESSIONS; lcount++)
    {
        if((TRUE == f_bg_discovery_session[lcount].in_use) &&
           (session_id == f_bg_discovery_session[lcount].session_id))
        {
            p_bg_session = &(f_bg_discovery_session[lcount]);
            break;
        }
    }
    return p_bg_session;
}

/******************************************************************************
 * Function:    UPNPMgr_ExecuteCachedDiscoveryEvent
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static void UPNPMgr_ExecuteCachedDiscoveryEvent(void)
{
    UPNP_CP_BG_DISCOVERY_INFO * p_bg_session = NULL;
    ULONG session_id = UPNPMGR_INVALID_HANDLE;

    p_bg_session = UPNPMgr_GetBgSessionInfoByHandle(UPNPMGR_DEFAULT_HANDLE);
    if(NULL != p_bg_session)
    {
        CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UPNPMgr_ExecuteCachedDiscoveryEvent",
                  "Executing Background Mode cached discovery event... param_bag_id: [0X%X]", p_bg_session->pbag_id));
        if(OK == UPNPMgr_ExecuteDiscoveryStart(p_bg_session->pbag_id, &session_id))
        {
            UPNPMgr_AddBgDiscoveryEventInfo(session_id, p_bg_session->pbag_id);
            UPNPMgr_RemoveBgDiscoveryEventInfo(UPNPMGR_DEFAULT_HANDLE);
            UPNPMgr_SetDiscoverySessionID(session_id);
        }
    }
}
#endif

#if ENABLE_NAVIGATOR_SERVICES
static void UPNPMgr_ExecuteCachedDiscoveryUpdateEvent(void)
{
    ULONG session_id = UPNPMGR_INVALID_HANDLE;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    session_id = UPNPMgr_GetDiscoverySessionID();
    nav_status = NAVIGATOR_API_DeviceDiscoveryRescan(&session_id);
    if(NAV_STATUS_ASYNC == nav_status)
    {
        upnpMgrUpdateDiscoveryReqInProgress = TRUE;
    }
    CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UPNPMgr_ExecuteCachedDiscoveryEvent",
        "Executing cached update discovery event nav_status %d ",nav_status));
}
#endif
/******************************************************************************
 * Function:    UPNPMgr_GetDiscoverySessionID
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static ULONG UPNPMgr_GetDiscoverySessionID(void)
{
    return f_discovery_handle;
}
#ifdef ENABLE_BG_UPNP_OPERATION
/******************************************************************************
 * Function:    UPNPMgr_FlushBgDiscoveryEvent
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static void UPNPMgr_FlushBgDiscoveryEvent(void)
{
    ULONG session_id = UPNPMgr_GetDiscoverySessionID();

    if(UPNPMGR_INVALID_HANDLE != session_id)
    {
        CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UPNPMgr_FlushBgDiscoveryEvent",
                  "Clearing Background Discovery Session 0x%x", session_id));

        if(UPNPMGR_DEFAULT_HANDLE != session_id)
        {
            (void)UPNPMgr_ExecuteDiscoveryStop(session_id);
        }

        UPNPMgr_RemoveBgDiscoveryEventInfo(session_id);
        UPNPMgr_SetDiscoverySessionID(UPNPMGR_INVALID_HANDLE);
    }
}
#endif
/******************************************************************************
 * Function:    UPNPMgr_ExecuteDiscoveryStart
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static STATUS UPNPMgr_ExecuteDiscoveryStart(PARAMBAG_PARAMETER_BAG config_pbag, ULONG * p_session_id)
{
    STATUS ret_status = OK;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_DeviceDiscoveryCallBackFn p_discovery_callback = (NAV_DeviceDiscoveryCallBackFn)UPNPMgr_DiscoveryCallBackFn;

    nav_status = NAVIGATOR_API_DeviceDiscoveryStart(p_session_id, config_pbag, p_discovery_callback);
    if(NAV_STATUS_ASYNC != nav_status)
    {
        CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UPNPMgr_ExecuteDiscoveryStart",
                  "Background Discovery Start operation failed at Navigator [error ret_status:%d]", nav_status));
        ret_status = NOT_OK;
    }
    else
    {
        upnpMgrDiscoveryReqInProgress = TRUE;
    }

    return ret_status;
}

/******************************************************************************
 * Function:    UPNPMgr_ExecuteDiscoveryStop
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static STATUS UPNPMgr_ExecuteDiscoveryStop(ULONG session_id)
{
    STATUS ret_status = OK;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    nav_status = NAVIGATOR_API_DeviceDiscoveryStop(session_id);
    if(NAV_STATUS_OK != nav_status)
    {
        CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UPNPMgr_ExecuteDiscoveryStop",
                  "Background Discovery Stop operation failed [error:%d]", nav_status));
        ret_status = NOT_OK;
    }
    return ret_status;
}

/******************************************************************************
 * Function:    UPNPMgr_UpdateNavigatorServices
 ******************************************************************************/
 /*!
 * \brief
 *
 ******************************************************************************/
static void UPNPMgr_UpdateNavigatorServices(void)
{
    BOOLEAN ip_status = UPNPMgr_GetIPAcquireStatus();
    BOOLEAN upnp_status = UPNPMgr_GetUPnPStartStatus();

    CORE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "UPNPMgr_UpdateNavigatorServices",
              "Updating NavigatorServices mode...[ip_status:%d, upnp_status:%d]",
              ip_status, upnp_status));

    if((TRUE == ip_status) && (TRUE == upnp_status))
    {
        NAVIGATOR_API_EnableServices();
#ifdef ENABLE_BG_UPNP_OPERATION
        UPNPMgr_ExecuteCachedDiscoveryEvent();
#endif
    }
    else
    {
        NAVIGATOR_API_DisableServices();
    }
}

static STATUS UPNPMgr_DisableControlPointServices(void)
{
#ifdef ENABLE_BG_UPNP_OPERATION
    UPNPMgr_FlushBgDiscoveryEvent();
#endif
    return OK;
}

/******************************************************************************
 * Function:   UPNP_MGR_ControlUpnpClientOperation
 ******************************************************************************/
 /*!
 * \brief      This function posts UPNP Control Operation event to UPNP Manager task
 *             to handle and process the given event.
 *
 * \param[in]  UPNP_CP_OPERATION*: Pointer to UPnP Client operation params
 *
 *
 * \return     OK - Success
 *             INVALID_PARAMETER - Invalid Parameter passed
 *             NOT_OK - Failure
 ******************************************************************************/
STATUS UPNP_MGR_ControlUpnpCPOperation(UPNP_CP_OPERATION * clnt_cp_opr)
{/*CQ01461482*/
    STATUS status = OK;
    UBYTE count = 0;
    UPNP_CLIENT_OPR_HDLR opr_hdlr;

    memset(&opr_hdlr, 0, sizeof(UPNP_CLIENT_OPR_HDLR));
    opr_hdlr.appl_opr_data = clnt_cp_opr;

    while((status == OK) && (UPNPMgr_FP_UpnpCPOprHdlr[count] != NULL))
    {
        status = UPNPMgr_FP_UpnpCPOprHdlr[count](&opr_hdlr);
        count++;
    }

    if(OK != status)
    {
        CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UPNP_MGR_ControlUpnpCPOperation",
          "UPNP ControPoint Operation Failed...[ErrStatus:0x%x] count[%d]", status, count));

        UPNPMgr_DestroyEventMsgPayload(opr_hdlr.p_payload);
    }

    return status;
}
#endif

