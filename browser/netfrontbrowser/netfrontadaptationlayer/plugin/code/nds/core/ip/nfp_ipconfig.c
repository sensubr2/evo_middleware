/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Netfront Plugin - IPConfig plugin
*  File Name           :  nfp_ipconfig.c
*  Author              :  vinodm
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"

#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apiinit.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "apievent.h"
#include "apitype.h"
#include "apigfx.h"
#include "apigui.h"
#include "api_dvci.h"
#include "apidld.h"

#include "api_cmm.h"
#include "apiofs.h"

#include "xtv1_037.h"
#include "apirtc.h"
#include "apiscrmn.h"
#include "apioig.h"
#include "apievent.h"
#include "apiprov.h"
#include "apierror.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "coresock.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appevent.h"
#include "appbase.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "states.h"
#include "storage.h"

#include "appip.h"
#include "ip.h"

#include "nfengine_intf.h"
#include "nfengine_inc.h"

#include "netappdef.h"
#include "netfunctdec.h"

#include "nfplugin.h"
#ifdef ENABLE_PLUGIN_IP_SUPPORT
#include "nfwavepeer.h"
#include "netfrontdebug.h"
#include "netfrontpanel.h"
#include "netfrontmemory.h"
#include "netfronteventhandler.h"
#include "nfp_ipconfig.h"

#define IPCONFIG_PLUGIN_VERSION (1)

#define MAX_NO_HANDLES               (4)
#define IPCONFIG_PLUGIN_PROPERTY_NO  (9)
#define SERVER_TYPE_SRM              (0x11)
#define DEFAULT_PORT_NO              ("8080")
#define TIME_OUT_VALUE               (10)
#define RETRIES_VALUE                (5)
#define NO_OF_ARG_IN_SET_SERVER_ADD  (2)
#define PORT_NO_SEPRATOR             (":")
#define ONPINGSTATUS                 ("onPingStatus")
#define ONNETWORKSTATUS              ("onNetworkStatus")
#define RTSP_PROTOCOL                ("rtsp")
#define IP_ADDRESS_SIZE              (32)
#define ON_NAME_RESOLVED             ("onNameResolved")
#define NO_OF_PARAM_IN_REGISTER_FUNC (1)
#ifdef NF_DEBUG
    #define NF_DBG(x) NF_PLUGIN_DBG(x)
#else
    #define NF_DBG(x)
#endif

typedef struct _IP_PING_DATA
{
    PING_HANDLE handle;
    ULONG round_trip_time;  /* in milli seconds */
    PING_STATUS ping_status;
    PING_ERROR_CODE error_code;
} IP_PING_DATA;

typedef enum ip_connection
{
  IP_UNKNOWN, /* IP acquisition not initiated*/
  IP_ACQUIRING, /* IP acquisition initiated*/
  IP_SUCCESS, /* IP acquired */
  IP_FAILED, /* IP acquiring failure */
  IP_ERROR,
} IP_CONNECTION; /* can be static or DHCP */

typedef enum comm_link
{
  LINK_NOT_CONNECTED = 0,
  LINK_CONNECTED     = 1,
  LINK_ERROR
}COMM_LINK;

typedef enum _IPCONFIG_METH
{
    IPCONFIG_METH_PING = 0,
    IPCONFIG_METH_GET_PING_ID,
    IPCONFIG_METH_GET_PING_STATUS,
    IPCONFIG_METH_GET_NETWORK_STATUS,
    IPCONFIG_METH_GET_IP_STATUS,
    IPCONFIG_METH_SET_SERVER_ADR,
    IPCONFIG_METH_GET_STB_IP_ADR,
    IPCONFIG_METH_GET_DNS_IP_ADR,
    IPCONFIG_METH_IS_DHCP_ENABLE,
    IPCONFIG_METH_GET_HOST_BY_NAME,
    IPCONFIG_METH_GET_HOST_ADDR,
    IPCONFIG_METH_GET_HOST_STATUS,
    IPCONFIG_METH_PING_STATUS_LISTENER,
    IPCONFIG_METH_NETWORK_STATUS_LISTENER,
    IPCONFIG_METH_DNS_STATUS_LISTENER,
    IPCONFIG_METH_MAX
}IPCONFIG_METH;

typedef enum _IPCONFIG_PROP
{
    IPCONFIG_PROP_SRM_SERVER = 0,
    IPCONFIG_PROP_IP_UNKNOWN,
    IPCONFIG_PROP_IP_ACQUIRING,
    IPCONFIG_PROP_IP_SUCCESS,
    IPCONFIG_PROP_IP_FAILED,
    IPCONFIG_PROP_IP_ERROR,
    IPCONFIG_PROP_LINK_CONNECTED,
    IPCONFIG_PROP_LINK_NOT_CONNECTED,
    IPCONFIG_PROP_LINK_ERROR
}IPCONFIG_PROP;


typedef enum
{
    NAME_RESOLVED_OK =0,
    NAME_RESOLVED_REQUEST_TIME_OUT = -1,
    NAME_RESOLVED_SERVER_NOT_REACHABLE = -2 ,
    NAME_RESOLVED_UNKNOWN_ERROR = -3

}NAME_RESOLVED_STATUS;

#ifdef NDS_SLIM_CONFIG_LOOM

static SII_ROM jsbFNativeFunctionProc f_ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	DOMUtil_ToStringProgressive2,
	jsbFBindObject_DOMMethodCommon_Call,
};
#endif

static IP_PING_DATA f_ip_ping_data[MAX_NO_HANDLES] = {{0}};
static PING_HANDLE f_HandleDispatchQueue[MAX_NO_HANDLES] = {0};
static UBYTE f_front_index = 0;
static UBYTE f_total_handle = 0;
static NPP f_NPPInstance = NULL;
static TNDCEventListener f_onPingStatus = {0};
static TNDCEventListener f_onNetworkStatus = {0};
static TNDCEventListener f_onNameResolved = {0};
static slim_char *f_name_to_resolved = NULL;
static UBYTE f_ip_adr[IP_ADDRESS_SIZE];

static BOOLEAN f_ignore_cache = TRUE;

static BOOLEAN AddHandleToCircularDispatchQueue(PING_HANDLE handle);
static BOOLEAN DeleteHandleFromCircularDispatchQueue(PING_HANDLE* handle);

static BOOLEAN f_is_ping_listener_enabled = FALSE;
static BOOLEAN f_is_network_listener_enabled = FALSE;
static BOOLEAN f_is_dns_listener_enabled = FALSE;


STATUS IPCONFIG_HandlePingStatus(_in_ ULONG event, _in_ void* payload)
{
    UBYTE count = 0;
    BOOLEAN is_added = FALSE;
    slim_int ret_val = SLIM_E_GENERIC;
    ITV_PING_PAYLOAD* ping_payload = (ITV_PING_PAYLOAD*)payload;
    STATUS status = STATUS_DEFER_DEFAULT;
    NF_ENTRY_DBG(("IPCONFIG_HandlePingStatus "));

    for(count = 0; count < MAX_NO_HANDLES; count++)
    {
        if(f_ip_ping_data[count].handle == ping_payload->handle)
        {
            status = OK;
            f_ip_ping_data[count].ping_status = ping_payload->ping_status;
            f_ip_ping_data[count].error_code = ping_payload->error_code;
            f_ip_ping_data[count].round_trip_time = ping_payload->round_trip_time;

            NF_DBG(("IPCONFIG_HandlePingStatus: handle[%u]  ping_status[%d] "
                "error_code[%d]", f_ip_ping_data[count].handle,
                f_ip_ping_data[count].ping_status,
                f_ip_ping_data[count].error_code));

            is_added = AddHandleToCircularDispatchQueue(ping_payload->handle);
            if((is_added == TRUE) && (f_NPPInstance != NULL))
            {
#ifdef SLIM_CONFIG_DOM
#ifndef NF_IGNORE_NEW_REGISTRATION_METHOD
                if (f_is_ping_listener_enabled)
#endif
                {
                    ret_val = APA_DispatchEvent(f_NPPInstance, &f_onPingStatus, NULL, 0);
                    NF_DBG(("IPCONFIG_HandlePingStatus : APA_DispatchEvent returned: %d", ret_val));
                }
#endif /* SLIM_CONFIG_DOM */
            }
            break;
        }
    }

    if(count == MAX_NO_HANDLES)
    {
        NF_DBG(("IPCONFIG_HandlePingStatus : PING HANDLE Not found"));
    }

    NF_EXIT_DBG(("IPCONFIG_HandlePingStatus"));
    return status;
}

/*****************************************************************************
*
* Function Name :   IPConfig_InitializeClass
* Description   :   initialize the plugin
* Parameters    :   in- TNSPlugin :
*                   in- slim_pix :
*                   in- TNSPlugin_Class:
* Changes       :
* Returns       :   slim_bool
*                    slim_true : if init is succesful
*                    slim_false: if init fails
*
*****************************************************************************/
static slim_bool
IPConfig_InitializeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
    slim_bool ret = slim_true;
    UBYTE count = 0;
    NF_ENTRY_DBG(("IPConfig_InitializeClass"));

    for(count = 0; count < MAX_NO_HANDLES; count++)
    {
        f_ip_ping_data[count].handle = 0;
        f_ip_ping_data[count].ping_status = 0;
        f_ip_ping_data[count].error_code = 0;
        f_ip_ping_data[count].round_trip_time = 0;
        f_HandleDispatchQueue[count] = 0;
    }

    f_front_index = 0;
    f_total_handle = 0;
    f_ignore_cache = TRUE;
    memset(f_ip_adr,0,IP_ADDRESS_SIZE);
    NF_DBG(("IPConfig_InitializeClass : ret: %d ",ret));
    NF_EXIT_DBG(("IPConfig_InitializeClass "));
    return ret;
}

