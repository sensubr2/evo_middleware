/*

    Copyright (c) NDS Limited 2013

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
#include "ucos.h"

/*xtv include include */
#include "xtvtypes.h"
#include "uplayer.h"

    /* ANSI includes */
#include "type.h"
#include "apitype.h"
#include "apievent.h"
#include "apixdbg.h"


#include "stdint.h"
#include "ssm_upnp.h" /*for hnsm_client.h*/
#include "systemutil_xml.h"
#include "apitype.h"
#include "parambagtypes.h"
#include "parambagapi.h"


#include "navitypes.h"
#include "naviapi.h"
#include "content_util.h"

#include "coredbg.h"
#include "coretask.h"

#include "ssm_upnp_client.h"

/*cmcf include */
#include "system_common.h"
#include "systemutil_common.h"
#include "systemstring.h"
#include "ca_core.h"
#include "cmi_cmm.h"

#include "device.h"
#include "apisvm.h"

#include "hnsm_api.h"
#include "hnsm_common.h"
#include "svmhnsm.h"

#include "systemalarm.h"
#include "hnsm_internal.h"
#include "hnsm_xml.h"
#include "hnsm_client.h"
#include "hnsm_log.h"

#include "svmhnsm.h"
#include "hnsm_clnt_avt.h"
#include "hnsm_clnt_cm.h"
#include "hnsm_clnt_session.h"
#include "hnsm_clnt_util.h"
#include "hnsm_mem.h"
#include "hnsm_clnt_bms.h"
#include "hnsm_clnt_svm.h"

#ifdef  ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

/**/
extern BOOLEAN VGSS_IsVGSessionOpened(XCONNECTION xconnection);
static NAV_OPERATION_HANDLE f_hnsmc_gateway_discovery_observer_hdl = NAV_INVALID_HANDLE;

static SSM_UPNP_ClientHdl f_hnsmc_ssm_upnp_client_hdl = SSM_UPNP_CLIENT_HANDLE_INVALID;


static HNSMC_devices f_hnsmc_devices[HNSMC_MAX_REMOTE_DEVICES];

#define VALIDATEDEVICE(device)    if(device >= HNSMC_MAX_REMOTE_DEVICES) { return;}
#define HNSMC_MAX_STATE_VARIABLES   3

/***********STATIC FUCNTION DECLARATIONS START******************/
static void HNSM_SubscribeDeviceForEventing(
                                            _HNSM_IN_ ULONG device_indx,
                                            _HNSM_IN_ ULONG upnp_wrap_client_handle,
                                            _HNSM_IN_ SSM_UPNP_ServiceHdl device_service_handle);

static void HNSMC_UpnpStateVariableUpdateCallback(
                                             _HNSM_IN_ SSM_UPNP_ClientHdl client_handle,
                                             _HNSM_IN_ SSM_UPNP_ServiceHdl service_handle,
                                             _HNSM_IN_ SSM_UPNP_UserTag user_tag,
                                             _HNSM_IN_ size_t num_var,
                                             _HNSM_IN_ SYSTEMUTIL_XML_Document_t values);

static STATUS HNSMC_Devices_Init(void);

static STATUS HNSMC_NavDiscovery_Observer_Register(void);

static STATUS HNSMC_SSM_UPNP_Client_Register(void);

static HNSM_INT_STATUS HNSMC_SessionInitialize(
                                        _HNSM_IN_ HNSMC_Session *pThis,
                                        _HNSM_IN_ HNSMC_SSN_CREATE_PARAMS* session_params);

static void HNSMC_AllocateDevice(
                                _HNSM_IN_ NAV_PARTIAL_DEVICE_INFO* partial_device_info);

static HNSM_INT_STATUS HNSMC_PerformStreamFromHTTPJobDestroy(
                                                _HNSM_IN_ HNSMC_Session* hnsmc_session);

HNSM_INT_STATUS HNSMC_PerformStreamFromHTTPJobStart(
                                    _HNSM_IN_ HNSMC_Session* hnsmc_session,
                                    _HNSM_IN_ HNSMC_STREAM_FROM_HTTP_SSN_START_PARAMS* ssn_start_params);

HNSM_INT_STATUS HNSMC_PerformStreamFromHTTPJobCreate(
                                                        _HNSM_IN_ HNSMC_SESSION_HANDLE ssn_handle);

static void HNSMC_HandleUpnpActionResult(
                                         _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload);

static void HNSMC_HandleUpnpStateVariableChange(
                                            _HNSM_IN_ const HNSMC_UPNP_STATE_CHANGE_PAYLOAD *payload);

static HNSM_INT_STATUS HNSMC_StreamFromHttpSessionCreateParamsValidation(
                                                _HNSM_IN_ HNSMC_STREAM_FROM_HTTP_SSN_CREATE_PARAMS* ssn_create_params);

static void HNSMC_StopSession(
                            _HNSM_IN_ HNSMC_SESSION_GENERIC_PAYLOAD* ssn_stop_pl);
#if 0
static HNSM_INT_STATUS HNSMC_ValidateUpnpStateVariableChangeInputParams(
                                            _HNSM_IN_ const HNSMC_UPNP_STATE_CHANGE_PAYLOAD *payload);
#endif

static SYSTEM_STATUS HNSMC_FreeStateVariableArr(
                                        _HNSM_IN_ HNSM_XML_VariableState variable_state_arr[],
                                        _HNSM_IN_ ULONG num_var);

static void HNSMC_ProcessUpnpActionResult(
                                _HNSM_IN_ HNSM_XML_ActionType action_type,
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session);

static void HNSMC_DeviceRemoved(_HNSM_IN_ ULONG device_number);

inline static NAV_OPERATION_HANDLE getHNSMC_GatewayDiscObserverHandle(void);

static void HNSMC_HandleDeviceList(void);

static void HNSMC_PrintDevices(void);

static void HNSMC_SendEitPFToSVM(HNSMC_Session* hnsmc_session);

static void HNSMC_RemoveAllDevices(void);

void HNSMC_HandleSSMError(_HNSM_IN_ LONG error_code,  _HNSM_IN_OUT_ HNSMC_Session *session);

static void HNSMC_HandleSTBOpMode(OPERATING_MODES *mode);

static void HNSMC_HandleTransportStateStoppedWithException(
                                                    _HNSM_IN_ HNSMC_Session *hnsmc_session,
                                                    _HNSM_IN_ SYSTEM_EXCEPTION_Type exception);

/*TODO: remove below; put for testing*/
//ULONG last_action;

/***********************STATIC FUCNTION DECLARATIONS END**********************/

/****************************************************************************
*
*  Function Name:  HNSM_SubscribeDeviceForEventing
*  Description     :  Subscribes for events with SSM UPNP for a given device; Once subscribed successfully,
*               HSNM will be able to receive any last change event notifications arising from the device;
*  Parameters    :  device_indx: Index of the device for which last cahnge events should be notified.
*               upnp_wrap_client_handle: handle of the SSM UPNP client as recevied when module is registered with SSM
*                   UPNP as a client to its fucntionalities; Currently, navigator client handle is being used.
*               device_service_handle: This is the UPNP service handle for a device for which HNSM is interested to know
*                   any last change events.
*  Returns          : None
*****************************************************************************/
static void HNSM_SubscribeDeviceForEventing(
                                                    _HNSM_IN_ ULONG device_indx,
                                                    _HNSM_IN_ ULONG     upnp_wrap_client_handle,
                                                    _HNSM_IN_ SSM_UPNP_ServiceHdl device_service_handle)
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSM_SubscribeDeviceForEventing");

    sys_status = SSM_UPNP_Client_SubscribeServiceEvents(
                                    upnp_wrap_client_handle,
                                    device_service_handle,
                                    device_indx, /* device_index will serve as our user_tag */
                                    HNSMC_UpnpStateVariableUpdateCallback);

    if (sys_status != SSM_UPNP_STATUS_OK)
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SSM_UPNP_Client_SubscribeServiceEvents FAILED"));
    }
}


/****************************************************************************
*  Function Name:  HNSMC_GetSessionPropertiesCallBackFn
*  Description     :This is a callback funciton invoked when the results for a call  to NAVIGATOR_API_GetSessionProperties
*               is available. This executes in callers context adn later on message is piosted to HNSM with result data
*               in the payload.
*  Parameters    :              session_type:
*  Returns          : NAV_API_STATUS
*
*****************************************************************************/
NAV_API_STATUS  HNSMC_GetSessionPropertiesCallBackFn(
                                        _HNSM_IN_ NAV_SESSION_TYPE session_type,
                                        _HNSM_IN_ NAV_OPERATION_HANDLE  session_handle,
                                        _HNSM_IN_ NAV_SESSION_PROPERTY *properties,
                                        _HNSM_IN_ NAV_USHORT num_properties_requested)
{
    HNSMC_SESSION_PROPERTIES_PAYLOAD session_prop_pl;

    HNSM_DECLARE_FUNCTION("HNSMC_GetSessionPropertiesCallBackFn");
    HNSM_LOG_FN_ENTRY();

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,
        "Callback received for Session Properties for discovery sessiion handle[%x], session property[%x]"
        "session_type[%x], num_properties_requested[%x]",
        session_handle,
        properties->type,
        session_type,
        num_properties_requested));

    session_prop_pl.session_type = session_type;
    session_prop_pl.properties = properties;
    session_prop_pl.num_properties_requested = num_properties_requested;
    session_prop_pl.session_handle = session_handle;

    if(HNSM_INT_STATUS_ASYNC != HNSM_SendMessage(
                                (HNSM_EVENT)HNSMC_EV_SESSION_PROPERTIES,
                                &session_prop_pl,
                                sizeof(HNSMC_SESSION_PROPERTIES_PAYLOAD)))
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,
            "Sending HNSMC_EV_SESSION_PROPERTIES failed for session handle[%x] and property type[%x] ",
            session_handle,
            properties->type));
    }

    HNSM_LOG_FN_EXIT();

    return NAV_STATUS_OK;
}




NAV_API_STATUS  HNSMC_GetSessionPropertiesDummyCallBackFn
                                         (NAV_SESSION_TYPE session_type,
                                          NAV_OPERATION_HANDLE  session_handle,
                                          NAV_SESSION_PROPERTY *properties,
                                          NAV_USHORT num_properties_requested)
{
    return NAV_STATUS_OK;
    /*Dummy function becuse nav doesnot allow nULL as a callback funciton paramter*/
}

/****************************************************************************
*
*  Function Name:  HNSMC_RemoveAllDevices
*  Description   :    is called when MGW is removed from the network.does the clean up job.
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_RemoveAllDevices(void)
{
    uint32_t dev_indx = 0;

    HNSM_DECLARE_FUNCTION("HNSMC_RemoveAllDevices");
    HNSM_LOG_FN_ENTRY();

    for(; dev_indx < HNSMC_MAX_REMOTE_DEVICES; dev_indx++)
    {
        /*Note same device can be used to maintain multiple session .
           So all the seesion has to be notified as errror*/
        HNSMC_NotifySessionErrorForDeviceUDN(f_hnsmc_devices[dev_indx].device_udn);

        f_hnsmc_devices[dev_indx].device_CM_service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
        f_hnsmc_devices[dev_indx].device_AVT_service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
        f_hnsmc_devices[dev_indx].device_BMS_service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
        memset(f_hnsmc_devices[dev_indx].device_udn, 0, HNSM_UPNP_DEVICE_UDN_LEN);
        memset(f_hnsmc_devices[dev_indx].device_ip_address, 0, HNSM_MAX_IP_LEN);
        f_hnsmc_devices[dev_indx].device_unique_id = HNSM_INVALID_DEVICE_UNIQUE_ID;
    }
    HNSM_LOG_FN_EXIT();
}

/****************************************************************************
*
*  Function Name:  HNSMC_DeviceRemoved
*  Description   :    is called when MGW is removed from the network.does the clean up job.
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_DeviceRemoved (_HNSM_IN_ ULONG  device_number)
{

    uint32_t dev_indx = 0;

    HNSM_DECLARE_FUNCTION("HNSMC_DeviceRemoved");
    HNSM_LOG_FN_ENTRY();

    HNSMC_PrintDevices();

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," device No:%d ", device_number));

    for(; dev_indx < HNSMC_MAX_REMOTE_DEVICES; dev_indx++)
    {
        if (f_hnsmc_devices[dev_indx].device_unique_id == device_number)
        {
            /*Note same device can be used to maintain multiple session .
               So all the seesion has to be notified as errror*/
              HNSMC_NotifySessionErrorAndMGWDisconnectedForDeviceUDN(f_hnsmc_devices[dev_indx].device_udn);

            f_hnsmc_devices[dev_indx].device_CM_service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
            f_hnsmc_devices[dev_indx].device_AVT_service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
            f_hnsmc_devices[dev_indx].device_BMS_service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
            memset(f_hnsmc_devices[dev_indx].device_udn, 0, HNSM_UPNP_DEVICE_UDN_LEN);
            memset(f_hnsmc_devices[dev_indx].device_ip_address, 0, HNSM_MAX_IP_LEN);
            f_hnsmc_devices[dev_indx].device_unique_id = HNSM_INVALID_DEVICE_UNIQUE_ID;
            break;
        }
    }

    HNSM_LOG_FN_EXIT();

}
/****************************************************************************
*  Function Name:  HNSMC_NewDevice
*  Description   : Gets Partial Information about the new device Added
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_NewDevice (ULONG device_number)
{
    NAV_SESSION_PROPERTY nav_session_property;
    NAV_DEVICE_INFO_REQUEST  device_info_req = {0};
    NAV_PARTIAL_DEVICE_INFO* partial_device_info = NULL;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_NewDevice");
    HNSM_LOG_FN_ENTRY();
    /*Allocating memory from heap because partial dev info is a huge structure; dont want to allocate from stack*/
    if(NULL == (partial_device_info = (NAV_PARTIAL_DEVICE_INFO*)HNSM_Mem_Alloc(
                                                                        sizeof(NAV_PARTIAL_DEVICE_INFO))))
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"!!!!! Memory allocation failed - [device_info_req->application_mem]"));
    }
    else
    {
        /*NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST is SYNC so allot local memory*/
        device_info_req.device_number      = (NAV_USHORT)device_number;
        device_info_req.type_of_request    = NAV_DEVICE_INFO_PARTIAL;
        device_info_req.application_mem.allocated_memory = partial_device_info;
        device_info_req.application_mem.allocate_size = sizeof(NAV_PARTIAL_DEVICE_INFO);

        memset(&nav_session_property, 0x00, sizeof(NAV_SESSION_PROPERTY));

        nav_session_property.type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
        nav_session_property.data.aggr_data.data = &device_info_req;
        nav_session_property.data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST);

        nav_status = NAVIGATOR_API_GetSessionProperties(
                                                NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                getHNSMC_GatewayDiscObserverHandle(),
                                                &nav_session_property,
                                                1,
                                                HNSMC_GetSessionPropertiesDummyCallBackFn);

        /* get device information for discovery handle; capturing the return status */
        /*Not expecting ASYNC status as querying partail dev info ius synchoronous retrieval */
        if(NAV_STATUS_OK != nav_status)
        {
            /*jusyt put forward the error log; anyways recoveyr cannot be performed*/
        }
        else
        {
            HNSMC_AllocateDevice(partial_device_info);
            HNSM_SubscribeDeviceForEventing(device_number, partial_device_info->upnp_wrap_client_handle, partial_device_info->avt_service_handle);
            HNSM_SubscribeDeviceForEventing(device_number, partial_device_info->upnp_wrap_client_handle, partial_device_info->bms_service_handle);
        }

        (void)HNSM_Mem_Free(partial_device_info);
    }
    HNSM_LOG_FN_EXIT();
}

/****************************************************************************
*
*  Function Name:  HNSMC_NotifyDeviceStatusCB
*  Description   :Callback from Navigator about Device Status
*  Parameters    :
*  Returns       : NAV_API_STATUS
*
*****************************************************************************/
static NAV_API_STATUS HNSMC_NotifyDeviceStatusCB(
                                _HNSM_IN_  NAV_OPERATION_HANDLE  discovery_session_handle,
                                _HNSM_IN_  NAV_ULONG device_number,
                                _HNSM_IN_  NAV_DEVICE_NOTIFY_TYPE ntfy_type,
                                _HNSM_IN_  NAV_API_TYPE api_type,
                                _HNSM_IN_  NAV_USHORT upnp_error_code)
{
    HNSMC_DEVICE_STATUS_UPDATE_PAYLOAD dev_status_update_pl;
    HNSM_DECLARE_FUNCTION("HNSMC_NotifyDeviceStatusCB");
    HNSM_LOG_FN_ENTRY();

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"New device status notified from navigator for discovery sessiion handle[%x], \
        device number[%x]"
        "notify type:[%x], api type[%x], pnp error code[%x]",
        discovery_session_handle,
        device_number,
        ntfy_type,
        api_type,
        upnp_error_code));

    dev_status_update_pl.api_type = api_type;
    dev_status_update_pl.device_number = device_number;
    dev_status_update_pl.discovery_session_handle = discovery_session_handle;
    dev_status_update_pl.ntfy_type = ntfy_type;
    dev_status_update_pl.upnp_error_code = upnp_error_code;

    if(HNSM_INT_STATUS_ASYNC != HNSM_SendMessage(
                                (HNSM_EVENT)HNSMC_EV_DEVICE_STATUS_UPDATE,
                                &dev_status_update_pl,
                                sizeof(HNSMC_DEVICE_STATUS_UPDATE_PAYLOAD)))
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,
            "Sending HNSMC_EV_DEVICE_STATUS_UPDATE failed for dev number[%x] and notify type[%x] "
            "with status [%x]",
            device_number,
            ntfy_type));
    }

    HNSM_LOG_FN_EXIT();

    return NAV_STATUS_OK;
}
/****************************************************************************
*
*  Function Name:  HNSMC_RetrieveDevices
*  Description   : Retrieves Information about the device
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
void HNSMC_RetrieveDevices(uint32_t num_of_devices)
{
    NAV_DEVICE_LIST_REQUEST* pDevice_list_req = NULL;
    NAV_SESSION_PROPERTY*  psession_properties = NULL;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_RetrieveDevices");
    HNSM_LOG_FN_ENTRY();

    if(NULL == (pDevice_list_req = (NAV_DEVICE_LIST_REQUEST*)HNSM_Mem_Alloc(sizeof(NAV_DEVICE_LIST_REQUEST))))
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"!!!!! Memory allocation failed - [pDevice_list_req]"));
    }
    else if(NULL == (pDevice_list_req->application_mem.allocated_memory =
                        (void*)HNSM_Mem_Alloc(sizeof(NAV_PARTIAL_DEVICE_INFO) * num_of_devices)))
    {
        HNSM_LOG_FATAL((
                HNSM_TRACE_INFO_FATAL,
                "!!!!! Memory allocation failed - [pDevice_list_req->application_mem.allocated_memory]"));

        HNSM_Mem_Free(pDevice_list_req);
    }
    else if(NULL == (psession_properties = (NAV_SESSION_PROPERTY  *)HNSM_Mem_Alloc(sizeof(NAV_SESSION_PROPERTY))))
    {
        HNSM_LOG_FATAL((
                    HNSM_TRACE_INFO_FATAL,
                    "!!!!! Memory allocation failed - [psession_properties]"));

        HNSM_Mem_Free(pDevice_list_req->application_mem.allocated_memory);
        HNSM_Mem_Free(pDevice_list_req);
    }
    else
    {
        pDevice_list_req->starting_index = 0;
        pDevice_list_req->requested_count = (NAV_USHORT)num_of_devices;
        pDevice_list_req->type_of_request = NAV_DEVICE_INFO_PARTIAL;

        pDevice_list_req->application_mem.allocate_size
                                            = sizeof(NAV_PARTIAL_DEVICE_INFO) * num_of_devices;

        memset(psession_properties, 0x00, sizeof(NAV_SESSION_PROPERTY));

        psession_properties->type  = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST;
        psession_properties->data.aggr_data.data         = pDevice_list_req;
        psession_properties->data.aggr_data.data_len     = sizeof(NAV_DEVICE_LIST_REQUEST);

        nav_status = NAVIGATOR_API_GetSessionProperties(
                                                    NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                    f_hnsmc_gateway_discovery_observer_hdl,
                                                    psession_properties,
                                                    1,
                                                    HNSMC_GetSessionPropertiesCallBackFn);

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,
                    "NAVIGATOR_API_GetSessionProperties, navigator_status:[%u], session rpoperties query status[%d]",
                    nav_status,
                    psession_properties->status));

        /*ASYNC CALL*/
        if((nav_status == NAV_STATUS_ASYNC) &&
            (psession_properties->status == NAV_QUERY_STATUS_ASYNC))
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Request to retrieve devices is sent to Navigator ; Wait for Callback"));
        }
    }
    HNSM_LOG_FN_EXIT();
}


/****************************************************************************
*
*  Function Name:  HNSMC_HandleDeviceList
*  Description   :Retrives the list from Navigator if the count is more than 0
*  Parameters    :
*  Returns       : void
*
*****************************************************************************/
static void HNSMC_HandleDeviceList(void)
{
    uint32_t num_of_devices = 0;
    NAV_SESSION_PROPERTY*  psession_properties = NULL;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_HandleDeviceList");
    HNSM_LOG_FN_ENTRY();

    if(NULL == (psession_properties = (NAV_SESSION_PROPERTY *)HNSM_Mem_Alloc(
                                                                sizeof(NAV_SESSION_PROPERTY))))
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"Memory allocation failure for NAV sesison rpoperty structure"));
    }
    else
    {
        memset(psession_properties, 0x00, sizeof(NAV_SESSION_PROPERTY));

        psession_properties->type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_COUNT;

        nav_status = NAVIGATOR_API_GetSessionProperties(
                                                    NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                    f_hnsmc_gateway_discovery_observer_hdl,
                                                    psession_properties,
                                                    1,
                                                    HNSMC_GetSessionPropertiesDummyCallBackFn);
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,
                    "NAVIGATOR_API_GetSessionProperties, navigator_status:[%u], session rpoperties query status[%d]",
                    nav_status,
                    psession_properties->status));

        if((nav_status == NAV_STATUS_OK)  &&
            (psession_properties->status == NAV_QUERY_STATUS_OK))
        {
            /*SYNC calls*/
            num_of_devices = psession_properties->data.int_value;

            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,
                        "Num of devices found already[%d]", num_of_devices));
        }

        /*Free up the memory here itself*/
        HNSM_Mem_Free(psession_properties);
    }

    /*SYNC call; should be getting number of devices here*/
    if(num_of_devices > 0)
    {
        HNSMC_RetrieveDevices(num_of_devices);
    }

    HNSM_LOG_FN_EXIT();
}



