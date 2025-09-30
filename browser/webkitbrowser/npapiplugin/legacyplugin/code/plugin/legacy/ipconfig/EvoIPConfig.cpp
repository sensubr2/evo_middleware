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
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  IP Config plugin
*  File Name           :  EvoIPConfig.cpp
*  Author              :  prashanth
*
*  Description         :
*
******************************************************************************/
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <errno.h>

extern "C" {
#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "hditype.h"
#include "apitype.h"
#include "apiinit.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "appmgr.h"
#include "apiofs.h"
#include "ofs.h"
#include "apioig.h"
#include "apiprov.h"
#include "apierror.h"
#include "api_ffs.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appevent.h"
#include "storage.h"
#include "appip.h"
#include "ip.h"

/* Webkit includes */
#include "wkdebug.h"
#include "wkevent.h"
#include "wkmutex.h"
}

#include "EvoPluginInstance.h"
#include "EvoLegacyPluginInstance.h"
#include "EvoNPObjBase.h"
#include "EvoLegacyPluginScript.h"
#include "EvoIPConfig.h"
#include "EvoPluginUtility.h"

#define WK_DBG(x) WK_PLUGIN_IPCONFIG_DBG(x)

#define SERVER_TYPE_SRM              (0x11)
#define DEFAULT_PORT_NO              ("8080")
#define RTSP_PROTOCOL                ("rtsp")
#define TIME_OUT_VALUE               (10)
#define RETRIES_VALUE                (5)
#define NO_OF_ARG_IN_SET_SERVER_ADD  (2)
#define GET_HOST_BY_NAME_EVENT       (0x1)
#define MAX_NO_HANDLES               (4)

typedef enum _IP_CONNECTION_
{
  IP_UNKNOWN,   // IP acquisition not initiated
  IP_ACQUIRING, // IP acquisition initiated
  IP_SUCCESS,   // IP acquired
  IP_FAILED,    // IP acquisition failure
  IP_ERROR,     // Error while acquiring IP
} IP_CONNECTION;

typedef enum _COMM_LINK_
{
  LINK_NOT_CONNECTED,   // N/W Cable not connected
  LINK_CONNECTED,       // N/W Cable is connected
  LINK_ERROR,           // N/W cable error
} COMM_LINK;

typedef enum _HOST_BY_NAME_STATUS_
{
  NOT_REACHABLE = -2,
  TIMED_OUT = -1,
  SUCCESS = 0,
} HOST_BY_NAME_STATUS;

// ************Scriptable properties of scriptable object **********************
// one identifier per property
enum
{
    PropID_SERVER_TYPE_SRM,
    PropID_LINK_NOT_CONNECTED,
    PropID_LINK_CONNECTED,
    PropID_LINK_ERROR,
    PropID_IP_UNKNOWN,
    PropID_IP_ACQUIRING,
    PropID_IP_SUCCESS,
    PropID_IP_FAILED,
    PropID_IP_ERROR,
    NUM_PROPERTY_IDENTIFIERS
};

//********************Scriptable methods of our scriptable object***************
// one identifier per method
enum
{
    METHODID_GET_HOST_BY_NAME,
    METHODID_SET_SERVER_ADDRESS,
    METHODID_PING_REMOTE_HOST,
    METHODID_GET_IP_STATUS,
    METHODID_GET_STB_IP_ADDRESS,
    METHODID_GET_DNS_IP_ADDRESS,
    METHODID_IS_DHCP_ENABLED,
    METHODID_GET_NETWORK_STATUS,
    METHODID_REGISTER_PING_STATUS_HANDLER,
    METHODID_REGISTER_NW_STATUS_HANDLER,
    METHODID_REGISTER_NAME_RESOLVE_HANDLER,
    NUM_METHOD_IDENTIFIERS
};

static NPIdentifier f_pluginPropertyIdentifiers[NUM_PROPERTY_IDENTIFIERS];

static const NPUTF8 *f_pluginPropertyIdentifierNames[NUM_PROPERTY_IDENTIFIERS] = {
    "SERVER_TYPE_SRM",
    "LINK_NOT_CONNECTED",
    "LINK_CONNECTED",
    "LINK_ERROR",
    "IP_UNKNOWN",
    "IP_ACQUIRING",
    "IP_SUCCESS",
    "IP_FAILED",
    "IP_ERROR"
};

static NPIdentifier f_pluginMethodIdentifiers[NUM_METHOD_IDENTIFIERS];

static const NPUTF8 *f_apluginMethodIdentifierNames[NUM_METHOD_IDENTIFIERS] = {
    "getHostByName",
    "setServerAddress",
    "ping",
    "getIPStatus",
    "getSTBIPAddress",
    "getDNSIPAddress",
    "isDHCPEnable",
    "getNetworkStatus",
    "registerPingStatusHandler",
    "registerNetworkStatusHandler",
    "registerNameResolveHandler"
};

//Callback handlers
static PING_SATUS_HANDLER_DATA f_npapiPing;
static DNS_STATUS_HANDLER_DATA f_npapiDNSResolve;
//Ping payload Data
static ITV_PING_PAYLOAD f_pingData[MAX_NO_HANDLES] = {{0}};

