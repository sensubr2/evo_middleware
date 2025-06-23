/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.moca
 *  File Name           :  MoCAManager.java
 *  Author              :  LakshmiShama
 *  Originated          :
 *
 *************************************************************************************/

package com.nds.epg.moca;
import com.nds.core.epg.moca.MoCAManagerImpl;
/**
 * The <code>MoCAManager</code> is a Singleton class that is the central point
 * for controlling the MoCA Settings and Diagnostics It provides with an
 * interface to get and set the Objects from/to the persistent store.
 *
 */
public abstract class MoCAManager {

	private static MoCAManager _Instance = null;

	/**
	 * Method to get the MoCAManager instance.
	 * 
	 * @return MoCAManager Returns the MoCAManager instance
	 */
	public static MoCAManager getInstance() {
		if (_Instance == null) {
			_Instance = new MoCAManagerImpl();
		}
		return _Instance;
	}

	/**
	 * Method to get the Activation Status of MoCA Network
	 * @return true if MoCA Network is Activated
	 * @throws MoCAException: MOCA_GET_OPERATION_FAILED
	 *             Requested information is not available.
	 */
	public abstract boolean getActivationStatus() throws MoCAException;

	/**
	 * Get MoCA Settings information
	 *
	 * @return the MoCASettings object
	 * @throws MoCAException: MOCA_GET_OPERATION_FAILED
	 *             Requested MoCA information is not available.
	 */
	public abstract MoCASettings getSettings() throws MoCAException;

	/**
	 * Set MoCA Settings information
	 *
	 * @return status
	 * @throws IllegalArgumentException
	 *             if the MoCASettings object is null
	 * @throws MoCAException: MOCA_SET_OPERATION_FAILED
	 *             Requested MoCA information is not available.
	 */
	public abstract void setSettings(MoCASettings mocaSettings) throws MoCAException;

	/**
	 * Disable MoCA Network
	 *
	 * @return status
	 * @throws MoCAException: MOCA_DEACTIVATION_FAILED
	 *             Disabling Failed.
	 */
	public abstract void disableNetwork() throws MoCAException;

	/**
	 * Activate MoCA Network
	 *
	 * @return status
	 * @throws MoCAException: MOCA_ACTIVATION_FAILED
	 *             Activation Failed.
	 */
	public abstract void activateNetwork() throws MoCAException;

	/**
	 * Reset the MoCA Network
	 * 
	 * @throws MoCAException: RESET_FAILED
	 *             Reset Failed
	 */
	public abstract void resetNetwork() throws MoCAException;

	/**
	 * Method to add listener to receive MoCA Device Status related events.
	 *
	 * @param listener
	 * @see com.nds.epg.moca.MoCADeviceStatusListener
	 *
	 * @exception IllegalArgumentException
	 *                if listener object is null.
	 */
	public abstract void addDeviceStatusListener(int eventMask, MoCADeviceStatusListener listener);

	/**
	 * Method to remove listener
	 *
	 * @param listener
	 * @see com.nds.epg.moca.MoCADeviceStatusListener
	 *
	 * @exception IllegalArgumentException
	 *                if listener object is null.
	 */
	public abstract void removeDeviceStatusListener(MoCADeviceStatusListener listener);

}