/****************************************************************************
*
*  Function Name:  HNSMC_HandleSessionPropertiesNotification
*  Description   :Add Information about the device and Subscribe Device for
*                 any Change with SSM
*  Parameters    :
*  Returns       : void
*
*****************************************************************************/
static void HNSMC_HandleSessionPropertiesNotification(
                                            _HNSM_IN_ const HNSMC_SESSION_PROPERTIES_PAYLOAD *payload)
{
    NAV_DEVICE_LIST_REQUEST* pDev_list_req = NULL;
    uint32_t device_indx = 0;
    NAV_PARTIAL_DEVICE_INFO* pPartial_dev_info;

    HNSM_DECLARE_FUNCTION("HNSMC_HandleSessionPropertiesNotification");
    HNSM_LOG_FN_ENTRY();
    /*ASYNC*/
    if(payload->properties->type == NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_LIST_REQUEST)
    {
        pDev_list_req = (NAV_DEVICE_LIST_REQUEST*)payload->properties->data.aggr_data.data;

        pPartial_dev_info = pDev_list_req->application_mem.allocated_memory;

        for(device_indx = 0; device_indx < pDev_list_req->requested_count; device_indx++)
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Going to rAdd the device to HNSM devices: device number[%d], device udn[%s]"
                            "dev_ip_address[%s], act handle[%x], cm handle[%x], upnp wrap clienthandle[%x]",
                            pPartial_dev_info[device_indx].device_number,
                            pPartial_dev_info[device_indx].udn,
                            pPartial_dev_info[device_indx].dev_ip_address,
                            pPartial_dev_info[device_indx].avt_service_handle,
                            pPartial_dev_info[device_indx].cm_service_handle,
                            pPartial_dev_info[device_indx].upnp_wrap_client_handle));

            HNSMC_AllocateDevice(&pPartial_dev_info[device_indx]);
            HNSM_SubscribeDeviceForEventing(pPartial_dev_info[device_indx].device_number, pPartial_dev_info[device_indx].upnp_wrap_client_handle, pPartial_dev_info[device_indx].avt_service_handle);
            pPartial_dev_info++;
        }

        HNSM_Mem_Free(pDev_list_req->application_mem.allocated_memory);
        HNSM_Mem_Free(pDev_list_req);
    }
    else
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Not implemented: Type of property reuqest:[%d]",
                    payload->properties->type));
    }

    HNSM_Mem_Free(payload->properties);

    HNSM_LOG_FN_EXIT();
}
/****************************************************************************
*
*  Function Name:  HNSMC_HandleDeviceStatusUpdateNotification
*  Description   :  Handles the device Status Updates
*  Parameters    :
*  Returns       : void
*
*****************************************************************************/
static void HNSMC_HandleDeviceStatusUpdateNotification(
                                            _HNSM_IN_ const HNSMC_DEVICE_STATUS_UPDATE_PAYLOAD *payload)
{
    HNSM_DECLARE_FUNCTION("HNSMC_HandleDeviceStatusUpdateNotification");
    HNSM_LOG_FN_ENTRY();

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Dsevice update Notification for handle[%x], intended handle[%x] notify type[%x]",
        payload->discovery_session_handle,
        f_hnsmc_gateway_discovery_observer_hdl,
        payload->ntfy_type));

    if(payload->discovery_session_handle == f_hnsmc_gateway_discovery_observer_hdl)
    {
        switch(payload->ntfy_type)
        {
            case NAV_DEV_ADDED_COMPATIBLE:
                HNSMC_NewDevice(payload->device_number);
                break;
            case NAV_DEV_REMOVED:
                HNSMC_DeviceRemoved(payload->device_number);
                break;
            case NAV_DEV_RETRIEVE_LIST:
                HNSMC_HandleDeviceList();
                //HNSMC_DeviceRetrieveList();
                break;
            case NAV_DEV_DISCOVERY_TIMEOUT:
            case NAV_DEV_DISCOVERY_FAILED:
            case NAV_DEV_DISCOVERY_STOPPED:
            case NAV_DEV_UPDATE:
                break;
        }
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Discovery session handle on which update is recieved[%x] doesnot match with expected[%x]",
            payload->discovery_session_handle,
            f_hnsmc_gateway_discovery_observer_hdl));
    }
    HNSM_LOG_FN_EXIT();

}

/****************************************************************************
*
*  Function Name:  HNSMC_HandleDiscoverySessionUpdateNotification
*  Description   : Handles Discovery Status Updates from the Navigator
*  Parameters    :
*  Returns       : void
*
*****************************************************************************/
static void HNSMC_HandleDiscoverySessionUpdateNotification(
                                            _HNSM_IN_ const HNSMC_DISCOVERY_SESSION_UPDATE_PAYLOAD *payload)

{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_HandleDiscoverySessionUpdateNotification");
    HNSM_LOG_FN_ENTRY();

    if(payload->disc_session_status == NAV_DISC_SESSION_ADDED)
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Discodery session for media gateway device is started"));

        if(f_hnsmc_gateway_discovery_observer_hdl == NAV_INVALID_HANDLE)
        {
            nav_status = NAVIGATOR_API_DeviceDiscoveryGetCloneHandle(
                                                    payload->discovery_session_handle,
                                                    &f_hnsmc_gateway_discovery_observer_hdl,
                                                    HNSMC_NotifyDeviceStatusCB);
            if((nav_status == NAV_STATUS_OK) || (nav_status == NAV_STATUS_ASYNC))
            {
                HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,
                            "Got clone handle for discovery session of MEDIA Gateway cloned handle[%x]",
                            f_hnsmc_gateway_discovery_observer_hdl));
            }
            else
            {
                HNSM_LOG_FATAL((HNSM_TRACE_INFO_INFO,
                        "FAILED getting the clone handle for discovery session \
                        of MEDIA Gateway ret status[%x]",
                        nav_status));
            }
        }
        else
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,
                    "CHECK: Discovery Clone handle is already in place: Should not have got this call again"));
        }
    }
    else if(payload->disc_session_status == NAV_DISC_SESSION_REMOVED)
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Discodery session for media gateway device is removed"));

        if(f_hnsmc_gateway_discovery_observer_hdl != NAV_INVALID_HANDLE)
        {
            /*Rermove all added devices*/
            HNSMC_RemoveAllDevices();

            nav_status = NAVIGATOR_API_DeviceDiscoveryDestroyCloneHandle(
                                        f_hnsmc_gateway_discovery_observer_hdl);

            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,
                        "Call to Destroy cloned handle[%x] returned [%x]",
                        f_hnsmc_gateway_discovery_observer_hdl,
                        nav_status));

            f_hnsmc_gateway_discovery_observer_hdl = NAV_INVALID_HANDLE;
        }
        else
        {
            HNSM_LOG_WARN((
                    HNSM_TRACE_INFO_WARN,
                    "CHECK: Discovery Clone handle is already removed: Should not have got this call again"));
        }
    }
    HNSM_LOG_FN_EXIT();
}


/****************************************************************************
*
*  Function Name:  HNSMC_NavDiscovery_Observer_CB
*  Description   :Callback From Navigator about the Dicovery Session Update
*  Parameters    :
*  Returns       : NAV_API_STATUS
*
*****************************************************************************/
static NAV_API_STATUS HNSMC_NavDiscovery_Observer_CB(
                                    _HNSM_IN_ NAV_OPERATION_HANDLE discovery_session_handle,
                                    _HNSM_IN_ NAV_DEVICE_MONITORED device_type_monitored,
                                    _HNSM_IN_ NAV_DISC_SESSION_STATUS disc_session_status)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    HNSMC_DISCOVERY_SESSION_UPDATE_PAYLOAD disc_session_update_pl;

    HNSM_DECLARE_FUNCTION("HNSMC_NavDiscovery_Observer_CB");
    HNSM_LOG_FN_ENTRY();

    disc_session_update_pl.discovery_session_handle = discovery_session_handle;
    disc_session_update_pl.disc_session_status = disc_session_status;

    /*HNSMC is only bothered of media gateway discovery session*/
    if(device_type_monitored == NAV_DMS_MEDIA_GATEWAY)
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Discovery session changes for media gateway device notifoed"));

        if(HNSM_INT_STATUS_ASYNC != HNSM_SendMessage(
                                    (HNSM_EVENT)HNSMC_EV_DISCOVERY_SESSION_UPDATE,
                                    &disc_session_update_pl,
                                    sizeof(HNSMC_DISCOVERY_SESSION_UPDATE_PAYLOAD)))
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,
                "Sending HNSMC_EV_DISCOVERY_SESSION_UPDATE failed for discovery_session_handle[%x] and disc session status[%x] "
                "with status [%x]",
                discovery_session_handle,
                disc_session_status));
        }
    }
    else
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Discovery session change notified for a device[%x] which we are not interested in; IGNORE",
            device_type_monitored));
    }

    HNSM_LOG_FN_EXIT();

    return nav_status;
}

/*TODO; since HNSMC_Init is made to return HNSM int status; achieve the same from inner funciton calls*/
/****************************************************************************
*
*  Function Name:  HNSMC_Init
*  Description   :Initialization of HNSM
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSMC_Init(void)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    HNSM_DECLARE_FUNCTION("HNSMC_Init");

    if(OK != HNSMC_SSM_UPNP_Client_Register())
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"Could not register with SSM UPNP as client"));
    }
    else if(OK != HNSMC_NavDiscovery_Observer_Register())
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"Could not register with navigator as observer to discovery changes"));
    }
    else if(OK != HNSMC_Session_Init())
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"Could not Initialize sessiion"));
    }
    else if(OK != HNSMC_Devices_Init())
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"Could not Initialize HNSM devices"));
    }
    else
    {
        hnsm_status = HNSM_INT_STATUS_OK;
    }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO,"ret status [%x]", HNSM_INT_STATUS_OK));

    return hnsm_status;
}


/****************************************************************************
*
*  Function Name:  HNSMC_Devices_Init
*  Description   :Initialization of hnsm devices structure
*  Parameters    :
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS HNSMC_Devices_Init()
{
    ULONG dev_indx = 0;

    for (dev_indx = 0u; dev_indx < HNSMC_MAX_REMOTE_DEVICES; dev_indx++)
    {
        f_hnsmc_devices[dev_indx].device_CM_service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
        f_hnsmc_devices[dev_indx].device_AVT_service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
        f_hnsmc_devices[dev_indx].device_BMS_service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
        memset(f_hnsmc_devices[dev_indx].device_udn, 0, HNSM_UPNP_DEVICE_UDN_LEN);
        memset(f_hnsmc_devices[dev_indx].device_ip_address, 0, HNSM_MAX_IP_LEN);
        f_hnsmc_devices[dev_indx].device_unique_id = HNSM_INVALID_DEVICE_UNIQUE_ID;
    }

    return OK;
}

/****************************************************************************
*
*  Function Name:  HNSMC_NavDiscovery_Observer_Register
*  Description   :Registers HNSM as an observer with Navigator
*  Parameters    :
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS HNSMC_NavDiscovery_Observer_Register()
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    HNSM_DECLARE_FUNCTION("HNSMC_NavDiscovery_Observer_Register");

    /*Register as an observer for discovery session status change and
    device status change*/
    nav_status = NAVIGATOR_API_DeviceDiscoverySetObserver(
                                            HNSMC_NavDiscovery_Observer_CB,
                                            PARAMBAG_INVALID_HANDLE);
    if(NAV_STATUS_ASYNC != nav_status)
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"HNSM could not register; AVT and CM shall not work"));
    }

    return MAP_NAVIGATOR_STATUS_TO_STATUS(nav_status);

}

/****************************************************************************
*
*  Function Name:  HNSMC_SSM_UPNP_Client_Register
*  Description   : Registers of HNSM with SSM UPNP Client
*  Parameters    :
*  Returns       : STATUS
*
*****************************************************************************/
static STATUS HNSMC_SSM_UPNP_Client_Register()
{
    SYSTEM_STATUS sys_status = SSM_UPNP_STATUS_ERROR;

    HNSM_DECLARE_FUNCTION("HNSMC_SSM_UPNP_Client_Register");

    if(SSM_UPNP_STATUS_OK != (sys_status = SSM_UPNP_Client_Create(&f_hnsmc_ssm_upnp_client_hdl)))
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"SSM_UPNP_Client_Create failure "));
    }
    /* set the UPnP action timeout */
    else if(SSM_UPNP_STATUS_OK != (sys_status = SSM_UPNP_Client_SetActionTimeout(
                                                                getHNSMC_ClientHandle(),
                                                                HNSM_UPNP_RESPONSE_TIMEOUT)))
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"SSM_UPNP_Client_SetActionTimeout failure for  lient handle[%x] ",
            getHNSMC_ClientHandle()));
    }
    /* enable the client */
    else
    {
        sys_status = SSM_UPNP_Client_Enable(getHNSMC_ClientHandle());
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"SSM_UPNP_Client_Enable status [%x] ", sys_status));
    }

    return MAP_SYSTEM_STATUS_TO_STATUS(sys_status);
}

/*Done*/
inline SSM_UPNP_ClientHdl getHNSMC_ClientHandle(void)
{
    return f_hnsmc_ssm_upnp_client_hdl;
}

inline static NAV_OPERATION_HANDLE getHNSMC_GatewayDiscObserverHandle(void)
{
    return f_hnsmc_gateway_discovery_observer_hdl;
}

/*******************************************************************************
 *
 *  Function Name : HNSMC_SessionSetParamRequest
 *  Description      :
 *
 *  Parameters    :
 *  Changes        :
 *  Returns          :
 *
 ******************************************************************************/
HNSM_INT_STATUS HNSMC_SessionSetParamRequest(
                            _HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
                            _HNSM_IN_ ULONG no_of_params,
                            _HNSM_IN_ HNSMC_PARAMETER* hnsmc_params)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    HNSMC_SESSION_SET_PARAM_PAYLOAD set_param_session_payload;

    HNSM_DECLARE_FUNCTION("HNSMC_SessionSetParamRequest");
    HNSM_LOG_FN_ENTRY();

    memset(&set_param_session_payload, 0x00, sizeof(HNSMC_SESSION_SET_PARAM_PAYLOAD));

    /*Form the payload to be posted*/
    set_param_session_payload.hnsmc_session_handle = hnsmc_session_handle;
    set_param_session_payload.no_of_params = no_of_params;
    memcpy(set_param_session_payload.hnsmc_session_params, hnsmc_params, no_of_params * sizeof(HNSMC_PARAMETER));

    if(HNSM_INT_STATUS_ASYNC != HNSM_SendMessage(
                                        (HNSM_EVENT)HNSMC_EV_SET_SESSION_PARAMS,
                                        &set_param_session_payload,
                                        sizeof(HNSMC_SESSION_SET_PARAM_PAYLOAD)))
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL, "message HNSMC_EV_SET_SESSION_PARAMS sending  failure "));
    }
    else
    {
        status = HNSM_INT_STATUS_OK;
    }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO, "status = [%x]", status));
    HNSM_LOG_FN_EXIT();

    return status;
}



/*******************************************************************************
 *
 *  Function Name : HNSMC_SessionStartRequest
 *  Description      : Sends an Event to HNSM Task to start the session
 *
 *  Parameters    :
 *  Returns          : HNSM_INT_STATUS
 *
 ******************************************************************************/
HNSM_INT_STATUS HNSMC_SessionStartRequest(
                        _HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
                        _HNSM_IN_ HNSMC_SSN_START_PARAMS* ssn_start_params)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    HNSMC_SESSION_START_PAYLOAD start_session_payload;

    HNSM_DECLARE_FUNCTION("HNSMC_SessionStartRequest");
    HNSM_LOG_FN_ENTRY();

    memset(&start_session_payload, 0x00, sizeof(HNSMC_SESSION_START_PAYLOAD));

    /*Formt he payload to be posted*/
    start_session_payload.hnsmc_session_handle = hnsmc_session_handle;
    memcpy(
        &start_session_payload.hnsmc_session_start_params,
        ssn_start_params,
        sizeof(HNSMC_SSN_START_PARAMS));

    if(HNSM_INT_STATUS_ASYNC != HNSM_SendMessage(
                                        (HNSM_EVENT)HNSMC_EV_START_SESSION,
                                        &start_session_payload,
                                        sizeof(HNSMC_SESSION_START_PAYLOAD)))
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"message HNSMC_EV_START_SESSION sending  failure "));
    }
    else
    {
        status = HNSM_INT_STATUS_OK;
    }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO,"status = [%x]", status));
    HNSM_LOG_FN_EXIT();

    return status;
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_SessionCreateRequest
*  Description   : Sends an Event to HNSM Task to create the session
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSMC_SessionCreateRequest(
                        _HNSM_IN_ HNSMC_SSN_CREATE_PARAMS* session_params,
                        _HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    HNSMC_SESSION_CREATE_PAYLOAD create_session_payload;

    HNSM_DECLARE_FUNCTION("HNSMC_SessionCreateRequest");

    create_session_payload.hnsmc_session_handle = hnsmc_session->hnsmc_session_handle;
    create_session_payload.job_type = HNSMC_JOB_STREAM_FROM_HTTP;

    if(HNSM_INT_STATUS_ASYNC != HNSM_SendMessage(
                                (HNSM_EVENT)HNSMC_EV_CREATE_SESSION,
                                &create_session_payload,
                                sizeof(create_session_payload)))
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"Message HNSMC_EV_CREATE_SESSION sending failed "));
    }
    else
    {
        status = HNSM_INT_STATUS_OK;
    }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO,"status = [%x]", status));

    return status;
}

HNSM_INT_STATUS HNSMC_SessionExecuteCommandRequest(
                            _HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
                            _HNSM_IN_ HNSMC_COMMAND_TYPE cmd_type)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    HNSMC_SESSION_COMMAND_PAYLOAD session_command_payload;
    HNSM_DECLARE_FUNCTION("HNSMC_SessionExecuteCommandRequest");
    HNSM_LOG_FN_ENTRY();
    memset(&session_command_payload, 0x00, sizeof(HNSMC_SESSION_COMMAND_PAYLOAD));
    session_command_payload.hnsmc_session_handle = hnsmc_session_handle;
    session_command_payload.hnsmc_cmd_type = cmd_type;
    if(HNSM_INT_STATUS_ASYNC != HNSM_SendMessage(
                                        (HNSM_EVENT)HNSMC_EV_EXECUTE_COMMAND,
                                        &session_command_payload,
                                        sizeof(HNSMC_SESSION_COMMAND_PAYLOAD)))
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL, "message HNSMC_EV_EXECUTE_COMMAND sending  failure "));
    }
    else
    {
        status = HNSM_INT_STATUS_OK;
    }
    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO, "status = [%x]", status));
    HNSM_LOG_FN_EXIT();
    return status;
}
/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_AllocateSession
*  Description   :Finds and Allocates a free HNSM Session
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSMC_AllocateSession(
                        _HNSM_IN_ HNSMC_SSN_CREATE_PARAMS* session_params,
                        _HNSM_OUT_ HNSMC_Session** new_session)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    HNSMC_Session* hnsmc_session = NULL;

    HNSM_DECLARE_FUNCTION("HNSMC_AllocateSession");

    if(NULL == (hnsmc_session = HNSMC_FindFreeSession()))
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"HNSMC_FindFreeSession failure "));
    }
    else if(HNSM_INT_STATUS_OK != (HNSMC_SessionInitialize(hnsmc_session, session_params)))
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"HNSMC_SessionInitialize failure "));
    }
    else
    {
        *new_session = hnsmc_session;
        status = HNSM_INT_STATUS_OK;
    }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO,"status = [%x]", status));

    return status;
}


/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_SessionInitialize
*  Description   : Initializes the session
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
static HNSM_INT_STATUS HNSMC_SessionInitialize(
                    _HNSM_IN_ HNSMC_Session *pThis,
                    _HNSM_IN_ HNSMC_SSN_CREATE_PARAMS* session_params)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    switch(session_params->job_type)
    {
        case HNSMC_JOB_STREAM_FROM_HTTP:
            status = HNSMC_InitializeStreamFromHttpSession(
                        pThis,
                        &session_params->ssn_create_params.stream_from_http_ssn_create_params);
            break;

        default:
            break;

    }

    return status;
}


/****************************************************************************
*
*  Function Name:  HNSMC_FindDeviceIndexByUDN
*  Description   : Finds the device index for the specified UDN
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
void HNSMC_FindDeviceIndexByUDN(const UBYTE device_udn[], ULONG* device_idx)
{
    ULONG dev_indx = 0U;

    for(dev_indx = 0U; dev_indx < HNSMC_MAX_REMOTE_DEVICES; dev_indx++)
    {
        if(!strncmp((const char *)f_hnsmc_devices[dev_indx].device_udn, (const char *)device_udn, HNSM_UPNP_DEVICE_UDN_LEN))
        {
            *device_idx = dev_indx;
            break;
        }
    }

    /*TODO: currently retirn first index for testing hnsm*/
    //*device_idx = 0;
}


/****************************************************************************
*
*  Function Name:  HNSMC_GetNewOrExistingEntry
*  Description   :Checks if the device with the specified UDN exists or not
*  Parameters    :
*  Returns       : ULONG
*
*****************************************************************************/
static ULONG HNSMC_GetNewOrExistingEntry(UBYTE* udn, ULONG* dev_indx)
{
    ULONG device_status = HNSMC_DEVICE_STATUS_UNDEF;
    ULONG indx = 0;

    HNSMC_FindDeviceIndexByUDN(udn, dev_indx);

    if(*dev_indx != HNSMC_INVALID_DEVICE_INDEX)
    {
        /*able to locate a device by UDN; go for returning existing entry entry*/
        device_status = HNSMC_DEVICE_STATUS_EXISTING;
    }
    else
    {
        for(indx = 0U; indx < HNSMC_MAX_REMOTE_DEVICES; indx++)
        {
            if( (f_hnsmc_devices[indx].device_BMS_service_handle == SSM_UPNP_SERVICE_HDL_INVALID) &&
                (f_hnsmc_devices[indx].device_AVT_service_handle == SSM_UPNP_SERVICE_HDL_INVALID) &&
                (f_hnsmc_devices[indx].device_CM_service_handle == SSM_UPNP_SERVICE_HDL_INVALID))
            {
                *dev_indx = indx;
                device_status = HNSMC_DEVICE_STATUS_NEW;
                break;
            }
        }
    }

    return device_status;
}

