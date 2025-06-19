/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*
*  Project Name        :  AppEngine
*  Task/Module Name    :  GPRS module
*  File Name           :  gprs.c
*  Author              :  Akil R
*  Originated          :
*  Description         :  This module contains information of gprs operations
*******************************************************************************/
/* Std includes */
#include "type.h"
#ifdef FEATURE_GPRS_PROXIMITY

/* System common headers  */
#include <string.h>

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific includes */
#include "apitype.h"
#include "apievent.h"
#include "apidev.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apidld.h"
#include "apicaprv.h"
#include "api_gprsmm.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine includes */
#include "istorage.h"
#include "dvbsim.h"
#include "stream.h"
#include "system.h"
#include "onsim.h"

#include "appbase.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "dlna.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "gprs.h"
#include "clientdef.h"

/* For Logging */
#include "applog.h"

/* Macro Definitions */
#if (defined _DEBUG || defined WIN32)
#define EPGE_DBG(params) EPGE_GPRS_DBG(params)
#else
#define EPGE_DBG(params)
#endif
/********************************* Local Structure ***************************/

typedef struct _GPRS_GLOBALS
{
    ULONG gprs_status;
    ULONG gprs_scan_status;
}GPRS_GLOBALS;

/*************************** Static Data **************************************/
static NotifyGPRSStatusCallBack f_notifyGPRSStatusHandler;
static GPRS_GLOBALS f_gprs_globals;

/****************************Static Functions Declaration *********************/
static void NotifyGPRSStatus(_in_ ULONG event_status);
static STATUS HandleGPRSScanEvent(_in_ PL_GPRS_SCAN_STATUS* payload, _out_ ULONG* event_description);
static STATUS HandleGPRSStatusEvent(_in_ PL_GPRS_STATUS* payload, _out_ ULONG* event_description);
static STATUS HandleGPRSMiddlewareProblemEvent(_in_ PL_CA_MIDDLEWARE_PROBLEM* payload, _out_ ULONG* event_description);
static STATUS PersistGPRSServerInfoInNVRAM(_in_ IP_SETTING_PARAMS *ip_setting_param);
static void CopyServerInfo(_in_ NVRAM_SERVER_URL_INFO *gprs_server_info, _out_ IP_SETTING_PARAMS *ip_setting_param);
static STATUS GetGPRSServerInfoFromNVRAM(_out_ IP_SETTING_PARAMS* ip_setting_params);
static void GetGPRSModuleStatus(_out_ GPRS_DIAGNOSTICS *gprs_diagnostics);

/*****************************EXTERNAL FUNCTIONS *******************************/
void ENGAPIRegisterGPRSStatusHandler(_in_ NotifyGPRSStatusCallBack gprsStatusHandler)
{
    EPGE_DBG(("ENGAPIRegisterGPRSStatusHandler : grpsStatusHandler = 0x%x", gprsStatusHandler));
    f_notifyGPRSStatusHandler = gprsStatusHandler;
}