/*****************************************************************************
*
* Function Name :   IPConfig_FinalizeClass
* Description   :   finalize the plugin
* Parameters    :   in- TNSPlugin :
*                   in- slim_pix :
*                   in- TNSPlugin_Class:
* Changes       :
* Returns       :   slim_bool
*                    slim_true : if finalization is succesful
*                    slim_false: if finalization fails
*
*****************************************************************************/
static void
IPConfig_FinalizeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
    UBYTE count = 0;
    NF_ENTRY_DBG(("IPConfig_FinalizeClass "));

    for(count = 0; count < MAX_NO_HANDLES; count++)
    {
        f_ip_ping_data[count].handle = 0;
        f_ip_ping_data[count].ping_status = 0;
        f_ip_ping_data[count].error_code = 0;
        f_ip_ping_data[count].round_trip_time = 0;
        f_HandleDispatchQueue[count] = 0;
    }
    if(f_name_to_resolved != slim_nil)
    {
        NetfrontMemory_Free( f_name_to_resolved);
        f_name_to_resolved = slim_nil;
    }
    memset(f_ip_adr,0,IP_ADDRESS_SIZE);
    f_front_index = 0;
    f_total_handle = 0;
    f_ignore_cache = TRUE;

    NF_EXIT_DBG(("IPConfig_FinalizeClass "));
    return;
}

/*****************************************************************************
*
* Function Name :   IPConfig_New
* Description   :   This method is called when html page creates the IPConfig plugin
* Parameters    :   in- NPMIMEType : mime type
*                   in- NPP : instance of plugin
*                   in- uint16 mode: mode of plugin
*                   in- int16 argc: number of attributes in object tag
*                   in- char* argn[]: attribute name.
*                   in- char* argv[]: value of attributes.
*                   in- NPSavedData* : inforamtion needs to save
* Changes       :
* Returns       :   NPError : Error value suggest failure in creation of object
*                             while NPERR_NO_ERROR suggest object created successfully
*
*
*****************************************************************************/
static NPError
IPConfig_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
            char* argv[], NPSavedData* saved)
{
    NPError ret = NPERR_NO_ERROR;
    USHORT  strLength = 0;
    STATUS status = 0;

    NF_ENTRY_DBG(("IPConfig_New"));
    f_NPPInstance = instance;
    f_ignore_cache = TRUE;
    f_is_network_listener_enabled = FALSE;
    f_is_dns_listener_enabled = FALSE;
    f_is_ping_listener_enabled = FALSE;


#ifdef SLIM_CONFIG_DOM
    status = APIStrLen((UBYTE*)ONPINGSTATUS, &strLength);
    if(status == OK)
    {
        TNDCEventListener_Initialize(&f_onPingStatus, argc, argn, argv,
                                            SLIM_T(ONPINGSTATUS), strLength-1);
    }

    status = APIStrLen((UBYTE*)ONNETWORKSTATUS, &strLength);
    if(status == OK)
    {
        TNDCEventListener_Initialize(&f_onNetworkStatus, argc, argn, argv,
                                            SLIM_T(ONNETWORKSTATUS), strLength-1);
    }

    status = APIStrLen((UBYTE*)ON_NAME_RESOLVED, &strLength);
    if(status == OK)
    {
        TNDCEventListener_Initialize(&f_onNameResolved, argc, argn, argv,
                                            SLIM_T(ON_NAME_RESOLVED), strLength-1);
    }

#endif

    NF_DBG(("IPConfig_New : ret: %d ",ret));
    NF_EXIT_DBG(("IPConfig_New "));
    return ret;
}

/*****************************************************************************
*
* Function Name :   IPConfig_Destroy
* Description   :   This method is called when IPConfig plugin removed
* Parameters    :   in- NPP : instance of plugin
*                   in- NPSavedData**:  saved data to plug-in, need to remove.
*
* Changes       :
* Returns       :   NPError : Error value suggest failure in freeing the object
*                             while NPERR_NO_ERROR suggest object freed successfully
*
*
*****************************************************************************/
static NPError
IPConfig_Destroy(NPP instance, NPSavedData** save)
{
    NPError ret = NPERR_NO_ERROR;
    UBYTE count = 0;

    NF_ENTRY_DBG(("IPConfig_Destroy"));

    f_NPPInstance = NULL;
#ifdef SLIM_CONFIG_DOM
    TNDCEventListener_Finalize(&f_onPingStatus);
    TNDCEventListener_Finalize(&f_onNetworkStatus);
    if(f_onNameResolved.fListenerString != slim_nil)
    {
        TNDCEventListener_Finalize(&f_onNameResolved);
    }
#endif

    for(count = 0; count < MAX_NO_HANDLES; count++)
    {
        f_ip_ping_data[count].handle = 0;
        f_ip_ping_data[count].ping_status = 0;
        f_ip_ping_data[count].error_code = 0;
        f_ip_ping_data[count].round_trip_time = 0;
        f_HandleDispatchQueue[count] = 0;
    }
    if(f_name_to_resolved != slim_nil)
    {
        NetfrontMemory_Free( f_name_to_resolved);
        f_name_to_resolved = slim_nil;
    }
    memset(f_ip_adr,0,IP_ADDRESS_SIZE);
    f_front_index = 0;
    f_total_handle = 0;
    f_ignore_cache = TRUE;
    f_is_network_listener_enabled = FALSE;
    f_is_dns_listener_enabled = FALSE;
    f_is_ping_listener_enabled = FALSE;

    NF_DBG(("IPConfig_Destroy : ret: %d ",ret));
    NF_EXIT_DBG(("IPConfig_Destroy "));
    return ret;
}

/*****************************************************************************
*
* Function Name :   IPConfig_SetWindow
* Description   :   This method set the location of plugin in html page
* Parameters    :   in- NPP : instance of plugin
*                   in- NPWindow*:  Window information.
*
* Changes       :
* Returns       :   NPError : Error value suggest failure
*                             while NPERR_NO_ERROR suggest success
*
*
*****************************************************************************/
static NPError
IPConfig_SetWindow(NPP instance, NPWindow* window)
{
    NPError ret = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("nfp_ipconfig : IPConfig_SetWindow"));

    NF_DBG(("IPConfig_SetWindow : ret: %d ",ret));
    NF_EXIT_DBG(("IPConfig_SetWindow "));
    return ret;
}

/*****************************************************************************
*
* Function Name :   IPConfig_HandleEvent
* Description   :   Recieve event that need to handle by adaption layer
* Parameters    :   in- NPP : instance of plugin
*                   in- void*:  event .
*
* Changes       :
* Returns       :   init16 :
*                       slim_true : if succesfully handle the event
*                       slim_false: if unable to handle
*
*
*
*****************************************************************************/
static int16
IPConfig_HandleEvent(NPP instance, void* event)
{
    slim_bool ret = slim_true;

    NF_ENTRY_DBG(("IPConfig_HandleEvent"));

    NF_EXIT_DBG(("IPConfig_HandleEvent "));
    return ret;
}