//Callback Registration
static void registerPingStatusCb(void* user_data, PingStatusCallback handler);
static void registerDNSStatusCb(void* userData, DNSStatusCallback handler);

//Callback functions
static void handlePingStatus(void* userData, ULONG event, void* payload);
static STATUS handleNWStatus(void* userData, ULONG event, void* payload);
static void handleGetHostByNameStatus(void* userData, ULONG event, void* payload);

//Event handler functions
static void handlePingStatushandler(void* payload);
static void handleDNSStatusHandler(void* payload);

static void setProvisionInfoData(unsigned int portNumOffset, string portBuf,
                                       PROVISION_INFORMATION* provInfo);

/*******************Scriptable object class**********************************/

EVO_INITIALIZE_NP_CLASS(EvoIPConfig, _npclass);

NPObject* EvoIPConfig::Allocate(NPP, NPClass*)
{
    WK_ENTRY_DBG();
    EvoIPConfig &obj = *new EvoIPConfig();
    WK_EXIT_DBG();
    return &obj;
}

EvoIPConfig::EvoIPConfig()
      : m_nameResolverCb(0)
      , m_errorNumber(0)
      , m_pingStatusCb(0)
      , m_networkStatusCb(0)
{
    WK_ENTRY_DBG();

    static bool s_identifiersInitialized = false;

    // Initialize the internal (opaque) format of the arrays of names for the
    // properties and methods of our scriptable object.
    if (!s_identifiersInitialized) {
        s_identifiersInitialized = true;
        NPN_GetLegacyStringIdentifiers(f_pluginPropertyIdentifierNames,
                    NUM_PROPERTY_IDENTIFIERS, f_pluginPropertyIdentifiers);
        NPN_GetLegacyStringIdentifiers(f_apluginMethodIdentifierNames,
                    NUM_METHOD_IDENTIFIERS, f_pluginMethodIdentifiers);
    }

    WK_EXIT_DBG();
}

EvoIPConfig::~EvoIPConfig()
{
    WK_ENTRY_DBG();

    //Unregister Callback
    if (m_pingStatusCb) {
        NPN_ReleaseLegacyObject(m_pingStatusCb);
        m_pingStatusCb = 0;
    }

    if (m_networkStatusCb) {
        NPN_ReleaseLegacyObject(m_networkStatusCb);
        m_networkStatusCb = 0;
    }

    if (m_nameResolverCb) {
        NPN_ReleaseLegacyObject(m_nameResolverCb);
        m_nameResolverCb = 0;
    }

    resetPingData();
    WKEVENT_RegisterNWStatusHandler(reinterpret_cast<void*>(getId()), NULL);
    registerPingStatusCb(reinterpret_cast<void*>(getId()), NULL);
    registerDNSStatusCb(reinterpret_cast<void*>(getId()), NULL);

    WK_EXIT_DBG();
}

bool EvoIPConfig::hasProperty(NPIdentifier name)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    WK_DBG(("NUM_PROPERTY_IDENTIFIERS : [%d]", NUM_PROPERTY_IDENTIFIERS));

    for (int idx = 0; idx < NUM_PROPERTY_IDENTIFIERS; idx++) {
        if (name == f_pluginPropertyIdentifiers[idx]) {
            retValue = true;
            break;
        }
    }

    if (retValue == false){
        WK_ERROR_DBG(("No Matching property"));
    }

    WK_EXIT_DBG();
    return retValue;
}

bool EvoIPConfig::getProperty(NPIdentifier name, NPVariant* result)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    if (name == f_pluginPropertyIdentifiers[PropID_SERVER_TYPE_SRM]) {
        WK_DBG(("PropID_SERVER_TYPE_SRM"));
        INT32_TO_NPVARIANT(SERVER_TYPE_SRM, *result);
        retValue = true;
    } else if(name == f_pluginPropertyIdentifiers[PropID_LINK_NOT_CONNECTED]) {
        WK_DBG(("PropID_LINK_NOT_CONNECTED"));
        INT32_TO_NPVARIANT(LINK_NOT_CONNECTED, *result);
        retValue = true;
    } else if(name == f_pluginPropertyIdentifiers[PropID_LINK_CONNECTED]) {
        WK_DBG(("PropID_LINK_CONNECTED"));
        INT32_TO_NPVARIANT(LINK_CONNECTED, *result);
        retValue = true;
    } else if(name == f_pluginPropertyIdentifiers[PropID_LINK_ERROR]) {
        WK_DBG(("PropID_LINK_ERROR"));
        INT32_TO_NPVARIANT(LINK_ERROR, *result);
        retValue = true;
    } else if(name == f_pluginPropertyIdentifiers[PropID_IP_UNKNOWN]) {
        WK_DBG(("PropID_IP_UNKNOWN"));
        INT32_TO_NPVARIANT(IP_UNKNOWN, *result);
        retValue = true;
    } else if(name == f_pluginPropertyIdentifiers[PropID_IP_ACQUIRING]) {
        WK_DBG(("PropID_IP_ACQUIRING"));
        INT32_TO_NPVARIANT(IP_ACQUIRING, *result);
        retValue = true;
    } else if(name == f_pluginPropertyIdentifiers[PropID_IP_SUCCESS]) {
        WK_DBG(("PropID_IP_SUCCESS"));
        INT32_TO_NPVARIANT(IP_SUCCESS, *result);
        retValue = true;
    } else if(name == f_pluginPropertyIdentifiers[PropID_IP_FAILED]) {
        WK_DBG(("PropID_IP_FAILED"));
        INT32_TO_NPVARIANT(IP_FAILED, *result);
        retValue = true;
    } else if(name == f_pluginPropertyIdentifiers[PropID_IP_ERROR]) {
        WK_DBG(("PropID_IP_ERROR"));
        INT32_TO_NPVARIANT(IP_ERROR, *result);
        retValue = true;
    } else {
        WK_ERROR_DBG(("No matching property"));
        retValue = false;
    }

    WK_EXIT_DBG();

    return retValue;
}

