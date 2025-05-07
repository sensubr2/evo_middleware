/*
    Copyright (c) NDS Limited 2014

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <string.h>
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/*xtv include include */
#include "xtvtypes.h"
#include "uplayer.h"

/* ANSI includes */
#include "type.h"
#include "apitype.h"
#include "apiofs.h"
#include "apimodem.h"
#include "apisvm.h"
#include "apirtc.h"
#include "apixdbg.h"
#include "apicontext.h"

/*cmcf include */
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_xml.h"
#include "systemalarm.h"
#include "systemconfig.h"
#include "ca_core.h"

/*ssm upnp  include */
#include "system_common.h"
#include "ssm_common.h"
#include "ssm_upnp.h"
#include "ssm_upnp_device.h"


#include "svm_remote_device.h"
#include "svm_client.h"
#include "coredbg.h"

/*VWSS  include */
#include "vwsd_common.h"

/* Component Includes */
#include "hnsm_api.h"
#include "hnsm_common.h"
#include "hnsm_internal.h"
#include "hnsm_mem.h"
#include "hnsm_xml.h"
#include "hnsm_xml_util.h"
#include "hnsm_srv_list.h"
#include "hnsm_srv.h"
#include "hnsm_srv_util.h"
#include "hnsm_srv_player.h"
#include "hnsm_log.h"
#include "hnsm_srv_session.h"
#include "hnsm_srv_avt.h"
#include "hnsm_srv_cm.h"
#include "hnsm_srv_svm.h"
#include "hnsm_srv_bms.h"
#include "hnsm_srv_horizontal_dev.h"
#include "hnsm_srv_transfer.h"


/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#define MAX_APP_INFO_LENGTH  (200)

#define MAKE_UDN_HANDLE(UDN_ID,INDEX) (HNSMS_SRV_UDN_ID)(((uint32_t)((0x0000ffffu &\
                                       (uint32_t)(UDN_ID))<<16))|((uint32_t)(0x0000ffffu & (uint32_t)(INDEX))))
#define GET_INDEX_FROM_UDN_HANDLE(h)  ((uint16_t)(0x0000ffffu & (h)))

/*
*  ! static function variable.
*/
static HNSMS_ClientDeviceUdnInfo f_client_devices_udn_info[HNSMS_MAX_NUM_IPCLINET];
static SSM_UPNP_DeviceHdl f_device_handle = SSM_UPNP_DEVICE_HDL_INVALID;
static SSM_UPNP_ServiceHdl f_cm_service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
static SSM_UPNP_ServiceHdl f_avt_service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
static SSM_UPNP_ServiceHdl f_bms_service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
static SSM_UPNP_ServiceHdl f_vws_service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
static ULONG f_request_udn_id = 0u;   /* running counter for allocating unique session ids */
static BOOLEAN f_avt_cm_srv_enable = FALSE;



void HNSMS_GetMGWServerHostingStatus(DIAGNOSTIC_PARAMETER *diag);
void HNSMS_GetRemoteClientLocatorInfo(DIAGNOSTIC_PARAMETER *diag);
/*
*  ! static function
*/
static ULONG HNSMS_GetUniqueUdnID (void);

static void HNSMS_UpnpActionCallback(_HNSM_IN_ SSM_UPNP_ServiceHdl service_handle,
                    _HNSM_IN_ const char *action_name,
                   _HNSM_IN_  SYSTEMUTIL_XML_Node_t action_request,
                    _HNSM_OUT_ SYSTEMUTIL_XML_Node_t action_result,
                    _HNSM_IN_ void *cookie);

static HNSM_INT_STATUS HNSMS_SSMUPNPClientRegister(void);

static void HNSMS_SSMUPNPClientDeregister(void);

static void HNSMS_HandleUpnpAction(_HNSM_IN_ HNSMS_SRV_MSG_UPNP_ACTION_PAYLOAD *payload);

static void HNSMS_HandleNotifyRBStatusForVerticalDevice(_HNSM_IN_ HNSMS_SESSION_NOTIFY_RB_STATUS_PAYLOAD *payload);

static HNSM_INT_STATUS HNSMS_ProcessUpnpActionEvent(_HNSM_IN_ const HNSM_XML_Action *action_request,
   _HNSM_IN_ HNSM_XML_Results *action_response,
    _HNSM_OUT_ HNSMS_SRV_AsyncActionData *asyncData,
   _HNSM_OUT_ LONG *error_code,
   _HNSM_OUT_ BYTE **error_text);

static HNSM_INT_STATUS HNSMS_CacheResponseForUnpAction(_HNSM_IN_ const HNSMS_SRV_MSG_UPNP_ACTION_PAYLOAD *payload,
            _HNSM_IN_ HNSM_XML_Action *action_request,
            _HNSM_OUT_ HNSMS_SRV_AsyncActionData *asyncData);

static void HNSMS_HandleTimeOut(const HNSM_SRV_MSG_TIMEOUT_PAYLOAD *payload);

static BOOLEAN HNSMS_IsActionSync( _HNSM_IN_ HNSM_XML_ActionType action_type,
    _HNSM_IN_ HNSM_INT_STATUS status,
    _HNSM_OUT_ LONG *error_code,
    _HNSM_OUT_ BYTE **error_text);

static void HNSMS_ReadServiceParams(_HNSM_OUT_ HNSMS_SERVICE_PARAMS* AVT_service_params,
    _HNSM_OUT_ HNSMS_SERVICE_PARAMS* CM_service_params,_HNSM_OUT_ HNSMS_SERVICE_PARAMS* BMS_service_params,
    _HNSM_OUT_ HNSMS_SERVICE_PARAMS* VWS_service_params);

static void HNSMS_PraseServiceParams(_HNSM_IN_ SYSTEMCONFIG_HANDLE common_cfg_file_handle,
    _HNSM_OUT_ HNSMS_SERVICE_PARAMS* AVT_service_params,
    _HNSM_OUT_ HNSMS_SERVICE_PARAMS* CM_service_params,
    _HNSM_OUT_ HNSMS_SERVICE_PARAMS* BMS_service_params,
    _HNSM_OUT_ HNSMS_SERVICE_PARAMS* VWS_service_params);

static void HNSMS_CopyDefaultServiceParamter(_HNSM_OUT_ HNSMS_SERVICE_PARAMS* AVT_service_params,
    _HNSM_OUT_ HNSMS_SERVICE_PARAMS* CM_service_params,_HNSM_OUT_ HNSMS_SERVICE_PARAMS* BMS_service_params,
    _HNSM_OUT_ HNSMS_SERVICE_PARAMS* VWS_service_params);

static void HNSMS_DevicesInit(void);

static void HNSMS_HandleSessionEvent(_HNSM_IN_ HNSMS_EVENT_NOTIFY * payload);

static void HNSMS_HandleSVMEventPMTUpdate(_HNSM_IN_ HNSMS_SVM_SESSION_PMT_UPDATE_PAYLOAD  *payload);

static void HNSMS_HandleSVMEventLicenseBlobUpdate( _HNSM_IN_ HNSMS_SVM_SESSION_LICENSE_DATA_UPDATE_PAYLOAD  *payload);

static void HNSMS_HandleSVMEventEitPfUpdate( _HNSM_IN_ HNSMS_SVM_SESSION_EIT_PF_UPDATE_PAYLOAD  *payload);


static void HNSMS_HandleSVMEventSignalStatusUpdate( _HNSM_IN_ HNSMS_SVM_SESSION_SIGNAL_STATUS_UPDATE_PAYLOAD  *payload);

/*Added as extern to supress the warning . Logicall Ther is dependency to add inner VWS header */
extern void HNSMS_CreatePlaySessionHandler(HNSMS_SESSION_CREATE_PLAYSESSION_PAYLOAD *payload);
extern void HNSMS_KeepAlivePlaySessionHandler(HNSMS_SESSION_KEEPALIVE_PLAYSESSION_PAYLOAD *payload);
extern void HNSMS_DeletePlaySessionHandler(HNSMS_SESSION_DELETE_PLAYSESSION_PAYLOAD *payload);
extern void HNSMS_GetPlaySessionHandler(HNSMS_SESSION_GET_PLAYSESSION_PAYLOAD *payload);
extern HDI_STATUS HDISHIM_SendAppInfo(XCONNECTION xconnection, char *app_info, BOOLEAN is_update);
extern XCONNECTION CONTEXT_GetXconnection(CONTEXT_ID context_id);

/*HNSM_INT_STATUS HNSMS_BMS_GetSystemStatus(_HNSM_IN_   const HNSM_XML_Action *action_request,
                                _HNSM_OUT_  HNSM_XML_Results *action_response,
                                _HNSM_OUT_  LONG *error_code,
                                _HNSM_OUT_  BYTE **error_text);*/
/*HNSM_INT_STATUS HNSMS_BMS_InitializeSystemStatusResult(_HNSM_IN_ SYSTEM_STATUS_INFO_TYPE system_status_mask,
                                HNSM_XML_BMS_SystemStatus_Res *bms_system_status_res);*/

/****************************************************************************
*
*  Function Name:  HNSMS_Init
*  Description   :    initialises HNSM server.HNSMS register itself with SSM_UPNP.
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSM_INT_STATUS HNSMS_Init(void)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION(("HNSMS_Init"));
    HNSM_LOG_FN_ENTRY() ;

    /* Initialize all sessions of hnsms */
    HNSMS_SessionInit();

    /* Initialize all devices of hnsms */
    HNSMS_DevicesInit();

#if (defined ENABLE_SYNC_AND_GO )
    HNSMS_Transfer_Initialize();
#endif

    /* Registering with unified player */
    if (HNSM_INT_STATUS_OK != HNSMS_PLAYER_Init())
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "HNSM_PLAYER_Init failed"));
    }
    else
    {
        if (HNSM_INT_STATUS_OK != HNSMS_SSMUPNPClientRegister())
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "HNSMS_SSMUPNPClientRegister failed"));
            HNSMS_PLAYER_Term();
        }
        else
        {
            status = HNSM_INT_STATUS_OK;
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Registration UPNP client with hnsm is succesful"));
        }
    }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO, "return status [%d]", status));
    HNSM_LOG_FN_EXIT();
    return status;
}

