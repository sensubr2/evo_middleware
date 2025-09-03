/*****************************************************************************
*  Copyright (c) 2006  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  HDI2CDI_Shim
*  Task/Module Name    : Shim Interface to core for VOD
*  File Name           :  ShimIPInterface.c
*  Author              :    Arun Medapati
*
*  Description         : implementation of public API used by core in case of IP-TV/IP-VOD
*
******************************************************************************
*
*  Last Modification
*  -----------------
*
*
******************************************************************************/
/*CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream*/
/*CQ=>ULive00621490 -USB ethernet Network device support modifications*/	
/*CQ=>ULive00621500 -IP FrontEnd modifications*/
/*CQ=>ULive00794383 - Porting Mediashare changes from SHIM MNT v1.48.3 to SHIM Main v1.67*/
/*CQ=>ULive00877590 - Implementing the NonTS playback related changes v1.89 */
/*CQ=>ULive00899170 - SHIM2.0 changes needed for IP UDP VOD Support in SCTV Project - v2.10 */
/*CQ=>ULive01124296 - SHIM2.0 changes to support IP with and without IP FE device - v2.53 */
/*CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63 */
#include <stddef.h>
#include <stdint.h>
#include "type.h"
#include "ucos.h"
#include "hditype.h"
#include "xtvtypes.h"
#include "shim_ip.h"
#include "hdidemux.h"
#include "hx_vcr.h"
#include "ms.h"
#include "shim_mswrapper.h"
#include "shim_debug.h"

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h" 
#endif


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(IPFE_SHIM)
XDEBUG_DEFINE_FILE("shim_ip_fe.c", IPFE_SHIM)
static const char *shim_ver = "IPFE_SHIM 2.0";
SHIM_XDebugLog(ipfe,IPFE_SHIM)
#endif


/*This function enables the core to register a callback function required for EOF/BOF/TIME OUT events*/
HDI_STATUS HDISHIM_RegisterIPEventCb(XCONNECTION xconnection, IP_EVENTNFYCLBK callback)
{
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
	return(Shim2MS_RegisterIPEventCallback(xconnection, callback));
#else
	MS_DBG(ALL_FEATURES,LOG_FUNCTION_EXIT,"FEATURE_NOT_SUPPORTED");
	return FEATURE_NOT_SUPPORTED;
#endif
}


#ifdef IP_FRONTEND_SUPPORTED
/*This function enables the core to set the parameters required for IP Front-end device in case of  IP-TV/IP-VOD*/
HDI_STATUS HDISHIM_SetIPParams (XCONNECTION xconnection,SHIM_IP_PARAM_TYPE type, SHIM_IP_PARAM *param)
{
    return(Shim2MS_IPSetParams(xconnection, type, param));
}

/*This function enables the core to notify an event to the shim in case of VOD*/
/*IP_VOD_END_OF_STREAMING when the streaming from the server ends*/
HDI_STATUS HDISHIM_NotifyIPStreamingEvent(XCONNECTION xconnection, IP_STREAMING_EVENT_TYPE event)
{
#ifdef IP_VOD_SUPPORTED	
    return(Shim2MS_NotifyIPStreamingEvent(xconnection, event));
#else
    return FEATURE_NOT_SUPPORTED;
#endif /* IP_VOD_SUPPORTED */
}

#endif /*IP_FRONTEND_SUPPORTED */

/*******************************************************************************
 * Function     : HDISHIM_GetHotPlugAvailability
 * Description  : This API is used to get the hot plug status of the specified interface 
 * Parameters	: pcInterface_name_p    -> pointer to the Interface name
 *                pbHot_Plug_Availability_p -> boolean pointer to get the Hot Plug Availability status of the specified interface
 * Returns 	: HDI_STATUS
 *                OK on Sucess
 *                NOT_OK on Failure 
 ******************************************************************************/
HDI_STATUS HDISHIM_GetHotPlugAvailability(char *pcInterface_name_p, BOOLEAN *pbHot_Plug_Availability_p)
{
	HDI_STATUS HdiStatus=OK;

	if(!pbHot_Plug_Availability_p)
	{
		HdiStatus =NOT_OK;
		return HdiStatus;
	}

	/* TBD Fix ME. This API has to be enhanced to get the hot plug status of specified interface and send the Hot plug availability status to the user */

#ifdef ETH_STATUS_NOTIFICATION
	*pbHot_Plug_Availability_p = TRUE; 
#else
	*pbHot_Plug_Availability_p = FALSE; 
#endif /* ETH_STATUS_NOTIFICATION */
	HdiStatus =OK;

	return HdiStatus;
}