bool EvoIPConfig::hasMethod(NPIdentifier name)
{
    bool retValue = false;

    WK_ENTRY_DBG();
    WK_DBG(("NUM_METHOD_IDENTIFIERS : [%d] ",NUM_METHOD_IDENTIFIERS));
    for (int idx = 0; idx < NUM_METHOD_IDENTIFIERS; idx++) {
        if (name == f_pluginMethodIdentifiers[idx]) {
            retValue = true;
            break;
        }
    }
    if (retValue == false){
        WK_ERROR_DBG(("No Matching Method"));
    }
    WK_EXIT_DBG();
    return retValue;
}

bool EvoIPConfig::invoke(NPIdentifier name, const NPVariant* args, uint32_t argCount,
            NPVariant* result)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    if (name == f_pluginMethodIdentifiers[METHODID_GET_HOST_BY_NAME]) {
        retValue = getHostByName(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_SET_SERVER_ADDRESS]) {
        retValue = setServerAddress(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_PING_REMOTE_HOST]) {
        retValue = ping(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_GET_IP_STATUS]) {
        retValue = getIPStatus(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_GET_STB_IP_ADDRESS]) {
        retValue = getSTBIPAddress(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_GET_DNS_IP_ADDRESS]) {
        retValue = getDNSIPAddress(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_IS_DHCP_ENABLED]) {
        retValue = isDHCPEnabled(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_GET_NETWORK_STATUS]) {
        retValue = getNetworkStatus(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_REGISTER_PING_STATUS_HANDLER]) {
        retValue = registerPingStatusHandler(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_REGISTER_NW_STATUS_HANDLER]) {
        retValue = registerNetworkStatusHandler(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_REGISTER_NAME_RESOLVE_HANDLER]) {
        retValue = registerNameResolveHandler(args, argCount, result);
    } else {
        // Nothing to do
        WK_ERROR_DBG(("No Mathcing Method"));
    }

    WK_EXIT_DBG();
    return retValue;
}

bool EvoIPConfig::registerPingStatusHandler(const NPVariant* args,
    uint32_t argCount, NPVariant* result)
{
    bool retValue = true;

    WK_ENTRY_DBG();

    if (m_pingStatusCb != 0) {
        NPN_ReleaseLegacyObject(m_pingStatusCb);
        m_pingStatusCb = 0;
    }

    if (argCount == 1) {
        if (NPVARIANT_IS_OBJECT(*args)) {
            // Add the callback and retain the object
            m_pingStatusCb = NPVARIANT_TO_OBJECT(*args);
            NPN_RetainLegacyObject(m_pingStatusCb);
            registerPingStatusCb(reinterpret_cast<void*>(getId()),
                                        handlePingStatus);
            BOOLEAN_TO_NPVARIANT(true, *result);
            WK_DBG(("Callback Registered"));
        } else if (NPVARIANT_IS_NULL(*args)) {
            registerPingStatusCb(reinterpret_cast<void*>(getId()),
                                        NULL);
            BOOLEAN_TO_NPVARIANT(true, *result);
            WK_DBG(("Callback De-Registered"));
        } else {
            retValue = false;
            WK_ERROR_DBG(("Invalid Parameter Type"));
        }
    } else {
        retValue = false;
        WK_ERROR_DBG(("Invalid Argument Count - argCount[%d]", argCount));
    }

    WK_EXIT_DBG();
    return retValue;
}

bool EvoIPConfig::registerNetworkStatusHandler(const NPVariant* args,
    uint32_t argCount, NPVariant* result)
{
    bool retValue = true;

    WK_ENTRY_DBG();

    if (m_networkStatusCb != 0) {
        NPN_ReleaseLegacyObject(m_networkStatusCb);
        m_networkStatusCb = 0;
    }

    if (argCount == 1) {
        if (NPVARIANT_IS_OBJECT(*args)) {
            // Add the callback and retain the object
            m_networkStatusCb = NPVARIANT_TO_OBJECT(*args);
            NPN_RetainLegacyObject(m_networkStatusCb);
            BOOLEAN_TO_NPVARIANT(true, *result);
            WKEVENT_RegisterNWStatusHandler(reinterpret_cast<void*>(getId()),
                                            handleNWStatus);
            WK_DBG(("Callback Registered"));
        } else if (NPVARIANT_IS_NULL(*args)) {
            BOOLEAN_TO_NPVARIANT(true, *result);
            WKEVENT_RegisterNWStatusHandler(reinterpret_cast<void*>(getId()), NULL);
            WK_DBG(("Callback De-Registered"));
        } else {
            retValue = false;
            WK_ERROR_DBG(("Invalid Parameter Type"));
        }
    } else {
        retValue = false;
        WK_ERROR_DBG(("Invalid Argument Count - argCount[%d]", argCount));
    }

    WK_EXIT_DBG();
    return retValue;
}