/****************************************************************************
*
*  Function Name:  HNSMS_Term
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSM_INT_STATUS HNSMS_Term(void)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION(("HNSMS_Term"));
    HNSM_LOG_FN_ENTRY() ;
#if (defined ENABLE_SYNC_AND_GO )
    HNSMS_Transfer_UnInitialize();
#endif

    HNSMS_SessionTerm();

    status = HNSMS_PLAYER_Term();
    HNSMS_SSMUPNPClientDeregister();

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO, "return status [%d]", status));
    HNSM_LOG_FN_EXIT();
    return status;
}

/****************************************************************************
*
*  Function Name:  HNSMS_DevicesInit
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_DevicesInit(void)
{
    ULONG idx = 0;

    memset((void *)f_client_devices_udn_info, 0x00, (HNSMS_MAX_NUM_IPCLINET * sizeof(HNSMS_ClientDeviceUdnInfo)));

    for (idx = 0; idx < HNSMS_MAX_NUM_IPCLINET; idx++)
    {
        f_client_devices_udn_info[idx].udn_id = HNSMS_UDN_ID_ILLEGAL;
        f_client_devices_udn_info[idx].device_udn[0] = '\0';
        f_client_devices_udn_info[idx].num_of_active_sessions = 0;
    }
}

/****************************************************************************
*
*  Function Name:  HNSMS_ReceiveMessage
*  Description   :    Receive messgae from HNSM task to process it further.
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void  HNSMS_ReceiveMessage (_HNSM_IN_ ULONG event, _HNSM_IN_ void* payload)
{
    HNSM_DECLARE_FUNCTION(("HNSMS_ReceiveMessage"));
    HNSM_LOG_FN_ENTRY();

   HNSM_LOG_EVENT((HNSM_TRACE_INFO_INFO, "event [%d]",event)); 
    if (payload != NULL)
    {
        switch ((EV_HNSMS_SRV_MSG_TYPE)event)
        {
            case  EV_HNSMS_SRV_MSG_TYPE_ACTION:
                HNSMS_HandleUpnpAction((HNSMS_SRV_MSG_UPNP_ACTION_PAYLOAD *)payload);
                break;

            case  EV_HNSMS_SRV_MSG_TYPE_TIMEOUT:
                HNSMS_HandleTimeOut((HNSM_SRV_MSG_TIMEOUT_PAYLOAD *)payload);
                break;

            case EV_HNSMS_SRV_MSG_TYPE_SESSION_EVENT:
                HNSMS_HandleSessionEvent((HNSMS_EVENT_NOTIFY *)payload);
                break;

            case EV_HNSMS_SRV_MSG_TYPE_PLAYER:
                HNSMS_HandlePlayerEvent((HNSMS_SESSION_PLAYER_EVENT_PAYLOAD *) payload);
                break;

            case EV_HNSMS_SRV_MSG_TYPE_PLAYER_ERROR:
                HNSMS_HandlePlayerError((HNSMS_PLAYER_ERROR_PAYLOAD *) payload);
                break;

#ifdef ENABLE_REF_API_SUPPORT
            case EV_HNSMS_SRV_MSG_TYPE_CREATE_PLAYSESSION:
            {
                HNSMS_CreatePlaySessionHandler((HNSMS_SESSION_CREATE_PLAYSESSION_PAYLOAD*)payload);
            }
            break;

            case  EV_HNSMS_SRV_MSG_TYPE_KEEPALIVE_PLAYSESSION:
            {
                HNSMS_KeepAlivePlaySessionHandler((HNSMS_SESSION_KEEPALIVE_PLAYSESSION_PAYLOAD*)payload);
            }
            break;

            case  EV_HNSMS_SRV_MSG_TYPE_DELETE_PLAYSESSION:
            {
                HNSMS_DeletePlaySessionHandler((HNSMS_SESSION_DELETE_PLAYSESSION_PAYLOAD*)payload);
            }
            break;


            case  EV_HNSMS_SRV_MSG_TYPE_GET_PLAYSESSION:
            {
                HNSMS_GetPlaySessionHandler((HNSMS_SESSION_GET_PLAYSESSION_PAYLOAD*)payload);
            }
            break;
#endif
            case EV_HNSMS_SRV_MSG_TYPE_NOTIFY_RB_STATUS:
            {
                HNSMS_HandleNotifyRBStatusForVerticalDevice((HNSMS_SESSION_NOTIFY_RB_STATUS_PAYLOAD*)payload);
            }
            break;
            case  EV_HNSMS_SRV_MSG_TYPE_SERVICE_RESPONSE:
            case  EV_HNSMS_SRV_MSG_TYPE_DEVICE_EVENT:
            case  EV_HNSMS_SRV_MSG_TYPE_UNDEFINED:
            case  EV_HNSMS_SRV_MSG_TYPE_LAST:
            default:
                HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN, "Unsupoorted events"));
                break;
        }
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "playload is null"));
    }

    HNSM_LOG_FN_EXIT();
}

/****************************************************************************
*
*  Function Name : HNSMS_SSMUPNPClientRegister
*  Description   : register HNSM server to SSM_UPNP.
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static HNSM_INT_STATUS HNSMS_SSMUPNPClientRegister(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    HNSM_INT_STATUS stat = HNSM_INT_STATUS_NOT_OK;
    HNSMS_SERVICE_PARAMS CM_service_params = {{0}};
    HNSMS_SERVICE_PARAMS AVT_service_params = {{0}};
    HNSMS_SERVICE_PARAMS BMS_service_params = {{0}};
    HNSMS_SERVICE_PARAMS VWS_service_params = {{0}};


    HNSM_DECLARE_FUNCTION(("HNSMS_SSMUPNPClientRegister"));

    // Read AVR service params
    HNSMS_ReadServiceParams(&AVT_service_params,&CM_service_params,&BMS_service_params,&VWS_service_params);

    do {
        status = SSM_UPNP_Device_CreateEx2("EvolutionMediaGateway", &f_device_handle);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "SSM_UPNP_Device_CreateEx2  failed !!!!!!!status %d", status));
            break;
        }

        status = SSM_UPNP_Device_CreateServiceEx(f_device_handle, HNSM_UPNP_SERVICE_FILE_NAME_CM,
                                                 (const char*)CM_service_params.domain,
                                                 (const char*)CM_service_params.name,
                                                 (uint8_t)CM_service_params.ver ,
                                                 &f_cm_service_handle);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "CM Service creation failed !!!!status %d", status));
            break;
        }

        status = SSM_UPNP_Device_ServiceAction_AddAsyncCallback(f_cm_service_handle, NULL /* all actions */,
                                                                HNSMS_UpnpActionCallback);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "CM callback Registartion  failed !!!status %d", status));
            break;
        }

        status = SSM_UPNP_Device_CreateServiceEx(f_device_handle, HNSM_UPNP_SERVICE_FILE_NAME_AVT,
                                                 (const char*)AVT_service_params.domain,
                                                 (const char*)AVT_service_params.name,
                                                 (uint8_t)AVT_service_params.ver ,&f_avt_service_handle);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Avt Service creation failed !!!!status %d", status));
            break;
        }

        status = SSM_UPNP_Device_ServiceAction_AddAsyncCallback(f_avt_service_handle, NULL /* all actions */,
                                                                HNSMS_UpnpActionCallback);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "AVT callback Registartion  failed !!!!status %d", status));
            break;
        }

        status = SSM_UPNP_Device_CreateServiceEx(f_device_handle, HNSM_UPNP_SERVICE_FILE_NAME_BMS,
                                                 (const char*)BMS_service_params.domain,
                                                 (const char*)BMS_service_params.name,
                                                 (uint8_t)BMS_service_params.ver ,&f_bms_service_handle);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "BMS Service creation failed !!!!status %d", status));
            break;
        }

        status = SSM_UPNP_Device_ServiceAction_AddAsyncCallback(f_bms_service_handle, NULL /* all actions */,
                                                                HNSMS_UpnpActionCallback);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "BMS callback Registartion  failed !!!!status %d", status));
            break;
        }

        status = SSM_UPNP_Device_CreateServiceEx(f_device_handle, (char*)VWS_DEVICE_SERVICE_DESC_FILE,
                                                 (const char*)VWS_service_params.domain,
                                                 (const char*)VWS_service_params.name,
                                                 (uint8_t)VWS_service_params.ver ,&f_vws_service_handle);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "VWS Service creation failed !!!!status %d", status));
            break;
        }

        /* set initial value for the state variable */
        /* notify initial value for LAST_CHANGE state variable.
              * required by SSM (mentioned in the AVTransport spec)
              * currently we send an empty document.
              * TODO: The document should contain a set of (virtual) StateVariables with default states
              */

        HNSMS_NotifyStateVariable(NULL, 0u);

        stat = HNSM_INT_STATUS_OK;
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "HNSM Upnp device registratiion is succesful"));
    }while(0);

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO, "system status [%d] HNSM stat [%d]", status , stat));
    HNSM_LOG_FN_EXIT();
    return stat;
}
/****************************************************************************
*
*  Function Name:  HNSMS_SSMUPNPClientDeregister
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_SSMUPNPClientDeregister(void)
{
    if (f_device_handle != SSM_UPNP_DEVICE_HDL_INVALID)
    {
         SSM_UPNP_Device_Disable(f_device_handle);
    }

     if (f_bms_service_handle != SSM_UPNP_SERVICE_HDL_INVALID)
    {
        SSM_UPNP_Device_DestroyService(f_bms_service_handle);
        f_bms_service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
    }

    if (f_avt_service_handle != SSM_UPNP_SERVICE_HDL_INVALID)
    {
        SSM_UPNP_Device_DestroyService(f_avt_service_handle);
        f_avt_service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
    }

    if (f_cm_service_handle != SSM_UPNP_SERVICE_HDL_INVALID)
    {
        SSM_UPNP_Device_DestroyService(f_cm_service_handle);
        f_cm_service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
    }

    if (f_device_handle != SSM_UPNP_DEVICE_HDL_INVALID)
    {
        SSM_UPNP_Device_Destroy(f_device_handle);
        f_device_handle = SSM_UPNP_DEVICE_HDL_INVALID;
    }

}
/****************************************************************************
*
*  Function Name:  HNSMS_StartService
*  Description   :    Start the HNSM server.
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSM_INT_STATUS HNSMS_StartService(void)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SSM_UPNP_STATUS_ERROR;

    HNSM_DECLARE_FUNCTION(("HNSMS_StartService"));
    HNSM_LOG_FN_ENTRY() ;

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "HNSM f_device_handle [%d] f_avt_cm_srv_enable %d",
                    f_device_handle, f_avt_cm_srv_enable));

    /* Enable service only if it is disabled */
    if ((f_device_handle != SSM_UPNP_DEVICE_HDL_INVALID) && (f_avt_cm_srv_enable == FALSE))
    {
         sys_status = SSM_UPNP_Device_Enable( f_device_handle, SSM_UPNP_DEFAULT_EXPIRY_TIME);
         HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "SSM_UPNP_Device_Enable status %d", sys_status));

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "SSM_UPNP_Device_Enable failed !!!"));
        }
        else
        {
            f_avt_cm_srv_enable = TRUE;
            status = HNSM_INT_STATUS_OK;
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "SSM_UPNP_Device_Enable succesful !!!"));
            MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSB3", "Advertise As Gateway"));
        }
    }
    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO, "HNSM status [%d] f_avt_cm_srv_enable [%d]",
        status, f_avt_cm_srv_enable));
    HNSM_LOG_FN_EXIT();
    return status;
}

/****************************************************************************
*
*  Function Name:  HNSMS_StopService
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSM_INT_STATUS HNSMS_StopService(void)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SSM_UPNP_STATUS_ERROR;

    HNSM_DECLARE_FUNCTION(("HNSMS_StopService"));
    HNSM_LOG_FN_ENTRY() ;

    /* Disable service only if it is enabled */
    if ((f_device_handle != SSM_UPNP_DEVICE_HDL_INVALID) && (f_avt_cm_srv_enable == TRUE))
    {
        sys_status = SSM_UPNP_Device_Disable(f_device_handle);
        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "SSM_UPNP_Device_Disable failed !!!"));
        }
        else
        {
            HNSMS_StopAllActiveSessions();
            /* set the service enable/disable flag*/
            f_avt_cm_srv_enable = FALSE;
            status = HNSM_INT_STATUS_OK;
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "SSM_UPNP_Device_Disable sucessful !!!"));
         }
     }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO, "HNSM status [%d] f_avt_cm_srv_enable %d", status,
        f_avt_cm_srv_enable));
    HNSM_LOG_FN_EXIT();
    return status;
}