/****************************************************************************
 *
 *  Function Name : AddHandleToCircularDispatchQueue
 *  Description   : Adds the Handle from the CircularDispatchQueue.
 *
 *  Arguments     : handle  unique ping handle.
 *
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
static BOOLEAN AddHandleToCircularDispatchQueue(PING_HANDLE handle)
{
    UBYTE count = 0;
    BOOLEAN ret = FALSE;

    NF_ENTRY_DBG(("AddHandleToCircularDispatchQueue"));
    NF_DBG(("AddHandleToCircularDispatchQueue : f_front_index %d, f_total_handle %d ", f_front_index, f_total_handle));
    NF_DBG(("AddHandleToCircularDispatchQueue: handle: %u", handle));

    if(f_total_handle == MAX_NO_HANDLES)
    {
        NF_DBG(("AddHandleToCircularDispatchQueue : Dispatch Queue is Full"));
    }
    else
    {
        count = (f_front_index + f_total_handle) % MAX_NO_HANDLES;
        f_HandleDispatchQueue[count] = handle;
        f_total_handle++;
        ret = TRUE;
    }

    NF_DBG(("AddHandleToCircularDispatchQueue : ret: %d ",ret));
    NF_EXIT_DBG(("AddHandleToCircularDispatchQueue "));
    return ret;
}

/****************************************************************************
 *
 *  Function Name : DeleteHandleFromCircularDispatchQueue
 *  Description   : Deletes the Handle from the CircularDispatchQueue.
 *
 *  Arguments     : handle  unique ping handle.
 *
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
static BOOLEAN DeleteHandleFromCircularDispatchQueue(PING_HANDLE * handle)
{
    BOOLEAN ret = FALSE;

    NF_ENTRY_DBG(("DeleteHandleFromCircularDispatchQueue"));
    NF_DBG(("DeleteHandleFromCircularDispatchQueue : f_front_index %d, f_total_handle %d ", f_front_index, f_total_handle));

    if(f_total_handle == 0)
    {
        NF_DBG(("DeleteHandleFromCircularDispatchQueue : Queue is Empty"));
    }
    else
    {
        *handle = f_HandleDispatchQueue[f_front_index];
        f_front_index = (f_front_index + 1) % MAX_NO_HANDLES;
        f_total_handle--;
        ret = TRUE;
        NF_DBG(("DeleteHandleFromCircularDispatchQueue: handle: %u", *handle));
    }

    NF_DBG(("DeleteHandleFromCircularDispatchQueue : ret: %d ",ret));
    NF_EXIT_DBG(("DeleteHandleFromCircularDispatchQueue "));
    return ret;
}
/*****************************************************************************
*
* Function Name :   IPConfig_getPingStatus
* Description   :   Returns the ping status
* Parameters    :   in- NPP : instance of plugin
*                           in- **in_argv*:  pingID .
                out- *out_result: PING_STATUS_OK
                                 PING_STATUS_NOT_OK
                                 PING_STATUS_PROGRESS
*
* Changes       :
* Returns       :   init16 :
*                       slim_true : if succesfully handle the event
*                       slim_false: if unable to handle
*
*
*
*****************************************************************************/
static slim_int IPConfig_GetPingStatus(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int ret  = SLIM_E_GENERIC;
    UBYTE count = 0;
    TString str = NULL;
    PING_HANDLE ping_handle =  0;

    NF_ENTRY_DBG(("IPConfig_GetPingStatus"));

    ping_handle = slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]), slim_nil, slim_nil);

    for(count = 0; count < MAX_NO_HANDLES; count++)
    {
        if(f_ip_ping_data[count].handle == ping_handle)
        {
            NF_DBG(("IPConfig_GetPingStatus: handle: %u", f_ip_ping_data[count].handle));
            NF_DBG(("IPConfig_GetPingStatus: ping_status: %d", f_ip_ping_data[count].ping_status));
            NF_DBG(("IPConfig_GetPingStatus: error_code: %d", f_ip_ping_data[count].error_code));

            if((f_ip_ping_data[count].ping_status == PING_STATUS_OK)
                && (f_ip_ping_data[count].error_code == PING_ERROR_NONE))
            {
                str = String_NewCS(SLIM_T("PING_STATUS_OK"));
                f_ip_ping_data[count].handle = 0;
            }
            else if((f_ip_ping_data[count].ping_status == PING_STATUS_NOT_OK)
                && (f_ip_ping_data[count].error_code != PING_ERROR_NONE))
            {
                str = String_NewCS(SLIM_T("PING_STATUS_NOT_OK"));
                f_ip_ping_data[count].handle = 0;
            }
            else if((f_ip_ping_data[count].ping_status == PING_STATUS_NOT_OK)
                && (f_ip_ping_data[count].error_code == PING_ERROR_NONE))
            {
                str = String_NewCS(SLIM_T("PING_STATUS_PROGRESS"));
            }
            if(str)
            {
                out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
                out_result->uString.fString = str;
                ret = SLIM_E_OK;
            }
            else
            {
                NF_DBG(("IPConfig_GetPingStatus : SLIM_E_NOMEM"));
                ret = SLIM_E_NOMEM;
            }
            break;
        }
    }
    NF_EXIT_DBG(("IPConfig_GetPingStatus "));
    return ret;
}

/*****************************************************************************
*
* Function Name :   IPConfig_GetPingID
* Description   :   Returns the pingID of the last received ping reponse
* Parameters    :   in- NPP : instance of plugin
*                       in:  none .
                out: int : ping handle
*
* Changes       :
* Returns       :   slim_int :
*                       SLIM_E_OK : if succesfully returns the handle.
*                       SLIM_E_GENERIC: if handle is not found.
*
*
*
*****************************************************************************/
static slim_int IPConfig_GetPingID(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int ret  = SLIM_E_GENERIC;
    BOOLEAN result = FALSE;
    PING_HANDLE handle = 0;

    NF_ENTRY_DBG(("IPConfig_GetPingID"));

    result = DeleteHandleFromCircularDispatchQueue(&handle);

    if(result == TRUE)
    {
        out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        out_result->uInt.fInt = handle;
        ret = SLIM_E_OK;
    }
    else
    {
        out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        out_result->uInt.fInt = 0;
        ret = SLIM_E_OK;
    }
    NF_EXIT_DBG(("IPConfig_GetPingID"));
    return ret;
}

/*****************************************************************************
*
* Function Name :   Ping_Data
* Description   :   Status callback from core
* Parameters    :   in- handle: unique id for the ping query.
                in- round_trip_time: time taken for the round trip
                in- ping_status: Status OK/ NOT_OK
                in- error_code: reason for failure
* Changes       :
* Returns       :   void
*
*****************************************************************************/
static void Ping_Data(PING_HANDLE handle, ULONG round_trip_time,
    PING_STATUS ping_status, PING_ERROR_CODE error_code)
{
    ITV_PING_PAYLOAD payload;

    payload.handle = handle;
    payload.round_trip_time = round_trip_time;  /* in milli seconds */
    payload.ping_status = ping_status;
    payload.error_code = error_code;

    ENGAPISystemSendSelfEvent(AP_EV_ITV_PING_STATUS, &payload, sizeof(ITV_PING_PAYLOAD));
}