bool EvoIPConfig::registerNameResolveHandler(const NPVariant* args,
    uint32_t argCount, NPVariant* result)
{
    bool retValue = true;

    WK_ENTRY_DBG();

    if (m_nameResolverCb != 0) {
        NPN_ReleaseLegacyObject(m_nameResolverCb);
        m_nameResolverCb = 0;
    }

    if (argCount == 1) {
        if (NPVARIANT_IS_OBJECT(*args)) {
            // Add the callback and retain the object
            m_nameResolverCb = NPVARIANT_TO_OBJECT(*args);
            NPN_RetainLegacyObject(m_nameResolverCb);
            registerDNSStatusCb(reinterpret_cast<void*>(getId()),
                                     handleGetHostByNameStatus);
            BOOLEAN_TO_NPVARIANT(true, *result);
            WK_DBG(("Callback Registered"));
        } else if (NPVARIANT_IS_NULL(*args)) {
            registerDNSStatusCb(reinterpret_cast<void*>(getId()), NULL);
            BOOLEAN_TO_NPVARIANT(true, *result);
            WK_DBG(("Callback De-Registered"));
        } else {
            retValue = false;
            WK_ERROR_DBG(("Invalid Parameter Type"));
        }
    } else {
        retValue = false;
        WK_ERROR_DBG(("Invalid Argument Count - argCount[%d]", argCount));
    }

    WK_EXIT_DBG();
    return retValue;
}

bool EvoIPConfig::getHostByName(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    if (argCount == 2 && NPVARIANT_IS_STRING(args[0])
        && NPVARIANT_IS_BOOLEAN(args[1])) {

        retValue = true;

        if (m_nameToResolve.empty()) {
            m_nameToResolve = stringFromNPVariant(args[0]);
            handleDNSStatusHandler(this);
            BOOLEAN_TO_NPVARIANT(true, *result);
        } else {
            WK_ERROR_DBG(("Resolving previous DNS query"));
        }
    } else {
        WK_ERROR_DBG(("Invalid Number of arguments"));
    }

    WK_EXIT_DBG();
    return retValue;
}

bool EvoIPConfig::setServerAddress(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    bool retValue = false;
    STATUS status = ERROR;
    PROVISION_INFORMATION  provInfo = {{0}};
    USHORT serverTypeSrm = 0;

    WK_ENTRY_DBG();

    if (argCount == 2 && (NPVARIANT_IS_DOUBLE(args[0]) && NPVARIANT_IS_STRING(args[1]))) {
        serverTypeSrm = static_cast<int>(args[0].value.doubleValue);

        retValue = true;

        if (SERVER_TYPE_SRM == serverTypeSrm) {
            string portBuf = stringFromNPVariant(args[1]);
            unsigned int portNumOffset = portBuf.find(":");

            provInfo.server_name_list_ex.oct_server_info_ex =
                static_cast<OCT_SERVER_INFORMATION_EX *>(NPN_MemAlloc(sizeof(OCT_SERVER_INFORMATION_EX)));

            if (provInfo.server_name_list_ex.oct_server_info_ex) {
                setProvisionInfoData(portNumOffset, portBuf, &provInfo);
                status = ENGAPIIPSetIPProvisionInfo(static_cast<PROV_INFO_TYPE>(SERVER_TYPE_SRM),
                                                    &provInfo);

                WK_DBG(("ENGAPIIPSetIPProvisionInfo status : [%d]", status));
                NPN_MemFree(provInfo.server_name_list_ex.oct_server_info_ex);
            } else {
                WK_ERROR_DBG(("Memory Allocation failed for [%d] size",
                             sizeof(OCT_SERVER_INFORMATION_EX)));
            }
        }

        if (status == OK) {
            INT32_TO_NPVARIANT(0, *result);
        } else {
            INT32_TO_NPVARIANT(1, *result);
        }
    } else {
        WK_ERROR_DBG(("Invalid parameters"));
        retValue = false;
    }

    WK_EXIT_DBG();
    return retValue;
}

