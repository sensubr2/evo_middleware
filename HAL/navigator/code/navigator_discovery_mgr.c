/*****************************************************************************
 *  Copyright (c) 2009  : NDS Limited
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : MH CORE
 *  Task/Module Name    : Navigator
 *  File Name           : navigator_discovery_mgr.c
 *  Author              : Chandrashekar D kadlajji / T.Keerthi Kumar
 *  Originated          :
 *
 *  Description         : This contains the Discovery manager implementations of the Navigator module.
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/
#include <stdio.h>
#include <string.h>
#include "parambagtypes.h"
#include "parambagapi.h"
#include "systemutil_xml.h"
#include "navitypes.h"
#include "naviapi.h"
#include "simclist.h"
#include "navigator_internal.h"
#include "navigator_dlnadevice.h"
#include "navigator_port.h"
#include "navigator_common.h"
#include "navigator_discovery_mgr.h"
#include "navigator_upnp.h"
#include "navigator_xml.h"
#include "navigator_upnp_wrapper.h"
#include "navigator_ca.h"
#include "navigator_dummy_ca.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726 */

/******************************** Macros **************************************/
#define NAV_DFLT_DEV_LIST_INDEX         (0)
#define NAV_UPNP_SSDP_ALL_STR           "ssdp:all"

/*************************** GLOBAL Parameters ********************************/

extern OS_EVENT *NAV_EV_QUEUE;

extern OS_EVENT *disc_sync_sem;

static NAV_DISC_SESSION l_disc_session[NAV_MAX_DISC_SESSIONS];

static NAV_GLOBAL_DEVICE_LIST g_device_list[NAV_MAX_DISC_SESSIONS];

static NAV_OBSERVER_INFO g_observer_list[NAV_MAX_OBSERVERS];


/********************************** Internal Functions ************************************/

typedef NAV_API_STATUS (*DiscoveryGetDeviceInfoHdlr)(NAV_DISC_DEVICE_INFO_HDLR * p_dev_hdlr);

typedef void (* DiscoveryStartOprStatusHdlr)(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr);

typedef NAV_API_STATUS (*StopDiscoveryOprHdlr) (NAV_STOP_DISCOVERY_HDLR* p_stop_session);

typedef NAV_API_STATUS (*StartDiscoveryHdlr)(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr);

typedef void (*DestroyDeviceInfoHdlr) (NAV_DEVICE * p_src_device);

typedef NAV_API_STATUS (*CopyDeviceInfoHdlr)(NAV_DEVICE_INFO_REQUEST * p_app_device, NAV_DEVICE * p_device);

typedef NAV_DEVICE * (*GetDeviceParamHdlr)(NAV_DEVICE_INFO_REQUEST * p_device_info, NAV_DISC_DEVICE_INFO_HDLR * p_dev_hdlr);

typedef NAV_API_STATUS (*RescanDiscoveryHdlr)(NAV_DISCOVERY_RESCAN_OPR_HDLR *p_opr_hdlr);

static void NAV_DISCOVERYMGR_SemLock(void);

static void NAV_DISCOVERYMGR_SemUnLock(void);

static NAV_DEVICE * NAV_DISCOVERYMGR_GetNAVDeviceInstance(void);

static void NAV_DISCOVERYMGR_DestroyNavDeviceInstance(NAV_DEVICE * p_device);/*CQ01482617*/

static NAV_DISC_SESSION * NAV_DISCOVERYMGR_GetFreeSession(void);

NAV_USHORT NAV_DISCOVERYMGR_GetFreeSlotInDeviceList(void);

static NAV_OBSERVER_INFO * NAV_DISCOVERYMGR_GetObserverSlot (void);

static void NAV_DISCOVERYMGR_DestroyDeviceInfoByNumber(NAV_DEVICE * p_src_device);

static void NAV_DISCOVERYMGR_DestroyDeviceInfoByUDN(NAV_DEVICE * p_src_device);

static NAV_API_STATUS NAV_DISCOVERYMGR_FetchSessionParam(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr);

static NAV_API_STATUS NAV_DISCOVERYMGR_InitSessionParam(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr);

static NAV_API_STATUS NAV_DISCOVERYMGR_CheckOprSupport(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr);

static NAV_API_STATUS NAV_DISCOVERYMGR_ResetDeviceList(NAV_STOP_DISCOVERY_HDLR* p_stop_session);

static NAV_API_STATUS NAV_DISCOVERYMGR_UnInitWrapperSession(NAV_STOP_DISCOVERY_HDLR* p_stop_session);

static NAV_API_STATUS NAV_DISCOVERYMGR_UpdateClntObserver(NAV_STOP_DISCOVERY_HDLR* p_stop_session);

static NAV_API_STATUS NAV_DISCOVERYMGR_UnInitSessionParams(NAV_STOP_DISCOVERY_HDLR* p_stop_session);
/*CQ1461654*/
static NAV_API_STATUS NAV_DISCOVERYMGR_UnInitControlPointSettings(NAV_STOP_DISCOVERY_HDLR* p_stop_session);

static void NAV_DISCOVERYMGR_DummyFunction(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr);

static void NAV_DISCOVERYMGR_StatusUpdateToAppln(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr);

static void NAV_DISCOVERYMGR_StatusUpdateToObservers(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr);

static NAV_API_STATUS NAV_DISCOVERYMGR_CopyPartialDeviceInfo(NAV_DEVICE_INFO_REQUEST * p_dev_info, NAV_DEVICE * p_device);

static NAV_API_STATUS NAV_DISCOVERYMGR_CopyFullDeviceInfo(NAV_DEVICE_INFO_REQUEST * p_dev_info, NAV_DEVICE * p_device);

static NAV_API_STATUS NAV_DISCOVERYMGR_GetParamBag( NAV_OPERATION_HANDLE session_handle, PARAMBAG_PARAMETER_BAG *param_bag);
#if 0
static NAV_API_STATUS NAV_DISCOVERYMGR_CheckForDeviceFilterMatch(PARAMBAG_PARAMETER_BAG sess_parmbag, PARAMBAG_PARAMETER_BAG glbl_parmbag);
#endif
static NAV_API_STATUS NAV_DISCOVERYMGR_InitSession(NAV_DISC_SESSION  *p_session,NAV_DISCOVERY_START_PL *startParam);

static NAV_API_STATUS NAV_DISCOVERYMGR_UnInitUpnpWrapper(NAV_STOP_DISCOVERY_HDLR* p_stop_session);

static NAV_API_STATUS NAV_DISCOVERYMGR_DestroySessionByHandle(NAV_OPERATION_HANDLE   session_handle);

static NAV_DEVICE * NAV_DISCOVERYMGR_GetDeviceByNumber(NAV_DEVICE_INFO_REQUEST * p_device_info, NAV_DISC_DEVICE_INFO_HDLR * p_dev_hdlr);

static NAV_DEVICE * NAV_DISCOVERYMGR_GetDeviceByUDN(NAV_DEVICE_INFO_REQUEST_STRING *p_device_info, NAV_DISC_DEVICE_INFO_HDLR * p_dev_hdlr);

static NAV_API_STATUS NAV_DISCOVERYMGR_GetDeviceList(NAV_DISC_DEVICE_INFO_HDLR * p_dev_hdlr);

static NAV_API_STATUS NAV_DISCOVERYMGR_GetDeviceListSync(NAV_DISC_DEVICE_INFO_HDLR * p_dev_hdlr);/*CQ01482617*/

static NAV_API_STATUS NAV_DISCOVERYMGR_GetListSize(NAV_DISC_DEVICE_INFO_HDLR * p_dev_hdlr);

static NAV_API_STATUS NAV_DISCOVERYMGR_GetDeviceInfo(NAV_DISC_DEVICE_INFO_HDLR * p_dev_hdlr);

static NAV_API_STATUS NAV_DISCOVERYMGR_CreateSession ( NAV_OPERATION_HANDLE *session_handle);

NAV_API_STATUS NAV_DISCOVERYMGR_StartDiscoveryHandler( NAV_INT_PAYLOAD_TYPE payload_type,
                                                              void* pHandler_param,void *ret_handle);

static NAV_API_STATUS NAV_DISCOVERYMGR_StopDiscoveryHandler(  NAV_OPERATION_HANDLE discovery_session_handle,
                                                              NAV_BOOL disc_stop_flag );

static NAV_API_STATUS NAV_DISCOVERYMGR_GetDeviceListHandler ( NAV_INT_PAYLOAD_TYPE payload_type,
                                                              void* pHandler_param,
                                                              void** sync_ret_handle);

static NAV_API_STATUS NAV_DISCOVERYMGR_GetSessionPropertiesHandler(NAV_DISC_DEVICE_INFO_HDLR * p_dev_hdlr);

static NAV_API_STATUS NAV_DISCOVERYMGR_GetDeviceInfoFromUDN(NAV_DISC_DEVICE_INFO_HDLR * p_dev_hdlr);

static void NAV_DISCOVERYMGR_DestroyPBagConfig(PARAMBAG_PARAMETER_BAG discovery_pbag);

static void NAV_DISCOVERYMGR_DestroyDiscoverySessionParam(NAV_DISC_SESSION  *p_session);

static NAV_API_STATUS NAV_DISCOVERYMGR_DestroyControlPoint(NAV_DEVICE_MONITORED monitor_mode);

static NAV_API_STATUS NAV_DISCOVERYMGR_DestroyDiscoverySessionPBag(NAV_DISC_SESSION * p_session);

static NAV_API_STATUS NAV_DISCOVERYMGR_CancelTimerAlarm(NAV_DISC_SESSION * p_session);

static NAV_API_STATUS NAV_DISCOVERYMGR_DestroyControlPointByMonitorMode(NAV_DEVICE_MONITORED monitor_mode);

static void NAV_DISCOVERYMGR_StopDeviceAuthentication(NAV_USHORT dev_list_index);

static void NAV_DISCOVERYMGR_StopDeviceAuthenticationForDevice(
                        NAV_USHORT dev_list_index, NAV_UINT32 dev_index);

NAV_CA_STATUS NAV_AUTHMGR_SAC4AuthCb(NAV_AUTHENTICATION_STATUS auth_status,
                                 NAV_UBYTE *p_udn);

NAV_DUMMY_CA_STATUS NAV_AUTHMGR_DummyAuthCb(NAV_AUTHENTICATION_STATUS auth_status,
                                            NAV_UBYTE *p_udn, NAV_ULONG cookie);

NAV_API_STATUS NAV_DISCOVERYMGR_StopDummyAuthentication(NAV_UBYTE *p_udn);

NAV_API_STATUS NAV_DISCOVERYMGR_StartDummyAuthentication(NAV_UBYTE *p_ip_address,
                       NAV_USHORT port_num, NAV_UBYTE *p_udn, NAV_ULONG cookie);

NAV_API_STATUS NAV_DISCOVERYMGR_StopSAC4Authentication(NAV_UBYTE *p_udn);

NAV_API_STATUS NAV_DISCOVERYMGR_StartSAC4Authentication(NAV_UBYTE *p_ip_address, NAV_USHORT port_num,
                                                        NAV_UBYTE *p_udn, NAV_ULONG cookie);

NAV_API_STATUS NAV_DISCOVERYMGR_HandleStartSac4Authenticationfailure(NAV_UBYTE *p_udn);

static NAV_DEVICE_AUTH_STATUS NAV_DISCOVERYMGR_GetDeviceAuthStatusFromNavAuthStatus(
                                                NAV_AUTHENTICATION_STATUS auth_status);

static NAV_DEVICE_NOTIFY_TYPE NAV_DISCOVERYMGR_GetNotifyTypeFromNavAuthStatus(
                                                    NAV_DEVICE_AUTH_STATUS auth_status);

static NAV_API_STATUS NAV_DISCOVERYMGR_HandleDummyDeviceAuthCallback(NAV_UBYTE *p_udn,
                                                                     NAV_AUTHENTICATION_STATUS auth_status,
                                                                     NAV_ULONG cookie);
static NAV_API_STATUS NAV_DISCOVERYMGR_HandleDeviceAuthCallback(NAV_UBYTE *p_udn,
                            NAV_AUTHENTICATION_STATUS auth_status);

static NAV_API_STATUS NAV_DISCOVERYMGR_InvokeDiscoveryCallback(
                            NAV_DEVICE* p_device, NAV_USHORT dev_list_index,
                            NAV_DEVICE_NOTIFY_TYPE notify_type);

static NAV_API_STATUS NAV_DISCOVERYMGR_SetDeviceAuthenticationStatus(NAV_DEVICE* p_device,
                                    NAV_AUTHENTICATION_STATUS auth_status);

NAV_API_STATUS NAV_DISCOVERYMGR_DecrementGlobalDevListInstanceReferenceCount(NAV_USHORT global_dev_index);
static NAV_API_STATUS NAV_DISCOVERYMGR_RescanCheckOprSupport(NAV_DISCOVERY_RESCAN_OPR_HDLR *p_opr_hdlr);
static NAV_API_STATUS NAV_DISCOVERYMGR_RescanFetchSessionParam(NAV_DISCOVERY_RESCAN_OPR_HDLR *p_opr_hdlr);
NAV_API_STATUS NAV_DISCOVERYMGR_RescanDiscoveryHandler(NAV_INT_PAYLOAD_TYPE payload_type,
                                                      void* pHandler_param, void *ret_handle);


static StopDiscoveryOprHdlr NAV_FP_StopDiscoveryOpr[] =
                                                        {
                                                            NAV_DISCOVERYMGR_ResetDeviceList,
                                                            NAV_DISCOVERYMGR_UnInitWrapperSession,
                                                            NAV_DISCOVERYMGR_UpdateClntObserver,
                                                            NAV_DISCOVERYMGR_UnInitSessionParams,
                                                            NAV_DISCOVERYMGR_UnInitControlPointSettings,/*CQ1461654*/
                                                            NULL
                                                        };
/*RC: Specify the sequnce of operation done here - low priority */
static StartDiscoveryHdlr NAV_FP_StartDiscoveryHdlr[] =
                                                        {
                                                            NAV_DISCOVERYMGR_FetchSessionParam,
                                                            NAV_DISCOVERYMGR_InitSessionParam,
                                                            NAV_DISCOVERYMGR_CheckOprSupport,
                                                            NAV_DISCOVERYMGR_UPnPDiscoveryHandler,
                                                            NULL
                                                        };

/*RC: Specify the sequnce of operation done here - low priority */
static RescanDiscoveryHdlr NAV_FP_RescanDiscoveryHandler[] =
                                                        {
                                                            NAV_DISCOVERYMGR_RescanFetchSessionParam,
                                                            NAV_DISCOVERYMGR_RescanCheckOprSupport,
                                                            NAV_DISCOVERYMGR_UPnPRescanHandler,
                                                            NULL
                                                        };

static DiscStartAuthenticationHdlr NAV_FP_DiscStartAuthenticationHdlr[] =
                                                        {
                          /*NAV_AUTHENTICATION_TYPE_NONE*/  NAV_DISCOVERYMGR_StartDummyAuthentication,
                          /*NAV_AUTHENTICATION_TYPE_SAC4*/  NAV_DISCOVERYMGR_StartSAC4Authentication,
                                                            NULL
                                                        };

static DiscStopAuthenticationHdlr NAV_FP_DiscStopAuthenticationHdlr[] =
                                                        {
                                                            NAV_DISCOVERYMGR_StopDummyAuthentication,
                                                            NAV_DISCOVERYMGR_StopSAC4Authentication,
                                                            NULL
                                                        };

static DiscoveryStartOprStatusHdlr NAV_FP_UpdateDiscoveryOprStatus[] =
                                                        {
                                    /*NAV_STATUS_OK*/       NAV_DISCOVERYMGR_DummyFunction,
                                    /*NAV_STATUS_ASYNC*/    NAV_DISCOVERYMGR_StatusUpdateToObservers,
                                    /*Default*/             NAV_DISCOVERYMGR_StatusUpdateToAppln,
                                                            NULL
                                                        };

static DiscoveryGetDeviceInfoHdlr NAV_FP_GetDeviceInfoHdlr [] =
                                                        {
                                                            NAV_DISCOVERYMGR_GetDeviceInfo,
                                                            NAV_DISCOVERYMGR_GetDeviceInfoFromUDN,
                                                            NAV_DISCOVERYMGR_GetDeviceList,
                                                            NAV_DISCOVERYMGR_GetListSize,
                                                            NAV_DISCOVERYMGR_GetDeviceListSync,/*CQ01482617*/
                                                            NULL
                                                        };

