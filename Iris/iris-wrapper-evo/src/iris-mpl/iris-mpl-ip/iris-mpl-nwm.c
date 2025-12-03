/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  dai-sdk
*  Task/Module Name    :  dai-mpl-nwm
*  File Name           :  dai-mpl-nwm-evo.c
*  Author              :
*  Originated          :
*  Description         :  dai-mpl-nwm Network Monitor MPL layer Evolution implementation.
*
******************************************************************************/

/* standard C library includes */
#include <sys/time.h>   /* For 'struct timeval' used in 'ucos.h' */
#include <string.h>

/* Evolution includes*/
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apiofs.h"
#include "apicagen.h"
#include "apicaprv.h"

#ifdef MHC_HTTP_CLIENT_ENABLED
/* HTTP includes*/
#include "http_api.h"
#include "http_api_async.h"
#endif /*MHC_HTTP_CLIENT_ENABLED*/

/* NW Utils includes*/
#include "enqutils.h"
#include "netutils.h"
#include "ip_util.h"
#include "ipevent.h"
#include "network_dev.h"

/* DAI Includes */
#include "iris-mpl-nwm.h"
#include "iris-mpl-nwm-impl.h"
#include "iris-impl-util-log.h"
#include "iris-impl-common.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

/*TODO: Safec library is not enabled in most of the projects in evo. The builds might fail if we use
safec functions for the projects which doesn't have safec library.
It needs be discussed and finalised whether to use dai-sdk safec or evo mw safec in evo-mpl layers.
Till then, we will use the standard C library functions to avoid the build failures in evo-mpl layer*/
#define IRIS_MPL_NWM_MEMSET   memset

/*! \brief Netowrk update listener user tag to identify the client*/
#define IRIS_MPL_NWM_NW_UPDATE_CB_TAG                        (365362)

/*! \brief Macro to Set the current Connection status*/
#define IRIS_MPL_NWM_SET_CONN_STATUS(v)                      (f_iris_mpl_nwm_conn_status = v)

/*! \brief Macro to Get the current Connection status*/
#define IRIS_MPL_NWM_GET_CONN_STATUS()                       (f_iris_mpl_nwm_conn_status)

/*! \brief Macro to Get the current Connection status string*/
#define IRIS_MPL_NWM_GET_CONN_STR(conn_status)               ((conn_status == IRIS_MPL_NWM_NW_STATUS_CONNECTING) ? "CONNECTING" :\
                                                             (conn_status == IRIS_MPL_NWM_NW_STATUS_CONNECTED) ? "CONNECTED" :\
                                                             (conn_status == IRIS_MPL_NWM_NW_STATUS_DISCONNECTED) ? "DISCONNECTED" :\
                                                             "UNKNOWN")

/*! \brief NWM clients data*/
typedef struct IRIS_MPL_NWM_CLIENTS_DATA_
{
    uint32_t client_id;
    IRIS_MPL_NWM_USER_TAG user_tag;
    IRIS_MPL_NWM_ConnStatusListenerCb conn_callback;
    IRIS_MPL_NWM_CLIENT_H client_handle;
}IRIS_MPL_NWM_CLIENTS_DATA;

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */

/*@brief reference count to avoid multiple Init and Term from Clients*/
static uint32_t f_iris_mpl_nwm_init_ref_count = 0U;

/*@brief Array of clients structure to store nwm clients data*/
static IRIS_MPL_NWM_CLIENTS_DATA f_iris_mpl_nwm_clients[IRIS_MPL_NWM_MAX_NUM_CLIENTS];

/*@brief num of registered clients count*/
static uint32_t f_iris_mpl_nwm_num_of_clients = 0U;

/*@brief state variable to store current status of network connection*/
static IRIS_MPL_NWM_NW_STATUS f_iris_mpl_nwm_conn_status = IRIS_MPL_NWM_NW_STATUS_UNKNOWN;

/*@brief state variable to store current interface type of network connection*/
static IRIS_MPL_NWM_INTERFACE_TYPE f_iris_mpl_nwm_interface_type = IRIS_MPL_NWM_IF_TYPE_LAST_ENTRY;

/*@brief state variable to store netutils client handle*/
static ULONG f_iris_mpl_nwm_client_handle = IRIS_MPL_NWM_ILLEGAL_HANDLE;

/*@brief IRIS MPL http diag id for logs*/
IRIS_IMPL_LOG_uiSegmentId_t g_IRIS_MPL_NWM_logging_id;

#define IRIS_MPL_NWM_SEGMENT_NAME                     "MPL_NWM"

/*@brief IRIS MPL SysInfo diag id for logs*/
#define IRIS_IMPL_LOG_ACTIVE_SEGID  g_IRIS_MPL_NWM_logging_id

/* ========================================================================= */
/*                       EXTERNAL FUNCTIONS PROTOTYPES                       */
/* ========================================================================= */
extern STATUS GetEthernetMacAddress(UBYTE *ethernet_mac_address);
extern BOOLEAN IsIpAddressAcquired(void);
#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
extern NW_DEV_TYPE GetNWDevTypeFromInterfaceName(void);
#endif /* ENABLE_MULTI_IF_COEXISTENCE_SUPPORT */

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */

/* ========================================================================= */
/*                       LOCAL FUNCTIONS DEFINITIONS                         */
/* ========================================================================= */

/*****************************************************************************
 *  Function Name : iris_mpl_nwm_ClientSetToDefault
 ****************************************************************************/
 /*!
 *  \brief          Set the client attributes to default values
 *
 *  \return         void.
 *
 *****************************************************************************/
static void iris_mpl_nwm_ClientSetToDefault(void)
{
    uint16_t c_idx = 0U;

    if(f_iris_mpl_nwm_clients != NULL)
    {
        /*Initialize all clients attributes to default values*/
        for(c_idx=0; c_idx < IRIS_MPL_NWM_MAX_NUM_CLIENTS; c_idx++)
        {
            f_iris_mpl_nwm_clients[c_idx].client_id = IRIS_MPL_NWM_ILLEGAL_HANDLE;
            f_iris_mpl_nwm_clients[c_idx].user_tag = 0U;
            f_iris_mpl_nwm_clients[c_idx].conn_callback = NULL;
            f_iris_mpl_nwm_clients[c_idx].client_handle = IRIS_MPL_NWM_ILLEGAL_HANDLE;
        }

        f_iris_mpl_nwm_num_of_clients = 0U;
    }
}

/*****************************************************************************
 *  Function Name : iris_mpl_nwm_ConvertNUInterfaceType
 ****************************************************************************/
 /*!
 *  \brief          Convert network device type to interface type
 *
 *  \return         void
 *
 *****************************************************************************/
static NU_INTERFACE_TYPE iris_mpl_nwm_ConvertNUInterfaceType(NW_DEV_TYPE device_type)
{
    NU_INTERFACE_TYPE nu_int_type;

    switch(device_type)
    {
        case ETHERNET_DEV:
            nu_int_type = NU_IF_TYPE_ETHERNET_0;
            break;

        case WIFI_DEV:
            nu_int_type = NU_IF_TYPE_WLAN_0;
            break;

        case USB_DEV:
            nu_int_type = NU_IF_TYPE_USB;
            break;

        default:
            nu_int_type = NU_IF_TYPE_LAST_ENTRY;
            break;
    }

    return nu_int_type;
}

/*****************************************************************************
 *  Function Name : iris_mpl_nwm_ConvertInterfaceType
 ****************************************************************************/
 /*!
 *  \brief          Convert Interface type from Core type to dai type
 *
 *  \return         any one of IRIS_MPL_NWM_INTERFACE_TYPE types.
 *
 *****************************************************************************/
static IRIS_MPL_NWM_INTERFACE_TYPE iris_mpl_nwm_ConvertInterfaceType(NU_INTERFACE_TYPE interface_type)
{
    IRIS_MPL_NWM_INTERFACE_TYPE iris_if_type;

    switch(interface_type)
    {
        case NU_IF_TYPE_UART:
            iris_if_type = IRIS_MPL_NWM_IF_TYPE_UART;
            break;

        case NU_IF_TYPE_ETHERNET_0:
            iris_if_type = IRIS_MPL_NWM_IF_TYPE_ETHERNET_0;
            break;

        case NU_IF_TYPE_ETHERNET_1:
            iris_if_type = IRIS_MPL_NWM_IF_TYPE_ETHERNET_1;
            break;

        case NU_IF_TYPE_ETHERNET_2:
            iris_if_type = IRIS_MPL_NWM_IF_TYPE_ETHERNET_2;
            break;

        case NU_IF_TYPE_ETHERNET_3:
            iris_if_type = IRIS_MPL_NWM_IF_TYPE_ETHERNET_3;
            break;

        case NU_IF_TYPE_WLAN_0:
            iris_if_type = IRIS_MPL_NWM_IF_TYPE_WLAN_0;
            break;

        case NU_IF_TYPE_USB:
            iris_if_type = IRIS_MPL_NWM_IF_TYPE_USB;
            break;

        case NU_IF_TYPE_IPSTN:
            iris_if_type = IRIS_MPL_NWM_IF_TYPE_IPSTN;
            break;

        case NU_IF_TYPE_EPSTN:
            iris_if_type = IRIS_MPL_NWM_IF_TYPE_EPSTN;
            break;

        case NU_IF_TYPE_USB_CDC_ACM:
            iris_if_type = IRIS_MPL_NWM_IF_TYPE_USB_CDC_ACM;
            break;

        default:
            iris_if_type = IRIS_MPL_NWM_IF_TYPE_LAST_ENTRY;
            break;
    }

    return iris_if_type;
}

/*****************************************************************************
 *  Function Name : iris_mpl_nwm_ConvertDevType
 ****************************************************************************/
 /*!
 *  \brief          Convert network device type from Core type to dai type
 *
 *  \return         any one of IRIS_MPL_NWM_DEV_TYPE types.
 *
 *****************************************************************************/