static void setProvisionInfoData(unsigned int portNumOffset, string portBuf,
                                       PROVISION_INFORMATION* provInfo)
{

    if (portNumOffset != string::npos) {
        string servAddress = portBuf.substr(0, portNumOffset);
        // increment as offset holds location of ":"
        string portNum = portBuf.substr(portNumOffset+1);
        memset(provInfo->server_name_list_ex.oct_server_info_ex, 0,
               sizeof(OCT_SERVER_INFORMATION_EX));

        strcpy(reinterpret_cast<char *>(provInfo->server_name_list_ex.oct_server_info_ex->server),
                        const_cast<char *>(servAddress.c_str()));
        strcpy(reinterpret_cast<char *>(provInfo->server_name_list_ex.oct_server_info_ex->port),
                        const_cast<char *>(portNum.c_str()));
    } else {
        strcpy(reinterpret_cast<char *>(&(provInfo->server_name_list_ex.oct_server_info_ex->server[0])),
               const_cast<char *>(portBuf.c_str()));
        strcpy(reinterpret_cast<char *>(&(provInfo->server_name_list_ex.oct_server_info_ex->port[0])),
               static_cast<const char*>(DEFAULT_PORT_NO));
    }

    WK_DBG(("server address : %s", provInfo->server_name_list_ex.oct_server_info_ex->server));

    WK_DBG(("port : %s", provInfo->server_name_list_ex.oct_server_info_ex->port));

    strcpy(reinterpret_cast<char *>(&(provInfo->server_name_list_ex.oct_server_info_ex->protocol[0])),
        const_cast<char *>(RTSP_PROTOCOL));

    provInfo->server_name_list_ex.oct_server_info_ex->timeout = TIME_OUT_VALUE;
    provInfo->server_name_list_ex.oct_server_info_ex->retries = RETRIES_VALUE;
    provInfo->server_name_list_ex.size = NO_OF_ARG_IN_SET_SERVER_ADD - 1;
}

// Call back Recieved from M/W for ping request
static void Ping_Data(PING_HANDLE handle, ULONG roundTripTime, PING_STATUS pingStatus,
                PING_ERROR_CODE errorCode)
{

    ITV_PING_PAYLOAD* payload = new ITV_PING_PAYLOAD();

    if (payload) {
        payload->handle = handle;
        payload->round_trip_time = roundTripTime;  /* in milli seconds */
        payload->ping_status = pingStatus;
        payload->error_code = errorCode;
        handlePingStatushandler(payload);
    } else {
        WK_ERROR_DBG(("Memory Allocation failed"));
    }
}

bool EvoIPConfig::ping(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    bool retValue = false;
    PING_HANDLE pingHandle = 0;
    string urlAddr;
    int count = 0;
    int timeOut = 0;
    int maxRetries = 0;
    STATUS status = ERROR;

    WK_ENTRY_DBG();

    if ((argCount == 3) && (NPVARIANT_IS_STRING(args[0])
        && NPVARIANT_IS_DOUBLE(args[1]) && NPVARIANT_IS_DOUBLE(args[2]))) {

        retValue = true;

        urlAddr = stringFromNPVariant(args[0]);
        maxRetries = static_cast<int>(NPVARIANT_TO_DOUBLE(args[1]));
        timeOut = static_cast<int>(NPVARIANT_TO_DOUBLE(args[2]));

        for (count = 0; count < MAX_NO_HANDLES; count++) {

            if (f_pingData[count].handle == 0) {
                status = ENGAPIIPPingRemoteHost(reinterpret_cast<const BYTE*>(urlAddr.c_str()),
                                timeOut, maxRetries, Ping_Data, &pingHandle);

                WK_DBG(("ENGAPIIPPingRemoteHost status : [%d]", status));
                if (status == OK) {
                    f_pingData[count].handle = pingHandle;
                    f_pingData[count].ping_status = PING_STATUS_NOT_OK;
                    f_pingData[count].error_code = PING_ERROR_NONE;
                    INT32_TO_NPVARIANT(pingHandle, *result);
                    break;
                } else {
                    INT32_TO_NPVARIANT(0, *result);
                    break;
                }
            }
        }

        if (count == MAX_NO_HANDLES) {
            WK_DBG(("MAX_NO_HANDLES Reached"));
            INT32_TO_NPVARIANT(0, *result);
        }
    } else {
        WK_ERROR_DBG(("Invalid arguments"));
    }

    return retValue;
}

bool EvoIPConfig::getIPStatus(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
    bool retValue = true;
    DIAGNOSTIC_PARAMETER ipStatusInfo = {{0}};

    WK_ENTRY_DBG();

    status = ENGAPIIPGetIPDiagnostics(STB_IP_CONNECTION_STATUS, &ipStatusInfo);

    WK_DBG(("ENGAPIIPGetIPDiagnostics status : [%d]", status));

    if (status == OK) {

        switch(ipStatusInfo.ip_status) {
        case IP_STATUS_UNKNOWN:
            INT32_TO_NPVARIANT(IP_UNKNOWN, *result);
            break;
        case IP_STATUS_ACQUIRING:
            INT32_TO_NPVARIANT(IP_ACQUIRING, *result);
            break;
        case IP_STATUS_SUCCESS:
            INT32_TO_NPVARIANT(IP_SUCCESS, *result);
            break;
        case IP_STATUS_FAILED :
            INT32_TO_NPVARIANT(IP_FAILED, *result);
            break;
        default:
            INT32_TO_NPVARIANT(IP_ERROR, *result);
            break;
        }
    } else {
        INT32_TO_NPVARIANT(IP_ERROR, *result);
    }

    WK_DBG(("ip_status = [%d]", status, ipStatusInfo.ip_status));

    WK_EXIT_DBG();

    return retValue;
}