/*****************************************************************************
*
* Function Name :   IPConfig_pingRemoteHost
* Description   :   Recieve event that need to handle by adaption layer
* Parameters    :   in- url : IP address of host to be pinged
*                           in- timeout:  time after which ping must be retried .
                in- max_retries:  tries after which ping must give up pinging .
                out handle: unique id for the ping query.
*
* Changes       :
* Returns       :   init16 :
*                       SLIM_E_OK : if ping request is successfully posted and unique handle is received
*                       SLIM_E_GENERIC: if ping request failed
*
*****************************************************************************/
static slim_int IPConfig_PingRemoteHost(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    STATUS status = ERROR;
    slim_int ret  = SLIM_E_GENERIC;
    BYTE* url = NULL;
    USHORT  timeout = 0;
    USHORT max_retries = 0;
    PING_HANDLE handle = 0;
    UBYTE count = 0;

    NF_ENTRY_DBG(("IPConfig_PingRemoteHost"));

    url = (BYTE*)in_argv[0];
    timeout = slim_ss_atoi(in_argv[1], slim_strlen(in_argv[1]), slim_nil, slim_nil);
    max_retries = slim_ss_atoi(in_argv[2], slim_strlen(in_argv[2]), slim_nil, slim_nil);

    for(count = 0; count < MAX_NO_HANDLES; count++)
    {
        if(f_ip_ping_data[count].handle == 0)
        {
            status = ENGAPIIPPingRemoteHost(url, timeout, max_retries, Ping_Data, &handle);

            if(status == OK)
            {
                f_ip_ping_data[count].handle = handle;
                f_ip_ping_data[count].ping_status = PING_STATUS_NOT_OK;
                f_ip_ping_data[count].error_code = PING_ERROR_NONE;
                out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
                out_result->uInt.fInt = handle;
                ret = SLIM_E_OK;
                break;
            }
            else
            {
                NF_DBG(("IPConfig_PingRemoteHost : status of  ENGAPIIPPingRemoteHost 0x%x", status));
                out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
                out_result->uInt.fInt = 0;
                ret = SLIM_E_OK;
                break;
            }
        }
    }
    if(count == MAX_NO_HANDLES)
    {
        NF_DBG(("IPConfig_PingRemoteHost : MAX_NO_HANDLES Reached"));
        out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        out_result->uInt.fInt = 0;
        ret = SLIM_E_OK;
    }


    NF_EXIT_DBG(("IPConfig_PingRemoteHost"));
    return ret;
}
/*****************************************************************************
*
* Function Name :   IPConfig_getNetworkStatus
* Description   :   Recieve event that need to handle by adaption layer
* Parameters    :   in- url : IP address of host to be pinged
*                           in- timeout:  time after which ping must be retried .
                in- max_retries:  tries after which ping must give up pinging .
                out handle: unique id for the ping query.
*
* Changes       :
* Returns       :   init16 :
*                       SLIM_E_OK : if ping request is successfully posted and unique handle is received
*                       SLIM_E_GENERIC: if ping request failed
*
*****************************************************************************/
static slim_int IPConfig_GetNetworkStatus(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    STATUS status = ERROR;
    slim_int ret  = SLIM_E_GENERIC;
    COMM_LINK_STATE link_state  = COMM_LINK_ERROR;
    COMM_LINK_IF_TYPE comm_link_type = IP_IF_ETHERNET;

    NF_ENTRY_DBG(("IPConfig_GetNetworkStatus"));

    status = APIOfsGetCommLinkState(comm_link_type, 0, &link_state);

    if(status == OK)
    {
        switch(link_state)
        {
            case COMM_LINK_NOT_CONNECTED:
                out_result->uInt.fInt = LINK_NOT_CONNECTED;
                break;

            case COMM_LINK_CONNECTED:
                out_result->uInt.fInt = LINK_CONNECTED;
                break;

            case COMM_LINK_ERROR:
                out_result->uInt.fInt = LINK_ERROR;
                break;

            default:
                out_result->uInt.fInt = LINK_ERROR;
                break;
        }
        out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        ret = SLIM_E_OK;
    }
    else
    {
        out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        out_result->uInt.fInt = LINK_ERROR;
        ret = SLIM_E_OK;
    }

    NF_DBG(("IPConfig_GetNetworkStatus : status = %d, link_state = %d", status, link_state));
    NF_DBG(("IPConfig_GetNetworkStatus : ret = %d, ", ret));
    NF_EXIT_DBG(("IPConfig_GetNetworkStatus"));
    return ret;
}
/*****************************************************************************
*
* Function Name :   IPConfig_IPStatus
* Description   :   Recieve event that need to handle by adaption layer
* Parameters    :   in- url : IP address of host to be pinged
*                           in- timeout:  time after which ping must be retried .
                in- max_retries:  tries after which ping must give up pinging .
                out handle: unique id for the ping query.
*
* Changes       :
* Returns       :   init16 :
*                       SLIM_E_OK : if ping request is successfully posted and unique handle is received
*                       SLIM_E_GENERIC: if ping request failed
*
*****************************************************************************/
static slim_int IPConfig_GetIPStatus(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    STATUS status = ERROR;
    slim_int ret  = SLIM_E_GENERIC;
    DIAGNOSTIC_PARAMETER ip_status_info = {{0}};

    NF_ENTRY_DBG(("IPConfig_GetIPStatus"));

    status = ENGAPIIPGetIPDiagnostics(STB_IP_CONNECTION_STATUS, &ip_status_info, DEVICE_ANY);

    if(status == OK)
    {
        switch(ip_status_info.ip_status)
        {
            case IP_STATUS_UNKNOWN:
                out_result->uInt.fInt = IP_UNKNOWN;
                break;
            case IP_STATUS_ACQUIRING:
                out_result->uInt.fInt = IP_ACQUIRING;
                break;
            case IP_STATUS_SUCCESS:
                out_result->uInt.fInt = IP_SUCCESS;
                break;
            case IP_STATUS_FAILED :
                out_result->uInt.fInt = IP_FAILED;
                break;
            default:
                out_result->uInt.fInt = IP_ERROR;
                break;
        }
        out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        ret = SLIM_E_OK;
    }
    else
    {
        out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        out_result->uInt.fInt = IP_ERROR;
        ret = SLIM_E_OK;
    }

    NF_DBG(("IPConfig_GetIPStatus : status = %d, ipconfig_info = %d", status, ip_status_info.ip_status));
    NF_DBG(("IPConfig_GetIPStatus : ret = %d, ", ret));
    NF_EXIT_DBG(("IPConfig_GetIPStatus"));
    return ret;
}
/*****************************************************************************
*
* Function Name :   IPConfig_ServerTypeSRM
* Description   :   return the satic value of SRM server
* Parameters    :   in- NPP : instance of plugin
*                   in- TNDCObjectInfo*:
*                   in- TNDCPropInfo *
*                   in- TNDCValue *
*
*
* Changes       :
* Returns       :   slim_int :
*                       SLIM_E_OK :
*
*
*
*****************************************************************************/
static slim_int
IPConfig_ServerTypeSRM(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{

    NF_ENTRY_DBG(("IPConfig_SERVER_TYPE_SRM"));

    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = SERVER_TYPE_SRM;

    NF_EXIT_DBG(("IPConfig_SERVER_TYPE_SRM"));
    return SLIM_E_OK;
}

/*****************************************************************************
*
* Function Name :   IPConfig_setServerAddress
* Description   :   set the IP address of server
* Parameters    :   in- NPP : instance of plugin
*                   in- TNDCObjectInfo*:
*                   in- TNDCPropInfo *
*                   in- TNDCValue *
*                   in- slim_int in_argc
*                   in- slim_char **in_argv
*                   in- TNDCValue *out_value
*
* Changes       :
* Returns       :   slim_int :
*                       SLIM_E_OK :
*
*
*
*****************************************************************************/
static slim_int
IPConfig_SetServerAddress(NPP instance, TNDCObjectInfo *in_obj,TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_value)
{
    slim_int ret = SLIM_E_OK;
    STATUS status = ERROR;
    UBYTE* port_buf = NULL;
    PROVISION_INFORMATION  prov_info = {{0}};
    USHORT port_length = 0;
    USHORT address_length = 0;
    USHORT server_type_srm = 0;

    NF_ENTRY_DBG(("IPConfig_SetServerAddress "));

    if(NO_OF_ARG_IN_SET_SERVER_ADD == in_argc)
    {
        server_type_srm = slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]), slim_nil, slim_nil);
        if(SERVER_TYPE_SRM == server_type_srm)
        {
            port_buf = (UBYTE *)strstr((char*)in_argv[1], (char*)PORT_NO_SEPRATOR);
            NF_DBG(("IPConfig_SetServerAddress : port_buf : %s", port_buf));
            prov_info.server_name_list_ex.oct_server_info_ex = (OCT_SERVER_INFORMATION_EX *)NetfrontMemory_Malloc(sizeof(OCT_SERVER_INFORMATION_EX));
            if(prov_info.server_name_list_ex.oct_server_info_ex != NULL)
            {
                memset(prov_info.server_name_list_ex.oct_server_info_ex, 0, sizeof(OCT_SERVER_INFORMATION_EX));

                NF_DBG(("IPConfig_SetServerAddress : server address : %s", in_argv[1]));

                if(port_buf != NULL)
                {
                    status = APIStrLen(port_buf, &port_length);

                    NF_DBG(("IPConfig_SetServerAddress : APIStrLen of %s: %d", port_buf, port_length));

                    status = APIStrLen(&in_argv[1][0], &address_length);

                    NF_DBG(("IPConfig_SetServerAddress : APIStrLen of %s: %d", &in_argv[1][0], address_length));

                    status = APIStrnCpy((prov_info.server_name_list_ex.oct_server_info_ex->server),(UBYTE*)in_argv[1], address_length - port_length + 1);

                    status = APIStrnCpy((prov_info.server_name_list_ex.oct_server_info_ex->port),(UBYTE*)(port_buf + 1), port_length - 1);
                }
                else
                {
                    status =  APIStrCpy(&(prov_info.server_name_list_ex.oct_server_info_ex->server[0]), (UBYTE*)in_argv[1]);
                    status =  APIStrCpy(&(prov_info.server_name_list_ex.oct_server_info_ex->port[0]), (UBYTE*)DEFAULT_PORT_NO);
                }
                NF_DBG(("IPConfig_SetServerAddress: server address : %s", prov_info.server_name_list_ex.oct_server_info_ex->server));

                NF_DBG(("IPConfig_SetServerAddress: port : %s", prov_info.server_name_list_ex.oct_server_info_ex->port));

                status = APIStrCpy(&(prov_info.server_name_list_ex.oct_server_info_ex->protocol[0]), (UBYTE*)RTSP_PROTOCOL);

                prov_info.server_name_list_ex.oct_server_info_ex->timeout = TIME_OUT_VALUE;
                prov_info.server_name_list_ex.oct_server_info_ex->retries = RETRIES_VALUE;
                prov_info.server_name_list_ex.size = NO_OF_ARG_IN_SET_SERVER_ADD - 1;

                status = ENGAPIIPSetIPProvisionInfo(SERVER_TYPE_SRM, &prov_info);

                NF_DBG(("IPConfig_SetServerAddress : ENGAPIIPSetIPProvisionInfo returned status : %d", status));
            }
            else
            {
                ret = SLIM_E_NOMEM;
            }
        }
    }
    if(status != OK)
    {
        out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        out_value->uInt.fInt  = NOT_OK;
    }
    else
    {
        out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        out_value->uInt.fInt  = OK;
    }
    if(prov_info.server_name_list_ex.oct_server_info_ex != NULL)
    {
        NetfrontMemory_Free(prov_info.server_name_list_ex.oct_server_info_ex);
    }

    NF_DBG(("IPConfig_SetServerAddress : ret: %d: ",ret));
    NF_EXIT_DBG(("IPConfig_SetServerAddress"));
    return ret;

}





/*****************************************************************************
*
* Function Name :   IPConfig_GetSTBIPAddress
* Description   :   get the IP address of STB
* Parameters    :   in- NPP : instance of plugin
*                   in- TNDCObjectInfo*:
*                   in- TNDCPropInfo *
*                   in- TNDCValue *
*                   in- slim_int in_argc
*                   in- slim_char **in_argv
*                   in- TNDCValue *out_value
*
* Changes       :
* Returns       :   slim_int :
*                       SLIM_E_OK :
*
*
*
*****************************************************************************/