/****************************************************************************
*
*  Function Name:  HNSMS_HandleUpnpAction
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_HandleUpnpAction(_HNSM_IN_ HNSMS_SRV_MSG_UPNP_ACTION_PAYLOAD *payload)
{
    HNSM_INT_STATUS status;
    SYSTEM_STATUS sys_status = SSM_UPNP_STATUS_OK;
    HNSM_XML_Action action_request;
    HNSM_XML_Results action_response;
    LONG error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
    BYTE *error_text = NULL;
    HNSMS_SRV_AsyncActionData asyncData = {0};

    HNSM_DECLARE_FUNCTION(("HNSMS_HandleUpnpAction"));
    HNSM_LOG_FN_ENTRY() ;

    memset(&action_request,0x0,sizeof(action_request));
    memset(&action_response,0x0,sizeof(action_response));

    /* parse the action request */
    if (HNSM_INT_STATUS_OK == (status = HNSM_XML_Action_ParseNode(payload->action_request, &action_request)))
    {
        status = HNSMS_ProcessUpnpActionEvent( &action_request, &action_response, &asyncData, &error_code, &error_text);
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "HNSMS_ProcessUpnpActionEvent action_request.action_type  [%d] status[%d] ",
         action_request.action_type, status));

    /* If it's a query (get) action, don't send the results now,
        * keep the payload node and when the result of the query will come, send the result xml to the client.
        * Unless there was a failure at this stage already, and we send the results immediately even for get actions.
        */

    if (HNSMS_IsActionSync( action_request.action_type, status, &error_code, &error_text))
    {
        /* generate the response.
              * If an error occurred here, the SSM_UPNP API will be called with an error code
              * and it's not necessary to fill the action_response.
              */
        if ((status == HNSM_INT_STATUS_OK)
            && (error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            && (error_text == NULL))
        {
            action_response.action_type = action_request.action_type;
            status = HNSM_XML_ActionRes_GenerateNode(payload->action_result, &action_response);
        }

        /* if something along the way failed, just set a generic error code */
        if  ((status != HNSM_INT_STATUS_OK) && (error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS))
        {
            HNSMS_Util_SetErrorCode(E_HNSM_UPNP_ERROR_501_INTERNAL_SERVER_ERROR, &error_code, &error_text);
        }

        sys_status = SSM_UPNP_Device_ServiceActionResults(payload->service_handle,
                            (char*)HNSM_XML_ActionType2Str(action_request.action_type),
                            payload->action_request,
                            payload->action_result,
                            /* current implementation is a bit buggy (see CQ541550); for now, the next two params
                                            are pointers, and should be NULL in case of success */
                            (int32_t *)((error_code == SSM_UPNP_SOAP_E_ACTION_SUCCESS) ? NULL : &error_code),
                            (char **)((error_text == NULL) ? NULL : &error_text),
                            (void *)payload->cookie);

        if (SSM_UPNP_STATUS_OK == sys_status)
        {
            status = HNSM_INT_STATUS_OK;
            switch(action_response.action_type)
            {
                case HNSM_XML_ActionType_CM_PrepareForConnection:
                    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 2", "Sent PrepareForConnection response to IPC AVT Instance Id %d", action_response.params.cm_prepare_res.AVTransportID));
                    break;

                case HNSM_XML_ActionType_CM_ConnectionComplete:
                    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS STOP 11", "Sent Connection Complete response to IPC CM ID %u", action_request.params.cm_comp.ConnectionID));
                    break;

                case HNSM_XML_ActionType_AVT_SetNextAVTransportURI:
                    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 4", "Sent SetNextAVTransportURI response to IPC AVT Instance Id %d", action_request.InstanceID));
                    break;

                case HNSM_XML_ActionType_AVT_SetAVTransportURI:
                    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 6", "Sent SetAVTransportURI response to IPC AVT Instance Id %d", action_request.InstanceID));
                    break;

                case HNSM_XML_ActionType_AVT_Play:
                    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 8", "Sent AVTPlay response to IPC AVT Instance Id %d", action_request.InstanceID));
                    break;

                case HNSM_XML_ActionType_BMS_GetServiceListUpdate:
                    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Sent HNSM_XML_ActionType_BMS_GetServiceListUpdate response to IPC"));
                    break;

                case HNSM_XML_ActionType_AVT_StartRB:
                    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Sent HNSM_XML_ActionType_AVT_StartRB response to IPC"));
                    break;

                /*Added to curb the warning */
                case HNSM_XML_ActionType_AVT_Seek:
                case HNSM_XML_ActionType_AVT_GetSpeed:
                    break;

                case HNSM_XML_ActionType_AVT_Stop:
                    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Sent HNSM_XML_ActionType_AVT_Stop response to IPC"));
                    break;

                case HNSM_XML_ActionType_AVT_Pause:
                    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Sent HNSM_XML_ActionType_AVT_PAUSE response to IPC"));
                    break;
                case HNSM_XML_ActionType_AVT_GetPlaybackInfo:
                    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Sent HNSM_XML_ActionType_AVT_GetPlaybackInfo response to IPC"));
                    break;

                case HNSM_XML_ActionType_AVT_SetPosition:
                    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Sent HNSM_XML_ActionType_AVT_SetPosition response to IPC"));
                    break;

                case HNSM_XML_ActionType_AVT_GetDurationInfo:
                case HNSM_XML_ActionType_AVT_SetDisplayTarget:
                case HNSM_XML_ActionType_AVT_SetKeepAlive:
                case HNSM_XML_ActionTypeLast:
                    HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN, "Not supported Action  !!!"));
                default :
                        break;
            }
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "RESULT IS SUCCESFULLY POSTED TO CLIENT"));
        }
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "SSM_UPNP_Device_ServiceActionResults status[%d] ", sys_status));
    }
    else
    {
        if (status == HNSM_INT_STATUS_OK)
        {
            status = HNSMS_CacheResponseForUnpAction(payload, &action_request, &asyncData);
        }
    }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO, "return status [%d]", status));
    HNSM_LOG_FN_EXIT();
}

/****************************************************************************
*
*  Function Name:  HNSMS_HandleNotifyRBStatusForVerticalDevice
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_HandleNotifyRBStatusForVerticalDevice(_HNSM_IN_ HNSMS_SESSION_NOTIFY_RB_STATUS_PAYLOAD *payload)
{
    HNSMS_Session *session = NULL;
    HNSM_XML_VariableState state_variable;
    E_HNSM_XML_RB_STATUS rb_status = E_HNSM_XML_RB_STATUS_LAST;

    HNSM_DECLARE_FUNCTION("HNSMS_HandleNotifyRBStatusForVerticalDevice");

    session = HNSMS_SessionGetByHNSMSSessionHandle(payload->session_handle);

    state_variable.variable_type = E_HNSM_XML_VariableType_AVT_RBStatus;
    state_variable.InstanceID = session->AVTransportID;

    switch(payload->rb_status)
    {
        case HNSMS_RB_STATUS_RB_STARTED:
            rb_status = E_HNSM_XML_RB_STATUS_STARTED;
            break;
        case HNSMS_RB_STATUS_RB_STOPPED:
            rb_status = E_HNSM_XML_RB_STATUS_STOPPED;
            break;
        default:
            break;
    }
    state_variable.specific.rbStatus = rb_status;

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "AVTransportID [%d] rb_status [%d] ",
         session->AVTransportID ,
         rb_status));

    HNSMS_NotifyStateVariable(&state_variable,1U);
}

/****************************************************************************
*
*  Function Name:  HNSMS_CacheResponseForUnpAction
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static HNSM_INT_STATUS HNSMS_CacheResponseForUnpAction(_HNSM_IN_ const HNSMS_SRV_MSG_UPNP_ACTION_PAYLOAD *payload,
            _HNSM_IN_ HNSM_XML_Action *action_request,
            _HNSM_OUT_ HNSMS_SRV_AsyncActionData *asyncData)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    HNSMS_LIST_NODE *pNode = NULL;
    /*for get actions ,keep the payload data as a node in the session's qAsync_action_list,
         send the results when the answer will be available.*/
    HNSMS_Session* session = NULL;

    HNSM_DECLARE_FUNCTION(("HNSMS_CacheResponseForUnpAction"));
    HNSM_LOG_FN_ENTRY() ;

    /*keep a node in the list with query id , result document,request document and cookie.*/
    session = HNSMS_SessionGetByAVTransportID(action_request->InstanceID);

    if(session != NULL)
    {
     /*cache the result in asynch data*/
    asyncData->cookie = payload->cookie;
    asyncData->action_request = payload->action_request;
    asyncData->action_result = payload->action_result;
    asyncData->action_type = action_request->action_type;

    status = HNSMS_LIST_AddNodeToTail (session->qAsync_action_list, &pNode,
                                       asyncData, sizeof (HNSMS_SRV_AsyncActionData));
    }
    else
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL, "Could not locate session for action type:[%d]", action_request->action_type));
    }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO, "return status [%d]", status));
    return status;
}

/****************************************************************************
*
*  Function Name:  HNSMS_HandleTimeOut
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_HandleTimeOut(_HNSM_IN_ const HNSM_SRV_MSG_TIMEOUT_PAYLOAD *payload)
{
    HNSMS_Session *session = NULL;

    HNSM_DECLARE_FUNCTION(("HNSMS_HandleTimeOut"));

    session = HNSMS_SessionGetByHNSMSSessionHandle((HNSMS_SESSION_HANDLE)payload->user_data);

    if ((session != NULL) && (session->timeOutAlarmHdl == payload->timeoutHdl))
    {
        /* set timer as canceled*/
        session->timeOutAlarmHdl = SYSTEMALARM_HANDLE_ILLEGAL;
        session->session_error = E_HNSMS_SESSION_ERROR_TYPE_TIMEOUT;

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,
                    "Timed out hnsm session handle[%d] session state %d player_session_handle %d, session info 0x[%x]",
                    session->SessionHandle,
                    session->hnsms_session_state,
                    session->player_session_handle,
                    session->SessionInfo));

        if(session->SessionInfo & E_HNSMS_SESSION_INFO_VERTICAL_DEV)
        {
            (void)HNSMS_StopSessionOnError(session);
        }
        else
        {
            /*For horizontal device*/
            (void)HNSMS_StopHorizontalSession(session);
        }
    }
}

/****************************************************************************
*
*  Function Name:  HNSMS_HandleSVMEventPMTUpdate
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_HandleSVMEventPMTUpdate(_HNSM_IN_ HNSMS_SVM_SESSION_PMT_UPDATE_PAYLOAD  *payload)
{
    HNSMS_Session *session = NULL;
    HNSM_XML_VariableState state_variable;

    HNSM_DECLARE_FUNCTION("HNSMS_HandleSVMEventPMTUpdate");

    session = HNSMS_SessionGetByContextID(payload->context_id);

    state_variable.variable_type = E_HNSM_XML_VariableType_AVT_NewPSI;
    state_variable.InstanceID = session->AVTransportID;

    state_variable.specific.pmtData.pmt_data_size = payload->pmt_size;
    state_variable.specific.pmtData.pmt_data = payload->pmt_data;

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "AVTransportID %d pmt_size [%d]",
                    session->AVTransportID ,
                    payload->pmt_size));
    HNSMS_NotifyStateVariable(&state_variable,1U);

    /*Free the memory which is allocated during SVM callback */
    HNSM_Mem_Free(state_variable.specific.pmtData.pmt_data);

}

/****************************************************************************
*
*  Function Name:  HNSMS_HandleSVMEventLicenseBlobUpdate
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_HandleSVMEventLicenseBlobUpdate( _HNSM_IN_ HNSMS_SVM_SESSION_LICENSE_DATA_UPDATE_PAYLOAD  *payload)
{
    HNSMS_Session *session = NULL;
    HNSM_XML_VariableState state_variable;

    HNSM_DECLARE_FUNCTION("HNSMS_HandleSVMEventLicenseBlobUpdate");

    session = HNSMS_SessionGetByContextID(payload->context_id);

    state_variable.variable_type = E_HNSM_XML_VariableType_AVT_LicenseDataUpdate;
    state_variable.InstanceID = session->AVTransportID;

    state_variable.specific.licenseData.license_blob = payload->license_blob;
    state_variable.specific.licenseData.license_blob_size = payload->license_blob_size;
    state_variable.specific.licenseData.license_id = payload->license_id;
    state_variable.specific.licenseData.license_id_size = payload->license_id_size;

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "session->AVTransportID %d payload->license_blob_size [%d] "
        "payload->license_blob [0x%x] payload->license_id [0x%x], payload->license_id_size [%d]",
         session->AVTransportID,
         payload->license_blob_size,
         payload->license_blob,
         payload->license_id,
         payload->license_id_size));

    HNSMS_NotifyStateVariable(&state_variable,1U);

    /*Free the memory which is allocated during SVM callback */
    HNSM_Mem_Free(state_variable.specific.licenseData.license_id);
    HNSM_Mem_Free(state_variable.specific.licenseData.license_blob);

}