/****************************************************************************
*
*  Function Name:  HNSMC_PrintDevices
*  Description   : Prints the Print devices
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_PrintDevices(void)
{
    uint32_t dev_indx = 0;

    HNSM_DECLARE_FUNCTION("HNSMC_PrintDevices");
    HNSM_LOG_FN_ENTRY();

    for(; dev_indx < HNSMC_MAX_REMOTE_DEVICES; dev_indx++)
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Device[%x] IS device unique ID[%x], BMS handle[%x], AVT handle[%x], CM handle[%x], IP address[%s], UDN[%s]",
                    dev_indx,
                    f_hnsmc_devices[dev_indx].device_unique_id,
                    f_hnsmc_devices[dev_indx].device_BMS_service_handle,
                    f_hnsmc_devices[dev_indx].device_AVT_service_handle,
                    f_hnsmc_devices[dev_indx].device_CM_service_handle,
                    f_hnsmc_devices[dev_indx].device_ip_address,
                    f_hnsmc_devices[dev_indx].device_udn));
    }

    HNSM_LOG_FN_EXIT();
}

/****************************************************************************
*
*  Function Name:  HNSMC_UpdateExisting
*  Description   :Updates an existing entry in the device List
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_UpdateExisting(ULONG dev_indx, NAV_PARTIAL_DEVICE_INFO* partial_device_info)
{

    f_hnsmc_devices[dev_indx].device_unique_id = partial_device_info->device_number;
    f_hnsmc_devices[dev_indx].device_BMS_service_handle = partial_device_info->bms_service_handle;
    f_hnsmc_devices[dev_indx].device_AVT_service_handle = partial_device_info->avt_service_handle;
    f_hnsmc_devices[dev_indx].device_CM_service_handle = partial_device_info->cm_service_handle;
    f_hnsmc_devices[dev_indx].upnp_wrap_client_handle = partial_device_info->upnp_wrap_client_handle;
    strncpy((char *)f_hnsmc_devices[dev_indx].device_ip_address, (const char *)partial_device_info->dev_ip_address, NAV_MAX_IP_LEN);
    HNSMC_PrintDevices();
}


static void HNSMC_UpdateNew(ULONG dev_indx, NAV_PARTIAL_DEVICE_INFO* partial_device_info)
{

    f_hnsmc_devices[dev_indx].device_unique_id = partial_device_info->device_number;
    f_hnsmc_devices[dev_indx].device_BMS_service_handle = partial_device_info->bms_service_handle;
    f_hnsmc_devices[dev_indx].device_AVT_service_handle = partial_device_info->avt_service_handle;
    f_hnsmc_devices[dev_indx].device_CM_service_handle = partial_device_info->cm_service_handle;
    f_hnsmc_devices[dev_indx].upnp_wrap_client_handle = partial_device_info->upnp_wrap_client_handle;
    strncpy((char *)f_hnsmc_devices[dev_indx].device_ip_address, (const char *)partial_device_info->dev_ip_address, NAV_MAX_IP_LEN);
    strncpy((char *)f_hnsmc_devices[dev_indx].device_udn, (const char *)partial_device_info->udn, HNSM_UPNP_DEVICE_UDN_LEN);
    HNSMC_PrintDevices();
}

/****************************************************************************
*
*  Function Name:  HNSMC_AllocateDevice
*  Description   :Allocates devices
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_AllocateDevice(NAV_PARTIAL_DEVICE_INFO* partial_device_info)
{
    ULONG dev_indx = HNSMC_INVALID_DEVICE_INDEX;
    ULONG device_status = HNSMC_DEVICE_STATUS_UNDEF;

    HNSM_DECLARE_FUNCTION("HNSMC_AllocateDevice");
    HNSM_LOG_FN_ENTRY();

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Entry being looked into is UDN[%s]", partial_device_info->udn));
    device_status = HNSMC_GetNewOrExistingEntry(partial_device_info->udn, &dev_indx);

    if(device_status == HNSMC_DEVICE_STATUS_EXISTING)
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"This device already exists: UPdate the slot"));
        HNSMC_UpdateExisting(dev_indx, partial_device_info);
    }
    else if(device_status == HNSMC_DEVICE_STATUS_NEW)
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"This device is New; allocate a new slot"));
        HNSMC_UpdateNew(dev_indx, partial_device_info);
    }
    else
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"No valid entry foiund for this device"));
    }
    HNSM_LOG_FN_EXIT();
}

static HNSM_INT_STATUS HNSMC_ValidateSessionForUpdatehandling(
                                                        _HNSM_IN_ HNSMC_Session* hnsmc_session,
                                                        _HNSM_IN_ HNSMC_UPDATE_ID update_id)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    if((update_id == HNSMC_UPDATE_LICENSE)
        || (update_id == HNSMC_UPDATE_PMT)
        || (update_id == HNSMC_UPDATE_EIT_PF)
        || (update_id == HNSMC_UPDATE_CADRM_STATUS)
        || (update_id == HNSMC_UPDATE_SIGNAL_STATUS)
        || (update_id == HNSMC_UPDATE_CADRM_FINGER_PRINT)
        || (update_id == HNSMC_UPDATE_PR)
        || (update_id == HNSMC_UPDATE_ALL))

    {
        if((hnsmc_session->xconn_id != XCONNECTION_INVALID)
            && (hnsmc_session->xconn_state >= HNSM_XCONN_CONFIGURED))
        {
            hnsm_status = HNSM_INT_STATUS_OK;

           if((update_id == HNSMC_UPDATE_CADRM_FINGER_PRINT)
                && (VGSS_IsVGSessionOpened(hnsmc_session->xconn_id) == FALSE))
            {
                hnsm_status = HNSM_INT_STATUS_NOT_OK;
            }

            if((update_id == HNSMC_UPDATE_PR)
                && (hnsmc_session->xconn_state != HNSM_XCONN_RUNNING))
            {
                hnsm_status = HNSM_INT_STATUS_NOT_OK;
            }
        }
    }

    return hnsm_status;
}


static void HNSMC_CheckStreamFromHTTPPendingOperationsOnVGSession(_HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    HNSMC_STREAM_FROM_HTTP_PARAMS* job_params = NULL;

    HNSM_DECLARE_FUNCTION("HNSMC_CheckStreamFromHTTPPendingOperationsOnVGSession");

    /*Xconn must be set and should be in configured state*/
    if(HNSM_INT_STATUS_OK == HNSMC_ValidateSessionForUpdatehandling(hnsmc_session, HNSMC_UPDATE_CADRM_FINGER_PRINT))
    {
        job_params = &hnsmc_session->hnsmc_job_params.stream_from_http_job_params;

        if(job_params->ca_drm_finger_print.finger_print_status == FINGER_PRINT_ACTION_STATUS_PENDING)
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Going to set Finger print data with Core on xconn:[%x]", hnsmc_session->xconn_id));
            SVM_SetMGWFingerPrint(hnsmc_session->xconn_id, &job_params->ca_drm_finger_print);
            memset_s((void *)&job_params->ca_drm_finger_print,sizeof(HNSM_CADRM_FINGER_PRINT), 0x00, sizeof(HNSM_CADRM_FINGER_PRINT));
            job_params->ca_drm_finger_print.finger_print_status = FINGER_PRINT_ACTION_STATUS_INVALID;
        }
    }
    else
    {
        /*hold all the data; ; donot perform any action*/
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Xconn state is not proper; still hold all the updates"));
    }
}

static void HNSMC_CheckStreamFromHTTPPendingOperations(_HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    HNSMC_STREAM_FROM_HTTP_PARAMS* job_params = NULL;

    HNSM_DECLARE_FUNCTION("HNSMC_CheckStreamFromHTTPPendingOperations");

    /*Xconn must be set and shpould be in configured state*/
    if(HNSM_INT_STATUS_OK == HNSMC_ValidateSessionForUpdatehandling(hnsmc_session, HNSMC_UPDATE_ALL))
    {
        job_params = &hnsmc_session->hnsmc_job_params.stream_from_http_job_params;
        if(job_params->ca_drm_status.ca_drm_action_status == CA_DRM_ACTION_STATUS_PENDING)
        {
          SVM_SetCADRMStatus(hnsmc_session->xconn_id,&job_params->ca_drm_status);
          memset_s((void *)&job_params->ca_drm_status, sizeof(HNSM_CADRM_STATUS), 0x00, sizeof(HNSM_CADRM_STATUS));
          job_params->ca_drm_status.ca_drm_action_status = CA_DRM_ACTION_STATUS_SUCCESS;
        }

        if(job_params->mgw_status != HNSM_MGW_STATUS_UNDEF)
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Going to set signal status with Core on xconn:[%x]",
                hnsmc_session->xconn_id));

            SVM_SetMGWSignalStatus(hnsmc_session->xconn_id, job_params->mgw_status);

            job_params->mgw_status = HNSM_MGW_STATUS_UNDEF;
        }


        if(job_params->pmt_data.pmt_mem_tag != NULL)
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Going to set PMT data with Core on xconn:[%x]", hnsmc_session->xconn_id));

            if(OK != SVM_SetPMTData(hnsmc_session->xconn_id, job_params->pmt_data.pmt_mem_tag))
            {
                SVM_FreeCMMMemory(&job_params->pmt_data.pmt_mem_tag);
            }
            job_params->pmt_data.pmt_mem_tag = NULL;
        }


        if((job_params->license_data.license_id_tag != NULL)
            && (job_params->license_data.license_blob_tag != NULL))
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Going to set license with Core on xconn:[%x]", hnsmc_session->xconn_id));

            if(OK != SVM_SetLicenseData(hnsmc_session->xconn_id,
                job_params->license_data.license_id_tag,
                job_params->license_data.license_blob_tag,
                job_params->license_data.license_id_size,
                job_params->license_data.license_blob_size))
            {
                SVM_FreeCMMMemory(&job_params->license_data.license_id_tag);
                SVM_FreeCMMMemory(&job_params->license_data.license_blob_tag);
            }

            /*License information is passed to Core successfully; this is direct poitner passing; Now memory lies with Core and core
                       shall handle the resposibility for freeing; So, assign the HNSM pointers to NULL*/
            job_params->license_data.license_blob_tag = NULL;
            job_params->license_data.license_id_tag = NULL;
        }

        if((job_params->eit_pf_data.eit_pf_section_zero != NULL)
                && (job_params->eit_pf_data.eit_pf_section_one != NULL))
        {
                HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Going to set eit_pf with Core on xconn:[%x]", hnsmc_session->xconn_id));
                HNSMC_SendEitPFToSVM(hnsmc_session);
        }

        if( (job_params->pr_status.parental_rating_status == PARENTAL_RATING_ACTION_STATUS_PENDING) &&
            (hnsmc_session->xconn_state == HNSM_XCONN_RUNNING))
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"hnsmc_session->xconn_id = %d\n", hnsmc_session->xconn_id));
            SVM_SetParentalRating(hnsmc_session->xconn_id, job_params->pr_status);
            memset_s((void *)&job_params->pr_status, sizeof(HNSM_PR_STATUS), 0x00, sizeof(HNSM_PR_STATUS));
            job_params->pr_status.parental_rating_status = PARENTAL_RATING_ACTION_STATUS_SUCCESS;
        }


    }
    else
    {
        /*hold all the data; ; donot perform any action*/
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Xconn state is not proper; still hold all the updates"));
    }
}

static void HNSMC_HandleVGSessionOpenRequestInSession(
                            _HNSM_IN_ HNSMC_Session* hnsmc_session,
                            _HNSM_IN_ ULONG xconn_id)
{
    HNSM_DECLARE_FUNCTION("HNSMC_HandleVGSessionOpenRequestInSession");

    if(hnsmc_session->hnsmc_job_type == HNSMC_JOB_STREAM_FROM_HTTP)
    {
        HNSMC_CheckStreamFromHTTPPendingOperationsOnVGSession(hnsmc_session);
    }
    else
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"IGnore VG session open request for other job type", hnsmc_session->hnsmc_job_type));
    }
}


static void HNSMC_HandleXconnSetRequestInSession(
                            _HNSM_IN_ HNSMC_Session* hnsmc_session,
                            _HNSM_IN_ ULONG xconn_id)
{
    HNSM_DECLARE_FUNCTION("HNSMC_HandleXconnSetRequestInSession");

    /*Assign xconn id in session*/
    hnsmc_session->xconn_id = xconn_id;

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"XCONNM ID is set in hnsm session: xconn: [%x]", xconn_id));

    /*Update the xconn configured state if xconn is fully configured by Core*/
    hnsmc_session->xconn_state = SVMHNSM_GetXconnState(xconn_id);

    if(hnsmc_session->hnsmc_job_type == HNSMC_JOB_STREAM_FROM_HTTP)
    {
        HNSMC_CheckStreamFromHTTPPendingOperations(hnsmc_session);
    }
    else
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"XCONN ID xconn: [%x] is not XC_CONFIGURED state", xconn_id));
    }
}


static void HNSMC_SetParamInSession(_HNSM_IN_ HNSMC_Session* hnsmc_session,
                                    _HNSM_IN_ HNSMC_PARAMETER* hnsmc_param)
{
    HNSM_DECLARE_FUNCTION("HNSMC_SetParamInSession");

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Param to be set is [%x]", hnsmc_param->hnsmc_param_type));

    switch(hnsmc_param->hnsmc_param_type)
    {
        case HNSMC_PARAMETER_TYPE_XCONN_ID:
            HNSMC_HandleXconnSetRequestInSession(hnsmc_session, hnsmc_param->hnsmc_param_value.int_value);
            break;

        case HNSMC_PARAMETER_TYPE_VG_SESSION_OPENED:
            HNSMC_HandleVGSessionOpenRequestInSession(hnsmc_session, hnsmc_param->hnsmc_param_value.int_value);
            break;

        case HNSMC_PARAMETER_TYPE_GET_PLAYBACKINFO:
            {
                HNSMC_PerformGetPlaybackInfoAction(hnsmc_session);
            }
            break;

        case HNSMC_PARAMETER_TYPE_SET_SPEED:
            if(hnsmc_param->hnsmc_param_value.speed_value == 0)
                {
                    HNSMC_PerformAVTPauseAction(hnsmc_session);
                    break;
                }
            else
                {
                    hnsmc_session->ssn_start_params.ssn_start_params.stream_from_http_ssn_start_params.speed = hnsmc_param->hnsmc_param_value.speed_value;
                    HNSMC_PerformPlaySpeedChange(hnsmc_session);
                    break;
                }
        case HNSMC_PARAMETER_TYPE_SET_POSITION:
            {
                hnsmc_session->ssn_start_params.ssn_start_params.stream_from_http_ssn_start_params.origin = hnsmc_param->hnsmc_param_value.position_value.offset;
                hnsmc_session->ssn_start_params.ssn_start_params.stream_from_http_ssn_start_params.position = hnsmc_param->hnsmc_param_value.position_value.position;
                HNSMC_PerformSetPositionAction(hnsmc_session);
            }
            break;

        default:
            break;
    }
}


static void HNSMC_SetSessionParams(
                        _HNSM_IN_ HNSMC_SESSION_SET_PARAM_PAYLOAD* ssn_set_param_pl)
{
    HNSMC_Session* hnsmc_session = NULL;
    ULONG set_param_indx = 0;
    HNSMC_PARAMETER* hnsmc_param = NULL;

    HNSM_DECLARE_FUNCTION("HNSMC_SetSessionParams");
    HNSM_LOG_FN_ENTRY();

    if(NULL == (hnsmc_session = HNSMC_GetSessionByHandle(
                                ssn_set_param_pl->hnsmc_session_handle)))
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Unable to locate the session for session handle : [%x]",
            ssn_set_param_pl->hnsmc_session_handle));
    }
    else
    {
        hnsmc_param = ssn_set_param_pl->hnsmc_session_params;

        for(; set_param_indx < ssn_set_param_pl->no_of_params; set_param_indx++)
        {
            HNSMC_SetParamInSession(hnsmc_session, hnsmc_param);
        }
    }
    HNSM_LOG_FN_EXIT();
}

static void HNSMC_ExecuteCommand(_HNSM_IN_ HNSMC_SESSION_COMMAND_PAYLOAD* ssn_execute_cmd_pl)
{
    HNSMC_Session* hnsmc_session = NULL;

    HNSM_DECLARE_FUNCTION("HNSMC_ExecuteCammonds");
    HNSM_LOG_FN_ENTRY();
    if(NULL == (hnsmc_session = HNSMC_GetSessionByHandle(
                                ssn_execute_cmd_pl->hnsmc_session_handle)))
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Unable to locate the session for session handle : [%x]",
            ssn_execute_cmd_pl->hnsmc_session_handle));
    }
    else
    {
        switch (ssn_execute_cmd_pl->hnsmc_cmd_type)
        {
            case HNSMC_COMMAND_RB_START :
                HNSMC_PerformStartRBAction(hnsmc_session);
                break;
            default:
                break;
        }
    }
    HNSM_LOG_FN_EXIT();
}

/*done*/
/* send destroyed notification and free session */
/*Session pointer can be paassed dierectly if avialable*/
/****************************************************************************
*
*  Function Name:  HNSMC_DestroySession
*  Description   :Destroys the session
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
void HNSMC_DestroySession(
                        _HNSM_IN_ HNSMC_SESSION_GENERIC_PAYLOAD* ssn_destroy_pl,
                        _HNSM_IN_ HNSMC_Session* hnsmc_session_in)
{
    HNSMC_Session* hnsmc_session = hnsmc_session_in;

    HNSM_DECLARE_FUNCTION("HNSMC_DestroySession");
    HNSM_LOG_FN_ENTRY();

    HNSMC_PrintSessions();

    /*Locate the seesion first*/
    if (hnsmc_session == NULL)
    {
        if(ssn_destroy_pl != NULL)
        {
            if(NULL == (hnsmc_session = HNSMC_GetSessionByHandle(
                                        ssn_destroy_pl->hnsmc_session_handle)))
            {
                HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Unable to locate the session for session handle : [%x]",
                    ssn_destroy_pl->hnsmc_session_handle));
            }
            else
            {
                HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Session located successfully for destruction"));
            }
        }
        else
        {
            HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Input [parameters are not valid; etier sessiuon should be provided directly or "
                "session handle should be provided for destruction"));
        }
    }

    if (hnsmc_session)
    {
        switch(hnsmc_session->hnsmc_job_type)
        {
            case HNSMC_JOB_STREAM_FROM_HTTP:
                (void)HNSMC_PerformStreamFromHTTPJobDestroy(
                                            hnsmc_session);
                break;

            default:
                break;
        }
    }
    HNSM_LOG_FN_EXIT();
}


/*Done*/
/****************************************************************************
*
*  Function Name:  HNSMC_SessionDestroyRequest
*  Description   :Posts an event to HNSM to destroy the session
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSMC_SessionDestroyRequest(
                        _HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    HNSMC_SESSION_GENERIC_PAYLOAD destroy_session_payload;

    HNSM_DECLARE_FUNCTION("HNSMC_SessionDestroyRequest");
    HNSM_LOG_FN_ENTRY();

    destroy_session_payload.hnsmc_session_handle = hnsmc_session_handle;

    if(HNSM_INT_STATUS_ASYNC != HNSM_SendMessage(
                                (HNSM_EVENT)HNSMC_EV_DESTROY_SESSION,
                                &destroy_session_payload,
                                sizeof(HNSMC_SESSION_GENERIC_PAYLOAD)))
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,
            "Sending HNSMC_EV_DESTROY_SESSION failed for session handle [%x] with status [%x]",
            hnsmc_session_handle,
            status));
    }
    else
    {
        status = HNSM_INT_STATUS_OK;
    }
    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO,"status = [%x]", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HNSMC_StartSession
 *  Description      : Starts the HNSM Session
 *
 *  Parameters    :
 *  Returns          : None
 *
 ******************************************************************************/
void HNSMC_StartSession(
            _HNSM_IN_ HNSMC_SESSION_START_PAYLOAD* ssn_start_pl)
{
     HNSMC_Session* hnsmc_session = NULL;

    HNSM_DECLARE_FUNCTION("HNSMC_StartSession");
    HNSM_LOG_FN_ENTRY();

    HNSM_LOG_PARAMS((HNSM_TRACE_INFO_INFO,"start payload: session handle[%x]", ssn_start_pl->hnsmc_session_handle));

    /*Locate the session*/
    if(NULL == (hnsmc_session = HNSMC_GetSessionByHandle(ssn_start_pl->hnsmc_session_handle)))
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Unable to locate session for session handle : [%x]", ssn_start_pl->hnsmc_session_handle));
    }
    else
    {
        switch(hnsmc_session->hnsmc_job_type)
        {
            case HNSMC_JOB_STREAM_FROM_HTTP:
                (void)HNSMC_PerformStreamFromHTTPJobStart(
                                hnsmc_session,
                                &ssn_start_pl->hnsmc_session_start_params.ssn_start_params.stream_from_http_ssn_start_params);
                break;

            default:
                break;
        }
    }

    HNSM_LOG_FN_EXIT();
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_CreateSession
*  Description   :Creates the session
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
void HNSMC_CreateSession(
                    _HNSM_IN_  HNSMC_SESSION_CREATE_PAYLOAD* ssn_create_pl)
{
    HNSM_DECLARE_FUNCTION("HNSMC_CreateSession");
    HNSM_LOG_FN_ENTRY();

    switch(ssn_create_pl->job_type)
    {
        case HNSMC_JOB_STREAM_FROM_HTTP:
            (void)HNSMC_PerformStreamFromHTTPJobCreate(ssn_create_pl->hnsmc_session_handle);
            break;

        default:
            break;
    }

    HNSM_LOG_FN_EXIT();
}




/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_HandlePerformActionFailure
*  Description   :Handles the failure of prepare for Connection
*  Parameters    :
*  Returns       : void
*
*****************************************************************************/
void HNSMC_HandlePerformActionFailure(
                            _HNSM_IN_ HNSM_XML_ActionType action_type,
                            _HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    HNSM_DECLARE_FUNCTION("HNSMC_HandlePerformActionFailure");
    HNSM_LOG_FN_ENTRY();

    switch(action_type)
    {
        case HNSM_XML_ActionType_CM_PrepareForConnection:
            HNSMC_FreeSession(hnsmc_session);
            /*error handling: TODO: check if any notification is to be sent ot the client*/
            break;
        default:
            break;
    }
    HNSM_LOG_FN_EXIT();
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_ValidateStreamFromHTTPSessionStartState
*  Description   :Validates the states
*  Parameters    :
*  Returns       :HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSMC_ValidateStreamFromHTTPSessionStartState(HNSMC_Session* hnsmc_session)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    if((hnsmc_session->hnsmc_session_state == HNSMC_STATE_CREATED)
        || (hnsmc_session->hnsmc_session_state == HNSMC_STATE_STOPPED))
    {
        hnsm_status = HNSM_INT_STATUS_OK;
    }

    return hnsm_status;
}


