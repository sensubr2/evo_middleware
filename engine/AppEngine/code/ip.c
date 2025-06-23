/******************************************************************************
*           Copyright (c) 2008       : NDS - News Digital Systems
*
*            P R O P R I E T A R Y       C O N F I D E N T I A L
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name        :  AppEngine
*  Task/Module Name    :  OIG,IPDiagnostics and IP provision Information
*  File Name           :  IP.c
*  Author              :  SHIV KEDIA
*  Originated          :
*
*  Description         :  This File contains all the core call for IPDiagnostics
*                         OIG request/response and IP Provision Info at Engine
*
*******************************************************************************
*
******************************************************************************/

#include "type.h"

#ifdef FEATURE_IP_SUPPORT
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include "type.h"
/* System common headers */
#include "device.h"
#include "xtv1_037.h"
/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apirtc.h"
#include "apioig.h"
#include "apievent.h"
#include "apiprov.h"
#include "apigui.h"
#include "apisienq.h"
#include "apierror.h"
#include "apicagen.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"
#ifdef FEATURE_MULTIDRM_SUPPORT
#include "mdrm_api.h"
#endif

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

#ifdef FEATURE_IP_PDL
#include "mspif.h"
#endif /*FEATURE_IP_PDL*/

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "appip.h"
#include "appevent.h"
#include "ip.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "remotebook.h"
#include "istorage.h"
#include "coresock.h"
#include "dvbsim.h"
#include "streamstate.h"
#include "onsim.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"
#ifdef CSDS_SUPPORT_ENABLED
#include "system_common.h"
#include "csdsc.h"
#include "vws_common.h"
#endif /* CSDS_SUPPORT_ENABLED */
#ifdef FEATURE_AMS
#include "amsdata.h"
#endif
/* For Logger */
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
        #define EPGE_DBG(params)   EPGE_IP_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define NOTIFY_OCT_UPDATE               (0)

#define NOTIFY_CONFIG_FILE_ACQUIRED     (1)

#define DECIMAL_BASE                    (10)

#define  LNB_DELAY_TIME_IN_SECONDS 2
#define  EPGE_NW_CALLBACK_NULL 50
#define  EPGE_NW_IF_RESET_FAILED 200
#define  EPGE_NW_IP_RENEWAL_FAILED 201
#define  EPGE_NW_LNB_UP_FAILED 100

#ifdef FEATURE_MULTIDRM_SUPPORT
#define NUM_MDRM_SERVER_CONFIG_INFO  (1)
#endif

typedef struct
    _EXTENDED_SERVER_INFO_
    {
        IPADDRESS_AND_PORT  ip_add_list_cache[MAX_IP_ADDR_LIST_SIZE];
        BOOLEAN             is_valid_ipadd_list;
        UBYTE               prov_filter;
    }EXTENDED_SERVER_INFO;

typedef struct _AP_PL_PING_REQUEST
{
    PING_HANDLE request_handle;
    ULONG round_trip_time;
    PING_STATUS ping_status;
    PING_ERROR_CODE error_code;
} AP_PL_PING_REQUEST;

typedef struct _AP_PL_NAME_RESOLUTION_REQUEST_STATUS
{
    ULONG  request_handle;
    ASYNC_DNS_STATUS dns_status;
} AP_PL_NAME_RESOLUTION_REQUEST_STATUS;
/*************************** STATIC DATA ******************************/

/* Buffer used to get the response from Core */
OIG_RESPONSE_BUFFER OIG_response_buffer[EPGE_MAX_CONCURRENT_OIG_QUERY];


/* Function pointer registered for OCT event call back*/
static OCTEventHandler              f_OCT_event_handler = NULL;

static ServerStatusHandler          f_server_status_handler = NULL;
static PingRequestStatusHandler     f_ping_request_status_handler = NULL;

static NameResolutionRequestStatusHandler   f_name_resolution_req_handler = NULL;

/* Function pointer registered for OIG event call back*/
static OIGRequestStatusEventHandler f_OIG_event_handler = NULL;

/*Variables foe Server Info List creation/get/destory. */

/* Here we are creating the lsit of servers to support th eipprovision info list*/
static OCT_SERVER_INFORMATION_LIST      f_server_list      = {0, NULL};
static SERVER_INFO_LIST f_server_info_list = {FALSE, 0, {0,NULL}};
static OCT_SERVER_INFORMATION_EX  f_oct_server_info_array[EPGE_IP_NUMBER_OF_SERVER_INFO_URL];
/* END SERVER INFORMATION LIST DATA*/

/*Diagnostics error Info List*/

/* Memory allocation for error information list is dynamically done, and size is based on the requested error group type.
   The max size would be the max number of errors possible within a specified group. */
static DIAG_ERROR_INFO *f_diag_error_info_list = NULL;
/* Below variable used to keep track of error info list of particaulr error group.*/
static BOOLEAN is_valid_error_list = FALSE;
static DIAG_ERROR_TYPE error_info_group_type = UNKNOWN_ERROR_TYPE;

static EXTENDED_SERVER_INFO
f_extended_server_info = {{{{0}}},FALSE,0};

#ifdef CSDS_SUPPORT_ENABLED
static ULONG    f_sgw_cb_handle = 0;                               /* To cache the CB handle for  SGW url callback */
#endif /* CSDS_SUPPORT_ENABLED */
static TIMEUTIL_TIMER f_lnb_callback_timer = {0, NULL, NULL};
static RecoverNetworkStatusHandler f_network_recover_callback = NULL;
static void IPReset(void);
static void LnbCallbackTimeoutProc(TIMEUTIL_TIMER *Timer);
static void StartLNBCallbackTimer(ULONG time_duration, BOOLEAN isPowerOffSuccess);


/************************* STATIC FUNCTIONS ***************************/

/* function for invoking the handler for CAM Messages */
static
    void NotifyServerStatus(_in_ void *payload);

static
    void NotifyOCTEvent(_in_ UBYTE notification_type, _in_ USHORT status);

static
    STATUS handleOIGRequestStatusEvent(_in_ PL_OIG_SERVER_REQUEST_STATUS *payload);
static
    void NotifyOIGRequestStatusEvent(_in_ UBYTE req_status, _in_ USHORT req_tag);

static
    BOOLEAN IsValidServerInfoList(_in_ SERVER_INFO_LIST* server_info_list);
static
    void InitializeServerInfoList(
                    _in_out_ SERVER_INFO_LIST* server_info_list,
                    _in_ UBYTE prov_info_type,
                    _in_ OCT_SERVER_INFORMATION_LIST* oct_server_list);
static
    STATUS createServerInfoList(_in_out_ SERVER_INFO_LIST* server_info_list,
                            _in_out_ PROVISION_INFORMATION * ip_provision_info);
static
    BOOLEAN IsEqualProvisionInfoTypeFilter(_in_ UBYTE first_filter,
                                            _in_ UBYTE second_filter);
static void
    InitializeIPAddressList(_in_ IPADDRESS_AND_PORT *ip_add_info, _out_ PROVISION_INFORMATION *prov_info);

static STATUS
    createIPAddrList( _in_ PROV_INFO_TYPE prov_info_type , _in_out_ PROVISION_INFORMATION * ip_provision_info);

/*static function for diag error info list*/
static BOOLEAN
    IsEqualDiagErrorInfoType(_in_ UBYTE first_filter, _in_ UBYTE second_filter);
static STATUS
    createDiagErrorInfoList( _in_ DIAG_ERROR_TYPE error_group_type ,
                             _out_ DIAG_ERROR_INFO_LIST* error_info_list);

static BOOLEAN isServerInfoChanged(OCT_SERVER_INFO oct_server_info, PROVISION_INFORMATION  provision_info);

static STATUS processOCTServerInfo(void);

static STATUS persistOCTServerInfo(PROVISION_INFORMATION *provision_info, USHORT nvram_index);

static STATUS getProvInfoType(OCT_SERVER_TYPE octServerType, USHORT *serverType);

static PROV_INFO_TYPE MapProvisionInfoType(_in_ PROV_INFO_TYPE prov_type);

static STATUS SetSCGWServerInformation(void);

static STATUS SetProvisionInfoCMDCServerInfo(void);

static STATUS SetProvisionInfoRCMDServerInfo(void);

static STATUS SetProvisionInfoSACSGWServerInfo(void);

static STATUS SetProvisionInfoSCGWServerInfo(void);

#ifdef FEATURE_REMOTEDIAG_PANORAMA
static STATUS SetRemoteDiagServersInfo(PROV_INFO_TYPE prov_info_type);
#endif

#ifdef ENABLE_CMDC_SERVER_PROTOCOL_SUPPORT
static STATUS SetCMDCServerInformation(void);
#endif /*ENABLE_CMDC_SERVER_PROTOCOL_SUPPORT*/

#ifdef FEATURE_DRM_SUPPORT
static STATUS SetSACSCGWServerInformation(void);
#endif

#ifdef FEATURE_VOICE_COMMAND
static STATUS SetVCPWSServerInformation(void);
#endif /* FEATURE_VOICE_COMMAND */


#if (!defined(ENABLE_CMDC_SERVER_PROTOCOL_SUPPORT) || defined(ENABLE_FEATURE_VOD_PHASE3))
static STATUS SetProvisionInfoFromSCGW(_in_ OCT_SERVER_TYPE server_type, _in_ PROV_INFO_TYPE prov_type,
    _in_ ULONG port_number, _in_ PROVISION_INFORMATION *prov_info);
#endif/*ENABLE_CMDC_SERVER_PROTOCOL_SUPPORT || ENABLE_FEATURE_VOD_PHASE3*/

static void PingRequestStatusClbk(_in_ PING_HANDLE request_handle,
    _in_ ULONG round_trip_time, _in_ PING_STATUS ping_status,
    _in_ PING_ERROR_CODE error_code);

static void NameResolutionRequestStatusClbk(_in_ ASYNC_DNS_STATUS dns_status,
    _in_ ULONG  request_handle, _in_ PFHOSTENT *p_host);

static void NotifyPingStatus(AP_PL_PING_REQUEST *payload);

static void NotifyNameResolutionStatus(AP_PL_NAME_RESOLUTION_REQUEST_STATUS *payload);

static STATUS SetProvisionInfoFromOCTServerInfo(_in_ PROV_INFO_TYPE prov_type, _in_ OCT_SERVER_INFO *oct_server_info, _in_out_ PROVISION_INFORMATION *prov_info);

#ifdef CSDS_SUPPORT_ENABLED
static STATUS SecureGatewayURLCallback(CSDSC_SERVICE_TYPE service_type,CSDS_SERVICE_DETAILS *service_details);
#endif /* CSDS_SUPPORT_ENABLED */

/*Generic function to set provision oct server information */
static STATUS SetProvServerInformation(_in_ PROV_INFO_TYPE info_type);

#ifdef FEATURE_AMS
static void LogNetworkResetAction(_in_ AMS_ACTION_ID ams_action_ID, _in_ AMS_NETWORK_RESET *network_reset);
static void GetInterfaceNumber(UBYTE *interface_number);
#endif