static slim_int
IPConfig_GetSTBIPAddress(NPP instance, TNDCObjectInfo *in_obj,TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_value)
{

    STATUS status = ERROR;
    slim_int ret  = SLIM_E_OK;
    DIAGNOSTIC_PARAMETER ip_status_info = {{0}};
    UBYTE str[IP_ADDRESS_SIZE];
    struct sal_in_addr sal_adr;

    NF_ENTRY_DBG(("IPConfig_GetSTBIPAddress"));

    status = ENGAPIIPGetIPDiagnostics(STB_NI_IP_ADDRESS, &ip_status_info, DEVICE_ANY);
    if(status == OK)
    {
        if(ip_status_info.ip_address.type == IPV6_ADDRESS_TYPE)
        {
           out_value->uString.fString = String_NewCS(SLIM_T(ip_status_info.ip_address.address.IPv6_Address));
           out_value->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
        }
        else if(ip_status_info.ip_address.type == IPV4_ADDRESS_TYPE)
        {
            sal_adr.s_addr = ip_status_info.ip_address.address.IPv4_Address;
            APIStrCpy(str,(UBYTE *) sal_inet_ntoa(sal_adr));


            out_value->uString.fString = String_NewCS(SLIM_T(str));
            out_value->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
        }
        else
        {
            out_value->uString.fString = String_NewCS(SLIM_T(""));
            out_value->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
        }
    }
    else
    {
        out_value->uString.fString = String_NewCS(SLIM_T(""));
        out_value->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
    }

    NF_DBG(("IPConfig_GetSTBIPAddress ret: %d: ",ret));
    NF_EXIT_DBG(("IPConfig_GetSTBIPAddress"));
    return ret;
}

/*****************************************************************************
*
* Function Name :   IPConfig_GetDNSIPAddress
* Description   :   get the IP address of DNS
* Parameters    :   in- NPP : instance of plugin
*                   in- TNDCObjectInfo*:
*                   in- TNDCPropInfo *
*                   in- TNDCValue *
*                   in- slim_int in_argc
*                   in- slim_char **in_argv
*                   in- TNDCValue *out_value
*
* Changes       :
* Returns       :   slim_int :
*                       SLIM_E_OK :
*
*
*
*****************************************************************************/

static slim_int
IPConfig_GetDNSIPAddress(NPP instance, TNDCObjectInfo *in_obj,TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_value)
{
        STATUS status = ERROR;
        slim_int ret  = SLIM_E_OK;
        DIAGNOSTIC_PARAMETER ip_status_info = {{0}};
        int address_count = 0;
        int address_index = 0;
        UBYTE tmp_str[IP_ADDRESS_SIZE];
        UBYTE *str = NULL;
        BOOLEAN isValidDNS = FALSE;
        struct sal_in_addr sal_adr;

        NF_ENTRY_DBG(("IPConfig_GetDNSIPAddress"));

        status = ENGAPIIPGetIPDiagnostics(STB_NI_DNS_SERVER_ADDR_COUNT, &ip_status_info, DEVICE_ANY);
        if(status == OK)
        {
            address_count = ip_status_info.dns_addr_count;



            str = (UBYTE *) NetfrontMemory_Malloc((IP_ADDRESS_SIZE * address_count)*sizeof(UBYTE) + 1);
            if(str != NULL)
            {
                memset(str,0,sizeof(str));
                for(address_index = 0; address_index<address_count; address_index++)
                {
                    ip_status_info.ipTable.instance = address_index;
                    status = ENGAPIIPGetIPDiagnostics(STB_NI_DNS_SERVER_TABLE, &ip_status_info, DEVICE_ANY);
                    if(status == OK)
                    {
                        if(isValidDNS)
                        {
                            APIStrCat(str, (UBYTE*)",");
                        }
                        isValidDNS = TRUE;
                        sal_adr.s_addr = ip_status_info.ipTable.ip_address.address.IPv4_Address;
                        APIStrCpy(tmp_str,(UBYTE *) sal_inet_ntoa(sal_adr));
                        APIStrCat(str,tmp_str);
                    }


                }
                if(isValidDNS == TRUE)
                {

                    out_value->uString.fString = String_NewCS(SLIM_T(str));
                    out_value->uString.fType   = SLIM_NDC_VALUE_TYPE_STRING;
                }

                NetfrontMemory_Free(str);
            }
        }
        if(isValidDNS == FALSE)
        {
            out_value->uString.fString = String_NewCS(SLIM_T(""));
            out_value->uString.fType   = SLIM_NDC_VALUE_TYPE_STRING;
        }

        NF_DBG(("IPConfig_GetDNSIPAddress ret: %d: ",ret));
        NF_EXIT_DBG(("IPConfig_GetDNSIPAddress"));
        return ret;

}

/*****************************************************************************
*
* Function Name :   IPConfig_RegisterPingStatusHandler
* Description   :   Sets state variable if the application
*                   has registered for ping listener.
*
* Parameters    :   in- instance :
*                   in- in_obj :
*                   in- in_info:
*                   in- in_argc:
*                   in- in_argv:
*                   Out- out_result:
* Changes       :
* Returns       :   slim_int
*                    SLIM_E_OK : if it is succesful
*
*****************************************************************************/
static slim_int
IPConfig_RegisterPingStatusHandler(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int ret = SLIM_E_OK;

    NF_ENTRY_DBG(("IPConfig_RegisterPingStatusHandler"));

    if(in_argc == NO_OF_PARAM_IN_REGISTER_FUNC)
    {
        if(strcmp((char *)in_argv[0], "true") == 0)
        {
            NF_DBG(("IPConfig_RegisterPingStatusHandler:Ping status handler is registered"));
            f_is_ping_listener_enabled = TRUE;
        }
        else
        {
            NF_DBG(("IPConfig_RegisterPingStatusHandler:Ping status handler is deregistered"));
            f_is_ping_listener_enabled = FALSE;
        }

        out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        out_result->uInt.fInt  = 0;
    }
    else
    {
        NF_DBG(("IPConfig_RegisterPingStatusHandler: in_argc argument is wrong"));
        out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
    }
    NF_EXIT_DBG(("IPConfig_RegisterPingStatusHandler"));
    return ret;

}

/*****************************************************************************
*
* Function Name :   IPConfig_RegisterNetworkStatusHandler
* Description   :   Sets state variable if the application
*                   has registered for N/W listener.
*
* Parameters    :   in- instance :
*                   in- in_obj :
*                   in- in_info:
*                   in- in_argc:
*                   in- in_argv:
*                   Out- out_result:
* Changes       :
* Returns       :   slim_int
*                    SLIM_E_OK : if it is succesful
*
*****************************************************************************/
static slim_int
IPConfig_RegisterNetworkStatusHandler(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int ret = SLIM_E_OK;

    NF_ENTRY_DBG(("IPConfig_RegisterNetworkStatusHandler"));

    if(in_argc == NO_OF_PARAM_IN_REGISTER_FUNC)
    {
        if(strcmp((char *)in_argv[0], "true") == 0)
        {
            NF_DBG(("IPConfig_RegisterNetworkStatusHandler: N/W status handler is registered"));
            f_is_network_listener_enabled = TRUE;
        }
        else
        {
            NF_DBG(("IPConfig_RegisterNetworkStatusHandler: N/W status handler is deregistered"));
            f_is_network_listener_enabled = FALSE;
        }

        out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        out_result->uInt.fInt  = 0;
    }
    else
    {
        NF_DBG(("IPConfig_RegisterNetworkStatusHandler: in_argc argument is wrong"));
        out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
    }
    NF_EXIT_DBG(("IPConfig_RegisterNetworkStatusHandler"));
    return ret;

}

/*****************************************************************************
*
* Function Name :   IPConfig_RegisterDnsStatusHandler
* Description   :   Sets state variable if the application
*                   has registered for DNS listener.
*
* Parameters    :   in- instance :
*                   in- in_obj :
*                   in- in_info:
*                   in- in_argc:
*                   in- in_argv:
*                   Out- out_result:
* Changes       :
* Returns       :   slim_int
*                    SLIM_E_OK : if it is succesful
*
*****************************************************************************/
static slim_int
IPConfig_RegisterDnsStatusHandler(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int ret = SLIM_E_OK;

    NF_ENTRY_DBG(("IPConfig_RegisterDnsStatusHandler"));

    if(in_argc == NO_OF_PARAM_IN_REGISTER_FUNC)
    {
        if(strcmp((char *)in_argv[0], "true") == 0)
        {
            NF_DBG(("IPConfig_RegisterDnsStatusHandler:DNS status handler is registered"));
            f_is_dns_listener_enabled = TRUE;
        }
        else
        {
            NF_DBG(("IPConfig_RegisterDnsStatusHandler: DNS status handler is deregistered"));
            f_is_dns_listener_enabled = FALSE;
        }

        out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        out_result->uInt.fInt  = 0;
    }
    else
    {
        NF_DBG(("IPConfig_RegisterDnsStatusHandler: in_argc argument is wrong"));
        out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
    }
    NF_EXIT_DBG(("IPConfig_RegisterDnsStatusHandler"));
    return ret;

}

/*****************************************************************************
*
* Function Name :   IPConfig_GetHostAddressStatus
* Description   :   get name resolution request status
* Parameters    :   in- NPP : instance of plugin
*                   in- TNDCObjectInfo*:
*                   in- TNDCPropInfo *
*                   in- TNDCValue *
*                   in- slim_int in_argc
*                   in- slim_char **in_argv
*                   in- TNDCValue *out_value
*
* Changes       :
* Returns       :   slim_int :
*                       SLIM_E_OK :
*
*
*
*****************************************************************************/