bool EvoIPConfig::getSTBIPAddress(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
    bool retValue = true;
    DIAGNOSTIC_PARAMETER ipStatusInfo = {{0}};
    string stbIP;
    in_addr ipAddress;
    bool isConverted = false;
    int ipAddressLength = 0;

    WK_ENTRY_DBG();

    status = ENGAPIIPGetIPDiagnostics(STB_NI_IP_ADDRESS, &ipStatusInfo);

    WK_DBG(("ENGAPIIPGetIPDiagnostics status : [%d]", status));

    if (status == OK) {
        if (ipStatusInfo.ip_address.type == IPV6_ADDRESS_TYPE) {
            ipAddressLength = strlen(reinterpret_cast<const char*>(ipStatusInfo.ip_address.address.IPv6_Address));
            isConverted = ConvertStringNToNPVariant(reinterpret_cast<char*>(ipStatusInfo.ip_address.address.IPv6_Address),
                            ipAddressLength, result);
            if (!isConverted) {
                WK_ERROR_DBG(("Conversion failed"));
            }
        } else if(ipStatusInfo.ip_address.type == IPV4_ADDRESS_TYPE) {
            ipAddress.s_addr = ipStatusInfo.ip_address.address.IPv4_Address;
            stbIP.append(const_cast<char *>(inet_ntoa(ipAddress)));
            ipAddressLength = stbIP.length();
            isConverted = ConvertStringNToNPVariant(const_cast<char *>(stbIP.c_str()),
                            ipAddressLength, result);
            if (!isConverted) {
                WK_ERROR_DBG(("Conversion failed"));
            }
        } else {
            ConvertStringNToNPVariant(const_cast<char *>(""), 1, result);
        }
    } else {
        ConvertStringNToNPVariant(const_cast<char *>(""), 1, result);
    }

    WK_EXIT_DBG();

    return retValue;
}

bool EvoIPConfig::getDNSIPAddress(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
    bool retValue = true;
    DIAGNOSTIC_PARAMETER ipStatusInfo = {{0}};
    string dnsIP;
    bool isValidDNS = false;
    struct in_addr dnsIPAddress;
    int dnsIPLength = 0;
    bool isConverted = false;

    WK_ENTRY_DBG();

    ipStatusInfo.dns_addr_count = 0;

    status = ENGAPIIPGetIPDiagnostics(STB_NI_DNS_SERVER_ADDR_COUNT, &ipStatusInfo);

    WK_DBG(("ENGAPIIPGetIPDiagnostics status : [%d]", status));

    if (status == OK) {
        int address_count = ipStatusInfo.dns_addr_count;

        for (int address_index = 0; address_index< address_count; address_index++) {
            ipStatusInfo.ipTable.instance = address_index;

            status = ENGAPIIPGetIPDiagnostics(STB_NI_DNS_SERVER_TABLE, &ipStatusInfo);

            WK_DBG(("ENGAPIIPGetIPDiagnostics status : [%d]", status));

            if (status == OK) {
                if (isValidDNS) {
                    dnsIP.append(const_cast<char *>(","));
                }
                isValidDNS = true;
                dnsIPAddress.s_addr = ipStatusInfo.ipTable.ip_address.address.IPv4_Address;
                dnsIP.append(const_cast<char*>(inet_ntoa(dnsIPAddress)));
            }
        }

        if (isValidDNS) {
            dnsIPLength = dnsIP.length();
            isConverted = ConvertStringNToNPVariant(const_cast<char *>(dnsIP.c_str()),
                            dnsIPLength, result);
            if (!isConverted) {
                WK_ERROR_DBG(("Conversion failed"));
            }
        }
    }

    if (!isValidDNS) {
        isConverted = ConvertStringNToNPVariant(const_cast<char *>(""), 1, result);
        if (!isConverted) {
            WK_ERROR_DBG(("Conversion failed"));
        }
    }

    WK_EXIT_DBG();

    return retValue;
}

bool EvoIPConfig::isDHCPEnabled(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    bool retValue = true;
    STATUS status = ERROR;
    PERSISTENT_IPCONFIG_CONTROL ipCfgCtrl =   {0};

    WK_ENTRY_DBG();

    status = ENGAPIStorageGetIPConfigControl(&ipCfgCtrl);

    WK_DBG(("ENGAPIStorageGetIPConfigControl status : [%d]", status));

    if (status == OK) {

        if (ipCfgCtrl.source == IP_SOURCE_DHCP) {
            BOOLEAN_TO_NPVARIANT(true, *result);
        } else {
            BOOLEAN_TO_NPVARIANT(false, *result);
        }
    } else {
        VOID_TO_NPVARIANT(*result);
    }

    WK_EXIT_DBG();

    return retValue;
}

bool EvoIPConfig::getNetworkStatus(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
    bool retValue = true;
    COMM_LINK_STATE linkState  = COMM_LINK_ERROR;
    COMM_LINK_IF_TYPE commLinkType = COMM_LINK_IF_ETHERNET;

    WK_ENTRY_DBG();

    status = ENGAPIOfsGetCommLinkState(commLinkType, 0, &linkState);

    WK_DBG(("ENGAPIOfsGetCommLinkState status : [%d]", status));

    if (status == OK) {
        switch (linkState) {
        case COMM_LINK_NOT_CONNECTED:
            INT32_TO_NPVARIANT(LINK_NOT_CONNECTED, *result);
            break;

        case COMM_LINK_CONNECTED:
            INT32_TO_NPVARIANT(LINK_CONNECTED, *result);
            break;

        case COMM_LINK_ERROR:
            INT32_TO_NPVARIANT(LINK_ERROR, *result);
            break;

        default:
            INT32_TO_NPVARIANT(LINK_ERROR, *result);
            break;
        }
    } else {
        INT32_TO_NPVARIANT(LINK_ERROR, *result);
    }

    WK_EXIT_DBG();

    return retValue;
}