static DestroyDeviceInfoHdlr NAV_FP_DestroyDeviceInfoHdlr[] =
                                                        {
                                                            NAV_DISCOVERYMGR_DestroyDeviceInfoByNumber,
                                                            NAV_DISCOVERYMGR_DestroyDeviceInfoByUDN,
                                                            NULL
                                                        };

static CopyDeviceInfoHdlr NAV_FP_CopyDeviceInfoHdlr[] =
                                                        {
                                                            NAV_DISCOVERYMGR_CopyPartialDeviceInfo,
                                                            NAV_DISCOVERYMGR_CopyFullDeviceInfo,
                                                            NULL
                                                        };

static GetDeviceParamHdlr NAV_FP_GetDeviceParamHdlr[] =
                                                        {
                                                            NAV_DISCOVERYMGR_GetDeviceByNumber,
                                                            NULL,
                                                            NULL
                                                        };

/********************************** Function Definitions ************************************/
/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
static NAV_BOOL NAV_DISCOVERYMGR_IsValidSessionHandle(NAV_OPERATION_HANDLE session_handle)
{
    NAV_BOOL ret_status = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_IsValidSessionHandle");

    if( NAV_SESSION_MASK == (session_handle & NAV_SESSION_MASK) )
        ret_status = NAV_TRUE;
    else
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Received INVALID Discovery Handle: 0x%x", session_handle));

    return ret_status;
}

NAV_API_STATUS GetDeviceInfo(NAV_PARTIAL_DEVICE_INFO * p_partial_dev_info, NAV_UBYTE *udn)
{
    NAV_ULONG icount = 0;
    NAV_BYTE disc_handle_str[NAV_MAX_DISC_HANDLE_LEN + 1] = {0};
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    for(icount = 0; icount < NAV_MAX_DISC_SESSIONS; icount++)
    {
        if(l_disc_session[icount].in_use == NAV_TRUE)
        {
            sprintf((char *)disc_handle_str, "%lu",l_disc_session[icount].session_id);
            if(NAV_STATUS_OK == NAV_COMMON_GetSessionPropertyInfo(p_partial_dev_info, udn, disc_handle_str))
            {
                status = NAV_STATUS_OK;
                break;
            }
        }
    }
    return status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
static NAV_OPERATION_HANDLE NAV_DISCOVERYMGR_GetDecodedHandle(NAV_OPERATION_HANDLE session_handle)
{
    NAV_OPERATION_HANDLE ret_handle = NAV_INVALID_HANDLE;

    ret_handle = session_handle & NAV_SESSION_UNMASK;

    return ret_handle;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetParamBag
 *
 ******************************************************************************/
/*!
 *     \brief This function decodes the session handle passed and returns the
 *            parameter bag associated with that discovery session.
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If session is valid
 *                           2. NAV_STATUS_INVALID_PARAMS - If the session is invalid.
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_GetParamBag( NAV_OPERATION_HANDLE session_handle,
                                                    PARAMBAG_PARAMETER_BAG *param_bag)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    if(NAV_TRUE == NAV_DISCOVERYMGR_IsValidSessionHandle(session_handle))
    {
        session_handle = NAV_DISCOVERYMGR_GetDecodedHandle(session_handle);

        NAV_DISCOVERYMGR_SemLock();
        if( NAV_TRUE == (l_disc_session[session_handle].in_use))
        {
            (*param_bag) = l_disc_session[session_handle].session_parameters;
            nav_status= NAV_STATUS_OK;
        }
        NAV_DISCOVERYMGR_SemUnLock();
    }

    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetDiscoveryParambag
 *
 ******************************************************************************/
/*!
 *     \brief This is the function used to start the Navigator device discovery.
 *
 *   \param[in] session_handle - Discovery handle of successfully started discovery
 *                                 session.
 *   \param[out] param_bag  -  Parameter bag containing discovery parameters.
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful
 *                           2. NAV_STATUS_NOT_OK - if discovery handle is invalid
 *
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_GetDiscoveryParambag(NAV_OPERATION_HANDLE session_handle,
                                                     PARAMBAG_PARAMETER_BAG *param_bag)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    status = NAV_DISCOVERYMGR_GetParamBag(session_handle, param_bag);

    return status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
/*
TODO :-
three parameters in this function are part of payload structure,
better take pointer to payload structure as argument.
*/
/*RC: Rename NAV_DISCOVERYMGR_NotifyStartEvent() */
static NAV_API_STATUS NAV_DISCOVERYMGR_NotifyStartEvent(NAV_OPERATION_HANDLE *session_handle,
                                                        PARAMBAG_PARAMETER_BAG param_bag,
                                                        NAV_DeviceDiscoveryCallBackFn DiscoveryCB)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_INT_PAYLOAD msg_payload ;
    NAV_DISCOVERY_START_PL *payload = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_NotifyStartEvent");

    memset(&msg_payload, 0, sizeof(NAV_INT_PAYLOAD));

    /*RC: Always use same casing across code base */
    payload = NAV_PORT_malloc(sizeof(NAV_DISCOVERY_START_PL));
    if(NULL != payload)
    {
        payload->discovery_callback = DiscoveryCB;
        payload->discovery_handle   = *session_handle;
        payload->param_bag          = param_bag;

        msg_payload.type = NAV_INT_PAYLOAD_TYPE_START_DEVICE_DISCOVERY;
        msg_payload.pHandler_param = payload;
        msg_payload.handler = NAV_DISCOVERYMGR_StartDiscoveryHandler;

        /*TODO :-move this to a function and free the payload there*/

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"[NAV_DISCOVERYMGR_NotifyStartEvent][EPGEngine]Discovery Request: %ld",
                            NAV_COMMON_GetRTCTics()));
        if (OS_NO_ERR == OSQEasyPost(&msg_payload, sizeof(NAV_INT_PAYLOAD), NAV_EV_QUEUE,
                                     OSGetTaskID(), NAV_TASK_ID, NAV_EV_NEW_WORK))
        {
            nav_status = NAV_STATUS_ASYNC;
        }
        else
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL, "OSQEasyPost failed: Discovery Start"));
            NAV_PORT_free(payload);
            /*RC: Assigne pointer to NULL after Free operation */
        }
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "return status 0X%X",nav_status));

    return nav_status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
/*NAV_DISCOVERYMGR_NotifyRescanEvent() */
static NAV_API_STATUS NAV_DISCOVERYMGR_NotifyRescanEvent(NAV_OPERATION_HANDLE *session_handle)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_INT_PAYLOAD msg_payload ;
    NAV_DISCOVERY_RESCAN_PL *payload = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_NotifyRescanEvent");

    memset(&msg_payload, 0, sizeof(NAV_INT_PAYLOAD));

    /*RC: Always use same casing across code base */
    payload = NAV_PORT_malloc(sizeof(NAV_DISCOVERY_RESCAN_PL));
    if(NULL != payload)
    {
        payload->discovery_handle   = *session_handle;

        msg_payload.type = NAV_INT_PAYLOAD_TYPE_DEVICE_DISCOVERY_RESCAN;
        msg_payload.pHandler_param = payload;
        msg_payload.handler = NAV_DISCOVERYMGR_RescanDiscoveryHandler;

        /*TODO :-move this to a function and free the payload there*/
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"[NAV_DISCOVERYMGR_NotifyRescanEvent][EPGEngine]Rescan Request: %ld",
                            NAV_COMMON_GetRTCTics()));
        if (OS_NO_ERR == OSQEasyPost(&msg_payload, sizeof(NAV_INT_PAYLOAD), NAV_EV_QUEUE,
                                     OSGetTaskID(), NAV_TASK_ID, NAV_EV_NEW_WORK))
        {
            nav_status = NAV_STATUS_ASYNC;
        }
        else
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL, "OSQEasyPost failed: Discovery Rescan "));
            NAV_PORT_free(payload);
            /*RC: Assigne pointer to NULL after Free operation */
        }
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "return status 0X%X",nav_status));

    return nav_status;
}


/******************************************************************************
 *  Function Name : NAV_DISCOVERYMGR_DestroyPBagConfig
 ******************************************************************************/
/*!
 *  \brief
 *
 ******************************************************************************/
static void NAV_DISCOVERYMGR_DestroyPBagConfig(PARAMBAG_PARAMETER_BAG discovery_pbag)
{/*CQ01461654*/
    if(PARAMBAG_INVALID_HANDLE != discovery_pbag)
    {
        (void)PARAMBAG_API_ParameterBagDestroy(discovery_pbag);
    }
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_StartDiscovery
 *
 ******************************************************************************/
/*!
 *     \brief This is the function used to start the Navigator device discovery.
 *
 *   \param[out] session_handle - Pointer to the Discovery handle which is set by NAVIGATOR.
 *   \param[in] param_bag  -  Parameter bag containing discovery parameters.
 *   \param[in] DiscoveryCB - Pointer to the callback function that is called to notify
 *                               device update status.
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_ASYNC - If succesful and result will be returned asynchronously
 *                           2. NAV_STATUS_NOT_OK - If start discovery failed
 *
 ******************************************************************************/
/*RC:1: Discovery Stop API should use SYNC event post model : IMP*/
NAV_API_STATUS NAV_DISCOVERYMGR_StartDiscovery (NAV_OPERATION_HANDLE *session_handle,
                                                PARAMBAG_PARAMETER_BAG param_bag,
                                                NAV_DeviceDiscoveryCallBackFn discovery_callback)
{/*CQ01461654*/
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG discovery_pbag = PARAMBAG_INVALID_HANDLE;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_StartDiscovery");

    if(NAV_STATUS_OK == NAV_DISCOVERYMGR_CreateSession(session_handle))
    {
        if(PARAMBAG_STATUS_OK == PARAMBAG_API_CopyParamBag(&discovery_pbag, param_bag))
        {
            nav_status = NAV_DISCOVERYMGR_NotifyStartEvent(session_handle, discovery_pbag, discovery_callback);
        }
    }

    if(NAV_STATUS_ASYNC != nav_status)
    {
        NAV_DISCOVERYMGR_DestroySessionByHandle(*session_handle);
        NAV_DISCOVERYMGR_DestroyPBagConfig(discovery_pbag);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "return status 0X%X",nav_status));

    return nav_status;
}


/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_DiscoveryRescan
 *
 ******************************************************************************/
/*!
 *     \brief This is the function used to start the Navigator device discovery Rescan.
 *
 *   \param[in] session_handle - Pointer to the Discovery handle which is set by NAVIGATOR.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_ASYNC - If succesful and result will be returned asynchronously
 *                           2. NAV_STATUS_NOT_OK - If start discovery failed
 *
 ******************************************************************************/
/*RC:1: Discovery Stop API should use SYNC event post model : IMP*/
NAV_API_STATUS NAV_DISCOVERYMGR_DiscoveryRescan (NAV_OPERATION_HANDLE *session_handle)
{
    NAV_API_STATUS nav_status = NAV_STATUS_INVALID_PARAMS;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_DiscoveryRescan");

    if(NAV_TRUE == NAV_DISCOVERYMGR_IsValidSessionHandle(*session_handle))
    {
        nav_status = NAV_DISCOVERYMGR_NotifyRescanEvent(session_handle);
    }
    else
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Invalid session"));
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "return status 0X%X",nav_status));
    return nav_status;
}



/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_StopDiscovery
 *
 ******************************************************************************/
/*!
 *   \brief This is the function used to stop the Navigator device discovery of a given session handle.
 *
 *  \param[in] discovery_session_handle - Handle to the search session to be closed.
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                   1. NAV_STATUS_ASYNC - If succesful and result will be returned asynchronously
 *                   2. NAV_STATUS_NOT_OK - If stop discovery failed.
 *
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_StopDiscovery(NAV_OPERATION_HANDLE session_handle,
                                              NAV_BOOL disc_stop_flag)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    nav_status = NAV_DISCOVERYMGR_StopDiscoveryHandler(session_handle, disc_stop_flag);

    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetObserverSlot
 *
 ******************************************************************************/
/*!
 *   \brief This is the function to get the slot in observer list.
 *
 *  \param[in]  none
 *  \param[out] slot in observer list
 *
 ******************************************************************************/
static NAV_OBSERVER_INFO * NAV_DISCOVERYMGR_GetObserverSlot (void)
{
    NAV_UBYTE l_index = NAV_INVALID_INDEX;
    NAV_OBSERVER_INFO * p_observer_session = NULL;

    NAV_DISCOVERYMGR_SemLock();
    for(l_index = 0; l_index < NAV_MAX_OBSERVERS; l_index++)
    {
        if(NAV_FALSE == g_observer_list[l_index].in_use)
        {
            g_observer_list[l_index].in_use = NAV_TRUE;
            p_observer_session = &(g_observer_list[l_index]);
            break;
        }
    }
    NAV_DISCOVERYMGR_SemUnLock();

    return p_observer_session;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_SetObserver
 *
 ******************************************************************************/
/*!
 *   \brief This is the function used to set the observer for discovery sessions.
 *
 *  \param[in] discovery_session_handle - Handle to the search session to be closed.
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                   1. NAV_STATUS_ASYNC - If succesful and result will be returned asynchronously
 *                   2. NAV_STATUS_NOT_OK - If stop discovery failed.
 *
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_SetObserver(NAV_ObserverCallBackFn ObserverCB,
                                            PARAMBAG_PARAMETER_BAG param_bag )

{
    NAV_OBSERVER_INFO * p_observer_session = NULL;
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    param_bag = param_bag; /*To avoid PC Lint warnings*/

    p_observer_session = NAV_DISCOVERYMGR_GetObserverSlot();
    if(NULL != p_observer_session)
    {
        p_observer_session->observ_cb = ObserverCB;
        status = NAV_STATUS_ASYNC;
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetSessionProperties
 *
 ******************************************************************************/
/*!
 *     \brief This is the function used to get the properties of a given session.
 *
 *     \param[in] session_handle - Handle to the session.
 *     \param[in_out] properties -  properties whose values to be queried
 *     \param[in] num_properties_requested - number of properties requested
 *     \param[in] GetParmeterCB - callback which will be called after GetSessionProperties

 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_ASYNC - If succesful and result will be returned asynchronously
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_GetSessionProperties(NAV_OPERATION_HANDLE  session_handle,
                                                     NAV_SESSION_PROPERTY *properties,
                                                     NAV_USHORT prop_req_count,
                                                     NAV_GetSessionPropertiesCallBackFn GetParmeterCB,
                                                     NAV_USER_COOKIE user_ctx)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_DISC_DEVICE_INFO_HDLR dev_info_hdlr = {0};
    NAV_DISC_PROP_SESSION disc_prop_session = {0};

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_GetSessionProperties");
    status = NAV_DISCOVERYMGR_GetSessionByHandle(session_handle, &(dev_info_hdlr.p_session));
    if(NAV_STATUS_OK == status)
    {
        disc_prop_session.GetParmeterCB = GetParmeterCB;
        disc_prop_session.prop_req_count = prop_req_count;
        disc_prop_session.prop_session_list = properties;
        disc_prop_session.user_ctx = user_ctx;
        disc_prop_session.prop_session = NULL;
        dev_info_hdlr.p_prop_session = &(disc_prop_session);

        status = NAV_DISCOVERYMGR_GetSessionPropertiesHandler(&dev_info_hdlr);
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Recieved Invalide Session Handle:0x%x",
                            session_handle));
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "return status: 0x%x",status));
    return status;
}

 /******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_SetDefaultSessionParams(NAV_DISC_SESSION * p_session)
{
    NAV_UBYTE nav_j = 0;
    if(NULL != p_session)
    {
        p_session->session_id      = NAV_INVALID_HANDLE;
        p_session->tmr_hdl         = NULL;
        p_session->current_state   = NAV_DISC_INVALID_STATE;
        p_session->upnp_instance   = NAV_INVALID_HANDLE;
        p_session->user_ctx        = NAV_INVALID_HANDLE;
        p_session->session_parameters = NAV_INVALID_HANDLE;
        p_session->client_callbacks.discovery_callback = NULL;
        p_session->client_callbacks.getsessionproperties_callback = NULL;
        p_session->monitor_mode = NAV_DMS_MAX;
        for(nav_j=0; nav_j<NAV_MAX_GLOBAL_DEV_LIST_INDEX; nav_j++)
        {
            p_session->global_dev_list_indx[nav_j] = NAV_INVALID_INDEX;
        }
        p_session->observer = FALSE;
        p_session->in_use   = NAV_FALSE;
    }
    return NAV_STATUS_OK;
}


 /*******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_CreateSession
 *
 *******************************************************************************/
/*!
 *  \brief    This is the Navigator task handler function for  creation of the discovery session.
 *
 *  \param[in]     payload_type - defines the event type
 *  \param[in]     payload - contains the payload address.
 *  \param[in_out]     ret_handle location to where the return values are written
 *
 *  \return   none as this is an event handler function.
 *

 *******************************************************************************/
/*RC: Update procedure to fetch Unique handle : low priority */
static NAV_API_STATUS NAV_DISCOVERYMGR_CreateSession (NAV_OPERATION_HANDLE *session_handle)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_DISC_SESSION * p_session = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_CreateSession");

    (*session_handle) = NAV_INVALID_HANDLE;

    p_session = NAV_DISCOVERYMGR_GetFreeSession();
    if(NULL != p_session)
    {
        *session_handle = p_session->session_id;
        nav_status = NAV_STATUS_OK;
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "New Discovery Handle:0x%x",p_session->session_id));
    }
    return nav_status;
}