static slim_int
IPConfig_GetHostAddressStatus(NPP instance, TNDCObjectInfo *in_obj,TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_value)
{
    slim_int ret = SLIM_E_OK;
    NAME_RESOLVED_STATUS status = NAME_RESOLVED_UNKNOWN_ERROR;

    NF_ENTRY_DBG(("IPConfig_GetHostAddressStatus"));
    if(f_name_to_resolved != slim_nil)
    {
        NetfrontMemory_Free( f_name_to_resolved);
        f_name_to_resolved = slim_nil;
        memset(f_ip_adr,0,IP_ADDRESS_SIZE);
        status = NAME_RESOLVED_OK;

    }
    if(out_value != slim_nil)
    {
        out_value->uInt.fType =     SLIM_NDC_VALUE_TYPE_INT;
        out_value->uInt.fInt  =  status;
    }
    else
    {
        ret = SLIM_E_GENERIC;
    }
    NF_EXIT_DBG(("IPConfig_GetHostAddressStatus"));
    return ret;
}

/*****************************************************************************
*
* Function Name :   IPConfig_GetHostAddress
* Description   :   get the resolved Ip address
* Parameters    :   in- NPP : instance of plugin
*                   in- TNDCObjectInfo*:
*                   in- TNDCPropInfo *
*                   in- TNDCValue *
*                   in- slim_int in_argc
*                   in- slim_char **in_argv
*                   in- TNDCValue *out_value
*
* Changes       :
* Returns       :   slim_int :
*                       SLIM_E_OK :
*
*
*
*****************************************************************************/


static slim_int
IPConfig_GetHostAddress(NPP instance, TNDCObjectInfo *in_obj,TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_value)
{
    slim_int ret = SLIM_E_OK;
    NF_ENTRY_DBG(("IPConfig_GetHostAddress"));
    if(out_value != slim_nil)
    {
        if(f_name_to_resolved != slim_nil)
        {
            out_value->uString.fType =  SLIM_NDC_VALUE_TYPE_STRING;
            out_value->uString.fString = String_NewCS(SLIM_T(f_ip_adr));
        }
        else
        {
            out_value->uUndefined.fType =   SLIM_NDC_VALUE_TYPE_UNDEFINED;
        }
    }
    else
    {
        ret = SLIM_E_GENERIC;
    }

    NF_EXIT_DBG(("IPConfig_GetHostAddress"));
	return ret;
}

/*****************************************************************************
*
* Function Name :   IPConfig_GetHostByName
* Description   :   send a request to resolve the name
* Parameters    :   in- NPP : instance of plugin
*                   in- TNDCObjectInfo*:
*                   in- TNDCPropInfo *
*                   in- TNDCValue *
*                   in- slim_int in_argc
*                   in- slim_char **in_argv
*                   in- TNDCValue *out_value
*
* Changes       :
* Returns       :   slim_int :
*                       SLIM_E_OK :
*
*
*
*****************************************************************************/



static slim_int
IPConfig_GetHostByName(NPP instance, TNDCObjectInfo *in_obj,TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_value)
{
    STATUS status = ERROR;
    slim_int ret = SLIM_E_OK;
    USHORT len = 0;
    BOOLEAN match = FALSE;
    NF_ENTRY_DBG(("IPConfig_GetHostByName"));
    if(in_argc > 0 && f_name_to_resolved == NULL)
    {
        APIStrCmp((const UBYTE *)&in_argv[1][0], (const UBYTE *)"true" , &match);
        if(match == TRUE)
        {
            f_ignore_cache = TRUE;
        }
        else
        {
             f_ignore_cache = FALSE;
        }
        status = APIStrLen(in_argv[0],&len);
        if(status == OK && len > 0)
        {
            f_name_to_resolved = (slim_char *)NetfrontMemory_Malloc((len)*sizeof(slim_char));
            if(f_name_to_resolved != NULL)
            {
                memcpy(f_name_to_resolved, in_argv[0], len);
                APISetMarkerEvent(MARKER_NETFRONT_GET_HOST_BY_NAME);
            }
            else
            {
                ret = SLIM_E_NOMEM;
                status = ERROR;
            }
        }
        else
        {
            status = ERROR;
        }
    }
    if(out_value != slim_nil)
    {
        if(status == OK)
        {
            out_value->uBool.fBool = slim_true;
        }
        else
        {
            out_value->uBool.fBool = slim_false;
        }
        out_value->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
    }
    else
    {
        ret = SLIM_E_GENERIC;
    }
    NF_EXIT_DBG(("IPConfig_GetHostByName"));
    return ret;
}