static IRIS_MPL_NWM_DEV_TYPE iris_mpl_nwm_ConvertDevType(NW_DEV_TYPE nw_dev_type)
{
    IRIS_MPL_NWM_DEV_TYPE iris_nw_dev_type;

    switch(nw_dev_type)
    {
        case ETHERNET_DEV:
            iris_nw_dev_type = IRIS_MPL_NWM_DEV_TYPE_ETHERNET;
            break;

        case WIFI_DEV:
            iris_nw_dev_type = IRIS_MPL_NWM_DEV_TYPE_WIFI;
            break;

        case USB_DEV:
            iris_nw_dev_type = IRIS_MPL_NWM_DEV_TYPE_USB;
            break;

        case MOCA_DEV:
            iris_nw_dev_type = IRIS_MPL_NWM_DEV_TYPE_MOCA;
            break;

        case BRIDGE_DEV:
            iris_nw_dev_type = IRIS_MPL_NWM_DEV_TYPE_BRIDGE;
            break;

        default:
            iris_nw_dev_type = IRIS_MPL_NWM_DEV_TYPE_LAST;
            break;
    }

    return iris_nw_dev_type;
}

/*****************************************************************************
 *  Function Name : iris_mpl_nwm_ConvertNetworkStatus
 ****************************************************************************/
 /*!
 *  \brief          Convert network device type from Core type to dai type
 *
 *  \return         void
 *
 *****************************************************************************/
static void iris_mpl_nwm_ConvertNetworkStatus(NU_IP_STATUS ip_status,
                                             IRIS_MPL_NWM_IP_STATUS *iris_nw_status,
                                             char** nw_status_str)
{
    switch(ip_status)
    {
        case NU_IP_EV_IPADDR_OK:
            *iris_nw_status = IRIS_MPL_NWM_IP_STATUS_IPADDR_OK;
            *nw_status_str = "IPADDR-OK";
            break;

        case NU_IP_EV_CARRIER_DETECTED:
            *iris_nw_status = IRIS_MPL_NWM_IP_STATUS_CARRIER_DETECTED;
            *nw_status_str = "CARRIER-DETECTED";
            break;

        case NU_IP_EV_IPADDR_ACQUISITION_IN_PROGRESS:
            *iris_nw_status = IRIS_MPL_NWM_IP_STATUS_IPADDR_ACQUISITION_IN_PROGRESS;
            *nw_status_str = "IPADDR-ACQ-IN-PROGRESS";
            break;

        case NU_IP_EV_IPADDR_ACQUIRED:
            *iris_nw_status = IRIS_MPL_NWM_IP_STATUS_IPADDR_ACQUIRED;
            *nw_status_str = "IPADDR-ACQUIRED";
            break;

        case NU_IP_EV_IPADDR_RENEWED:
            *iris_nw_status = IRIS_MPL_NWM_IP_STATUS_IPADDR_RENEWED;
            *nw_status_str = "IPADDR-RENEWED";
            break;

        case NU_IP_EV_IPADDR_NEW_IP:
            *iris_nw_status = IRIS_MPL_NWM_IP_STATUS_IPADDR_NEW_IP;
            *nw_status_str = "IPADDR-NEW-IP";
            break;

        case NU_IP_EV_IPADDR_NEW_STATIC_IP:
            *iris_nw_status = IRIS_MPL_NWM_IP_STATUS_IPADDR_NEW_STATIC_IP;
            *nw_status_str = "IPADDR-NEW-STATIC-IP";
            break;

        case NU_IP_EV_CARRIER_LOST:
            *iris_nw_status = IRIS_MPL_NWM_IP_STATUS_CARRIER_LOST;
            *nw_status_str = "CARRIER-LOST";
            break;

        case NU_IP_EV_IPADDR_ACQ_TIMEOUT:
            *iris_nw_status = IRIS_MPL_NWM_IP_STATUS_IPADDR_ACQ_TIMEOUT;
            *nw_status_str = "IPADDR-ACQ-TIMEOUT";
            break;

        case NU_IP_EV_IPADDR_NO_DNS:
            *iris_nw_status = IRIS_MPL_NWM_IP_STATUS_IPADDR_NO_DNS;
            *nw_status_str = "IPADDR-NO-DNS";
            break;

        case NU_IP_EV_IPADDR_NO_GATEWAY:
            *iris_nw_status = IRIS_MPL_NWM_IP_STATUS_IPADDR_NO_GATEWAY;
            *nw_status_str = "IPADDR-NO-GATEWAY";
            break;

        case NU_IP_EV_NO_LOCAL_ID:
            *iris_nw_status = IRIS_MPL_NWM_IP_STATUS_NO_LOCAL_ID;
            *nw_status_str = "NO-LOCAL-ID";
            break;

        case NU_IP_EV_NO_OIG:
            *iris_nw_status = IRIS_MPL_NWM_IP_STATUS_NO_OIG;
            *nw_status_str = "NO-OIG";
            break;

        case NU_IP_STATUS_ERROR:
            *iris_nw_status = IRIS_MPL_NWM_IP_STATUS_ERROR;
            *nw_status_str = "IP-STATUS-ERROR";
            break;

        case NU_IP_EV_SUB_CARRIER_DETECTED:
            *iris_nw_status = IRIS_MPL_NWM_IP_STATUS_SUB_CARRIER_DETECTED;
            *nw_status_str = "SUB-CARRIER-DETECTED";
            break;

        case NU_IP_EV_SUB_CARRIER_LOST:
            *iris_nw_status = IRIS_MPL_NWM_IP_STATUS_SUB_CARRIER_LOST;
            *nw_status_str = "SUB-CARRIER-LOST";
            break;

        default:
            *iris_nw_status = IRIS_MPL_NWM_IP_STATUS_UNKNOWN;
            *nw_status_str = "UNKNOWN";
            break;
    }
}