/*******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_UpdateObserverClients
 *
 *******************************************************************************/
/*!
 *  \brief    This function calls the callbacks registered as g_observer_list for
 *            discovery session.
 *
 *  \param[in]     session_id - discovery session identifier
 *  \param[in]     device_monitored - type of device monitored(Mediashare/MRDVR/BOTH).
 *
 *  \return   none
 *
 *******************************************************************************/
static void NAV_DISCOVERYMGR_UpdateObserverClients(NAV_DISCMGR_SESSION_INSTANCE session_id,
                                                   NAV_DEVICE_MONITORED dev_index,
                                                   NAV_DISC_SESSION_STATUS session_status)
{
    NAV_UBYTE icount = 0;

    for(icount = 0; icount < NAV_MAX_OBSERVERS; icount++)
    {
        if(NAV_TRUE == g_observer_list[icount].in_use)
        {
            (void)g_observer_list[icount].observ_cb(session_id, dev_index, session_status);
        }
    }
}


 /******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
static NAV_BOOL NAV_DISCOVERYMGR_IsDiscoveryContextSupported(NAV_DISC_SESSION  *p_session)
{
    NAV_BOOL ret_status = NAV_FALSE;
    PARAMBAG_BAG_PARAMETER param_devicetype;
    PARAMBAG_API_STATUS  pbag_status = PARAMBAG_STATUS_NOT_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_IsDiscoveryContextSupported");

    param_devicetype.type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
    param_devicetype.data_type = PARAMBAG_PARAM_DATATYPE_INT;

    pbag_status = PARAMBAG_API_GetParameter(p_session->session_parameters, &param_devicetype, 1);
    if((PARAMBAG_STATUS_OK == pbag_status) && (PARAMBAG_PARAMETER_VALID == param_devicetype.validity))
    {
        if((PARAMBAG_ULONG)DLNA_DISCOVER_DMS == param_devicetype.data.int_value)
        {
            ret_status = NAV_TRUE;
        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"PBag contains unsupported Device Functional Mode:%d",
                             param_devicetype.data.int_value));
        }
    }
    return ret_status;
}

 /******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
/*RC: Use NAV_ACTION_DoDeviceTypeSanity() */
static NAV_BOOL NAV_DISCOVERYMGR_IsDiscoveryApplnSupported(NAV_DISC_SESSION  *p_session)
{
    NAV_BOOL ret_val = NAV_FALSE;
    PARAMBAG_BAG_PARAMETER param_devicetype;
    PARAMBAG_API_STATUS  pbag_status = PARAMBAG_STATUS_NOT_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_IsDiscoveryApplnSupported");

    param_devicetype.type = (PARAMBAG_PARAM_TYPE) NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
    param_devicetype.data_type = PARAMBAG_PARAM_DATATYPE_INT;

    pbag_status = PARAMBAG_API_GetParameter(p_session->session_parameters, &param_devicetype, 1);
    if((PARAMBAG_STATUS_OK == pbag_status) && (PARAMBAG_PARAMETER_VALID == param_devicetype.validity))
    {
        if(((PARAMBAG_ULONG)DLNA_DMP == param_devicetype.data.int_value) || ((PARAMBAG_ULONG)DLNA_DMC == param_devicetype.data.int_value))
        {
            ret_val = NAV_TRUE;
        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"PBag contains unsupported DLNA Device Type:%d",
                            param_devicetype.data.int_value));
        }
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to fetch PBag information for DeviceType"));
    }

    return ret_val;
}

 /******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
static NAV_BOOL NAV_DISCOVERYMGR_IsDiscoveryAllowed(NAV_DISC_SESSION  *p_session)
{
    NAV_BOOL ret_val = NAV_FALSE;

    if(NAV_TRUE == NAV_DISCOVERYMGR_IsDiscoveryContextSupported(p_session))
    {
        ret_val = NAV_DISCOVERYMGR_IsDiscoveryApplnSupported(p_session);
    }

    return ret_val;
}

 /******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
static void NAV_DISCOVERYMGR_DummyFunction(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr)
{
    p_opr_hdlr = p_opr_hdlr; /*To avoid PC Lint Warnings*/
    return;
}

 /******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
static void NAV_DISCOVERYMGR_StatusUpdateToAppln(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr)
{
    NAV_DISCOVERYMGR_InvokeCallback(p_opr_hdlr->p_session, 0, NAV_DEV_DISCOVERY_FAILED,
                                    NAV_API_TYPE_DISCOVERY, (NAV_USHORT)p_opr_hdlr->opr_error_code);
}

 /******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
static void NAV_DISCOVERYMGR_StatusUpdateToObservers(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr)
{
    NAV_DISCOVERYMGR_UpdateObserverClients(p_opr_hdlr->p_session->session_id,
                                           p_opr_hdlr->appln_type, NAV_DISC_SESSION_ADDED);
}

 /******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/

static NAV_API_STATUS NAV_DISCOVERYMGR_FetchSessionParam(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    nav_status = NAV_DISCOVERYMGR_GetSessionByHandle(p_opr_hdlr->p_start_payload->discovery_handle,
                                                    &(p_opr_hdlr->p_session));
    return nav_status;
}

 /******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_InitSessionParam(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    nav_status = NAV_DISCOVERYMGR_InitSession(p_opr_hdlr->p_session, p_opr_hdlr->p_start_payload);
    return nav_status;
}

 /******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_CheckOprSupport(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    if(NAV_TRUE == NAV_DISCOVERYMGR_IsDiscoveryAllowed(p_opr_hdlr->p_session))
        nav_status = NAV_STATUS_OK;
    return nav_status;
}



 /******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_RescanFetchSessionParam(NAV_DISCOVERY_RESCAN_OPR_HDLR *p_opr_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    nav_status = NAV_DISCOVERYMGR_GetSessionByHandle(p_opr_hdlr->p_start_payload->discovery_handle,
                                                    &(p_opr_hdlr->p_session));
    return nav_status;
}


 /******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_RescanCheckOprSupport(NAV_DISCOVERY_RESCAN_OPR_HDLR *p_opr_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    if(NAV_TRUE == NAV_DISCOVERYMGR_IsDiscoveryAllowed(p_opr_hdlr->p_session))
        nav_status = NAV_STATUS_OK;
    return nav_status;
}

static NAV_UBYTE NAV_DISCOVERYMGR_GetStatusUpdIndex(NAV_API_STATUS nav_status)
{
    NAV_UBYTE ret_val = (NAV_UBYTE)NAV_INDEX_2;
    switch(nav_status)
    {
        case NAV_STATUS_OK:
            ret_val = (NAV_UBYTE)NAV_INDEX_0;
            break;

        case NAV_STATUS_ASYNC:
            ret_val = (NAV_UBYTE)NAV_INDEX_1;
            break;

        default:
            ret_val = (NAV_UBYTE)NAV_INDEX_2;
    }
    return ret_val;
}

/******************************************************************************
 *  Function Name : NAV_DISCOVERYMGR_DestroyPBagConfig
 ******************************************************************************/
/*!
 *  \brief
 *
 ******************************************************************************/
static void NAV_DISCOVERYMGR_DestroyDiscoverySessionParam(NAV_DISC_SESSION  *p_session)
{
    if(NULL != p_session)
    {
        if(PARAMBAG_INVALID_HANDLE != p_session->session_parameters)
        {
            (void)PARAMBAG_API_ParameterBagDestroy(p_session->session_parameters);
        }
    }
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_StartDiscoveryHandler
 *
 ******************************************************************************/
/*!
 *     \brief This is the generic handler function handler function used to start the device discovery.
 *              This invokes the respective start discovery handlers based on the paramtype.
 *
 *  \param[in]     payload_type - defines the event type
 *  \param[in]     payload - contains the payload address.
 *  \param[in_out]     ret_handle location to where the return values are written
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_StartDiscoveryHandler(NAV_INT_PAYLOAD_TYPE payload_type,
                                                      void* pHandler_param, void *ret_handle)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_DISCOVERY_OPR_HDLR opr_hdlr = {0};
    NAV_UBYTE l_index = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_StartDiscoveryHandler");
    payload_type = payload_type; /*To avoid PC Lint warnings*/
    ret_handle = ret_handle;     /*To avoid PC Lint warnings*/

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "[NAV_DISCOVERYMGR_StartDiscoveryHandler][Navigator][Request]Start: %ld",
                        NAV_COMMON_GetRTCTics()));

    opr_hdlr.p_start_payload = (NAV_DISCOVERY_START_PL *)pHandler_param;

    while((NAV_FP_StartDiscoveryHdlr[l_index] != NULL) && (NAV_STATUS_OK == nav_status))
    {
        nav_status = NAV_FP_StartDiscoveryHdlr[l_index](&opr_hdlr);

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "status is %d and index is %d",nav_status, l_index));

        l_index++;
    }

    l_index = NAV_DISCOVERYMGR_GetStatusUpdIndex(nav_status);
    NAV_FP_UpdateDiscoveryOprStatus[l_index](&opr_hdlr);

    NAV_COMMON_DestroyEventHdlrPayload(pHandler_param);

    if((NAV_STATUS_ASYNC != nav_status) && (NAV_STATUS_OK != nav_status))
    {/*CQ01461654*/
        NAV_DISCOVERYMGR_DestroyDiscoverySessionParam(opr_hdlr.p_session);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "return status = %d",nav_status));

    return nav_status;
}


 /******************************************************************************
  *
  *  Function Name : NAV_DISCOVERYMGR_RescanDiscoveryHandler
  *
  ******************************************************************************/
 /*!
  *     \brief This is the generic handler function handler function used to start the device discovery.
  *              This invokes the respective start discovery handlers based on the paramtype.
  *
  *  \param[in]     payload_type - defines the event type
  *  \param[in]     payload - contains the payload address.
  *  \param[in_out]     ret_handle location to where the return values are written
  *
  *      \return  Returns the status of the request as NAV_API_STATUS.
  *                  Possible values are
  *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
  *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
  *                               Navigator are not destroyed
  ******************************************************************************/
 NAV_API_STATUS NAV_DISCOVERYMGR_RescanDiscoveryHandler(NAV_INT_PAYLOAD_TYPE payload_type,
                                                       void* pHandler_param, void *ret_handle)
 {
     NAV_API_STATUS nav_status = NAV_STATUS_OK;
     NAV_DISCOVERY_RESCAN_OPR_HDLR opr_hdlr = {0};
     NAV_UBYTE l_index = 0;

     NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_RescanDiscoveryHandler");
     payload_type = payload_type; /*To avoid PC Lint warnings*/
     ret_handle = ret_handle;     /*To avoid PC Lint warnings*/

     NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                         "[NAV_DISCOVERYMGR_RescanDiscoveryHandler][Navigator][Request]Rescan: %ld",
                         NAV_COMMON_GetRTCTics()));

     opr_hdlr.p_start_payload = (NAV_DISCOVERY_RESCAN_PL *)pHandler_param;
     while((NAV_FP_RescanDiscoveryHandler[l_index] != NULL) && (NAV_STATUS_OK == nav_status))
     {
         nav_status = NAV_FP_RescanDiscoveryHandler[l_index](&opr_hdlr);
         NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "status is %d and index is %d",nav_status, l_index));
         l_index++;
     }

     NAV_COMMON_DestroyEventHdlrPayload(pHandler_param);
     NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "return status = %d",nav_status));

     return nav_status;
 }

 /******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_ResetDeviceList(NAV_STOP_DISCOVERY_HDLR* p_stop_session)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_ResetDeviceList");

    if (p_stop_session->observer_flag)
    {
        nav_status = NAV_DISCOVERYMGR_ClearGlobalDevList(p_stop_session->p_session->global_dev_list_indx[NAV_DFLT_DEV_LIST_INDEX]);
        if(NAV_STATUS_OK != nav_status)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "NAV_DISCOVERYMGR_ClearGlobalDevList failed"));
        }
    }
    nav_status = NAV_DISCOVERYMGR_DecrementGlobalDevListInstanceReferenceCount(p_stop_session->p_session->global_dev_list_indx[NAV_DFLT_DEV_LIST_INDEX]);

    return nav_status;
}

 /******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_UnInitWrapperSession(NAV_STOP_DISCOVERY_HDLR* p_stop_session)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_UnInitWrapperSession");

    nav_status = NAV_DISCOVERYMGR_UnInitUpnpWrapper(p_stop_session);
    if(NAV_STATUS_OK != nav_status)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "NAV_DISCOVERYMGR_UnInitUpnpWrapper() failed"));
    }

    return nav_status;
}

 /******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_UpdateClntObserver(NAV_STOP_DISCOVERY_HDLR* p_stop_session)
{
    if(p_stop_session->observer_flag)
    {
        NAV_DISCOVERYMGR_UpdateObserverClients(p_stop_session->p_session->session_id,
                                    p_stop_session->device_monitored, NAV_DISC_SESSION_REMOVED);
    }
    return NAV_STATUS_OK;
}

 /******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_UnInitSessionParams(NAV_STOP_DISCOVERY_HDLR* p_stop_session)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    NAV_DISCOVERYMGR_SemLock();
    nav_status = NAV_DISCOVERYMGR_SetDefaultSessionParams(p_stop_session->p_session);
    NAV_DISCOVERYMGR_SemUnLock();

    return nav_status;
}

 /******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_DestroyControlPoint
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_DestroyControlPoint(NAV_DEVICE_MONITORED monitor_mode)
{/*CQ1461654*/
    NAV_OPERATION_HANDLE cp_handle = NAV_INVALID_HANDLE;
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_DestroyControlPoint");

    cp_handle = NAV_DISCOVERYMGR_GetControlPointHandle(monitor_mode);
    if(NAV_INVALID_HANDLE != cp_handle)
    {
        if(NAV_EC_SUCCESS != NAV_WRAPPER_DestroyControlPoint(cp_handle))
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"NAV_WRAPPER_DestroyControlPoint() failed"));
        }
        NAV_DISCOVERYMGR_SetControlPointHandle(NAV_INVALID_HANDLE, monitor_mode);
    }
    else
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Control Point is already Destroyed..."));
    }
    return NAV_STATUS_OK;
}

 /******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_DeInitControlPoint
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
void NAV_DISCOVERYMGR_DeInitControlPoint(NAV_OPERATION_HANDLE cp_handle, NAV_DEVICE_MONITORED monitor_mode)
{/*CQ1461654*/
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_DeInitControlPoint");

    if(NAV_EC_SUCCESS == NAV_WRAPPER_DisbleControlPoint(cp_handle))
    {
        (void)NAV_DISCOVERYMGR_DestroyControlPoint(monitor_mode);
    }
    else
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Failed to Disable Control Point at Navigtor"));
    }
}

 /******************************************************************************
 *
 *
 *  Function Name : NAV_DISCOVERYMGR_UnInitControlPointSettings
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_UnInitControlPointSettings(NAV_STOP_DISCOVERY_HDLR* p_stop_session)
{/*CQ1461654*/
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    /*Destroy control point only if you actually initiated the discovery*/
    if(p_stop_session->observer_flag)
    {
        nav_status = NAV_DISCOVERYMGR_DestroyControlPointByMonitorMode(p_stop_session->device_monitored);
    }
    else
    {
        nav_status = NAV_STATUS_OK;
    }

    return nav_status;
}


/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_StopDiscoveryHandler
 *
 ******************************************************************************/