/****************************************************************************
*
*  Function Name:  HNSMS_HandleSVMEventSignalStatusUpdate
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_HandleSVMEventSignalStatusUpdate( _HNSM_IN_ HNSMS_SVM_SESSION_SIGNAL_STATUS_UPDATE_PAYLOAD  *payload)
{
    HNSMS_Session *session = NULL;
    HNSM_XML_VariableState state_variable;

    HNSM_DECLARE_FUNCTION("HNSMS_HandleSVMEventSignalStatusUpdate");

    session = HNSMS_SessionGetByContextID(payload->context_id);

    state_variable.variable_type = E_HNSM_XML_VariableType_AVT_SSI;
    state_variable.InstanceID = session->AVTransportID;

    state_variable.specific.signalStatus = payload->signal_status;

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "AVTransportID %d signal_status [%d]",
         session->AVTransportID ,
         payload->signal_status));

    HNSMS_NotifyStateVariable(&state_variable, 1U);

}

/****************************************************************************
*
*  Function Name:  HNSMS_HandleSVMEventCADRMFingerPrint
*  Description   : send the finger print to all the active Vertical devices (IPC)
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_HandleSVMEventCADRMFingerPrint(_HNSM_IN_ HNSMS_SVM_CADRM_FINGER_PRINT_PAYLOAD *payload)
{
    HNSM_XML_VariableState state_variable;
    uint8_t idx = 0;
    uint8_t max_sessions = HNSMS_MAX_SESSIONS;
    HNSMS_Session *session = NULL;
    char    app_info[MAX_APP_INFO_LENGTH];
    HNSMS_SESSION_HANDLE hnsms_session_handles[HNSMS_MAX_SESSIONS];
    HNSMS_Session  *hnsms_session;
    XCONNECTION xcon = XCONNECTION_INVALID;

    HNSM_DECLARE_FUNCTION("HNSMS_HandleSVMEventCADRMFingerPrint");
    OVERT_FINGER_PRINT_INFO ofp_info = {0};


    state_variable.variable_type = E_HNSM_XML_VariableType_AVT_CADRM_FingerPrint;

    /* Note: for EMM based sent the Finger print to all IPC clients
    * for ECM based finger print, send only to the particular IPC client
    */

    ofp_info.ofp_source = payload->ofp_info.ofp_source;
    ofp_info.ofp_active = payload->ofp_info.ofp_active;

    if(ofp_info.ofp_active == TRUE)
    {
        memcpy_s(
            &ofp_info.text,
            MAX_OFP_TEXT_LENGTH,
            &payload->ofp_info.text,
            MAX_OFP_TEXT_LENGTH);

        ofp_info.text_length = payload->ofp_info.text_length;

        memcpy_s(
            &ofp_info.region_data,
            OFP_REGION_DATA_LENGTH,
            &payload->ofp_info.region_data,
            OFP_REGION_DATA_LENGTH);
    }

    if(ofp_info.ofp_source == OFP_SOURCE_EMM)
    {
        HNSMS_SessionGetActiveVerticalHorizontalStreamingSessions(&hnsms_session_handles[0], &max_sessions);

        for (idx = 0u; idx < max_sessions; idx++)
        {
            hnsms_session = HNSMS_SessionGetByHNSMSSessionHandle(hnsms_session_handles[idx]);

            if (hnsms_session != NULL)
            {
                if(hnsms_session->SessionInfo & E_HNSMS_SESSION_INFO_HORIZONTAL_DEV)
                {
                    CA_GetFprintDatainString(&ofp_info,app_info);
                    xcon = CONTEXT_GetXconnection(hnsms_session->context_id);

                    if (xcon != XCONNECTION_INVALID)
                    {
                        HDISHIM_SendAppInfo(xcon,app_info,TRUE);
                        HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "xcon = %d app_info = [%s]",
                                    xcon,
                                    app_info));
                    }
                    else
                    {
                        HNSM_LOG_ERROR ((HNSM_TRACE_INFO_WARN, "Failed to Send FP to HORIZONTAL_DEV for session_handle=%d context id=%d",
                                        hnsms_session->SessionHandle,
                                        hnsms_session->context_id));
                    }
                }
                else
                {
                    state_variable.InstanceID = hnsms_session->AVTransportID;
                    state_variable.specific.caDrmFingerPrint.ofp_source = (UBYTE) ofp_info.ofp_source;
                    state_variable.specific.caDrmFingerPrint.ofp_active = ofp_info.ofp_active;
                    state_variable.specific.caDrmFingerPrint.text_length = ofp_info.text_length;
                    memcpy_s(state_variable.specific.caDrmFingerPrint.region_data,OFP_REGION_DATA_LENGTH,ofp_info.region_data,OFP_REGION_DATA_LENGTH);
                    memcpy_s(state_variable.specific.caDrmFingerPrint.text,MAX_OFP_TEXT_LENGTH,ofp_info.text,MAX_OFP_TEXT_LENGTH);


                    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "AVTransportID [%ld] ofp_source [%d] "
                                              "ofp_active [%d] region_data [%d] text [%s] text_length [%d]",
                                              state_variable.InstanceID ,
                                              state_variable.specific.caDrmFingerPrint.ofp_source,
                                              state_variable.specific.caDrmFingerPrint.ofp_active,
                                              state_variable.specific.caDrmFingerPrint.region_data[0],
                                              state_variable.specific.caDrmFingerPrint.text,
                                              state_variable.specific.caDrmFingerPrint.text_length));

                    HNSMS_NotifyStateVariable(&state_variable,1U);

                }
            }
        }

    }
    else /* OFP_SOURCE_ECM */
    {
        session = HNSMS_SessionGetByContextID(payload->context_id);
        state_variable.InstanceID = session->AVTransportID;
        state_variable.specific.caDrmFingerPrint.ofp_source = (UBYTE) ofp_info.ofp_source;
        state_variable.specific.caDrmFingerPrint.ofp_active = ofp_info.ofp_active;
        state_variable.specific.caDrmFingerPrint.text_length = ofp_info.text_length;
        memcpy_s(state_variable.specific.caDrmFingerPrint.region_data,OFP_REGION_DATA_LENGTH,ofp_info.region_data,OFP_REGION_DATA_LENGTH);
        memcpy_s(state_variable.specific.caDrmFingerPrint.text,MAX_OFP_TEXT_LENGTH,ofp_info.text,MAX_OFP_TEXT_LENGTH);


        HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "AVTransportID %ld ofp_source [%d] "
                                   "ofp_active [%d] region_data [%d] text [%s] text_length [%d]",
                                   state_variable.InstanceID ,
                                   state_variable.specific.caDrmFingerPrint.ofp_source,
                                   state_variable.specific.caDrmFingerPrint.ofp_active,
                                   state_variable.specific.caDrmFingerPrint.region_data[0],
                                   state_variable.specific.caDrmFingerPrint.text,
                                   state_variable.specific.caDrmFingerPrint.text_length));
        HNSMS_NotifyStateVariable(&state_variable,1U);
    }
}

/****************************************************************************
*
*  Function Name:  HNSMS_HandleSVMEventCADRMStatusUpdate
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_HandleSVMEventCADRMStatusUpdate(_HNSM_IN_ HNSMS_SVM_CADRM_STATUS_UPDATE_PAYLOAD *payload)
{
    HNSMS_Session *session = NULL;
    HNSM_XML_VariableState state_variable;

    HNSM_DECLARE_FUNCTION("HNSMS_HandleSVMEventCADRMStatusUpdate");

    session = HNSMS_SessionGetByContextID(payload->context_id);

    state_variable.variable_type = E_HNSM_XML_VariableType_AVT_CADRMStatus;
    state_variable.InstanceID = session->AVTransportID;

    state_variable.specific.caDrmStatus.drm_viewing_problem = payload->ca_drm_status.drm_viewing_problem;
    state_variable.specific.caDrmStatus.ca_viewing_problem = payload->ca_drm_status.ca_viewing_problem;
    state_variable.specific.caDrmStatus.ca_card_error = payload->ca_drm_status.ca_card_error;

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "AVTransportID %d drm_viewing_problem [%d] "
        "ca_viewing_problem [%d] ca_card_error [%d]",
         session->AVTransportID ,
         payload->ca_drm_status.drm_viewing_problem,
         payload->ca_drm_status.ca_viewing_problem,
         payload->ca_drm_status.ca_card_error));

    HNSMS_NotifyStateVariable(&state_variable,1U);
}

/****************************************************************************
*
*  Function Name:  HNSMS_HandleSVMEventEitPfUpdate
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_HandleSVMEventEitPfUpdate( _HNSM_IN_ HNSMS_SVM_SESSION_EIT_PF_UPDATE_PAYLOAD  *payload)
{
    HNSMS_Session *session = NULL;
    HNSM_XML_VariableState state_variable;

    HNSM_DECLARE_FUNCTION("HNSMS_HandleSVMEventEitPfUpdate");

    session = HNSMS_SessionGetByContextID(payload->context_id);

    state_variable.variable_type = E_HNSM_XML_VariableType_AVT_EitPfUpdate;
    state_variable.InstanceID = session->AVTransportID;

    state_variable.specific.eitpfData.eit_pf_section_zero = payload->eit_pf_section_zero;
    state_variable.specific.eitpfData.eit_pf_section_zero_size = payload->eit_pf_section_zero_size;
    state_variable.specific.eitpfData.eit_pf_section_one = payload->eit_pf_section_one;
    state_variable.specific.eitpfData.eit_pf_section_one_size = payload->eit_pf_section_one_size;

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "AVTransportID %d eit_pf_section_zero_size [%d] "
        "eit_pf_section_one_size [%d]",
         session->AVTransportID ,
         payload->eit_pf_section_zero_size,
         payload->eit_pf_section_one_size));

    HNSMS_NotifyStateVariable(&state_variable,1U);

    /*Free the memory which is allocated during SVM callback */
    HNSM_Mem_Free(state_variable.specific.eitpfData.eit_pf_section_zero);
    HNSM_Mem_Free(state_variable.specific.eitpfData.eit_pf_section_one);

}


/****************************************************************************
*
*  Function Name    : HNSMS_HandleSVMEventPRUpdate
*  Description         :
*  Parameters        :
*  Returns              :
*
*****************************************************************************/
static void HNSMS_HandleSVMEventPRUpdate( _HNSM_IN_ HNSMS_SVM_SESSION_PARENTAL_RATING_PAYLOAD  *payload)
{
    HNSMS_Session *session = NULL;
    HNSM_XML_VariableState state_variable;

    HNSM_DECLARE_FUNCTION("HNSMS_HandleSVMEventPRUpdate");

    session = HNSMS_SessionGetByContextID(payload->context_id);
    state_variable.variable_type = E_HNSM_XML_VariableType_AVT_PRUpdate;
    state_variable.InstanceID = session->AVTransportID;
    state_variable.specific.prData.pr_data = payload->parental_rating;

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "AVTransportID %d payload->parental_rating ",
            session->AVTransportID, payload->parental_rating));

    HNSMS_NotifyStateVariable(&state_variable,1U);

}


/****************************************************************************
*
*  Function Name:  HNSMS_HandleSessionEvent
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_HandleSessionEvent(_HNSM_IN_ HNSMS_EVENT_NOTIFY * payload)
{

   HNSM_DECLARE_FUNCTION(("HNSMS_HandleSessionEvent"));
   HNSM_LOG_FN_ENTRY() ;

   switch (payload->event)
   {
       case HNSMS_SESSION_EVENT_SVM_PMT_UPDATE:
           HNSMS_HandleSVMEventPMTUpdate(&payload->payload.svm_event.pmt_update);
           break;
       case HNSMS_SESSION_EVENT_SVM_LICENSE_BLOB_UPDATE:
           HNSMS_HandleSVMEventLicenseBlobUpdate(&payload->payload.svm_event.license_data_update);
           break;
       case HNSMS_SESSION_EVENT_SVM_EIT_PF_UPDATE:
           HNSMS_HandleSVMEventEitPfUpdate(&payload->payload.svm_event.eit_pf_update);
           break;
       case HNSMS_SESSION_EVENT_SVM_SIGNAL_STATUS_UPDATE:
           HNSMS_HandleSVMEventSignalStatusUpdate(&payload->payload.svm_event.signal_status_update);
           break;
       case HNSMS_SESSION_EVENT_SVM_CADRM_STATUS_UPDATE:
           HNSMS_HandleSVMEventCADRMStatusUpdate(&payload->payload.svm_event.cadrm_status_update);
           break;
       case HNSMS_SESSION_EVENT_SVM_CADRM_FINGER_PRINT:
           HNSMS_HandleSVMEventCADRMFingerPrint(&payload->payload.svm_event.finger_print_info);
           break;

#ifdef ENABLE_UPNP_BMS_SERVICE
       case HNSMS_EVENT_SVM_SERVICE_LIST_UPDATE:
           HNSMS_BMS_HandleSVMEventServiceListUpdate(&payload->payload.svm_event.serv_list_update);
           break;
#endif /*ENABLE_UPNP_BMS_SERVICE*/

        case HNSMS_EVENT_SVM_HORIZENTAL_DEVICE_START_REQ:
            HNSMS_HorizontalDeviceStartRequest(&payload->payload.svm_event.horizental_device_req);
            break;

        case HNSMS_EVENT_SVM_AUDIO_SUBTITLE_LANG_UPDATE:
            HNSMS_HandleSVMEventAudioAndSubtitleUpdate(&payload->payload.svm_event.audio_subtitle_lang_update);
            break;
        case HNSMS_SESSION_EVENT_SVM_PARENTAL_RATING:
            HNSMS_HandleSVMEventPRUpdate(&payload->payload.svm_event.pr_update);
            break;

       default :
           break;

   }
}

