/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  hdidemux.c
*  Author              :  Felix J.
*  Originated          :  10/01/2008
*
*  Description         :  Implementation for HDI Ethernet functions
*
******************************************************************************/
/*
CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00621490 -USB ethernet Network device support modifications
CQ=>ULive00621500 -IP FrontEnd modifications
CQ=>ULive00664091 - GET CR#52: Cable STBs working behind 3rd party IP Routers - Merge all ER40 changes into the ER41 code base - v1.26 
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72 
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00889950-USB-WiFi interface support in SHIM 2.0 -v2.42
CQ=>ULive01124296 - SHIM2.0 changes to support IP with and without IP FE device - v2.53
CQ=>Warning Removal [Used CQ=>ULive01266658 - STB Property - CWE fix for SCTV] - v2.72
CQ=> ULive01916714 - reset usb modem internal structures for every new configuration read CI_427 (support for SHIM_CONFIG_NO_ETH_INTERFACE)
*/

#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stropts.h>
#include <semaphore.h>
#include <errno.h>

#include "type.h"
#include "hditype.h"
#include "hdiether.h"


#ifdef ETH_STATUS_NOTIFICATION
#ifdef IP_FRONTEND_SUPPORTED
#include "type.h"
#include "hditype.h"
#include "ucos.h"
#include "xtvtypes.h"
#include "ipfrontend.h"
#include "shim_ip.h"
#endif
#include "xtvtypes.h"
#include "hdiipstr.h"
#include "shim_ip_fe.h"
#endif /* ETH_STATUS_NOTIFICATION */
#include "osw_iface.h"
#include "osw_ether.h"
#include "hdidebug.h"
#include "shim_debug.h"

extern char *ethInterfaceName;

/*******************************************************************************
 *
 *	Function Name : HDIEthernetInitialise
 *	Description   :
 *	Parameters	  :
 *	Changes 	  :
 *	Returns 	  :
 *
 ******************************************************************************/
HDI_STATUS HDIEthernetInitialise(UBYTE *mac_address)
{
#ifndef ETH_STATUS_NOTIFICATION
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Exiting HDIEthernetInitialise: FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else
    HDI_STATUS status = OK;
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Enter");
    strcpy(ethInterfaceName,SHIM_CONFIG_ETH_INTERFACE_NAME);
    status = SHIM_EthernetInitialise(ethInterfaceName);
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Returning %s",(status==OK)?"OK":"NOT_OK");
    return status;
#endif /* ETH_STATUS_NOTIFICATION */

}

/*******************************************************************************
 *
 *	Function Name : HDIEthernetOpen
 *	Description   :
 *	Parameters	  :
 *	Changes 	  :
 *	Returns 	  :
 *
 ******************************************************************************/
HDI_STATUS HDIEthernetOpen(void)
{
#ifndef ETH_STATUS_NOTIFICATION
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else
    HDI_STATUS status = OK;
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Enter");
    status = SHIM_EthernetOpen(SHIM_CONFIG_ETH_INTERFACE_NAME);
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Returning %s",(status==OK)?"OK":"NOT_OK");
    return status;
#endif /* ETH_STATUS_NOTIFICATION */
}


/*******************************************************************************
 *
 *	Function Name : HDIEthernetSend
 *	Description   :
 *				  :
 *	Parameters	  :
 *	Changes 	  :
 *	Returns 	  :
 *
 ******************************************************************************/
HDI_STATUS HDIEthernetSend(UBYTE *buffer, USHORT length)
{
    return FEATURE_NOT_SUPPORTED;
}


/*******************************************************************************
 *
 *	Function Name : HDIEthernetSendDone
 *	Description   :
 *	Parameters	  :
 *	Changes 	  :
 *	Returns 	  :
 *
 ******************************************************************************/
HDI_STATUS HDIEthernetSendDone(UBYTE *buffer, USHORT length, EN_NETWORK_STATUS *error)
{
    return FEATURE_NOT_SUPPORTED;
}

/*******************************************************************************
 *
 *	Function Name : HDIEthernetClose
 *	Description   :
 *	Parameters	  :
 *	Changes 	  :
 *	Returns 	  :
 *
 ******************************************************************************/
HDI_STATUS HDIEthernetClose(void)
{
#ifndef ETH_STATUS_NOTIFICATION
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Exiting HDIEthernetClose: FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else
    HDI_STATUS status = OK;
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Enter");
    status =SHIM_EthernetClose(SHIM_CONFIG_ETH_INTERFACE_NAME);
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Returning %s",(status==OK)?"OK":"NOT_OK");
    return status;
#endif /* ETH_STATUS_NOTIFICATION */
}

/*******************************************************************************
 *
 *	Function Name : HDIEthernetSetMulticastList
 *	Description   :
 *	Parameters	  :
 *	Changes 	  :
 *	Returns 	  :
 *
 ******************************************************************************/