/****************************************************************************
*
*  Function Name:  HNSMC_PerformStreamFromHTTPJobDestroy
*  Description   :Invokes connection complete
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
static HNSM_INT_STATUS HNSMC_PerformStreamFromHTTPJobDestroy(
                                                _HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    HNSMC_EVENT_PAYLOAD event_pl;
    BOOLEAN notify_uplayer_and_free_session = FALSE;
    HNSMC_EVENT_LISTENER listner_cb;
    HNSMC_SESSION_HANDLE hnsmc_session_handle;

    HNSM_DECLARE_FUNCTION("HNSMC_PerformStreamFromHTTPJobDestroy");
        listner_cb = hnsmc_session->listner_cb;
        hnsmc_session_handle = hnsmc_session->hnsmc_session_handle;


        HNSMC_FormListenerCallbackEventPayload(HNSMC_EVENT_SESSION_DESTROYED, hnsmc_session, NULL, &event_pl);
        HNSMC_FreeSession(hnsmc_session);

        if (NULL != listner_cb)
        {
            listner_cb(hnsmc_session_handle, &event_pl);
        }

        hnsm_status = HNSM_INT_STATUS_OK;

    return hnsm_status;
}

/****************************************************************************
*
*  Function Name:  HNSMC_StopOrFailSession
*  Description   :Stops the session
*  Parameters    :
*  Returns       : void
*
*****************************************************************************/
 static void HNSMC_StopOrFailSession(HNSMC_Session* hnsmc_session, HNSMC_EVENT sessionEvent, SYSTEM_EXCEPTION_Type failException)
{
    HNSMC_EVENT_PAYLOAD event_pl;

    HNSM_DECLARE_FUNCTION("HNSMC_StopOrFailSession");
    HNSM_LOG_FN_ENTRY();

    if ((hnsmc_session->hnsmc_session_state != HNSMC_STATE_STOPPED)
        && (hnsmc_session->hnsmc_session_state != HNSMC_STATE_DESTROYING_CONNECTION_COMPLETE_CALLED))
    {
        /*TODO: failure case shall come durin error handlingf*/
        /*
        if (sessionEvent == NSM_CLNT_SESSION_EVENT_FAILED)
        {
            event_payload.failed.exception_type = failException;
            pSession->cb(NSM_CLNT_SESSION_EVENT_FAILED, pSession->session_handle, &event_payload);
            NsmClntsetSessionState(pSession,E_NSM_CLNT_STATE_FAILED);

        }
        else */
        if (sessionEvent == HNSMC_EVENT_SESSION_STOPPED)
        {
            HNSMC_FormListenerCallbackEventPayload(sessionEvent, hnsmc_session, NULL, &event_pl);

            IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS STOP 4", "Received AVTStop response from MGW AVT InstanceID %u", hnsmc_session->hnsmc_AVTransportID));

            if (NULL != hnsmc_session->listner_cb)
            {
                hnsmc_session->listner_cb(hnsmc_session->hnsmc_session_handle, &event_pl);
            }

             /*As Streaming session is ended , No need to check
             for keep alive .. so canceeling all the timer */

            /*Cancelling the keep alive timer*/
            HNSMC_Util_CancelAlarm(&hnsmc_session->keep_alive_timeout_alarm_hdl);
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Cancelling KEEP ALIVE ALRAM for session id %x",
                hnsmc_session->hnsmc_session_handle));


            HNSMC_SetSessionState(hnsmc_session, HNSMC_STATE_STOPPED);
        }
    }
    else
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Session state [%x]; donot take any action",
            hnsmc_session->hnsmc_session_state));
    }

    /* cancel the timer turned on before (on session_start or on session_stop) */
    HNSMC_Util_CancelAlarm(&hnsmc_session->action_responce_timeout_alarm_hdl);
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Cancelling ACTION RESPONCE ALRAM for session id %x",
        hnsmc_session->hnsmc_session_handle));

    HNSM_LOG_FN_EXIT();

}


/****************************************************************************
*
*  Function Name:  HNSMC_PerformStreamFromHTTPJobStop
*  Description   :Stops or Fails the session
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSMC_PerformStreamFromHTTPJobStop(
                                    HNSMC_Session* hnsmc_session)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    HNSMC_EVENT_PAYLOAD event_pl;
    BOOLEAN notify_uplayer = FALSE;

    HNSM_DECLARE_FUNCTION("HNSMC_PerformStreamFromHTTPJobStop");
    HNSM_LOG_FN_ENTRY();

    /* If hnsmc_session_state is HNSMC_STATE_INVALIDATED, it means some new session has taken the the CM ID,
     * so don't Send AVT Stop, just inform unified player session stopped
     */
    if(hnsmc_session->hnsmc_session_state == HNSMC_STATE_INVALIDATED)
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Not Sending AVT Stop, As another session has taken the CM ID State [%d]",
            hnsmc_session->hnsmc_session_state));

        notify_uplayer = TRUE;
    }
    else
    {
        /*It is possible that stop operation is triggered; for instance: in fast channel zap; before we receive the transitioning
        or any play response from media gateway*/
        if ((hnsmc_session->hnsmc_session_state == HNSMC_STATE_STARTING_PLAY_CALLED) ||
            (hnsmc_session->hnsmc_session_state == HNSMC_STATE_STARTED) ||
            (hnsmc_session->hnsmc_session_state == HNSMC_STATE_STARTING_PLAY_RESPONSE_RECEIVED))
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"HNSM session state is starting; [%x]",
            hnsmc_session->hnsmc_session_state));
            notify_uplayer = TRUE;
            hnsmc_session->hnsmc_session_state = HNSMC_STATE_STOPPED;
        }
        /*Even if session is in error state, entertain stop call*/
        else if(hnsmc_session->hnsmc_session_state == HNSMC_STATE_ERROR)
        {
            notify_uplayer = TRUE;
        }
        else
        {
            HNSMC_HandleInternalError(hnsmc_session);
        }
    }

    if(notify_uplayer == TRUE)
    {
        HNSMC_FormListenerCallbackEventPayload(HNSMC_EVENT_SESSION_STOPPED, hnsmc_session, NULL, &event_pl);

        if (NULL != hnsmc_session->listner_cb)
        {
            hnsmc_session->listner_cb(hnsmc_session->hnsmc_session_handle, &event_pl);
        }
        hnsm_status = HNSM_INT_STATUS_OK;
    }

    HNSM_LOG_FN_EXIT();

    return hnsm_status;
}

/****************************************************************************
*
*  Function Name:  HNSMC_HandleTimeOut
*  Description   :handles the timeout
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_HandleTimeOut(_HNSM_IN_ const HNSMC_MSG_TIMEOUT_PAYLOAD *payload)
{
    HNSMC_Session *hnsmc_session;

    HNSM_DECLARE_FUNCTION("HNSMC_HandleTimeOut");

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO,"Start. SessionHdl: 0x%x,alarm_hdl:0x%x",
        payload->sessionHdl, payload->timeoutHdl));

    hnsmc_session = HNSMC_GetSessionByHandle(payload->sessionHdl);

    /*check that there is such session and that the time out is for the specific
    timeout hdl (in order to avoid race cond)*/

    if (hnsmc_session != NULL)
    {
        /* GET POSITION RESPONSE TIMEOUT */
        if (payload->timeoutHdl == hnsmc_session->get_position_action_responce_timeout_alarm_hdl)
        {
           HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," GET POSITION RESPONSE TIMEOUT "));

           HNSMC_ProcessAVTGetPlaybackinfoFailure(hnsmc_session, HNSMC_GET_PLAYBACKINFO_ACTION_ERROR_TIMEOUT);

           hnsmc_session->get_position_action_responce_timeout_alarm_hdl = SYSTEMALARM_HANDLE_ILLEGAL;
        }
        /* ACTION RESPONCE TIMEOUT */
        else if (payload->timeoutHdl == hnsmc_session->action_responce_timeout_alarm_hdl)
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL, " ACTION RESPONCE TIMEOUT Tmeout"
                "recieved for AVT play; Willbe handled on error handling"));

            HNSMC_HandleInternalError(hnsmc_session);

            hnsmc_session->action_responce_timeout_alarm_hdl = SYSTEMALARM_HANDLE_ILLEGAL;
        }
       /*KEEP ALIVE TIMEOUT*/
        else if (payload->timeoutHdl == hnsmc_session->keep_alive_timeout_alarm_hdl)
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," KEEP ALIVE TIMEOUT "));

            HNSMC_SendAVTKeepLive(hnsmc_session);

            hnsmc_session->keep_alive_timeout_alarm_hdl = SYSTEMALARM_HANDLE_ILLEGAL;
        }
        else
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL, "Time out does not matches any handle "));
        }

        /* Send failed notification */
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"session 0x%x ", hnsmc_session->hnsmc_session_handle));

    }
}

/****************************************************************************
*
*  Function Name:  HNSMC_HandleXconnStateNotification
*  Description   :handles the notification when SVM informs HNSM the xconn state.
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_HandleXconnStateNotification(_HNSM_IN_ HNSM_XCONN_ID_PAYLOAD* payload)
{

    HNSMC_Session *hnsmc_session = NULL;

    HNSM_DECLARE_FUNCTION("HNSMC_HandleXconnStateNotification");

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO,"Start. xconn_id: %d xconn state %d", payload->xconn_id, payload->xconn_state));

    hnsmc_session = HNSMC_GetSessionByXconnId(payload->xconn_id);

    if(hnsmc_session != NULL)
    {
        hnsmc_session->xconn_state = payload->xconn_state;

        HNSMC_CheckStreamFromHTTPPendingOperations(hnsmc_session);

        HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO,"HNSMC session  xconn_id = %d is in configured state now",
            hnsmc_session->xconn_id));
    }
    else
    {
        HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO," Could not locate session for xconn:[%d]!", payload->xconn_id));
    }
}

/*******************************************************************************
 *
 *  Function Name : HNSMC_PerformStreamFromHTTPJobStart
 *  Description      : Perform the Set URI Action
 *
 *  Parameters    :
 *  Returns          : HNSM_INT_STATUS
 *
 ******************************************************************************/
HNSM_INT_STATUS HNSMC_PerformStreamFromHTTPJobStart(
                                    HNSMC_Session* hnsmc_session,
                                    HNSMC_STREAM_FROM_HTTP_SSN_START_PARAMS* ssn_start_params)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_PerformStreamFromHTTPJobStart");
    HNSM_LOG_FN_ENTRY();

    if(HNSM_INT_STATUS_OK != (hnsm_status = HNSMC_ValidateStreamFromHTTPSessionStartState(
                                                                                hnsmc_session)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Session state is not valid for start: current state[%x]",
                        hnsmc_session->hnsmc_session_state));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSMC_DoSessionChangesForStartRequest(
                                                                            hnsmc_session,
                                                                            ssn_start_params)))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Not able to do changes in the sesionf or satrt"));
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSMC_PerformSetURIAction(hnsmc_session, FALSE)))
    {
        /*TODO: on error handling we should be calling connection compelte adn destroy the session if it fails here
        not done in fusion code anyhjow*/
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Not able to do changes in the sesionf or satrt"));
    }
    else
    {
        HNSMC_SetSessionState(hnsmc_session, HNSMC_STATE_STARTING_SETURI_CALLED);
        // TODO HNSMC_TimeOut_setAlarm(hnsmc_session, HNSMC_SESSION_START_TIMEOUT);
        hnsm_status = HNSM_INT_STATUS_OK;

        /*TODO: remove below ; done only for test*/
        //Test_HNSM_ActionResult();
    }

    if(hnsm_status != HNSM_INT_STATUS_OK)
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Not able to Perform Stream From HTTP Job Start due to Error"));
        HNSMC_HandleInternalError(hnsmc_session);
    }

    HNSM_LOG_FN_EXIT();

    return hnsm_status;
}

/****************************************************************************
*
*  Function Name:  HNSMC_PerformStreamFromHTTPJobCreate
*  Description   : Perform Prepare for Connection
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSMC_PerformStreamFromHTTPJobCreate(HNSMC_SESSION_HANDLE ssn_handle)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    HNSMC_Session* hnsmc_session = NULL;
    HNSMC_Session* session = NULL;
    BOOLEAN         is_next;

    HNSM_DECLARE_FUNCTION("HNSMC_PerformStreamFromHTTPJobCreate");
    HNSM_LOG_FN_ENTRY() ;

    if(NULL == (hnsmc_session = HNSMC_GetSessionByHandle(ssn_handle)))
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Unable to locate session for session handle : [%x]", ssn_handle));
    }
    else if( OK != CU_GetContentReference(hnsmc_session->content_id, CU_GET_REF_TYPE_UDN, (void *)hnsmc_session->device_UDN, HNSM_UPNP_DEVICE_UDN_LEN))
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Unable to Retreive device UDN for content_id : [%s]", hnsmc_session->content_id));
    }
    else if (NULL != (session = HNSMC_GetSessionHavingValidCMId()))
    {
        hnsm_status = HNSM_INT_STATUS_OK;
        hnsmc_session->hnsmc_CMID = session->hnsmc_CMID;
        hnsmc_session->hnsmc_AVTransportID = session->hnsmc_AVTransportID;
        hnsmc_session->hnsmc_RcsID = session->hnsmc_RcsID;

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Already Session Available with CM ID[%d] So using it",
                            session->hnsmc_CMID));

        /* Assign the current session state to invalidated, CM ID and AVT ID to illegal
         * so that no events will reach this session. It is expected that uplayer will
         * stop and destroy the invalidated session immediatly.
         * This is the channel change scenario using same CM ID.
         */
        session->hnsmc_session_state = HNSMC_STATE_INVALIDATED;
        session->hnsmc_CMID = HNSM_CM_ID_ILLEGAL;
        session->hnsmc_AVTransportID = HNSM_AVT_ID_ILLEGAL;

        /* Cancel the timers */
        HNSMC_Util_CancelAlarm(&session->keep_alive_timeout_alarm_hdl);
        HNSMC_Util_CancelAlarm(&session->action_responce_timeout_alarm_hdl);

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Session Speed %u",
                    hnsmc_session->ssn_start_params.ssn_start_params.stream_from_http_ssn_start_params.speed));


        is_next = (hnsmc_session->ssn_start_params.ssn_start_params.stream_from_http_ssn_start_params.speed == 1000);

        if(HNSM_INT_STATUS_OK != HNSMC_PerformSetURIAction(hnsmc_session, TRUE))
        {
            HNSMC_DestroySession(NULL, hnsmc_session);
        }
        else
        {
            if (is_next == TRUE)
            {
                HNSMC_SetSessionState(hnsmc_session, HNSMC_STATE_CREATING_SETNEXTURI_CALLED);
            }
        }
    }
    else if(HNSM_INT_STATUS_OK == (hnsm_status = HNSMC_GetConnectionID(hnsmc_session)))
    {
        is_next = (hnsmc_session->ssn_start_params.ssn_start_params.stream_from_http_ssn_start_params.speed == 1000);

        if(HNSM_INT_STATUS_OK != HNSMC_PerformSetURIAction(hnsmc_session, TRUE))
        {
            HNSMC_DestroySession(NULL, hnsmc_session);
        }
        else
        {
            if (is_next == TRUE)
            {
                HNSMC_SetSessionState(hnsmc_session, HNSMC_STATE_CREATING_SETNEXTURI_CALLED);
            }
        }
    }
    else if(HNSM_INT_STATUS_OK != (hnsm_status = HNSMC_PerformPrepareForConnectionAction(hnsmc_session)))
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Invoking CM:Prepareforconneciton failed"));
    }
    else
    {
        HNSMC_SetSessionState(hnsmc_session, HNSMC_STATE_CREATING_PREPARE_FOR_CONNECTION_CALLED);

        /*TODO: remove below ; done only for test*/
        //Test_HNSM_ActionResult();
    }

    if(hnsm_status != HNSM_INT_STATUS_OK)
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Not able to Perform Stream From HTTP Job Create due to Error"));

        if(hnsmc_session != NULL)
        {
            HNSMC_HandleInternalError(hnsmc_session);
        }
    }
    return hnsm_status;
}

/****************************************************************************
*
*  Function Name:  HNSMC_GetClientHandle
*  Description   :Gets the Client Handle
*  Parameters    :
*  Returns       : SSM_UPNP_ClientHdl
*
*****************************************************************************/
SSM_UPNP_ClientHdl HNSMC_GetClientHandle(_HNSM_IN_ const HNSMC_Session *session)
{
    ULONG indx = 0;
    SSM_UPNP_ClientHdl client_handle = SSM_UPNP_CLIENT_HANDLE_INVALID;
    NAV_SESSION_PROPERTY nav_session_property ;
    NAV_DEVICE_INFO_REQUEST_STRING  *device_info_req = NULL;
    NAV_PARTIAL_DEVICE_INFO *partial_device_info = NULL;
    NAV_API_STATUS nav_api_status = NAV_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_GetClientHandle");

    memset(&nav_session_property, 0, sizeof(NAV_SESSION_PROPERTY));

    for(indx = 0; indx < HNSMC_MAX_REMOTE_DEVICES ; indx ++)
    {
        if (!strncmp((const char *)f_hnsmc_devices[indx].device_udn,(const char *)session->device_UDN, HNSM_UPNP_DEVICE_UDN_LEN))
        {
            client_handle = f_hnsmc_devices[indx].upnp_wrap_client_handle;
            break;
        }
    }

    /*If the requested UDN is not found in the device list then get the data from Navigator */
    if (SSM_UPNP_CLIENT_HANDLE_INVALID == client_handle )
    {
        if (NULL == (device_info_req = (NAV_DEVICE_INFO_REQUEST_STRING *)HNSM_Mem_Alloc(sizeof(NAV_DEVICE_INFO_REQUEST_STRING))))
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"HNSM_Mem_Alloc  failure for device_info_req,size [%x]", sizeof(NAV_DEVICE_INFO_REQUEST_STRING)));
        }
        else if (NULL == (partial_device_info = (NAV_PARTIAL_DEVICE_INFO *)HNSM_Mem_Alloc(sizeof(NAV_PARTIAL_DEVICE_INFO))))
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"HNSM_Mem_Alloc  failure for partial_device_info,size [%x]", (sizeof(NAV_PARTIAL_DEVICE_INFO))));
        }
        else
        {
            memset(device_info_req, 0, sizeof(NAV_DEVICE_INFO_REQUEST_STRING));
            memset(partial_device_info, 0, sizeof(NAV_PARTIAL_DEVICE_INFO));

            memcpy(device_info_req->device_string, session->device_UDN, HNSM_UPNP_DEVICE_UDN_LEN);
            device_info_req->type_of_request = NAV_DEVICE_INFO_PARTIAL;
            device_info_req->application_mem.allocated_memory = partial_device_info;
            device_info_req->application_mem.allocate_size = sizeof(NAV_PARTIAL_DEVICE_INFO);

            nav_session_property.type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING;
            nav_session_property.data.aggr_data.data = device_info_req;
            nav_session_property.data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST_STRING);


            nav_api_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                                getHNSMC_GatewayDiscObserverHandle(),
                                                                &nav_session_property,
                                                                1,
                                                                HNSMC_GetSessionPropertiesDummyCallBackFn);

            if (NAV_STATUS_OK == nav_api_status)
            {
                client_handle = ((NAV_PARTIAL_DEVICE_INFO *)device_info_req->application_mem.allocated_memory)->upnp_wrap_client_handle;
            }

            HNSM_Mem_Free(partial_device_info);
            HNSM_Mem_Free(device_info_req);
        }
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Client Handle is [%d]", client_handle));

    return client_handle;
}




/****************************************************************************
*
*  Function Name:  HNSMC_GetConnectionManangerServiceHandle
*  Description   :Gets the CM Service Handle
*  Parameters    :
*  Returns       : CM Service Handle
*
*****************************************************************************/
SSM_UPNP_ServiceHdl HNSMC_GetConnectionManangerServiceHandle(
                                                            _HNSM_IN_ const UBYTE *device_UDN)
{

    SSM_UPNP_ServiceHdl cm_service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
    ULONG indx = 0;
    NAV_SESSION_PROPERTY nav_session_property;
    NAV_DEVICE_INFO_REQUEST_STRING  *device_info_req = NULL;
    NAV_PARTIAL_DEVICE_INFO *partial_device_info = NULL;
    NAV_API_STATUS nav_api_status = NAV_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_GetConnectionManangerServiceHandle");

    memset(&nav_session_property, 0, sizeof(NAV_SESSION_PROPERTY));

    for(indx = 0; indx < HNSMC_MAX_REMOTE_DEVICES ; indx ++)
    {
        if (!strncmp((const char *)f_hnsmc_devices[indx].device_udn, (const char *)device_UDN, HNSM_UPNP_DEVICE_UDN_LEN))
        {
            cm_service_handle = f_hnsmc_devices[indx].device_CM_service_handle;
            break;
        }
    }

    /* If the requested UDN is not found in the device list then get the data from Navigator */
    if (SSM_UPNP_SERVICE_HDL_INVALID == cm_service_handle)
    {
            if (NULL == (device_info_req = (NAV_DEVICE_INFO_REQUEST_STRING *)HNSM_Mem_Alloc(sizeof(NAV_DEVICE_INFO_REQUEST_STRING))))
            {
                HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"HNSM_Mem_Alloc  failure for device_info_req,size [%x]", sizeof(NAV_DEVICE_INFO_REQUEST_STRING)));
            }
            else if (NULL == (partial_device_info = (NAV_PARTIAL_DEVICE_INFO *)HNSM_Mem_Alloc(sizeof(NAV_PARTIAL_DEVICE_INFO))))
            {
                HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"HNSM_Mem_Alloc  failure for partial_device_info,size [%x]", (sizeof(NAV_PARTIAL_DEVICE_INFO))));
            }
            else
            {
                memset(device_info_req, 0, sizeof(NAV_DEVICE_INFO_REQUEST_STRING));
                memset(partial_device_info, 0, sizeof(NAV_PARTIAL_DEVICE_INFO));

                memcpy(device_info_req->device_string, device_UDN, NAV_MAX_UDN_LEN);
                device_info_req->type_of_request = NAV_DEVICE_INFO_PARTIAL;
                device_info_req->application_mem.allocated_memory = partial_device_info;
                device_info_req->application_mem.allocate_size = sizeof(NAV_PARTIAL_DEVICE_INFO);

                nav_session_property.type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING;
                nav_session_property.data.aggr_data.data = device_info_req;
                nav_session_property.data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST_STRING);


                nav_api_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                                    getHNSMC_GatewayDiscObserverHandle(),
                                                                    &nav_session_property,
                                                                    1,
                                                                    HNSMC_GetSessionPropertiesDummyCallBackFn);

                if (NAV_STATUS_OK == nav_api_status)
                {
                    cm_service_handle = ((NAV_PARTIAL_DEVICE_INFO *)device_info_req->application_mem.allocated_memory)->cm_service_handle;
                }

                HNSM_Mem_Free(partial_device_info);
                HNSM_Mem_Free(device_info_req);
            }

    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"CM Service Handle for device_UDN [%s] is [%d]", device_UDN, cm_service_handle));

    return cm_service_handle;
}