/****************************************************************************
*
*  Function Name:  HNSMS_IsActionSync
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static BOOLEAN HNSMS_IsActionSync( _HNSM_IN_ HNSM_XML_ActionType action_type,
    _HNSM_IN_ HNSM_INT_STATUS status,
    _HNSM_OUT_ LONG *error_code,
    _HNSM_OUT_ BYTE **error_text)
{
    BOOLEAN is_operation_sync = FALSE;

    HNSM_DECLARE_FUNCTION(("HNSMS_IsActionSync"));

    if ((status != HNSM_INT_STATUS_OK)
        || (*error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
        || (*error_text != NULL)
        || (!((action_type == HNSM_XML_ActionType_AVT_GetSpeed)
              || (action_type == HNSM_XML_ActionType_AVT_GetDurationInfo))
           )
        )
        {
            is_operation_sync = TRUE;
        }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO, "is_operation_sync [%s] action_type =%d",
        (is_operation_sync ==TRUE)?"TRUE":"FALSE",action_type));
    return is_operation_sync;
}

/****************************************************************************
*
*  Function Name:  HNSMS_UpnpActionCallback
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_UpnpActionCallback(SSM_UPNP_ServiceHdl service_handle,
                    const char *action_name,
                    SYSTEMUTIL_XML_Node_t action_request,
                    SYSTEMUTIL_XML_Node_t action_result,
                    void *cookie)
{
    HNSMS_SRV_MSG_UPNP_ACTION_PAYLOAD payload = {0};

    HNSM_DECLARE_FUNCTION(("HNSMS_UpnpActionCallback"));


    /* fill the payload... */
    payload.service_handle = service_handle;
    payload.action_request = action_request;
    payload.action_result = action_result;
    payload.cookie = cookie;

    (void)HNSM_SendMessage((HNSM_EVENT)EV_HNSMS_SRV_MSG_TYPE_ACTION,
            &payload, (UBYTE)sizeof(payload));
     HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO, "service_handle[%d] action_request[%p]"
                    " action_result[%p]",
                    payload.service_handle,
                    payload.action_request,
                    payload.action_result));
}

/****************************************************************************
*
*  Function Name:  HNSMS_FreeClientUDNInfo
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HNSMS_FreeClientUDNInfo(_HNSM_IN_ const ULONG client_udn_id)
{
    HNSMS_ClientDeviceUdnInfo* p_client_udn_info = NULL;

    HNSM_DECLARE_FUNCTION(("HNSMS_FreeClientUDNInfo"));

    if(NULL == (p_client_udn_info = HNSMS_GetclientDeviceByUdnId(client_udn_id)))
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,
            "No action required; Client UDN info doesnot exist for UDN ID [%d]",
            client_udn_id));
    }
    else
    {
        if(p_client_udn_info->num_of_active_sessions > 1)
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,
                "Sessions are already active on this client device;"
                "So not freeing but decrementing the number of active sessions[%d]; current active sessions[%d]",
                client_udn_id,
                p_client_udn_info->num_of_active_sessions));

            p_client_udn_info->num_of_active_sessions -- ;
        }
        else
        {
            p_client_udn_info->device_udn[0] = '\0';

            p_client_udn_info->udn_id = HNSMS_UDN_ID_ILLEGAL;
            p_client_udn_info->num_of_active_sessions = 0;
        }
    }
}


/****************************************************************************
*
*  Function Name:  HNSMS_GetUdnId
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSMS_SRV_UDN_ID HNSMS_GetUdnId(_HNSM_IN_ const UBYTE * device_udn)
 {
     HNSM_INT_STATUS  status = HNSM_INT_STATUS_NOT_OK;
     ULONG loop = 0u;
     ULONG idx = 0u;  /* index of the new object  if required */
     ULONG unique_udn = 0u;
     HNSMS_SRV_UDN_ID request_id = HNSMS_UDN_ID_ILLEGAL;

     HNSM_DECLARE_FUNCTION(("HNSMS_GetUdnId"));

     /* search  in the udn array by comparing the input device string name*/
     for (loop = 0u; loop < HNSMS_MAX_NUM_IPCLINET ; loop++)
     {
         if ((f_client_devices_udn_info[loop].udn_id != HNSMS_UDN_ID_ILLEGAL)
            && (strcmp( (const char *)device_udn, (const char *)f_client_devices_udn_info[loop].device_udn) == 0))
         {
             request_id =  f_client_devices_udn_info[loop].udn_id;

             f_client_devices_udn_info[loop].num_of_active_sessions++;

             status  = HNSM_INT_STATUS_OK;
             break;
         }
     } /*end of for*/

     if (status != HNSM_INT_STATUS_OK)
     {
         /* search for a new place in the udn array */
         for (loop = 0u; loop < HNSMS_MAX_NUM_IPCLINET ; loop++)
         {
             if (f_client_devices_udn_info[loop].udn_id == HNSMS_UDN_ID_ILLEGAL)
             {
                 idx = loop;
                 status = HNSM_INT_STATUS_OK;
                 break;
             }
         } /*HNSM_INT_STATUS_OK*/

         if (status == HNSM_INT_STATUS_OK)
         {
             /* allocate new entry */
             unique_udn = HNSMS_GetUniqueUdnID();

             request_id = MAKE_UDN_HANDLE(unique_udn, idx);

             f_client_devices_udn_info[idx].udn_id = request_id ;
             f_client_devices_udn_info[idx].device_udn[0] = '\0';
             f_client_devices_udn_info[idx].num_of_active_sessions++;

            /*update the device name*/
             strncat((char *)f_client_devices_udn_info[idx].device_udn, (char *)device_udn, HNSM_UPNP_DEVICE_UDN_LEN-1U);
         }
     }

     HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "request_id %d num of active sessions %d",
                    request_id,
                    f_client_devices_udn_info[idx].num_of_active_sessions));

     return request_id;
}

/****************************************************************************
*
*  Function Name:  HNSMS_ProcessUpnpActionEvent
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
 static HNSM_INT_STATUS HNSMS_ProcessUpnpActionEvent(_HNSM_IN_ const HNSM_XML_Action *action_request,
    _HNSM_IN_ HNSM_XML_Results *action_response,
    _HNSM_OUT_ HNSMS_SRV_AsyncActionData *asyncData,
    _HNSM_OUT_ LONG *error_code,
    _HNSM_OUT_ BYTE **error_text)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION(("HNSMS_ProcessUpnpActionEvent"));
    HNSM_LOG_FN_ENTRY() ;

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"action_type [%d]", action_request->action_type));

    if ((action_request->action_type > HNSM_XML_ActionTypeUndef) && (action_request->action_type < HNSM_XML_ActionTypeLast))
    {
        switch (action_request->action_type)
        {
            case HNSM_XML_ActionType_CM_PrepareForConnection:
                status = HNSMS_CM_PrepareForConnection(action_request, action_response, error_code, error_text);
                break;
            case HNSM_XML_ActionType_AVT_SetNextAVTransportURI:
                status = HNSMS_AVT_HandleSetNextAvt(action_request, asyncData, error_code, error_text);
                break;
            case HNSM_XML_ActionType_AVT_SetAVTransportURI:
                status = HNSMS_AVT_HandleSetAvt(action_request, error_code, error_text);
                break;
            case HNSM_XML_ActionType_AVT_Play:
                status = HNSMS_AVT_Play(action_request, error_code, error_text);
                break;
            case HNSM_XML_ActionType_AVT_Stop:
                status = HNSMS_AVT_Stop(action_request, error_code, error_text);
                break;
            case HNSM_XML_ActionType_CM_ConnectionComplete:
                status = HNSMS_CM_ConnectionComplete(action_request->params.cm_comp.ConnectionID,
                                                    error_code,
                                                    error_text);
                break;
            case HNSM_XML_ActionType_AVT_SetKeepAlive:
                status = HNSMS_AVT_KeepAlive(action_request, error_code, error_text);
                break;
            case HNSM_XML_ActionType_AVT_StartRB:
                status = HNSMS_AVT_StartRB(action_request, error_code, error_text);
                break;
            case HNSM_XML_ActionType_BMS_GetServiceListUpdate:
                status = HNSMS_BMS_GetServiceListUpdate(action_request, action_response, error_code, error_text);
                break;

            case HNSM_XML_ActionType_AVT_Pause:
                status= HNSMS_AVT_Pause(action_request, error_code, error_text);
                break;
            case HNSM_XML_ActionType_AVT_GetPlaybackInfo:
                status= HNSMS_AVT_GetPlaybackInfo(action_request, action_response, error_code, error_text);
                break;

            case HNSM_XML_ActionType_AVT_SetPosition:
                status = HNSMS_AVT_SetPosition(action_request, error_code, error_text);
                break;

            case HNSM_XML_ActionType_AVT_Seek:
            case HNSM_XML_ActionType_AVT_GetSpeed:
            case HNSM_XML_ActionType_AVT_GetDurationInfo:
            case HNSM_XML_ActionType_AVT_SetDisplayTarget:
            default:
                 HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN, "Unhandled Event for HNSMS"));
            break;
        }
    }
    else
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN, "invalid Event"));
    }
    HNSM_LOG_RETURN ((HNSM_TRACE_INFO_INFO, "status %d", status));
    HNSM_LOG_FN_EXIT();
    return status;
}
/****************************************************************************
*
*  Function Name:  HNSMS_GetUniqueUdnID
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static ULONG HNSMS_GetUniqueUdnID (void)
{

     HNSM_DECLARE_FUNCTION(("HNSMS_GetUniqueUdnID"));

     f_request_udn_id++;

     if (f_request_udn_id == HNSMS_UDN_ID_ILLEGAL)
     {
         f_request_udn_id = 1u;
     }

     HNSM_LOG_RETURN ((HNSM_TRACE_INFO_INFO, "f_request_udn_id %d", f_request_udn_id));
     return f_request_udn_id;
 }
/****************************************************************************
*
*  Function Name:  HNSMS_ReadServiceParams
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_ReadServiceParams(HNSMS_SERVICE_PARAMS* AVT_service_params, HNSMS_SERVICE_PARAMS* CM_service_params,
                                    HNSMS_SERVICE_PARAMS* BMS_service_params,
                                    HNSMS_SERVICE_PARAMS* VWS_service_params)
{

     SYSTEMCONFIG_HANDLE common_cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;

     HNSM_DECLARE_FUNCTION(("HNSMS_ReadServiceParams"));

     /* open systemcommon config file */

     if (SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_OpenFile( SYSTEMCOMMON_CFG_FILE_NAME, &common_cfg_file_handle )))
     {
         /* Close config file */
        HNSMS_PraseServiceParams(common_cfg_file_handle,AVT_service_params,CM_service_params,BMS_service_params,VWS_service_params);
        SYSTEMCONFIG_CloseFile(common_cfg_file_handle);
     }
     else
     {
        /*The config file could not have been opend, set all values to default*/
        HNSMS_CopyDefaultServiceParamter (AVT_service_params, CM_service_params,BMS_service_params,VWS_service_params);
     }

     HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "CM_serv_params->domain = %s, CM_serv_params->name = %s, CM_serv_params->ver = %d",
                    CM_service_params->domain,
                    CM_service_params->name,
                    CM_service_params->ver));

     HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "AVT_serv_params->domain = %s, AVT_serv_params->name = %s, AVT_serv_params->ver = %d",
                    AVT_service_params->domain,
                    AVT_service_params->name,
                    AVT_service_params->ver));

     HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "BMS_serv_params->domain = %s, BMS_serv_params->name = %s, BMS_serv_params->ver = %d",
                    BMS_service_params->domain,
                    BMS_service_params->name,
                    BMS_service_params->ver));

      HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "VWS_serv_params->domain = %s, VWS_serv_params->name = %s, VWS_serv_params->ver = %d",
                    VWS_service_params->domain,
                    VWS_service_params->name,
                    VWS_service_params->ver));
}