HDI_STATUS HDIEthernetSetMulticastList(UBYTE *pMACAddr, USHORT elems)
{
    return FEATURE_NOT_SUPPORTED;
}

/*******************************************************************************
 *
 *	Function Name : HDIEthernetIoctl
 *	Description   :
 *	Parameters	  :
 *	Changes 	  :
 *	Returns 	  :
 *
 ******************************************************************************/
HDI_STATUS HDIEthernetIoctl(EN_IOCTL_DATA *ioctl_data)
{
    return FEATURE_NOT_SUPPORTED;
}

/*******************************************************************************
 *
 *	Function Name : HDIEthernetStats
 *	Description   :
 *	Parameters	  :
 *	Changes 	  :
 *	Returns 	  :
 *
 ******************************************************************************/
HDI_STATUS HDIEthernetStats(EN_STAT_DATA *statistics)
{
    return FEATURE_NOT_SUPPORTED;
}

/*******************************************************************************
 *
 *	Function Name : HDIEthernetDown
 *	Description   :
 *	Parameters	  :
 *	Changes 	  :
 *	Returns 	  :
 *
 ******************************************************************************/
HDI_STATUS HDIEthernetDown(void)
{

#ifndef ETH_STATUS_NOTIFICATION
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Exiting HDIEthernetDown: FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else
    HDI_STATUS status = OK;
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Entering HDIEthernetDown");
    status =SHIM_EthernetDown(ethInterfaceName);
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Returning %s",(status==OK)?"OK":"NOT_OK");
    return status;
#endif /* ETH_STATUS_NOTIFICATION */

}

OSW_STATUS OSWGetNetworkIfaceName(OSW_NETWORK_DEV_TYPE OSW_NW_DevType, unsigned int uiPort, OSWIfName OsIfName)
{
#ifndef ETH_STATUS_NOTIFICATION
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Exiting OSWGetNetworkIfaceName: FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Entering OSWGetNetworkIfaceName");
	if(uiPort > 99)
    {
         IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Exiting OSWGetNetworkIfaceName: Invalid uiPort Passed");
         return OSW_PARAMETER_ERROR;		
	}
    switch(OSW_NW_DevType)
    {
        case ETHERNET_DEVICE:
#ifdef SHIM_ETHERNET_RETURNPATH_DEFINED
			sprintf(OsIfName, "%s",SHIM_CONFIG_ETH_INTERFACE_NAME);
#else
			sprintf(OsIfName, "%s%d",OSW_ETH_INTERFACE_NAME,uiPort);
#endif
            break;
        case USB_DEVICE:
        case WIFI_DEVICE:
        default:
            IPFRONTEND_DBG(ALL_FEATURES,LOG_ERROR,"Exiting OSWGetNetworkIfaceName: Feature Not Supported");
            return FEATURE_NOT_SUPPORTED;

    }
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Exiting OSWGetNetworkIfaceName: Success");
  return OSW_OK;
#endif  /* ETH_STATUS_NOTIFICATION */
}

OSW_STATUS OSWEnableNetworkDeviceMonitoring(OSWIfName ifName)
{

#ifdef SHIM_CONFIG_NO_ETH_INTERFACE
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif

#ifndef ETH_STATUS_NOTIFICATION
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else
    OSW_STATUS retval = OSW_OK;
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    if (strcmp (ethInterfaceName,ifName)) 
    {
       if (SHIM_EthernetInitialise(ifName) == NOT_OK) 
       {
            IPFRONTEND_DBG(ALL_FEATURES,LOG_ERROR,"EthernetInitialise Failure");
            retval = OSW_NOT_OK;
       }
       else
       {
            IPFRONTEND_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"EthernetInitialise Success");
       }                     
    }
    else 
    {
       IPFRONTEND_DBG(ALL_FEATURES,LOG_ERROR,"ifName is not matched");
       retval = OSW_NOT_OK;
    }
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"retval = %d", retval );      
    return retval;
#endif

}

OSW_STATUS OSWDisableNetworkDeviceMonitoring(OSWIfName ifName)
{

#ifdef SHIM_CONFIG_NO_ETH_INTERFACE
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif

#ifndef ETH_STATUS_NOTIFICATION
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else
    OSW_STATUS retval = OSW_OK;
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");

    if (strcmp (ethInterfaceName,ifName)) 
    {      
       if (SHIM_EthernetDown(ifName) == NOT_OK) 
       {
                 IPFRONTEND_DBG(ALL_FEATURES,LOG_ERROR,"EthernetDown Failure");
                 retval = OSW_NOT_OK;
       }
       else 
       {                  
                IPFRONTEND_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"EthernetDown Success");
       }
    }
    else 
    {
       IPFRONTEND_DBG(ALL_FEATURES,LOG_ERROR,"HDIEthernetDown should be used for this interface");
       retval = OSW_NOT_OK;       
    }
    IPFRONTEND_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"retval = %d", retval );   
    return retval;
#endif

}
