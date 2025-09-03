/*****************************************************************************
 *  Copyright (c)   : NDS Ltd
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
 *  File Name           :  shim_relay.c
 *  Author               :
 *  Originated          :  
 *
 *  Description         :  Implementation of Relay devices
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                             $$Date:                                    $
 *  $Revision:   1.1  $$Author:                             $$Date:                                    $
 *******************************************************************************/

 /*
CQ=>ULive01301853 - SHIM changes to support serial helper - CI_272
CQ=>ULive01301853 - SHIM changes to support serial helper - CI_278
CQ=>ULive01301853 - SHIM changes to support serial helper - CI_288
*/

#include "ucos.h"
#include "type.h"
#include "hditype.h"
#include "hdivideo.h"
#include "hdicore.h"
#include "hdievent.h"
#include "swconfig.h"
#include "drvinit.h"
#include "drvvideoout.h"
#include "hdisys.h"

#include "shim_relay.h"
#include "shim_debug.h"
#ifdef SHIM_CONFIG_RELAY_SUPPORT
#include "relays.h"
#endif
#include "errno.h"
#include <fcntl.h>

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h" 
#endif

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(RELAY_SHIM)
XDEBUG_DEFINE_FILE("shim_relay.c", RELAY_SHIM)
static const char *shim_ver = "RELAY_SHIM 2.0";
SHIM_XDebugLog(relay, RELAY_SHIM)
#endif

SHIM_RELAY_DEVICE gRelayDevice;

/******************************************************************************
 * Function:      HDISHIM_ControlGPIODevice()
 * Inputs:         GPIO_DEVICE_TYPE  device, GPIO_STATE state
 * Ouputs:        none
 * Returns:       HDI status code
 * Description:  Control over the relay device as per the state sent in parameter
 ******************************************************************************/

HDI_STATUS HDISHIM_ControlGPIODevice(GPIO_DEVICE_TYPE  device, GPIO_STATE state)
{
    HDI_STATUS retValue = NOT_OK;
#ifdef SHIM_CONFIG_RELAY_SUPPORT
	uint32_t bit = 0, localRelayStatus, deviceNum;
    
    USERIO_DBG(FEATURE_RELAY,SHIM_LOG_INTERNAL_ENTRY, "Device: %d, State: %d", device, state);
	do
	{
		if(device >= GPIO_MAX_DEVICE_TYPE)
		{
			USERIO_DBG(FEATURE_RELAY,SHIM_LOG_ERROR, "Device not configured. Please input proper Device name");
			break;
		}
		if((state != GPIO_HIGH) && (state != GPIO_LOW))
		{
			USERIO_DBG(FEATURE_RELAY,SHIM_LOG_ERROR, "Control must be GPIO_HIGH(ON) or GPIO_LOW(OFF)");
			break;
		}
    
		/* Identify the the Bit to be set/cleared for the device, using gRelayDevice.hdi_cdi_map */
		for(deviceNum=0; deviceNum<GPIO_MAX_DEVICE_TYPE; deviceNum++)
		{
		    if(gRelayDevice.hdi_cdi_map[deviceNum].hdi_val == device)
			{
				bit = 1 << (gRelayDevice.hdi_cdi_map[deviceNum].cdi_val);
				if(state == GPIO_HIGH)
				{
					localRelayStatus = (gRelayDevice.relay_bitmask) | bit;
				}
				else if(state == GPIO_LOW)
				{
					localRelayStatus = (gRelayDevice.relay_bitmask) & (~bit);
				}
                else
                {
                    USERIO_DBG(FEATURE_RELAY,SHIM_LOG_ERROR, "Control must be GPIO_HIGH(ON) or GPIO_LOW(OFF)");
                    retValue = PARAMETER_ERROR;
                    break;
                }
                gRelayDevice.relay_bitmask = localRelayStatus;
                USERIO_DBG(FEATURE_RELAY,SHIM_LOG_DEBUG_HIGH, "User Requested for, Device: %d, state: %d", device, state);
                break;
			}
		}
	
		/* If the bit could not be resolved - Return error saying that the userio.cfg does not have the configuration defined */
		if(deviceNum >= GPIO_MAX_DEVICE_TYPE)
		{
			USERIO_DBG(FEATURE_RELAY,SHIM_LOG_ERROR, "Invalid Device or Device not configured.");
			break;
		}
	
		/* Use the ioctl RELAYS_CONTROL and control it */
		if(ioctl(gRelayDevice.relay_fd, RELAYS_CONTROL, &localRelayStatus) == -1)
		{
            USERIO_DBG(FEATURE_RELAY,SHIM_LOG_ERROR, "Device control error: %d", errno);
			break;
		}
		else
		{
			gRelayDevice.relay_bitmask = localRelayStatus;
			retValue = OK;
		}

	}while(0);
    USERIO_DBG(FEATURE_RELAY,SHIM_LOG_INTERNAL_EXIT, "Return value is: %u", retValue);
#else
    USERIO_DBG(FEATURE_RELAY,SHIM_LOG_ERROR, "Relay Feature not supported");
    retValue = NOT_OK;
#endif
    return retValue;
}