/*****************************************************************************
 *  Function Name : iris_mpl_nwm_GetNWDeviceInfo
 ****************************************************************************/
 /*!
 *  \brief          Get the active NW Device Info such as device type, interface type and ip status
 *
 *  \return         IRIS_IMPL_STATUS_OK on success.
 *  \return         IRIS_IMPL_STATUS_FAILED on failure
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS iris_mpl_nwm_GetNWDeviceInfo(NW_DEV_TYPE *device_type,
                                                      NU_INTERFACE_TYPE *interface_type,
                                                      NU_IP_STATUS *ip_status)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    STATUS evo_status = OK;

    IRIS_LOG_FN_ENTRY("iris_mpl_nwm_GetNWDeviceInfo");

    /*If multi interface is not enabled - Get Active NW Device Type by interface name
    If multi interface is enabled and dynamic return path is enabled - Get device type from network util
    If multi interface is enabled and dynamic return path is not enabled - by default set device type to Ethernet dev*/
#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    *device_type = GetNWDevTypeFromInterfaceName();
#elif defined(ENABLE_DYNAMIC_RETURNPATH)
    evo_status = GetActiveNwDevType(device_type);
#else
    *device_type = ETHERNET_DEV;
#endif /* ENABLE_MULTI_IF_COEXISTENCE_SUPPORT */

    if(evo_status == OK)
    {
        /*Convert device type to nu interface type*/
        *interface_type = iris_mpl_nwm_ConvertNUInterfaceType(*device_type);

        /*Get Active interface IP Status*/
        if(OK != NUGetCurrentIPInterfaceStatus(*interface_type, ip_status))
        {
            status = IRIS_IMPL_STATUS_FAILED;
            IRIS_LOG_ERROR(("Failed to get Active Interface IP Status..!!"));
        }
    }
    else
    {
        status = IRIS_IMPL_STATUS_FAILED;
        IRIS_LOG_ERROR(("Failed to get Active NW device type..!!"));
    }

    IRIS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : iris_mpl_nwm_NotifyNWUpdateToClients
 ****************************************************************************/
 /*!
 *  \brief          Notify network connection update status to all registered mpl clients
 *
 *  \return         void.
 *
 *****************************************************************************/
static void iris_mpl_nwm_NotifyNWUpdateToClients(void)
{
    uint16_t c_idx;

    IRIS_LOG_FN_ENTRY("iris_mpl_nwm_NotifyNWUpdateToClients");

    /*Check the clients list is valid*/
    IRIS_CHECK_XERR_COND_MSG((f_iris_mpl_nwm_clients != NULL), "Invalid clients list, Notify Failed..!!");

    /*Check any clients are registered to notify*/
    IRIS_CHECK_XERR_COND_MSG((f_iris_mpl_nwm_num_of_clients > 0), "No Clients are registered to Notify, Ignoring the update");

    /*Go through the list and notify all clients*/
    for(c_idx=0; c_idx < IRIS_MPL_NWM_MAX_NUM_CLIENTS; c_idx++)
    {
        if(f_iris_mpl_nwm_clients[c_idx].conn_callback != NULL)
        {
            IRIS_LOG_MIL(("Notifying client: client_id[0x%x] client_handle[0x%x] conn status[%s]",
                                                    f_iris_mpl_nwm_clients[c_idx].client_id,
                                                    f_iris_mpl_nwm_clients[c_idx].client_handle,
                                                    IRIS_MPL_NWM_GET_CONN_STR(IRIS_MPL_NWM_GET_CONN_STATUS())));

            /*Trigger callback*/
            f_iris_mpl_nwm_clients[c_idx].conn_callback(f_iris_mpl_nwm_clients[c_idx].client_id,
                                                       f_iris_mpl_nwm_clients[c_idx].user_tag,
                                                       IRIS_MPL_NWM_GET_CONN_STATUS());
        }
    }

EXIT_POINT:
    return;
}

/*****************************************************************************
 *  Function Name : iris_mpl_nwm_NWUpdateListenerCB
 ****************************************************************************/
 /*!
 *  \brief          callback function to register with core and receive NW connection updates from core
 *                  Client supplied this callback function in order to be notified on connection status.
 *                  The callback is registered with the CORE via the @NUGetIPInterfaceStatus() method.
 *
 *  \parameters    :[IN] interface_type
 *                  [IN] nw_status :IP status
 *
 *  \return         void.
 *
 *****************************************************************************/
