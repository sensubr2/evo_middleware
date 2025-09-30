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
*  Project Name        : dai-sdk
*  Task/Module Name    : dai-sdk-mpl-evolution/test
*  File Name           : dai-mw-network-mock.c
*  Author              :
*  Originated          :
*  Description         : EVO MW Network Monitor releated Mock interface.
*
******************************************************************************/

/* ======================================================================== */
/*                            INCLUDES                                      */
/* ======================================================================== */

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

/* NW Utils includes*/
#include "enqutils.h"
#include "netutils.h"
#include "ip_util.h"
#include "ipevent.h"
#include "network_dev.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define DAI_NWM_MOCK_INTERFACE_NAME                 "eth0"
#define DAI_NWM_MOCK_IP_ADDRESS                     "10.197.0.200"
#define DAI_NWM_MOCK_MAC_ADDRESS                    "2C:54:91:88:C9:E3"
#define DAI_NWM_MOCK_CLIENT_HANDLE                  365362

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */

/* ========================================================================= */
/*                       EXTERNAL FUNCTIONS PROTOTYPES                       */
/* ========================================================================= */
extern STATUS GetEthernetMacAddress(UBYTE *ethernet_mac_address);
extern BOOLEAN IsIpAddressAcquired(void);
#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
extern NW_DEV_TYPE GetNWDevTypeFromInterfaceName(void);
#endif /* ENABLE_MULTI_IF_COEXISTENCE_SUPPORT */
extern STATUS ENGAPIVideoguardGetSmartCardNumber(_out_ ULONG* card_id);

/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

#ifndef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
/******************************************************************************
 *
 *  Function Name : GetNWDevTypeFromInterfaceName
 *  Description   : THis function maps interface name to device type. 
 *
 *  Input Params  : NONE
 *  Output Params : NONE
 *  Changes       :
 *  Returns       : return type of ENUM NW_DEVICE_TYPE
 *
 ******************************************************************************/
NW_DEV_TYPE GetNWDevTypeFromInterfaceName(void)
{
    NW_DEV_TYPE nw_dev_type = ETHERNET_DEV;

    if(strcmp(DAI_NWM_MOCK_INTERFACE_NAME,"eth0") == 0)
    {
        nw_dev_type = ETHERNET_DEV;
    }
    else if(strcmp(DAI_NWM_MOCK_INTERFACE_NAME,"eth1") == 0)
    {
        nw_dev_type = MOCA_DEV;
    }
    else if(strcmp(DAI_NWM_MOCK_INTERFACE_NAME,"br0") == 0)
    {
        nw_dev_type = BRIDGE_DEV;
    }
    else if(strcmp(DAI_NWM_MOCK_INTERFACE_NAME,"wlan0") == 0)
    {
        nw_dev_type = WIFI_DEV;
    }
    return nw_dev_type;
}
#endif /* ENABLE_MULTI_IF_COEXISTENCE_SUPPORT */

#ifdef ENABLE_DYNAMIC_RETURNPATH
/******************************************************************************
 *
 *  Function Name : GetActiveNwDevType
 *  Description   : This function is used to get the active network device type.
 *
 *  Input Params  : none.
 *
 *  Output Params : NW_DEV_TYPE nw_device_type - network device type.
 *
 *  Changes       : none.
 *
 *  Returns       : STATUS - OK/NOT_OK
 *
 ******************************************************************************/
STATUS GetActiveNwDevType(NW_DEV_TYPE *nw_device_type)
{
    *nw_device_type = ETHERNET_DEV
    return OK;
}
#endif /* ENABLE_DYNAMIC_RETURNPATH */

/*******************************************************************************
 *  Function Name : NUGetIPInterfaceStatus
 *  Description   : Gets the current IP status of the box
 *
 *  Parameters    : Param 1 : NU_INTERFACE_TYPE interface_type
 *                            interface for which ip status has to
 *                            be observed
 *                            currently only supports Ethernet 0.
 *                            Needs to implement for
 *                            other interface as well
 *
 *                  Param 2 : NU_IP_STATUS * ip_status
 *                            output param, current ip status is copied
 *                            or  assigned to this variable
 *  Changes       :
 *  Returns       : OK - success
 *                : NOT_OK - NULL pointer passed or IFtype not supported
 *
 ******************************************************************************/