/*!
 *     \brief This is the handler function used to stop the Navigator device discovery.
 *
 *  \param[in]     payload_type - defines the event type
 *  \param[in]     payload - contains the payload address.
 *  \param[in_out]     ret_handle location to where the return values are written
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_StopDiscoveryHandler(NAV_OPERATION_HANDLE session_handle,
                                                            NAV_BOOL disc_stop_flag )
{
    NAV_UBYTE l_index = 0;
    NAV_API_STATUS status = NAV_STATUS_OK;
    NAV_STOP_DISCOVERY_HDLR stop_disc_hdlr;
    NAV_DISC_SESSION  * p_session = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_StopDiscoveryHandler");

    status = NAV_DISCOVERYMGR_GetSessionByHandle(session_handle, &p_session);
    /*Destroy the actuall session if you actually initiated the discovery and you are not the observer*/

    if( status != NAV_STATUS_OK)
    {
        status = NAV_STATUS_INVALID_PARAMS;
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
            "Failed to Get Discovery Session Info from Handle[0x%x]",session_handle));
        return status;
    }

    if (p_session->observer == TRUE)
    {
        /* Observer closing the session , no need not destory the actual session*/
        disc_stop_flag = FALSE;
    }

    if(NAV_STATUS_OK == status)
    {
        stop_disc_hdlr.p_session = p_session;
        stop_disc_hdlr.observer_flag = disc_stop_flag;
        stop_disc_hdlr.device_monitored = NAV_DISCOVERYMGR_GetDevFilters(p_session->session_parameters);

        while((NAV_FP_StopDiscoveryOpr[l_index] != NULL) && (NAV_STATUS_OK == status))
        {
            status = NAV_FP_StopDiscoveryOpr[l_index](&stop_disc_hdlr);
            l_index++;
        }
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "return status = 0X%X",status));
    return status;
}



 /******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
static NAV_UBYTE NAV_DISCOVERYMGR_GetDeviceInfoIndex(NAV_SESSION_PROPERTY_TYPE prop_type)
{
    NAV_UBYTE l_index = 0;
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_GetDeviceInfoIndex");

    switch(prop_type)
    {
        case NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST:
            l_index = (NAV_UBYTE)DEV_INFO_INDEX_0;
            break;
        case NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING:
            l_index = (NAV_UBYTE)DEV_INFO_INDEX_1;
            break;
        case NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST:
            l_index = (NAV_UBYTE)DEV_INFO_INDEX_2;
            break;
        case NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_COUNT:
            l_index = (NAV_UBYTE)DEV_INFO_INDEX_3;
            break;
        case NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST_SYNC:
            l_index = (NAV_UBYTE)DEV_INFO_INDEX_4;/*CQ01482617*/
            break;
        default:
            l_index = (NAV_UBYTE)NAV_INVALID_INDEX;
    }
    NAV_LOG_WARNING((NAV_TRACE_INFO_LOW_REPORT,"Returning Index Value:%d", l_index));
    return l_index;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetDeviceList
 *
 ******************************************************************************/
/*!
 *     \brief This function is used to get the device information on request.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_GetDeviceList(NAV_DISC_DEVICE_INFO_HDLR * p_dev_hdlr)
{
    NAV_USHORT os_status;
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_INT_PAYLOAD msg_payload;
    NAV_DISCOVERY_GETSESSIONPROPERTIES_PL *payload = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_GetDeviceList");
    memset(&msg_payload, 0, sizeof(NAV_INT_PAYLOAD));

    payload = NAV_PORT_malloc(sizeof(NAV_DISCOVERY_GETSESSIONPROPERTIES_PL));
    if(NULL != payload )
    {
        payload->getsessionprop_callback  = p_dev_hdlr->p_prop_session->GetParmeterCB;
        payload->num_properties_requested = p_dev_hdlr->p_prop_session->prop_req_count;
        payload->properties               = p_dev_hdlr->p_prop_session->prop_session;
        payload->session_handle           = p_dev_hdlr->p_session;
        payload->user_ctx                 = p_dev_hdlr->p_prop_session->user_ctx;

        /*Async post to Navigator task for device discovery*/
        msg_payload.type = NAV_INT_PAYLOAD_TYPE_GET_SESSION_PROPERTIES;
        msg_payload.pHandler_param =(void *)payload;
        msg_payload.handler        =(NAV_INT_EventHandler)NAV_DISCOVERYMGR_GetDeviceListHandler;
        p_dev_hdlr->p_prop_session->prop_session->status = NAV_QUERY_STATUS_ASYNC;

        os_status = OSQEasyPost(&msg_payload, sizeof(NAV_INT_PAYLOAD), NAV_EV_QUEUE,
                                OSGetTaskID(), NAV_TASK_ID, NAV_EV_NEW_WORK);
        if (OS_NO_ERR != os_status)
        {
            NAV_PORT_free(payload);
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"OSQEasyPost failed with status X%X",status));
        }
        else
        {
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "Successfully posted event NAV_INT_PAYLOAD_TYPE_GET_SESSION_PROPERTIES"));
            status = NAV_STATUS_ASYNC;
        }
    }
    return status;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetSessionPropertiesHandler
 *
 ******************************************************************************/
/*!
 *     \brief This is the handler function used to get the properties of a session.
 *
 *   \param[in]     payload_type - defines the event type
 *   \param[in]     payload - contains the payload address.
 *   \param[in_out]     ret_handle location to where the return values are written

 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 *
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_GetSessionPropertiesHandler(NAV_DISC_DEVICE_INFO_HDLR * p_dev_hdlr)
{
    NAV_UBYTE l_index = NAV_INVALID_INDEX;
    NAV_USHORT nav_i = 0;
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_GetSessionPropertiesHandler");

    for(nav_i=0; (nav_i < p_dev_hdlr->p_prop_session->prop_req_count) &&
                 ((NAV_STATUS_OK == nav_status) || (NAV_STATUS_ASYNC == nav_status)); nav_i++)
    {
        l_index = NAV_DISCOVERYMGR_GetDeviceInfoIndex(p_dev_hdlr->p_prop_session->prop_session_list[nav_i].type);
        if(NAV_INVALID_INDEX != l_index)
        {
            p_dev_hdlr->p_prop_session->prop_session = &(p_dev_hdlr->p_prop_session->prop_session_list[nav_i]);
            nav_status = NAV_FP_GetDeviceInfoHdlr[l_index](p_dev_hdlr);
        }
        else
        {
            nav_status = NAV_STATUS_INVALID_PARAMS;
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Received Unsupported Property SessionType:%d",
                    p_dev_hdlr->p_prop_session->prop_session_list[nav_i].type));
        }
    }

    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_InitSession
 *
 ******************************************************************************/
/*!
 *     \brief This function initialises the session (id given as input)with the parameter values
 *              assigned to it by the
 *              caller/app.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If all the device filters are matching
 *                           2. NAV_STATUS_NOT_OK - If there is a mismatch in device filter.
 ******************************************************************************/

static NAV_API_STATUS NAV_DISCOVERYMGR_InitSession(NAV_DISC_SESSION  *p_session,NAV_DISCOVERY_START_PL *startParam)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_USHORT l_index = 0;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_InitSession");
/*
    RC: TODO :- fetch all the values from parambag and put in discovery session.
*/
    do
    {
        p_session->client_callbacks.discovery_callback = startParam->discovery_callback;
        p_session->client_callbacks.getsessionproperties_callback = NULL;
        p_session->session_parameters = startParam->param_bag; /*CQ01461654*/
        p_session->monitor_mode = NAV_DMS_MAX;
        if (NAV_INVALID_INDEX == (l_index = NAV_DISCOVERYMGR_GetFreeSlotInDeviceList()))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"No free slot in global device list"));
            break;
        }
        p_session->global_dev_list_indx[NAV_DFLT_DEV_LIST_INDEX] = l_index;

        status = NAV_STATUS_OK;
    }while(loop_cond);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"return status = 0X%X",status));

    return status;
}

/******************************************************************************
*
*  Function Name : NAV_DISCOVERYMGR_GetStartAuthenticationHandler
*
******************************************************************************/
/*!
*  \brief   This function is used to get the start authentiation handler
*              depending upon the device type.
*  \return  Returns the status of the request as NAV_API_STATUS.
*           Possible values are
*            1. NAV_STATUS_OK - If succesful
*            2. NAV_STATUS_NOT_OK - else
******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_GetStartAuthenticationHandler(NAV_IN NAV_DEVICE  *p_device,
                     NAV_IN_OUT DiscStartAuthenticationHdlr* p_start_auth_hdlr)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_SERVER_TYPE server_type;
    NAV_AUTHENTICATION_TYPE auth_type = NAV_AUTHENTICATION_TYPE_NONE;

    server_type = NAV_COMMON_GetServerTypeFromManufacturer(p_device->device.manufacturer_name);

    if(server_type < NAV_SERVER_TYPE_MAX)
    {
       auth_type = NAV_COMMON_GetAuthenticationSettingForDevice(server_type);
       if (auth_type >= NAV_AUTHENTICATION_TYPE_NONE && auth_type < NAV_AUTHENTICATION_TYPE_MAX)
       {
          *p_start_auth_hdlr = NAV_FP_DiscStartAuthenticationHdlr[auth_type];
          status = NAV_STATUS_OK;
       }
    }

    return status;
}

/******************************************************************************
*
*  Function Name : NAV_DISCOVERYMGR_GetStopAuthenticationHandler
*
******************************************************************************/
/*!
*  \brief   This function is used to get the stop authentiation handler
*           depending upon the device type.
*  \return  Returns the status of the request as NAV_API_STATUS.
*           Possible values are
*            1. NAV_STATUS_OK - If succesful
*            2. NAV_STATUS_NOT_OK - else
******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_GetStopAuthenticationHandler(
                                             NAV_IN NAV_DEVICE  *p_device,
                                             NAV_IN_OUT DiscStopAuthenticationHdlr* p_stop_auth_hdlr)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_SERVER_TYPE server_type;
    NAV_AUTHENTICATION_TYPE auth_type = NAV_AUTHENTICATION_TYPE_NONE;

    server_type = NAV_COMMON_GetServerTypeFromManufacturer(p_device->device.manufacturer_name);

    if(server_type < NAV_SERVER_TYPE_MAX)
    {
        auth_type = NAV_COMMON_GetAuthenticationSettingForDevice(server_type);

        if (auth_type >= NAV_AUTHENTICATION_TYPE_NONE && auth_type < NAV_AUTHENTICATION_TYPE_MAX)
        {
            *p_stop_auth_hdlr = NAV_FP_DiscStopAuthenticationHdlr[auth_type];
            status = NAV_STATUS_OK;
        }
    }

    return status;
}

/******************************************************************************
*
*  Function Name: NAV_DISCOVERYMGR_StartSAC4Authentication
*
******************************************************************************/
/*!
*  \brief Used to start the SAC4 authentication for a device.
*
*  \return Returns the status of the request as NAV_API_STATUS.
*           Possible values are
*            1. NAV_STATUS_OK - If succesful
*            2. NAV_STATUS_NOT_OK - else
******************************************************************************/
 NAV_API_STATUS NAV_DISCOVERYMGR_StartSAC4Authentication(NAV_UBYTE *p_ip_address,
                                                         NAV_USHORT port_num,
                                                         NAV_UBYTE *p_udn,
                                                         NAV_ULONG cookie)
 {
     NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

     NAV_LOG_DECLARE_FUNCTION(("NAV_DISCOVERYMGR_StartSAC4Authentication"));

     if (NAV_CA_STATUS_OK != NAV_CA_StartAuthentication(p_ip_address,
                                    port_num, p_udn, NAV_AUTHMGR_SAC4AuthCb))
     {
         nav_status = NAV_DISCOVERYMGR_HandleStartSac4Authenticationfailure(p_udn);
     }
     else
     {
         nav_status = NAV_STATUS_OK;
     }

     NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "status is [%d]", nav_status));

     return nav_status;
 }

/******************************************************************************
*
*  Function Name: NAV_DISCOVERYMGR_HandleStartSac4Authenticationfailure
*
******************************************************************************/
/*!
*  \brief Used to hanlde the start SAC4 authentication failure scenario.
*
*  \return Returns the status of the request as NAV_API_STATUS.
*           Possible values are
*            1. NAV_STATUS_OK - If succesful
*            2. NAV_STATUS_NOT_OK - else
******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_HandleStartSac4Authenticationfailure(NAV_UBYTE *p_udn)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION(("NAV_DISCOVERYMGR_HandleStartSac4Authenticationfailure"));

    if (NAV_CA_STATUS_OK == NAV_AUTHMGR_SAC4AuthCb(NAV_AUTHENTICATION_FAILED, p_udn))
    {
        nav_status = NAV_STATUS_OK;
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "status is [%d]", nav_status));

    return nav_status;
}

/******************************************************************************
*
*  Function Name: NAV_DISCOVERYMGR_StopSAC4Authentication
*
******************************************************************************/
/*!
*  \brief Used to stop the SAC4 authentication session for a device.
*
*  \return Returns the status of the request as NAV_API_STATUS.
*           Possible values are
*            1. NAV_STATUS_OK - If succesful
*            2. NAV_STATUS_NOT_OK - else
******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_StopSAC4Authentication(NAV_UBYTE *p_udn)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION(("NAV_DISCOVERYMGR_StopSAC4Authentication"));

    if (NAV_CA_STATUS_OK == NAV_CA_StopAuthentication(p_udn))
    {
        nav_status = NAV_STATUS_OK;
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"udn[%s], status[%d]", p_udn, nav_status));

    return nav_status;
}

/******************************************************************************
*
*  Function Name: NAV_DISCOVERYMGR_StartDummyAuthentication
*
******************************************************************************/
/*!
*  \brief Used to start the dummy authentication for a device.
*
*  \return Returns the status of the request as NAV_API_STATUS.
*           Possible values are
*            1. NAV_STATUS_OK - If succesful
*            2. NAV_STATUS_NOT_OK - else
******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_StartDummyAuthentication(NAV_UBYTE *p_ip_address,
                       NAV_USHORT port_num, NAV_UBYTE *p_udn, NAV_ULONG cookie)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_StartDummyAuthentication");

    if (NAV_DUMMY_CA_STATUS_OK == NAV_DUMMY_CA_StartDummyAuthentication(p_ip_address,
                                        port_num, p_udn, cookie, NAV_AUTHMGR_DummyAuthCb))
    {
        nav_status = NAV_STATUS_OK;
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "status is [%d]", nav_status));

    return nav_status;
}

/******************************************************************************
*
*  Function Name: NAV_DISCOVERYMGR_StopDummyAuthentication
*
******************************************************************************/
/*!
*  \brief Used to stop the dummy authentication for a device.
*
*  \return Returns the status of the request as NAV_API_STATUS.
*           Possible values are
*            1. NAV_STATUS_OK - If succesful
*            2. NAV_STATUS_NOT_OK - else
******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_StopDummyAuthentication(NAV_UBYTE *p_udn)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION(("NAV_DISCOVERYMGR_StopDummyAuthentication"));

    if (NAV_DUMMY_CA_STATUS_OK == NAV_DUMMY_CA_StopDummyAuthentication(p_udn))
    {
        nav_status = NAV_STATUS_OK;
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "udn[%s], status[%d]", p_udn, nav_status));

    return nav_status;
}

/******************************************************************************
*
*  Function Name: NAV_AUTHMGR_DummyAuthCb
*
******************************************************************************/
/*!
*  \brief This is the callback function for the dummy authentication process.
*
*  \return Returns the status of the request as NAV_API_STATUS.
*           Possible values are
*            1. NAV_DUMMY_CA_STATUS_OK - If succesful
*            2. NAV_DUMMY_CA_STATUS_NOT_OK - else
******************************************************************************/
NAV_DUMMY_CA_STATUS NAV_AUTHMGR_DummyAuthCb(NAV_AUTHENTICATION_STATUS auth_status, NAV_UBYTE *p_udn, NAV_ULONG cookie)
{
    NAV_DUMMY_CA_STATUS nav_status = NAV_DUMMY_CA_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_AUTHMGR_DummyAuthCb");

    if (NAV_DISCOVERYMGR_HandleDummyDeviceAuthCallback(p_udn, auth_status, cookie) == NAV_STATUS_OK)
    {
        nav_status = NAV_DUMMY_CA_STATUS_OK;
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "auth_status[%d], status is [%d]", auth_status, nav_status));

    return nav_status;
}