static void iris_mpl_nwm_NWUpdateListenerCB(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS nw_status)
{
    IRIS_MPL_NWM_IP_STATUS nw_ip_status;
    char *nw_status_str = NULL;
    IRIS_MPL_NWM_NW_STATUS l_conn_status;

    IRIS_LOG_FN_ENTRY("iris_mpl_nwm_NWUpdateListenerCB");

    /*Set interface type*/
    f_iris_mpl_nwm_interface_type = iris_mpl_nwm_ConvertInterfaceType(interface_type);

    /*Convert nw status to dai nw types*/
    iris_mpl_nwm_ConvertNetworkStatus(nw_status, &nw_ip_status, &nw_status_str);

    /*Manipulate the Connection status*/
    switch(nw_ip_status)
    {
        case IRIS_MPL_NWM_IP_STATUS_CARRIER_DETECTED:
        case IRIS_MPL_NWM_IP_STATUS_IPADDR_ACQUISITION_IN_PROGRESS:
        case IRIS_MPL_NWM_IP_STATUS_SUB_CARRIER_DETECTED:
            /*Set Connection status as connecting*/
            l_conn_status = IRIS_MPL_NWM_NW_STATUS_CONNECTING;
            break;

        case IRIS_MPL_NWM_IP_STATUS_IPADDR_ACQUIRED:
        case IRIS_MPL_NWM_IP_STATUS_IPADDR_RENEWED:
        case IRIS_MPL_NWM_IP_STATUS_IPADDR_NEW_IP:
        case IRIS_MPL_NWM_IP_STATUS_IPADDR_NEW_STATIC_IP:
        case IRIS_MPL_NWM_IP_STATUS_IPADDR_OK:
            /*Set Connection status as connected*/
            l_conn_status = IRIS_MPL_NWM_NW_STATUS_CONNECTED;
            break;

        default:
            /*Set Connection status as disconnected*/
            l_conn_status = IRIS_MPL_NWM_NW_STATUS_DISCONNECTED;
            break;
    }

    IRIS_LOG_MIL(("NW Update Listener Rcvd: Interface[%u] IP status[%s] Conn status[%s]",
                                    interface_type,
                                    nw_status_str,
                                    IRIS_MPL_NWM_GET_CONN_STR(l_conn_status)));

    /*Avoid Duplicate Notification: Check the previous connection status and notify clients only if it is changed*/
    if(IRIS_MPL_NWM_GET_CONN_STATUS() != l_conn_status)
    {
        /*Set the updated connection status*/
        IRIS_MPL_NWM_SET_CONN_STATUS(l_conn_status);

        /*Notify to MPL Registered Clients*/
        iris_mpl_nwm_NotifyNWUpdateToClients();
    }
    else
    {
        IRIS_LOG_MIL(("NW Connection status not changed prev[%u] curr[%u], Ignore updating clients..",
                                    IRIS_MPL_NWM_GET_CONN_STATUS(),
                                    l_conn_status));
    }

    IRIS_LOG_FN_EXIT(0U);
}

