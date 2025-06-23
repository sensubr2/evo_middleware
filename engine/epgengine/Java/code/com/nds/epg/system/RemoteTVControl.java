/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  RemoteTVControl.java                   				*
 *  Author              :  Sujal Nalawade                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with RemoteTV Control settings		*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.3  $$Author:   sujaln  $$Date:   Jan 11 2008 18:08:58  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system;

public interface RemoteTVControl {

	/**
	 * Allows the application to enable the IR receiver (TV Link).
	 * 
	 * @param enabled
	 *            Enabled TRUE to enable TV Link, FALSE to disable.
	 * There is no commit required for RemoteTVControl settings.
	 */

	public abstract void enableRemoteTVControl(boolean enabled)
			throws ControlException;

	/**
	 * Method to know status of IR receiver
	 * 
	 * @return True if IR receiver is enabled, False if disabled.
	 */

	public abstract boolean isRemoteTVControlEnabled() throws ControlException;

	/**
	 * To snooze the battery change reminder, when the user presses the Yes key.
	 * It is the responsibility of the Application to remove the Low RCU battery message and icon when this method
	 * is called.
	 * @throws ControlException
	 */
	public abstract void snoozeLowBatteryStatusReminder() throws ControlException;

	/**
	 * Gets the current RCU battery status.
	 * @return one of the following in byte values
	 *			RCU_BATTERY_STATE_LOW          = 0
	 *			RCU_BATTERY_STATE_LOW_SNOOZED  = 1
	 *			RCU_BATTERY_STATE_FULL		   = 2
	 */
	public abstract byte getCurrentRCUBatteryStatus();

}
