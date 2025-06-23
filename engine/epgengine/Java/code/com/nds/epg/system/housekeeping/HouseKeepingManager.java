/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************/

package com.nds.epg.system.housekeeping;

import com.nds.core.FeatureNotSupportedException;
//[FEATURE_HOUSEKEEPING_START]//
import com.nds.core.epg.system.housekeeping.HouseKeepingManagerImpl;
//[FEATURE_HOUSEKEEPING_END]//

import com.nds.epg.appbase.InvalidParameterException;

/**
 * <code> HouseKeepingManager </code> class is a singleton which acts as a
 * controller for house keeping activities.
 * 
 */
public abstract class HouseKeepingManager {

	//[FEATURE_HOUSEKEEPING_START]//
	private static HouseKeepingManager _instance = new HouseKeepingManagerImpl();

	private static final boolean featureEnabled = true;

	//[FEATURE_HOUSEKEEPING_END]//

	/**
	 * this method returns the instance or concrete object of
	 * HouseKeepingManager class
	 * 
	 * @returns HouseKeepingManager instance
	 */
	public static HouseKeepingManager getInstance() {
		//[FEATURE_HOUSEKEEPING_START]//
		if (featureEnabled) {
			return _instance;
		} else
		//[FEATURE_HOUSEKEEPING_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_HOUSEKEEPING);
		}
	}

	/**
	 * This method gives the required house keeping activity instance or object.
	 * 
	 * @param int - activity Id defined in
	 *        {@link com.nds.epg.system.housekeeping.HouseKeepingActivity}
	 * @returns HouseKeepingActivity instance
	 * @throws {@link com.nds.epg.appbase.InvalidParameterException} for invalid
	 *         parameter passed.
	 */
	public abstract HouseKeepingActivity getActivity(int activityId)
			throws InvalidParameterException;

	/**
	 * This method cancels all the activities scheduled to run. This needs to be
	 * called by EPG only when they need to cancel all activities.
	 */
	public abstract void cancelAllActivities();

	/**
	 * This method registers for HouseKeepingActivityListener notifications.
	 * 
	 * @param HouseKeepingActivityListener
	 *            instance implemented by application
	 */
	public abstract void registerHouseKeepingActivityListener(
			HouseKeepingActivityListener listener);

	/**
	 * This method deregisters HouseKeepingActivityListener notifications.
	 * 
	 * @param HouseKeepingActivityListener
	 *            instance implemented by application
	 */
	public abstract void deregisterHouseKeepingActivityListener(
			HouseKeepingActivityListener listener);

	/**
	 * This method registers for HouseKeepingStateListener notifications.
	 * 
	 * @param HouseKeepingStateListener
	 *            instance implemented by application
	 */
	public abstract void registerHouseKeepingStateListener(
			HouseKeepingStateListener listener);

	/**
	 * This method deregisters HouseKeepingStateListener notifications.
	 * 
	 * @param HouseKeepingStateListener
	 *            instance implemented by application
	 */
	public abstract void deregisterHouseKeepingStateListener(
			HouseKeepingStateListener listener);

}