/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/******************************************************************************
 *  Function Name : IRIS_MPL_NWM_Init
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_NWM_Init(void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_NWM_Init");

    /*Safe check to confirm IRIS_MPL_NWM is already intialised confirm reference count is zero*/
    if(f_iris_mpl_nwm_init_ref_count == 0U)
    {

#ifdef MHC_HTTP_CLIENT_ENABLED
        IRIS_LOG_MIL(("Initialize HTTP from IRIS MPL"));
        /* NOTE: In case of two HTTP clients(IRIS + PLATFORM) are using same CURL, curl_global_init_mem API is calling from both HTTP clients.
         *      CURL will use the memory from the first caller of the curl_global_init_mem. Second caller will be ignore and for that HTTP client
         *      also memory will use it from another client pool.
         *      Based on the bootup initialization this curl_global_init_mem will be differ. So by default initialize the HTTP from IRIS*/
        if (HTTP_API_Init() != HTTP_API_E_OK)
        {
            IRIS_LOG_ERROR(("HTTP_API_Init() failed"));
        }
        else if (HTTP_API_ASYNC_Init() != HTTP_API_E_OK)
        {
            IRIS_LOG_ERROR(("HTTP_API_ASYNC_Init() failed"));
        }
#endif /*MHC_HTTP_CLIENT_ENABLED*/

        /*Initialise the required variables*/
        IRIS_MPL_NWM_SET_CONN_STATUS(IRIS_MPL_NWM_NW_STATUS_UNKNOWN);

        status = IRIS_IMPL_UTIL_LOG_RegisterTraceSegment(IRIS_MPL_NWM_SEGMENT_NAME,
                                                                    (uint32_t)strlen(IRIS_MPL_NWM_SEGMENT_NAME),
                                                                    &g_IRIS_MPL_NWM_logging_id);
        IRIS_CHECK_STATUS_AB(status,
                "IRIS_IMPL_UTIL_LOG_RegisterTraceSegment(%s) FAILED, status:0X%X",
                IRIS_MPL_NWM_SEGMENT_NAME, status);

        IRIS_LOG_INFO(("Diag Registered. DiagSegmentId %d", g_IRIS_MPL_NWM_logging_id));

        /*Set the client attributes to default values*/
        iris_mpl_nwm_ClientSetToDefault();

        /*Register Callback with netutils to get NW Updates - Must be registered only once*/
        if(f_iris_mpl_nwm_client_handle == IRIS_MPL_NWM_ILLEGAL_HANDLE)
        {
            /*Register with Netutils here to get all the IP status notifications
            Currently using ETH_0 as default but later will have to be modified
            to get from the currently being used interface, see @iris_mpl_nwm_GetNWDeviceInfo*/
            if(OK == NUGetIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0,
                                            (NU_IP_STATUS_CB)iris_mpl_nwm_NWUpdateListenerCB,
                                            &f_iris_mpl_nwm_client_handle))
            {
                IRIS_LOG_MIL(("NW update listener registered with netutils.."));
            }
            else
            {
                status = IRIS_IMPL_STATUS_FAILED;
                IRIS_LOG_ERROR(("NW update listener register Failed with netutils..!!"));
            }
        }
        else
        {
            /*Already registered with netutils - Ignore doing it again*/
        }

        /*Set the success status*/
        if(status != IRIS_IMPL_STATUS_FAILED)
        {
            status = IRIS_IMPL_STATUS_OK;
            IRIS_LOG_MIL(("IRIS_MPL_NWM_Init success"));
        }

        if(status == IRIS_IMPL_STATUS_OK)
        {
            f_iris_mpl_nwm_init_ref_count++;
            IRIS_LOG_MIL(("Initialized ref_count[%d]",f_iris_mpl_nwm_init_ref_count));
        }
    }
    else
    {
        /*Increment Init reference count to avoid multiple Init and Term from Clients*/
        f_iris_mpl_nwm_init_ref_count++;
        IRIS_LOG_INFO(("Already Initialized, ref_count[%d]..!!",f_iris_mpl_nwm_init_ref_count));
    }