/******************************************************************************
*
*  Function Name: NAV_AUTHMGR_SAC4AuthCb
*
******************************************************************************/
/*!
*  \brief This is the callback function for the SAC4 authentication process.
*
*  \return Returns the status of the request as NAV_API_STATUS.
*           Possible values are
*            1. NAV_CA_STATUS_OK - If succesful
*            2. NAV_CA_STATUS_OK - else
******************************************************************************/
NAV_CA_STATUS NAV_AUTHMGR_SAC4AuthCb(NAV_AUTHENTICATION_STATUS auth_status, NAV_UBYTE *p_udn)
{
    NAV_CA_STATUS nav_status = NAV_CA_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_AUTHMGR_SAC4AuthCb");

    if (NAV_DISCOVERYMGR_HandleDeviceAuthCallback(p_udn, auth_status) == NAV_STATUS_OK)
    {
        nav_status = NAV_CA_STATUS_OK;
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "status is [%d]", nav_status));

    return nav_status;
}

/******************************************************************************
*
*  Function Name: NAV_DISCOVERYMGR_HandleDeviceAuthCallback
*
******************************************************************************/
/*!
*  \brief This is handles sac4 authentication callback.
*  \return Returns the status of the request as NAV_API_STATUS.
*           Possible values are
*            1. NAV_CA_STATUS_OK - If succesful
*            2. NAV_CA_STATUS_OK - else
******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_HandleDeviceAuthCallback(NAV_UBYTE *p_udn,
                            NAV_AUTHENTICATION_STATUS auth_status)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_USHORT dev_list_index = 0;
    NAV_DEVICE* p_device = NULL;
    NAV_BOOL loop_count = NAV_FALSE;
    NAV_DEVICE_NOTIFY_TYPE notify_type = NAV_DEV_ADDED_COMPATIBLE;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_HandleDeviceAuthCallback");

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"auth_status[%d] p_udn[%s]",
                          auth_status, p_udn));
    do
    {
        p_device = NAV_DeviceList_GetDeviceInfoAndListIndex(&dev_list_index, p_udn);
        if (p_device == NULL)
        {
            if (auth_status != NAV_AUTHENTICATION_DUMMY)
            {
                /* Need to remove the device from upnp ca list also as device
                   is no longer available in device list */
                NAV_CA_StopAuthentication(p_udn);
            }

            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                 "ERROR: p_device is NULL"));
            break;
        }

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
             "dev number[%ld], friendly_name:[%s]", p_device->device_number, p_device->device.friendly_name));

        if (p_device->ready_to_use == NAV_FALSE)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "ERROR: Device is not ready"));
            break;
        }

        /* Identifying the type of notification that need to be send to
           application like device update or deviced added, etc */
        notify_type = NAV_DISCOVERYMGR_GetNotifyTypeFromNavAuthStatus(p_device->auth_status);

        /* Updating the device authentication status in device info */
        NAV_DISCOVERYMGR_SetDeviceAuthenticationStatus(p_device, auth_status);

        NAV_DISCOVERYMGR_InvokeDiscoveryCallback(p_device, dev_list_index, notify_type);

        nav_status = NAV_STATUS_OK;
    } while(loop_count);
    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"status:%d", nav_status));
    return nav_status;
}
/******************************************************************************
*
*  Function Name: NAV_DISCOVERYMGR_HandleDummyDeviceAuthCallback
*
******************************************************************************/
/*!
*  \brief This is handles both the dummy authentication callback.
*
*  \return Returns the status of the request as NAV_API_STATUS.
*           Possible values are
*            1. NAV_CA_STATUS_OK - If succesful
*            2. NAV_CA_STATUS_OK - else
******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_HandleDummyDeviceAuthCallback(NAV_UBYTE *p_udn,
                                                                     NAV_AUTHENTICATION_STATUS auth_status,
                                                                     NAV_ULONG cookie)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_DEVICE* p_device = NULL;
    NAV_BOOL loop_count = NAV_FALSE;
    NAV_DEVICE_NOTIFY_TYPE notify_type = NAV_DEV_ADDED_COMPATIBLE;
    NAV_DISC_SESSION *session_handle = NULL;
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_HandleDeviceAuthCallback");
    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"auth_status[%d] p_udn[%s] cookie[%x]",
                         auth_status, p_udn, cookie));
    do
    {
        status = NAV_DISCOVERYMGR_GetSessionByHandle(cookie, &session_handle);
        if (NAV_STATUS_OK!= status)
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL, "Invalid session handle passed"));
            break;
        }
        p_device = NAV_DeviceList_GetDeviceInfoByListIndex(session_handle->global_dev_list_indx[0], p_udn);

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                             "dev number[%ld], friendly_name:[%s]",
                             p_device->device_number, p_device->device.friendly_name));
        if (p_device->ready_to_use == NAV_FALSE)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "ERROR: Device is not ready"));
            break;
        }
        notify_type = NAV_DISCOVERYMGR_GetNotifyTypeFromNavAuthStatus(p_device->auth_status);
        NAV_DISCOVERYMGR_SetDeviceAuthenticationStatus(p_device, auth_status);
        NAV_DISCOVERYMGR_InvokeDiscoveryCallback(p_device, session_handle->global_dev_list_indx[0], notify_type);
        nav_status = NAV_STATUS_OK;
    } while(loop_count);

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"status:%d", nav_status));

    return nav_status;
}

/******************************************************************************
*
*  Function Name: NAV_DISCOVERYMGR_SetDeviceAuthenticationStatus
*
******************************************************************************/
/*!
*  \brief This function idenitfies the device authentication callback and
*         update the same in device info.
*
*  \return void
*
******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_SetDeviceAuthenticationStatus(NAV_DEVICE* p_device,
                                                NAV_AUTHENTICATION_STATUS auth_status)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    NAV_DEVICE_AUTH_STATUS dev_auth_status = NAV_DEVICE_AUTH_STATUS_UNKNOWN_ERROR;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_SetDeviceAuthenticationStatus");

    dev_auth_status = NAV_DISCOVERYMGR_GetDeviceAuthStatusFromNavAuthStatus(auth_status);

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
         "dev number[%ld], dev_auth_status[%ld]",
          p_device->device_number, dev_auth_status));

    nav_status = NAV_DeviceList_UpdateDeviceAuthStatus(dev_auth_status, p_device);

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"status:%d", nav_status));

    return nav_status;
}

/******************************************************************************
*
*  Function Name: NAV_DISCOVERYMGR_InvokeDiscoveryCallback
*
******************************************************************************/
/*!
*  \brief This function identifies the notify type and informs the client about
*         the device status.
*
*  \return Returns the status of the request as NAV_API_STATUS.
*           Possible values are
*            1. NAV_STATUS_OK - If succesful
*            2. NAV_STATUS_NOT_OK - else
******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_InvokeDiscoveryCallback(
                            NAV_DEVICE* p_device, NAV_USHORT dev_list_index,
                            NAV_DEVICE_NOTIFY_TYPE notify_type)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_DISC_SESSION *p_disc_session = NULL;
    NAV_BOOL loop_count = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_InvokeDiscoveryCallback");

    NAV_DISCOVERYMGR_GetSessionByDeviceListIdx(dev_list_index, &p_disc_session);

    do
    {
        if (p_disc_session == NULL)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                 "ERROR: p_device or p_disc_session is NULL"));
            break;
        }

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
             "session_id[0x%x] notify_type[%d]",
             p_disc_session->session_id, notify_type));

        NAV_DISCOVERYMGR_InvokeCallback(p_disc_session,
                               p_device->device_number,
                               notify_type,
                               NAV_API_TYPE_DISCOVERY,
                               NAV_EC_SUCCESS);

        nav_status = NAV_STATUS_OK;
    } while(loop_count);

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"status:%d", nav_status));

    return nav_status;
}

/******************************************************************************
*
*  Function Name: NAV_DISCOVERYMGR_GetDeviceAuthStatusFromNavAuthStatus
*
******************************************************************************/
/*!
*  \brief maps NAV_AUTHENTICATION_STATUS to NAV_DEVICE_AUTH_STATUS.
*
*  \return Returns NAV_DEVICE_AUTH_STATUS
*
******************************************************************************/
static NAV_DEVICE_AUTH_STATUS NAV_DISCOVERYMGR_GetDeviceAuthStatusFromNavAuthStatus(
                                                NAV_AUTHENTICATION_STATUS auth_status)
{
    NAV_DEVICE_AUTH_STATUS dev_auth_status = NAV_DEVICE_AUTH_STATUS_UNKNOWN_ERROR;

    switch (auth_status)
    {
        case NAV_AUTHENTICATION_SUCCESS:
            dev_auth_status = NAV_DEVICE_AUTH_STATUS_AUTHORISED;
            break;

        case NAV_AUTHENTICATION_DUMMY:
            dev_auth_status = NAV_DEVICE_AUTH_STATUS_NOT_REQUIRED;
            break;

        case NAV_AUTHENTICATION_ERROR:
            dev_auth_status = NAV_DEVICE_AUTH_STATUS_ERROR;
            break;

        case NAV_AUTHENTICATION_USER_CREDENTIALS_ERROR:
            dev_auth_status = NAV_DEVICE_AUTH_STATUS_USER_CREDENTIALS_ERROR;
            break;

        case NAV_AUTHENTICATION_COMMUNICATION_ERROR:
            dev_auth_status = NAV_DEVICE_AUTH_STATUS_COMMUNICATION_ERROR;
            break;

        case NAV_AUTHENTICATION_INVALID_CREDENTIALS_ERROR:
            dev_auth_status = NAV_DEVICE_AUTH_STATUS_INVALID_CREDENTIALS_ERROR;
            break;

        case NAV_AUTHENTICATION_SEC_DEVICE_ERROR:
            dev_auth_status = NAV_DEVICE_AUTH_STATUS_SEC_DEVICE_ERROR;
            break;

        case NAV_AUTHENTICATION_DEVICE_PROBLEM_ERROR:
            dev_auth_status = NAV_DEVICE_AUTH_STATUS_DEVICE_PROBLEM_ERROR;
            break;

        case NAV_AUTHENTICATION_NUM_OF_DEVICES_EXCEED_ERROR:
            dev_auth_status = NAV_DEVICE_AUTH_STATUS_NUM_OF_DEVICES_EXCEED_ERROR;
            break;

        case NAV_AUTHENTICATION_SECURITY_ERROR:
            dev_auth_status = NAV_DEVICE_AUTH_STATUS_SECURITY_ERROR;
            break;

        case NAV_AUTHENTICATION_TIMEOUT_ERROR:
            dev_auth_status = NAV_DEVICE_AUTH_STATUS_TIMEOUT_ERROR;
            break;

        case NAV_AUTHENTICATION_SERVER_ERROR:
            dev_auth_status = NAV_DEVICE_AUTH_STATUS_SERVER_ERROR;
            break;

        case NAV_AUTHENTICATION_OUT_OF_RESOURCE:
            dev_auth_status = NAV_DEVICE_AUTH_STATUS_OUT_OF_RESOURCE;
            break;

        case NAV_AUTHENTICATION_SERVER_BUSY:
            dev_auth_status = NAV_DEVICE_AUTH_STATUS_SERVER_BUSY;
            break;

        case NAV_AUTHENTICATION_UNKNOWN_ERROR:
        default:
            dev_auth_status = NAV_DEVICE_AUTH_STATUS_UNKNOWN_ERROR;
            break;
    }

    return dev_auth_status;
}

/******************************************************************************
*
*  Function Name: NAV_DISCOVERYMGR_GetNotifyTypeFromNavAuthStatus
*
******************************************************************************/
/*!
*  \brief Identifies the notify type from the authentication status of the device.
*
*  \return NAV_DEVICE_AUTH_STATUS.
*
******************************************************************************/
static NAV_DEVICE_NOTIFY_TYPE NAV_DISCOVERYMGR_GetNotifyTypeFromNavAuthStatus(
                                                    NAV_DEVICE_AUTH_STATUS auth_status)
{
    NAV_DEVICE_NOTIFY_TYPE notify_type = NAV_DEV_ADDED_COMPATIBLE;

    switch (auth_status)
    {
        case NAV_DEVICE_AUTH_STATUS_INITAIL:
            notify_type = NAV_DEV_ADDED_COMPATIBLE;
            break;

        default:
            notify_type = NAV_DEV_UPDATE;
            break;
    }

    return notify_type;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_UnInitUpnpWrapper
 *
 ******************************************************************************/
/*!
 *     \brief This function un initialises the session with the parameter values assigned to it by the
 *              caller/app.
 *
 *
 *      \return  None
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_UnInitUpnpWrapper(NAV_STOP_DISCOVERY_HDLR* p_stop_session)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_UnInitUpnpWrapper");

    if(NAV_STATUS_OK != NAV_DISCOVERYMGR_UpnpUnint(p_stop_session))
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL, "NAV_DISCOVERYMGR_UpnpUnint() Failed"));
    }
    else
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "NAV_DISCOVERYMGR_UpnpUnint() Completed"));
    }

    /*CQ01461654*/
    (void)NAV_DISCOVERYMGR_DestroyDiscoverySessionPBag(p_stop_session->p_session);

    (void)NAV_DISCOVERYMGR_CancelTimerAlarm(p_stop_session->p_session);

    return NAV_STATUS_OK;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_DestroySessionByHandle
 *
 ******************************************************************************/
/*!
 *     \brief This function un initialises the session with the parameter values assigned to it by the
 *              caller/app.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If all the device filters are matching
 *                           2. NAV_STATUS_NOT_OK - If there is a mismatch in device filter.
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_DestroySessionByHandle(NAV_OPERATION_HANDLE   session_handle)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_DISC_SESSION  *p_session = NULL;

    status = NAV_DISCOVERYMGR_GetSessionByHandle(session_handle, &p_session);
    if (NAV_STATUS_OK == status)
    {
        NAV_DISCOVERYMGR_SemLock();
        status = NAV_DISCOVERYMGR_SetDefaultSessionParams(p_session);
        NAV_DISCOVERYMGR_SemUnLock();
    }
    return status;
}

static void NAV_DISCOVERYMGR_FreeGlobalDevListParam(NAV_USHORT dev_index)
{
    NAV_DISCOVERYMGR_SemLock();

    if (0 == g_device_list[dev_index].reference_count)
    {
        g_device_list[dev_index].number_device_filters = 0;
        g_device_list[dev_index].device_count = 0;
        g_device_list[dev_index].session_parameters = NAV_INVALID_HANDLE;
    }

    NAV_DISCOVERYMGR_SemUnLock();

    NAV_DISCOVERYMGR_StopDeviceAuthentication(g_device_list[dev_index].dlna_device_list_indx);

    NAV_DeviceList_ClearList(g_device_list[dev_index].dlna_device_list_indx);

    if(NULL != g_device_list[dev_index].device_filter)
    {
        NAV_PORT_free(g_device_list[dev_index].device_filter);
        g_device_list[dev_index].device_filter = NULL;
    }
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_StopDeviceAuthentication
 *
 ******************************************************************************/
/*!
 *     \brief  Stops the authentication session for all the devices in the
 *             device list index provided.
 *
 *      \return  void
 *
 ******************************************************************************/
static void NAV_DISCOVERYMGR_StopDeviceAuthentication(NAV_USHORT dev_list_index)
{
    NAV_UINT32 max_list_size = 0;
    NAV_UINT32 dev_index = 0;

    if (NAV_INVALID_INDEX != dev_list_index)
    {
        max_list_size = NAV_DeviceList_Getsize(dev_list_index);

        for(dev_index = 0; dev_index < max_list_size; dev_index++)
        {
            NAV_DISCOVERYMGR_StopDeviceAuthenticationForDevice(dev_list_index, dev_index);
        }
    }
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_StopDeviceAuthenticationForDevice
 *
 ******************************************************************************/
/*!
 *     \brief  Stops the authentication session devices with the specified
 *             device id device list index provided.
 *
 *      \return  void
 *
 ******************************************************************************/
static void NAV_DISCOVERYMGR_StopDeviceAuthenticationForDevice(
                        NAV_USHORT dev_list_index, NAV_UINT32 dev_index)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_DEVICE* pDevice = NULL;
    DiscStopAuthenticationHdlr stop_auth_hdlr = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_StopDeviceAuthentication");

    pDevice = (NAV_DEVICE*)NAV_PORT_malloc(sizeof(NAV_DEVICE));
    if(pDevice != NULL)
    {
        memset(pDevice, 0x00, sizeof(NAV_DEVICE));
        if(NAV_STATUS_OK == NAV_DeviceList_GetDeviceAt(dev_list_index, dev_index, pDevice))
        {
            status = NAV_DISCOVERYMGR_GetStopAuthenticationHandler(pDevice, &stop_auth_hdlr);
            if (NULL != stop_auth_hdlr && status == NAV_STATUS_OK)
            {
                NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL, "Stopping Deivce authentication"));
                stop_auth_hdlr(pDevice->device.udn);
            }
        }
        NAV_PORT_free(pDevice);
        pDevice = NULL;
   }
   else
   {
       NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                                        "No memory to allocate for device info"));
   }
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_ClearGlobalDevList
 *
 ******************************************************************************/