#ifdef SHIM_CONFIG_RELAY_SUPPORT
/******************************************************************************
 * Function:      SHIM_RelayDevInit()
 * Inputs:         none
 * Ouputs:        none
 * Returns:       HDI status code
 * Description:  Initialization of the Data structures used to control the relay device
 ******************************************************************************/
HDI_STATUS SHIM_RelayDevInit(void)
{
    HDI_STATUS retValue = OK; 
	HDI_STATUS retValueDevSetup = OK;
    USERIO_DBG(FEATURE_RELAY,SHIM_LOG_INTERNAL_ENTRY, " ");
    
    /* Initialise all the data structures needed  - gRelayDevice */
	memset(&gRelayDevice, sizeof(gRelayDevice), 0);
    gRelayDevice.relay_fd = -1;
	retValueDevSetup = SHIM_RelayDevSetup();
	USERIO_DBG(FEATURE_RELAY,SHIM_LOG_INTERNAL_EXIT, "Return value of RelayDevSetup is: %u", retValueDevSetup);
    USERIO_DBG(FEATURE_RELAY,SHIM_LOG_INTERNAL_EXIT, "Return value of RelayDevInit is: %u", retValue);

    retValue = HDISHIM_ControlGPIODevice(GPRS_RESET_GPIO, GPIO_HIGH);
	return retValue;    
}

/******************************************************************************
 * Function:      SHIM_RelayDevSetup()
 * Inputs:         none
 * Ouputs:        none
 * Returns:       HDI status code
 * Description:  Setup for the Relay Device
 ******************************************************************************/
HDI_STATUS SHIM_RelayDevSetup()
{
	HDI_STATUS retValue = NOT_OK;
    USERIO_DBG(FEATURE_RELAY,SHIM_LOG_INTERNAL_ENTRY, " ");    
	do
	{
		/* Open the relay device */
		gRelayDevice.relay_fd = open("/dev/nds/relays", O_RDONLY);
    
		/* If relay device could not be opened - Handle it */
		if(gRelayDevice.relay_fd == -1)
		{
			USERIO_DBG(FEATURE_RELAY,SHIM_LOG_ERROR, "RELAYDEVICE open failed, error no: %d", errno);
			break;
		}
		else
		{        
			/* Read the capabilities and store the same in structure - g_relay_device.num_relays */
			if(ioctl(gRelayDevice.relay_fd, RELAYS_GET_CAPS, &gRelayDevice.num_relays) == -1)
			{
				USERIO_DBG(FEATURE_RELAY,SHIM_LOG_ERROR, "Error on Relay Device on RELAYS_GET_CAPS, error no: %d",errno);
				break;
			}
		}
		/* Return the succes or failure of the API */
		retValue = OK;
	}while(0);
    USERIO_DBG(FEATURE_RELAY,SHIM_LOG_INTERNAL_EXIT, "Return value is: %u", retValue);
	return retValue;
}
#endif //SHIM_CONFIG_RELAY_SUPPORT