EXIT_POINT:
    IRIS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_NWM_Term
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_NWM_Term(void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_NWM_Term");

    if(f_iris_mpl_nwm_init_ref_count > 0)
    {
        /*Terminate only if Init reference count is one*/
        if(f_iris_mpl_nwm_init_ref_count == 1U)
        {
            /*UnRegister with netutils to stop NW Updates*/
            if(f_iris_mpl_nwm_client_handle != IRIS_MPL_NWM_ILLEGAL_HANDLE)
            {
                if(OK == NUUnregisterIPStatusNotification(f_iris_mpl_nwm_client_handle))
                {
                    f_iris_mpl_nwm_client_handle = IRIS_MPL_NWM_ILLEGAL_HANDLE;
                    IRIS_LOG_MIL(("NW update listener Unregistered with netutils.."));
                }
                else
                {
                    IRIS_LOG_ERROR(("NW update listener Unregister Failed with netutils..!!"));
                }
            }

            /*Reset the required variables*/
            IRIS_MPL_NWM_SET_CONN_STATUS(IRIS_MPL_NWM_NW_STATUS_UNKNOWN);
            f_iris_mpl_nwm_init_ref_count = 0U;

            status = IRIS_IMPL_UTIL_LOG_UnregisterTraceSegment(g_IRIS_MPL_NWM_logging_id);
            IRIS_CHECK_STATUS_AB(status,
                    "IRIS_IMPL_UTIL_LOG_UnregisterTraceSegment(%s) FAILED, status:0X%X",
                    IRIS_MPL_NWM_SEGMENT_NAME, status);

#ifdef MHC_HTTP_CLIENT_ENABLED
            IRIS_LOG_MIL(("Terminate HTTP from IRIS MPL"));
            if (HTTP_API_Term() != HTTP_API_E_OK)
            {
                IRIS_LOG_ERROR(("HTTP_API_Term() failed"));
            }
            else if (HTTP_API_ASYNC_Term() != HTTP_API_E_OK)
            {
                IRIS_LOG_ERROR(("HTTP_API_ASYNC_Term() failed"));
            }
#endif /*MHC_HTTP_CLIENT_ENABLED*/

        }
        else
        {
            /*Decrement Init reference count to avoid multiple Init and Term from Clients*/
            f_iris_mpl_nwm_init_ref_count--;
            IRIS_LOG_INFO(("Term Pending ref_count[%d]",f_iris_mpl_nwm_init_ref_count));
        }
    }
    else
    {
        IRIS_LOG_ERROR(("NWM MPL not initialized yet, count[%d]..!!",f_iris_mpl_nwm_init_ref_count));
        status = IRIS_IMPL_STATUS_FAILED;
    }

EXIT_POINT:
    IRIS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_NWM_RegisterNwUpdateListener
 *****************************************************************************/
IRIS_MPL_STATUS IRIS_MPL_NWM_RegisterNwUpdateListener(_in_ uint32_t client_id,
                                                        _in_ IRIS_MPL_NWM_USER_TAG user_tag,
                                                        _in_ IRIS_MPL_NWM_ConnStatusListenerCb conn_update_cb,
                                                        _out_ IRIS_MPL_NWM_CLIENT_H *client_handle)
{
    IRIS_MPL_STATUS status = IRIS_MPL_STATUS_INVALID_PARAM;
    uint16_t c_idx = 0U;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_NWM_RegisterNwUpdateListener");

    /*Check nwm mpl layer is initialized or not*/
    IRIS_CHECK_STATUS_E_SET_AB((f_iris_mpl_nwm_init_ref_count > 0), status, IRIS_MPL_STATUS_NOT_READY,
                                "NWM mpl layer not yet initialized, Reg Failed..!!");

    /*Protect from invalid parameters*/
    IRIS_CHECK_XERR_COND_MSG((conn_update_cb != NULL), "Invalid Callback, Reg Failed..!!");
    IRIS_CHECK_XERR_COND_MSG((client_handle != NULL), "Invalid client handle pointer, Reg Failed..!!");
    IRIS_CHECK_XERR_COND_MSG((f_iris_mpl_nwm_clients != NULL), "Invalid clients list, Reg Failed..!!");

    /*Initially assign it to invalid value*/
    *client_handle = IRIS_MPL_NWM_ILLEGAL_HANDLE;

    /*Check the client_id and verify the client is already registered.
    if the client is already registered previously - return error
    Note:Remember to unregister a client before registering it again*/
    for(c_idx = 0U; c_idx < IRIS_MPL_NWM_MAX_NUM_CLIENTS; c_idx++)
    {
        if(f_iris_mpl_nwm_clients[c_idx].client_id == client_id)
        {
            /*Note:Remember to unregister a client before registering it again*/
            status = IRIS_MPL_STATUS_FAILURE;
            IRIS_LOG_ERROR(("Client[0x%x] already registered with listener[%p] handle[0x%x]",
                                                    f_iris_mpl_nwm_clients[c_idx].client_id,
                                                    f_iris_mpl_nwm_clients[c_idx].conn_callback,
                                                    f_iris_mpl_nwm_clients[c_idx].client_handle));
            break;
        }
    }

    /*If the client is not registered previously - Register the Listener now*/
    IRIS_XERR_GO(status != IRIS_MPL_STATUS_FAILURE);

    /*Seems All GOOD : Store the client info in free index*/
    for(c_idx = 0U; c_idx < IRIS_MPL_NWM_MAX_NUM_CLIENTS; c_idx++)
    {
        if(f_iris_mpl_nwm_clients[c_idx].client_handle == IRIS_MPL_NWM_ILLEGAL_HANDLE)
        {
            /*assign client id*/
            *client_handle = c_idx;

            /*assign attributes with client info*/
            f_iris_mpl_nwm_clients[c_idx].client_id = client_id;
            f_iris_mpl_nwm_clients[c_idx].user_tag = user_tag;
            f_iris_mpl_nwm_clients[c_idx].conn_callback = conn_update_cb;
            f_iris_mpl_nwm_clients[c_idx].client_handle = c_idx;

            IRIS_LOG_MIL(("Client Registered: client_id[0x%x] conn_callback[%p] client_handle[0x%x]",
                                                    f_iris_mpl_nwm_clients[c_idx].client_id,
                                                    f_iris_mpl_nwm_clients[c_idx].conn_callback,
                                                    f_iris_mpl_nwm_clients[c_idx].client_handle));

            f_iris_mpl_nwm_num_of_clients++;
            status = IRIS_MPL_STATUS_OK;
            break;
        }
    }
    /*Verify Client is Registered*/
    IRIS_CHECK_STATUS_E_SET_AB((*client_handle != IRIS_MPL_NWM_ILLEGAL_HANDLE), status, IRIS_MPL_STATUS_INTERNAL_ERROR,
                                "Client list full, Reg failed for client[0x%x]",client_id);

    /*Self Notification to not miss the initial Updates:
    If the connection status is other than IRIS_MPL_NWM_NW_STATUS_UNKNOWN, it is required to update the caller */
    if(IRIS_MPL_NWM_GET_CONN_STATUS() != IRIS_MPL_NWM_NW_STATUS_UNKNOWN)
    {
        IRIS_LOG_MIL(("Self Notifying client: client_id[0x%x] client_handle[0x%x] conn status[%s]",
                                                    f_iris_mpl_nwm_clients[c_idx].client_id,
                                                    f_iris_mpl_nwm_clients[c_idx].client_handle,
                                                    IRIS_MPL_NWM_GET_CONN_STR(IRIS_MPL_NWM_GET_CONN_STATUS())));

        /*Notify Client through callback*/
        (*conn_update_cb)(client_id, user_tag, IRIS_MPL_NWM_GET_CONN_STATUS());
    }

EXIT_POINT:
    IRIS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_NWM_UnRegisterNwUpdateListener
 *****************************************************************************/
IRIS_MPL_STATUS IRIS_MPL_NWM_UnRegisterNwUpdateListener(IRIS_MPL_NWM_CLIENT_H client_handle)
{
    IRIS_MPL_STATUS status = IRIS_MPL_STATUS_INVALID_PARAM;
    uint16_t c_idx = 0U;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_NWM_UnRegisterNwUpdateListener");

    /*Check nwm mpl layer is initialized or not*/
    IRIS_CHECK_STATUS_E_SET_AB((f_iris_mpl_nwm_init_ref_count > 0), status, IRIS_MPL_STATUS_NOT_READY,
                                "NWM mpl layer not yet initialized, UnReg Failed..!!");

    /*Protect from invalid parameters*/
    IRIS_CHECK_XERR_COND_MSG((f_iris_mpl_nwm_clients != NULL), "Invalid clients list, UnReg Failed..!!");
    IRIS_CHECK_XERR_COND_MSG((client_handle != IRIS_MPL_NWM_ILLEGAL_HANDLE), "Invalid clients handle, UnReg Failed..!!");

    /*Search the client handle in the list and remove the entry from list*/
    for(c_idx = 0U; c_idx < IRIS_MPL_NWM_MAX_NUM_CLIENTS; c_idx++)
    {
        if(f_iris_mpl_nwm_clients[c_idx].client_handle == client_handle)
        {
            f_iris_mpl_nwm_clients[c_idx].client_id = IRIS_MPL_NWM_ILLEGAL_HANDLE;
            f_iris_mpl_nwm_clients[c_idx].user_tag = 0U;
            f_iris_mpl_nwm_clients[c_idx].conn_callback = NULL;
            f_iris_mpl_nwm_clients[c_idx].client_handle = IRIS_MPL_NWM_ILLEGAL_HANDLE;

            status = IRIS_MPL_STATUS_OK;
            f_iris_mpl_nwm_num_of_clients--;
            IRIS_LOG_MIL(("Client Unregistered: client_handle[0x%x]",client_handle));
            break;
        }
    }

    /*Verify client is Unregistered*/
    IRIS_CHECK_STATUS_E_SET_AB((status == IRIS_MPL_STATUS_OK), status, IRIS_MPL_STATUS_FAILURE,
                                "Client handle[0x%x] not found in the list..!!",client_handle);

EXIT_POINT:
    IRIS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_NWM_GetNetworkStats
 *****************************************************************************/
IRIS_MPL_STATUS IRIS_MPL_NWM_GetNetworkStats(_out_ IRIS_MPL_NWM_STATS* network_stats)
{
    IRIS_MPL_STATUS status = IRIS_MPL_STATUS_OK;
    NW_DEV_TYPE nw_dev_type;
    NU_INTERFACE_TYPE nw_int_type;
    NU_IP_STATUS nw_ip_status;
    char *nw_status_str = NULL;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_NWM_GetNetworkStats");

    /*Protect from invalid parameters*/
    IRIS_CHECK_STATUS_E_SET_AB((network_stats != NULL), status, IRIS_MPL_STATUS_INVALID_PARAM, "Invalid network stats pointer..!!");

    /*memset to zero*/
    IRIS_MPL_NWM_MEMSET(network_stats, 0, sizeof(IRIS_MPL_NWM_STATS));

    /*Get Connection Status*/
    network_stats->nw_conn_status = IRIS_MPL_NWM_GET_CONN_STATUS();

    /*Get Active NW Device Info*/
    if(IRIS_IMPL_STATUS_OK == iris_mpl_nwm_GetNWDeviceInfo(&nw_dev_type, &nw_int_type, &nw_ip_status))
    {
        network_stats->nw_device_type = iris_mpl_nwm_ConvertDevType(nw_dev_type);
        network_stats->nw_interface_type = iris_mpl_nwm_ConvertInterfaceType(nw_int_type);
        iris_mpl_nwm_ConvertNetworkStatus(nw_ip_status, &network_stats->nw_ip_status, &nw_status_str);
    }
    else
    {
        network_stats->nw_device_type = IRIS_MPL_NWM_DEV_TYPE_LAST;
        network_stats->nw_ip_status = IRIS_MPL_NWM_IP_STATUS_UNKNOWN;
        network_stats->nw_interface_type = IRIS_MPL_NWM_IF_TYPE_LAST_ENTRY;
        IRIS_LOG_ERROR(("Failed to get Active NW device info..!!"));
        status = IRIS_MPL_STATUS_FAILURE;
    }

    /*Get Ip Acquired status*/
    network_stats->is_ip_acquired = IsIpAddressAcquired();

    /*Get device IP address*/
    if(OK != GetEthernetIPAddress(network_stats->ip_address))
    {
        IRIS_LOG_ERROR(("Failed to get Ethernet IP Address..!!"));
        status = IRIS_MPL_STATUS_FAILURE;
    }

    /*Get device MAC address*/
    if(OK != GetEthernetMacAddress(network_stats->mac_address))
    {
        IRIS_LOG_ERROR(("Failed to get Ethernet MAC Address..!!"));
        status = IRIS_MPL_STATUS_FAILURE;
    }

EXIT_POINT:
    IRIS_LOG_FN_EXIT(status);
    return status;
}