/*!
 *     \brief This function clears the global device lis that was used by the session given the index.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesfull
 *                           2. NAV_STATUS_NOT_OK    - if fails
 *
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_ClearGlobalDevList(NAV_USHORT global_dev_index)
{
    /*free up the search target field immediately because this search target is no lonmger valid.
    Next time when caller calls start discovery with the same search target, fresh discovery request should eb sent out*/

    NAV_DISCOVERYMGR_SemLock();

    if(NULL != g_device_list[global_dev_index].search_target.string)
    {
        NAV_PORT_free(g_device_list[global_dev_index].search_target.string);
        g_device_list[global_dev_index].search_target.string = NULL;
    }
    NAV_DISCOVERYMGR_SemUnLock();
    return NAV_STATUS_OK;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_DecrementGlobalDevListInstanceReferenceCount
 *
 ******************************************************************************/
/*!
 *     \brief This function reduces the reference count of the global device list that was used
 *       by the session given the index.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesfull
 *                           2. NAV_STATUS_NOT_OK    - if fails
 *
 ******************************************************************************/

NAV_API_STATUS NAV_DISCOVERYMGR_DecrementGlobalDevListInstanceReferenceCount(NAV_USHORT global_dev_index)
{
    NAV_DISCOVERYMGR_SemLock();

    g_device_list[global_dev_index].reference_count--;

    NAV_DISCOVERYMGR_SemUnLock();

    if (0 == g_device_list[global_dev_index].reference_count)
    {
        NAV_DISCOVERYMGR_FreeGlobalDevListParam(global_dev_index);
    }
    return NAV_STATUS_OK;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_UpdateSearchTarget
 *
 ******************************************************************************/
/*!
 *     \brief This function updates the search target for the session id proovided.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesfull
 *                           2. NAV_STATUS_NOT_OK    - if fails
 *
 ******************************************************************************/

static NAV_API_STATUS NAV_DISCOVERYMGR_UpdSearchTargetSanity(NAV_DISC_SESSION  *p_session, NAV_UBYTE* p_search_target)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_UpdSearchTargetSanity");

    if((NULL == p_session) || (NULL == p_search_target))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received Invalid Arugments..."));
        nav_status = NAV_STATUS_NOT_OK;
    }

    return nav_status;
}

static NAV_GLOBAL_DEVICE_LIST* NAV_DISCOVERYMGR_GetGlblDevListByIndex(NAV_USHORT l_index)
{
    NAV_GLOBAL_DEVICE_LIST * p_dev_entry = NULL;
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_GetGlblDevListByIndex");

    if(l_index < NAV_MAX_DISC_SESSIONS)
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "NAV_DISCOVERYMGR_GetGlblDevListByIndex(): Allocated GlblDeviceList slot at index:%d", l_index));
        p_dev_entry = &(g_device_list[l_index]);
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received Invalid Index [%d]", l_index));
    }
    return p_dev_entry;
}

NAV_API_STATUS  NAV_DISCOVERYMGR_UpdateSearchTarget(NAV_DISC_SESSION  *p_session, NAV_UBYTE* p_search_target)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_GLOBAL_DEVICE_LIST* p_dev_entry = NULL;
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_UpdateSearchTarget");

    if(NAV_STATUS_OK == NAV_DISCOVERYMGR_UpdSearchTargetSanity(p_session, p_search_target))
    {
        p_dev_entry = NAV_DISCOVERYMGR_GetGlblDevListByIndex(p_session->global_dev_list_indx[NAV_DFLT_DEV_LIST_INDEX]);
        if(NULL != p_dev_entry)
        {
            NAV_DISCOVERYMGR_SemLock();

            p_dev_entry->search_target.string = NAV_PORT_malloc(NAV_STRLEN(p_search_target)+1);
            if(NULL != p_dev_entry->search_target.string)
            {
                NAV_STRCPY(p_dev_entry->search_target.string, p_search_target);
                NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Updating Search String in GlobalDevList: [%s]", p_dev_entry->search_target.string));
                p_dev_entry->search_target.string_len = NAV_STRLEN(p_search_target)+1;
                nav_status = NAV_STATUS_OK;
            }

            NAV_DISCOVERYMGR_SemUnLock();
        }
    }
    return nav_status;
}


/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_AddParambagInfo
 *
 ******************************************************************************/
/*!
 *     \brief
 *
 *     \return
 *
 ******************************************************************************/
NAV_API_STATUS  NAV_DISCOVERYMGR_AddParambagInfo(NAV_DISC_SESSION  *p_session)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_USHORT list_index;

    if(NULL != p_session)
    {
        list_index = p_session->global_dev_list_indx[NAV_DFLT_DEV_LIST_INDEX];
        g_device_list[list_index].session_parameters = p_session->session_parameters;
        status = NAV_STATUS_OK;
    }

    return status;
}

NAV_API_STATUS NAV_DISCOVERYMGR_IsSearchTargetConfigured(PARAMBAG_PARAMETER_BAG sess_param_bag,
                                            NAV_UBYTE *search_target,
                                            NAV_USHORT *pindex)
{
    NAV_USHORT  nav_i =0;
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    sess_param_bag = sess_param_bag; /*To avoid PC Lint warnings*/

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_IsSearchTargetConfigured");

    /*Lock/ Unlock introduced because navigator stopdiscovery is handled in callers context; Stop discovery
    makes use of search target and reference count */
    NAV_DISCOVERYMGR_SemLock();

    for( nav_i = 0; nav_i < NAV_MAX_DISC_SESSIONS; nav_i++ )
    {
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                            "g_device_list[%d].search_target.string: %s, search_target: %s...",
                            nav_i,(g_device_list[nav_i].search_target.string), search_target));

        if ((g_device_list[nav_i].reference_count > 0) &&
                (NULL != g_device_list[nav_i].search_target.string ))
        {

            if (( 0 == NAV_STRCMP(g_device_list[nav_i].search_target.string,search_target))||
                ((strstr((char *)search_target,NAV_UPNP_SSDP_ALL_STR)!=NULL)))
            {
                status = NAV_STATUS_OK;
                *pindex = nav_i;
                g_device_list[nav_i].reference_count++;

#if 0  /*Note: Currently Application does not configure SearchTarget in ParamBag, hence this Function shall always fail*/
                status = NAV_DISCOVERYMGR_CheckForDeviceFilterMatch(sess_param_bag,g_device_list[nav_i].session_parameters);
                NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "ChechForDeviceFilterMatch return status: 0X%X", status));
#endif
                break;
            }
        }
    }

    NAV_DISCOVERYMGR_SemUnLock();

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "return status = 0X%X",status));
    return status;
}

#if 0
/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_CheckForDeviceFilterMatch
 *
 ******************************************************************************/
/*!
 *     \brief This function is used to check if the device filters in the parambag are matching the
 *              filters of the global device list.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If all the device filters are matching
 *                           2. NAV_STATUS_NOT_OK - If there is a mismatch in device filter.
 ******************************************************************************/
static NAV_DEVICE_FILTER *NAV_DISCOVERYMGR_GetDevFilterFromPBag(PARAMBAG_PARAMETER_BAG pbag)
{
    NAV_DEVICE_FILTER *p_dev_filter = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_GetDevFilterFromPBag");

    p_dev_filter = (NAV_DEVICE_FILTER *)NAV_PORT_malloc(sizeof(NAV_DEVICE_FILTER));
    if(NULL != p_dev_filter)
    {
        if(NAV_STATUS_OK != NAV_COMMON_GetAggParamFromParamBag(pbag, NAV_PARAM_TYPE_DISCOVERY_DEVICE_FILTER, p_dev_filter))
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Failed to get infrom PBag"));
    }
    return p_dev_filter;
}

static NAV_BOOL NAV_DISCOVERYMGR_IsDevFilterMatchAllowed(NAV_DEVICE_FILTER *p_sfilter,NAV_DEVICE_FILTER *p_gfilter)
{
    NAV_BOOL ret_status = NAV_FALSE;

    if((NULL != p_sfilter) && (NULL != p_gfilter))
    {
        if(p_sfilter->number_of_device_filters <= p_gfilter->number_of_device_filters)
            ret_status = NAV_TRUE;
    }

    return ret_status;
}

static void NAV_DISCOVERYMGR_DestroyDeviceFilters(NAV_DEVICE_FILTER * p_sfilter, NAV_DEVICE_FILTER * p_gfilter)
{
    if(NULL != p_sfilter)
        NAV_PORT_free(p_sfilter);
    if(NULL != p_gfilter)
        NAV_PORT_free(p_gfilter);
}

static NAV_API_STATUS NAV_DISCOVERYMGR_CmpDeviceFilters(NAV_UBYTE *p_str1, NAV_UBYTE *p_str2)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    if(0 == NAV_STRCMP(p_str1, p_str2))
        nav_status = NAV_STATUS_OK;

    return nav_status;
}

static NAV_API_STATUS NAV_DISCOVERYMGR_DeviceFilterMatchHdlr(NAV_DEVICE_FILTER * p_sfilter, NAV_DEVICE_FILTER * p_gfilter)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_UBYTE idx1 = 0, idx2 = 0;

    for(idx1 = 0; ((idx1 < p_gfilter->number_of_device_filters) && (NAV_STATUS_NOT_OK == status)); idx1++)
    {
        for(idx2 = 0; ((idx2 < p_sfilter->number_of_device_filters) && (NAV_STATUS_NOT_OK == status)); idx2++)
        {
            status = NAV_DISCOVERYMGR_CmpDeviceFilters(p_gfilter->device_filters[idx1].string,
                                                       p_sfilter->device_filters[idx2].string);
        }
    }
    return status;
}

static NAV_API_STATUS NAV_DISCOVERYMGR_CheckForDeviceFilterMatch(PARAMBAG_PARAMETER_BAG session_pbag, PARAMBAG_PARAMETER_BAG glbl_pbag)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_DEVICE_FILTER * p_sfilter = NULL;
    NAV_DEVICE_FILTER * p_gfilter = NULL;

    p_sfilter = NAV_DISCOVERYMGR_GetDevFilterFromPBag(session_pbag);
    p_gfilter = NAV_DISCOVERYMGR_GetDevFilterFromPBag(glbl_pbag);

    if(NAV_TRUE == NAV_DISCOVERYMGR_IsDevFilterMatchAllowed(p_sfilter, p_gfilter))
    {
        status = NAV_DISCOVERYMGR_DeviceFilterMatchHdlr(p_sfilter, p_gfilter);
    }
    NAV_DISCOVERYMGR_DestroyDeviceFilters(p_sfilter, p_gfilter);

    return status;
}
#endif
/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetFreeSlotinDeviceList
 *
 ******************************************************************************/
/*!
 *     \brief This function checks for the free slot in the device list and returns the index of the same.
 *
 *
 *      \param in  void
 *
 *      \return  Returns the index of the free slot
 *
 ******************************************************************************/
NAV_USHORT NAV_DISCOVERYMGR_GetFreeSlotInDeviceList(void)
{
    NAV_USHORT nav_i = 0;

    NAV_DISCOVERYMGR_SemLock();

    /*traverse through the device list to get a free slot*/
    for (nav_i=0;nav_i<NAV_MAX_DISC_SESSIONS;nav_i++)
    {
        if (0 == g_device_list[nav_i].reference_count)
        {
            g_device_list[nav_i].dlna_device_list_indx = nav_i;
            g_device_list[nav_i].reference_count++;
            break;
        }
    }

    NAV_DISCOVERYMGR_SemUnLock();

    if( NAV_MAX_DISC_SESSIONS == nav_i)
        nav_i = NAV_INVALID_INDEX;

    return nav_i;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_InvokeCallback
 *
 ******************************************************************************/
/*!
 *     \brief This function invokes the callbacks of a given session and its details. This invokes the
 *              callback for all the sessions which has a reference for this device.
 *
 *  \param[in] discovery_session_handle - The discovery handle corresponding to the discovery session.
 *  \param[in] device_number - unique device number for device(will be zero for
 *                   NAVIGATOR_API_DeviceDiscoveryStop)
 *  \param[in] ntfy_type - type of the notification(whether device added/removed etc).
 *  \param[in] user_ctx - The user context given by the client in the discovery-Start API.
 *
 *      \return  Returns void
 ******************************************************************************/
void  NAV_DISCOVERYMGR_InvokeCallback(NAV_DISC_SESSION  *p_session, NAV_ULONG device_number,
                                      NAV_DEVICE_NOTIFY_TYPE ntfy_type, NAV_API_TYPE api_type,
                                      NAV_USHORT upnp_error_code)
{
    NAV_USHORT nav_i;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_InvokeCallback");

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"notify_type: %d",ntfy_type));

    for (nav_i=0; (nav_i<NAV_MAX_DISC_SESSIONS)&&(NULL != p_session); nav_i++)
    {
        if ((NAV_TRUE == l_disc_session[nav_i].in_use) && ((l_disc_session[nav_i].global_dev_list_indx[0] == p_session->global_dev_list_indx[0])||
                    (l_disc_session[nav_i].global_dev_list_indx[1] == p_session->global_dev_list_indx[0])))
        {
            if(NULL != l_disc_session[nav_i].client_callbacks.discovery_callback)
            {
                NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "session_id[0x%x]",
                                        l_disc_session[nav_i].session_id));
                l_disc_session[nav_i].client_callbacks.discovery_callback(l_disc_session[nav_i].session_id, device_number,
                                                                          ntfy_type, api_type,upnp_error_code);
            }
        }
    }

    return;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetListSize
 *
 ******************************************************************************/
/*!
 *     \brief This function is used to get the size of the list.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_GetListSize(NAV_DISC_DEVICE_INFO_HDLR * p_dev_hdlr)
{
    NAV_DISC_SESSION *p_session = p_dev_hdlr->p_session;
    NAV_SESSION_PROPERTY *properties = p_dev_hdlr->p_prop_session->prop_session;

    NAV_UINT32 l_size = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_GetListSize");

    l_size = NAV_DeviceList_Getsize(p_session->global_dev_list_indx[0]);

    properties->data.int_value = (NAV_ULONG)l_size ;

    properties->status = NAV_QUERY_STATUS_OK;

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "list of size is %d",l_size ));

    return NAV_STATUS_OK;
}



/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_DeviceInfoSanity
 *
 ******************************************************************************/
/*!
 *     \brief This function performs the sanity check for appln's dev info params
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_INVALID_PARAMS - Received invalid params
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_DeviceInfoSanity(NAV_DISC_DEVICE_INFO_HDLR * p_dev_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_DEVICE_INFO_REQUEST * p_dev_info = NULL;
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_DeviceInfoSanity");

    p_dev_info = (NAV_DEVICE_INFO_REQUEST *)(p_dev_hdlr->p_prop_session->prop_session->data.aggr_data.data);
    if((NULL == p_dev_info) || (NULL == (p_dev_info->application_mem).allocated_memory))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received Invalid Arguments"));
        nav_status = NAV_STATUS_INVALID_PARAMS;
    }

    return nav_status;
}


static NAV_API_STATUS NAV_DISCOVERYMGR_DeviceInfoStrSanity(NAV_DISC_DEVICE_INFO_HDLR * p_dev_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_DEVICE_INFO_REQUEST_STRING * p_dev_info = NULL;
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_DeviceInfoStrSanity");

    p_dev_info = (NAV_DEVICE_INFO_REQUEST_STRING *)(p_dev_hdlr->p_prop_session->prop_session->data.aggr_data.data);
    if((NULL == p_dev_info) || (NULL == (p_dev_info->application_mem).allocated_memory))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received Invalid Arguments UDN"));
        nav_status = NAV_STATUS_INVALID_PARAMS;
    }

    return nav_status;
}

static NAV_DEVICE_INFO_REQUEST * NAV_DISCOVERYMGR_GetApplnReqHdlr(NAV_DISC_DEVICE_INFO_HDLR * p_dev_hdlr)
{
    NAV_DEVICE_INFO_REQUEST *p_device_info = NULL;

    p_device_info = (NAV_DEVICE_INFO_REQUEST *)(p_dev_hdlr->p_prop_session->prop_session->data.aggr_data.data);

    return p_device_info;
}

static void NAV_DISCOVERYMGR_DestroyDeviceInfoByNumber(NAV_DEVICE * p_src_device)
{
    NAV_PORT_free(p_src_device);
    p_src_device = NULL;
}

static void NAV_DISCOVERYMGR_DestroyDeviceInfoByUDN(NAV_DEVICE * p_src_device)
{
    p_src_device = p_src_device; /*To avoid PC Lint warnings*/
    return ;
}


