/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :  MOR
*  Task/Module Name     :  HDI to CDI Conversion Layer
*  File Name            :  hdicustomization.c
*  Author               :  Vijay K Chundury
*  Originated           :  04/06/2008
*
*
* Description: HDI Workarounds to CDI Translation
*
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   sridharg  $$Date:   Jun 03 2008 14:14:00  $
*
******************************************************************************/
/*CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream*/
/*CQ=>ULive00667303 - SHIM 2.0:: Feature diversity changes related to User IO to be implemented in main stream */

#include "type.h"
#include "hditype.h"
#include "hdiusrio.h"
#include "fpindicator.h"
#include "shim_usrio_priv.h"
#include "shim_output.h"
#include "shim_spdif.h"

#define FP_INDICATOR_LED_COLOR_RED 2
#define FP_INDICATOR_LED_COLOR_GREEN 1

#define PACE_FP_POWER_LED 4

HDI_STATUS InstallationSetupLEDNotification(void);
HDI_STATUS getPollTimeOut(int *timeout);
HDI_STATUS getSpdifIndex(int *piIndex);
HDI_STATUS SHIMSetIndicatorState(FPIndicatorControl* Indicators, FPIndicatorCaps fpIndicatorCaps, LED_TYPE led, BOOLEAN  state,int *pNumIndicators);


HDI_STATUS InstallationSetupLEDNotification(void)
{
    HDI_STATUS retval = OK;
#ifdef BOOTUP_STANDBY_LED_NOTIFICATION
    retval = HDIActivateFrontPanelLED(STANDBY_LED,TRUE);
#endif
    return retval;
}

HDI_STATUS getPollTimeOut(int *timeout)
{
	#ifdef BISS_SCRAMBLING_SUPPORT
		*timeout = 500;                 /*to support BISS*/
	#else
		*timeout=-1;
	#endif
	return OK;
}

HDI_STATUS getSpdifIndex(int *piIndex)
{
#ifdef SHIM_CONFIG_DIGITAL_ATTENUATION_CONTROL
	if ((SHIM_CONFIG_DIGITAL_ATTENUATION_CONTROL == PARTIAL_VOLUME_CONTROL) &&
		(SHIM_CONFIG_NUM_SPDIF_DEVICES == 1 ))     /*this mcaro control volume on both HDMI/SPDIF*/
	{
		*piIndex=0;
	}
#else
		if(SHIM_CONFIG_NUM_SPDIF_DEVICES == 2)
	{
		*piIndex=1;
	}
#endif 
		return OK;
	
}

HDI_STATUS SHIMSetIndicatorState(FPIndicatorControl* Indicators, FPIndicatorCaps fpIndicatorCaps, LED_TYPE led, BOOLEAN  state,int *pNumIndicators)
{
#ifdef STANDBY_LED_CUSTOMIZATION_BHARATI
    if(state == TRUE)
    {
	Indicators[0].state = fpIndicatorCaps.numStates -1;
	Indicators[0].luminosity = fpIndicatorCaps.numLuminosities -1;
	if (led == STANDBY_LED)
	{
	    Indicators[1].indicatorIndex = PACE_FP_POWER_LED;
	    Indicators[1].state = 0;
	    Indicators[1].luminosity = 0;
	    numIndicators = 2;
	}
    }
    else
    {
	Indicators[0].state = 0;
	Indicators[0].luminosity = 0;
	if (led == STANDBY_LED)
	{
	    Indicators[1].indicatorIndex = PACE_FP_POWER_LED;
	    Indicators[1].state = fpIndicatorCaps.numStates -1;
	    Indicators[1].luminosity = fpIndicatorCaps.numLuminosities -1;
	    numIndicators = 2;
	}
    }
#else /* STANDBY_LED_CUSTOMIZATION_BHARATI */
#ifdef ADB_BOX
			if (led == STANDBY_LED)
			{
				if(state == TRUE)
				{
					Indicators[0].state = FP_INDICATOR_LED_COLOR_RED;  /* Red Colour */
					Indicators[0].luminosity = fpIndicatorCaps.numLuminosities-1;
				}
				else
				{
					Indicators[0].state = FP_INDICATOR_LED_COLOR_GREEN; /* Green Colour for Poweron */
					Indicators[0].luminosity = fpIndicatorCaps.numLuminosities-1;
				}
			}
			else
			{
				if(state == TRUE)
				{
					Indicators[0].state = FP_INDICATOR_LED_COLOR_GREEN; /* Green Colour */
					Indicators[0].luminosity = fpIndicatorCaps.numLuminosities-1;
				}
				else
				{
					Indicators[0].state = 0; /* Switch off led */
					Indicators[0].luminosity = 0;
				}
			}
#else  /* ADB_BOX */

			if (state == TRUE)
			{
				Indicators[0].state = fpIndicatorCaps.numStates -1;
				Indicators[0].luminosity = fpIndicatorCaps.numLuminosities -1;
#ifdef VIASAT_PVR
				if (led == STANDBY_LED)
				{
					Indicators[1].indicatorIndex = PACE_FP_POWER_LED;
					Indicators[1].state = 0;
					Indicators[1].luminosity = 0;
					*pNumIndicators = 2;
				}
#endif                    
			}
			else
			{
				Indicators[0].state = 0;
				Indicators[0].luminosity = 0;
#ifdef VIASAT_PVR
				if (led == STANDBY_LED)
				{
					Indicators[1].indicatorIndex = PACE_FP_POWER_LED;
					Indicators[1].state = fpIndicatorCaps.numStates -1;
					Indicators[1].luminosity = fpIndicatorCaps.numLuminosities -1;
					*pNumIndicators = 2;
				}
#endif
			}
#endif
#endif
         return OK;
}