void EvoIPConfig::resetPingData()
{
    for(int count = 0; count < MAX_NO_HANDLES; count++) {
        f_pingData[count].handle = 0;
        f_pingData[count].ping_status = static_cast<PING_STATUS>(0);
        f_pingData[count].error_code = static_cast<PING_ERROR_CODE>(0);
        f_pingData[count].round_trip_time = 0;
    }
}

void EvoIPConfig::event(NPN_CALLBACK_PAYLOAD* payload)
{
    bool resultStatus = false;
    NPVariant result;

    WK_ENTRY_DBG();

    if (payload) {
        WK_DBG(("Recieved event : [%#x]", payload->event));

        switch (payload->event) {
        case AP_EV_ITV_PING_STATUS: {
            NPVariant callbackValue[2];

            for (int count = 0; count < MAX_NO_HANDLES; count++) {

                if (f_pingData[count].handle == payload->data.ping_data.handle) {
                    f_pingData[count].ping_status = payload->data.ping_data.ping_status;
                    f_pingData[count].error_code = payload->data.ping_data.error_code;
                    f_pingData[count].round_trip_time = payload->data.ping_data.round_trip_time;

                    INT32_TO_NPVARIANT(payload->data.ping_data.handle, callbackValue[0]);
                    INT32_TO_NPVARIANT(payload->data.ping_data.ping_status, callbackValue[1]);
                    if (m_pingStatusCb) {
                        resultStatus = NPN_InvokeDefault(EvoLegacyPluginInstance::s_npp,
                                        m_pingStatusCb, callbackValue, 2, &result);
                        NPN_ReleaseVariantValue(&result);
                        f_pingData[count].handle = 0;
                    }
                    break;
                }
            }
            break;
        }
        case EV_OFS_COMM_LINK_STATUS: {
                NPVariant callback;
                int linkState = payload->data.nw_status.conx_state;
                INT32_TO_NPVARIANT(linkState, callback);
                if (m_networkStatusCb) {
                    resultStatus = NPN_InvokeDefault(EvoLegacyPluginInstance::s_npp,
                                        m_networkStatusCb, &callback, 1, &result);
                    NPN_ReleaseVariantValue(&result);
                }
            break;
        }
        case GET_HOST_BY_NAME_EVENT : {
                NPVariant dnsCallback[2];
                VOID_TO_NPVARIANT(dnsCallback[1]);

                string* ipAddress = payload->data.dns_data.resolvedAddr;
                if (ipAddress) {
                    int dnsReslvStatus = payload->data.dns_data.dnsReslvStatus;

                    if (m_nameResolverCb) {
                        INT32_TO_NPVARIANT(dnsReslvStatus, dnsCallback[0]);
                        ConvertStringNToNPVariant(const_cast<char *>(ipAddress->c_str()),
                                                 ipAddress->length(), &dnsCallback[1]);
                        NPN_InvokeDefault(EvoLegacyPluginInstance::s_npp,
                                        m_nameResolverCb, dnsCallback, 2, &result);
                        NPN_ReleaseVariantValue(&result);
                        NPN_ReleaseVariantValue(&dnsCallback[1]);
                    }
                    delete ipAddress;
                }
            break;
        }
        default :
            break;
        }
        delete payload;
    }

    WK_EXIT_DBG();
}

static void registerPingStatusCb(void* user_data, PingStatusCallback handler)
{
    GLOBAL_MODULE_LOCK;
    f_npapiPing.user_data = user_data;
    f_npapiPing.handler = handler;
    GLOBAL_MODULE_UNLOCK;
}

static void registerDNSStatusCb(void* user_data, DNSStatusCallback handler)
{
    GLOBAL_MODULE_LOCK;
    f_npapiDNSResolve.user_data = user_data;
    f_npapiDNSResolve.handler = handler;
    GLOBAL_MODULE_UNLOCK;
}

static void handlePingStatushandler(void* payload)
{
    GLOBAL_MODULE_LOCK;

    if (f_npapiPing.handler != NULL) {
        f_npapiPing.handler(f_npapiPing.user_data, AP_EV_ITV_PING_STATUS, payload);
    }

    GLOBAL_MODULE_UNLOCK;
}

static void handleDNSStatusHandler(void* payload)
{
    GLOBAL_MODULE_LOCK;

    if (f_npapiDNSResolve.handler != NULL) {
        f_npapiDNSResolve.handler(f_npapiDNSResolve.user_data,
                                   GET_HOST_BY_NAME_EVENT, payload);
    }

    GLOBAL_MODULE_UNLOCK;
}

