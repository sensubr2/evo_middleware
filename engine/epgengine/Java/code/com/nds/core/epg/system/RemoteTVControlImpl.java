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

package com.nds.core.epg.system;

import com.nds.epg.appbase.JNI;
import com.nds.epg.system.ControlException;
import com.nds.epg.system.RemoteTVControl;
import com.nds.core.FeatureNotSupportedException;

public class RemoteTVControlImpl implements RemoteTVControl {

	public static final boolean featureEnabled = true;

	/**
	 * Allows the application to enable the IR receiver (TV Link).
	 * 
	 * @param enabled
	 *            Enabled TRUE to enable TV Link, FALSE to disable. There is no
	 *            commit required for RemoteTVControl settings.
	 */

	public void enableRemoteTVControl(final boolean enabled)
			throws ControlException {
		int ret = JNI.ERROR;
		ret = natEnableRemoteTVControl(enabled);

		if (ret != JNI.OK) {
			throw new ControlException(ControlException.SET_OPERATION_FAILED,
					"SET_OPERATION_FAILED");
		}
	}

	/**
	 * Method to know status of IR receiver
	 * 
	 * @return True if IR receiver is enabled, False if disabled.
	 */

	public boolean isRemoteTVControlEnabled() throws ControlException {
		int ret = JNI.ERROR;
		boolean irReceiverStatus = false;

		ret = natIsRemoteTVControlEnabled();
		if (ret < JNI.OK) {
			throw new ControlException(ControlException.GET_OPERATION_FAILED,
					"GET_OPERATION_FAILED");
		}
		irReceiverStatus = ret > 0 ? true : false;
		return irReceiverStatus;
	}

	/*
	 * See com.nds.epg.system.RemoteTVControl# for more information
	 */
	public void snoozeLowBatteryStatusReminder() throws ControlException {
		//[FEATURE_RCU_LOW_BATTERY_START]//
		if (featureEnabled) {
			if (natSnoozeLowBatteryStatusReminder() != JNI.OK) {
				throw new ControlException(ControlException.SET_TIMER_FAILED);
			}
		} else
		//[FEATURE_RCU_LOW_BATTERY_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_RCU_LOW_BATTERY);
		}
	}

	/*
	 * See com.nds.epg.system.RemoteTVControl# for more information
	 */
	public byte getCurrentRCUBatteryStatus() {
		//[FEATURE_RCU_LOW_BATTERY_START]//
		if (featureEnabled) {
			return natGetCurrentRCUBatteryStatus();
		} else
		//[FEATURE_RCU_LOW_BATTERY_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_RCU_LOW_BATTERY);
		}

	}

	private static native int natEnableRemoteTVControl(boolean enabled);

	private static native int natIsRemoteTVControlEnabled();

	//[FEATURE_RCU_LOW_BATTERY_START]//
	private static native int natSnoozeLowBatteryStatusReminder();

	private static native byte natGetCurrentRCUBatteryStatus();
	//[FEATURE_RCU_LOW_BATTERY_END]//

}