/*****************************************************************************
*
* Function Name :   IPEvent_Handler
* Description   :   Event Handler for all the IP related events.
*
* Returns       :   STATUS
*
*
*****************************************************************************/
STATUS
    IPEvent_Handler (_in_ ULONG event, _in_ void* payload)
{
    STATUS status  = OK;

    EPGE_ENTRY_DBG(("IPEvent_Handler"));
    EPGE_DBG(("IPEvent_Handler event=0x%x",event));

    switch(event)
    {
        case EV_OCT_SERVER_NAME_RESOLVED:
            EPGE_DBG((" IPEvent_Handler() EV_OCT_SERVER_NAME_RESOLVED"));
            break;

        case EV_NEW_OCT_ACQ_NOTIFY:
        if (EPGE_NV_MAX_NUMBER_OF_OCT_SERVER_INFO > 0)
        {
        /* On OCT update notification check if any of the server information (name & port number)
           got changed. If there is any change store the updated value in NVRAM. */
            status = processOCTServerInfo();
            EPGE_DBG(("IPEvent_Handler: processOCTServerInfo() returned Status = %d", status));
#ifdef FEATURE_IP_PDL
            /* Set the PAS and SNTP server information with MSP and core respectively.*/
            status |= ENGAPIIPSetPASServerInformation();
            EPGE_DBG(("IPEvent_Handler: setPASServerInformation() returned Status = %d", status));
            status |= ENGAPIIPSetSNTPServerInformation();
            EPGE_DBG(("IPEvent_Handler: SetSNTPServerInformation() returned Status = %d", status));
#endif /*FEATURE_IP_PDL*/

#ifdef FEATURE_VOICE_COMMAND
            status |= SetVCPWSServerInformation();
#endif /*FEATURE_VOICE_COMMAND*/
#ifdef FEATURE_HOUSEHOLD_ID_FROM_UPM_SUPPORT
            status |= SetProvServerInformation(UPM_SERVER_INFO);
#endif /* FEATURE_HOUSEHOLD_ID_FROM_UPM_SUPPORT */
#ifdef FEATURE_SYSTEM_HEALTH_REPORT
            status |= SetProvServerInformation(CSR_SERVER_INFO_EX);
#endif /*FEATURE_SYSTEM_HEALTH_REPORT*/
        }
        status |= SetSCGWServerInformation();
        EPGE_DBG(("IPEvent_Handler: SetSCGWServerInformation() returned Status = %d", status));
#ifdef FEATURE_REMOTEDIAG_PANORAMA
        status |= SetRemoteDiagServersInfo(ACS_SERVER_INFO_EX);
        EPGE_DBG(("IPEvent_Handler: SetRemoteDiagServersInfo(ACS_SERVER_INFO_EX) returned Status = %d", status));
#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
        status |= SetRemoteDiagServersInfo(TMS_SERVER_INFO_EX);
        EPGE_DBG(("IPEvent_Handler: SetRemoteDiagServersInfo(TMS_SERVER_INFO_EX) returned Status = %d", status));
        status |= SetRemoteDiagServersInfo(CONNECTION_MANAGER_INFO_EX);
        EPGE_DBG(("IPEvent_Handler: SetRemoteDiagServersInfo(CONNECTION_MANAGER_INFO_EX) returned Status = %d", status));
#endif
#endif

#ifdef ENABLE_CMDC_SERVER_PROTOCOL_SUPPORT
    status |= SetCMDCServerInformation();
    EPGE_DBG(("IPEvent_Handler: SetCMDCServerInformation() returned Status = %d", status));
#endif /* ENABLE_CMDC_SERVER_PROTOCOL_SUPPORT  */

#ifdef FEATURE_DRM_SUPPORT
        status |= SetSACSCGWServerInformation();
        EPGE_DBG(("IPEvent_Handler: SetSACSCGWServerInformation() returned Status = %d", status));
#endif

            NotifyOCTEvent(NOTIFY_OCT_UPDATE, NEW_OCT_UPDATE_EVENT_ACQUIRED);
            EPGE_DBG((" NotifyOCTEvent() NEW_OCT_UPDATE_EVENT_ACQUIRED"));
            break;
        case EV_NEW_CONFIG_DOC_ACQUIRED:
            NotifyOCTEvent(NOTIFY_CONFIG_FILE_ACQUIRED, NEW_CONFIG_FILE_ACQUIRED);
            EPGE_DBG((" NotifyOCTEvent() EV_NEW_CONFIG_DOC_ACQUIRED"));
            break;
        case EV_OIG_SERVER_REQUEST_STATUS:
            status = handleOIGRequestStatusEvent((PL_OIG_SERVER_REQUEST_STATUS*)payload);
            EPGE_DBG((" handleOIGRequestStatusEvent() Status = %d ", status));
            break;
        case EV_PROV_SERVER_STATUS:
            {
                NotifyServerStatus(payload);
            }
            break;
        case AP_EV_MISC_PING_REQUEST_STATUS_EVENT:
        {
            NotifyPingStatus((AP_PL_PING_REQUEST*)payload);
        }
            break;

        case AP_EV_MISC_NAME_RESOUTION_REQUEST_STATUS_EVENT:
        {
            NotifyNameResolutionStatus((AP_PL_NAME_RESOLUTION_REQUEST_STATUS*)payload);
        }
            break;
        default:
            EPGE_ERROR_DBG(("IPEvent_Handler Called with Unknow Event"));
            break;
    }
    EPGE_DBG(("IPEvent_Handler: Return Status = %u",status));
    EPGE_EXIT_DBG(("IPEvent_Handler"));
    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIIPGetIPDiagnostics
* Description   :   Get the ip diagnostics information for the Network Device Type.
*                   If device type is invalid(default) IPDiagnostics info will be
*                   for active interface
*
* Returns       :   STATUS, and info in passed diagnostics information Union
*
*
*****************************************************************************/
STATUS
    ENGAPIIPGetIPDiagnostics( _in_ DIAGNOSTIC_TYPE diag_info_type,_out_ DIAGNOSTIC_PARAMETER* ipdiagnostics_info,_in_ NW_DEV_TYPE nw_dev_type)
{
    STATUS       status   = ERROR   ;

    EPGE_ENTRY_DBG(("ENGAPIIPGetIPDiagnostics()"));
    EPGE_DBG(("ENGAPIIPGetIPDiagnostics diag_info_type = 0x%x nw_dev_type= %d",diag_info_type,nw_dev_type));

    status = APIGetDiagnosticParameterEx(diag_info_type,ipdiagnostics_info,(ULONG)nw_dev_type);

    EPGE_DBG(("APIGetDiagnosticParameter(): Return Status = %u",status));
    EPGE_EXIT_DBG(("ENGAPIIPGetIPDiagnostics() Exit"));

    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIIPCreateIPAddressList
* Description   :   Get the ip diagnostics information
*
* Returns       :   STATUS, and info in passed diagnostics information Union
*
*
*****************************************************************************/
STATUS ENGAPIIPCreateIPAddressList( _in_ USHORT list_type,
    _in_ USHORT interface_type, _out_ ULONG* list_size, NW_DEV_TYPE object_devicetype)
{
    STATUS       status   = ERROR   ;
    DIAGNOSTIC_TYPE diag_info_type = {0};
    DIAGNOSTIC_PARAMETER  ipdiagnostics_info = {{0}};

    EPGE_ENTRY_DBG(("ENGAPIIPCreateIPAddressList()"));
    EPGE_DBG(("ENGAPIIPCreateIPAddressList list_type = 0x%x interface_type = 0x%x",\
        list_type, interface_type));
    switch(list_type)
    {
    case LIST_TYPE_DNS:
         diag_info_type = (DIAGNOSTIC_TYPE)STB_NI_DNS_SERVER_ADDR_COUNT;
         break;
    case LIST_TYPE_MULTICAST:
         diag_info_type = (DIAGNOSTIC_TYPE)STB_NI_MCAST_ADDR_COUNT;
         break;
    case LIST_TYPE_NMS:
         diag_info_type = (DIAGNOSTIC_TYPE)LI_OOB_NMS_ADDR_COUNT;
         break;
    case LIST_TYPE_INDEXED_STB_INET:
         diag_info_type = (DIAGNOSTIC_TYPE)STB_IP_ADDRESS_COUNT;
         ipdiagnostics_info.ip_address_count.net_interface_info = interface_type;
         ipdiagnostics_info.ip_address_count.ipaddress_type = IPV4_AND_IPV6;
         break;
    case LIST_TYPE_INDEXED_DNS:
         diag_info_type = (DIAGNOSTIC_TYPE)STB_DNS_ADDRESS_COUNT;
         ipdiagnostics_info.ip_address_count.net_interface_info = interface_type;
         ipdiagnostics_info.ip_address_count.ipaddress_type = IPV4_AND_IPV6;
         break;
    case LIST_TYPE_INDEXED_DHCP:
         diag_info_type = (DIAGNOSTIC_TYPE)STB_DHCP_ADDRESS_COUNT;
         ipdiagnostics_info.ip_address_count.net_interface_info = interface_type;
         ipdiagnostics_info.ip_address_count.ipaddress_type = IPV4_AND_IPV6;
         break;
    default:
         status = ERROR;/*Requested type not supported*/
         EPGE_ERROR_DBG(("ENGAPIIPCreateIPAddressList Requested list_type Not avaialbe"));
         break;
    }

        EPGE_DBG(("ENGAPIIPCreateIPAddressList():diag_info_type = %d, interface_type [%d] ",\
        diag_info_type, ipdiagnostics_info.ip_address_count.net_interface_info));

    status = APIGetDiagnosticParameterEx(diag_info_type,&ipdiagnostics_info, object_devicetype);
    EPGE_DBG(("APIGetDiagnosticParameterEx() returned Status = %d ", status));

    if((status == OK) && (list_size!= NULL))
    {
        switch(list_type)
        {
        case LIST_TYPE_DNS:
             *list_size = ipdiagnostics_info.dns_addr_count;
             break;
        case LIST_TYPE_MULTICAST:
             *list_size = ipdiagnostics_info.mcast_addr_count;
             break;
        case LIST_TYPE_NMS:
             *list_size = ipdiagnostics_info.nms_addr_count;
             break;
        case LIST_TYPE_INDEXED_STB_INET:
        case LIST_TYPE_INDEXED_DNS:
        case LIST_TYPE_INDEXED_DHCP:
             *list_size = ipdiagnostics_info.ip_address_count.num_ip_address;
             break;
        default:
             *list_size = 0;
             status = ERROR;
             EPGE_ERROR_DBG(("ENGAPIIPCreateIPAddressList Requested list size is 0."));
             break;
        }
        EPGE_DBG(("ENGAPIIPCreateIPAddressList *list_size = 0x%x",*list_size));
    }
        EPGE_DBG(("ENGAPIIPCreateIPAddressList(): Return Status = %u",status));
        EPGE_EXIT_DBG(("ENGAPIIPCreateIPAddressList()"));
    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIIPGetServerInfoList
* Description   :   Get the ip Provising information
*
* Returns       :   STATUS, and info in passed diagnostics information Union
*
*
*****************************************************************************/
/*    Gets the IP Provision Information */
STATUS
    ENGAPIIPGetServerInfoList( _in_ PROV_INFO_TYPE prov_info_type ,
                             _in_out_ PROVISION_INFORMATION * ip_provision_info,
                             _out_ OCT_SERVER_INFORMATION_LIST* oct_server_list)
    {
        STATUS status       = ERROR;
        BOOLEAN is_valid    = FALSE;
        BOOLEAN is_equal    = FALSE;

        EPGE_ENTRY_DBG(("ENGAPIIPGetServerInfoList()"));

        is_valid = IsValidServerInfoList(&f_server_info_list);

        EPGE_DBG(("ENGAPIIPGetServerInfoList is_valid=%x",is_valid));

        if(is_valid == TRUE)
        {
            is_equal = IsEqualProvisionInfoTypeFilter(f_server_info_list.filter,
                                                      (UBYTE)prov_info_type);
        }
        if(is_equal == FALSE)
        {
            InitializeServerInfoList(&f_server_info_list,
                                      (UBYTE)prov_info_type,&f_server_list);
            status = createServerInfoList(&f_server_info_list,ip_provision_info);
            EPGE_DBG(("createServerInfoList() returned Status = %d ", status));

        }
        else
        {
           status = OK;
        }
        if(status == OK)
        {
            *oct_server_list = f_server_info_list.server_list;
        }
        EPGE_DBG(("ENGAPIIPGetServerInfoList(): Return Status = %u",status));
        EPGE_EXIT_DBG(("ENGAPIIPGetServerInfoList()"));

        return status;
}
/*****************************************************************************
*
* Function Name :   ENGAPIIPDestoryServerInfoList
* Description   :   Get the ip Provising information
*
* Returns       :   STATUS, and info in passed diagnostics information Union
*
*
*****************************************************************************/
/*
Invalidate the Server information list that has been created.
*/
STATUS
    ENGAPIIPDestoryServerInfoList(_in_ PROV_INFO_TYPE prov_info_type)
{
    EPGE_ENTRY_DBG(("ENGAPIIPDestoryServerInfoList"));
    f_server_info_list.is_valid = FALSE;
    EPGE_EXIT_DBG(("ENGAPIIPDestoryServerInfoList"));
    return OK;
}

STATUS
    ENGAPIIPGetIPAddressList( _in_ PROV_INFO_TYPE prov_info_type ,
                             _out_ PROVISION_INFORMATION *ip_provision_info)
{
    STATUS status       = OK;
    BOOLEAN is_equal    = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIIPGetIPAddressList"));
    if(f_extended_server_info.is_valid_ipadd_list == TRUE)  /* checking if the list exists, if so check if the exixting filter(prov_info_type) and  passed filter are same */
    {

        is_equal = IsEqualProvisionInfoTypeFilter(f_extended_server_info.prov_filter, (UBYTE)prov_info_type);
    }
    if(is_equal == FALSE)  /* if the exixting filter(prov_info_type)  passed filter not same create a new list for the passed type*/
    {
        InitializeIPAddressList(f_extended_server_info.ip_add_list_cache, ip_provision_info);
        f_extended_server_info.prov_filter = (UBYTE)prov_info_type;

        status = createIPAddrList(prov_info_type, ip_provision_info);
        is_equal = IsEqualProvisionInfoTypeFilter(f_extended_server_info.prov_filter, (UBYTE)prov_info_type);
    }
    if(status == OK && is_equal)  /* checking if the list exists for the prov type passed if so  update the _out_ param with the  item in the list */
    {
        ip_provision_info->ip_info_list.addr_list = &(f_extended_server_info.ip_add_list_cache[0]);
    }
    EPGE_DBG((" ENGAPIIPGetIPAddressList Status = %u", status));
    EPGE_EXIT_DBG(("ENGAPIIPGetIPAddressList"));
    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIDestoryServerInfoList
* Description   :   Get the ip Provising information
*
* Returns       :   STATUS, and info in passed diagnostics information Union
*
*
*****************************************************************************/
/*
Invalidate the Server information list that has been created.
*/
STATUS
    ENGAPIDestoryIPAddressList(_in_ PROV_INFO_TYPE prov_info_type)
{
    EPGE_ENTRY_DBG(("ENGAPIDestoryIPAddressList"));

    f_extended_server_info.is_valid_ipadd_list = FALSE;
    f_extended_server_info.prov_filter = 0;

    EPGE_EXIT_DBG(("ENGAPIDestoryIPAddressList"));
    return OK;
}

/*****************************************************************************
*
* Function Name :   ENGAPIIPRegisterOCTEventHandler
* Description   :   Event Handler for OCt event.
*
* Returns       :   STATUS
* Registers a handler function for receiving OCT event update. Application will
* be notified only if this is registered.
*
*****************************************************************************/
void
    ENGAPIIPRegisterOCTEventHandler(_in_ OCTEventHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIIPRegisterOCTEventHandler()"));
    f_OCT_event_handler = handler;
    EPGE_EXIT_DBG(("ENGAPIIPRegisterOCTEventHandler"));
}

void
    ENGAPIRegisterServerStatusHandler(_in_ ServerStatusHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIRegisterServerStatusHandler()"));
    f_server_status_handler = handler;
    EPGE_EXIT_DBG(("ENGAPIRegisterServerStatusHandler"));
}

/*****************************************************************************
*
* Function Name :   ENGAPIIPRegisterOIGEventHandler
* Description   :   Event Handler for OIG event.
*
* Returns       :   STATUS
* Registers a handler function for receiving OIG Server Request event.
* Application will be notified only if this is registered.
*
*****************************************************************************/

STATUS
    ENGAPIIPRegisterOIGEventHandler(_in_ OIGRequestStatusEventHandler handler)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIIPRegisterOIGEventHandler()"));
    if(handler != NULL)
    {
        f_OIG_event_handler = handler;
        status = OK;
    }
    EPGE_DBG(("ENGAPIIPRegisterOIGEventHandler(): Return Status = %u",status));
    EPGE_EXIT_DBG(("ENGAPIIPRegisterOIGEventHandler()"));
   return status;
}


/*****************************************************************************
*
* Function Name :   ENGAPIIPOIGSendRequest
* Description   :   Send an OIG Request to OIG Server.
*
* Returns       :   STATUS
*
*
*****************************************************************************/
STATUS
     ENGAPIIPOIGSendRequest( UBYTE* request_query, USHORT request_query_length,
                           USHORT* request_tag,
                           OIG_SERVER_CONFIG_INFO* server_info )
{
    STATUS    status       = ERROR;

#ifdef FEATURE_IP_OIG_CLIENT
    USHORT  loop_index   = 0;

    EPGE_ENTRY_DBG(("ENGAPIIPOIGSendRequest()"));

    if ((NULL != server_info) && (NULL != request_query))
    {
        for(loop_index = 0; loop_index < EPGE_MAX_CONCURRENT_OIG_QUERY; loop_index++)
        {
            /*Find Free slot in the OIG response buffer array.*/
            if (OIG_INVALID_REQUEST_TAG == OIG_response_buffer[loop_index].request_tag)
            {
                EPGE_DBG(("ENGAPIIPOIGSendRequest request_query = %s",request_query));
                status = APIOigSendRequest(request_query, request_query_length,
                                            (UBYTE*)(&OIG_response_buffer[loop_index].response_data),
                                            EPGE_MAX_OIG_RESPONSE_BUFFER_SIZE,
                                            request_tag, server_info);
                EPGE_DBG(("APIOigSendRequest() returned Status = %d (*request_tag)=0x%x", status,*request_tag));
                OIG_response_buffer[loop_index].request_tag = (*request_tag);

                /*OIG send request is done, BREAK the loop here;*/
                break;
            }
            else
            {
                EPGE_DBG(("Exceeded EPGE_MAX_CONCURRENT_OIG_QUERY "));
            }
        }
        if (EPGE_MAX_CONCURRENT_OIG_QUERY == loop_index)
        {
            status = OIG_ERROR_BUFFER_OVERFLOW;
        }
    }
     EPGE_DBG(("ENGAPIIPOIGSendRequest(): Return Status = %u",status));
     EPGE_EXIT_DBG(("ENGAPIIPOIGSendRequest()"));
#else
        EPGE_DBG(("ENGAPIIPOIGSendRequest(): Return Status = %u <FEATURE_IP_OIG_CLIENT> Disable",status));
#endif /* FEATURE_IP_OIG_CLIENT */
     return status;
}
/*****************************************************************************
*
* Function Name :   ENGAPIIPGetOIGResponseData
* Description   :
*
* Returns       :   STATUS
*
*
*****************************************************************************/
STATUS
    ENGAPIIPGetOIGResponseData(PL_OIG_SERVER_REQUEST_STATUS* resp_data)
{
      STATUS    status       = ERROR;
      USHORT    loop_index   = 0;

      EPGE_ENTRY_DBG(("ENGAPIIPGetOIGResponseData()"));

    if (resp_data->request_tag != OIG_INVALID_REQUEST_TAG)
    {
        for (loop_index = 0; loop_index < EPGE_MAX_CONCURRENT_OIG_QUERY; loop_index++)
        {
            if (resp_data->request_tag == OIG_response_buffer[loop_index].request_tag)
            {
                resp_data->request_status   = OIG_response_buffer[loop_index].request_status;
                resp_data->response         = OIG_response_buffer[loop_index].response_data;
                resp_data->response_len     = OIG_response_buffer[loop_index].response_len;
                status = OK;
              break; /*this break is being added to avoid the further looping if tag matches*/
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIIPGetOIGResponseData request_tag mismatch"));
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIIPGetOIGResponseData Invalid request Tag"));
    }
        EPGE_DBG(("ENGAPIIPGetOIGResponseData(): Return Status = %u ",status));
     EPGE_EXIT_DBG(("ENGAPIIPGetOIGResponseData()"));
   return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIIPFreeOIGResponseData
* Description   :   A helper function used to free the OIG response buffer so
*                      that the next OIG querry can make use of this static
*                      buffer slot.
*
* Returns       :   STATUS
*
*
*****************************************************************************/
STATUS
    ENGAPIIPFreeOIGResponseData(USHORT request_Tag)
{
     STATUS status   = ERROR;
     USHORT loop_index  = 0;

    EPGE_ENTRY_DBG(("ENGAPIIPFreeOIGResponseData()"));

    for (loop_index = 0; loop_index < EPGE_MAX_CONCURRENT_OIG_QUERY; loop_index++)
    {
        if ( request_Tag == OIG_response_buffer[loop_index].request_tag )
        {
            OIG_response_buffer[loop_index].request_tag = OIG_INVALID_REQUEST_TAG;

            status = OK;

            break;
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIIPFreeOIGResponseData request_tag mismatch"));
        }
    }
   EPGE_DBG(("ENGAPIIPFreeOIGResponseData(): Return Status = %u",status));
   EPGE_EXIT_DBG(("ENGAPIIPFreeOIGResponseData()"));
    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIIPOIGCancelRequest
* Description   :   Core call to cancel the OIG request with request Tag.
*
* Returns       :   STATUS
*
*
*****************************************************************************/
STATUS
    ENGAPIIPOIGCancelRequest(USHORT request_tag)
{
    STATUS    status       = ERROR;

#ifdef FEATURE_IP_OIG_CLIENT
    USHORT loop_index  = 0;

    EPGE_ENTRY_DBG(("ENGAPIIPOIGCancelRequest()"));
    if (request_tag != 0)
    {
        EPGE_DBG(("ENGAPIIPOIGCancelRequest() request_tag = 0x%X ", request_tag));
        status = APICancelOigRequest(request_tag);
        EPGE_DBG(("APICancelOigRequest() returned Status = %d ", status));
        if (status == OK)
        {
            status = ERROR;
            for (loop_index = 0; loop_index < EPGE_MAX_CONCURRENT_OIG_QUERY; loop_index++)
            {
                if (request_tag == OIG_response_buffer[loop_index].request_tag)
                {
                    OIG_response_buffer[loop_index].request_tag = OIG_INVALID_REQUEST_TAG;
                    status = OK;
                    break;
                }
            }
        }
    }
    EPGE_DBG(("ENGAPIIPOIGCancelRequest(): Return Status = %u ",status));
    EPGE_EXIT_DBG(("ENGAPIIPOIGCancelRequest()"));
  #else
        EPGE_DBG(("ENGAPIIPOIGCancelRequest(): Return Status = %u <FEATURE_IP_OIG_CLIENT> Disable",status));
#endif /*FEATURE_IP_OIG_CLIENT*/
     return status;
}

/*****************************************************************************
*
* Function Name     :   ENGAPIIPSetIPDiagErrorInfo
* Description       :   Get the ip diagnostics ERROR information
*
* Returns               :   STATUS, and info in passed ERROR_INFO structure information
*
*
*****************************************************************************/
STATUS
    ENGAPIIPSetIPDiagErrorInfo( _in_ DIAG_ERROR_TYPE error_type, _in_ DIAG_ERROR_INFO* error_info)
{
    STATUS  status   = ERROR    ;
    UBYTE   size      = 1; /*currently engine is supporting setting of error code of list size one only*/

    EPGE_ENTRY_DBG(("ENGAPIIPSetIPDiagErrorInfo()"));
    EPGE_DBG(("ENGAPIIPSetIPDiagErrorInfo() error_type = 0x%X error_code=0x%x", error_type,error_info->error_code));

    status = APIStoreDiagErrorInfo(error_type,error_info,size);

    EPGE_DBG(("ENGAPIIPSetIPDiagErrorInfo(): Return Status = %u",status));
    EPGE_EXIT_DBG(("ENGAPIIPSetIPDiagErrorInfo()"));
    return status;
}

/*****************************************************************************
*
* Function Name     : ENGAPIIPGetDiagErrorInfoList
* Description       : Get the ip diag error information
*
* Returns           : STATUS, and error info
*
*****************************************************************************/
STATUS
    ENGAPIIPGetDiagErrorInfoList( _in_ DIAG_ERROR_TYPE error_type ,
                                  _out_ DIAG_ERROR_INFO_LIST* error_info_list)
{
    STATUS status           = ERROR;
    BOOLEAN is_equal        = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIIPGetDiagErrorInfoList()"));

    if( error_info_list !=NULL)
    {
        if(is_valid_error_list == TRUE)
        {
            is_equal = IsEqualDiagErrorInfoType(error_info_group_type,error_type);
        }
        if(is_equal == FALSE)
        {
            error_info_list->size =0;
            status = createDiagErrorInfoList(error_type,error_info_list);
        }
        else
        {
            error_info_list->error_info_list = f_diag_error_info_list;
            status = OK;
        }
    }

    EPGE_DBG(("ENGAPIIPGetDiagErrorInfoList(): Return Status = %u",status));
    EPGE_EXIT_DBG(("ENGAPIIPGetDiagErrorInfoList()"));
    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIIPDestoryDiagErrorInfoList
* Description   :   destory the diagnostics error codes info list
*
* Returns       :   STATUS
*
*Invalidate the diag error  information list that has been created.
*****************************************************************************/
STATUS
    ENGAPIIPDestoryDiagErrorInfoList(_in_ DIAG_ERROR_TYPE error_type , _in_out_ DIAG_ERROR_INFO_LIST* error_info_list)
{
    EPGE_ENTRY_DBG(("ENGAPIIPDestoryDiagErrorInfoList"));

    if ( TRUE == IsEqualDiagErrorInfoType(error_info_group_type,error_type))
    {
        /* Free the memory allocated at the time of create error info list*/
        is_valid_error_list = FALSE;
        error_info_group_type = UNKNOWN_ERROR_TYPE;
        APIFree(f_diag_error_info_list);
        f_diag_error_info_list = NULL;
    }
    else
    {
        EPGE_ERROR_DBG(("IsEqualDiagErrorInfoType returns FALSE"));
    }
    EPGE_EXIT_DBG(("ENGAPIIPDestoryDiagErrorInfoList"));
    return OK;
}

STATUS
    ENGAPIIPGetIPProvisionInfo(_in_ PROV_INFO_TYPE prov_info_type , _out_ PROVISION_INFORMATION * ip_provision_info)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIIPGetIPProvisionInfo"));
    EPGE_DBG(("ENGAPIIPGetIPProvisionInfo prov_info_type = 0x%x",prov_info_type));

    if(NULL != ip_provision_info)
    {
        switch(prov_info_type)
        {
        case SI_IP_GROUP_TAG_INFO:
        case CA_IP_GROUP_TAG_INFO:
        case SW_DLD_MCAST_ADDRESS:
            status = ENGAPIIPGetIPAddressList(prov_info_type, ip_provision_info);
            break;
        default:
            prov_info_type = MapProvisionInfoType(prov_info_type);
            status = APIGetProvisionInformation(prov_info_type, ip_provision_info);
            break;
        }
        EPGE_DBG(("APIGetProvisionInformation status =0x%x",status));
    }

    EPGE_EXIT_DBG(("ENGAPIIPGetIPProvisionInfo"));
    return status;
}


/*****************************************************************************
*
* Function Name     :   ENGAPIIPSetIPProvisionInfo
* Description       :   set the provision information
*
* Returns           :   STATUS OK       :Set the info successfully
*                              ERROR    :In case of NULL values
*****************************************************************************/
STATUS
ENGAPIIPSetIPProvisionInfo(_in_ PROV_INFO_TYPE prov_info_type , _in_ PROVISION_INFORMATION * ip_provision_info)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIIPSetIPProvisionInfo"));
    EPGE_DBG(("ENGAPIIPSetIPProvisionInfo prov_info_type = 0x%x",prov_info_type));

    if(ip_provision_info != NULL)
    {
        prov_info_type = MapProvisionInfoType(prov_info_type);
        status = APISetProvisionInformation(prov_info_type,ip_provision_info);
    }
    EPGE_DBG(("ENGAPIIPSetIPProvisionInfo status =0x%x",status));
    EPGE_EXIT_DBG(("ENGAPIIPSetIPProvisionInfo"));
    return status;
}

/*****************************************************************************
*
* Function Name     :   ENGAPIIPPingRemoteHost
* Description       :   Pings the remote host
*
* Returns           :   STATUS OK       :Ping request successfully posted
*                              ERROR:In case of NULL values
*****************************************************************************/
STATUS ENGAPIIPPingRemoteHost(_in_ const BYTE* remote_address,
                         _in_ USHORT  timeout,
                         _in_ USHORT max_retries,
                         _in_ PINGFNCLBK ping_callback_fn,
                         _out_ PING_HANDLE * ping_handle)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIIPPingRemoteHost"));
    EPGE_DBG(("ENGAPIIPPingRemoteHost remote_address = %s", remote_address));
    EPGE_DBG(("ENGAPIIPPingRemoteHost timeout = 0x%x", timeout));
    EPGE_DBG(("ENGAPIIPPingRemoteHost max_retries = 0x%x", max_retries));
    EPGE_DBG(("ENGAPIIPPingRemoteHost ping_callback_fn = 0x%x", ping_callback_fn));

    if((remote_address != NULL) && (ping_callback_fn != NULL) && (ping_handle != NULL) && (timeout != 0) && (max_retries != 0))
    {
        status = APIPingRemoteHost(remote_address, timeout, max_retries,
                            ping_callback_fn, ping_handle);
    }
    EPGE_DBG(("ENGAPIIPPingRemoteHost ping_handle = 0x%x", ping_handle));
    EPGE_DBG(("ENGAPIIPPingRemoteHost status =0x%x", status));

    EPGE_EXIT_DBG(("ENGAPIIPPingRemoteHost"));
    return status;
}

STATUS ENGAPIIPSendPingRequest(_in_ const UBYTE* remote_address,
                         _in_ USHORT  timeout,
                         _in_ USHORT max_retries,
                         _out_ ULONG *ping_handle)

{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIIPSendPingRequest"));
    EPGE_DBG(("ENGAPIIPSendPingRequest max_retries = 0x%x,timeout = 0x%x", max_retries,timeout));

    if((remote_address != NULL) && (ping_handle != NULL) && (timeout != 0) && (max_retries != 0))
    {
        EPGE_DBG(("ENGAPIIPSendPingRequest remote_address = %s", remote_address));
        status = APIPingRemoteHost((BYTE *)remote_address, timeout, max_retries,
                        PingRequestStatusClbk, ping_handle);

        EPGE_DBG(("ENGAPIIPSendPingRequest *ping_handle = 0x%x", *ping_handle));
    }

    EPGE_DBG(("ENGAPIIPSendPingRequest status =0x%x", status));

    EPGE_EXIT_DBG(("ENGAPIIPSendPingRequest"));
    return status;
}


STATUS ENGAPIIPSendPingRequestEx(_in_ const UBYTE* remote_address,
                         _in_ USHORT  timeout,
                         _in_ USHORT max_retries,
                         _in_ NW_DEV_TYPE network_device_type,
                         _out_ ULONG *ping_handle)

{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIIPSendPingRequestEx"));
    EPGE_DBG(("ENGAPIIPSendPingRequestEx max_retries = 0x%x,timeout = 0x%x,network_device_type = %d", max_retries,timeout,network_device_type));

    if((remote_address != NULL) && (ping_handle != NULL) && (timeout != 0)
        && (max_retries != 0) && (network_device_type != INVALID_DEV))
    {
        EPGE_DBG(("ENGAPIIPSendPingRequestEx remote_address = %s", remote_address));
        status = APIPingRemoteHostEx((BYTE *)remote_address, timeout, max_retries,(ULONG)network_device_type,
                        PingRequestStatusClbk, ping_handle);

        EPGE_DBG(("ENGAPIIPSendPingRequestEx *ping_handle = 0x%x", *ping_handle));
    }

    EPGE_DBG(("ENGAPIIPSendPingRequestEx status =0x%x", status));

    EPGE_EXIT_DBG(("ENGAPIIPSendPingRequestEx"));
    return status;
}


void
    ENGAPIRegisterPingRequestHandler(_in_ PingRequestStatusHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIRegisterPingRequestHandler()"));
    EPGE_DBG(("ENGAPIRegisterPingRequestHandler handler[%x]",handler));
    f_ping_request_status_handler = handler;
    EPGE_EXIT_DBG(("ENGAPIRegisterPingRequestHandler"));
}
STATUS ENGAPIIPSendNameResolutionRequest(_in_ UBYTE* name,
                         _in_ ULONG request_type,
                         _in_ ULONG look_in_cache,
                         _out_ ULONG* request_handle)
{
    STATUS status = ERROR;
    ULONG request_flag = 0;
    ASYNC_DNS_QUERY  async_dns_query = {0};
    PFHOSTENT p_host = {0};

    EPGE_ENTRY_DBG(("ENGAPIIPSendNameResolutionRequest"));
    EPGE_DBG(("ENGAPIIPSendNameResolutionRequest request_type = 0x%x,look_in_cache = 0x%x,"
        "request_handle = 0x%x",request_type,look_in_cache,request_handle));

    if((name != NULL) && (request_handle != NULL))
    {
        EPGE_DBG(("ENGAPIIPSendNameResolutionRequest name = %s", name));
        async_dns_query.dns_resp_callback = NameResolutionRequestStatusClbk;

        request_flag = (look_in_cache == 0) ? (request_type| DNS_REQ_TYPE_NO_CACHE) : request_type;

        EPGE_DBG(("ENGAPIIPSendNameResolutionRequest request_flag = 0x%x,", request_flag));

        status = gethostbynameex((char*)name, request_flag, &async_dns_query, &p_host);

        EPGE_DBG(("ENGAPIIPSendNameResolutionRequest:: gethostbynameex:status = %d", status));

        if(status == OK)
        {
            *request_handle = async_dns_query.dns_handle;
            EPGE_DBG(("ENGAPIIPSendNameResolutionRequest:: *request_handle = %d", *request_handle));
        }
    }
    EPGE_DBG(("ENGAPIIPSendNameResolutionRequest status =0x%x", status));

    EPGE_EXIT_DBG(("ENGAPIIPSendNameResolutionRequest"));
    return status;
}

void
    ENGAPIRegisterNameResolutionRequestHandler(_in_ NameResolutionRequestStatusHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIRegisterNameResolutionRequestHandler()"));
    EPGE_DBG(("ENGAPIRegisterNameResolutionRequestHandle handler[%x]",handler));
    f_name_resolution_req_handler = handler;
    EPGE_EXIT_DBG(("ENGAPIRegisterNameResolutionRequestHandler"));
}

#ifdef FEATURE_REMOTEDIAG_PANORAMA
STATUS ENGAPIIPSetRemoteDiagServersInfo(void)
{
    STATUS status = ERROR;
    OCT_SERVER_INFO oct_server_info = {{0}};
    PROVISION_INFORMATION prov_info = {{0}};
    OCT_SERVER_INFORMATION_EX oct_server_info_ex = {{0,}};
    CONNECTION_MANAGER_CONFIG def_connManager_cfg = {0};
    prov_info.server_name_list_ex.oct_server_info_ex = &oct_server_info_ex;
    prov_info.server_name_list_ex.size = 1;
    prov_info.server_name_list_ex.index = 0;

    if (OK == ENGAPIStorageGetOCTServerInfo(SERVER_TYPE_ACS, &oct_server_info))
    {
        status = SetProvisionInfoFromOCTServerInfo(ACS_SERVER_INFO_EX, &oct_server_info, &prov_info);
        EPGE_DBG(("SetProvisionInfoFromOCTServerInfo status =0x%x", status));
    }
#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
    memset(&oct_server_info, 0, sizeof(OCT_SERVER_INFO));
    if (OK == ENGAPIStorageGetOCTServerInfo(SERVER_TYPE_TMS, &oct_server_info))
    {
        status |= SetProvisionInfoFromOCTServerInfo(TMS_SERVER_INFO_EX, &oct_server_info, &prov_info);
        EPGE_DBG(("SetProvisionInfoFromOCTServerInfo status =0x%x", status));
    }

    memset(&oct_server_info, 0, sizeof(OCT_SERVER_INFO));

    if(OK == CLIENT_GetDefaultConnectionManagerConfig(&def_connManager_cfg))
    {
        prov_info.server_name_list_ex.oct_server_info_ex->retries = def_connManager_cfg.retries;
        prov_info.server_name_list_ex.oct_server_info_ex->timeout = def_connManager_cfg.timeout;
    }

    if (OK == ENGAPIStorageGetOCTServerInfo(SERVER_TYPE_CONNECTION_MANAGER, &oct_server_info))
    {
        status |= SetProvisionInfoFromOCTServerInfo(CONNECTION_MANAGER_INFO_EX, &oct_server_info, &prov_info);
        EPGE_DBG(("SetProvisionInfoFromOCTServerInfo status =0x%x", status));
    }
#endif
    return status;
}

#endif

STATUS ENGAPIIPSetOCTServerInformationEx(_in_ OCT_SERVER_TYPE server_type)
{
    STATUS status = NOT_OK;
    USHORT pro_info_type = UNKNOWN_PROV_INFO;
    OCT_SERVER_INFO oct_server_info = {{0}};
    PROVISION_INFORMATION prov_info = {{0}};
    OCT_SERVER_INFORMATION_EX oct_server_info_ex = {{0,}};

    prov_info.server_name_list_ex.oct_server_info_ex = &oct_server_info_ex;
    prov_info.server_name_list_ex.size = 1;
    prov_info.server_name_list_ex.index = 0;

    EPGE_ENTRY_DBG(("ENGAPIIPSetOCTServerInformationEx()"));

    /* If server info is stored in NVRAM then set the same to core */
    if ((OK == ENGAPIStorageGetOCTServerInfo(server_type, &oct_server_info)) ||
        (OK == CLIENT_GetDefaultOCTServerInfo((LONG)server_type, (void*)&oct_server_info)))
    {
        if (OK == getProvInfoType (server_type, &pro_info_type))
        {
            status = SetProvisionInfoFromOCTServerInfo((PROV_INFO_TYPE)pro_info_type, &oct_server_info, &prov_info);
        }
    }
    EPGE_DBG(("ENGAPIIPSetOCTServerInformationEx: status = %d",status));
    EPGE_EXIT_DBG(("ENGAPIIPSetOCTServerInformationEx()"));

    return status;
}

static STATUS SetProvisionInfoCMDCServerInfo(void)
{
    STATUS status = ERROR;
    OCT_SERVER_INFO oct_server_info = {{0}};
    PROVISION_INFORMATION prov_info = {{0}};
    OCT_SERVER_INFORMATION_EX oct_server_info_ex = {{0,}};
    ULONG port_number = 0;
    prov_info.server_name_list_ex.oct_server_info_ex = &oct_server_info_ex;
    prov_info.server_name_list_ex.size = 1;
    prov_info.server_name_list_ex.index = 0;

    /* If CMDC server info is stored in NVRAM then set the same to core */
    if (OK == ENGAPIStorageGetOCTServerInfo(SERVER_TYPE_CMDC, &oct_server_info))
    {
        status = SetProvisionInfoFromOCTServerInfo(CMDC_SERVER_INFO, &oct_server_info, &prov_info);
        if (status != OK)
        {
            EPGE_DBG(("SetProvisionInfoCMDCServerInfo():SetProvisionInfoFromOCTServerInfo() Failed: Status = %d", status));
        }
    }
    if(OK != status)
    {
        memset(&oct_server_info, 0, sizeof(OCT_SERVER_INFO));
        /* If secure gateway info is stored in NVRAM then set the same to core as SCGW info.
            If cmdc info is not set then add offset as specified in client.h and set to core as cmdc info*/
        if (OK == ENGAPIStorageGetOCTServerInfo(SERVER_TYPE_SCGW, &oct_server_info))
        {
            status = SetProvisionInfoFromOCTServerInfo(SC_GW_INFO_EX, &oct_server_info, &prov_info);
            if (status != OK)
            {
                EPGE_DBG(("SetProvisionInfoCMDCServerInfo():SetProvisionInfoFromOCTServerInfo() Failed: Status = %d", status));
            }
#ifndef ENABLE_CMDC_SERVER_PROTOCOL_SUPPORT
            else
            {
                /* Convert the port number to integer*/
                status = ENGAPIAppbaseAtoi(prov_info.server_name_list_ex.oct_server_info_ex->port, &port_number);
                if(OK == status)
                {
                   /*add the offset mentioned in client.h, convert the value to string and then set to core*/
                    status = SetProvisionInfoFromSCGW(SERVER_TYPE_CMDC, CMDC_SERVER_INFO, port_number, &prov_info);
                    if (status != OK)
                    {
                        EPGE_DBG(("SetProvisionInfoCMDCServerInfo():SetProvisionInfoFromSCGW() Failed: Status = %d", status));
                    }
                }
            }
#endif /*ENABLE_CMDC_SERVER_PROTOCOL_SUPPORT*/
        }
    }

    if(OK != status)
    {
        memset(&oct_server_info, 0, sizeof(OCT_SERVER_INFO));
        /* If setting CMDC server from NVRAM failed or is not vailable in nvram then get from client and set to core */
        EPGE_DBG(("SetProvisionInfoCMDCServerInfo CMDC info not set from values in NVRAM. Read from client and set to core"));
        if (OK == CLIENT_GetDefaultOCTServerInfo((LONG)SERVER_TYPE_CMDC, (void*)&oct_server_info))
        {
            status = SetProvisionInfoFromOCTServerInfo(CMDC_SERVER_INFO, &oct_server_info, &prov_info);
            if (status != OK)
            {
                EPGE_DBG(("SetProvisionInfoCMDCServerInfo():SetProvisionInfoFromOCTServerInfo() Failed: Status = %d", status));
            }
        }
    }
    EPGE_DBG(("SetProvisionInfoCMDCServerInfo status = 0x%x ", status));

    return status;
}


static STATUS SetProvisionInfoRCMDServerInfo(void)
{
    STATUS status = ERROR;
#ifdef ENABLE_FEATURE_VOD_PHASE3
    OCT_SERVER_INFO oct_server_info = {{0}};
    PROVISION_INFORMATION prov_info = {{0}};
    OCT_SERVER_INFORMATION_EX oct_server_info_ex = {{0,}};
    ULONG port_number = 0;
    prov_info.server_name_list_ex.oct_server_info_ex = &oct_server_info_ex;
    prov_info.server_name_list_ex.size = 1;
    prov_info.server_name_list_ex.index = 0;

    /* If CMDC server info is stored in NVRAM then set the same to core */
    if (OK == ENGAPIStorageGetOCTServerInfo(SERVER_TYPE_RCMD, &oct_server_info))
    {
        status = SetProvisionInfoFromOCTServerInfo(RCMD_SERVER_INFO, &oct_server_info, &prov_info);
        if (status != OK)
        {
            EPGE_DBG(("SetProvisionInfoRCMDServerInfo():SetProvisionInfoFromOCTServerInfo() Failed: Status = %d", status));
        }
    }
    if(OK != status)
    {
        memset(&oct_server_info, 0, sizeof(OCT_SERVER_INFO));
        /* If secure gateway info is stored in NVRAM then set the same to core as SCGW info.
            If cmdc info is not set then add offset as specified in client.h and set to core as cmdc info*/
        if (OK == ENGAPIStorageGetOCTServerInfo(SERVER_TYPE_SCGW, &oct_server_info))
        {
            status = SetProvisionInfoFromOCTServerInfo(SC_GW_INFO_EX, &oct_server_info, &prov_info);
            if (status != OK)
            {
                EPGE_DBG(("SetProvisionInfoRCMDServerInfo():SetProvisionInfoFromOCTServerInfo() Failed: Status = %d", status));
            }
            else
            {
                /* Convert the port number to integer*/
                status = ENGAPIAppbaseAtoi(prov_info.server_name_list_ex.oct_server_info_ex->port, &port_number);
                if(OK == status)
                {
                   /*add the offset mentioned in client.h, convert the value to string and then set to core*/
                    status = SetProvisionInfoFromSCGW(SERVER_TYPE_RCMD, RCMD_SERVER_INFO, port_number, &prov_info);
                    if (status != OK)
                    {
                        EPGE_DBG(("SetProvisionInfoRCMDServerInfo():SetProvisionInfoFromSCGW() Failed: Status = %d", status));
                    }
                }
            }
        }
    }

    if(OK != status)
    {
        memset(&oct_server_info, 0, sizeof(OCT_SERVER_INFO));
        /* If setting CMDC server from NVRAM failed or is not vailable in nvram then get from client and set to core */
        EPGE_DBG(("SetProvisionInfoRCMDServerInfo CMDC info not set from values in NVRAM. Read from client and set to core"));
        if (OK == CLIENT_GetDefaultOCTServerInfo((LONG)SERVER_TYPE_RCMD, (void*)&oct_server_info))
        {
            status = SetProvisionInfoFromOCTServerInfo(RCMD_SERVER_INFO, &oct_server_info, &prov_info);
            if (status != OK)
            {
                EPGE_DBG(("SetProvisionInfoRCMDServerInfo():SetProvisionInfoFromOCTServerInfo() Failed: Status = %d", status));
            }
        }
    }
#else
    status = OK;
#endif /* ENABLE_FEATURE_VOD_PHASE3 */
    EPGE_DBG(("SetProvisionInfoRCMDServerInfo status = 0x%x ", status));

    return status;
}

static STATUS SetProvisionInfoSACSGWServerInfo(void)
{
    STATUS                  status = ERROR;
#ifdef CSDS_SUPPORT_ENABLED
    SYSTEM_STATUS           csds_status = CSDSC_STATUS_ERROR;
    const char *val = getenv("ENABLE_CSDS");
#endif /* CSDS_SUPPORT_ENABLED */
#ifdef FEATURE_DRM_SUPPORT
    OCT_SERVER_INFO oct_server_info = {{0}};
    PROVISION_INFORMATION prov_info = {{0}};
    OCT_SERVER_INFORMATION_EX oct_server_info_ex = {{0,}};
    prov_info.server_name_list_ex.oct_server_info_ex = &oct_server_info_ex;
    prov_info.server_name_list_ex.size = 1;
    prov_info.server_name_list_ex.index = 0;

#ifdef CSDS_SUPPORT_ENABLED
    if ((val != NULL) && (0 == strcmp(val, "1")))
    {
        csds_status =
            CSDSC_RegisterUrl_Callback(CSDSC_SERVICE_TYPE_LB_SECURE_GATEWAY,
                    SecureGatewayURLCallback, (uint32_t *)&f_sgw_cb_handle);
        if (SYSTEM_STATUS_IS_OK(csds_status))
        {
            status = OK;
        }
    }
#endif /* CSDS_SUPPORT_ENABLED */
    if (OK != status )
    {
        EPGE_DBG(("CSDS SUPPORT NOT ENABLED (or) CSDSC_RegisterUrl_Callback returned error !!!"));
        /* If SAC SCGW server info is stored in NVRAM then set the same to core */
        memset(&oct_server_info, 0, sizeof(OCT_SERVER_INFO));
        if (OK == ENGAPIStorageGetOCTServerInfo(SERVER_TYPE_SAC_SCGW, &oct_server_info))
        {
            status |= SetProvisionInfoFromOCTServerInfo(SAC_SGW_SERVER_INFO_EX, &oct_server_info, &prov_info);
        }
        /* If SAC SCGW server info is not stored in NVRAM but is configured by client, set the same to core */
        else if (OK == CLIENT_GetDefaultOCTServerInfo( (LONG)SERVER_TYPE_SAC_SCGW, (void*)&oct_server_info))
        {
            status |= SetProvisionInfoFromOCTServerInfo(SAC_SGW_SERVER_INFO_EX, &oct_server_info, &prov_info);
        }
    }
    else
    {
        EPGE_DBG(("CSDSC_RegisterUrl_Callback registered sucessfully"));
    }
#else
    status = OK;
#endif
return status;
}

/*
    Function to apply secure gateway address & port number during boot scenario. It will get overridden on handling "EV_NEW_OCT_ACQ_NOTIFY" Event.
    This particular change is requred when Both CMDC & Securegateway address are used.
*/

static STATUS SetProvisionInfoSCGWServerInfo(void)
{
    STATUS status = ERROR;
    OCT_SERVER_INFO oct_server_info = {{0}};
    PROVISION_INFORMATION prov_info = {{0}};
    OCT_SERVER_INFORMATION_EX oct_server_info_ex = {{0,}};
    prov_info.server_name_list_ex.oct_server_info_ex = &oct_server_info_ex;
    prov_info.server_name_list_ex.size = 1;
    prov_info.server_name_list_ex.index = 0;

    /* If SAC SCGW server info is stored in NVRAM then set the same to core */
    memset(&oct_server_info, 0, sizeof(OCT_SERVER_INFO));

    /* If secure gateway info is stored in NVRAM then set the same to core as SCGW info. */
    if (OK == ENGAPIStorageGetOCTServerInfo(SERVER_TYPE_SCGW, &oct_server_info))
    {

        status = SetProvisionInfoFromOCTServerInfo(SC_GW_INFO_EX, &oct_server_info, &prov_info);
        if (status != OK)
        {
            EPGE_DBG(("SetProvisionInfoSGWServerInfo():SetProvisionInfoFromOCTServerInfo() Failed: Status = %d", status));
        }
        else
        {
            EPGE_DBG(("SetProvisionInfoSGWServerInfo():SetProvisionInfoFromOCTServerInfo() Succeded: Status = %d", status));
            EPGE_DBG(("SetProvisionInfoSGWServerInfo(): server_address = [%s] port:  [%s]", oct_server_info.serverName, oct_server_info.portNumber));
        }
    }

    return status;
}


STATUS ENGAPIIPSetSCGWServerInformation(void)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG((" ENGAPIIPSetSCGWServerInformation "));
    status = SetProvisionInfoCMDCServerInfo();
    status |= SetProvisionInfoRCMDServerInfo();
    status |= SetProvisionInfoSACSGWServerInfo();
    if (CLIENT_SetSCGWServerInfoOnBoot() == TRUE)
    {
        status |= SetProvisionInfoSCGWServerInfo();
    }
    EPGE_DBG(("ENGAPIIPSetSCGWServerInformation status = 0x%x ", status));
    EPGE_EXIT_DBG((" ENGAPIIPSetSCGWServerInformation "));
    return status;
}

/* Function to initialize unitialized global variables */
void
    IP_InitGlobals(void)
{
    EPGE_ENTRY_DBG((" IP_InitGlobals "));

    memset( OIG_response_buffer, 0, EPGE_MAX_CONCURRENT_OIG_QUERY * sizeof(OIG_RESPONSE_BUFFER));
    memset( f_oct_server_info_array, 0, EPGE_IP_NUMBER_OF_SERVER_INFO_URL * sizeof(OCT_SERVER_INFORMATION_EX));

    EPGE_EXIT_DBG((" IP_InitGlobals "));
}

STATUS
    IP_Initialize(void)
{
    STATUS          status  = ERROR;
    SNTPC_CONFIG*   config  = NULL;
    UBYTE client_server_index = 0;

    EPGE_ENTRY_DBG(("IP_Initialize enter"));
    status = CLIENT_GetOCTServerClientIndex((LONG)SERVER_TYPE_SNTP, &client_server_index);
    EPGE_DBG(("IP_Initialize: CLIENT_GetOCTServerClientIndex : status = %u",status));

    if(status == ERROR) /*SNTP info is not persisted in NVRAM*/
    {
    CLIENT_GetSNTPServerConfig((void*)&config);

    if(config != NULL)
    {
            status = APISetSntpConfig(config);
            EPGE_DBG(("IP_Initialize: APISetSntpConfig : status = %u",status));
        }
        else
        {
            EPGE_ERROR_DBG(("IP_Initialize: config is NULL!!"));
        }
    }
    else  /* SNTP server info is persist and already configured as a part of persistent_init */
    {
        status = OK;
        EPGE_DBG(("IP_Initialize: SNTP INFO stored in NVRAM and already set with CORE"));
    }

/* Enable Heartbeat operation if ip heartbeat support is enabled */
#ifdef ENABLE_IP_HEARTBEAT_SUPPORT
    APIEnableHeartbeatOperation(TRUE);
#endif

    EPGE_EXIT_DBG(("IP_Initialize"));
    return status;
}

/*****************************************************************************
*
* Function Name :   IsValidServerInfoList
* Description   :   Check for the validity of the Server Info List.
*
* Returns       :   STATUS
*
*****************************************************************************/
static BOOLEAN IsValidServerInfoList(_in_ SERVER_INFO_LIST* server_info_list)
{
    return (server_info_list->is_valid);
}

/*****************************************************************************
*
* Function Name :   InitializeServerInfoList
* Description   :   Initialize the Server Info List Creation.
*
* Returns       :   STATUS
*
*****************************************************************************/
static void
    InitializeServerInfoList(_in_out_ SERVER_INFO_LIST* server_info_list,
                             _in_ UBYTE prov_info_type,
                             _in_ OCT_SERVER_INFORMATION_LIST* oct_server_list)
{
    EPGE_ENTRY_DBG(("InitializeServerInfoList()"));

    server_info_list->filter          = prov_info_type;
    server_info_list->is_valid        = FALSE;
    oct_server_list->oct_server_list_ex  = f_oct_server_info_array;
    oct_server_list->size             = 0;
    server_info_list->server_list     = *oct_server_list;

    EPGE_EXIT_DBG(("InitializeServerInfoList"));
}

/*****************************************************************************
*
* Function Name :   InitializeIPAddressList
* Description   :   Initialize the Server Info List Creation.
*
* Returns       :   STATUS
*
*****************************************************************************/
static void
    InitializeIPAddressList(_in_ IPADDRESS_AND_PORT *ip_add_info, _out_ PROVISION_INFORMATION *prov_info)
{
    prov_info->ip_info_list.addr_list = ip_add_info;
    prov_info->ip_info_list.index     = 0;
    prov_info->ip_info_list.size      = MAX_IP_ADDR_LIST_SIZE;
}

/*****************************************************************************
*
* Function Name :   createServerInfoList
* Description   :   Create the Server Info List.
*
* Returns       :   STATUS
*
*****************************************************************************/
static STATUS
    createServerInfoList( _in_out_ SERVER_INFO_LIST* server_info_list,
                          _in_out_ PROVISION_INFORMATION * ip_provision_info)
{
    STATUS                  status          = ERROR;
    PROV_INFO_TYPE prov_type_mapped = UNKNOWN_PROV_INFO;

    EPGE_ENTRY_DBG(("createServerInfoList()"));

    ip_provision_info->server_name_list_ex.index = (server_info_list->server_list.size);
    ip_provision_info->server_name_list_ex.size  =  EPGE_IP_NUMBER_OF_SERVER_INFO_URL;
    ip_provision_info->server_name_list_ex.oct_server_info_ex = server_info_list->server_list.oct_server_list_ex;
    prov_type_mapped = MapProvisionInfoType((PROV_INFO_TYPE)(server_info_list->filter));

    status = APIGetProvisionInformation(prov_type_mapped,
                                         ip_provision_info);
    EPGE_DBG(("APIGetProvisionInformation( ) returned Status = %d", status));

    if(status == OK)
    {
        if(ip_provision_info->server_name_list_ex.size > EPGE_IP_NUMBER_OF_SERVER_INFO_URL)
        {
             server_info_list->server_list.size = EPGE_IP_NUMBER_OF_SERVER_INFO_URL;
        }
        else
        {
           server_info_list->server_list.size = ip_provision_info->server_name_list_ex.size;
        }
        server_info_list->is_valid = TRUE;
    }

    EPGE_DBG(("createServerInfoList(): Return Status = %u",status));
    EPGE_EXIT_DBG(("createServerInfoList()"));

    return status;
}

static STATUS
    createIPAddrList( _in_ PROV_INFO_TYPE prov_info_type , _in_out_ PROVISION_INFORMATION * ip_provision_info)
{
    STATUS    status          = ERROR;

    status = APIGetProvisionInformation(prov_info_type, ip_provision_info);

    EPGE_DBG(("APIGetProvisionInformation( ) STSTUS = %x", status));

    if(status == OK)
    {
        if(ip_provision_info->ip_info_list.size > MAX_IP_ADDR_LIST_SIZE)
        {
             ip_provision_info->ip_info_list.size = MAX_IP_ADDR_LIST_SIZE;
        }
        f_extended_server_info.is_valid_ipadd_list = TRUE;
    }
    return status;
}

/*****************************************************************************
*
* Function Name :   IsEqualProvisionInfoTypeFilter
* Description   :   Check for the filter Eqality. Here filter is provision Info Type.
*
* Returns       :   STATUS
*
*****************************************************************************/
static BOOLEAN
    IsEqualProvisionInfoTypeFilter(_in_ UBYTE first_filter,
                                   _in_ UBYTE second_filter)
{
    BOOLEAN is_equal = FALSE;

    EPGE_ENTRY_DBG(("IsEqualProvisionInfoTypeFilter()"));
    if (first_filter == second_filter)
    {
        is_equal = TRUE;
    }

    EPGE_DBG(("IsEqualProvisionInfoTypeFilter is_equal=%x",is_equal));
    EPGE_EXIT_DBG(("IsEqualProvisionInfoTypeFilter"));

    return is_equal;
}

/*****************************************************************************
*
* Function Name :   IsEqualDiagErrorInfoType
* Description   :   Check for the filter Eqality. Here filter is error Info Type.
*
* Returns       :   STATUS
*
*****************************************************************************/

static BOOLEAN
    IsEqualDiagErrorInfoType(_in_ UBYTE first_filter, _in_ UBYTE second_filter)
{
    BOOLEAN is_equal = FALSE;

    EPGE_ENTRY_DBG(("IsEqualDiagErrorInfoType()"));

    if (first_filter == second_filter)
    {
        is_equal = TRUE;
    }
    EPGE_DBG(("IsEqualDiagErrorInfoType is_equal=%x",is_equal));
    EPGE_EXIT_DBG(("IsEqualDiagErrorInfoType"));

    return is_equal;
}

/*****************************************************************************
*
* Function Name :   createDiagErrorInfoList
* Description   :   Create the diag error Info List.
*
* Returns       :   STATUS
*
*****************************************************************************/

static STATUS
    createDiagErrorInfoList( _in_ DIAG_ERROR_TYPE error_group_type ,
                             _out_ DIAG_ERROR_INFO_LIST* error_info_list)
{
    STATUS  status              = ERROR;
    UBYTE   error_group_size    = 0; /* It's a IN_OUT parametrs */
    BOOLEAN is_valid_group_type = TRUE;

    EPGE_ENTRY_DBG(("createDiagErrorInfoList()"));

    /* To calculate the error_group_size here we are use the _BASE  of respective error group type from apierror.h.
    The max possible value in that group - Base value, will give the total available error code under that group.
    In future addition of any error code under any error group need change in respective below group case inorder to
    relect the change */
    EPGE_DBG(("createDiagErrorInfoList error_group_type=0x%x ",error_group_type));
    switch(error_group_type)
    {
        case OCT_ACQUISITION:
          error_group_size =DEFAULT_REGION_MISSING -OCT_ACQUISITION_BASE;
        break;

        case CONF_DOC_ACQUISITION:
          error_group_size =CONF_DOC_UNKNOWN -CONF_DOC_ACQUISITION_BASE;
        break;

        case LOCALISATION:
          error_group_size =LOCALISE_SWDWLD_MCAST_NOT_DEFINED -LOCALISE_BASE;
        break;

        case OIG:
          error_group_size =OIG_FECM_QUERY_ERROR-OIG_BASE;
        break;

        case SERVICE_GROUP_ID_ACQUISITION:
          error_group_size =VOD_SERVICE_GROUP_RESOURCES_UNAVAILABLE-VOD_SERVICE_GROUP_ID_ACQUISITION_BASE;
        break;

        case SGW_COMM:
          error_group_size =SGW_AUTHORISATION_ERROR-SGW_BASE;
        break;

        case XTVS_COMM:
          error_group_size =XTVS_PAS_NAME_RESOLUTION_FAILED-XTVS_BASE;
        break;

        case SRM_COMM:
          error_group_size =SRM_SERVICE_UNAVAILABLE-SRM_BASE;
        break;

        case VOD_SERVER_COMM:
          error_group_size =VOD_SERVER_SERVICE_UNAVAILABLE-VOD_SERVER_COMM_BASE;
        break;

        case VOD_GENERAL:
          error_group_size =VOD_GEN_PLAY_ISSUE-VOD_GEN_BASE;
        break;

        case NETWORK_COMM:
          error_group_size =NETWORK_COMM_DHCP_PARAM_MISSING-NETWORK_COMM_ERROR;
        break;

        case HTTP_GENERAL:
          error_group_size =HTTP_CONTENT_GONE-HTTP_GENERAL_ERROR;
        break;

        case RTSP_GENERAL:
        case LAST_ERROR_CODE:
          error_group_size = 1;
        break;

        default:
          error_group_size = 0;
          is_valid_group_type = FALSE;
          EPGE_ERROR_DBG(("Invalid error_group_type"));
        break;
    }
    EPGE_DBG(("createDiagErrorInfoList error_group_size=0x%x ",error_group_size));
    if(f_diag_error_info_list == NULL )
    {
        /*Allocate the memoruy for the error info list. size is calculated base on the requested
        diagnostics error group type */
        f_diag_error_info_list = (DIAG_ERROR_INFO *)APIMalloc(sizeof(DIAG_ERROR_INFO) * error_group_size);
    }

    if((f_diag_error_info_list !=NULL ) && (is_valid_group_type == TRUE))
    {
        status =  APIGetDiagErrorInfo(error_group_type, f_diag_error_info_list,&error_group_size);

        EPGE_DBG(("APIGetDiagErrorInfo( ) returned Status = %d", status));
    }

    if(status == OK)
    {
        /*use the size return by api inorder to add the objects in java list*/
        error_info_list->size   = error_group_size;

        /* Set the is valid flag == TRUE for the requested error group list type. */
        is_valid_error_list = TRUE;

        /*keep the diag _group_type information to check next time equality
            in IsEqualDiagErrorInfoType()*/
        error_info_group_type = error_group_type;
    }
    EPGE_DBG(("createDiagErrorInfoList(): Return Status = %u",status));
    EPGE_EXIT_DBG(("createDiagErrorInfoList()"));
    return status;
}

STATUS ENGAPIGetIPConnectionStatus( _out_ ULONG *ip_connection_status)
{
    STATUS status = ERROR;
    DIAGNOSTIC_TYPE diag_info_type = {0};
    DIAGNOSTIC_PARAMETER ip_diagnostics_info = {{0}};

    EPGE_ENTRY_DBG(("ENGAPIGetIPConnectionStatus()"));

    diag_info_type = STB_IP_CONNECTION_STATUS;

    status = APIGetDiagnosticParameter(diag_info_type, &ip_diagnostics_info);
    EPGE_DBG(("ENGAPIGetIPConnectionStatus : APIGetDiagnosticParameter : Status = [%d] ,ip_connection_status is [%d]"
                    , status, ip_diagnostics_info.ip_status));
    if(OK == status)
    {
        *ip_connection_status = ip_diagnostics_info.ip_status;
    }

    EPGE_EXIT_DBG(("ENGAPIGetIPConnectionStatus()"));
    return status;
}

STATUS ENGAPIGetIPConnectionState(_in_ ULONG interface_type, _in_ UBYTE device_type,
    _out_ ULONG *ip_connection_state)
{
    STATUS status = ERROR;
    COMM_LINK_STATE link_state = COMM_LINK_ERROR;
    COMM_LINK_IF_TYPE comm_link_type = RETURN_PATH_BOTH_UNAVAILABLE;

    EPGE_ENTRY_DBG(("ENGAPIGetIPConnectionState()"));

    if (ip_connection_state == NULL)
    {
        EPGE_ERROR_DBG(("ENGAPIGetIPConnectionState: NULL parameter passed."));
        EPGE_EXIT_DBG(("ENGAPIGetIPConnectionState()"));
        return status;
    }

    switch (interface_type)
    {
    case RETURN_PATH_RS232:
        comm_link_type = COMM_LINK_IF_RS232;
        break;

    case RETURN_PATH_CABLE:
        comm_link_type = COMM_LINK_IF_CABLE;
        break;

    case RETURN_PATH_PSTN:
#ifdef USE_INT_PSTN
        comm_link_type = COMM_LINK_IF_INT_PSTN;
#elif (defined USE_EXT_PSTN)
        comm_link_type = COMM_LINK_IF_EXT_PSTN;
#endif  /* USE_EXT_PSTN */
        break;

    case RETURN_PATH_ETHERNET:
        comm_link_type = COMM_LINK_IF_ETHERNET;
        break;

    default:
        break;
    }

    status = APIOfsGetCommLinkState(comm_link_type, device_type, &link_state);

    EPGE_DBG(("ENGAPIGetIPConnectionState: status = %d, comm_link_type = %d, deviceType = %d, link_state = %d",
                status, comm_link_type, device_type, link_state));

    if (OK == status)
    {
        *ip_connection_state = link_state ;
    }

    EPGE_EXIT_DBG(("ENGAPIGetIPConnectionState()"));

    return status;
}

STATUS ENGAPIGetMulticastAddress(_in_ ULONG stream_type, _in_ ULONG connection_type,
                                    _out_ IPADDRESS_AND_PORT *ip_address_and_port)
{
    STATUS status = ERROR;
    XCONNECTION xConnection = XCONNECTION_INVALID;
    DIAGNOSTIC_TYPE diag_info_type = {0};
    DIAGNOSTIC_PARAMETER ip_diagnostics_info = {{0}};

    EPGE_ENTRY_DBG(("ENGAPIGetMulticastAddress()"));

    status = APIGetXConnectionByType(&xConnection, connection_type);
    EPGE_DBG(("ENGAPIGetMulticastAddress : APIGetXConnectionByType : Status = [%d] , xConnection = [%d]"
                    , status, xConnection));
    if(OK == status)
    {
        diag_info_type = MULTICAST_GROUP_ADDR;
        ip_diagnostics_info.multicast_group_info.xconnection = xConnection;
        ip_diagnostics_info.multicast_group_info.ip_stream_type = stream_type;

        status = APIGetDiagnosticParameter(diag_info_type, &ip_diagnostics_info);
        EPGE_DBG(("ENGAPIGetMulticastAddress : APIGetDiagnosticParameter : Status = [%d] ", status));
        if ((OK == status) && (ip_address_and_port != NULL))
        {
            ip_address_and_port->port = ip_diagnostics_info.multicast_group_info.multicast_addr.port;
            ip_address_and_port->ipaddr.type = ip_diagnostics_info.multicast_group_info.multicast_addr.ipaddr.type;
            if (ip_address_and_port->ipaddr.type == IPV4_ADDRESS_TYPE)
            {
                ip_address_and_port->ipaddr.address.IPv4_Address = ip_diagnostics_info.multicast_group_info.multicast_addr.ipaddr.address.IPv4_Address;
            }
            else
            {
                memcpy(ip_address_and_port->ipaddr.address.IPv6_Address, ip_diagnostics_info.multicast_group_info.multicast_addr.ipaddr.address.IPv6_Address, IPV6_ADDRESS_LENGTH);
            }
        }
    }
    EPGE_EXIT_DBG(("ENGAPIGetMulticastAddress()"));
    return status;
}

/*****************************************************************************
*
* Function Name :   isServerInfoChanged
* Description   :   Compare the server informations(name and port number)
*
* Returns       :   TRUE - If there is a difference in the server name or port number.
*                   FALSE - If there are same.
*
*
*****************************************************************************/

static BOOLEAN isServerInfoChanged(OCT_SERVER_INFO oct_server_info, PROVISION_INFORMATION  provision_info)
{
    BOOLEAN is_changed = FALSE;
    BOOLEAN is_equal_server_name = FALSE;
    BOOLEAN is_equal_port_num = FALSE;

    EPGE_ENTRY_DBG(("isServerInfoChanged()"));

    APIStrCmp ((const UBYTE *)oct_server_info.serverName, (const UBYTE *) provision_info.server_name_list_ex.oct_server_info_ex->server, &is_equal_server_name);
    APIStrCmp ((const UBYTE *)oct_server_info.portNumber, (const UBYTE *) provision_info.server_name_list_ex.oct_server_info_ex->port, &is_equal_port_num);

    if((is_equal_server_name == FALSE) || (is_equal_port_num == FALSE))
    {
        is_changed = TRUE;
        EPGE_DBG(("isServerInfoChanged(): Server info(name/port) is different"));
    }
    else
    {
        EPGE_DBG(("isServerInfoChanged(): Server info(name/port) not changed"));
    }

    EPGE_EXIT_DBG(("isServerInfoChanged()"));
    return is_changed;

}

/*****************************************************************************
*
* Function Name :   processOCTServerInfo
* Description   :   It reads OIG, SNTP and PAS server information stored in OCT server
*                   and sets the acquired information in NVRAM.
*
* Returns       :   OK - On Success
*                   ERROR - On Failure
*
*
*****************************************************************************/
static STATUS processOCTServerInfo(void)
{
    STATUS status = ERROR;
    PROVISION_INFORMATION  provision_info = {{0}};
    USHORT slot_index = 0, pro_info_type = 0;
    USHORT max_oct_server_info = EPGE_NV_MAX_NUMBER_OF_OCT_SERVER_INFO;
    OCT_SERVER_TYPE *client_oct_servers = NULL;
    OCT_SERVER_INFO oct_server_info = {{0}};
    ULONG port_number = 0;
    USHORT offset = 0;

    EPGE_ENTRY_DBG(("processOCTServerInfo()"));

    provision_info.server_name_list_ex.size = 1; /* number of server info requested */
    provision_info.server_name_list_ex.index = 0; /* array index from which retrieve the information*/
    provision_info.server_name_list_ex.oct_server_info_ex = (OCT_SERVER_INFORMATION_EX*) APIMalloc((provision_info.server_name_list_ex.size) * sizeof(OCT_SERVER_INFORMATION_EX));

    if (provision_info.server_name_list_ex.oct_server_info_ex != NULL)
    {
        status = CLIENT_GetOCTServerClientOrder((void**)&client_oct_servers);
        EPGE_DBG(("processOCTServerInfo: CLIENT_GetNVRAMOCTServerOrder( ) returned Status = %d", status));

        if((status != ERROR) && (client_oct_servers != NULL))
        {
            /* Get the server information stored in OCT server through core API and store the values in NVRAM.
            Write the server info to NVRAM only in case there is a difference in
            the values stored in NVRAM and read from core.
            */
            for (slot_index = 0; (slot_index < max_oct_server_info) && (status != ERROR); slot_index++)
            {
                status = getProvInfoType (client_oct_servers[slot_index], &pro_info_type);
                if (status == OK)
                {
                    memset(provision_info.server_name_list_ex.oct_server_info_ex->server, 0, sizeof(provision_info.server_name_list_ex.oct_server_info_ex->server));
                    status = ENGAPIIPGetIPProvisionInfo((PROV_INFO_TYPE)pro_info_type, &provision_info);
                    EPGE_DBG(("processOCTServerInfo: ENGAPIIPGetIPProvisionInfo( ) is returned with status = %d", status));
                    EPGE_DBG(("processOCTServerInfo: ENGAPIIPGetIPProvisionInfo( ) server name = %s, port number = %s",
                    provision_info.server_name_list_ex.oct_server_info_ex->server,
                    provision_info.server_name_list_ex.oct_server_info_ex->port));

                    status |= ENGAPIStorageGetOCTServerInfo(client_oct_servers[slot_index], &oct_server_info);
                    EPGE_DBG(("processOCTServerInfo: ENGAPIStorageGetOCTServerInfo( ) is returned with status = %d", status));
#ifndef ENABLE_CMDC_SERVER_PROTOCOL_SUPPORT
                    /* if server type is CMDC add client port offset to provision info before comparison */
                    if ((OK == status) && (SERVER_TYPE_CMDC == client_oct_servers[slot_index]))
                    {
                        status = CLIENT_GetServerPortOffset(client_oct_servers[slot_index], &offset);
                        if (OK == status)
                        {
                            status |= ENGAPIAppbaseAtoi(provision_info.server_name_list_ex.oct_server_info_ex->port, &port_number);
                            APPBASE_Itoa((port_number + offset), provision_info.server_name_list_ex.oct_server_info_ex->port, DECIMAL_BASE);
                        }
                    }
#endif/*ENABLE_CMDC_SERVER_PROTOCOL_SUPPORT*/
                    if (status == OK && isServerInfoChanged(oct_server_info, provision_info) == TRUE)
                    {
                        status = persistOCTServerInfo(&provision_info, slot_index);
                        EPGE_DBG(("processOCTServerInfo: persistOCTServerInfo( ) returned Status = %d", status));
                    }
                }
            }
        }
        APIFree((void *)provision_info.server_name_list_ex.oct_server_info_ex);
    }
    else
    {
        EPGE_FATAL_DBG(("processOCTServerInfo: APIMalloc Failed size %d", (provision_info.server_name_list_ex.size) * sizeof(OCT_SERVER_INFORMATION_EX)));
    }

    EPGE_EXIT_DBG(("processOCTServerInfo()"));

    return status;
}

/*****************************************************************************
*
* Function Name :   persistOCTServerInfo
* Description   :   Write OCT server info to NVRAM
*
* Returns       :   OK - On Success
*                   ERROR - On Failure
*
*
*****************************************************************************/
static STATUS persistOCTServerInfo(PROVISION_INFORMATION *provision_info, USHORT nvram_index)
{
    STATUS status = ERROR;
    NVRAM_OCT_SERVER_INFO server_info = {0};

    EPGE_ENTRY_DBG(("persistOCTServerInfo()"));

    server_info._inuse_and_checksum = (UBYTE)0;
    memset(server_info.server_address, 0, sizeof(server_info.server_address));
    memcpy(server_info.server_address,
        provision_info->server_name_list_ex.oct_server_info_ex->server,
        sizeof(server_info.server_address));
    memcpy(server_info.port_number,
        provision_info->server_name_list_ex.oct_server_info_ex->port,
        sizeof(server_info.port_number));

    status = STORAGE_PutOCTServerInfo(&server_info, nvram_index);
    EPGE_DBG(("persistOCTServerInfo: STORAGE_PutOCTServerInfo( ) returned Status = %d", status));
    EPGE_EXIT_DBG(("persistOCTServerInfo()"));

    return status;
}

static STATUS getProvInfoType(OCT_SERVER_TYPE octServerType, USHORT *serverType)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("getProvInfoType()"));
    switch(octServerType)
    {
        case SERVER_TYPE_OIG:
            *serverType = OQTP_INFO_EX;
            break;
        case SERVER_TYPE_PAS:
            *serverType = XTV_SERVER_INFO_EX;
            break;
        case SERVER_TYPE_SNTP:
            *serverType = SNTP_SERVER_INFO_EX;
            break;
        case SERVER_TYPE_SCGW:
            *serverType = SC_GW_INFO_EX;
            break;
        case SERVER_TYPE_CMDC:
            /* If CMDC server url needs to fetch from OCT then
            CMDC server type must be set with CMDC provision type.
            If not CMDC server follows SCGW server url in from OCT */
#ifdef ENABLE_CMDC_SERVER_PROTOCOL_SUPPORT
            *serverType = CMDC_SERVER_INFO;
#else
            *serverType = SC_GW_INFO_EX;
#endif/*ENABLE_CMDC_SERVER_PROTOCOL_SUPPORT*/
            break;
        case SERVER_TYPE_SAC_SCGW:
            *serverType = SAC_SGW_SERVER_INFO_EX;
            break;
        case SERVER_TYPE_ACS:
            *serverType = ACS_SERVER_INFO_EX;
            break;
        case SERVER_TYPE_TMS:
            *serverType = TMS_SERVER_INFO_EX;
            break;
        case SERVER_TYPE_CONNECTION_MANAGER:
            *serverType = CONNECTION_MANAGER_INFO_EX;
            break;
        case SERVER_TYPE_VCPWS:
            *serverType = VCPWS_SERVER_INFO_EX;
            break;
        case SERVER_TYPE_UPM:
            *serverType = UPM_SERVER_INFO;
            break;
        case SERVER_TYPE_CSR:
            *serverType = CSR_SERVER_INFO_EX;
            break;
        default:
            status = ERROR;
            break;
    }

    EPGE_EXIT_DBG(("getProvInfoType()"));

    return status;
}

#ifdef FEATURE_IP_PDL
/*****************************************************************************
*
* Function Name :   ENGAPIIPSetPASServerInformation
* Description   :   Set the server address and port number with MSP
*
* Returns       :   OK - On Success
*                   ERROR - On Failure
*
*
*****************************************************************************/

STATUS ENGAPIIPSetPASServerInformation(void)
{
    STATUS status = ERROR;
    UBYTE client_server_index = 0;
    NVRAM_OCT_SERVER_INFO pasServerInfo = {0};
    OCT_SERVER_TYPE PASServerType = SERVER_TYPE_PAS;
    UBYTE pasInfo[MAX_SERV_STR_LEN + MAX_PORT_STR_LEN + 1] = {0};

    EPGE_ENTRY_DBG(("ENGAPIIPSetPASServerInformation()"));

    status = CLIENT_GetOCTServerClientIndex((LONG)PASServerType, &client_server_index);

    status |= STORAGE_GetOCTServerInfo (&pasServerInfo, client_server_index);

    if (status == OK)
    {
        APIStrCpy((UBYTE*)&pasInfo, (const UBYTE*)&(pasServerInfo.server_address));

        APIStrCat((UBYTE*)&pasInfo, (const UBYTE*)":");

        APIStrCat((UBYTE*)&pasInfo, (const UBYTE*)&(pasServerInfo.port_number));

        EPGE_DBG(("ENGAPIIPSetPASServerInformation: PAS server info = %s", pasInfo));

        status = MSP_SetProperty(E_MSP_PROP_DLD_PAS_URL, &pasInfo);

        EPGE_DBG(("ENGAPIIPSetPASServerInformation: MSP_SetProperty( ) returned Status = %d", status));
    }

    EPGE_EXIT_DBG(("ENGAPIIPSetPASServerInformation()"));

    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIIPSetSNTPServerInformation
* Description   :   Fill the SNTPC_CONFIG structure and sets this value with core.
*
* Returns       :   OK - On Success
*                   ERROR - On Failure
*
*
*****************************************************************************/

STATUS ENGAPIIPSetSNTPServerInformation(void)
{
    STATUS status = ERROR;
    UBYTE client_server_index = 0;
    NVRAM_OCT_SERVER_INFO SNTPServerInfo = {0};
    OCT_SERVER_TYPE SNTPServerType = SERVER_TYPE_SNTP;
    SNTPC_CONFIG sntp_config = {0, {{0}}};

    EPGE_ENTRY_DBG(("ENGAPIIPSetSNTPServerInformation()"));


    status = CLIENT_GetOCTServerClientIndex((LONG)SNTPServerType, &client_server_index);

    status |= STORAGE_GetOCTServerInfo(&SNTPServerInfo, client_server_index);

    if (status == OK)
    {
        sntp_config.op_mode = SNTP_SERVER_MODE_UNICAST;
        sntp_config.config.unicast.server_selection_alg = SNTP_SSA_UNSPECIFIED;
        sntp_config.config.unicast.num_servers = 1;
        memcpy(sntp_config.config.unicast.details[0].server_address,
            SNTPServerInfo.server_address,
            sizeof(SNTPServerInfo.server_address));
        sntp_config.config.unicast.details[0].use_default_params = TRUE;
        sntp_config.config.unicast.poll_interval = _8_SECONDS;
        EPGE_DBG(("ENGAPIIPSetSNTPServerInformation(): server_address = %s", SNTPServerInfo.server_address));
        status =  APISetSntpConfig(&sntp_config);
        EPGE_DBG(("ENGAPIIPSetSNTPServerInformation(): APISetSntpConfig( ) returned Status = %d", status));
    }

    EPGE_EXIT_DBG(("ENGAPIIPSetSNTPServerInformation()"));

    return status;
}
#endif /*FEATURE_IP_PDL*/

#ifdef FEATURE_VOICE_COMMAND
/*****************************************************************************
*
* Function Name :   ENGAPIIPSetVCPWSServerInformation
* Description   :   Set the vcpws server info into core cache.
*
* Returns       :   OK - On Success
*                   ERROR - On Failure
*
*
*****************************************************************************/

STATUS ENGAPIIPSetVCPWSServerInformation(void)
{
    STATUS status = ERROR;
    OCT_SERVER_INFO oct_server_info = {{0}};
    PROVISION_INFORMATION prov_info = {{0}};
    OCT_SERVER_INFORMATION_EX oct_server_info_ex = {{0,}};

    prov_info.server_name_list_ex.oct_server_info_ex = &oct_server_info_ex;
    prov_info.server_name_list_ex.size = 1;
    prov_info.server_name_list_ex.index = 0;

    EPGE_ENTRY_DBG(("ENGAPIIPSetVCPWSServerInformation()"));

    /* If VCPWS server info is stored in NVRAM then set the same to core */
    if (OK == (status = ENGAPIStorageGetOCTServerInfo(SERVER_TYPE_VCPWS, &oct_server_info)))
    {
        status |= SetProvisionInfoFromOCTServerInfo(VCPWS_SERVER_INFO_EX, &oct_server_info, &prov_info);
    }
    /* If VCPWS server info is not stored in NVRAM but is configured by client, set the same to core */
    else if (OK == (status = CLIENT_GetDefaultOCTServerInfo((LONG)SERVER_TYPE_VCPWS, (void*)&oct_server_info)))
    {
        status |= SetProvisionInfoFromOCTServerInfo(VCPWS_SERVER_INFO_EX, &oct_server_info, &prov_info);
    }
    EPGE_DBG(("ENGAPIIPSetVCPWSServerInformation: status =  %d", status));

    EPGE_EXIT_DBG(("ENGAPIIPSetVCPWSServerInformation()"));

    return status;
}

static STATUS SetVCPWSServerInformation(void)
{
    STATUS status = ERROR;
    PROVISION_INFORMATION prov_info = {{0}};
    OCT_SERVER_INFORMATION_EX oct_server_info_ex = {{0,}};
    ULONG port_number = 0;

    prov_info.server_name_list_ex.oct_server_info_ex = &oct_server_info_ex;
    prov_info.server_name_list_ex.size = 1;
    prov_info.server_name_list_ex.index = 0;

    status = APIGetProvisionInformation(VCPWS_SERVER_INFO_EX, &prov_info);
    EPGE_DBG(("SetVCPWSServerInformation():APIGetProvisionInformation() Status = %d", status));

    if (status == OK)
    {
        EPGE_DBG(("SetVCPWSServerInformation():Server: %s and Port: %s",
                       prov_info.server_name_list_ex.oct_server_info_ex->server,
                       prov_info.server_name_list_ex.oct_server_info_ex->port));
        if(OK != APISetProvisionInformation(VCPWS_SERVER_INFO_EX, &prov_info))
        {
            status = ERROR;
            EPGE_DBG(("SetVCPWSServerInformation():APISetProvisionInformation() Failed: Status = %d", status));
        }
    }

    return status;
}
#endif /*FEATURE_VOICE_COMMAND*/

static STATUS SetProvServerInformation(_in_ PROV_INFO_TYPE info_type)
{
    STATUS status = ERROR;
    PROVISION_INFORMATION prov_info = {{0}};
    OCT_SERVER_INFORMATION_EX oct_server_info_ex = {{0,}};
    ULONG port_number = 0;

    EPGE_DBG(("SetProvServerInformation: info_type = %d",info_type));
    prov_info.server_name_list_ex.oct_server_info_ex = &oct_server_info_ex;
    prov_info.server_name_list_ex.size = 1;
    prov_info.server_name_list_ex.index = 0;

    status = APIGetProvisionInformation(info_type, &prov_info);
    EPGE_DBG(("SetProvServerInformation():APIGetProvisionInformation() Status = %d", status));

    if (status == OK)
    {
        EPGE_DBG(("SetProvServerInformation():Server: %s and Port: %s",
                       prov_info.server_name_list_ex.oct_server_info_ex->server,
                       prov_info.server_name_list_ex.oct_server_info_ex->port));
        if(OK != APISetProvisionInformation(info_type, &prov_info))
        {
            status = ERROR;
        }
    }

    EPGE_DBG(("SetProvServerInformation(): status = %d", status));
    return status;
}

/*****************************************************************************
*
* Function Name :   IP_RecoverOctServerInfo
* Description   :   Recovers all the element of nvram octserver slot data.
*
* Returns       :   OK - On Success
*                   ERROR - On Failure
*
*
*****************************************************************************/

STATUS IP_RecoverOctServerInfo(void)
{
    STATUS nvram_status = ERROR;
    STATUS status       = ERROR;
    USHORT oct_server_index = 0;
    USHORT max_oct_server_info = EPGE_NV_MAX_NUMBER_OF_OCT_SERVER_INFO;
    OCT_SERVER_TYPE *oct_server_type = NULL;
    OCT_SERVER_INFO serverInfo = {{0}};
    NVRAM_OCT_SERVER_INFO nvram_oct_server_info = {0};

    EPGE_ENTRY_DBG(("IP_RecoverOctServerInfo()"));

    CLIENT_GetOCTServerClientOrder((void**)&oct_server_type);

    for(oct_server_index = 0; oct_server_index < max_oct_server_info; oct_server_index++)
    {
        nvram_status = STORAGE_GetOCTServerInfo(&nvram_oct_server_info, oct_server_index);
        EPGE_DBG(("IP_RecoverOctServerInfo(): NVRAM_GetOCTserverInfo() returned Status = %d, oct_server_index = %d", nvram_status, oct_server_index));
        if((nvram_status == NSTATUS_ERROR_CSUM) || (nvram_status == NSTATUS_ERROR_EMPTY))
        {
            if(OK == CLIENT_GetDefaultOCTServerInfo(oct_server_type[oct_server_index],(void*)&serverInfo))
            {
                nvram_oct_server_info._inuse_and_checksum = (UBYTE)0;
                memcpy(nvram_oct_server_info.server_address,
                    serverInfo.serverName,
                    sizeof(serverInfo.serverName));
                memcpy(nvram_oct_server_info.port_number,
                    serverInfo.portNumber,
                    sizeof(serverInfo.portNumber));
                nvram_status = STORAGE_PutOCTServerInfo(&nvram_oct_server_info,oct_server_index);
            }
            status = OK;
        }
    }

    EPGE_EXIT_DBG(("IP_RecoverOctServerInfo\n"));
    return status;
}

/*****************************************************************************
*
* Function Name :   SetProvisionInfoFromSCGW
* Description   :   get the offset from client, add the offset to port
*                   and set the PROVISION_INFORMATION.
*
* Returns       :   OK - On Success
*                   ERROR - On Failure
*
*
*****************************************************************************/

#if (!defined(ENABLE_CMDC_SERVER_PROTOCOL_SUPPORT) || defined(ENABLE_FEATURE_VOD_PHASE3))
static STATUS SetProvisionInfoFromSCGW(OCT_SERVER_TYPE server_type, PROV_INFO_TYPE prov_type, ULONG port_number, PROVISION_INFORMATION *prov_info)
{
    USHORT offset = 0;
    STATUS status = ERROR;

    status = CLIENT_GetServerPortOffset(server_type, &offset);
    if ((OK != status) && ((SERVER_TYPE_CMDC == server_type) || (SERVER_TYPE_RCMD == server_type)))
    {
        status = CLIENT_GetServerPortOffset(SERVER_TYPE_SCGW, &offset);
        EPGE_DBG(("SetProvisionInfoFromSCGW(): SERVER_TYPE_CMDC/SERVER_TYPE_RCMD not defined in client. Check for SERVER_TYPE_SCGW"));
    }

    if (status == OK)
    {
        APPBASE_Itoa((port_number + offset),
            prov_info->server_name_list_ex.oct_server_info_ex->port, DECIMAL_BASE);
        EPGE_DBG(("SetProvisionInfoFromSCGW(): Server[%s] and Port[%s]",
            prov_info->server_name_list_ex.oct_server_info_ex->server,
            prov_info->server_name_list_ex.oct_server_info_ex->port));
        status =  APISetProvisionInformation(prov_type, prov_info);
        EPGE_DBG(("SetProvisionInfoFromSCGW(): APISetProvisionInformation():Status = %d", status));
        status = OK;
    }
    return status;
}

#endif/*ENABLE_CMDC_SERVER_PROTOCOL_SUPPORT || ENABLE_FEATURE_VOD_PHASE3*/

/*****************************************************************************
*
* Function Name :   SetSCGWServerInformation
* Description   :   Get the PROVISION_INFORMATION from CMDC and
*                   add offset to the port number set the values with core.
*
* Returns       :   OK - On Success
*                   ERROR - On Failure
*
*
*****************************************************************************/
static STATUS SetSCGWServerInformation(void)
{
    STATUS status = ERROR;
    PROVISION_INFORMATION prov_info = {{0}};
    OCT_SERVER_INFORMATION_EX oct_server_info_ex = {{0,}};
    ULONG port_number = 0;

    prov_info.server_name_list_ex.oct_server_info_ex = &oct_server_info_ex;
    prov_info.server_name_list_ex.size = 1;
    prov_info.server_name_list_ex.index = 0;

    status = APIGetProvisionInformation(SC_GW_INFO_EX, &prov_info);
    EPGE_DBG(("SetSCGWServerInformation():APIGetProvisionInformation() Status = %d", status));

    if (status == OK)
    {
        status = APISetProvisionInformation(SC_GW_INFO_EX, &prov_info);
        /* If CLIENT_OCT_SERVER_PROTOCOLS not defined then SCGW url address is
           used for setting CMDC URL with offset defined in client.h.
           In this case both SCGW and CMDC share same server URL*/
        if (status == OK)
        {
            status = ENGAPIAppbaseAtoi(prov_info.server_name_list_ex.oct_server_info_ex->port, &port_number);
            EPGE_DBG(("SetSCGWServerInformation():ENGAPIAppbaseAtoi():Port [%d]Status [%d]",port_number, status));

            if (status == OK)
            {
#ifndef ENABLE_CMDC_SERVER_PROTOCOL_SUPPORT
                    status = SetProvisionInfoFromSCGW(SERVER_TYPE_CMDC, CMDC_SERVER_INFO, port_number, &prov_info);
                    if (status != OK)
                    {
                        EPGE_DBG(("SetSCGWServerInformation():SetProvisionInfoFromSCGW() Failed: Status = %d", status));
                    }
#endif /* ENABLE_CMDC_SERVER_PROTOCOL_SUPPORT  */

#ifdef ENABLE_FEATURE_VOD_PHASE3
                    status |= SetProvisionInfoFromSCGW(SERVER_TYPE_RCMD, RCMD_SERVER_INFO, port_number, &prov_info);
                    if (status != OK)
                    {
                        EPGE_DBG(("SetSCGWServerInformation():SetProvisionInfoFromSCGW() Failed: Status = %d", status));
                    }
#endif /* ENABLE_FEATURE_VOD_PHASE3  */
            }
        }
        else
        {
            EPGE_DBG(("SetSCGWServerInformation():APISetProvisionInformation() Failed: Status = %d", status));
        }
    }

    return status;
}

/*****************************************************************************
*
* Function Name :   SetSCGWServerInformation
* Description   :   Get the PROVISION_INFORMATION from CMDC and
*                   add offset to the port number set the values with core.
*
* Returns       :   OK - On Success
*                   ERROR - On Failure
*
*
*****************************************************************************/
#ifdef ENABLE_CMDC_SERVER_PROTOCOL_SUPPORT
static STATUS SetCMDCServerInformation(void)
{
    STATUS status = ERROR;
    PROVISION_INFORMATION prov_info = {{0}};
    OCT_SERVER_INFORMATION_EX oct_server_info_ex = {{0,}};
    ULONG port_number = 0;

    prov_info.server_name_list_ex.oct_server_info_ex = &oct_server_info_ex;
    prov_info.server_name_list_ex.size = 1;
    prov_info.server_name_list_ex.index = 0;

    status = APIGetProvisionInformation(CMDC_SERVER_INFO, &prov_info);
    EPGE_DBG(("SetCMDCServerInformation():APIGetProvisionInformation() Status = %d", status));

    if (status == OK)
    {
        EPGE_DBG(("SetCMDCServerInformation():Server: %s and Port: %s",
                       prov_info.server_name_list_ex.oct_server_info_ex->server,
                       prov_info.server_name_list_ex.oct_server_info_ex->port));
        if(OK != APISetProvisionInformation(CMDC_SERVER_INFO, &prov_info))
        {
            status = ERROR;
            EPGE_DBG(("SetCMDCServerInformation():APISetProvisionInformation() Failed: Status = %d", status));
        }
    }
    return status;
}
#endif/*ENABLE_CMDC_SERVER_PROTOCOL_SUPPORT */

#ifdef FEATURE_DRM_SUPPORT
/*****************************************************************************
*
* Function Name :   SetSACSCGWServerInformation
* Description   :   Get the PROVISION_INFORMATION for DRMS and set the values with core.
*
* Returns       :   OK - On Success
*                   ERROR - On Failure
*
*
*****************************************************************************/
static STATUS SetSACSCGWServerInformation(void)
{
    STATUS status = ERROR;
    PROVISION_INFORMATION prov_info = {{0}};
    SGW_SERVER_INFO sgw_server_info = {{0}};

    prov_info.sac_sgw_server_info_list.sac_sgw_server_info = &sgw_server_info;
    prov_info.sac_sgw_server_info_list.size = 1;
    prov_info.sac_sgw_server_info_list.index = 0;

    status = APIGetProvisionInformation(SAC_SGW_SERVER_INFO_EX, &prov_info);
    EPGE_DBG(("SetSACSCGWServerInformation():APIGetProvisionInformation() Status = %d", status));
    EPGE_DBG(("SetSACSCGWServerInformation(): APIGetProvisionInformation() server name = %s, port number = %s",
        sgw_server_info.server,
        sgw_server_info.port));

    if (status == OK)
    {
        status = APISetProvisionInformation(SAC_SGW_SERVER_INFO_EX, &prov_info);
    }

    EPGE_DBG(("SetSACSCGWServerInformation(): APISetProvisionInformation() Status = %d", status));

    return status;
}
#endif

#ifdef FEATURE_REMOTEDIAG_PANORAMA
static STATUS SetRemoteDiagServersInfo(PROV_INFO_TYPE prov_info_type)
{
    STATUS status = ERROR;
    PROVISION_INFORMATION prov_info = {{0}};
    OCT_SERVER_INFORMATION_EX oct_server_info_ex = {{0,}};

    prov_info.server_name_list_ex.oct_server_info_ex = &oct_server_info_ex;
    prov_info.server_name_list_ex.size = 1;
    prov_info.server_name_list_ex.index = 0;

    status = APIGetProvisionInformation(prov_info_type, &prov_info);
    EPGE_DBG(("SetRemoteDiagServersInfo(): APIGetProvisionInformation() Status = %d", status));
    if (status == OK)
    {
        if(OK != APISetProvisionInformation(prov_info_type, &prov_info))
        {
            status = ERROR;
        }
    }
    EPGE_DBG(("SetRemoteDiagServersInfo(): APISetProvisionInformation() Status = %d", status));
    return status;
}
#endif

/*
    ULive00966865 - The Mapping is required due to limitation of the Core design. The Core
    APIGetProvisionInformation/APISetProvisionInformation expect a input to be OCT_SERVER_INFO_LIST
    for the legacy enum and OCT_SERVER_INFO_LIST_EX for the new Enum.Since in Engine we cannot cache
    the both the structure the OCT_SERVER_INFO_LIST_EX is passed to core and only addition info is available
    if EPG query for the EX type/or new additional enum.
*/
static PROV_INFO_TYPE MapProvisionInfoType(_in_ PROV_INFO_TYPE prov_type )
{
    PROV_INFO_TYPE prov_type_mapped = UNKNOWN_PROV_INFO;

    EPGE_DBG(("MapProvisionInfoType[ _in_ PROV_INFO_TYPE = %d]", prov_type));

    switch (prov_type)
    {
        case OIG_INFO:
            prov_type_mapped = OIG_INFO_EX;
            break;
        case SRM_INFO:
            prov_type_mapped =SRM_INFO_EX;
            break;
        case CAMC_INFO:
            prov_type_mapped = CAMC_INFO_EX;
            break;
        case ICHANNEL_INFO:
            prov_type_mapped = ICHANNEL_INFO_EX;
            break;
        case XTV_SERVER_INFO:
            prov_type_mapped = XTV_SERVER_INFO_EX;
            break;
        case OQTP_INFO:
            prov_type_mapped =OQTP_INFO_EX;
            break;
        case SW_DW_SERVER_INFO:
            prov_type_mapped = SW_DW_SERVER_INFO_EX;
            break;
        case SW_DW_NAME_SOURCE_INFO:
            prov_type_mapped = SW_DW_NAME_SOURCE_INFO_EX;
            break;
        case SC_GW_INFO:
            prov_type_mapped =SC_GW_INFO_EX;
            break;
        case VGS_PRIMARY_SERVER_INFO:
            prov_type_mapped = VGS_PRIMARY_SERVER_INFO_EX;
            break;
        case VGS_BACKUP_SERVER_INFO:
            prov_type_mapped = VGS_BACKUP_SERVER_INFO_EX;
            break;
        case SNTP_SERVER_INFO:
            prov_type_mapped =SNTP_SERVER_INFO_EX;
            break;
        case RESOURCE_SERVER_INFO:
            prov_type_mapped = RESOURCE_SERVER_INFO_EX;
            break;
        default:
            prov_type_mapped = prov_type;
            break;
    }

    EPGE_DBG(("MapProvisionInfoType[ _out_ PROV_INFO_TYPE = %d]", prov_type_mapped));
    return prov_type_mapped;
}

/*****************************************************************************
*
* Function Name :   NotifyOCTEvent
* Description   :
* Returns       :
* function for invoking the handler for CAM Messages
*****************************************************************************/
static void
    NotifyOCTEvent(_in_ UBYTE notification_type, _in_ USHORT status)
{
    EPGE_ENTRY_DBG(("NotifyOCTEvent()"));

    if (f_OCT_event_handler != NULL)
    {
        f_OCT_event_handler(notification_type, status);
    }
    else
    {
        EPGE_DBG(("f_OCT_event_handler is NULL"));
    }
    EPGE_EXIT_DBG(("NotifyOCTEvent"));
}

static void
    NotifyServerStatus(_in_ void *payload)
{
    EPGE_ENTRY_DBG(("NotifyServerStatus()"));
    if (f_server_status_handler != NULL)
    {
        f_server_status_handler(payload);
    }
    else
     {
        EPGE_DBG(("f_server_status_handler is NULL"));
     }
    EPGE_EXIT_DBG(("NotifyServerStatus"));
}


/*****************************************************************************
*
* Function Name :   NotifyOIGRequestStatusEvent
* Description   :   CALL BACK FUNCTION ONCE OIG EVENT NOTIFIED BY CORE.
*
* Returns       :   STATUS
*
*
*****************************************************************************/
static
    void NotifyOIGRequestStatusEvent(_in_ UBYTE req_status, _in_ USHORT req_tag)
{
        EPGE_ENTRY_DBG(("NotifyOIGRequestStatusEvent()"));
    if (f_OIG_event_handler != NULL)
    {
        f_OIG_event_handler(req_status, req_tag);
    }
    else
    {
        EPGE_DBG(("NotifyOIGRequestStatusEvent f_OIG_event_handler is NULL"));
    }
     EPGE_EXIT_DBG(("NotifyOIGRequestStatusEvent"));
}

/*****************************************************************************
*
* Function Name :   handleOIGRequestStatusEvent
* Description   :   If an OIG event arrives this function will copy the payload with event to
*                   allocated response Buffer.
*
* Returns       :   STATUS
*
*
*****************************************************************************/
static
    STATUS handleOIGRequestStatusEvent(_in_ PL_OIG_SERVER_REQUEST_STATUS *payload)
{
    STATUS status = ERROR;
       USHORT loop_index = 0;

       EPGE_ENTRY_DBG(("handleOIGRequestStatusEvent()"));

    if (payload != NULL)
    {
        /*Look for the request tag match allocated at the time of OIGsendRequest with the
        recived request tag in the OIG Response callback event as a part of payload*/
        for (loop_index = 0; loop_index < EPGE_MAX_CONCURRENT_OIG_QUERY; loop_index++)
        {
            if (payload->request_tag == OIG_response_buffer[loop_index].request_tag)
            {
                OIG_response_buffer[loop_index].response_len = payload->response_len;
                OIG_response_buffer[loop_index].request_status = payload->request_status;
                EPGE_DBG(("NotifyOIGRequestStatusEventOIG_response_buffer[%d].request_status = 0x%x request_tag = 0x%x ",loop_index,OIG_response_buffer[loop_index].request_status,OIG_response_buffer[loop_index].request_tag));
                NotifyOIGRequestStatusEvent(OIG_response_buffer[loop_index].request_status, \
                                            OIG_response_buffer[loop_index].request_tag);
                status = OK;
                /*OIG request is copied, BREAK the loop here;*/
                break;
            }
            else
            {
                EPGE_DBG(("HandleOIGRequestStatusEvent PL_OIG_SERVER_REQUEST_STATUS payload is NULL"));
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("handleOIGRequestStatusEvent Playload is NULL"));
    }
        EPGE_DBG(("handleOIGRequestStatusEvent(): Return Status = %u",status));
        EPGE_EXIT_DBG(("handleOIGRequestStatusEvent()"));
  return status;
}

static void PingRequestStatusClbk(_in_ PING_HANDLE request_handle,
                           _in_ ULONG round_trip_time,
                           _in_ PING_STATUS ping_status,
                           _in_ PING_ERROR_CODE error_code)
{
    AP_PL_PING_REQUEST payload = {0};

    EPGE_DBG(("PingRequestStatusClbk:request_handle[%d],round_trip_time[%d]",request_handle,round_trip_time));
    EPGE_DBG(("PingRequestStatusClbk:ping_status[%d],error_code[%d]",ping_status,error_code));

    payload.request_handle = request_handle;
    payload.ping_status = ping_status;
    payload.round_trip_time = round_trip_time;
    payload.error_code = error_code;

    APISendSelfEvent(AP_EV_MISC_PING_REQUEST_STATUS_EVENT, &payload,
    sizeof(AP_PL_PING_REQUEST));

}

static void NameResolutionRequestStatusClbk(_in_ ASYNC_DNS_STATUS dns_status,
                            _in_ ULONG  request_handle ,
                            _in_ PFHOSTENT *p_host)
{
    AP_PL_NAME_RESOLUTION_REQUEST_STATUS payload = {0};

    EPGE_DBG(("NameResolutionRequestStatusClbk:request_handle[%d],dns_status[%d]",request_handle,dns_status));

    payload.request_handle = request_handle;
    payload.dns_status = dns_status;

    APISendSelfEvent(AP_EV_MISC_NAME_RESOUTION_REQUEST_STATUS_EVENT, &payload,
    sizeof(AP_PL_NAME_RESOLUTION_REQUEST_STATUS));

}
static void NotifyPingStatus(AP_PL_PING_REQUEST *payload)
{

    EPGE_DBG(("NotifyPingStatus:payload[0x%x]",payload));

    if((payload != NULL) && (f_ping_request_status_handler != NULL))
    {
        EPGE_DBG(("NotifyPingStatus:request_handle[%d],round_trip_time[%d]",payload->request_handle,payload->round_trip_time));
        EPGE_DBG(("NotifyPingStatus:ping_status[%d],error_code[%d]",payload->ping_status,payload->error_code));

        f_ping_request_status_handler(payload->request_handle,
                           payload->round_trip_time,
                           payload->ping_status,
                           payload->error_code);
    }
    else
    {
        EPGE_ERROR_DBG(("NotifyPingStatus Playload is NULL or Listner is NULL"));
    }
}

static void NotifyNameResolutionStatus(AP_PL_NAME_RESOLUTION_REQUEST_STATUS *payload)
{
    EPGE_DBG(("NotifyNameResolutionStatus:payload[0x%x]",payload));

    if((payload != NULL) && f_name_resolution_req_handler != NULL)
    {
        EPGE_DBG(("NameResolutionRequestStatusClbk:request_handle[%d],dns_status[%d]",payload->request_handle,payload->dns_status));

        f_name_resolution_req_handler(payload->dns_status, payload->request_handle);
    }
    else
    {
        EPGE_ERROR_DBG(("NotifyNameResolutionStatus Playload is NULL or Listner is NULL"));
    }
}

static STATUS SetProvisionInfoFromOCTServerInfo(_in_ PROV_INFO_TYPE prov_type, _in_ OCT_SERVER_INFO *oct_server_info, _in_out_ PROVISION_INFORMATION *prov_info)
{
    STATUS status = ERROR;

    if ((NULL != oct_server_info) && (NULL != prov_info))
    {
        EPGE_DBG(("SetProvisionInfoFromOCTServerInfo : prov_type = [0x%x] serverName = [%s] port = [%s]",
            prov_type, oct_server_info->serverName, oct_server_info->portNumber));

        memcpy(prov_info->server_name_list_ex.oct_server_info_ex->server,
            (const UBYTE *)oct_server_info->serverName,
            sizeof(prov_info->server_name_list_ex.oct_server_info_ex->server));
        memcpy(prov_info->server_name_list_ex.oct_server_info_ex->port,
            (const UBYTE *)oct_server_info->portNumber,
            sizeof(oct_server_info->portNumber));
        status =  APISetProvisionInformation(prov_type, prov_info);
    }
    EPGE_DBG(("SetProvisionInfoFromOCTServerInfo : status = 0x%x", status));
    return status;
}

#endif /* FEATURE_IP_SUPPORT */
#ifdef FEATURE_MULTIDRM_SUPPORT
void IP_MDRMSetServerInformation(void)
{
    MDRM_API_CONFIG_PARAMS config_params[NUM_MDRM_SERVER_CONFIG_INFO] = {0};
    MDRM_API_CONFIG_INFO config_info = {NUM_MDRM_SERVER_CONFIG_INFO,config_params};
    MDRM_API_STATUS mdrm_status = MDRM_API_STATUS_NOT_OK;
    UBYTE server_url[EPGE_NV_MAX_SERVER_ADDRESS_LENGTH]={0};

    EPGE_ENTRY_DBG(("IP_MDRMSetServerInformation"));
    config_info.config_params[0].params.server_url = (char *)server_url;
   /* Read MDRM server info from CLIENT config and set to core */
    if (OK == CLIENT_GetDefaultMDRMServerInfo((void *)&config_info))
    {
        mdrm_status = MDRM_API_SetConfigInfo(&config_info);
        EPGE_DBG(("IP_MDRMSetServerInformation:MDRM Server  Status: %#X",mdrm_status));
    }
    else
    {
        EPGE_DBG(("IP_MDRMSetServerInformation: Failed to read the information from Client Config!"));
    }
    EPGE_EXIT_DBG(("IP_MDRMSetServerInformation"));
}
#endif /* FEATURE_MULTIDRM_SUPPORT */


#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
void IP_PRMSetServerInformation(void)
{
    STATUS status = ERROR;
    OCT_SERVER_INFO server_info = {{0}};
    PROVISION_INFORMATION prov_info = {{0}};
    OCT_SERVER_INFORMATION_EX server_info_ex = {{0}};

    EPGE_DBG(("IP_PRMSetServerInformation"));

    prov_info.server_name_list_ex.oct_server_info_ex = &server_info_ex;
    prov_info.server_name_list_ex.size = 1;
    prov_info.server_name_list_ex.index = 0;

    /* Read PRM server info from CLIENT config and set to core */
    if (OK == CLIENT_GetDefaultPRMServerInfo(&server_info))
    {
        EPGE_DBG(("IP_PRMSetServerInformation: ServerName[%s] port[%s]",
                    server_info.serverName, server_info.portNumber));
        memcpy(prov_info.server_name_list_ex.oct_server_info_ex->server,
                (const UBYTE *)server_info.serverName,
                sizeof(server_info.serverName));
        memcpy(prov_info.server_name_list_ex.oct_server_info_ex->port,
                (const UBYTE *)server_info.portNumber,
                sizeof(server_info.portNumber));
        status = APISetProvisionInformation(PRM_SERVER_INFO, &prov_info);
        EPGE_DBG(("IP_PRMSetServerInformation: APISetProvisionInformation: "
                    "status[%d]", status));
    }
    else
    {
        EPGE_DBG(("IP_PRMSetServerInformation: Failed to read the information from Client Config!"));
    }
}
#endif /* FEATURE_ENABLE_ABR_SESSION_MANAGEMENT */

#ifdef CSDS_SUPPORT_ENABLED
void SetSecureGatewayURL(PL_AP_EV_MISC_CSDSC_SGW_URL_UPDATE *payload)
{
    OCT_SERVER_INFO oct_server_info = {{0}};
    PROVISION_INFORMATION prov_info = {{0}};
    OCT_SERVER_INFORMATION_EX oct_server_info_ex = {{0,}};
    char* token = NULL;
    char* url = payload->url_handle;

    prov_info.server_name_list_ex.oct_server_info_ex = &oct_server_info_ex;
    prov_info.server_name_list_ex.size = 1;
    prov_info.server_name_list_ex.index = 0;

    EPGE_DBG(("SetSecureGatewayURL URL :: %s", url));

    memset(&oct_server_info, 0, sizeof(OCT_SERVER_INFO));
    token = strtok(url, ":");
    memcpy(oct_server_info.serverName, token,strlen(token));
    token = strtok(NULL, ":");
    memcpy(oct_server_info.portNumber, token,strlen(token));
    SetProvisionInfoFromOCTServerInfo(SAC_SGW_SERVER_INFO_EX, &oct_server_info, &prov_info);
    APIFree(url);
}

static STATUS SecureGatewayURLCallback(CSDSC_SERVICE_TYPE service_type,CSDS_SERVICE_DETAILS *service_details)
{
    PL_AP_EV_MISC_CSDSC_SGW_URL_UPDATE payload = {0};
    STATUS  status = NOT_OK;

    EPGE_ENTRY_DBG(("SecureGatewayURLCallback service_url: %s",service_details->service_url));

    if (CSDSC_SERVICE_TYPE_LB_SECURE_GATEWAY != service_type)
    {
        return status;
    }

    payload.url_handle = APIMalloc(CSDS_MAX_URL_LENGTH);
    payload.url_size = CSDS_MAX_URL_LENGTH;
    if (NULL != payload.url_handle)
    {
        strncpy(payload.url_handle, service_details->service_url, CSDS_MAX_URL_LENGTH);
        status = APISendSelfEvent(AP_EV_MISC_CSDSC_SGW_URL_UPDATE, (void*)&payload, sizeof(PL_AP_EV_MISC_CSDSC_SGW_URL_UPDATE));
        if(OK != status)
        {
            /* Free the mwmory incase of failure of posting */
            EPGE_ERROR_DBG(("SecureGatewayURLCallback posting AP_EV_MISC_CSDSC_SGW_URL_UPDATE failed"));
            APIFree(payload.url_handle);
        }
    }
    else
    {
        EPGE_ERROR_DBG(("Memory allocation failed"));
    }

    EPGE_EXIT_DBG(("SecureGatewayURLCallback EXIT"));
    return status;
}

#endif /* CSDS_SUPPORT_ENABLED */

static void IPReset(void)
{
    STATUS status = NOT_OK;
#ifdef FEATURE_AMS
    AMS_NETWORK_RESET network_reset = {0};
#endif

    EPGE_ENTRY_DBG(("IPReset"));
    status = APIInterfaceReset("eth0");
    if ( status == OK)
    {
        EPGE_DBG(("IPReset:IP Renewal"));
        status = STORAGE_HandleIPRenewal();
        if( status != OK)
        {
            status = EPGE_NW_IP_RENEWAL_FAILED;
        }
    }
    else
    {
        status = EPGE_NW_IF_RESET_FAILED;
    }
#ifdef FEATURE_AMS
    if( status != OK)
    {
        network_reset.status = AMS_NETWORK_RESET_STATUS_NW_INT_RESET_FAILED;
    }
    else
    {
        network_reset.status = AMS_NETWORK_RESET_STATUS_SUCCESS;
    }
    GetInterfaceNumber(&(network_reset.interface_number));
    LogNetworkResetAction(AMS_ACTION_ID_RECEIVED, &network_reset);
#endif

    f_network_recover_callback(status);
    f_network_recover_callback = NULL;
    /* Callback with error code */
    EPGE_EXIT_DBG(("IPReset EXIT status = %d ",status));
}

static void LnbCallbackTimeoutProc(TIMEUTIL_TIMER *Timer)
{
    STATUS status = NOT_OK;
    BOOLEAN userData = (BOOLEAN) (Timer->userdata);

    EPGE_DBG(("LnbCallbackTimeoutProc: userData: %d", userData));
    if(userData == TRUE)
    {
        status = TRANSPORTSTREAM_SetLNBPower(0,LNB_POWER_ON);
        if( status != OK)
        {
        
#ifdef FEATURE_AMS
            AMS_NETWORK_RESET network_reset = {0};
            network_reset.status = AMS_NETWORK_RESET_STATUS_LNB_POWER_ON_FAILED;
            GetInterfaceNumber(&(network_reset.interface_number));
            LogNetworkResetAction(AMS_ACTION_ID_RECEIVED, &network_reset);
#endif
            EPGE_ERROR_DBG(("LnbCallbackTimeoutProc LNB_POWER_ON failed status = %d \n",status));
            f_network_recover_callback(EPGE_NW_LNB_UP_FAILED);
            f_network_recover_callback = NULL;
            return;
        }
    }
    IPReset();
}

static void StartLNBCallbackTimer(ULONG time_duration, BOOLEAN lnb_off_success)
{
    STATUS status = NOT_OK;
    EPGE_DBG(("StartLNBCallbackTimer: duration: %u", time_duration));

    TIMEUTIL_ClearTimer(&f_lnb_callback_timer);
    f_lnb_callback_timer.delay       = time_duration;
    f_lnb_callback_timer.timer_proc = LnbCallbackTimeoutProc;
    f_lnb_callback_timer.userdata = (void *)lnb_off_success;

    EPGE_DBG(("StartLNBCallbackTimer: setting LNB callback timer"));

    status = TIMEUTIL_SetTimer(&f_lnb_callback_timer);
    EPGE_EXIT_DBG(("StartLNBCallbackTimer : Exit status=%d",status));
}

STATUS ENGAPIIPRecoverNetwork(RecoverNetworkStatusHandler callback)
{
    STATUS status = NOT_OK;
    
    EPGE_ENTRY_DBG(("ENGAPIIPRecoverNetwork"));
    if(callback == NULL)
    {
        EPGE_DBG(("ENGAPIIPRecoverNetwork: callback NULL"));
        return EPGE_NW_CALLBACK_NULL;
    }
    /* start timer for 2 sec */
    f_network_recover_callback = callback;
    status = TRANSPORTSTREAM_SetLNBPower(0,LNB_POWER_OFF);
    if(status == OK)
    {
        StartLNBCallbackTimer(LNB_DELAY_TIME_IN_SECONDS, TRUE);
    }
    else
    {
#ifdef FEATURE_AMS
        AMS_NETWORK_RESET network_reset = {0};
        network_reset.status = AMS_NETWORK_RESET_STATUS_LNB_POWER_OFF_FAILED;
        GetInterfaceNumber(&(network_reset.interface_number));
        LogNetworkResetAction(AMS_ACTION_ID_RECEIVED, &network_reset);
#endif
        EPGE_DBG(("ENGAPIIPRecoverNetwork: LNB_POWER_OFF failed:status[%d]",status));
        StartLNBCallbackTimer(LNB_DELAY_TIME_IN_SECONDS, FALSE);
    }
    return OK;
}


#ifdef FEATURE_AMS
static void GetInterfaceNumber(UBYTE *interface_number)
{
    NW_DEV_TYPE nw_dev_type = INVALID_DEV;
    *interface_number = INVALID_DEV;
    nw_dev_type = APIGetNWDevType();
    switch (nw_dev_type)
    {
        case ETHERNET_DEV:
        {
            *interface_number = 0;
            break;
        }
        case MOCA_DEV:
        {
            *interface_number = 1;
            break;
        }
        case BRIDGE_DEV:
        {
            *interface_number = 2;
            break;
        }
        default:
            EPGE_DBG(("GetInterfaceNumber: Invalid NW device Type[%d]",nw_dev_type));
            break;
    }
}

static void LogNetworkResetAction(_in_ AMS_ACTION_ID ams_action_ID, _in_ AMS_NETWORK_RESET *network_reset)
{

    STATUS  status = ERROR;
    AMS_DATA_BUCKET data = {{0}};

    data.ams_log_info.data_type = AMS_DATA_TYPE_NETWORK_RESET;
    data.ams_log_info.action_id = ams_action_ID;
    data.data_set.network_reset.interface_number = network_reset->interface_number;
    data.data_set.network_reset.status = network_reset->status;
    status = AMSDATA_MakePayloadAndLog(&data);

    EPGE_DBG(("LogNetworkResetAction: AMSDATA_MakePayloadAndLog:status[%d]",status));

}
#endif