static void handleGetHostByNameReq(void* userData, DNS_RESOLVER_DATA* dnsData)
{
    char* buffer = NULL;
    int bufferLength = 1024;
    hostent hostbuf, *result;
    int h_errno;
    string ipAddress;

    WK_ENTRY_DBG();

    EvoIPConfig* ipCfgObj = reinterpret_cast<EvoIPConfig *>(userData);

    if (!(ipCfgObj->m_nameToResolve.empty()) && (ipCfgObj->m_nameResolverCb)) {

        WK_DBG(("m_nameToResolve[%s]", ipCfgObj->m_nameToResolve.c_str()));

        buffer = reinterpret_cast<char*>(NPN_MemAlloc(bufferLength));

        if (buffer) {
            if ((gethostbyname_r(ipCfgObj->m_nameToResolve.c_str(), &hostbuf,
                      buffer, bufferLength, &result, &h_errno) ) != ERANGE) {
                if (!result) {
                    ipCfgObj->m_errorNumber = h_errno;
                    ipAddress.append(string(hstrerror(h_errno)));
                    WK_ERROR_DBG(("Unable to resolve Host name : [%s]", ipAddress.c_str()));
                } else {
                    char** addrList = result->h_addr_list;
                    char addressBuffer[1024];
                    bool isMultipleIP = false;

                    while(*addrList) {
                        snprintf(addressBuffer, 1024, "%u.%u.%u.%u",
                                 static_cast<unsigned int>(
                                        static_cast<unsigned char>((*addrList)[0])),
                                 static_cast<unsigned int>(
                                        static_cast<unsigned char>((*addrList)[1])),
                                 static_cast<unsigned int>(
                                        static_cast<unsigned char>((*addrList)[2])),
                                 static_cast<unsigned int>(
                                        static_cast<unsigned char>((*addrList)[3])));
                        if (isMultipleIP) {
                            ipAddress.append(const_cast<char *>(", "));
                        }
                        isMultipleIP = true;
                        ipAddress.append(string(addressBuffer));
                        ++addrList;
                    }
                }
            } else {
                ipCfgObj->m_errorNumber = h_errno;
                ipAddress.append(string(hstrerror(h_errno)));
                WK_ERROR_DBG(("gethostbyname_r failed The supplied buffer isn't"
                             "large enough to store the result"));
            }

            int hostByNameStatus = ipCfgObj->m_errorNumber;
            if (ipCfgObj->m_errorNumber == 0)
                hostByNameStatus = SUCCESS;
            else if (ipCfgObj->m_errorNumber == HOST_NOT_FOUND)
                hostByNameStatus = NOT_REACHABLE;
            else if (ipCfgObj->m_errorNumber == NO_RECOVERY)
                hostByNameStatus = TIMED_OUT;

            dnsData->resolvedAddr = new string(ipAddress);
            dnsData->dnsReslvStatus = hostByNameStatus;
            NPN_MemFree(buffer);

        } else {
            WK_ERROR_DBG(("Memory Allocation failed for [%d]", bufferLength));
        }
    } else {
        WK_ERROR_DBG(("Callback is not registered"));
    }
}

static void handlePingStatus(void* userData, ULONG event, void* payload)
{
    NPN_CALLBACK_PAYLOAD* npn_payload = NULL;
    ITV_PING_PAYLOAD* ping_data = reinterpret_cast<ITV_PING_PAYLOAD*>(payload);

    if (ping_data) {
        npn_payload = new NPN_CALLBACK_PAYLOAD();
        if (npn_payload) {
            npn_payload->id = reinterpret_cast<unsigned int>(userData);
            npn_payload->event = event;
            npn_payload->data.ping_data = *ping_data;

            EvoNPObjBase::PluginThreadAsyncCall(npn_payload);
            delete ping_data;
        } else {
            WK_ERROR_DBG(("Memory Allocation failed"));
        }
    } else {
        WK_ERROR_DBG(("payload is NULL"));
    }
}

static void handleGetHostByNameStatus(void* userData, ULONG event, void* payload)
{
    NPN_CALLBACK_PAYLOAD* npn_payload = NULL;
    DNS_RESOLVER_DATA *dns_data = new DNS_RESOLVER_DATA();

    if (dns_data) {
        handleGetHostByNameReq(payload, dns_data);
        npn_payload = new NPN_CALLBACK_PAYLOAD();

        if (npn_payload) {
            npn_payload->id = reinterpret_cast<unsigned int>(userData);
            npn_payload->event = event;
            npn_payload->data.dns_data = *dns_data;

            EvoNPObjBase::PluginThreadAsyncCall(npn_payload);
            delete dns_data;
        } else {
            WK_ERROR_DBG(("Memory Allocation failed"));
        }
    } else {
        WK_ERROR_DBG(("Memory Allocation failed"));
    }
}

static STATUS handleNWStatus(void* userData, ULONG event, void* payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    NPN_CALLBACK_PAYLOAD* npn_payload = NULL;
    PL_OFS_COMM_LINK_STATUS* nw_status = (PL_OFS_COMM_LINK_STATUS*)payload;

    if (nw_status) {
        npn_payload = new NPN_CALLBACK_PAYLOAD();
        if (npn_payload) {
            npn_payload->id = reinterpret_cast<unsigned int>(userData);
            npn_payload->event = event;
            npn_payload->data.nw_status = *nw_status;

            EvoNPObjBase::PluginThreadAsyncCall(npn_payload);
            status = OK;
        } else {
            WK_ERROR_DBG(("Memory Allocation failed"));
        }
    } else {
        WK_ERROR_DBG(("payload is NULL"));
    }

    return status;
}

