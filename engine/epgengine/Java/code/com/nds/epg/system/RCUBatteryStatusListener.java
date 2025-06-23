/* ***************************************************************************
*  Copyright (c) 2008  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Core EPG Engine 
*  Task/Module Name    :  com.nds.epg.System
*  File Name           :  RCUBatteryStatusListener.java
*  Author              :  Saravana
*  Originated          :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
package com.nds.epg.system;

/** Listener for battery related asynchronous notifications. The EPG needs to implement this interface */
public interface RCUBatteryStatusListener
{
	
	/**
		This method is invoked to notify that the battery status has changed.  
		Battery status can change in any of the following ways:
		1)The RCU battery(s) are low when isLowBattery is true

		2)The Low RCU battery(s) have been replaced when isLowBattery is false		

	*/	
	
	public abstract void rcuBatteryStatusChanged(boolean isLowBattery);

}