STATUS NUGetCurrentIPInterfaceStatus(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS *ip_status)
{
    *ip_status = NU_IP_EV_IPADDR_OK;
    return OK;
}

/******************************************************************************
 *
 *  Function Name : IsIpAddressAcquired()
 *  Description   : This function checks all the interface types and returns TRUE if IP has been
 *                  assigned to any of the interface available.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       :
 *  Returns       : TRUE if IP has been acquired by any of the available interface types
 *                  or else FALSE.
 *
 ******************************************************************************/
BOOLEAN IsIpAddressAcquired(void)
{
    return TRUE;
}

/******************************************************************************
 *
 *  Function Name : GetEthernetIPAddress()
 *  Description   : Gets the IP address for Ethernet interface.
 *
 *
 *  Input Params    : none
 *  Output Params  : none
 *  Changes            :
 *  Returns             : Ethernet interface IP address
 *
 ******************************************************************************/
STATUS GetEthernetIPAddress(UBYTE *ipaddr_str)
{
    STATUS r_status = OK;

    if(ipaddr_str != NULL)
    {
        strcpy((char*)ipaddr_str, DAI_NWM_MOCK_IP_ADDRESS);
    }
    else
    {
        r_status = NOT_OK;
    }

    return r_status;
}

/******************************************************************************
 *
 *  Function Name : GetEthernetMacAddress
 *  Description   : Ethernet MAC id is copied from eth_info.
 *
 *
 *
 *  Input Params  : none
 *  Output Params : ethernet_mac_address
 *  Changes       :
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS GetEthernetMacAddress(UBYTE *ethernet_mac_address)
{
    STATUS r_status = OK;

    if(ethernet_mac_address != NULL)
    {
        strcpy((char*)ethernet_mac_address, DAI_NWM_MOCK_MAC_ADDRESS);
    }
    else
    {
        r_status = NOT_OK;
    }

    return r_status;
}

/*******************************************************************************
 *  Function Name : NUGetIPInterfaceStatus
 *  Description   : Gets the current IP status of the box
 *
 *  Parameters    : Param 1 : NU_INTERFACE_TYPE interface_type
 *                            interface for which ip status has to
 *                            be observed
 *                            currently only supports Ethernet 0.
 *                            Needs to implement for
 *                            other interface as well
 *
 *                  Param 2 : NU_IP_STATUS_CB status_cb_func
 *                            Callback function to give the interface status
 *                            changes
 *  Changes       :
 *  Returns       : OK - success
 *                : NOT_OK - NULL pointer passed or IFtype not supported
 *
 ******************************************************************************/
STATUS NUGetIPInterfaceStatus(NU_INTERFACE_TYPE interface_type,
                              NU_IP_STATUS_CB status_cb_func,
                              ULONG *cb_handle)
{
    STATUS r_status = OK;

    if(status_cb_func != NULL)
    {
        *cb_handle = DAI_NWM_MOCK_CLIENT_HANDLE;

        /*Send IP Address Acquired to client*/
        (*status_cb_func)(NU_IF_TYPE_ETHERNET_0, NU_IP_EV_IPADDR_ACQUIRED);
    }
    else
    {
        r_status = NOT_OK;
    }

    return r_status;
}

/*****************************************************************************
 *  Function Name : NUUnregisterIPStatusNotification
 *  Description   : This fucntion would unregister the notification callback
 *
 *  Parameters    : Param 1 : ULONG cb_handle
 *
 *  Changes       :
 *  Returns       : OK - success
 *                : NOT_OK - If couldn't find an entry for the handle passed
 *
*****************************************************************************/
STATUS NUUnregisterIPStatusNotification(ULONG cb_handle)
{
    return OK;
}

/*****************************************************************************
 *  Function Name : ENGAPIVideoguardGetSmartCardNumber
 *  Description   : This fucntion gives the smart card if
 *
 *  Parameters    : Param 1 : ULONG card_id
 *
 *  Changes       :
 *  Returns       : OK - success
 *                : NOT_OK - on failure
 *
*****************************************************************************/
STATUS ENGAPIVideoguardGetSmartCardNumber(ULONG *card_id)
{
    *card_id = (ULONG)3333333333LU;
    return OK;
}