static NAV_API_STATUS NAV_DISCOVERYMGR_CopyPartialDeviceInfoUDN(NAV_DEVICE_INFO_REQUEST_STRING * p_dev_info, NAV_DEVICE * p_device)
{
    NAV_PARTIAL_DEVICE_INFO * p_partial_dev = ((NAV_PARTIAL_DEVICE_INFO *)((p_dev_info->application_mem).allocated_memory));

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_CopyPartialDeviceInfoUDN");
    NAV_LOG_ENTRY();

    p_partial_dev->device_number = p_device->device_number;
    p_partial_dev->cds_service_handle = p_device->cds_service_handle;
    p_partial_dev->srs_service_handle = p_device->srs_service.service_handle;
    p_partial_dev->x_md_service_handle = p_device->metadata_service.service_handle;
    p_partial_dev->upnp_wrap_client_handle = p_device->upnp_wrap_client_handle;
    p_partial_dev->auth_status = p_device->auth_status;
    p_partial_dev->port_no = p_device->device.port_no;
    p_partial_dev->avt_service_handle = p_device->avt_service_handle;
    p_partial_dev->cm_service_handle = p_device->cm_service_handle;
    p_partial_dev->bms_service_handle = p_device->bms_service_handle;

    memcpy(p_partial_dev->dev_ip_address,(p_device->device).dev_ip_address, NAV_MAX_IP_LEN);
    memcpy(p_partial_dev->device_type,(p_device->device).device_type, NAV_MAX_STR_LEN);
    memcpy(p_partial_dev->friendly_name,(p_device->device).friendly_name,NAV_MAX_STR_LEN);
    memcpy(p_partial_dev->model_number,(p_device->device).model_number,NAV_MAX_STR_LEN);
    memcpy(p_partial_dev->manufacturer_name,(p_device->device).manufacturer_name,NAV_MAX_STR_LEN);
    memcpy(p_partial_dev->stb_feature_list,(p_device->device).stb_feature_list,NAV_MAX_STR_LEN);
    memcpy(p_partial_dev->control_url,(p_device->device_specific_service).control_url,NAV_MAX_URI_LEN);
    memcpy(p_partial_dev->config_url,(p_device->device).config_url,NAV_MAX_URI_LEN);
    memcpy(p_partial_dev->metadata_service_url,(p_device->metadata_service).control_url,NAV_MAX_URI_LEN);
    memcpy(p_partial_dev->udn, (p_device->device).udn, NAV_MAX_UDN_LEN);
    memcpy(p_partial_dev->drm_device_id, (p_device->device).drm_device_id, NAV_MAX_DRM_DEVICE_ID_LEN);

#ifdef ENABLE_EXTD_DBG
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Device Number:%ld", p_partial_dev->device_number));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"CDS Service Handle:%ld", p_partial_dev->cds_service_handle));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"XMetaData Service Handle:%ld",p_partial_dev->x_md_service_handle ));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"UPNP Client Handle:%ld", p_partial_dev->upnp_wrap_client_handle));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Device Type:%s", p_partial_dev->device_type));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Friendly Name:%s", p_partial_dev->friendly_name));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Model Number:%s", p_partial_dev->model_number));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Manufacturer Name:%s", p_partial_dev->manufacturer_name));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"stb_feature_list:%s", p_partial_dev->stb_feature_list));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Control URL:%s", p_partial_dev->control_url));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Config URL:%s", p_partial_dev->config_url));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"MetadataService URL:%s", p_partial_dev->metadata_service_url));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"UDN: %s", p_partial_dev->udn));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"auth_status: %d", p_partial_dev->auth_status));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"port_no: %d", p_partial_dev->port_no));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"dev_ip_address: %s", p_partial_dev->dev_ip_address));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"DRM Device ID: %s", p_partial_dev->drm_device_id));
#endif

    NAV_LOG_EXIT();
    return NAV_STATUS_OK;
}

static NAV_API_STATUS NAV_DISCOVERYMGR_CopyFullDeviceInfoUDN(NAV_DEVICE_INFO_REQUEST_STRING * p_dev_info, NAV_DEVICE * p_device)
{
    memcpy(((NAV_DEVICE *)((p_dev_info->application_mem).allocated_memory)),p_device,sizeof(NAV_DEVICE));
    return NAV_STATUS_OK;
}

static NAV_API_STATUS NAV_DISCOVERYMGR_CopyPartialDeviceInfo(NAV_DEVICE_INFO_REQUEST * p_dev_info, NAV_DEVICE * p_device)
{
    NAV_PARTIAL_DEVICE_INFO * p_partial_dev = ((NAV_PARTIAL_DEVICE_INFO *)((p_dev_info->application_mem).allocated_memory));

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_CopyPartialDeviceInfo");
    NAV_LOG_ENTRY();
    p_partial_dev->device_number = p_device->device_number;
    p_partial_dev->cds_service_handle = p_device->cds_service_handle;
    p_partial_dev->srs_service_handle = p_device->srs_service.service_handle;
    p_partial_dev->x_md_service_handle = p_device->metadata_service.service_handle;
    p_partial_dev->upnp_wrap_client_handle = p_device->upnp_wrap_client_handle;
    p_partial_dev->auth_status = p_device->auth_status;
    p_partial_dev->port_no = p_device->device.port_no;
    p_partial_dev->avt_service_handle = p_device->avt_service_handle;
    p_partial_dev->cm_service_handle = p_device->cm_service_handle;
    p_partial_dev->bms_service_handle = p_device->bms_service_handle;
    memcpy(p_partial_dev->dev_ip_address,(p_device->device).dev_ip_address, NAV_MAX_IP_LEN);
    memcpy(p_partial_dev->device_type,(p_device->device).device_type, NAV_MAX_STR_LEN);
    memcpy(p_partial_dev->friendly_name,(p_device->device).friendly_name,NAV_MAX_STR_LEN);
    memcpy(p_partial_dev->model_number,(p_device->device).model_number,NAV_MAX_STR_LEN);
    memcpy(p_partial_dev->manufacturer_name,(p_device->device).manufacturer_name,NAV_MAX_STR_LEN);
    memcpy(p_partial_dev->stb_feature_list,(p_device->device).stb_feature_list,NAV_MAX_STR_LEN);
    memcpy(p_partial_dev->control_url,(p_device->device_specific_service).control_url,NAV_MAX_URI_LEN);
    memcpy(p_partial_dev->config_url,(p_device->device).config_url,NAV_MAX_URI_LEN);
    memcpy(p_partial_dev->metadata_service_url,(p_device->metadata_service).control_url,NAV_MAX_URI_LEN);
    memcpy(p_partial_dev->udn, (p_device->device).udn, NAV_MAX_UDN_LEN);
    memcpy(p_partial_dev->drm_device_id, (p_device->device).drm_device_id, NAV_MAX_DRM_DEVICE_ID_LEN);


#ifdef ENABLE_EXTD_DBG
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Device Number:%ld", p_partial_dev->device_number));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"CDS Service Handle:%ld", p_partial_dev->cds_service_handle));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"XMetaData Service Handle:%ld",p_partial_dev->x_md_service_handle ));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"UPNP Client Handle:%ld", p_partial_dev->upnp_wrap_client_handle));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Device Type:%s", p_partial_dev->device_type));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Friendly Name:%s", p_partial_dev->friendly_name));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Model Number:%s", p_partial_dev->model_number));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Manufacturer Name:%s", p_partial_dev->manufacturer_name));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"stb_feature_list:%s", p_partial_dev->stb_feature_list));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Control URL:%s", p_partial_dev->control_url));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Config URL:%s", p_partial_dev->config_url));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"MetadataService URL:%s", p_partial_dev->metadata_service_url));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"UDN: %s", p_partial_dev->udn));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"auth_status: %d", p_partial_dev->auth_status));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"port_no: %d", p_partial_dev->port_no));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"dev_ip_address: %s", p_partial_dev->dev_ip_address));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"DRM Device ID: %s", p_partial_dev->drm_device_id));
    memcpy(p_partial_dev->drm_device_id, (p_device->device).drm_device_id, NAV_MAX_DRM_DEVICE_ID_LEN);
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"auth_status: %d", p_partial_dev->auth_status));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"port_no: %d", p_partial_dev->port_no));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"dev_ip_address: %s", p_partial_dev->dev_ip_address));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"DRM Device ID: %s", p_partial_dev->drm_device_id));
#endif
    NAV_LOG_EXIT();
    return NAV_STATUS_OK;
}

static NAV_API_STATUS NAV_DISCOVERYMGR_CopyFullDeviceInfo(NAV_DEVICE_INFO_REQUEST * p_dev_info, NAV_DEVICE * p_device)
{
    memcpy(((NAV_DEVICE *)((p_dev_info->application_mem).allocated_memory)),p_device,sizeof(NAV_DEVICE));
    return NAV_STATUS_OK;
}

static NAV_DEVICE * NAV_DISCOVERYMGR_GetDeviceByNumber(NAV_DEVICE_INFO_REQUEST * p_device_info, NAV_DISC_DEVICE_INFO_HDLR * p_dev_hdlr)
{
    NAV_DEVICE *p_device = NULL;
    NAV_USHORT list_index = p_dev_hdlr->p_session->global_dev_list_indx[NAV_DFLT_DEV_LIST_INDEX];
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_GetDeviceByNumber");

    p_device = NAV_PORT_malloc(sizeof(NAV_DEVICE));
    if(NULL != p_device)
    {
        memset(p_device, 0x0, sizeof(NAV_DEVICE));

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "list_index:%d num:%d",
                             list_index, p_device_info->device_number));

        if(NAV_STATUS_OK != NAV_DeviceList_SeekDevNo(list_index,&(p_device_info->device_number),p_device))
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"NAV_DeviceList_SeekDevNo() failed "));
        }
    }
    return p_device;
}

static NAV_DEVICE * NAV_DISCOVERYMGR_GetDeviceByUDN(NAV_DEVICE_INFO_REQUEST_STRING * p_device_info, NAV_DISC_DEVICE_INFO_HDLR * p_dev_hdlr)
{
    NAV_DEVICE_INFO_REQUEST_STRING *dev_str_info = (NAV_DEVICE_INFO_REQUEST_STRING *)(p_dev_hdlr->p_prop_session->prop_session->data.aggr_data.data);
    NAV_DEVICE *p_device = NULL;
    NAV_USHORT list_index = p_dev_hdlr->p_session->global_dev_list_indx[NAV_DFLT_DEV_LIST_INDEX];
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_GetDeviceByUDN");

    p_device_info = p_device_info; /*To avoid PC Lint warnings*/

    if(NAV_STATUS_OK != NAV_DeviceList_GetDeviceFromUDN(list_index, dev_str_info->device_string, &p_device))
    {
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "NAV_DeviceList_GetDeviceFromUDN() failed"));
    }
    return p_device;
}

static NAV_BOOL NAV_DISCOVERYMGR_IsCopyRequestTypeAllowed(NAV_DEVICE_INFO_REQUEST_TYPE type_of_request)
{
    NAV_BOOL ret_value = NAV_FALSE;
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_IsCopyRequestTypeAllowed");

    if((NAV_DEVICE_INFO_PARTIAL == type_of_request) || (NAV_DEVICE_INFO_COMPLETE == type_of_request))
        ret_value = NAV_TRUE;

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Return Value: %d", ret_value));
    return ret_value;
}

static NAV_API_STATUS NAV_DISCOVERYMGR_GetDeviceInfoAction(NAV_DISC_DEVICE_INFO_HDLR * p_dev_hdlr, NAV_GET_DEVICE_INFO_TYPE req_type)
{
    NAV_DEVICE_INFO_REQUEST * p_device_info = NULL;
    NAV_DEVICE * p_src_device = NULL;
    NAV_API_STATUS nav_status = NAV_STATUS_INVALID_PARAMS;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_GetDeviceInfoAction");

    if(NAV_STATUS_OK == NAV_DISCOVERYMGR_DeviceInfoSanity(p_dev_hdlr))
    {
        p_device_info = NAV_DISCOVERYMGR_GetApplnReqHdlr(p_dev_hdlr);

        if(NAV_TRUE == NAV_DISCOVERYMGR_IsCopyRequestTypeAllowed(p_device_info->type_of_request))
        {
            p_src_device = NAV_FP_GetDeviceParamHdlr[req_type](p_device_info, p_dev_hdlr);
            if(NULL != p_src_device)
            {
                if(NAV_FP_CopyDeviceInfoHdlr[p_device_info->type_of_request] != NULL)
                {

                    nav_status = NAV_FP_CopyDeviceInfoHdlr[p_device_info->type_of_request](p_device_info, p_src_device);
                    p_dev_hdlr->p_prop_session->prop_session->status = NAV_QUERY_STATUS_OK;
                }
                else
                {
                    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                            "UnSupported Copy Request Type: %d", p_device_info->type_of_request));
                }

                NAV_FP_DestroyDeviceInfoHdlr[req_type](p_src_device);
            }
            else
            {
                NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,"No Source P_Device...Failed to fetch device information"));
            }
        }
    }

    return nav_status;
}

static NAV_API_STATUS NAV_DISCOVERYMGR_GetDeviceInfo(NAV_DISC_DEVICE_INFO_HDLR * p_dev_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    nav_status = NAV_DISCOVERYMGR_GetDeviceInfoAction(p_dev_hdlr, INFO_BY_DEVICE_NUMBER);
    return nav_status;
}

static NAV_API_STATUS NAV_DISCOVERYMGR_GetDeviceInfoFromUDN(NAV_DISC_DEVICE_INFO_HDLR * p_dev_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_DEVICE_INFO_REQUEST_STRING * p_device_info = NULL;
    NAV_DEVICE * p_src_device = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_GetDeviceInfoFromUDN");

    if(NAV_STATUS_OK == NAV_DISCOVERYMGR_DeviceInfoStrSanity(p_dev_hdlr))
    {
        p_device_info = (NAV_DEVICE_INFO_REQUEST_STRING *)(p_dev_hdlr->p_prop_session->prop_session->data.aggr_data.data);

        p_src_device = NAV_DISCOVERYMGR_GetDeviceByUDN(p_device_info, p_dev_hdlr);
        if(NULL != p_src_device)
        {
            if(NAV_DEVICE_INFO_PARTIAL == p_device_info->type_of_request)
            {
                nav_status = NAV_DISCOVERYMGR_CopyPartialDeviceInfoUDN(p_device_info, p_src_device);
                p_dev_hdlr->p_prop_session->prop_session->status = NAV_QUERY_STATUS_OK;
            }
            else if(NAV_DEVICE_INFO_COMPLETE == p_device_info->type_of_request)
            {
                nav_status = NAV_DISCOVERYMGR_CopyFullDeviceInfoUDN(p_device_info, p_src_device);
                p_dev_hdlr->p_prop_session->prop_session->status = NAV_QUERY_STATUS_OK;
            }
            else
            {
                nav_status = NAV_STATUS_INVALID_PARAMS;
                NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION," Copy Request type is not supported : %d", p_device_info->type_of_request));
            }
        }
        else
        {
            NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,"2. No Source P_Device...Failed to fetch device information"));
        }
    }
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetDeviceList
 *
 ******************************************************************************/
/*!
 *     \brief This function is used to get the device information on request.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
static NAV_DEVICE * NAV_DISCOVERYMGR_GetNAVDeviceInstance(void)
{
    NAV_DEVICE * p_device = NULL;
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_GetNAVDeviceInstance");

    p_device = NAV_PORT_malloc(sizeof(NAV_DEVICE));
    if(NULL != p_device)
    {
        memset(p_device, '\0', sizeof(NAV_DEVICE));
    }
    else
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Memory allocation failed"));
    }
    return p_device;
}

static void NAV_DISCOVERYMGR_DestroyNavDeviceInstance(NAV_DEVICE * p_device)
{/*CQ01482617*/
    if(NULL != p_device)
    {
        NAV_PORT_free(p_device);
        p_device = NULL;
    }
}