/****************************************************************************
*
*  Function Name:  HNSMC_GetAVTransportServiceHandle
*  Description   :Gets the AVT Servic Handle
*  Parameters    :
*  Returns       : SSM UPNP Service Handle
*
*****************************************************************************/
SSM_UPNP_ServiceHdl HNSMC_GetAVTransportServiceHandle(
                                                      _HNSM_IN_ const UBYTE *device_UDN)
{
    SSM_UPNP_ServiceHdl avt_service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
    ULONG indx = 0;
    NAV_SESSION_PROPERTY nav_session_property;
    NAV_DEVICE_INFO_REQUEST_STRING  *device_info_req = NULL;
    NAV_PARTIAL_DEVICE_INFO *partial_device_info = NULL;
    NAV_API_STATUS nav_api_status = NAV_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_GetAVTransportServiceHandle");

    memset(&nav_session_property, 0, sizeof(NAV_SESSION_PROPERTY));

    for(indx = 0; indx < HNSMC_MAX_REMOTE_DEVICES ; indx ++)
    {
        if (!strncmp((const char *)f_hnsmc_devices[indx].device_udn,(const char *)device_UDN, HNSM_UPNP_DEVICE_UDN_LEN))
        {
            avt_service_handle = f_hnsmc_devices[indx].device_AVT_service_handle;
            break;
        }
    }

    if (SSM_UPNP_SERVICE_HDL_INVALID == avt_service_handle)
    {
        if (NULL == (device_info_req = (NAV_DEVICE_INFO_REQUEST_STRING *)HNSM_Mem_Alloc(sizeof(NAV_DEVICE_INFO_REQUEST_STRING))))
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"HNSM_Mem_Alloc  failure for device_info_req,size [%x]", sizeof(NAV_DEVICE_INFO_REQUEST_STRING)));
        }
        else if (NULL == (partial_device_info = (NAV_PARTIAL_DEVICE_INFO *)HNSM_Mem_Alloc(sizeof(NAV_PARTIAL_DEVICE_INFO))))
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"HNSM_Mem_Alloc  failure for partial_device_info,size [%x]", (sizeof(NAV_PARTIAL_DEVICE_INFO))));
        }
        else
        {
            memset(device_info_req, 0, sizeof(NAV_DEVICE_INFO_REQUEST_STRING));
            memset(partial_device_info, 0, sizeof(NAV_PARTIAL_DEVICE_INFO));

            memcpy(device_info_req->device_string, device_UDN, NAV_MAX_UDN_LEN);
            device_info_req->type_of_request = NAV_DEVICE_INFO_PARTIAL;
            device_info_req->application_mem.allocated_memory = partial_device_info;
            device_info_req->application_mem.allocate_size = sizeof(NAV_PARTIAL_DEVICE_INFO);

            nav_session_property.type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING;
            nav_session_property.data.aggr_data.data = device_info_req;
            nav_session_property.data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST_STRING);


            nav_api_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                                getHNSMC_GatewayDiscObserverHandle(),
                                                                &nav_session_property,
                                                                1,
                                                                HNSMC_GetSessionPropertiesDummyCallBackFn);

            if (NAV_STATUS_OK == nav_api_status)
            {
                avt_service_handle = ((NAV_PARTIAL_DEVICE_INFO *)device_info_req->application_mem.allocated_memory)->avt_service_handle;
            }

            HNSM_Mem_Free(partial_device_info);
            HNSM_Mem_Free(device_info_req);
        }

    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"AVT Service Handle is [%d]", avt_service_handle));

    return avt_service_handle;
}

/****************************************************************************
*
*  Function Name:  HNSMC_GetBMSServiceHandle
*  Description   :Gets the BMS Service Handle
*  Parameters    :
*  Returns       : BMS Service Handle
*
*****************************************************************************/
SSM_UPNP_ServiceHdl HNSMC_GetBMSServiceHandle(
                                                            _HNSM_IN_ const UBYTE *device_UDN)
{
    SSM_UPNP_ServiceHdl bms_service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
    ULONG indx = 0;
    NAV_SESSION_PROPERTY nav_session_property;
    NAV_DEVICE_INFO_REQUEST_STRING  *device_info_req = NULL;
    NAV_PARTIAL_DEVICE_INFO *partial_device_info = NULL;
    NAV_API_STATUS nav_api_status = NAV_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_GetBMSServiceHandle");

    memset(&nav_session_property, 0, sizeof(NAV_SESSION_PROPERTY));

    for(indx = 0; indx < HNSMC_MAX_REMOTE_DEVICES ; indx ++)
    {
        if (!strncmp((const char *)f_hnsmc_devices[indx].device_udn, (const char *)device_UDN, HNSM_UPNP_DEVICE_UDN_LEN))
        {
            bms_service_handle = f_hnsmc_devices[indx].device_BMS_service_handle;
            break;
        }
    }

    /* If the requested UDN is not found in the device list then get the data from Navigator */
    if (SSM_UPNP_SERVICE_HDL_INVALID == bms_service_handle)
    {
        if (NULL == (device_info_req = (NAV_DEVICE_INFO_REQUEST_STRING *)HNSM_Mem_Alloc(sizeof(NAV_DEVICE_INFO_REQUEST_STRING))))
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"HNSM_Mem_Alloc  failure for device_info_req,size [%x]", sizeof(NAV_DEVICE_INFO_REQUEST_STRING)));
        }
        else if (NULL == (partial_device_info = (NAV_PARTIAL_DEVICE_INFO *)HNSM_Mem_Alloc(sizeof(NAV_PARTIAL_DEVICE_INFO))))
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"HNSM_Mem_Alloc  failure for partial_device_info,size [%x]", (sizeof(NAV_PARTIAL_DEVICE_INFO))));
        }
        else
        {
            memset(device_info_req, 0, sizeof(NAV_DEVICE_INFO_REQUEST_STRING));
            memset(partial_device_info, 0, sizeof(NAV_PARTIAL_DEVICE_INFO));

            memcpy(device_info_req->device_string, device_UDN, NAV_MAX_UDN_LEN);
            device_info_req->type_of_request = NAV_DEVICE_INFO_PARTIAL;
            device_info_req->application_mem.allocated_memory = partial_device_info;
            device_info_req->application_mem.allocate_size = sizeof(NAV_PARTIAL_DEVICE_INFO);

            nav_session_property.type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING;
            nav_session_property.data.aggr_data.data = device_info_req;
            nav_session_property.data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST_STRING);


            nav_api_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                                    getHNSMC_GatewayDiscObserverHandle(),
                                                                    &nav_session_property,
                                                                    1,
                                                                    HNSMC_GetSessionPropertiesDummyCallBackFn);

            if (NAV_STATUS_OK == nav_api_status)
            {
                bms_service_handle = ((NAV_PARTIAL_DEVICE_INFO *)device_info_req->application_mem.allocated_memory)->bms_service_handle;
            }

            HNSM_Mem_Free(partial_device_info);
            HNSM_Mem_Free(device_info_req);
        }

    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"BMS Service Handle is [%d]", bms_service_handle));

    return bms_service_handle;
}

/****************************************************************************
*
*  Function Name:  HNSMC_GetBMSClientHandle
*  Description   :Gets the Client Handle
*  Parameters    :
*  Returns       : SSM_UPNP_ClientHdl
*
*****************************************************************************/
SSM_UPNP_ClientHdl HNSMC_GetBMSClientHandle(_HNSM_IN_ const UBYTE *device_UDN)
{
    ULONG indx = 0;
    SSM_UPNP_ClientHdl client_handle = SSM_UPNP_CLIENT_HANDLE_INVALID;
    NAV_SESSION_PROPERTY nav_session_property ;
    NAV_DEVICE_INFO_REQUEST_STRING  *device_info_req = NULL;
    NAV_PARTIAL_DEVICE_INFO *partial_device_info = NULL;
    NAV_API_STATUS nav_api_status = NAV_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_GetClientHandle");

    memset(&nav_session_property, 0, sizeof(NAV_SESSION_PROPERTY));

    for(indx = 0; indx < HNSMC_MAX_REMOTE_DEVICES ; indx ++)
    {
        if (!strncmp((const char *)f_hnsmc_devices[indx].device_udn,(const char *)device_UDN, HNSM_UPNP_DEVICE_UDN_LEN))
        {
            client_handle = f_hnsmc_devices[indx].upnp_wrap_client_handle;
            break;
        }
    }

    /*If the requested UDN is not found in the device list then get the data from Navigator */
    if (SSM_UPNP_CLIENT_HANDLE_INVALID == client_handle )
    {
        if (NULL == (device_info_req = (NAV_DEVICE_INFO_REQUEST_STRING *)HNSM_Mem_Alloc(sizeof(NAV_DEVICE_INFO_REQUEST_STRING))))
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"HNSM_Mem_Alloc  failure for device_info_req,size [%x]", sizeof(NAV_DEVICE_INFO_REQUEST_STRING)));
        }
        else if (NULL == (partial_device_info = (NAV_PARTIAL_DEVICE_INFO *)HNSM_Mem_Alloc(sizeof(NAV_PARTIAL_DEVICE_INFO))))
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"HNSM_Mem_Alloc  failure for partial_device_info,size [%x]", (sizeof(NAV_PARTIAL_DEVICE_INFO))));
        }
        else
        {
            memset(device_info_req, 0, sizeof(NAV_DEVICE_INFO_REQUEST_STRING));
            memset(partial_device_info, 0, sizeof(NAV_PARTIAL_DEVICE_INFO));

            memcpy(device_info_req->device_string, device_UDN, HNSM_UPNP_DEVICE_UDN_LEN);
            device_info_req->type_of_request = NAV_DEVICE_INFO_PARTIAL;
            device_info_req->application_mem.allocated_memory = partial_device_info;
            device_info_req->application_mem.allocate_size = sizeof(NAV_PARTIAL_DEVICE_INFO);

            nav_session_property.type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING;
            nav_session_property.data.aggr_data.data = device_info_req;
            nav_session_property.data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST_STRING);


            nav_api_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                                getHNSMC_GatewayDiscObserverHandle(),
                                                                &nav_session_property,
                                                                1,
                                                                HNSMC_GetSessionPropertiesDummyCallBackFn);

            if (NAV_STATUS_OK == nav_api_status)
            {
                client_handle = ((NAV_PARTIAL_DEVICE_INFO *)device_info_req->application_mem.allocated_memory)->upnp_wrap_client_handle;
            }

            HNSM_Mem_Free(partial_device_info);
            HNSM_Mem_Free(device_info_req);
        }
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Client Handle is [%d]", client_handle));

    return client_handle;
}

/****************************************************************************
*
*  Function Name:  HNSMC_Device_GetIPAddress
*  Description   :Gets the IP Address
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
void HNSMC_Device_GetIPAddress(
                                _HNSM_IN_ UBYTE *device_UDN,
                                        _HNSM_OUT_ UBYTE* ip_address)
{
    /*TODO: remove below comment; doen for test only*/
    ULONG indx = 0;
    NAV_SESSION_PROPERTY nav_session_property;
    NAV_DEVICE_INFO_REQUEST_STRING  *device_info_req = NULL;
    NAV_PARTIAL_DEVICE_INFO *partial_device_info = NULL;
    NAV_API_STATUS nav_api_status = NAV_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_Device_GetIPAddress");

    memset(&nav_session_property, 0, sizeof(NAV_SESSION_PROPERTY));

    for (indx = 0; indx < HNSMC_MAX_REMOTE_DEVICES; indx ++)
    {
        if (!strncmp((const char *)f_hnsmc_devices[indx].device_udn,(const char *)device_UDN, HNSM_UPNP_DEVICE_UDN_LEN))
        {
            strncpy((char *)ip_address,(const char *)f_hnsmc_devices[indx].device_ip_address, HNSM_MAX_IP_LEN);
            break;
        }
    }

    if (ip_address[0] == '\0')
    {
        if (NULL == (device_info_req = (NAV_DEVICE_INFO_REQUEST_STRING *)HNSM_Mem_Alloc(sizeof(NAV_DEVICE_INFO_REQUEST_STRING))))
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"HNSM_Mem_Alloc  failure for device_info_req,size [%x]", sizeof(NAV_DEVICE_INFO_REQUEST_STRING)));
        }
        else if (NULL == (partial_device_info = (NAV_PARTIAL_DEVICE_INFO *)HNSM_Mem_Alloc(sizeof(NAV_PARTIAL_DEVICE_INFO))))
        {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"HNSM_Mem_Alloc  failure for partial_device_info,size [%x]", (sizeof(NAV_PARTIAL_DEVICE_INFO))));
        }
        else
        {
            memset(device_info_req, 0, sizeof(NAV_DEVICE_INFO_REQUEST_STRING));
            memset(partial_device_info, 0, sizeof(NAV_PARTIAL_DEVICE_INFO));

            memcpy(device_info_req->device_string, device_UDN, NAV_MAX_UDN_LEN);
            device_info_req->type_of_request = NAV_DEVICE_INFO_PARTIAL;
            device_info_req->application_mem.allocated_memory = partial_device_info;
            device_info_req->application_mem.allocate_size = sizeof(NAV_PARTIAL_DEVICE_INFO);

            nav_session_property.type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST_STRING;
            nav_session_property.data.aggr_data.data = device_info_req;
            nav_session_property.data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST_STRING);


            nav_api_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION,
                                                                getHNSMC_GatewayDiscObserverHandle(),
                                                                &nav_session_property,
                                                                1,
                                                                HNSMC_GetSessionPropertiesDummyCallBackFn);

            if (NAV_STATUS_OK == nav_api_status)
            {
                strncpy((char *)ip_address,
                       (const char *)((NAV_PARTIAL_DEVICE_INFO *)device_info_req->application_mem.allocated_memory)->dev_ip_address,
                        HNSM_MAX_IP_LEN);
            }

            HNSM_Mem_Free(partial_device_info);
            HNSM_Mem_Free(device_info_req);
        }

    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"IP Address is [%x]", ip_address));

    /*TODO: remove this; doen for test only*/
    //strncpy(ip_address, "1.2.3.4", HNSM_MAX_IP_LEN);
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_GetServiceHandle
*  Description   :Gets the service handle
*  Parameters    :
*  Returns       : SSM_UPNP_ServiceHdl
*
*****************************************************************************/
SSM_UPNP_ServiceHdl HNSMC_GetServiceHandle(
                        _HNSM_IN_ const HNSMC_Session *session,
                        _HNSM_IN_ HNSM_XML_ActionType action_type)
{
    SSM_UPNP_ServiceHdl service_handle = SSM_UPNP_SERVICE_HDL_INVALID;

    HNSM_DECLARE_FUNCTION("HNSMC_Util_GetServiceHandle");

    switch (action_type)
    {
        case HNSM_XML_ActionType_CM_PrepareForConnection:
        case HNSM_XML_ActionType_CM_ConnectionComplete:
            /*TODO: remove below comment; currently some vaue retyurned for service handle for hnsm tsting*/
            service_handle = HNSMC_GetConnectionManangerServiceHandle(&session->device_UDN[0]);
            //service_handle = 0xaa;
            break;

        case HNSM_XML_ActionType_AVT_SetNextAVTransportURI:
        case HNSM_XML_ActionType_AVT_SetAVTransportURI:
        case HNSM_XML_ActionType_AVT_Play:
        case HNSM_XML_ActionType_AVT_Stop:
        case HNSM_XML_ActionType_AVT_Pause:
        case HNSM_XML_ActionType_AVT_SetKeepAlive:
        case HNSM_XML_ActionType_AVT_StartRB:
        case HNSM_XML_ActionType_AVT_GetPlaybackInfo:
        case HNSM_XML_ActionType_AVT_SetPosition:
            /*TODO: remove below comment; currently some vaue retyurned for service handle for hnsm tsting*/
            service_handle = HNSMC_GetAVTransportServiceHandle(&session->device_UDN[0]);
            //service_handle = 0xbb;
            break;
        case HNSM_XML_ActionType_BMS_GetServiceListUpdate:
             service_handle = HNSMC_GetBMSServiceHandle(&session->device_UDN[0]);
            break;
        case HNSM_XML_ActionTypeUndef:
        case HNSM_XML_ActionTypeLast:
        default:
            HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Unknown action type to be invoked: [%x]", action_type));
            break;
    }

    return service_handle;
}

/*done*/
static void HNSMC_UpnpStateVariableUpdateCallback(
                                             _HNSM_IN_ SSM_UPNP_ClientHdl client_handle,
                                             _HNSM_IN_ SSM_UPNP_ServiceHdl service_handle,
                                             _HNSM_IN_ SSM_UPNP_UserTag user_tag,
                                             _HNSM_IN_ size_t num_var,
                                             _HNSM_IN_ SYSTEMUTIL_XML_Document_t values)
{
    HNSMC_UPNP_STATE_CHANGE_PAYLOAD payload;

    HNSM_DECLARE_FUNCTION("HNSMC_UpnpStateVariableUpdateCallback");
    HNSM_LOG_FN_ENTRY() ;

  /*    if(client_handle != getHNSMC_ClientHandle())
    {
        HNSM_LOG_ERROR(("Callback nopt received on intented client [%x], client handle on cb[%x]",
            getHNSMC_ClientHandle(),
            client_handle ));
    }
    else*/
    {
        memset(&payload, 0x00, sizeof(HNSMC_UPNP_STATE_CHANGE_PAYLOAD));

        payload.service_handle = service_handle;
        payload.user_tag = user_tag;
        payload.num_var = num_var;
        payload.values = values;

        (void)HNSM_SendMessage((HNSM_EVENT)HNSMC_EV_UPNP_STATE_VARIABLE_CHANGE, &payload, sizeof(payload));
    }
}


/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_UpnpActionResultsCallback
*  Description   :Updates the action results
*  Parameters    :
*  Returns       : void
*
*****************************************************************************/
void HNSMC_UpnpActionResultsCallback(
                                     _HNSM_IN_ SSM_UPNP_ClientHdl client_handle,
                                     _HNSM_IN_ SSM_UPNP_ServiceHdl service_handle,
                                     _HNSM_IN_ SSM_UPNP_UserTag user_tag,
                                     _HNSM_IN_ SYSTEM_STATUS ret_status,
                                     _HNSM_IN_ int32_t error_code,
                                     _HNSM_IN_ const char *error_text,
                                     _HNSM_IN_ SYSTEMUTIL_XML_Document_t action_result)
{
    HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD payload;

    HNSM_DECLARE_FUNCTION("HNSMC_UpnpActionResultsCallback");

    HNSM_LOG_PARAMS((HNSM_TRACE_INFO_INFO,"client handle[%x], service handle[%x] user tag[%x] ret sratrus[%x] error code[%x] error_text [%s]",
        client_handle,
        service_handle,
        user_tag,
        ret_status,
        error_code,
        error_text));

    /*To avoid PCLIMT*/
    error_text = error_text;

    /*Commenting below since action is currently being invoked on navigator client handle*/
    /*if(client_handle != g_hnsmc_ssm_upnp_client_hdl)
    {
        HNSM_LOG_ERROR(("Callback is not intended for HNSM: clienthandle[%x], hnsm client handle[%x]",
            client_handle,
            g_hnsmc_ssm_upnp_client_hdl));
    }
    else*/
    {
        memset(&payload, 0x00, sizeof(HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD));

        payload.service_handle = service_handle;
        payload.user_tag = user_tag;
        payload.ret_status = ret_status;
        payload.error_code = error_code;
        payload.action_result = action_result;

        (void)HNSM_SendMessage((HNSM_EVENT)HNSMC_EV_UPNP_ACTION_RESULTS, &payload, sizeof(payload));
    }
}