/*****************************************************************************
*
* Function Name :   IPConfig_isDHCPEnable
* Description   :   tells if DHCP is enable
*                       //TODO: we need to modify for other project if they have static IP also. This only for KBW VOD application if KBW will come for static IP then code needs to modify
*
*
*
* Changes       :
* Returns       :   init16 :
*                       SLIM_E_OK : if ping request is successfully posted and unique handle is received
*                       SLIM_E_GENERIC: if ping request failed
*
*****************************************************************************/
static slim_int IPConfig_IsDHCPEnable(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{

    slim_int ret  = SLIM_E_OK;
    STATUS status = ERROR;
    PERSISTENT_IPCONFIG_CONTROL ip_config_control =   {0};

    NF_ENTRY_DBG(("IPConfig_IsDHCPEnable"));

	status = ENGAPIStorageGetIPConfigControl(&ip_config_control);
	if(status == OK)
	{
    	if(ip_config_control.source == IP_SOURCE_DHCP)
    	{
        	out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
			out_result->uBool.fBool = slim_true;
    	}
    	else
    	{
        	out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
        	out_result->uBool.fBool = slim_false;
    	}
	}
	else
	{
        out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
    	NF_ERROR_DBG(("IPConfig_IsDHCPEnable : ENGAPIStorageGetIPConfigControl returned 0x%x", status));
    }
    NF_DBG(("IPConfig_IsDHCPEnable : ret = %d, status = 0x%x, source = %d",
                                        ret, status, ip_config_control.source));
    NF_EXIT_DBG(("IPConfig_IsDHCPEnable"));
    return ret;
}



/*****************************************************************************
*
* Function Name :   IPConfig_LinkNotConnected
* Description   :   Recieve event that need to handle by adaption layer
* Parameters    :   out_value : LINK_NOT_CONNECTED
* Returns       :   init16 :
*                       SLIM_E_OK : if ping request is successfully posted and unique handle is received
*                       SLIM_E_GENERIC: if ping request failed
*
*****************************************************************************/
static slim_int
IPConfig_LinkNotConnected(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{

    NF_ENTRY_DBG(("IPConfig_LinkNotConnected "));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = LINK_NOT_CONNECTED;
    NF_EXIT_DBG(("IPConfig_LinkNotConnected"));
    return SLIM_E_OK;
}

/*****************************************************************************
*
* Function Name :   IPConfig_LinkConnected
* Description   :   Recieve event that need to handle by adaption layer
* Parameters    :   out_value : LINK_CONNECTED
* Returns       :   init16 :
*                       SLIM_E_OK : if ping request is successfully posted and unique handle is received
*                       SLIM_E_GENERIC: if ping request failed
*
*****************************************************************************/
static slim_int
IPConfig_LinkConnected(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("IPConfig_LinkConnected"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = LINK_CONNECTED;
    NF_EXIT_DBG(("IPConfig_LinkConnected"));
    return SLIM_E_OK;
}

/*****************************************************************************
*
* Function Name :   IPConfig_LinkError
* Description   :   Recieve event that need to handle by adaption layer
* Parameters    :   out_value : LINK_ERROR
* Returns       :   init16 :
*                       SLIM_E_OK : if ping request is successfully posted and unique handle is received
*                       SLIM_E_GENERIC: if ping request failed
*
*****************************************************************************/
static slim_int
IPConfig_LinkError(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("IPConfig_LinkError"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = LINK_ERROR;
    NF_EXIT_DBG(("IPConfig_LinkError"));
    return SLIM_E_OK;
}

/*****************************************************************************
*
* Function Name :   IPConfig_IpStatusUnknown
* Description   :   Recieve event that need to handle by adaption layer
* Parameters    :   out_value : NFP_IP_STATUS_UNKNOWN
* Returns       :   init16 :
*                       SLIM_E_OK : if ping request is successfully posted and unique handle is received
*                       SLIM_E_GENERIC: if ping request failed
*
*****************************************************************************/
static slim_int
IPConfig_IpStatusUnknown(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("IPConfig_IpStatusUnknown"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = IP_UNKNOWN;
    NF_EXIT_DBG(("IPConfig_IpStatusUnknown"));
    return SLIM_E_OK;
}

/*****************************************************************************
*
* Function Name :   IPConfig_IpStatusAcquiring
* Description   :   Recieve event that need to handle by adaption layer
* Parameters    :   out_value : NFP_IP_STATUS_ACQUIRING
* Returns       :   init16 :
*                       SLIM_E_OK : if ping request is successfully posted and unique handle is received
*                       SLIM_E_GENERIC: if ping request failed
*
*****************************************************************************/
static slim_int
IPConfig_IpStatusAcquiring(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("IPConfig_IpStatusAcquiring"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = IP_ACQUIRING;
    NF_EXIT_DBG(("IPConfig_IpStatusAcquiring"));
    return SLIM_E_OK;
}

/*****************************************************************************
*
* Function Name :   IPConfig_IpStatusSuccess
* Description   :   Recieve event that need to handle by adaption layer
* Parameters    :   out_value : NFP_IP_STATUS_SUCCESS
* Returns       :   init16 :
*                       SLIM_E_OK : if ping request is successfully posted and unique handle is received
*                       SLIM_E_GENERIC: if ping request failed
*
*****************************************************************************/
static slim_int
IPConfig_IpStatusSuccess(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("IPConfig_IpStatusSuccess"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = IP_SUCCESS;
    NF_EXIT_DBG(("IPConfig_IpStatusSuccess"));
    return SLIM_E_OK;
}

/*****************************************************************************
*
* Function Name :   IPConfig_IpStatusFailed
* Description   :   Recieve event that need to handle by adaption layer
* Parameters    :   out_value : NFP_IP_STATUS_FAILED
* Returns       :   init16 :
*                       SLIM_E_OK : if ping request is successfully posted and unique handle is received
*                       SLIM_E_GENERIC: if ping request failed
*
*****************************************************************************/
static slim_int
IPConfig_IpStatusFailed(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("IPConfig_IpStatusFailed"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = IP_FAILED;
    NF_EXIT_DBG(("IPConfig_IpStatusFailed"));
    return SLIM_E_OK;
}

/*****************************************************************************
*
* Function Name :   IPConfig_IpStatusError
* Description   :   Recieve event that need to handle by adaption layer
* Parameters    :   out_value : NFP_IP_STATUS_ERROR
* Returns       :   init16 :
*                       SLIM_E_OK : if ping request is successfully posted and unique handle is received
*                       SLIM_E_GENERIC: if ping request failed
*
*****************************************************************************/
static slim_int
IPConfig_IpStatusError(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("IPConfig_IpStatusError"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = IP_ERROR;
    NF_EXIT_DBG(("IPConfig_IpStatusError"));
    return SLIM_E_OK;
}

/*****************************************************************************
*
* Function Name :   IPConfig_GetValue
* Description   :   This method used to register plugin-object with netfront
* Parameters    :   in- NPP : instance of plugin
*                   in- NPPVariable:  plugin variable.
*                   out-void *ret_value:  return value
*
* Changes       :
* Returns       :   NPError : Error value suggest failure
*                             while NPERR_NO_ERROR suggest success
*
*
*****************************************************************************/
static NPError
IPConfig_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
    NPError err = NPERR_NO_ERROR;
    TNDCObjectInfo object;
    TNDCMethodInfo method[IPCONFIG_METH_MAX];
    TNDCPropInfo prop[IPCONFIG_PLUGIN_PROPERTY_NO];
    slim_pix ndc = slim_pix_nil;

    NF_ENTRY_DBG(("IPConfig_GetValue"));

    if (variable == NPPVpluginNF3DirectConnect)
    {
        slim_memset(method, 0, sizeof(method));

        method[0].fMethodName = SLIM_T("ping");
        method[0].fMethodProc = IPConfig_PingRemoteHost;
        method[0].fUserData   = (slim_opaque)IPCONFIG_METH_PING;
#ifdef NDS_SLIM_CONFIG_LOOM
        method[0].fCallProcArray = f_ProcArray;
        method[0].fConstructProcArray = slim_nil;
#endif

        method[1].fMethodName = SLIM_T("getPingID");
        method[1].fMethodProc = IPConfig_GetPingID;
        method[1].fUserData   = (slim_opaque)IPCONFIG_METH_GET_PING_ID;
#ifdef NDS_SLIM_CONFIG_LOOM
        method[1].fCallProcArray = f_ProcArray;
        method[1].fConstructProcArray = slim_nil;
#endif

        method[2].fMethodName = SLIM_T("getPingStatus");
        method[2].fMethodProc = IPConfig_GetPingStatus;
        method[2].fUserData   = (slim_opaque)IPCONFIG_METH_GET_PING_STATUS;
#ifdef NDS_SLIM_CONFIG_LOOM
        method[2].fCallProcArray = f_ProcArray;
        method[2].fConstructProcArray = slim_nil;
#endif

        method[3].fMethodName = SLIM_T("getNetworkStatus");
        method[3].fMethodProc = IPConfig_GetNetworkStatus;
        method[3].fUserData   = (slim_opaque)IPCONFIG_METH_GET_NETWORK_STATUS;
#ifdef NDS_SLIM_CONFIG_LOOM
        method[3].fCallProcArray = f_ProcArray;
        method[3].fConstructProcArray = slim_nil;
#endif

        method[4].fMethodName = SLIM_T("getIPStatus");
        method[4].fMethodProc = IPConfig_GetIPStatus;
        method[4].fUserData   = (slim_opaque)IPCONFIG_METH_GET_IP_STATUS;
#ifdef NDS_SLIM_CONFIG_LOOM
        method[4].fCallProcArray = f_ProcArray;
        method[4].fConstructProcArray = slim_nil;
#endif

        method[5].fMethodName = SLIM_T("setServerAddress");
        method[5].fMethodProc = IPConfig_SetServerAddress;
        method[5].fUserData   = (slim_opaque)IPCONFIG_METH_SET_SERVER_ADR;
#ifdef NDS_SLIM_CONFIG_LOOM
        method[5].fCallProcArray = f_ProcArray;
        method[5].fConstructProcArray = slim_nil;
#endif

        method[6].fMethodName = SLIM_T("getSTBIPAddress");
        method[6].fMethodProc = IPConfig_GetSTBIPAddress;
        method[6].fUserData   = (slim_opaque)IPCONFIG_METH_GET_STB_IP_ADR;
#ifdef NDS_SLIM_CONFIG_LOOM
        method[6].fCallProcArray = f_ProcArray;
        method[6].fConstructProcArray = slim_nil;
#endif

        method[7].fMethodName = SLIM_T("getDNSIPAddress");
        method[7].fMethodProc = IPConfig_GetDNSIPAddress;
        method[7].fUserData   = (slim_opaque)IPCONFIG_METH_GET_DNS_IP_ADR;
#ifdef NDS_SLIM_CONFIG_LOOM
        method[7].fCallProcArray = f_ProcArray;
        method[7].fConstructProcArray = slim_nil;
#endif


        method[8].fMethodName = SLIM_T("isDHCPEnable");
        method[8].fMethodProc = IPConfig_IsDHCPEnable;
        method[8].fUserData   = (slim_opaque)IPCONFIG_METH_IS_DHCP_ENABLE;
#ifdef NDS_SLIM_CONFIG_LOOM
        method[8].fCallProcArray = f_ProcArray;
        method[8].fConstructProcArray = slim_nil;
#endif

        method[9].fMethodName = SLIM_T("getHostByName");
        method[9].fMethodProc = IPConfig_GetHostByName;
        method[9].fUserData   = (slim_opaque)IPCONFIG_METH_GET_HOST_BY_NAME;
#ifdef NDS_SLIM_CONFIG_LOOM
        method[9].fCallProcArray = f_ProcArray;
        method[9].fConstructProcArray = slim_nil;
#endif

        method[10].fMethodName = SLIM_T("getHostAddress");
        method[10].fMethodProc = IPConfig_GetHostAddress;
        method[10].fUserData   = (slim_opaque)IPCONFIG_METH_GET_HOST_ADDR;
#ifdef NDS_SLIM_CONFIG_LOOM
        method[10].fCallProcArray = f_ProcArray;
        method[10].fConstructProcArray = slim_nil;
#endif
        method[11].fMethodName = SLIM_T("getHostAddressStatus");
        method[11].fMethodProc = IPConfig_GetHostAddressStatus;
        method[11].fUserData   = (slim_opaque)IPCONFIG_METH_GET_HOST_STATUS;
#ifdef NDS_SLIM_CONFIG_LOOM
        method[11].fCallProcArray = f_ProcArray;
        method[11].fConstructProcArray = slim_nil;
#endif
        method[12].fMethodName = SLIM_T("registerPingStatusHandler");
        method[12].fMethodProc = IPConfig_RegisterPingStatusHandler;
        method[12].fUserData   = (slim_opaque)IPCONFIG_METH_PING_STATUS_LISTENER;
#ifdef NDS_SLIM_CONFIG_LOOM
        method[12].fCallProcArray = f_ProcArray;
        method[12].fConstructProcArray = slim_nil;
#endif
        method[13].fMethodName = SLIM_T("registerNetworkStatusHandler");
        method[13].fMethodProc = IPConfig_RegisterNetworkStatusHandler;
        method[13].fUserData   = (slim_opaque)IPCONFIG_METH_NETWORK_STATUS_LISTENER;
#ifdef NDS_SLIM_CONFIG_LOOM
        method[13].fCallProcArray = f_ProcArray;
        method[13].fConstructProcArray = slim_nil;
#endif
        method[14].fMethodName = SLIM_T("registerNameResolveHandler");
        method[14].fMethodProc = IPConfig_RegisterDnsStatusHandler;
        method[14].fUserData   = (slim_opaque)IPCONFIG_METH_DNS_STATUS_LISTENER;
#ifdef NDS_SLIM_CONFIG_LOOM
        method[14].fCallProcArray = f_ProcArray;
        method[14].fConstructProcArray = slim_nil;
#endif
        slim_memset(prop, 0, sizeof(prop));

        prop[0].fPropName   = SLIM_T("SERVER_TYPE_SRM");
        prop[0].fGetterProc = IPConfig_ServerTypeSRM;
        prop[0].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[0].fUserData   = (slim_opaque)IPCONFIG_PROP_SRM_SERVER;

        prop[1].fPropName   = SLIM_T("IP_UNKNOWN");
        prop[1].fGetterProc = IPConfig_IpStatusUnknown;
        prop[1].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[1].fUserData   = (slim_opaque)IPCONFIG_PROP_IP_UNKNOWN;

        prop[2].fPropName   = SLIM_T("IP_ACQUIRING");
        prop[2].fGetterProc = IPConfig_IpStatusAcquiring;
        prop[2].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[2].fUserData   = (slim_opaque)IPCONFIG_PROP_IP_ACQUIRING;

        prop[3].fPropName   = SLIM_T("IP_SUCCESS");
        prop[3].fGetterProc = IPConfig_IpStatusSuccess;
        prop[3].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[3].fUserData   = (slim_opaque)IPCONFIG_PROP_IP_SUCCESS;

        prop[4].fPropName   = SLIM_T("IP_FAILED");
        prop[4].fGetterProc = IPConfig_IpStatusFailed;
        prop[4].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[4].fUserData   = (slim_opaque)IPCONFIG_PROP_IP_FAILED;

        prop[5].fPropName   = SLIM_T("IP_ERROR");
        prop[5].fGetterProc = IPConfig_IpStatusError;
        prop[5].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[5].fUserData   = (slim_opaque)IPCONFIG_PROP_IP_ERROR;

        prop[6].fPropName   = SLIM_T("LINK_NOT_CONNECTED");
        prop[6].fGetterProc = IPConfig_LinkNotConnected;
        prop[6].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[6].fUserData   = (slim_opaque)IPCONFIG_PROP_LINK_CONNECTED;

        prop[7].fPropName   = SLIM_T("LINK_CONNECTED");
        prop[7].fGetterProc = IPConfig_LinkConnected;
        prop[7].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[7].fUserData   = (slim_opaque)IPCONFIG_PROP_LINK_NOT_CONNECTED;

        prop[8].fPropName   = SLIM_T("LINK_ERROR");
        prop[8].fGetterProc = IPConfig_LinkError;
        prop[8].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[8].fUserData   = (slim_opaque)IPCONFIG_PROP_LINK_ERROR;


        slim_memset(&object, 0, sizeof(object));

        object.fMethods    = SLIM_ARRAYSIZE(method);
        object.fMethodList = method;
        object.fUserData   = (slim_opaque)SLIM_T("object userdata");

        object.fProps      = SLIM_ARRAYSIZE(prop);
        object.fPropList   = prop;

        err = NFWRAP_APA_RegisterNDCObject(instance, &object, &ndc, NFPLUGIN_NDCDeleteCallback);
    }
    else
    {
        err = NPERR_GENERIC_ERROR;
    }

    NF_DBG(("IPConfig_GetValue : err: %d ",err));
    NF_EXIT_DBG(("IPConfig_GetValue"));
    return err;
}

/****************************************************************************
 *
 *  Function Name : IPConfig_NetworkStatusHandler
 *  Description   : Event handler for OFS COMM_LINK_STATUS event.
 *
 *  Arguments     : event   Event.
 *                  payload Event Payload.
 *
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS IPConfig_NetworkStatusHandler(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    slim_bool ret = slim_true;

    NF_ENTRY_DBG(("IPConfig_NetworkStatusHandler "));
    NF_DBG(("IPConfig_NetworkStatusHandler : event:%u", event));

#ifdef FEATURE_OVERLAY_APP
    if ((Netfront_IsOverlayApp() == TRUE) &&
        (APPMGRGetOverlayAppState() != APPMGR_APP_STATE_ACTIVE_FOCUSSED))
    {
        NF_DBG(("IPConfig_NetworkStatusHandler:OVERLAY APP"));
        status = STATUS_DEFER_DEFAULT;
    }
    else
#endif /* FEATURE_OVERLAY_APP */
    {
        NF_DBG(("IPConfig_NetworkStatusHandler:f_is_network_listener_enabled[%d] f_NPPInstance[%X]",
                f_is_network_listener_enabled,f_NPPInstance	));

        if (f_NPPInstance!= NULL)
        {
            #ifdef SLIM_CONFIG_DOM
               #ifndef NF_IGNORE_NEW_REGISTRATION_METHOD
               if (f_is_network_listener_enabled)
               #endif
               {
                   ret = APA_DispatchEvent(f_NPPInstance, &f_onNetworkStatus, NULL, 0);
                   NF_DBG(("IPConfig_NetworkStatusHandler : APA_DispatchEvent returned: %d", ret));
                   status = OK;
               }
            #endif
        }
    }

    NF_DBG(("IPConfig_NetworkStatusHandler status: %d: ", status));
    NF_EXIT_DBG(("IPConfig_NetworkStatusHandler"));
    return status;
}
/****************************************************************************
 *
 *  Function Name : IpConfig_HandleGetHostByNameRequest
 *  Description   : Event handler for MARKER_NETFRONT_GET_HOST_BY_NAME event.
 *
 *  Arguments     : void.
 *
 *  Returns       : void
 *
 ******************************************************************************/
void IpConfig_HandleGetHostByNameRequest(void)
{
    SAL_PFHOSTENT   host    = NULL;
    int dns_query_flag = DNS_REQ_TYPE_SYNC;
    struct sal_in_addr sal_adr;
    SHORT result = -1;

    NF_ENTRY_DBG(("IpConfig_HandleGetHostByNameRequest"));
    if(f_name_to_resolved != NULL)
    {
		if(f_ignore_cache == TRUE)
       	{
			dns_query_flag |= DNS_REQ_TYPE_NO_CACHE;
       	}

       	NF_DBG(("IpConfig_HandleGetHostByNameRequest: f_name_to_resolved[%s], f_ignore_cache[%d], dns_query_flag[%d]",
       	            f_name_to_resolved, f_ignore_cache, dns_query_flag));

        result = gethostbynameex((char *)f_name_to_resolved, dns_query_flag , NULL, &host);

		NF_DBG(("IpConfig_HandleGetHostByNameRequest: gethostbynameex returned [%d]", result));

        if(host != NULL)
        {
            sal_adr.s_addr = host->ip_addr.s_un.s_addr;
            APIStrCpy(f_ip_adr ,(UBYTE *) sal_inet_ntoa(sal_adr));
        }
        if(f_NPPInstance)
        {
        #ifndef NF_IGNORE_NEW_REGISTRATION_METHOD
            if (f_is_dns_listener_enabled)
        #endif
            {
                APA_DispatchEvent(f_NPPInstance, &f_onNameResolved, NULL, 0);
            }
        }

    }
    NF_EXIT_DBG(("IpConfig_HandleGetHostByNameRequest"));
}

/*****************************************************************************
*
* Function Name :   NDS_NF_RegisterIPConfig
* Description   :   Register the IPConfig plugin to netfront engine
* Parameters    :   in- TNSPlugin
* Changes       :
* Returns       :   slim_bool
*                    slim_true : plug-in registeration is succesful
*                    slim_false: unable to register plug-in
*
*****************************************************************************/
slim_bool NDS_NF_RegisterIPConfig(TNSPlugin *self)
{
    slim_bool ret = slim_false;
    TNSPlugin_Class plugin_class;

    NF_ENTRY_DBG(("NDS_NF_RegisterIPConfig"));

    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
    if(self != slim_nil)
    {
        plugin_class.fSize = sizeof(TNSPlugin_Class);
        plugin_class.fFlag = 0;
        plugin_class.fName = String_NewCS(SLIM_T("IPConfig"));

        plugin_class.fDescription  = String_NewCS(SLIM_T("Configures IP of various server"));
        plugin_class.fMIMEType     = String_NewCS(SLIM_T("application/NDS-JS-EXT-IPConfig"));
        plugin_class.fSuffixes     = String_NewCS(SLIM_T("IPConfig"));
        plugin_class.fFileOpenName = String_NewCS(SLIM_T("IPConfig"));

        plugin_class.fClassInitProc    = IPConfig_InitializeClass;
        plugin_class.fClassFinProc     = IPConfig_FinalizeClass;
        plugin_class.fNPPFuncs.size    = sizeof(NPPluginFuncs);
        plugin_class.fNPPFuncs.version = IPCONFIG_PLUGIN_VERSION;

        plugin_class.fNPPFuncs.newp      = IPConfig_New;
        plugin_class.fNPPFuncs.destroy   = IPConfig_Destroy;
        plugin_class.fNPPFuncs.setwindow = IPConfig_SetWindow;
        plugin_class.fNPPFuncs.newstream = slim_nil;

        plugin_class.fNPPFuncs.destroystream = slim_nil;
        plugin_class.fNPPFuncs.asfile        = slim_nil;
        plugin_class.fNPPFuncs.writeready    = slim_nil;

        plugin_class.fNPPFuncs.write    = slim_nil;
        plugin_class.fNPPFuncs.event    = IPConfig_HandleEvent;
        plugin_class.fNPPFuncs.getvalue = IPConfig_GetValue;


        if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
        && plugin_class.fSuffixes && plugin_class.fFileOpenName)
        {
            if (TNSPlugin_RegisterClass(self, &plugin_class))
            {
                ret = slim_true;
            }
        }
    }

    NF_DBG(("NDS_NF_RegisterIPConfig : ret: %d ",ret));
    NF_EXIT_DBG(("NDS_NF_RegisterIPConfig "));
    return ret;
}
#endif /* ENABLE_PLUGIN_IP_SUPPORT */