static void NAV_DISCOVERYMGR_UpdateGetSessionPropStatus(NAV_DISCOVERY_GETSESSIONPROPERTIES_PL *payload,
                                                        NAV_DISC_DEVICE_INFO_HDLR * p_dev_info_hdlr)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_UpdateGetSessionPropStatus");

    status = payload->getsessionprop_callback(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                     p_dev_info_hdlr->p_session->session_id,
                                     p_dev_info_hdlr->p_prop_session->prop_session,
                                     payload->num_properties_requested);
    if(NAV_STATUS_OK != status)
    {
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
            "Failed to update status to Application[Discovery GetSessionProperties]"));
    }
}

static NAV_USHORT NAV_DISCOVERYMGR_GetGlDeviceListIndex(NAV_DISC_DEVICE_INFO_HDLR *dev_info_hdlr)
{
    NAV_USHORT list_index = 0;
    NAV_USHORT global_list_index = 0;

    global_list_index = dev_info_hdlr->p_session->global_dev_list_indx[0];
    list_index = g_device_list[global_list_index].dlna_device_list_indx;

    return list_index;
}

static NAV_ULONG NAV_DISCOVERYMGR_GetDevCopySize(NAV_DEVICE_INFO_REQUEST_TYPE type_of_request)
{
    NAV_ULONG ret_size = 0;

    /*Note: All the elements of the below structures are arrays and no pointers exist*/

    if(NAV_DEVICE_INFO_PARTIAL == type_of_request)
    {
        ret_size = sizeof(NAV_PARTIAL_DEVICE_INFO);
    }
    else if(NAV_DEVICE_INFO_COMPLETE == type_of_request)
    {
        ret_size = sizeof(NAV_DEVICE);
    }
    return ret_size;
}

static NAV_API_STATUS NAV_DISCOVERYMGR_ProcessGetDeviceListRequest(NAV_DISCOVERY_GETSESSIONPROPERTIES_PL *payload,
                                                    NAV_DEVICE *p_device, NAV_DISC_DEVICE_INFO_HDLR *dev_info_hdlr)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_USHORT idx = 0;
    NAV_USHORT list_index = 0;
    NAV_DEVICE_INFO_REQUEST dev_info_req = {0};
    NAV_DEVICE_LIST_REQUEST *p_dev_list = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_ProcessGetDeviceListRequest");

    p_dev_list = (NAV_DEVICE_LIST_REQUEST *)payload->properties->data.aggr_data.data;
    list_index = NAV_DISCOVERYMGR_GetGlDeviceListIndex(dev_info_hdlr);

    /*Ref: Reset requested property count value and now calculate the return property count*/
    payload->num_properties_requested = 0;

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Starting Index:%d, Request Count:%d, CopyType:%d, list_index:%d",
                p_dev_list->starting_index, p_dev_list->requested_count, p_dev_list->type_of_request, list_index));

    if(NAV_TRUE == NAV_DISCOVERYMGR_IsCopyRequestTypeAllowed(p_dev_list->type_of_request))
    {
        for(idx = p_dev_list->starting_index; idx < p_dev_list->requested_count; idx++)
        {
            status = NAV_DeviceList_GetDeviceAt(list_index, idx, p_device);
            if(NAV_STATUS_NOT_OK == status)
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "NAV_DeviceList_GetDeviceAt() failed = 0X%X",status));
                break;
            }

            if(NAV_TRUE == p_device->ready_to_use)
            {
                if(NAV_FP_CopyDeviceInfoHdlr[p_dev_list->type_of_request] != NULL)
                {
                    dev_info_req.application_mem.allocated_memory = (((p_dev_list->application_mem).allocated_memory) +
                                                                     (payload->num_properties_requested * NAV_DISCOVERYMGR_GetDevCopySize(p_dev_list->type_of_request))
                                                                    );

                    status = NAV_FP_CopyDeviceInfoHdlr[p_dev_list->type_of_request](&dev_info_req, p_device);
                    dev_info_hdlr->p_prop_session->prop_session->status = NAV_QUERY_STATUS_OK;
                }
                payload->num_properties_requested++;
                status = NAV_STATUS_OK;
            }
            else
            {
                NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "Fetched device is not ready to use!!!"));
            }
        }
    }
    return status;
}

static NAV_API_STATUS NAV_DISCOVERYMGR_GetDeviceListHandler (NAV_INT_PAYLOAD_TYPE payload_type,
                                                             void* p_param, void** sync_ret_handle)
{
    NAV_DISCOVERY_GETSESSIONPROPERTIES_PL *payload = (NAV_DISCOVERY_GETSESSIONPROPERTIES_PL *)p_param;
    NAV_DISC_DEVICE_INFO_HDLR dev_info_hdlr = {0};
    NAV_DISC_PROP_SESSION prop_session = {0};
    NAV_DEVICE *p_device = NULL;
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_GetDeviceListHandler");
    NAV_LOG_ENTRY();

    payload_type = payload_type;
    *sync_ret_handle = NULL;

    dev_info_hdlr.p_session = payload->session_handle;
    dev_info_hdlr.p_prop_session = &prop_session;
    dev_info_hdlr.p_prop_session->prop_session = payload->properties;
    dev_info_hdlr.p_prop_session->prop_session->status = NAV_QUERY_STATUS_INVALID_PARAMS;

    if(NAV_STATUS_OK == NAV_DISCOVERYMGR_DeviceInfoSanity(&dev_info_hdlr))
    {
        dev_info_hdlr.p_prop_session->prop_session->status = NAV_QUERY_STATUS_NOT_OK;

        p_device = NAV_DISCOVERYMGR_GetNAVDeviceInstance();
        if(NULL != p_device)
        {
            status = NAV_DISCOVERYMGR_ProcessGetDeviceListRequest(payload, p_device, &dev_info_hdlr);
            NAV_PORT_free(p_device);
        }
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received Invalid Arguments"));
        /*Update the response property count to be returned to application*/
        payload->num_properties_requested = 0;
    }
    NAV_DISCOVERYMGR_UpdateGetSessionPropStatus(payload, &dev_info_hdlr);
    NAV_COMMON_DestroyEventHdlrPayload(p_param);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Return Status: %d", status));
    NAV_LOG_EXIT();
    return status;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetDeviceListSync
 *
 ******************************************************************************/
/*!
 *  \brief   This function copies device (partial/full info)device information
 *           to appln memory synchronously.
 *
 *  \return  NAV_API_STATUS
 *              - NAV_STATUS_OK - Operation completed successfully
 *              - NAV_STATUS_NOT_OK - Failed to execute dev list retrieve operation
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_GetDeviceListSync(NAV_DISC_DEVICE_INFO_HDLR * p_dev_hdlr)
{/*CQ01482617*/
    NAV_DISCOVERY_GETSESSIONPROPERTIES_PL dev_list_response = {0};
    NAV_DEVICE *p_device = NULL;
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_GetDeviceListSync");

    dev_list_response.session_handle           = p_dev_hdlr->p_session;
    dev_list_response.properties               = p_dev_hdlr->p_prop_session->prop_session;
    dev_list_response.num_properties_requested = p_dev_hdlr->p_prop_session->prop_req_count;
    dev_list_response.user_ctx                 = p_dev_hdlr->p_prop_session->user_ctx;
    dev_list_response.getsessionprop_callback  = NULL; /*Response would be given synchronously*/

    if(NAV_STATUS_OK == NAV_DISCOVERYMGR_DeviceInfoSanity(p_dev_hdlr))
    {
        p_dev_hdlr->p_prop_session->prop_session->status = NAV_QUERY_STATUS_NOT_OK;

        p_device = NAV_DISCOVERYMGR_GetNAVDeviceInstance();
        if (NULL != p_device)
        {
            status = NAV_DISCOVERYMGR_ProcessGetDeviceListRequest(&dev_list_response, p_device, p_dev_hdlr);
            NAV_DISCOVERYMGR_DestroyNavDeviceInstance(p_device);
        }
    }
    else
    {
        p_dev_hdlr->p_prop_session->prop_session->status = NAV_QUERY_STATUS_INVALID_PARAMS;
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Received Invalid Arguments for SyncDevListRequest"));
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Return Status: %d", status));
    return status;
}

/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \return
 *
 ******************************************************************************/
static NAV_DISC_SESSION * NAV_DISCOVERYMGR_GetFreeSession(void)
{
    NAV_UBYTE l_index = 0;
    NAV_DISC_SESSION * p_session = NULL;

    NAV_DISCOVERYMGR_SemLock();
    for(l_index = 0; l_index < NAV_MAX_DISC_SESSIONS; l_index++ )
    {
        if(NAV_FALSE == l_disc_session[l_index].in_use)
        {
            (void)NAV_DISCOVERYMGR_SetDefaultSessionParams(&(l_disc_session[l_index]));
            l_disc_session[l_index].in_use = NAV_TRUE;
            l_disc_session[l_index].session_id = (NAV_SESSION_MASK | l_index);
            p_session = &(l_disc_session[l_index]);
            break;
        }
    }
    NAV_DISCOVERYMGR_SemUnLock();
    return p_session;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetSessionByHandle
 *
 ******************************************************************************/
/*!
 *     \brief This function decodes the session handle passed and returns the address of
 *              the session slot alloted.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If session is valid
 *                           2. NAV_STATUS_NOT_OK - If the session is invalid.
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_GetSessionByHandle(NAV_OPERATION_HANDLE session_handle,
                                                   NAV_DISC_SESSION **p_session)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_ULONG session_index = NAV_INVALID_INDEX;

    if(NAV_TRUE == NAV_DISCOVERYMGR_IsValidSessionHandle(session_handle))
    {
        session_index = NAV_DISCOVERYMGR_GetDecodedHandle(session_handle);

        NAV_DISCOVERYMGR_SemLock();
        if( NAV_TRUE == (l_disc_session[session_index].in_use))
        {
            *p_session = &(l_disc_session[session_index]);
            nav_status = NAV_STATUS_OK;
        }
        NAV_DISCOVERYMGR_SemUnLock();
    }
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetSessionByTmrHandle
 *
 ******************************************************************************/
/*!
 *     \brief This function used to get the session hadl given the timer handle.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If able to get the timer handle
 *                           2. NAV_STATUS_NOT_OK - If unable to get the timer handle
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_GetSessionByTmrHandle(NAV_TMR_HDL   tmr_hdl,
                                                      NAV_DISC_SESSION **p_session)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_USHORT l_index =0;

    NAV_DISCOVERYMGR_SemLock();
    for(l_index = 0; l_index < NAV_MAX_DISC_SESSIONS; l_index++)
    {
        if((tmr_hdl == l_disc_session[l_index].tmr_hdl) &&
           (NAV_TRUE == l_disc_session[l_index].in_use))
        {
            *p_session = &(l_disc_session[l_index]);
            nav_status = NAV_STATUS_OK;
            break;
        }
    }
    NAV_DISCOVERYMGR_SemUnLock();

    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetSessionByClntHandle
 *
 ******************************************************************************/
/*!
 *     \brief : This function decodes and returns the discovery session handle
 *
 *     \param[in]:  SSM_UPNP_ClientHdl - UPNP Wrapper Client Handle
 *                  NAV_DISC_SESSION  **- Pointer address of the discovery session
 *
 *     \return :
 *                  NAV_STATUS_OK : On success
 *                  NAV_STATUS_NOT_OK : On failure
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_GetSessionByClntHandle(NAV_OPERATION_HANDLE client_handle,
                                                 NAV_DISC_SESSION **session_handle)
{
    NAV_API_STATUS nav_status = NAV_STATUS_INVALID_PARAMS;
    NAV_USHORT l_index = 0;

    if(NULL != session_handle)
    {
        nav_status = NAV_STATUS_NOT_OK;
        NAV_DISCOVERYMGR_SemLock();
        for(l_index = 0; l_index < NAV_MAX_DISC_SESSIONS; l_index++)
        {
            if( (NAV_TRUE == l_disc_session[l_index].in_use) &&
                (client_handle == l_disc_session[l_index].upnp_instance))
            {
                *session_handle = &(l_disc_session[l_index]);
                nav_status = NAV_STATUS_OK;
                break;
            }
        }
        NAV_DISCOVERYMGR_SemUnLock();
    }
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetSessionByDeviceListIdx
 *
 ******************************************************************************/
/*!
 *     \brief This function used to get the session info, which points to the
 *            given the device list index. It will return immediatly when it finds
 *            the first match. If there are mnore than one sessions pointing to
 *            same session handle the rest will be ignored.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If able to get the session info
 *                           2. NAV_STATUS_NOT_OK - else
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_GetSessionByDeviceListIdx(NAV_USHORT disc_session_index,
                                                      NAV_DISC_SESSION **p_session)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_ULONG session_idx = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_GetSessionByDeviceListIdx");

    NAV_DISCOVERYMGR_SemLock();

    for(session_idx = 0 ; session_idx < NAV_MAX_DISC_SESSIONS; session_idx++)
    {
        if (disc_session_index == l_disc_session[session_idx].global_dev_list_indx[0] ||
            disc_session_index == l_disc_session[session_idx].global_dev_list_indx[1])
        {
            *p_session = &(l_disc_session[session_idx]);
            nav_status = NAV_STATUS_OK;
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"session_id[0x%x]", l_disc_session[session_idx].session_id));
            break;
        }
    }

    NAV_DISCOVERYMGR_SemUnLock();

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"nav_status[%d]", nav_status));

    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : get_max_num_devices
 *
 ******************************************************************************/
/*!
 *     \brief : This function gets the maximum number devices for that session
 *
 *     \param[in]:  NAV_DISC_SESSION  **- Pointer address of the discovery session
 *
 *     \return :
 *                  number of devices for particular session
 ******************************************************************************/
NAV_UBYTE get_max_num_devices(NAV_DISC_SESSION *session_handle)
{
    NAV_DEVICE_MONITORED type_of_devices = NAV_DMS_MEDIASHARE;

    type_of_devices = NAV_DISCOVERYMGR_GetDevFilters(session_handle->session_parameters);

    if(NAV_DMS_MRDVR ==  type_of_devices)
        return NAV_MAX_MRDVR_DEVICES;
    else
        return NAV_MAX_MEDIASHARE_DEVICES;
}


/*******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_SemLock
 *
 *******************************************************************************/
/*!
 *  \brief    :
 *
 *  \param[in]: None
 *
 *  \return   :
 *******************************************************************************/
static void NAV_DISCOVERYMGR_SemLock(void)
{
    NAV_UBYTE  error_flag;
    NAV_Lock(disc_sync_sem, OS_NO_TIMEOUT, &error_flag);
}

/*******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_SemUnLock
 *
 *******************************************************************************/
/*!
 *  \brief    :
 *
 *  \param[in]: None
 *
 *  \return   :
 *******************************************************************************/
static void NAV_DISCOVERYMGR_SemUnLock(void)
{
    (void)NAV_UnLock(disc_sync_sem);
}

static NAV_API_STATUS NAV_DISCOVERYMGR_DestroyDiscoverySessionPBag(NAV_DISC_SESSION * p_session)
{/*CQ01461654*/
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_DestroyDiscoverySessionPBag");

    if(PARAMBAG_INVALID_HANDLE != p_session->session_parameters)
    {
        if(PARAMBAG_STATUS_OK != PARAMBAG_API_ParameterBagDestroy(p_session->session_parameters))
        {
            nav_status = NAV_STATUS_NOT_OK;
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL, "Failed to destory Discovery Sesssion Config PBag"));
        }
        else
        {
            p_session->session_parameters = PARAMBAG_INVALID_HANDLE;
        }
    }
    return nav_status;
}

static NAV_API_STATUS NAV_DISCOVERYMGR_CancelTimerAlarm(NAV_DISC_SESSION * p_session)
{/*CQ01461654*/
    NAV_PORT_CancelAlarm(p_session->tmr_hdl);
    p_session->tmr_hdl = NULL;

    return NAV_STATUS_OK;
}

static NAV_API_STATUS NAV_DISCOVERYMGR_DestroyControlPointByMonitorMode(NAV_DEVICE_MONITORED monitor_mode)
{/*CQ01461654*/
    NAV_OPERATION_HANDLE cp_handle = NAV_INVALID_HANDLE;
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_DestroyControlPointByMonitorMode");

    cp_handle = NAV_DISCOVERYMGR_GetControlPointHandle(monitor_mode);
    if(NAV_INVALID_HANDLE != cp_handle)
    {
        NAV_DISCOVERYMGR_DeInitControlPoint(cp_handle, monitor_mode);
    }
    else
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Control Point Instance is already Destroyed..."));
    }
    return NAV_STATUS_OK;
}