/****************************************************************************
*
*  Function Name:  HNSMC_ReceiveMessage
*  Description   :Receives message from HNSM Task
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
void HNSMC_ReceiveMessage(ULONG event, void *payload)
{
    HNSM_DECLARE_FUNCTION("HNSMC_ReceiveMessage");
    HNSM_LOG_FN_ENTRY() ;

    HNSM_LOG_PARAMS((HNSM_TRACE_INFO_INFO,"event = [%x]", event));

    switch ((HNSMC_EV_TYPE)event)
    {
        case HNSMC_EV_CREATE_SESSION:
            HNSMC_CreateSession((HNSMC_SESSION_CREATE_PAYLOAD*)payload);
            break;

        case HNSMC_EV_START_SESSION:
            HNSMC_StartSession((HNSMC_SESSION_START_PAYLOAD*)payload);
            break;

        case HNSMC_EV_STOP_SESSION:
            HNSMC_StopSession((HNSMC_SESSION_GENERIC_PAYLOAD*)payload);
            break;

        case HNSMC_EV_DESTROY_SESSION:
            HNSMC_DestroySession((HNSMC_SESSION_GENERIC_PAYLOAD*)payload, NULL);
            break;

        case HNSMC_EV_SET_SESSION_PARAMS:
            HNSMC_SetSessionParams((HNSMC_SESSION_SET_PARAM_PAYLOAD*)payload);
            break;

        case HNSMC_EV_EXECUTE_COMMAND:
            HNSMC_ExecuteCommand((HNSMC_SESSION_COMMAND_PAYLOAD*)payload);
            break;
        case HNSMC_EV_UPNP_ACTION_RESULTS:
            HNSMC_HandleUpnpActionResult((HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD*)payload);
            break;

        case HNSMC_EV_UPNP_STATE_VARIABLE_CHANGE:
            HNSMC_HandleUpnpStateVariableChange((HNSMC_UPNP_STATE_CHANGE_PAYLOAD*)payload);
            break;

        case HNSMC_EV_DISCOVERY_SESSION_UPDATE:
            HNSMC_HandleDiscoverySessionUpdateNotification((HNSMC_DISCOVERY_SESSION_UPDATE_PAYLOAD*)payload);
            break;

        case HNSMC_EV_DEVICE_STATUS_UPDATE:
            HNSMC_HandleDeviceStatusUpdateNotification((HNSMC_DEVICE_STATUS_UPDATE_PAYLOAD*)payload);
            break;

        case HNSMC_EV_SESSION_PROPERTIES:
            HNSMC_HandleSessionPropertiesNotification((HNSMC_SESSION_PROPERTIES_PAYLOAD*)payload);
            break;

        case HNSMC_EV_ALARM_TIMEOUT:
            HNSMC_HandleTimeOut((HNSMC_MSG_TIMEOUT_PAYLOAD*)payload);
            break;

        case HNSMC_EV_XCONN_STATE:
            HNSMC_HandleXconnStateNotification((HNSM_XCONN_ID_PAYLOAD*)payload);
            break;
        case HNSMC_EV_BMS_REGISTER_FOR_SERVICE_LIST_UPDATE:
            BMS_RegisterForServiceListUpdateAction((BMS_EVENT*)payload);
            break;
        case HNSMC_EV_STB_OPERATING_MODE:
            HNSMC_HandleSTBOpMode((OPERATING_MODES *)payload);
            break;
        case HNSMC_EV_UNDEFINED:
        case HNSMC_EV_LAST:
            break;
    }
}

/****************************************************************************
*
*  Function Name:  HNSMC_ProcessUpnpActionResult
*  Description   :Process Action Results
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_ProcessUpnpActionResult(
                                _HNSM_IN_ HNSM_XML_ActionType action_type,
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload,
                                _HNSM_IN_ HNSMC_Session *session)
{
    HNSM_DECLARE_FUNCTION("HNSMC_ProcessUpnpActionResult");

    HNSM_LOG_PARAMS((HNSM_TRACE_INFO_INFO, "Results received for action type=%x,session 0x%x,error_code=%d,ret status=0x%x \n",
                action_type,
                session->hnsmc_session_handle,
                payload->error_code,
                payload->ret_status));

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"session state:%x",session->hnsmc_session_state));

    /* If the session state is HNSMC_STATE_INVALIDATED not to process any response */
    if(session->hnsmc_session_state == HNSMC_STATE_INVALIDATED)
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN, "Session state is HNSMC_STATE_INVALIDATED for Session Handle %d so not Handling Response", session->hnsmc_session_handle));
    }
    else
    {
        switch(action_type)
        {
        case HNSM_XML_ActionType_CM_PrepareForConnection:
            HNSMC_ProcessPrepareForConnectionResults(payload, session);
            break;

        case HNSM_XML_ActionType_CM_ConnectionComplete:
            HNSMC_ProcessConnectionCompleteResults(payload, session);
            break;

        case HNSM_XML_ActionType_AVT_SetNextAVTransportURI:
            HNSMC_ProcessSetNextTransportURIResults(payload, session);
            break;

        case HNSM_XML_ActionType_AVT_SetAVTransportURI:
            HNSMC_ProcessSetTransportURIResults(payload, session);
            break;

        case HNSM_XML_ActionType_AVT_Play:
            HNSMC_ProcessAVTPlayResults(payload, session);
            break;

        case HNSM_XML_ActionType_AVT_Stop:
            HNSMC_ProcessAVTStopResults(payload, session);
            break;

        case HNSM_XML_ActionType_AVT_SetKeepAlive:
             HNSMC_ProcessAVTSetKeepAliveResults(payload, session);
            break;

        case HNSM_XML_ActionType_AVT_StartRB:
            HNSMC_ProcessAVTStartRbResults(payload, session);
            break;

          case HNSM_XML_ActionType_AVT_Pause:
            HNSMC_ProcessAVTPauseResults(payload, session);
            break;

        case HNSM_XML_ActionType_AVT_GetPlaybackInfo:
            HNSMC_ProcessAVTGetPlaybackInfoResults(payload, session);
            break;

        case HNSM_XML_ActionType_AVT_SetPosition:
            HNSMC_ProcessAVTSetPositionResults(payload, session);
            break;

        default:
            break;
        }
    }
}
/*done*/
/****************************************************************************
*
*  Function Name:  FormSessionCreatedEventPayload
*  Description   :Creates the event Payload
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void FormSessionCreatedEventPayload(
                            _HNSM_IN_  HNSMC_Session *session,
                            _HNSM_IN_  void* aux_data,
                            _HNSM_OUT_ HNSMC_EVENT_PAYLOAD* event_pl)
{
    HNSMC_SSN_CREATED_EVENT_PAYLOAD *ssn_create_pl = &event_pl->event_payload.hnsmc_ssn_created_pl;

    HNSM_DECLARE_FUNCTION("FormSessionCreatedEventPayload");
    HNSM_LOG_FN_ENTRY();

    memset(event_pl, 0x00, sizeof(HNSMC_EVENT_PAYLOAD));

    event_pl->event = HNSMC_EVENT_SESSION_CREATED;
    event_pl->user_tag = session->hnsmc_session_handle;
    event_pl->hnsm_status = HNSM_STATUS_SUCCESS;


    ssn_create_pl->gateway_content_URI = (XCHAR*)HNSM_Mem_Alloc(HNSM_MAX_CONTENT_URI_LEN);
    if( NULL == ssn_create_pl->gateway_content_URI)
    {
        HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,"HNSM_Mem_Alloc  failure for gateway_content_uri,size [%x]", HNSM_MAX_CONTENT_URI_LEN));
        event_pl->hnsm_status = HNSM_STATUS_ERROR;
    }
    else
    {
        strncpy((char *)ssn_create_pl->gateway_content_URI, (const char *)session->gateway_content_uri, HNSM_MAX_CONTENT_URI_LEN);
        ssn_create_pl->connectionID = session->hnsmc_CMID;
        ssn_create_pl->http_request_identifier = session->hnsmc_session_handle;

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Session created payload is formed; values:ssn_create_pl->gateway_content_URI:[%s]"
            ", ssn_create_pl->connectionID[%x], ssn_create_pl->http_request_identifier[%x]",
            ssn_create_pl->gateway_content_URI,
            ssn_create_pl->connectionID,
            ssn_create_pl->http_request_identifier));
    }



    HNSM_LOG_FN_EXIT();
}


static void FormStreamFromHttpSessionGenericPayload(
    _HNSM_IN_ HNSMC_Session *session,
    _HNSM_IN_ HNSMC_EVENT event,
    _HNSM_IN_ void* aux_data,
    _HNSM_OUT_ HNSMC_EVENT_PAYLOAD* event_pl)
{
    memset(event_pl, 0x00, sizeof(HNSMC_EVENT_PAYLOAD));

    if(aux_data)
    {
        /*TODO: as a part of error handling; as of now ignore*/
        //exception = *(aux_data);
    }
    event_pl->event = event;
    event_pl->user_tag = session->hnsmc_session_handle;
    event_pl->hnsm_status = HNSM_STATUS_SUCCESS;

    /*Later on this would be applicaiton understandable enum values and can be ma[pped on the basis of exception enum*/
}

/****************************************************************************
*
*  Function Name:  FormStreamFromHttpSessionErrorPayload
*  Description   :Creates the event Payload
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void FormStreamFromHttpSessionErrorPayload(
                            _HNSM_IN_  HNSMC_Session *session,
                            _HNSM_IN_  void* aux_data,
                            _HNSM_OUT_ HNSMC_EVENT_PAYLOAD* event_pl)
{
    HNSMC_SSN_ERROR_EVENT_PAYLOAD *ssn_error_pl = &event_pl->event_payload.hnsmc_ssn_error_pl;
    LONG error_code;

    HNSM_DECLARE_FUNCTION("FormStreamFromHttpSessionErrorPayload");
    HNSM_LOG_FN_ENTRY();

    memset(event_pl, 0x00, sizeof(HNSMC_EVENT_PAYLOAD));

    event_pl->event = HNSMC_EVENT_SESSION_ERROR;
    event_pl->user_tag = session->hnsmc_session_handle;
    event_pl->hnsm_status = HNSM_STATUS_ERROR;

    if(aux_data)
    {
        error_code = *((LONG*)aux_data);

        HNSM_LOG_PARAMS((HNSM_TRACE_INFO_INFO,"error_code = [%x]", error_code));
        /*Map to XTV understandable errors now*/
        switch(error_code)
        {
            case SSM_UPNP_SOAP_E_ACTION_TIMEOUT:
                HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," SSM_UPNP_SOAP_E_ACTION_TIMEOUT"));
                ssn_error_pl->ssn_error_reason_code = HNSMC_SESSION_ERROR_MGW_NOT_RESPONDING;
                break;

            case HNSM_UPNP_SOCKET_ERROR:
            case HNSM_UPNP_SOCKET_CONNECT_ERROR:
            case HNSM_UPNP_E_CANCELLED:
            case HNSM_UPNP_SOCKET_BIND_ERROR:
                HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," HNSM_UPNP_SOCKET_ERROR"));
                ssn_error_pl->ssn_error_reason_code = HNSMC_SESSION_ERROR_MGW_COMMUNICATION_PROBLEM;
                break;

            case E_HNSM_UPNP_ERROR_CM_710_MGW_MAX_CONNECTIONS_REACHED:
                HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," FormStreamFromHttpSessionErrorPayload :: E_HNSM_UPNP_ERROR_CM_710_MGW_MAX_CONNECTIONS_REACHED"));
                ssn_error_pl->ssn_error_reason_code = HNSMC_SESSION_ERROR_MGW_MAX_CONNECTIONS_REACHED;
                break;
             default:
                HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," FormStreamFromHttpSessionErrorPayload; error code:[%d]", error_code));
                ssn_error_pl->ssn_error_reason_code = HNSMC_SESSION_ERROR_INTERNAL_ERROR;
                break;
            }
    }
    else
    {
        /*Additional error info not provided; Give internal error        */
        ssn_error_pl->ssn_error_reason_code = HNSMC_SESSION_ERROR_INTERNAL_ERROR;
    }

    HNSM_LOG_FN_EXIT();
}

void HNSMC_FormListenerCallbackEventPayload(
                                            _HNSM_IN_ HNSMC_EVENT event,
                                            _HNSM_IN_ HNSMC_Session *session,
                                            _HNSM_IN_ void* aux_data,
                                            _HNSM_OUT_ HNSMC_EVENT_PAYLOAD* event_pl)
{
    HNSM_DECLARE_FUNCTION("HNSMC_FormListenerCallbackEventPayload");
    HNSM_LOG_PARAMS((HNSM_TRACE_INFO_INFO,"event = [%x]", event));
    switch(event)
    {
        case HNSMC_EVENT_SESSION_CREATED:
            FormSessionCreatedEventPayload(session, aux_data, event_pl);
            break;

        case HNSMC_EVENT_SESSION_RB_STARTED:
        case HNSMC_EVENT_SESSION_STARTED:
        case HNSMC_EVENT_SESSION_PLAYING:
        case HNSMC_EVENT_SESSION_DESTROYED:
        case HNSMC_EVENT_SESSION_STOPPED:
            FormStreamFromHttpSessionGenericPayload(session, event, aux_data, event_pl);
            break;

        case HNSMC_EVENT_SESSION_ERROR:
            FormStreamFromHttpSessionErrorPayload(session, aux_data, event_pl);
            break;
       case HNSMC_EVENT_UNDEF:
       case HNSMC_EVENT_LAST:
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR," No need handle undef pr last"));
            break;
       case HNSMC_EVENT_SESSION_PLAY_SPEED:
       case HNSMC_EVENT_SESSION_RB_STOPPED:
       case HNSMC_EVENT_SESSION_PLAY_POSITION_RETRIEVED:
            /*NOP*/
            break;
    }
}

/*Done*/
/****************************************************************************
*
*  Function Name:  HNSMC_ValidateUpnpActionResultInputParams
*  Description   :Validates UPNP Action Result Input Params
*  Parameters    :
*  Returns       : INSM_INT_STATUS
*
*****************************************************************************/
static HNSM_INT_STATUS HNSMC_ValidateUpnpActionResultInputParams(
                                           _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_OK;
    HNSMC_ACTION_RESULT_USER_TAG *action_res;

    HNSM_DECLARE_FUNCTION("HNSMC_ValidateUpnpActionResultInputParams");

    if(payload == NULL)
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"NULL paylaod "));

        hnsm_status = HNSM_INT_STATUS_NOT_OK;
    }
    else
    {

        action_res = (HNSMC_ACTION_RESULT_USER_TAG*)(payload->user_tag);/*lint !e923 SSM API requiers user tag from usigned long type*/

        if((action_res == NULL) || !IS_XML_ACTIONTYPE_VALID(action_res->action_type))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"user tag received as NULL or action type not proper"));

            hnsm_status = HNSM_INT_STATUS_NOT_OK;
        }
    }
    return hnsm_status;
}


/****************************************************************************
*
*  Function Name:  HNSMC_HandleSSMError
*  Description   :Handles any error codes reportedf rom SSM UPNP
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
void HNSMC_HandleSSMError(_HNSM_IN_ LONG error_code,  _HNSM_IN_OUT_ HNSMC_Session *session)
{
    HNSMC_EVENT_PAYLOAD pl;
    GATEWAY_STATUS_INFO status_info = {0};

    HNSM_DECLARE_FUNCTION("HNSMC_HandleSSMError");

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," HNSMC_HandleSSMError "
            "for session id %x, error_code %x session->hnsmc_session_state %d",
            session->hnsmc_session_handle,
            error_code,
            session->hnsmc_session_state));

    if (session->hnsmc_session_state != HNSMC_STATE_ERROR)
    {
        memset(&pl, 0x00, sizeof(HNSMC_EVENT_PAYLOAD));

        HNSMC_SetSessionState(session, HNSMC_STATE_ERROR);

        /*Cancelling the keep alive timer*/
        HNSMC_Util_CancelAlarm(&session->keep_alive_timeout_alarm_hdl);
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Cancelling KEEP ALIVE ALRAM for session id %x",
            session->hnsmc_session_handle));

        /* cancel the timer turned on before (on session_start or on session_stop) */
        HNSMC_Util_CancelAlarm(&session->action_responce_timeout_alarm_hdl);

        /* Cancelling the getposition timer */
        HNSMC_Util_CancelAlarm(&session->get_position_action_responce_timeout_alarm_hdl);

        FormStreamFromHttpSessionErrorPayload(session, &error_code, &pl);

        if (NULL != session->listner_cb)
        {
            session->listner_cb(session->hnsmc_session_handle, &pl);
        }

        session->session_error = pl.event_payload.hnsmc_ssn_error_pl.ssn_error_reason_code;

        if( (error_code != 0) &&
            ((pl.event_payload.hnsmc_ssn_error_pl.ssn_error_reason_code == HNSMC_SESSION_ERROR_MGW_NOT_RESPONDING) ||
             (pl.event_payload.hnsmc_ssn_error_pl.ssn_error_reason_code == HNSMC_SESSION_ERROR_MGW_COMMUNICATION_PROBLEM)))
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"error_code %d ssn_error_reason_code %d posting MGW disconnected to application",
                        error_code, pl.event_payload.hnsmc_ssn_error_pl.ssn_error_reason_code));

            status_info.status = GATEWAY_STATUS_NOT_AVAILABLE;
            OSQEasyPost(&status_info, sizeof(status_info),
                            APP_EV_QUEUE, OSGetTaskID(),
                            APP_TASK, EV_MGW_GATEWAY_STATUS_EVENT);
        }
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM state is already in error state"));
    }
}


/****************************************************************************
*
*  Function Name:  HNSMC_HandleInternalError
*  Description   :Handles any errors occuring within the HNSM module
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
void HNSMC_HandleInternalError(_HNSM_IN_ HNSMC_Session *session)
{
    HNSMC_EVENT_PAYLOAD pl;

    HNSM_DECLARE_FUNCTION("HNSMC_HandleInternalError");

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," HNSMC_HandleInternalError "
            "for session id %x session->hnsmc_session_state %d",
            session->hnsmc_session_handle,
            session->hnsmc_session_state));

    if (session->hnsmc_session_state != HNSMC_STATE_ERROR)
    {
        memset(&pl, 0x00, sizeof(HNSMC_EVENT_PAYLOAD));

        HNSMC_SetSessionState(session, HNSMC_STATE_ERROR);

        /*Cancelling the keep alive timer*/
        HNSMC_Util_CancelAlarm(&session->keep_alive_timeout_alarm_hdl);
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Cancelling KEEP ALIVE ALRAM for session id %x",
            session->hnsmc_session_handle));

        /* cancel the timer turned on before (on session_start or on session_stop) */
        HNSMC_Util_CancelAlarm(&session->action_responce_timeout_alarm_hdl);

        FormStreamFromHttpSessionErrorPayload(session, NULL, &pl);
        /* Update session_error to reflect proper error reason code, this will be checked in HNSMC_NotifySessionErrorAndMGWDisconnectedForDeviceUDN */
        session->session_error = pl.event_payload.hnsmc_ssn_error_pl.ssn_error_reason_code;

        if (NULL != session->listner_cb)
        {
            session->listner_cb(session->hnsmc_session_handle, &pl);
        }
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM state already in error state"));
    }

}

/****************************************************************************
*
*  Function Name:  HNSMC_HandleUpnpActionResult
*  Description   :Handles UPNP Action Results
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_HandleUpnpActionResult(
                                           _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload)
{
    HNSMC_Session *session = NULL;
    HNSMC_ACTION_RESULT_USER_TAG *action_res_user_tag = NULL;

    HNSM_DECLARE_FUNCTION("HNSMC_HandleUpnpActionResult");
    HNSM_LOG_FN_ENTRY() ;

    HNSM_LOG_PARAMS((HNSM_TRACE_INFO_INFO,"payload err[%x], ret status[%x] service handle[%x], user tag[%x]", \
        payload->error_code, payload->ret_status, payload->service_handle, payload->user_tag));


    /*print the document - DEBUG*/
    HNSM_XmlUtilPrintDoc(payload->action_result, (const SYSTEMUTIL_CTX_Context)HNSM_Mem_GetContextHandle());

    /* we need the user_tag in order to identify the session and action to which this result belongs */
    action_res_user_tag = (HNSMC_ACTION_RESULT_USER_TAG*)(payload->user_tag);/*lint !e923 SSM API requiers user tag from usigned long type*/
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"user tag for which results are recieved:[%x]", action_res_user_tag));

    if (HNSM_INT_STATUS_OK != HNSMC_ValidateUpnpActionResultInputParams(payload))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Input parameters provided in CB validation failure "));

    }
    else
    {
        if(NULL == (session = HNSMC_GetSessionByHandle(action_res_user_tag->session_handle)))
        {
            HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Unable to locate session for session handle : [%x]", action_res_user_tag->session_handle));
        }
        else
        {
            HNSMC_ProcessUpnpActionResult(action_res_user_tag->action_type, payload, session);
        }
    }
    if(action_res_user_tag->action_type == HNSM_XML_ActionType_BMS_GetServiceListUpdate)
    {
        HNSMC_ProcessServiceListUpdateResults(payload);
    }
    if (action_res_user_tag != NULL)
    {
        HNSM_Mem_Free(action_res_user_tag);
    }

    if(payload->action_result !=NULL)
    {
        SYSTEMUTIL_XML_Document_free(payload->action_result);
    }
}

static void HNSMC_StreamFromHTTPHandleLicense(
                                        _HNSM_IN_ HNSM_XML_VariableState_LicenseData* license_data,
                                        _HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    HNSMC_STREAM_FROM_HTTP_PARAMS* job_params = NULL;

    HNSM_DECLARE_FUNCTION("HNSMC_StreamFromHTTPHandleLicense");

    IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 17", "License blob received from MGW AVT IntsanceID %u", hnsmc_session->hnsmc_AVTransportID));
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"License data as recieved: blob[%x], blobsize[%x], id[%x], idsize[%x]",
        license_data->license_blob,
        license_data->license_blob_size,
        license_data->license_id, license_data->license_id_size));

    job_params = &hnsmc_session->hnsmc_job_params.stream_from_http_job_params;

    SVM_CopyIntoCMMMemory(license_data->license_blob, license_data->license_blob_size + 1,
                &job_params->license_data.license_blob_tag);

    job_params->license_data.license_blob_size = license_data->license_blob_size;

    HNSM_Mem_Free(license_data->license_blob);

    SVM_CopyIntoCMMMemory(license_data->license_id, license_data->license_id_size + 1,
        &job_params->license_data.license_id_tag);

    job_params->license_data.license_id_size = license_data->license_id_size;

    HNSM_Mem_Free(license_data->license_id);

    if(HNSM_INT_STATUS_OK != HNSMC_ValidateSessionForUpdatehandling(hnsmc_session, HNSMC_UPDATE_LICENSE))
    {
        /*hold the license; donot perform any action*/
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Goign to hold the License with HNSM session"));

        /*Below is CMI memory tag oing to be held with HNSM session*/
    }
    else
    {
        SVM_SetLicenseData(hnsmc_session->xconn_id,
            job_params->license_data.license_id_tag,
            job_params->license_data.license_blob_tag,
            job_params->license_data.license_id_size,
            job_params->license_data.license_blob_size);

        job_params->license_data.license_id_tag = NULL;
        job_params->license_data.license_blob_tag = NULL;
        job_params->license_data.license_id_size = 0;
        job_params->license_data.license_blob_size = 0;
    }
}

static void HNSMC_SendEitPFToSVM(HNSMC_Session* hnsmc_session)
{

    HNSMC_STREAM_FROM_HTTP_PARAMS* job_params = NULL;

    HNSM_DECLARE_FUNCTION("HNSMC_StreamFromHTTPHandleEitPf");

    job_params = &hnsmc_session->hnsmc_job_params.stream_from_http_job_params;

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"EIT PF data as recvd to be sent to SVM: section_zero[%x], section_zero_size[%x], section_one[%x], section_one_size[%x]",
        job_params->eit_pf_data.eit_pf_section_zero,
        job_params->eit_pf_data.eit_pf_section_zero_size,
        job_params->eit_pf_data.eit_pf_section_one,
        job_params->eit_pf_data.eit_pf_section_one_size));


    if(!strcmp(job_params->eit_pf_data.eit_pf_section_zero,"NULL"))
    {
        job_params->eit_pf_data.eit_pf_section_zero = NULL;
        job_params->eit_pf_data.eit_pf_section_zero_size = 0;
    }

    if(!strcmp(job_params->eit_pf_data.eit_pf_section_one,"NULL"))
    {
        job_params->eit_pf_data.eit_pf_section_one = NULL;
        job_params->eit_pf_data.eit_pf_section_one_size = 0;
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"EIT PF data as sent to SVM: section_zero[%x], section_zero_size[%x], section_one[%x], section_one_size[%x]",
        job_params->eit_pf_data.eit_pf_section_zero,
        job_params->eit_pf_data.eit_pf_section_zero_size,
        job_params->eit_pf_data.eit_pf_section_one,
        job_params->eit_pf_data.eit_pf_section_one_size));

    SVM_SetEitPfData(hnsmc_session->xconn_id,
        job_params->eit_pf_data.eit_pf_section_zero,
        job_params->eit_pf_data.eit_pf_section_one,
        job_params->eit_pf_data.eit_pf_section_zero_size,
        job_params->eit_pf_data.eit_pf_section_one_size);

    HNSM_Mem_Free(job_params->eit_pf_data.eit_pf_section_zero);
    HNSM_Mem_Free(job_params->eit_pf_data.eit_pf_section_one);


    job_params->eit_pf_data.eit_pf_section_zero = NULL;
    job_params->eit_pf_data.eit_pf_section_one = NULL;
    job_params->eit_pf_data.eit_pf_section_zero_size = 0;
    job_params->eit_pf_data.eit_pf_section_one_size = 0;

}