/****************************************************************************
*
*  Function Name:  HNSMS_PraseServiceParams
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_PraseServiceParams(SYSTEMCONFIG_HANDLE common_cfg_file_handle ,
                                     HNSMS_SERVICE_PARAMS* AVT_service_params,
                                     HNSMS_SERVICE_PARAMS* CM_service_params,
                                     HNSMS_SERVICE_PARAMS* BMS_service_params,
                                     HNSMS_SERVICE_PARAMS* VWS_service_params)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_NOT_OK;
    ULONG buffer_len = 0u;

    /*For PCLint; status not accessed*/
    status = status;

    HNSM_DECLARE_FUNCTION(("HNSMS_PraseServiceParams"));

    /*get CM service parameters*/
    buffer_len = sizeof(CM_service_params->domain);
    if(SYSTEMCONFIG_STATUS_OK != (status = SYSTEMCONFIG_GetStringValue(common_cfg_file_handle,
                                            UPNP_MS_CM_SERVICE_SECTION,
                                            UPNP_SERVICE_PARAM_KW_DOMAIN,
                                            (uint32_t *)&buffer_len,
                                            (char*)CM_service_params->domain)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Could not read [%s] domain (stat = %d). Using default value: %s",
                        UPNP_MS_CM_SERVICE_SECTION, status, HNSM_UPNP_SERVICE_DOMAIN_CM));
        if(!snprintf((char*)CM_service_params->domain, sizeof(CM_service_params->domain), HNSM_UPNP_SERVICE_DOMAIN_CM))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "snprintf failed!"));
        }
    }

    buffer_len = sizeof(CM_service_params->name);
    if(SYSTEMCONFIG_STATUS_OK != (status = SYSTEMCONFIG_GetStringValue(common_cfg_file_handle,
                                            UPNP_MS_CM_SERVICE_SECTION,
                                            UPNP_SERVICE_PARAM_KW_NAME,
                                            (uint32_t *)&buffer_len,
                                            (char*)CM_service_params->name)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Could not read [%s] name (stat = %d). Using default value: %s",
                        UPNP_MS_CM_SERVICE_SECTION, status, HNSM_UPNP_SERVICE_TYPE_CM));
        if(!snprintf((char*)CM_service_params->name, sizeof(CM_service_params->name), HNSM_UPNP_SERVICE_TYPE_CM))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "snprintf failed!"));
        }
    }


    if(SYSTEMCONFIG_STATUS_OK != (status = SYSTEMCONFIG_GetIntegerValue(common_cfg_file_handle,
                                            UPNP_MS_CM_SERVICE_SECTION,
                                            UPNP_SERVICE_PARAM_KW_VERSION,
                                            (uint32_t *)&CM_service_params->ver)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Could not read [%s] version (stat = %d). Using default value: %d",
           UPNP_MS_CM_SERVICE_SECTION, status, HNSM_UPNP_SERVICE_VERSION_CM));
        CM_service_params->ver = HNSM_UPNP_SERVICE_VERSION_CM;
    }

    /*get AVT service parameters*/
    buffer_len = sizeof(AVT_service_params->domain);
    if(SYSTEMCONFIG_STATUS_OK != (status = SYSTEMCONFIG_GetStringValue(common_cfg_file_handle,
                                            UPNP_MS_AVT_SERVICE_SECTION,
                                            UPNP_SERVICE_PARAM_KW_DOMAIN,
                                            (uint32_t *)&buffer_len,
                                            (char*)AVT_service_params->domain)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Could not read [%s] domain (stat = %d). Using default value: %s",
                        UPNP_MS_AVT_SERVICE_SECTION, status, HNSM_UPNP_SERVICE_DOMAIN_AVT));
        if(!snprintf((char*)AVT_service_params->domain, sizeof(AVT_service_params->domain),HNSM_UPNP_SERVICE_DOMAIN_CM))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "snprintf failed!"));
        }
    }

    buffer_len = sizeof(AVT_service_params->name);
    if(SYSTEMCONFIG_STATUS_OK != (status = SYSTEMCONFIG_GetStringValue(common_cfg_file_handle,
                                            UPNP_MS_AVT_SERVICE_SECTION,
                                            UPNP_SERVICE_PARAM_KW_NAME,
                                            (uint32_t *)&buffer_len,
                                            (char*)AVT_service_params->name)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Could not read [%s] name (stat = %d). Using default value: %s",
                        UPNP_MS_AVT_SERVICE_SECTION, status, HNSM_UPNP_SERVICE_TYPE_CM));
        if(!snprintf((char*)AVT_service_params->name, sizeof(AVT_service_params->name), HNSM_UPNP_SERVICE_TYPE_AVT))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "snprintf failed!"));
        }
    }

    if(SYSTEMCONFIG_STATUS_OK != (status = SYSTEMCONFIG_GetIntegerValue(common_cfg_file_handle,
                                            UPNP_MS_AVT_SERVICE_SECTION,
                                            UPNP_SERVICE_PARAM_KW_VERSION,
                                            (uint32_t *)&AVT_service_params->ver)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Could not read [%s] version (stat = %d). Using default value: %d",
                        UPNP_MS_AVT_SERVICE_SECTION, status, HNSM_UPNP_SERVICE_VERSION_AVT));
        AVT_service_params->ver = HNSM_UPNP_SERVICE_VERSION_AVT;
    }

    /*get BMS service parameters*/
        buffer_len = sizeof(BMS_service_params->domain);
        if(SYSTEMCONFIG_STATUS_OK != (status = SYSTEMCONFIG_GetStringValue(common_cfg_file_handle,
                                                UPNP_MS_BMS_SERVICE_SECTION,
                                                UPNP_SERVICE_PARAM_KW_DOMAIN,
                                                (uint32_t *)&buffer_len,
                                                (char*)BMS_service_params->domain)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Could not read [%s] domain (stat = %d). Using default value: %s",
                            UPNP_MS_BMS_SERVICE_SECTION, status, HNSM_UPNP_SERVICE_DOMAIN_BMS));
            if(!snprintf((char*)BMS_service_params->domain, sizeof(BMS_service_params->domain),HNSM_UPNP_SERVICE_DOMAIN_BMS))
            {
                HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "snprintf failed!"));
            }
        }

        buffer_len = sizeof(BMS_service_params->name);
        if(SYSTEMCONFIG_STATUS_OK != (status = SYSTEMCONFIG_GetStringValue(common_cfg_file_handle,
                                                UPNP_MS_BMS_SERVICE_SECTION,
                                                UPNP_SERVICE_PARAM_KW_NAME,
                                                (uint32_t *)&buffer_len,
                                                (char*)BMS_service_params->name)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Could not read [%s] name (stat = %d). Using default value: %s",
                            UPNP_MS_BMS_SERVICE_SECTION, status, HNSM_UPNP_SERVICE_TYPE_BMS));
            if(!snprintf((char*)BMS_service_params->name, sizeof(BMS_service_params->name), HNSM_UPNP_SERVICE_TYPE_BMS))
            {
                HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "snprintf failed!"));
            }
        }

        if(SYSTEMCONFIG_STATUS_OK != (status = SYSTEMCONFIG_GetIntegerValue(common_cfg_file_handle,
                                                UPNP_MS_BMS_SERVICE_SECTION,
                                                UPNP_SERVICE_PARAM_KW_VERSION,
                                                (uint32_t *)&BMS_service_params->ver)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Could not read [%s] version (stat = %d). Using default value: %d",
                            UPNP_MS_BMS_SERVICE_SECTION, status, HNSM_UPNP_SERVICE_VERSION_BMS));
            BMS_service_params->ver = HNSM_UPNP_SERVICE_VERSION_BMS;
        }

        /*get VWS service parameters*/
        buffer_len = sizeof(VWS_service_params->domain);
        if(SYSTEMCONFIG_STATUS_OK != (status = SYSTEMCONFIG_GetStringValue(common_cfg_file_handle,
                                                UPNP_MS_VWS_SERVICE_SECTION,
                                                UPNP_SERVICE_PARAM_KW_DOMAIN,
                                                (uint32_t *)&buffer_len,
                                                (char*)VWS_service_params->domain)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Could not read [%s] domain (stat = %d). Using default value: %s",
                            UPNP_MS_VWS_SERVICE_SECTION, status, VWS_SERVICE_DOMAIN));
            if(!snprintf((char*)VWS_service_params->domain, sizeof(VWS_service_params->domain),VWS_SERVICE_DOMAIN))
            {
                HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "snprintf failed!"));
            }
        }

        buffer_len = sizeof(VWS_service_params->name);
        if(SYSTEMCONFIG_STATUS_OK != (status = SYSTEMCONFIG_GetStringValue(common_cfg_file_handle,
                                                UPNP_MS_VWS_SERVICE_SECTION,
                                                UPNP_SERVICE_PARAM_KW_NAME,
                                                (uint32_t *)&buffer_len,
                                                (char*)VWS_service_params->name)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Could not read [%s] name (stat = %d). Using default value: %s",
                            UPNP_MS_VWS_SERVICE_SECTION, status, VWS_SERVICE_NAME));
            if(!snprintf((char*)VWS_service_params->name, sizeof(VWS_service_params->name), VWS_SERVICE_NAME))
            {
                HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "snprintf failed!"));
            }
        }

        if(SYSTEMCONFIG_STATUS_OK != (status = SYSTEMCONFIG_GetIntegerValue(common_cfg_file_handle,
                                                UPNP_MS_VWS_SERVICE_SECTION,
                                                UPNP_SERVICE_PARAM_KW_VERSION,
                                                (uint32_t *)&VWS_service_params->ver)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Could not read [%s] version (stat = %d). Using default value: %d",
                            UPNP_MS_VWS_SERVICE_SECTION, status, VWS_DEVICE_VERSION));
            VWS_service_params->ver = VWS_DEVICE_VERSION;
        }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO, "status  %d", status ));
}

/****************************************************************************
*
*  Function Name:  HNSMS_CopyDefaultServiceParamter
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void HNSMS_CopyDefaultServiceParamter(HNSMS_SERVICE_PARAMS* AVT_service_params,
    HNSMS_SERVICE_PARAMS* CM_service_params, HNSMS_SERVICE_PARAMS* BMS_service_params,
    HNSMS_SERVICE_PARAMS* VWS_service_params)
{

     HNSM_DECLARE_FUNCTION(("HNSMS_CopyDefaultServiceParamter"));

     HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "An error occurred while attempting to open %s. Using default configuration", SYSTEMCOMMON_CFG_FILE_NAME));

     /*Set CM service default values*/
     if(!snprintf((char *)CM_service_params->domain, sizeof(CM_service_params->domain),HNSM_UPNP_SERVICE_DOMAIN_CM))
     {
         HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "snprintf failed!"));
     }
     if(!snprintf((char *)CM_service_params->name, sizeof(CM_service_params->name), HNSM_UPNP_SERVICE_TYPE_CM))
     {
         HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "snprintf failed!"));
     }
     CM_service_params->ver = HNSM_UPNP_SERVICE_VERSION_CM;

     /*Set AVT service default values*/
     if(!snprintf((char *)AVT_service_params->domain, sizeof(AVT_service_params->domain),HNSM_UPNP_SERVICE_DOMAIN_AVT))
     {
         HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "snprintf failed!"));
     }
     if(!snprintf((char *)AVT_service_params->name, sizeof(AVT_service_params->name), HNSM_UPNP_SERVICE_TYPE_AVT))
     {
         HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "snprintf failed!"));
     }
     AVT_service_params->ver = HNSM_UPNP_SERVICE_VERSION_AVT;

      /*Set BMS service default values*/
     if(!snprintf((char *)BMS_service_params->domain, sizeof(BMS_service_params->domain),HNSM_UPNP_SERVICE_DOMAIN_BMS))
     {
         HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "snprintf failed!"));
     }
     if(!snprintf((char *)BMS_service_params->name, sizeof(BMS_service_params->name), HNSM_UPNP_SERVICE_TYPE_BMS))
     {
         HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "snprintf failed!"));
     }
     BMS_service_params->ver = HNSM_UPNP_SERVICE_VERSION_BMS;

     /*Set VWS service default values*/
     if(!snprintf((char *)VWS_service_params->domain, sizeof(VWS_service_params->domain),VWS_SERVICE_DOMAIN))
     {
         HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "snprintf failed!"));
     }
     if(!snprintf((char *)VWS_service_params->name, sizeof(VWS_service_params->name), VWS_SERVICE_NAME))
     {
         HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "snprintf failed!"));
     }
     VWS_service_params->ver = VWS_DEVICE_VERSION;
}