/*reason_code argument has been added for application to get the proper reason in case of failure Scenario */
STATUS ENGAPIGPRSStartScan(_out_ ULONG* reason_code)
{
    STATUS  status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIGPRSStartScan"));

    if (NULL != reason_code)
    {
        if (f_gprs_globals.gprs_status == GPRS_STATUS_ACTIVE)
        {
            status = APIGPRSStartScan();

            if (ERROR == status)
            {
                *reason_code = REASON_CODE_OPERATION_FAILED;
            }
        }
        else if (f_gprs_globals.gprs_status == GPRS_STATUS_INACTIVE)
        {
            *reason_code = REASON_CODE_DEVICE_INACTIVE;
        }
        else
        {
            *reason_code = REASON_CODE_DEVICE_STATE_UNKNOWN;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIGPRSStartScan : <Invalid parameter> reason_code [0x%x]", reason_code));
    }

    EPGE_DBG(("ENGAPIGPRSStartScan Status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIGPRSStartScan"));
    return status;
}

STATUS ENGAPIGPRSGetBaseStationListCount(_out_ UBYTE* base_station_count)
{
    STATUS status = ERROR;
    UBYTE client_base_station_count = 0;

    EPGE_ENTRY_DBG(("ENGAPIGPRSGetBaseStationListCount"));

    if (NULL != base_station_count)
    {
        status = APIGPRSGetBaseStationCount(base_station_count);
        EPGE_DBG(("ENGAPIGPRSGetBaseStationListCount : APIGPRSGetBaseStationCount : Status = %d, base_station_count = %d", status, *base_station_count));
            
        if (OK == status)
        {
            /*
            1.If the Client Macro is defined Check for the client defined value with the Count returned from
              from Core.If the Client Count is less than the Station Count returned from Core,return the Client Count else
              return the Count received from the above call.
            2.If the Client Macro is not defined Return whatever Count value obtained from Core*/
            
            if (ERROR != CLIENT_GetBaseStationCount(&client_base_station_count))
            {
                *base_station_count = ((client_base_station_count > *base_station_count) ? *base_station_count : client_base_station_count);
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIGPRSGetBaseStationListCount: APIGPRSGetBaseStationCount : status = %d", status));
        }
        EPGE_DBG(("ENGAPIGPRSGetBaseStationListCount: base_station_count = %d", *base_station_count));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIGPRSGetBaseStationListCount : <Invalid parameter> base_station_count [0x%x] status [%d]", base_station_count, status));
    }
    EPGE_EXIT_DBG(("ENGAPIGPRSGetBaseStationListCount"));
    return status;
}

STATUS ENGAPIGPRSGetBaseStationList(_in_ UBYTE base_station_count, _out_ UBYTE* result_count, _out_ GPRS_STATION_PROPERTIES *gprs_station_properties)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIGPRSGetBaseStationList"));

    if ((NULL != result_count) && (NULL != gprs_station_properties))
    {
        status = APIGPRSGetStationList(base_station_count, result_count, gprs_station_properties);

        EPGE_DBG(("ENGAPIGPRSGetBaseStationList:Status[%d] result_count[%d]", status, *result_count));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIGPRSGetBaseStationList : <Invalid parameter> gprs_station_properties [0x%x] result_count [0x%x]", gprs_station_properties, result_count));
    }
    EPGE_EXIT_DBG(("ENGAPIGPRSGetBaseStationList"));
    return status;
}

STATUS ENGAPIGPRSCommitStationList(_out_ ULONG* reason_code)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIGPRSCommitStationList"));
    
    if (NULL != reason_code)
    {
        if (f_gprs_globals.gprs_scan_status == GPRS_SCAN_SUCCESS)
        {
            status = APIGPRSCommitStationList();

            if (ERROR == status)
            {
                *reason_code = REASON_CODE_OPERATION_FAILED;
            }
        }
        else
        {
            *reason_code = REASON_CODE_COMMIT_FAILED_SCAN_NOT_SUCCESSFUL;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIGPRSCommitStationList : <Invalid parameter> reason_code [0x%x]", reason_code));
    }
    EPGE_DBG(("ENGAPIGPRSCommitStationList:Status[%d]",status));
    EPGE_EXIT_DBG(("ENGAPIGPRSCommitStationList"));
    return status;
}

STATUS ENGAPIGetGPRSDiagnostics(_out_ GPRS_DIAGNOSTICS *gprs_diagnostics)
{
    STATUS status = ERROR;
    ULONG property_type = 0;
    GPRS_PROPERTIES gprs_properties = {0};

    EPGE_ENTRY_DBG(("ENGAPIGetGPRSDiagnostics"));

    if (NULL != gprs_diagnostics)
    {
        for(property_type = GPRS_PROPERTIES_TYPE_IMEI; property_type <= GPRS_PROPERTIES_TYPE_VERSION; property_type++)
        {
            status = APIGPRSGetProperties((GPRS_PROPERTIES_TYPE)property_type, &gprs_properties);

            if (OK == status)
            {
                switch (property_type)
                {
                    case GPRS_PROPERTIES_TYPE_IMEI:
                        gprs_diagnostics->imei_number = gprs_properties.imei;
                        break;
                        
                    case GPRS_PROPERTIES_TYPE_VERSION:
                        gprs_diagnostics->gprs_sw_version = gprs_properties.version;
                        break;

                    default:
                        EPGE_ERROR_DBG(("Unknown Property Type"));
                        status = ERROR;
                        break;
                }
            }
        }
        GetGPRSModuleStatus(gprs_diagnostics);
    }
    EPGE_EXIT_DBG(("ENGAPIGetGPRSDiagnostics:Status = %d", status));
    return status;
}

STATUS ENGAPIGPRSSetRemoteServerInfo(_in_ IP_SETTING_PARAMS *ip_setting_params)
{
    STATUS status = ERROR;
    
    EPGE_ENTRY_DBG(("ENGAPIGPRSSetRemoteServerInfo"));

    if(NULL != ip_setting_params)
    {
        status = APIGPRSSetIPSettings(ip_setting_params);

        if (OK == status)
        {
            status = PersistGPRSServerInfoInNVRAM(ip_setting_params);
            
            if (ERROR == status)
            {
                EPGE_DBG(("ENGAPIGPRSSetRemoteServerInfo: PersistGPRSServerInfoInNVRAM: Failed to Persist the Server Info in NVRAM"));
            }
        }
        else
        {
            EPGE_DBG(("ENGAPIGPRSSetRemoteServerInfo: APIGPRSSetIPSettings: Status[%d]", status));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIGPRSSetRemoteServerInfo : <Invalid parameter> ip_setting_params [0x%x] status [%d]", ip_setting_params, status));
    }
    EPGE_DBG(("ENGAPIGPRSSetRemoteServerInfo: APIGPRSSetIPSettings: Status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIGPRSSetRemoteServerInfo"));

    return status;
}

STATUS ENGAPIGPRSGetRemoteServerInfo(_out_ IP_SETTING_PARAMS* ip_setting_param)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIGPRSGetRemoteServerInfo()"));

    if (NULL != ip_setting_param)
    {
        status = GetGPRSServerInfoFromNVRAM(ip_setting_param);
    }
    EPGE_EXIT_DBG(("ENGAPIGPRSGetRemoteServerInfo()"));
    return status;
}

/*******************************************************************************
                  FUNCTIONS USED INTERNALLY IN APPENGINE MODULE
*******************************************************************************/
STATUS GPRS_ConfigureServerInfoOnBootup(void)
{
    STATUS status = ERROR;
    IP_SETTING_PARAMS ip_settings_param = {0};

    EPGE_ENTRY_DBG(("GPRS_ConfigureServerInfoOnBootup()"));
    status = GetGPRSServerInfoFromNVRAM(&ip_settings_param);

    if (OK == status)
    {
        status =  APIGPRSSetIPSettings(&ip_settings_param);
        EPGE_DBG(("GPRS_ConfigureServerInfoOnBootup(): APIGPRSSetIPSettings() returned Status = %d", status));
    }
    EPGE_EXIT_DBG(("GPRS_ConfigureServerInfoOnBootup()"));
    return status;
}

void GPRS_InitGlobals(void)
{
    EPGE_ENTRY_DBG(("GPRS_InitGlobals"));

    f_notifyGPRSStatusHandler = NULL;
    memset(&f_gprs_globals, 0, sizeof(GPRS_GLOBALS));

    EPGE_EXIT_DBG(("GPRS_InitGlobals"));
}

STATUS GPRS_EventHandler(_in_ ULONG event, _in_ void *payload)
{
    STATUS status = OK;
    ULONG event_description = 0;

    EPGE_DBG(("GPRS_EventHandler : Input : event[%u]", event));

    if (NULL == payload)
    {
        return ERROR;
    }
    switch (event)
    {
        case EV_GPRS_SCAN_FINISHED:
            status = HandleGPRSScanEvent((PL_GPRS_SCAN_STATUS *)payload, &event_description);
            break;

        case EV_GPRS_STATUS:
            status = HandleGPRSStatusEvent((PL_GPRS_STATUS *)payload, &event_description);
            break;

        case EV_CA_MIDDLEWARE_PROBLEM:
            status = HandleGPRSMiddlewareProblemEvent((PL_CA_MIDDLEWARE_PROBLEM *)payload, &event_description);
            f_gprs_globals.gprs_status = event_description;
            break;

        default:
            EPGE_ERROR_DBG(("Event Does't consumed by GPRS_EventHandler"));
            status = ERROR;
            break;
    }
    if (OK == status)
    {
        NotifyGPRSStatus(event_description);
    }
    else
    {
        EPGE_ERROR_DBG(("GPRS_EventHandler: Failed to notify EPG."));
    }
    return status;
}

/***************************STATIC FUNCTIONS***********************************/
/*App notifier - GPRS status*/
static void NotifyGPRSStatus(_in_ ULONG event_description)
{
    EPGE_DBG(("NotifyGPRSStatus: Input event_type [%d]", event_description));

    if (NULL != f_notifyGPRSStatusHandler)
    {
        f_notifyGPRSStatusHandler(event_description);
    }
    else
    {
        EPGE_ERROR_DBG(("NotifyGPRSStatus : EPG Handler is NOT registered"));
    }
}

static STATUS HandleGPRSScanEvent(_in_ PL_GPRS_SCAN_STATUS* payload, _out_ ULONG* event_description)
{
    STATUS status = OK;

    switch (payload->gprs_scan_status)
    {
        case GPRS_SCAN_SUCCESS:
        case GPRS_SCAN_FAILED_DEVICE_UNAVAILABLE:
            f_gprs_globals.gprs_scan_status = payload->gprs_scan_status;
            *event_description = f_gprs_globals.gprs_scan_status;
            break;

        default:
            EPGE_ERROR_DBG(("HandleGPRSScanEvent : Invalid Scan Event Payload"));
            status = ERROR;
            break;
    }
    return status;
}

static STATUS HandleGPRSStatusEvent(_in_ PL_GPRS_STATUS* payload, _out_ ULONG* event_description)
{
    STATUS status = OK;

    switch (payload->gprs_status)
    {
        case GPRS_STATUS_INACTIVE:
        case GPRS_STATUS_ACTIVE:
        case GPRS_STATUS_NO_RESPONSE_IN_K_SECONDS:
        case GPRS_STATUS_NO_SYNC_WORD_RSP:
        case GPRS_STATUS_STATION_LIST_SENT_SUCCESSFULLY:
        case GPRS_STATUS_STATION_LIST_SENT_FAILED:
            f_gprs_globals.gprs_status = payload->gprs_status;
            *event_description = f_gprs_globals.gprs_status;
            break;

        default:
            EPGE_ERROR_DBG(("HandleGPRSStatusEvent : Invalid GPRS Status Event Payload"));
            status = ERROR;
            break;
    }
    return status;
}

static STATUS HandleGPRSMiddlewareProblemEvent(_in_ PL_CA_MIDDLEWARE_PROBLEM* payload, _out_ ULONG* event_description)
{
    STATUS status = OK;

    if ((payload->problem_byte & GSMID_MISMATCH_MASK) != 0)            /*Bit 0 is 1*/
    {
        *event_description = GSMID_MISMATCH;
    }
    else if ((payload->problem_byte & STATION_LIST_MISMATCH_MASK) != 0)/*Bit 1 is 1*/
    {
        *event_description = STATION_LIST_MISMATCH;
    }
    else if ((payload->problem_byte & STATION_LIST_EMPTY_MASK) != 0)   /*Bit 2 is 1*/
    {
        *event_description = STATION_LIST_EMPTY;
    }
    else if ((payload->problem_byte & GPRSM_SIGNATURE_CHECK_FAILED_MASK) != 0)/*Bit 3 is 1*/
    {
        *event_description = GPRSM_SIGNATURE_CHECK_FAILED;
    }
    else
    {
        EPGE_ERROR_DBG(("HandleGPRSMiddleWareProblemEvent : Invalid Payload"));
        status = ERROR;
    }
    return status;
}

static void GetGPRSModuleStatus(_out_ GPRS_DIAGNOSTICS *gprs_diagnostics)
{
    EPGE_ENTRY_DBG(("GetGPRSModuleStatus"));

    if (NULL != gprs_diagnostics)
    {
       gprs_diagnostics->gprs_module_status = f_gprs_globals.gprs_status;
       EPGE_DBG(("GetGPRSModuleStatus: gprs_diagnostics->gprs_module_status[%d]", gprs_diagnostics->gprs_module_status));
    }
    EPGE_EXIT_DBG(("GetGPRSModuleStatus"));
}

//===============NVRAM Related Functions==========================//
/*****************************************************************************
*
* Function Name :   PersistGPRSServerInfoInNVRAM
* Description   :   Write GPRS Authentication Server info in to NVRAM
*
* Returns       :   OK -    On Success
*					ERROR - On Failure
*
*****************************************************************************/
static STATUS PersistGPRSServerInfoInNVRAM(_in_ IP_SETTING_PARAMS* ip_setting_param)
{
    STATUS status = ERROR;
    USHORT client_server_index = 0;
    NVRAM_SERVER_URL_INFO server_info = {0};

    EPGE_ENTRY_DBG(("PersistGPRSServerInfoInNVRAM()"));

    if (ip_setting_param->address_type == ADDRESS_TYPE_IP_ADDRESS)
    {
        if (ip_setting_param->address.ip_address.type == IP_VERSION_IPV4)
        {
            memcpy((UBYTE*)&server_info.url, (UBYTE*)&ip_setting_param->address.ip_address.address.IPv4_Address, MAX_IPV4_ADDR_LEN);
        }
        else if (ip_setting_param->address.ip_address.type == IP_VERSION_IPV6)
        {
            memcpy((UBYTE*)&server_info.url, (UBYTE*)&ip_setting_param->address.ip_address.address.IPv6_Address, MAX_IPV6_ADDR_LEN);
        }
    }
    else if (ip_setting_param->address_type == ADDRESS_TYPE_DOMAIN_NAME)
    {
        memcpy((UBYTE*)&server_info.url, (UBYTE*)&ip_setting_param->address.host_name, MAX_IP_DELIVERY_NAME_LENGTH);
    }
    else 
    {
        return status;
    }
    server_info.port_number =  ip_setting_param->port;
    server_info.address_type = ip_setting_param->address_type;
    server_info.ip_version =   ip_setting_param->address.ip_address.type;
    status = STORAGE_GetServerURLClientIndex(SERVER_TYPE_GPRS_AUTHENTICATION_SERVER, &client_server_index);

    if (OK == status)
    {
        status = STORAGE_API_PutServerURL(&server_info, client_server_index);
    }
    EPGE_DBG(("PersistGPRSServerInfoInNVRAM: STORAGE_PutGPRSServerInfo(): returned Status = %d", status));
    EPGE_EXIT_DBG(("PersistGPRSServerInfoInNVRAM()"));

    return status;
}

static STATUS GetGPRSServerInfoFromNVRAM(_out_ IP_SETTING_PARAMS* ip_setting_params)
{
    STATUS status = ERROR;
    USHORT client_server_index = 0;
    NVRAM_SERVER_URL_INFO gprs_authentication_server_info = {0};
    
    status = STORAGE_GetServerURLClientIndex(SERVER_TYPE_GPRS_AUTHENTICATION_SERVER, &client_server_index);

    if (OK == status)
    {
        status |= STORAGE_API_GetServerURL(&gprs_authentication_server_info, client_server_index);
    }
    if (OK == status)
    {
        CopyServerInfo(&gprs_authentication_server_info, ip_setting_params);
    }
    return status;
}

static void CopyServerInfo(_in_ NVRAM_SERVER_URL_INFO *gprs_server_info, _out_ IP_SETTING_PARAMS *ip_setting_param)
{
    if (gprs_server_info->address_type == ADDRESS_TYPE_IP_ADDRESS)
    {
        if (gprs_server_info->ip_version == IPV4_ADDRESS_TYPE)
        {
            memcpy((UBYTE*)&ip_setting_param->address.ip_address.address.IPv4_Address,(UBYTE*)&gprs_server_info->url, MAX_IPV4_ADDR_LEN);
        }

        else if (gprs_server_info->ip_version == IPV6_ADDRESS_TYPE)
        {
            memcpy((UBYTE*)&ip_setting_param->address.ip_address.address.IPv4_Address,(UBYTE*)&gprs_server_info->url, MAX_IPV6_ADDR_LEN);
        }
    }
    else if (gprs_server_info->address_type == ADDRESS_TYPE_DOMAIN_NAME)
    {
        memcpy((UBYTE*)&ip_setting_param->address.host_name,(UBYTE*)&gprs_server_info->url, MAX_IP_DELIVERY_NAME_LENGTH);
    }
    ip_setting_param->port = gprs_server_info->port_number;
    ip_setting_param->address_type = gprs_server_info->address_type;
    ip_setting_param->address.ip_address.type = gprs_server_info->ip_version;
}
#endif /*FEATURE_GPRS_PROXIMITY*/