static void HNSMC_StreamFromHTTPHandleEitPf(
                                        _HNSM_IN_ HNSM_XML_VariableState_EitPfData* eit_pf_data,
                                        _HNSM_IN_ HNSMC_Session* hnsmc_session)
{

    HNSMC_STREAM_FROM_HTTP_PARAMS* job_params = NULL;

    HNSM_DECLARE_FUNCTION("HNSMC_StreamFromHTTPHandleEitPf");


    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"EIT PF data as recieved: section_zero[%x], section_zero_size[%x], section_one[%x], section_one_size[%x]",
        eit_pf_data->eit_pf_section_zero,
        eit_pf_data->eit_pf_section_zero_size,
        eit_pf_data->eit_pf_section_one,
        eit_pf_data->eit_pf_section_one_size));

    job_params = &hnsmc_session->hnsmc_job_params.stream_from_http_job_params;


    job_params->eit_pf_data.eit_pf_section_zero      = eit_pf_data->eit_pf_section_zero;
    job_params->eit_pf_data.eit_pf_section_zero_size = eit_pf_data->eit_pf_section_zero_size;

    job_params->eit_pf_data.eit_pf_section_one      = eit_pf_data->eit_pf_section_one;
    job_params->eit_pf_data.eit_pf_section_one_size = eit_pf_data->eit_pf_section_one_size;


    if(HNSM_INT_STATUS_OK != HNSMC_ValidateSessionForUpdatehandling(hnsmc_session, HNSMC_UPDATE_EIT_PF))
    {
        /*hold the license; donot perform any action*/
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Goign to hold the License with HNSM session"));

        /*Below is CMI memory tag oing to be held with HNSM session*/
    }
    else
    {
        HNSMC_SendEitPFToSVM(hnsmc_session);
    }
}



static void HNSMC_StreamFromHTTPHandlePMT(
                                        _HNSM_IN_ HNSM_XML_VariableState_PMTData* pmt_data,
                                        _HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    HNSMC_STREAM_FROM_HTTP_PARAMS* job_params = NULL;

    HNSM_DECLARE_FUNCTION("HNSMC_StreamFromHTTPHandlePMT");
    HNSM_LOG_FN_ENTRY();

    job_params = &hnsmc_session->hnsmc_job_params.stream_from_http_job_params;

    SVM_CopyIntoCMMMemory(pmt_data->pmt_data, pmt_data->pmt_data_size,
        &job_params->pmt_data.pmt_mem_tag);

    HNSM_Mem_Free(pmt_data->pmt_data);

    IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START TEMP", "PMT received from MGW"));

    if(HNSM_INT_STATUS_OK != HNSMC_ValidateSessionForUpdatehandling(hnsmc_session, HNSMC_UPDATE_PMT))
    {
        /*hold the license; donot perform any action*/
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Goign to hold the PMT with HNSM session"));

        /*Below is CMI memory tag oing to be held with HNSM session*/
    }
    else
    {
        SVM_SetPMTData(hnsmc_session->xconn_id, job_params->pmt_data.pmt_mem_tag);

        job_params->pmt_data.pmt_mem_tag = NULL;
    }

    HNSM_LOG_FN_EXIT();
}

static void HNSMC_StreamFromHTTPHandleSignalStatus(
                                        _HNSM_IN_ HNSM_MGW_STATUS signal_status,
                                        _HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    HNSMC_STREAM_FROM_HTTP_PARAMS* job_params = NULL;

    HNSM_DECLARE_FUNCTION("HNSMC_StreamFromHTTPHandleSignalStatus");
    HNSM_LOG_FN_ENTRY();

    job_params = &hnsmc_session->hnsmc_job_params.stream_from_http_job_params;

    job_params->mgw_status = signal_status;

    if(HNSM_INT_STATUS_OK != HNSMC_ValidateSessionForUpdatehandling(hnsmc_session, HNSMC_UPDATE_SIGNAL_STATUS))
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Going to hold the Signal Status with HNSM session"));
    }
    else
    {
        SVM_SetMGWSignalStatus(hnsmc_session->xconn_id, job_params->mgw_status);
        job_params->mgw_status = HNSM_MGW_STATUS_UNDEF;
    }

    HNSM_LOG_FN_EXIT();
}

static void HNSMC_StreamFromHTTPHandleCADRMFingerPrint(
                                        _HNSM_IN_ HNSM_XML_VariableState_CADRM_FingerPrint ca_drm_finger_print,
                                        _HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    HNSMC_STREAM_FROM_HTTP_PARAMS* job_params = NULL;

    HNSM_DECLARE_FUNCTION("HNSMC_StreamFromHTTPHandleCADRMFingerPrint");
    HNSM_LOG_FN_ENTRY();

    job_params = &hnsmc_session->hnsmc_job_params.stream_from_http_job_params;

    job_params->ca_drm_finger_print.finger_print_status = FINGER_PRINT_ACTION_STATUS_PENDING;


    job_params->ca_drm_finger_print.ofp_source = ca_drm_finger_print.ofp_source;
    job_params->ca_drm_finger_print.ofp_active = ca_drm_finger_print.ofp_active;
    job_params->ca_drm_finger_print.text_length = ca_drm_finger_print.text_length;

    memcpy_s(job_params->ca_drm_finger_print.region_data,OFP_REGION_DATA_LENGTH,ca_drm_finger_print.region_data,OFP_REGION_DATA_LENGTH);
    memcpy_s(job_params->ca_drm_finger_print.text,MAX_OFP_TEXT_LENGTH,ca_drm_finger_print.text,MAX_OFP_TEXT_LENGTH);

    if(HNSM_INT_STATUS_OK != HNSMC_ValidateSessionForUpdatehandling(hnsmc_session, HNSMC_UPDATE_CADRM_FINGER_PRINT))
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Going to hold the CA DRM Finger print in HNSM session"));
    }
    else
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"XConnection VALID send FP to display"));
        SVM_SetMGWFingerPrint(hnsmc_session->xconn_id, &job_params->ca_drm_finger_print);
        memset_s((void *)&job_params->ca_drm_finger_print,sizeof(HNSM_CADRM_FINGER_PRINT), 0x00, sizeof(HNSM_CADRM_FINGER_PRINT));
        job_params->ca_drm_finger_print.finger_print_status = FINGER_PRINT_ACTION_STATUS_INVALID;
    }

    HNSM_LOG_FN_EXIT();
}

static void HNSMC_StreamFromHTTPHandleCADRMStatus(
                                        _HNSM_IN_ HNSM_XML_VariableState_CADRMStatus ca_drm_status,
                                        _HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    HNSMC_STREAM_FROM_HTTP_PARAMS* job_params = NULL;

    HNSM_DECLARE_FUNCTION("HNSMC_StreamFromHTTPHandleCADRMStatus");
    HNSM_LOG_FN_ENTRY();

    job_params = &hnsmc_session->hnsmc_job_params.stream_from_http_job_params;

    job_params->ca_drm_status.ca_viewing_problem = ca_drm_status.ca_viewing_problem;
    job_params->ca_drm_status.drm_viewing_problem = ca_drm_status.drm_viewing_problem;
    job_params->ca_drm_status.ca_card_error = ca_drm_status.ca_card_error;
    job_params->ca_drm_status.ca_drm_action_status = CA_DRM_ACTION_STATUS_PENDING;

    if(HNSM_INT_STATUS_OK != HNSMC_ValidateSessionForUpdatehandling(hnsmc_session, HNSMC_UPDATE_CADRM_STATUS))
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Going to hold the CA DRM Viewing problem in HNSM session"));
    }
    else
    {
        SVM_SetCADRMStatus(hnsmc_session->xconn_id, &job_params->ca_drm_status);
        memset((void *)&job_params->ca_drm_status, 0x00, sizeof(HNSM_CADRM_STATUS));
        job_params->ca_drm_status.ca_drm_action_status = CA_DRM_ACTION_STATUS_SUCCESS;
    }

    HNSM_LOG_FN_EXIT();
}

static HNSM_INT_STATUS HNSMC_ProcessNewPSIStateVariable(
                                        _HNSM_IN_ HNSM_XML_VariableState_PMTData* pmt_data,
                                        _HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_ProcessNewPSIStateVariable");

    /*both license sublicense index as well as license blob is transm,itted by gatyeway*/
    if((pmt_data->pmt_data != NULL)
        && (pmt_data->pmt_data_size != 0))
    {
        switch(hnsmc_session->hnsmc_job_type)
        {
            case HNSMC_JOB_STREAM_FROM_HTTP:
                HNSMC_StreamFromHTTPHandlePMT(pmt_data, hnsmc_session);
                hnsm_status = HNSM_INT_STATUS_OK;
                break;
            default:
                break;
        }
    }
    else
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Either PMT buffer[%x] received is NULL or PMT size[%x] is received as 0",
            pmt_data->pmt_data,
            pmt_data->pmt_data_size));
    }

    return hnsm_status;
}



static HNSM_INT_STATUS HNSMC_ProcessLicenseData(
                                        _HNSM_IN_ HNSM_XML_VariableState_LicenseData* license_data,
                                        _HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_ProcessLicenseData");
    HNSM_LOG_FN_ENTRY();

    /*Currently  license with license ID as "NULL" and license sublicense index as "NULL" is
    being transmitted by gateway for clear content streaming*/

    /*both license sublicense index as well as license blob is transm,itted by gatyeway*/
    if((license_data->license_id != NULL)
        && (license_data->license_blob != NULL))
    {
        switch(hnsmc_session->hnsmc_job_type)
        {
            case HNSMC_JOB_STREAM_FROM_HTTP:
                HNSMC_StreamFromHTTPHandleLicense(license_data, hnsmc_session);
                hnsm_status = HNSM_INT_STATUS_OK;
                break;
            default:
                break;
        }
    }
    else
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Either of lincense sublicense index or license blob is not availabeke; canot handle "
            "this, var_state->specific.licenseData.license_id[%x], var_state->specific.licenseData.license_blob[%x]",
            license_data->license_id,
            license_data->license_blob));
    }

    return hnsm_status;
}

static HNSM_INT_STATUS HNSMC_ProcessEitPfData(
                                        _HNSM_IN_ HNSM_XML_VariableState_EitPfData* eit_pf_data,                                        _HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_ProcessEitPfData");
    HNSM_LOG_FN_ENTRY();

    if((eit_pf_data->eit_pf_section_zero != NULL)
        && (eit_pf_data->eit_pf_section_one != NULL))
    {
        switch(hnsmc_session->hnsmc_job_type)
        {
            case HNSMC_JOB_STREAM_FROM_HTTP:
                HNSMC_StreamFromHTTPHandleEitPf(eit_pf_data, hnsmc_session);
                hnsm_status = HNSM_INT_STATUS_OK;
                break;
            default:
                break;
        }
    }
    else
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Either of eit_pf_section_zero or eit_pf_section_one is not availabeke; canot handle "
            "this, var_state->specific.eit_pf_data.eit_pf_section_zero[%x], var_state->specific.eit_pf_data.eit_pf_section_one[%x]",
            eit_pf_data->eit_pf_section_zero,
            eit_pf_data->eit_pf_section_one));
    }

    return hnsm_status;
}





/****************************************************************************
*
*  Function Name:  HNSMC_TransportStateTransitioning
*  Description   :Handles Transport State Transitioning
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
void HNSMC_TransportStateTransitioning(
                                        _HNSM_IN_ HNSMC_Session* hnsmc_session,
                                        _HNSM_IN_ SYSTEM_EXCEPTION_Type exception)
{
    HNSMC_EVENT_PAYLOAD event_pl;

    HNSM_DECLARE_FUNCTION("HNSMC_TransportStateTransitioning");
    HNSM_LOG_FN_ENTRY();

    IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 9", "Received Transitioning from MGW AVT IntsanceID %u", hnsmc_session->hnsmc_AVTransportID));

    hnsmc_session->transport_state = E_HNSM_XML_TRANSPORT_STATE_TRANSITIONING;

    HNSMC_FormListenerCallbackEventPayload(
                        HNSMC_EVENT_SESSION_STARTED,
                        hnsmc_session,
                        &exception,
                        &event_pl);

    if (NULL != hnsmc_session->listner_cb)
    {
        hnsmc_session->listner_cb(hnsmc_session->hnsmc_session_handle, &event_pl);
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"session 0x%x transport state now TRANSITIONING",
        hnsmc_session->hnsmc_session_handle));

    /*cancel the action responce timer as no futher responce  is required from
    mediag gateway and client will use keep alive to verify the gateway is alive or not  */
    HNSMC_Util_CancelAlarm(&hnsmc_session->action_responce_timeout_alarm_hdl);
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Cancelling ACTION RESPONCE ALRAM for session id %x",
        hnsmc_session->hnsmc_session_handle));

    /*Send the keep alive to gateway and start the keep Alive timer*/
    HNSMC_SendAVTKeepLive(hnsmc_session);

    HNSMC_SetSessionState(hnsmc_session, HNSMC_STATE_STARTED);

}

/****************************************************************************
*
*  Function Name:  HNSMC_TransportStateStopped
*  Description   :Handles Transport State Stopped Notification
*  Parameters    :
*  Returns       :None
*
*****************************************************************************/
void HNSMC_TransportStateStopped(
                                _HNSM_IN_ HNSMC_Session* hnsmc_session,
                                _HNSM_IN_ SYSTEM_EXCEPTION_Type exception)
{
    E_HNSM_XML_TRANSPORT_STATE old_state = E_HNSM_XML_TRANSPORT_STATE_UNDEF;

    HNSM_DECLARE_FUNCTION("HNSMC_TransportStateStopped");
    HNSM_LOG_FN_ENTRY();

    old_state = hnsmc_session->transport_state;
    hnsmc_session->transport_state = E_HNSM_XML_TRANSPORT_STATE_STOPPED;

    if (exception != SYSTEM_EXCEPTION_TYPE_UNDEF)
    {
        HNSMC_HandleTransportStateStoppedWithException(hnsmc_session,exception);
    }
    else
    {
        if(hnsmc_session->hnsmc_session_state == HNSMC_STATE_STOPPING_STOP_CALLED)
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"old session state is not UNDEF; "
                "takea action onm stopped transport state[%x]", old_state));

            HNSMC_StopOrFailSession(
                                hnsmc_session,
                                HNSMC_EVENT_SESSION_STOPPED,
                                SYSTEM_EXCEPTION_TYPE_UNDEF);
        }
        else
        {
            /* the first transportState is stopped, which is recieved as a result of setAVTTransportUri. There is nothing to do with it */
            if (old_state != E_HNSM_XML_TRANSPORT_STATE_UNDEF)
            {
                HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"old session transport state is not UNDEF and session was not stopped bu UPLAYR"
                    "takea action onm stopped transport state[%x]", old_state));

                /*TODO: this should be proper exception code from server/MGW;*/
                HNSMC_HandleInternalError(hnsmc_session);
            }
        }
    }
}

/****************************************************************************
*  Function Name:  HNSMC_HandleTransportStateStoppedWithException
*  Description   :Handles Gateway Transport State Stopped With Exception
*  Parameters    : HNSMC_Session
*  Returns       : None
*****************************************************************************/
static void HNSMC_HandleTransportStateStoppedWithException(
                                                    _HNSM_IN_ HNSMC_Session *hnsmc_session,
                                                    _HNSM_IN_ SYSTEM_EXCEPTION_Type exception)
{
    HNSMC_EVENT_PAYLOAD     pl;
    HNSM_INT_STATUS         transport_status = (HNSM_INT_STATUS)exception;
    HNSMC_CONNECTION_ID     connection_id;

    HNSM_DECLARE_FUNCTION("HNSMC_HandleTransportStateStoppedWithException");

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"session 0x%x session state %d transport status %d",
                hnsmc_session->hnsmc_session_handle, hnsmc_session->hnsmc_session_state, transport_status));

    if(hnsmc_session->hnsmc_session_state == HNSMC_STATE_STOPPING_STOP_CALLED)
    {   /*Close any old session*/
        HNSMC_StopOrFailSession(hnsmc_session,HNSMC_EVENT_SESSION_STOPPED,SYSTEM_EXCEPTION_TYPE_UNDEF);
    }
    else if(hnsmc_session->hnsmc_session_state != HNSMC_STATE_ERROR)
    {
        memset(&pl, 0x00, sizeof(HNSMC_EVENT_PAYLOAD));
        HNSMC_SetSessionState(hnsmc_session, HNSMC_STATE_ERROR);
        /*Cancelling the keep alive timer*/
        HNSMC_Util_CancelAlarm(&hnsmc_session->keep_alive_timeout_alarm_hdl);
        /* cancel the timer turned on before (on session_start or on session_stop) */
        HNSMC_Util_CancelAlarm(&hnsmc_session->action_responce_timeout_alarm_hdl);
        pl.event = HNSMC_EVENT_SESSION_ERROR;
        pl.user_tag = hnsmc_session->hnsmc_session_handle;
        pl.hnsm_status = HNSM_STATUS_ERROR;

        if(transport_status == HNSM_INT_STATUS_COMMUNICATION_ERROR)
        {
            pl.event_payload.hnsmc_ssn_error_pl.ssn_error_reason_code = HNSMC_SESSION_ERROR_MGW_COMMUNICATION_PROBLEM;
        }
        else if(transport_status == HNSM_INT_STATUS_WRITE_DELAY_ERROR)
        {
            /*DEMUX_OUTPUT_BUFFER_OVERFLOW in Media Gateway Server*/
            pl.event_payload.hnsmc_ssn_error_pl.ssn_error_reason_code = HNSMC_SESSION_ERROR_MGW_READ_DELAY_PROBLEM;
        }
        else
        {
            pl.event_payload.hnsmc_ssn_error_pl.ssn_error_reason_code = HNSMC_SESSION_ERROR_INTERNAL_ERROR;
        }

        hnsmc_session->session_error = pl.event_payload.hnsmc_ssn_error_pl.ssn_error_reason_code;

        if (NULL != hnsmc_session->listner_cb)
        {
            hnsmc_session->listner_cb(hnsmc_session->hnsmc_session_handle, &pl);
        }

        /*On session stop reset f_hnsmc_connection_id values*/
        connection_id.AVTransportID = HNSM_AVT_ID_ILLEGAL;
        connection_id.ConnectionID = HNSM_CM_ID_ILLEGAL;
        connection_id.RcsID = HNSM_RCS_ID_ILLEGAL;
        HNSMC_SetConnectionID(connection_id, FALSE);
    }
}

/****************************************************************************
*
*  Function Name:  HNSMC_TransportStatePlaying
*  Description   :Transport state Playing
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
void HNSMC_TransportStatePlaying(
                                _HNSM_IN_ HNSMC_Session* hnsmc_session,
                                _HNSM_IN_ SYSTEM_EXCEPTION_Type exception)
{
    HNSMC_EVENT_PAYLOAD event_pl;

    HNSM_DECLARE_FUNCTION("HNSMC_TransportStatePlaying");
    HNSM_LOG_FN_ENTRY();

    hnsmc_session->transport_state = E_HNSM_XML_TRANSPORT_STATE_PLAYING;

    HNSMC_FormListenerCallbackEventPayload(
                        HNSMC_EVENT_SESSION_PLAYING,
                        hnsmc_session,
                        &exception,
                        &event_pl);


    /* job moves to starting based on notification from mcm on the client side, and based on the upnp state playing (or paused)*/
    if (NULL != hnsmc_session->listner_cb)
    {
        hnsmc_session->listner_cb(hnsmc_session->hnsmc_session_handle, &event_pl);
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"session 0x%x transport state now PLAYING", hnsmc_session->hnsmc_session_handle));
}

static HNSM_INT_STATUS HNSMC_ProcessSignalStatusData(
                                                        _HNSM_IN_ HNSM_MGW_STATUS signal_status,
                                                        _HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_ProcessSignalStatusData");
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"signal_state=%d", signal_status));

    switch(hnsmc_session->hnsmc_job_type)
    {
        case HNSMC_JOB_STREAM_FROM_HTTP:
            HNSMC_StreamFromHTTPHandleSignalStatus(signal_status, hnsmc_session);
            hnsm_status = HNSM_INT_STATUS_OK;
            break;
        default:
            break;
    }

    return hnsm_status;
}


static HNSM_INT_STATUS HNSMC_ProcessCADRMFingerPrintData(
                                                        _HNSM_IN_ HNSM_XML_VariableState_CADRM_FingerPrint caDrm_finger_print,
                                                        _HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_ProcessCADRMFingerPrintData");

    switch(hnsmc_session->hnsmc_job_type)
    {
        case HNSMC_JOB_STREAM_FROM_HTTP:
            HNSMC_StreamFromHTTPHandleCADRMFingerPrint(caDrm_finger_print, hnsmc_session);
            hnsm_status = HNSM_INT_STATUS_OK;
            break;
        default:
            break;
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"status=%d", hnsm_status));
    return hnsm_status;
}

static HNSM_INT_STATUS HNSMC_ProcessCADRMStatusData(
                                                        _HNSM_IN_ HNSM_XML_VariableState_CADRMStatus caDrmStatus,
                                                        _HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_ProcessCADRMStatusData");

    switch(hnsmc_session->hnsmc_job_type)
    {
        case HNSMC_JOB_STREAM_FROM_HTTP:
            HNSMC_StreamFromHTTPHandleCADRMStatus(caDrmStatus, hnsmc_session);
            hnsm_status = HNSM_INT_STATUS_OK;
            break;
        default:
            break;
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"status=%d", hnsm_status));
    return hnsm_status;
}


static void HNSMC_StreamFromHTTPHandleParental(
                                        _HNSM_IN_ HNSM_XML_VariableState_PRData parental_rating,
                                        _HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    HNSMC_STREAM_FROM_HTTP_PARAMS* job_params = NULL;

    HNSM_DECLARE_FUNCTION("HNSMC_StreamFromHTTPHandleParental");
    HNSM_LOG_FN_ENTRY();

    job_params = &hnsmc_session->hnsmc_job_params.stream_from_http_job_params;

    job_params->pr_status.parental_rating_status = PARENTAL_RATING_ACTION_STATUS_PENDING;
    job_params->pr_status.par_rat = parental_rating.pr_data;

    if(HNSM_INT_STATUS_OK != HNSMC_ValidateSessionForUpdatehandling(hnsmc_session, HNSMC_UPDATE_PR))
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Going to hold the paretnal rating with HNSM session"));
    }
    else
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "hnsmc_session->xconn_id = %d\n", hnsmc_session->xconn_id));
        SVM_SetParentalRating(hnsmc_session->xconn_id, job_params->pr_status);
        memset_s((void *)&job_params->pr_status, sizeof(HNSM_PR_STATUS), 0x00, sizeof(HNSM_PR_STATUS));
        job_params->pr_status.parental_rating_status = PARENTAL_RATING_ACTION_STATUS_SUCCESS;
    }

    HNSM_LOG_FN_EXIT();
}