/****************************************************************************
*
*  Function Name:  HNSMS_NotifyStateVariable
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HNSMS_NotifyStateVariable(const HNSM_XML_VariableState *state, ULONG n_variables)
{
    SYSTEMUTIL_XML_Document_t state_variable_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    SYSTEM_STATUS sys_status = SSM_UPNP_STATUS_ERROR;
    /*will be deleted by SSM at the end of SSM_UPNP_Device_Service_SetStateVariablesFromXML*/
    BYTE *variable_names[1u]; /* even if we update multiple variables at once, they are all wrapped in a single LastChanged */
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION(("HNSMS_NotifyStateVariable"));

     /* If no state was provided, we send an empty XML as the update;
          * this is used when first enabling the device, in order to give
          * SSM initial values for the State Variables. (see NSM_SRV_Init)
         */
    if (state == NULL)
    {
        n_variables = 0u;
    }
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "n_variables %d ", n_variables));

    status = HNSM_XML_StateVariable_GenerateDoc(&state_variable_doc, state, &(variable_names[0]), n_variables);

    if ( HNSM_INT_STATUS_OK == status)
    {
        if (( state != NULL) && (state->variable_type == E_HNSM_XML_VariableType_BMS_ServiceListUpdate))
        {
            if( SSM_UPNP_STATUS_OK  == (sys_status = SSM_UPNP_Device_Service_SetStateVariablesFromXML(f_bms_service_handle,
                1u, /* again, from SSM point of view, this is an update about only a single "LastChange" variable */
                (const char **)variable_names,state_variable_doc)))
             {
                state_variable_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;/* state_variable_doc is deleted by
                                                                 SSM (even in case of failure)*/

                    if(HNSM_INT_STATUS_OK == MAP_SYSTEM_STATUS_TO_HNSM_STATUS(sys_status))
                    {
                        HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "SSM_UPNP_Device_Service_SetStateVariablesFromXML"
                                        " for variable %s. status = %d", variable_names[0], status));
                        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "HNSMS_NotifyStateVariable BMS event sent to IPC Instance ID %d", state->InstanceID));
                    }
                    else
                    {
                        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "SSM_UPNP_Device_Service_SetStateVariablesFromXML"
                                        " for variable %s. status = %d", variable_names[0], status));
                    }
              }
        }
        else if ( SSM_UPNP_STATUS_OK  == (sys_status = SSM_UPNP_Device_Service_SetStateVariablesFromXML(f_avt_service_handle,
                    1u, /* again, from SSM point of view, this is an update about only a single "LastChange" variable */
                    (const char **)variable_names,state_variable_doc)))
        {
            state_variable_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;/* state_variable_doc is deleted by
                                                                     SSM (even in case of failure)*/

            if(HNSM_INT_STATUS_OK == MAP_SYSTEM_STATUS_TO_HNSM_STATUS(sys_status))
            {
                HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "SSM_UPNP_Device_Service_SetStateVariablesFromXML"
                                " for variable %s. status = %d", variable_names[0], status));
            }
            else
            {
                HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "SSM_UPNP_Device_Service_SetStateVariablesFromXML"
                                " for variable %s. status = %d", variable_names[0], status));
            }
            if( state != NULL)
            {
                if( state->specific.transportState == E_HNSM_XML_TRANSPORT_STATE_TRANSITIONING )
                {
                    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 10", "Sent Transitioning to IPC AVT Instance ID %d", state->InstanceID));
                }
                if( state->variable_type == E_HNSM_XML_VariableType_AVT_NewPSI )
                {
                    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 17", "PMT sent to IPC AVT Instance ID %d", state->InstanceID));
                }
                if( state->variable_type == E_HNSM_XML_VariableType_AVT_LicenseDataUpdate )
                {
                    MGW_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "MGWMSLS START 22", "License blob sent to IPC AVT Instance ID %d", state->InstanceID));
                }
                if( state->variable_type == E_HNSM_XML_VariableType_AVT_EitPfUpdate)
                {
                    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "HNSMS_NotifyStateVariable EITPF sent to IPC AVT Instance ID %d", state->InstanceID));
                }
                if( state->variable_type == E_HNSM_XML_VariableType_AVT_SSI)
                {
                    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, INS_FILE_LINE, "MGWMSLS START ", "Signal status sent to IPC AVT Instance ID %d", state->InstanceID));
                }
                if( state->variable_type == E_HNSM_XML_VariableType_AVT_CADRMStatus)
                {
                    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, INS_FILE_LINE, "MGWMSLS START ", "CA DRM sent to IPC AVT Instance ID %d", state->InstanceID));
                }
                if( state->variable_type == E_HNSM_XML_VariableType_AVT_RBStatus)
                {
                    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, INS_FILE_LINE, "MGWMSLS START ", "RBStatus sent to IPC AVT Instance ID %d", state->InstanceID));
                }
                if( state->variable_type == E_HNSM_XML_VariableType_AVT_CADRM_FingerPrint)
                {
                    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, INS_FILE_LINE, "MGWMSLS START ", "CA DRM Finger print sent to IPC AVT Instance ID %d", state->InstanceID));
                }
                if( state->variable_type == E_HNSM_XML_VariableType_AVT_PRUpdate)
                {
                    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, INS_FILE_LINE, "MGWMSLS START ", "PR Data sent to IPC AVT Instance ID %d", state->InstanceID));
                }
            }
        }
    }

    if(SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE != state_variable_doc)
    {
        SYSTEMUTIL_XML_Document_free(state_variable_doc);
    }

    HNSM_LOG_RETURN ((HNSM_TRACE_INFO_INFO, "return status = %d",status));
}

/****************************************************************************
*
*  Function Name:  HNSMS_SVMNotifications
*  Description   :    Handle notification from SVM task.
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
STATUS HNSMS_SVMNotifications(_HNSM_IN_ HNSMS_SVM_EVENT_NOTIFY *notification)
{

    HNSM_STATUS status = HNSM_STATUS_SUCCESS;
    STATUS ret_status = NOT_OK;

    HNSMS_EVENT_NOTIFY payload;
    ULONG size = 0;

    HNSM_DECLARE_FUNCTION("HNSMS_SVMNotifications");
    HNSM_LOG_FN_ENTRY() ;

    memset(&payload,0x0,sizeof(payload));

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "notification->event [%d]", notification->event));

    switch (notification->event)
    {

        case HNSMS_SVM_EVENT_PMT_AQUIRED:
            payload.event = HNSMS_SESSION_EVENT_SVM_PMT_UPDATE;
            payload.payload.svm_event.pmt_update.context_id = notification->payload.pmt_update.context_id;

            size = notification->payload.pmt_update.pmt_size;
            if (size > 0)
            {
                payload.payload.svm_event.pmt_update.pmt_data = (UBYTE *)HNSM_Mem_Alloc(size+1);

                memcpy(payload.payload.svm_event.pmt_update.pmt_data,notification->payload.pmt_update.pmt_data,size);
                payload.payload.svm_event.pmt_update.pmt_data[size] = '\0';
                payload.payload.svm_event.pmt_update.pmt_size= size;
            }
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "PMT TO IPC size [%d]", size));
        break;

        case HNSMS_SVM_EVENT_LICENSE_BLOB_AQUIRED:
            payload.event = HNSMS_SESSION_EVENT_SVM_LICENSE_BLOB_UPDATE;
            payload.payload.svm_event.license_data_update.context_id = notification->payload.license_data_update.context_id;

            size = notification->payload.license_data_update.license_blob_size;
            if (size > 0)
            {
                payload.payload.svm_event.license_data_update.license_blob = (UBYTE *)HNSM_Mem_Alloc(size+1);
                memcpy(payload.payload.svm_event.license_data_update.license_blob,notification->payload.license_data_update.license_blob,size);
                payload.payload.svm_event.license_data_update.license_blob[size] = '\0';
                payload.payload.svm_event.license_data_update.license_blob_size = size;
            }
            size = notification->payload.license_data_update.license_id_size;

            if (size > 0)
            {
                payload.payload.svm_event.license_data_update.license_id = (UBYTE *)HNSM_Mem_Alloc(size+1);
                memcpy(payload.payload.svm_event.license_data_update.license_id,notification->payload.license_data_update.license_id,size);
                payload.payload.svm_event.license_data_update.license_id[size] = '\0';
                payload.payload.svm_event.license_data_update.license_id_size = size;
            }

            if (notification->payload.license_data_update.license_blob == NULL)
            {
                size = 4;
                payload.payload.svm_event.license_data_update.license_blob = (UBYTE *)HNSM_Mem_Alloc(size+1);
                memcpy(payload.payload.svm_event.license_data_update.license_blob, "NULL",size);
                payload.payload.svm_event.license_data_update.license_blob[size] = '\0';
                payload.payload.svm_event.license_data_update.license_blob_size = size;
            }
            if (notification->payload.license_data_update.license_id == NULL)
            {
                size = 4;
                payload.payload.svm_event.license_data_update.license_id = (UBYTE *)HNSM_Mem_Alloc(size+1);
                memcpy(payload.payload.svm_event.license_data_update.license_id, "NULL",size);
                payload.payload.svm_event.license_data_update.license_id[size] = '\0';
                payload.payload.svm_event.license_data_update.license_id_size = size;
            }
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,
                           "LICENSE_BLOB To IPC license_blob[%x], license_blob_size[%d], license_id[%x], license_id_size[%d]",
                           payload.payload.svm_event.license_data_update.license_blob,
                           payload.payload.svm_event.license_data_update.license_blob_size,
                           payload.payload.svm_event.license_data_update.license_id,
                           payload.payload.svm_event.license_data_update.license_id_size));
        break;

        case HNSMS_SVM_EVENT_EIT_PF_AQUIRED:
            payload.event = HNSMS_SESSION_EVENT_SVM_EIT_PF_UPDATE;
            payload.payload.svm_event.eit_pf_update.context_id = notification->payload.eit_pf_update.context_id;

            size = notification->payload.eit_pf_update.eit_pf_section_zero_size;
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "eit_pf_section_zero_size from CORE size [%d]",size));
            if (size > 0)
            {
                payload.payload.svm_event.eit_pf_update.eit_pf_section_zero = (UBYTE *)HNSM_Mem_Alloc(size+1);
                memcpy(payload.payload.svm_event.eit_pf_update.eit_pf_section_zero,notification->payload.eit_pf_update.eit_pf_section_zero,size);
                payload.payload.svm_event.eit_pf_update.eit_pf_section_zero[size] = '\0';
                payload.payload.svm_event.eit_pf_update.eit_pf_section_zero_size = size;
            }

            size = notification->payload.eit_pf_update.eit_pf_section_one_size;
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "eit_pf_section_one_size from CORE size [%d]",size));
            if (size > 0)
            {
                payload.payload.svm_event.eit_pf_update.eit_pf_section_one = (UBYTE *)HNSM_Mem_Alloc(size+1);
                memcpy(payload.payload.svm_event.eit_pf_update.eit_pf_section_one,notification->payload.eit_pf_update.eit_pf_section_one,size);
                payload.payload.svm_event.eit_pf_update.eit_pf_section_one[size] = '\0';
                payload.payload.svm_event.eit_pf_update.eit_pf_section_one_size = size;
            }

            if (notification->payload.eit_pf_update.eit_pf_section_zero == NULL)
            {
                size = 4;
                payload.payload.svm_event.eit_pf_update.eit_pf_section_zero = (UBYTE *)HNSM_Mem_Alloc(size+1);
                memcpy(payload.payload.svm_event.eit_pf_update.eit_pf_section_zero, "NULL",size);
                payload.payload.svm_event.eit_pf_update.eit_pf_section_zero[size] = '\0';
                payload.payload.svm_event.eit_pf_update.eit_pf_section_zero_size = size;
            }
            if (notification->payload.eit_pf_update.eit_pf_section_one == NULL)
            {
                size = 4;
                payload.payload.svm_event.eit_pf_update.eit_pf_section_one = (UBYTE *)HNSM_Mem_Alloc(size+1);
                memcpy(payload.payload.svm_event.eit_pf_update.eit_pf_section_one, "NULL",size);
                payload.payload.svm_event.eit_pf_update.eit_pf_section_one[size] = '\0';
                payload.payload.svm_event.eit_pf_update.eit_pf_section_one_size = size;
            }

            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "EIT PF to IPC: section_zero[%x], section_zero_size[%d], section_one[%x], section_one_size[%d]",
                           payload.payload.svm_event.eit_pf_update.eit_pf_section_zero,
                           payload.payload.svm_event.eit_pf_update.eit_pf_section_zero_size,
                           payload.payload.svm_event.eit_pf_update.eit_pf_section_one,
                           payload.payload.svm_event.eit_pf_update.eit_pf_section_one_size));
        break;

        case HNSMS_SVM_EVENT_SIGNAL_STATUS:
            payload.event = HNSMS_SESSION_EVENT_SVM_SIGNAL_STATUS_UPDATE;
            payload.payload.svm_event.signal_status_update.context_id = notification->payload.signal_status_update.context_id;
            payload.payload.svm_event.signal_status_update.signal_status = notification->payload.signal_status_update.signal_status;

            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Signal Status change to IPC signal_status = [%d]",
                           payload.payload.svm_event.signal_status_update.signal_status));

        break;

#ifdef ENABLE_UPNP_BMS_SERVICE
        case HNSMS_SVM_EVENT_SERVICE_LIST_UPDATE:
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "HNSMS_SVM_EVENT_SERVICE_LIST_UPDATE"));
            payload.event = HNSMS_EVENT_SVM_SERVICE_LIST_UPDATE;
            payload.payload.svm_event.serv_list_update.list_update_info = notification->payload.serv_list_update.list_update_info;

            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Service List Changed "));

        break;
#endif /*ENABLE_UPNP_BMS_SERVICE*/

        case HNSMS_SVM_EVENT_CADRM_STATUS:
            payload.event = HNSMS_SESSION_EVENT_SVM_CADRM_STATUS_UPDATE;
            payload.payload.svm_event.cadrm_status_update = notification->payload.cadrm_status_update;

            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "CA DRM status to IPC  "));
        break;

        case HNSMS_SVM_EVENT_CADRM_FINGER_PRINT:
            payload.event = HNSMS_SESSION_EVENT_SVM_CADRM_FINGER_PRINT;
            payload.payload.svm_event.finger_print_info = notification->payload.finger_print_info;

            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "CA DRM Finger Print to IPC  "));
        break;

        case HNSMS_SVM_EVENT_HORIZENTAL_DEVICE_START_REQ:
            payload.event = HNSMS_EVENT_SVM_HORIZENTAL_DEVICE_START_REQ;
            payload.payload.svm_event.horizental_device_req = notification->payload.horizental_device_req;

            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Horizental device request "));
            break;

        case HNSMS_SVM_EVENT_AUDIO_SUBTITLE_LANG_UPDATE:
            payload.event = HNSMS_EVENT_SVM_AUDIO_SUBTITLE_LANG_UPDATE;
            payload.payload.svm_event.audio_subtitle_lang_update.context_id = notification->payload.audio_subtitle_lang_update.context_id;
            payload.payload.svm_event.audio_subtitle_lang_update.xcon = notification->payload.audio_subtitle_lang_update.xcon;
            payload.payload.svm_event.audio_subtitle_lang_update.component_type = notification->payload.audio_subtitle_lang_update.component_type;

            size = notification->payload.audio_subtitle_lang_update.num_of_lang * HNSM_MAX_LANG_LEN;
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "No of Audio/Subt in PMT from CORE size [%d]",
                notification->payload.audio_subtitle_lang_update.num_of_lang));
            if (size > 0)
            {
                strncpy((char *)payload.payload.svm_event.audio_subtitle_lang_update.langauge ,
                    (char *)notification->payload.audio_subtitle_lang_update.langauge, size);
                payload.payload.svm_event.audio_subtitle_lang_update.num_of_lang = notification->payload.audio_subtitle_lang_update.num_of_lang;
            }
            break;

        case HNSM_SVM_EVENT_PARENTAL_RATING:
            payload.event = HNSMS_SESSION_EVENT_SVM_PARENTAL_RATING;
            payload.payload.svm_event.pr_update.context_id = notification->payload.pr_update.context_id;
            payload.payload.svm_event.pr_update.parental_rating = notification->payload.pr_update.parental_rating;

            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"payload.payload.svm_event.pr_update.parental_rating = %ld \n",
                payload.payload.svm_event.pr_update.parental_rating));
            break;

        default :
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Unsupported Event"));
            status = HNSM_STATUS_PARAMETER_ERROR;
        break;
    }

    if (status == HNSM_STATUS_SUCCESS)
    {
        HNSM_SendMessage((HNSM_EVENT)EV_HNSMS_SRV_MSG_TYPE_SESSION_EVENT, &payload, sizeof(payload));
        ret_status = OK;
    }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO, "status [%d]", ret_status));
    HNSM_LOG_FN_EXIT();
    return ret_status;
}