/****************************************************************************
*
*  Function Name    :  HNSMC_ProcessParentalRating
*  Description         :  Process AVT parental rating
*  Parameters         : different parameters of the functions here
*  Returns              : what this function returns and when
*
*****************************************************************************/
static HNSM_INT_STATUS HNSMC_ProcessParentalRating(
                                                        _HNSM_IN_ HNSM_XML_VariableState_PRData prData,
                                                        _HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_ProcessParentalRating");
    HNSM_LOG_FN_ENTRY();

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "hnsmc_session->hnsmc_job_type = %d",
        hnsmc_session->hnsmc_job_type));

    switch(hnsmc_session->hnsmc_job_type)
    {
        case HNSMC_JOB_STREAM_FROM_HTTP:
            HNSMC_StreamFromHTTPHandleParental(prData, hnsmc_session);
            hnsm_status = HNSM_INT_STATUS_OK;
            break;
        default:
            break;
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"session 0x%x paretnal rating status = %d",
            hnsmc_session->hnsmc_session_handle, hnsm_status));

    return hnsm_status;
}

static SYSTEM_STATUS HNSMC_FreeStateVariableArr(
                                        HNSM_XML_VariableState variable_state_arr[],
                                        ULONG num_var)
{
    unsigned int i;

    HNSM_DECLARE_FUNCTION("NSM_XML_FreeStateVariableArr");

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Start.num_of_state_variables=%d", num_var));

    for (i = 0u; i < num_var; i++)
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"variable type =%d",variable_state_arr[i].variable_type));

        switch (variable_state_arr[i].variable_type)
        {
            case E_HNSM_XML_VariableTypeUndef:
            case E_HNSM_XML_VariableTypeLast:
            case E_HNSM_XML_VariableType_AVT_TransportState:
            case E_HNSM_XML_VariableType_AVT_TransportStatus:
            break;

            case E_HNSM_XML_VariableType_AVT_NewPSI:
                if(variable_state_arr[i].specific.pmtData.pmt_data)
                {
                    HNSM_Mem_Free(variable_state_arr[i].specific.pmtData.pmt_data);
                }
            break;


            case E_HNSM_XML_VariableType_AVT_LicenseDataUpdate:
                if(variable_state_arr[i].specific.licenseData.license_blob)
                {
                    HNSM_Mem_Free(variable_state_arr[i].specific.licenseData.license_blob);
                }
                if(variable_state_arr[i].specific.licenseData.license_id)
                {
                    HNSM_Mem_Free(variable_state_arr[i].specific.licenseData.license_id);
                }
                break;

            default:
            break;
        }

    }


    return SYSTEM_STATUS_OK;

}


/****************************************************************************
*
*  Function Name:  HNSMC_ProcessUPNPStateVariables
*  Description   :Process UPNP State Variables
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
static HNSM_INT_STATUS HNSMC_ProcessUPNPStateVariables(
                                        HNSM_XML_VariableState variable_state_arr[],
                                        ULONG num_var)
{
    unsigned int i;
    HNSMC_Session* hnsmc_session = NULL;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;

        HNSM_DECLARE_FUNCTION("HNSMC_ProcessUPNPStateVariables");
    for (i = 0u; i < num_var; i++)
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"state variable (%x) for instance id %d\n",
            variable_state_arr[i].variable_type,
            variable_state_arr[i].InstanceID));
         /* find the session based on the instance id. */
        if(variable_state_arr[i].variable_type == E_HNSM_XML_VariableType_BMS_ServiceListUpdate)
        {
            hnsm_status = HNSMC_ProcessServiceListUpdateData(variable_state_arr[i].specific.serviceListUpdate);
        }
        else
        {
            if(NULL == (hnsmc_session = HNCMC_SessionGetByAVTInstanceID(variable_state_arr[i].InstanceID)))
            {
                HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Not able to locate session for this AVT instance ID; Free the structure and ignore it"));

                HNSMC_FreeStateVariableArr(variable_state_arr,num_var);
                break;
            }
            else if((variable_state_arr[i].variable_type <= E_HNSM_XML_VariableTypeUndef )
                || (variable_state_arr[i].variable_type >= E_HNSM_XML_VariableTypeLast))
            {
                HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Invalid variable state change recioeved; will be ignored:[%x]",
                    variable_state_arr[i].variable_type));
            }
            else if((hnsmc_session->hnsmc_session_state == HNSMC_STATE_STARTING_PLAY_CALLED) &&
                (variable_state_arr[i].variable_type == E_HNSM_XML_VariableType_AVT_TransportState) &&
                (variable_state_arr[i].specific.transportState == E_HNSM_XML_TRANSPORT_STATE_TRANSITIONING))
            {
                /* Race condition, Transport state transition reached before PLAY_RESPONSE */
                HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Race condition, Transport state transition reached before PLAY_RESPONSE session state "));
                hnsmc_session->hnsmc_job_params.stream_from_http_job_params.transportState_unhandled.variable_type = variable_state_arr[i].variable_type;
                hnsmc_session->hnsmc_job_params.stream_from_http_job_params.transportState_unhandled.InstanceID = variable_state_arr[i].InstanceID;
                hnsmc_session->hnsmc_job_params.stream_from_http_job_params.transportState_unhandled.specific.transportState = variable_state_arr[i].specific.transportState;
                hnsm_status = HNSM_INT_STATUS_OK;

                HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Going to hold the Transport State with HNSM session"));
            }
            /*Ignore the notifications; this is because for fast channel zap scenario we may receive notifications for thje old
            AVt session; If we donot ignore these, we may end up giving notifications for the new channel; thus messing up the whole state m,achine*/
            else if(hnsmc_session->hnsmc_session_state < HNSMC_STATE_STARTING_PLAY_RESPONSE_RECEIVED)
            {
                HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Invalid state of hnsm to receive state variable:state[%d] will be ignored",
                    hnsmc_session->hnsmc_session_state));
            }
            else
            {
                switch (variable_state_arr[i].variable_type)
                {
                    case E_HNSM_XML_VariableType_AVT_TransportState:
                        hnsm_status = HNSMC_ProcessAVTTransportStateVariable(&variable_state_arr[i], hnsmc_session);
                        break;
                    case E_HNSM_XML_VariableType_AVT_NewPSI:
                        hnsm_status = HNSMC_ProcessNewPSIStateVariable(&variable_state_arr[i].specific.pmtData, hnsmc_session);
                        break;
                    case E_HNSM_XML_VariableType_AVT_LicenseDataUpdate:
                        hnsm_status = HNSMC_ProcessLicenseData(&variable_state_arr[i].specific.licenseData, hnsmc_session);
                        break;
                    case E_HNSM_XML_VariableType_AVT_EitPfUpdate:
                        hnsm_status = HNSMC_ProcessEitPfData(&variable_state_arr[i].specific.eitpfData, hnsmc_session);
                        break;
                    case E_HNSM_XML_VariableType_AVT_SSI:
                        hnsm_status = HNSMC_ProcessSignalStatusData(variable_state_arr[i].specific.signalStatus, hnsmc_session);
                        break;
                    case E_HNSM_XML_VariableType_AVT_CADRMStatus:
                        hnsm_status = HNSMC_ProcessCADRMStatusData(variable_state_arr[i].specific.caDrmStatus, hnsmc_session);
                        break;
                    case E_HNSM_XML_VariableType_AVT_CADRM_FingerPrint:
                        hnsm_status = HNSMC_ProcessCADRMFingerPrintData(variable_state_arr[i].specific.caDrmFingerPrint, hnsmc_session);
                        break;
                    case E_HNSM_XML_VariableType_AVT_RBStatus:
                         hnsm_status = HNSMC_ProcessAVTReviewBufferStateVariable(variable_state_arr[i].specific.rbStatus, hnsmc_session);
                        break;
                    case E_HNSM_XML_VariableType_AVT_TransportStatus:
                        hnsm_status = HNSMC_ProcessAVTTransportStatusVariable(&variable_state_arr[i], hnsmc_session);
                        break;
                    case E_HNSM_XML_VariableType_AVT_NewEIT:
                    case E_HNSM_XML_VariableType_AVT_LastPositionChange:
                    case E_HNSM_XML_VariableType_AVT_TransportPlaySpeed:
                    case E_HNSM_XML_VariableType_AVT_EOCI:
                    case E_HNSM_XML_VariableType_AVT_ShowMessage:
                    case E_HNSM_XML_VariableType_AVT_MSSI:
                    case E_HNSM_XML_VariableType_AVT_RecordingInterruption:
                    case E_HNSM_XML_VariableType_AVT_VodStatus:
                    case E_HNSM_XML_VariableType_AVT_SSO:
                    case E_HNSM_XML_VariableType_AVT_NewService:
                    case E_HNSM_XML_VariableType_BMS_ServiceListUpdate:
                       HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Event will be ignored till some time %d", variable_state_arr[i].variable_type ));
                        break;
                    case E_HNSM_XML_VariableTypeLast:
                    case E_HNSM_XML_VariableTypeUndef:
                       HNSM_LOG_ERROR((HNSM_TRACE_INFO_WARN,"unhandled event " ));
                        break;
                    case E_HNSM_XML_VariableType_AVT_PRUpdate:
                        hnsm_status = HNSMC_ProcessParentalRating(variable_state_arr[i].specific.prData, hnsmc_session);
                        break;
                }
            }
        }
    }
    return hnsm_status;
}

#if 0
/****************************************************************************
*
*  Function Name:  HNSMC_ValidateUpnpStateVariableChangeInputParams
*  Description   : Validates UPNP State Variables
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
static HNSM_INT_STATUS HNSMC_ValidateUpnpStateVariableChangeInputParams(
                                            _HNSM_IN_ const HNSMC_UPNP_STATE_CHANGE_PAYLOAD *payload)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    unsigned int device_index;

    HNSM_DECLARE_FUNCTION("HNSMC_ValidateUpnpStateVariableChangeInputParams");

    device_index = payload->user_tag;
    do
    {
        if(device_index >= HNSMC_MAX_REMOTE_DEVICES)
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"device index received in CB is nto rpoper:[%x]", device_index));
            break;
        }

        if(f_hnsmc_devices[device_index].device_AVT_service_handle != payload->service_handle)
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"service handle recieved[%x] is not as expected:[%x]",
                payload->service_handle,
                f_hnsmc_devices[device_index].device_AVT_service_handle));

            break;
        }

        if(payload->values == NULL)
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"payload values for state vairable is recieved as NULL"));
            break;
        }

        hnsm_status = HNSM_INT_STATUS_OK;
    }while(0);

    return hnsm_status;
}
#endif

/****************************************************************************
*
*  Function Name :  HNSMC_HandleUpnpStateVariableChange
*  Description      :Handles UPNP State Variable CHange; state variable change XML is notified frokm SSM UPNP
*  Parameters     :  payload: UPNP state variable change payload whcih consists of state variable change XML
*  Returns           : None
*
*****************************************************************************/
static void HNSMC_HandleUpnpStateVariableChange(
                                            _HNSM_IN_ const HNSMC_UPNP_STATE_CHANGE_PAYLOAD *payload)
{
    HNSM_XML_VariableState variable_state_arr[HNSMC_MAX_STATE_VARIABLES];/*No more than 3 are sent at a time; is it good enough?*/
    ULONG num_var = sizeof(variable_state_arr)/sizeof(HNSM_XML_VariableState);

    HNSM_DECLARE_FUNCTION("HNSMC_HandleUpnpStateVariableChange");

    HNSM_LOG_FN_ENTRY();
#if 0
    /*This cannot be done now because HNSM cannot use its own client handle sicne SSM UPNP rejects
    it so when change XML is notified it is notified on navigator client handle*/
    if(HNSM_INT_STATUS_OK != (hnsm_status = HNSMC_ValidateUpnpStateVariableChangeInputParams(
                                                                                    payload)))
    {
        HNSM_LOG_ERROR(("Input parameters provided in CB validation failure "));
    }
    /* parse the state change document */
    else
#endif
    /*Parse the state variable change XML*/
    if (HNSM_INT_STATUS_OK != HNSM_XML_StateVariable_ParseDoc(payload->values,
                                        variable_state_arr,
                                        &num_var,
                                        (SYSTEMUTIL_CTX_Context)HNSM_Mem_GetContextHandle()))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSM_XML_StateVariable_ParseDoc failure "));
    }
    /*Process the variables which ahve changed*/
    else if(HNSM_INT_STATUS_OK != HNSMC_ProcessUPNPStateVariables(variable_state_arr, num_var))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"HNSMC_ProcessUPNPStateVariables failure "));
    }

    /*Free up the state variable change XML*/
    if(payload->values !=NULL)
    {
        SYSTEMUTIL_XML_Document_free(payload->values);
    }



    HNSM_LOG_FN_EXIT();
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_StopSession
*  Description   : Stops the HNSM Session
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_StopSession(
                    _HNSM_IN_ HNSMC_SESSION_GENERIC_PAYLOAD* ssn_stop_pl)
{
    HNSMC_Session* hnsmc_session = NULL;

    HNSM_DECLARE_FUNCTION("HNSMC_StopSession");
    HNSM_LOG_FN_ENTRY();

    if(NULL == (hnsmc_session = HNSMC_GetSessionByHandle(ssn_stop_pl->hnsmc_session_handle)))
    {
        HNSM_LOG_WARN((HNSM_TRACE_INFO_WARN,"Unable to locate session for session handle : [%x]",
            ssn_stop_pl->hnsmc_session_handle));
    }
    else
    {
        switch(hnsmc_session->hnsmc_job_type)
        {
            case HNSMC_JOB_STREAM_FROM_HTTP:
                (void)HNSMC_PerformStreamFromHTTPJobStop(
                                                    hnsmc_session);
            break;

            default:
                break;
        }
    }

    HNSM_LOG_FN_EXIT();
}


/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_SessionStopRequest
*  Description   :Sends an event to stop the session
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSMC_SessionStopRequest(
                            _HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    HNSMC_SESSION_GENERIC_PAYLOAD stop_session_payload;

    HNSM_DECLARE_FUNCTION("HNSMC_SessionStopRequest");

    stop_session_payload.hnsmc_session_handle = hnsmc_session_handle;

    status = HNSM_SendMessage(
                    (HNSM_EVENT)HNSMC_EV_STOP_SESSION,
                    &stop_session_payload,
                    sizeof(HNSMC_SESSION_GENERIC_PAYLOAD));

    if(HNSM_INT_STATUS_ASYNC != status)
    {
            HNSM_LOG_FATAL((HNSM_TRACE_INFO_FATAL,
                "Sending HNSMC_EV_STOP_SESSION failed for session handle [%x] with status [%x]",
                hnsmc_session_handle,
                status));
    }
    else
    {
        status = HNSM_INT_STATUS_OK;
    }
    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO,"status = [%x]", status));

    return status;

}



HNSM_INT_STATUS HNSMC_PerformSetParamsValidation(
                            _HNSM_IN_ ULONG no_of_params,
                            _HNSM_IN_ HNSMC_PARAMETER* hnsmc_params)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_PerformSetParamsValidation");

    if(((no_of_params > 0) && (no_of_params < HNSMC_MAX_SET_PARAMS))
        && (hnsmc_params != NULL))
    {
        status = HNSM_INT_STATUS_OK;
    }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO,"ret_status = [%x]", status));

    return status;
}


/*******************************************************************************
 *
 *  Function Name : HNSMC_PerformStartParamsValidation
 *  Description      : Performs parameter validation
 *
 *  Parameters    :
 *  Returns          :
 *
 ******************************************************************************/
HNSM_INT_STATUS HNSMC_PerformStartParamsValidation(
                                        _HNSM_IN_ HNSMC_SSN_START_PARAMS* session_params)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_PerformStartParamsValidation");

    if(NULL != session_params)
    {
        switch(session_params->job_type)
        {
            case HNSMC_JOB_STREAM_FROM_HTTP:
                /*Donot need specific validation for start params fro streamf rom HTTP jobtype*/
                status = HNSM_INT_STATUS_OK;
                break;
            default:
                break;
        }
    }
    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO,"ret_status = [%x]", status));

    return status;
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_PerformCreateParamsValidation
*  Description   :Performs create parameter Validation
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS HNSMC_PerformCreateParamsValidation(
                                        _HNSM_IN_ HNSMC_SSN_CREATE_PARAMS* session_params)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_PerformCreateParamsValidation");
    HNSM_LOG_FN_ENTRY();

    if(NULL != session_params)
    {
        switch(session_params->job_type)
        {
            case HNSMC_JOB_STREAM_FROM_HTTP:
                status = HNSMC_StreamFromHttpSessionCreateParamsValidation(
                                    &session_params->ssn_create_params.stream_from_http_ssn_create_params);
                break;
            default:
                break;
        }
    }
    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO,"status = [%x]", status));

    return status;
}

/*done*/
/****************************************************************************
*
*  Function Name:  HNSMC_StreamFromHttpSessionCreateParamsValidation
*  Description   :Session Create Parameters Validation
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
static HNSM_INT_STATUS HNSMC_StreamFromHttpSessionCreateParamsValidation(
                                    _HNSM_IN_ HNSMC_STREAM_FROM_HTTP_SSN_CREATE_PARAMS* ssn_create_params)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_StreamFromHttpSessionCreateParamsValidation");

    HNSM_LOG_PARAMS((HNSM_TRACE_INFO_INFO,"ssn create params:content id[%s], user tag[%x], listener cb function [%x] ",
        ssn_create_params->content_id,
        ssn_create_params->user_tag,
        ssn_create_params->listener_cb_func));

    if(ssn_create_params->content_id != NULL )
    {
        status = HNSM_INT_STATUS_OK;
    }

    return status;
}


void HNSM_GetServiceRefFromGatewayContentURI(UBYTE* gateway_content_uri, SERVICE_REF *serv_ref)
{
    UBYTE* skipped_buffer = NULL;
    UBYTE event_ref_params_read = 0;

    HNSM_DECLARE_FUNCTION("HNSMC_UTIL_FormURI");
    HNSM_LOG_FN_ENTRY();

    if (gateway_content_uri != NULL)
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," URL from client  status [%s] ", gateway_content_uri));

        skipped_buffer = (UBYTE *)strstr((char *)gateway_content_uri, HNSM_STREAM);
        if(skipped_buffer != NULL)
        {
            event_ref_params_read = sscanf(
                            (char *)skipped_buffer,
                            HNSM_STREAM"%hu.%hu.%hu?cnid=%hu",
                            &serv_ref->original_network_id,
                            &serv_ref->transport_stream_id,
                            &serv_ref->service_id,
                            &serv_ref->original_network_id);

            if(event_ref_params_read == HNSM_SERVICE_REF_PARAM)
            {
                HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," serv_ref->service_id [%d]  serv_ref->transport_stream_id  [%d] "
                    "serv_ref->original_network_id [%d]",
                    serv_ref->service_id,
                    serv_ref->transport_stream_id,
                    serv_ref->original_network_id));
            }
         }
    }
    HNSM_LOG_FN_EXIT();
}

void HNSMC_TransportPlaySpeedChange(
                            _HNSM_IN_ HNSMC_Session* hnsmc_session)
{
    HNSM_DECLARE_FUNCTION("HNSMC_TransportPlaySpeedChange");

    HNSMC_EVENT_PAYLOAD event_pl;

    memset(&event_pl, 0x00, sizeof(HNSMC_EVENT_PAYLOAD));
    event_pl.event = HNSMC_EVENT_SESSION_PLAY_SPEED;
    event_pl.user_tag = hnsmc_session->hnsmc_session_handle;
    event_pl.hnsm_status = HNSM_STATUS_SUCCESS;

    if (NULL != hnsmc_session->listner_cb)
    {
        hnsmc_session->listner_cb(hnsmc_session->hnsmc_session_handle, &event_pl);
    }
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"session 0x%x HNSMC_TransportPlaySpeedChange state now PLAYING with new speed",
    hnsmc_session->hnsmc_session_handle));
}

void HNSMC_FormListenerCallbackPlaybackinfoEventPayload(
                            _HNSM_IN_ HNSMC_Session* hnsmc_session, _HNSM_IN_ HNSM_XML_AVT_PLAY_Res *media_info)
{
    HNSM_DECLARE_FUNCTION("HNSMC_FormListenerCallbackPlaybackinfoEventPayload");

    HNSMC_EVENT_PAYLOAD event_pl;

    memset(&event_pl, 0x00, sizeof(HNSMC_EVENT_PAYLOAD));
    event_pl.event = HNSMC_EVENT_SESSION_PLAY_POSITION_RETRIEVED;
    event_pl.user_tag = hnsmc_session->hnsmc_session_handle;

    event_pl.hnsm_status = HNSM_STATUS_SUCCESS;
    event_pl.event_payload.hnsmc_ssn_avt_pl.position = media_info->position;
    event_pl.event_payload.hnsmc_ssn_avt_pl.duration = media_info->duration;

    if (NULL != hnsmc_session->listner_cb)
    {
        hnsmc_session->listner_cb(hnsmc_session->hnsmc_session_handle, &event_pl);
    }
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"session 0x%x play postion is %ld", hnsmc_session->hnsmc_session_handle,media_info->position));
}

static void HNSMC_HandleSTBOpMode(OPERATING_MODES *mode)
{
    HNSMC_CONNECTION_ID connection_id;

    HNSM_DECLARE_FUNCTION("HNSMC_HandleSTBOpMode");
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"stb operating mode %d", *mode));

    if(*mode != NORMAL_MODE)
    {
        /*On standby mode reset f_hnsmc_connection_id values*/
        connection_id.AVTransportID = HNSM_AVT_ID_ILLEGAL;
        connection_id.ConnectionID = HNSM_CM_ID_ILLEGAL;
        connection_id.RcsID = HNSM_RCS_ID_ILLEGAL;
        HNSMC_SetConnectionID(connection_id, FALSE);
    }
}

void HNSMC_SetSTBOpMode(OPERATING_MODES mode)
{
    OPERATING_MODES stb_opt_mode = mode;

    HNSM_SendMessage((HNSM_EVENT)HNSMC_EV_STB_OPERATING_MODE,
                    (void *)&stb_opt_mode,
                    sizeof(OPERATING_MODES));
}