/****************************************************************************
*
*  Function Name : HNSMS_GetclientDeviceByUdnId
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSMS_ClientDeviceUdnInfo* HNSMS_GetclientDeviceByUdnId (ULONG udn_id)
{
    ULONG i = 0u;
    HNSMS_ClientDeviceUdnInfo *device = NULL;

    HNSM_DECLARE_FUNCTION ("HNSMS_GetclientDeviceByUdnId");
    HNSM_LOG_INFO ( (HNSM_TRACE_INFO_INFO, "Start udn_id (%d)", udn_id));

    /*find the device related to this session*/
    for(i=0u; (i<HNSMS_MAX_NUM_IPCLINET) && (NULL==device); i++)
    {
        if(udn_id == f_client_devices_udn_info[i].udn_id)
        {
            device = &(f_client_devices_udn_info[i]);
            break;
        }
    }

    HNSM_LOG_RETURN ((HNSM_TRACE_INFO_INFO, "return device: %d", device));
    return device;
}


/****************************************************************************
*
*  Function Name : HNSMS_GetclientDeviceByUdn
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSMS_ClientDeviceUdnInfo* HNSMS_GetclientDeviceByUdn (UBYTE* client_udn)
{
    ULONG i = 0u;
    HNSMS_ClientDeviceUdnInfo *device = NULL;

    HNSM_DECLARE_FUNCTION ("HNSMS_GetclientDeviceByUdn");
    HNSM_LOG_INFO ( (HNSM_TRACE_INFO_INFO, "client_udn (%s)", client_udn));

    /*find the device related to this session*/
    for(i=0u; (i<HNSMS_MAX_NUM_IPCLINET) && (NULL==device); i++)
    {
        if(strcmp( (const char *)client_udn, (const char *)f_client_devices_udn_info[i].device_udn) == 0)
        {
            device = &(f_client_devices_udn_info[i]);
            break;
        }
    }

    HNSM_LOG_RETURN ((HNSM_TRACE_INFO_INFO, "return device: %d", device));
    return device;
}


/****************************************************************************
*
*  Function Name : HNSMS_GetServiceHandle
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
SSM_UPNP_ListenerHdl HNSMS_GetServiceHandle(E_UPNP_SERVICE_TYPE type)
{
    SSM_UPNP_ListenerHdl handle = SSM_UPNP_LISTENER_HDL_INVALID;

    HNSM_DECLARE_FUNCTION(("HNSMS_GetServiceHandle"));

    if (TRUE == IS_UPNP_DEVICE_VALID(type))
    {
        switch (type)
        {
          case E_UPNP_SERVICE_TYPE_CM:
                handle = f_cm_service_handle;
                break;
          case E_UPNP_SERVICE_TYPE_AVT:
                handle = f_avt_service_handle;
                break;
          case E_UPNP_SERVICE_TYPE_BMS:
                handle = f_bms_service_handle;
                break;
          case E_UPNP_SERVICE_TYPE_VWS:
                handle = f_vws_service_handle;
                break;
          default:
                HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "Invalid device type"));
                break;
        }
    }
    HNSM_LOG_RETURN ((HNSM_TRACE_INFO_INFO, "device type :%d device handle", type, handle));
    return handle;
}

/****************************************************************************
*
*  Function Name : HNSMS_GetMGWServerHostingStatus
*  Description   : This function is used to know MGW running status (in MGW).
*  Parameters    : DIAGNOSTIC_PARAMETER *diag
*  Returns       : void
*
*****************************************************************************/

void HNSMS_GetMGWServerHostingStatus(DIAGNOSTIC_PARAMETER *diag)
{
    HNSM_DECLARE_FUNCTION(("HNSMS_GetMGWServerHostingStatus"));

    if(f_avt_cm_srv_enable && HNSM_IsOperationStateRunning())
    {
        diag->mgw_server_hosting_status = MGW_SERVER_HOSTING_STATUS_HOSTED;

    }
    else
    {
        diag->mgw_server_hosting_status = MGW_SERVER_HOSTING_STATUS_NOT_HOSTED;
    }

    HNSM_LOG_INFO ( (HNSM_TRACE_INFO_INFO, "MGW server hosting status is (%d)", diag->mgw_server_hosting_status));
}

/****************************************************************************
*
*  Function Name : HNSMS_GetRemoteClientLocatorInfo
*  Description   : This function is used to find the locator information of the connected client
*  Parameters    : DIAGNOSTIC_PARAMETER *diag
*  Returns       : void
*
*****************************************************************************/
void HNSMS_GetRemoteClientLocatorInfo(DIAGNOSTIC_PARAMETER *diag)
{
    SVM_REMOTE_DEVICE_ID remote_device_id;
    ULONG client_id;
    HNSMS_Session *session  = NULL;
    SERVICE_REF serv_ref;
    USHORT l_event_id = 0;
    ULONG duration = 0;
    NDS_TIME evt_time = {0};
    STATUS  status = HNSM_INT_STATUS_NOT_OK;
    extern HNSM_INT_STATUS CreateSrvRefFromURL(_HNSM_IN_ HNSMS_Session *session,
    _HNSM_OUT_ SERVICE_REF *serv_ref);

    HNSM_DECLARE_FUNCTION(("HNSMS_GetRemoteClientLocatorInfo"));

    status = SVM_GetRemoteDeviceIdByDeviceName(diag->diag_remote_client.remote_client_info->dev_name, &remote_device_id);

    if (status != OK)
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "SVM_GetRemoteDeviceIdByDeviceName failed! status:%d",status ));
    }
    else
    {
        status = SVM_ClientGetIdByRemoteDeviceId(remote_device_id, &client_id);

    if (status != OK)
    {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "SVM_ClientGetIdByRemoteDeviceId failed! status:%d",status ));
    }
    else
    {
        session = HNSMS_SessionGetByClientID(client_id);

        if (session != NULL)
        {
            status = CreateSrvRefFromURL(session, &serv_ref);
            if (HNSM_INT_STATUS_OK != status)
            {
                HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Creating service ref from URL has failed !!!! AVT Instance ID[%d]", session->AVTransportID));
            }
            else
            {
                status = APIPfEvent(&serv_ref, (UBYTE)0, &evt_time, &duration, &l_event_id);
                /** Currently handled only for DVBevent locator type, requirements and design are yet to be finalized for handling of all types of locator. **/
                diag->remote_client_locator_info.loc_type  = LOCATOR_TYPE_DVB_EVENT;
                diag->remote_client_locator_info.loc.evt_ref.event_id = l_event_id;
                diag->remote_client_locator_info.loc.evt_ref.service_id = serv_ref.service_id;
                diag->remote_client_locator_info.loc.evt_ref.transport_stream_id = serv_ref.transport_stream_id;
                diag->remote_client_locator_info.loc.evt_ref.original_network_id = serv_ref.original_network_id;
            }
        }
        else
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "HNSMS_SessionGetByClientID failed! session id not found -status:%d",status ));
        }
    }
    }

    HNSM_LOG_INFO ( (HNSM_TRACE_INFO_INFO, "HNSMS_GetRemoteClientLocatorInfo"));
}

USHORT HNSMS_GetMaxTransferSessions(void)
{
    return HNSMS_MAX_TRANSFER_SESSIONS;
}
