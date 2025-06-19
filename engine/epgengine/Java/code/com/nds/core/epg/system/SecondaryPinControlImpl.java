/* ******************************************************************************
 *           Copyright (c) 2009       : NDS - News Digital Systems             	*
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
 *  File Name           :  SecondaryPinControlImpl.java                  				*
 *  Author              :  Kalyanasundaram G                                          			*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interact with secondary Pin control data             *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.system;

import com.nds.epg.system.SecondaryPinControl;

/**
 * This class <code>SecondaryPinControl</code> provides an interface to access
 * the secondary pin control data with persistent memory.
 */
public class SecondaryPinControlImpl implements SecondaryPinControl {

	/**
	 * Secondary pin control NVRAM index
	 */
	private int pinControlID;

	public SecondaryPinControlImpl(final int pinControlID) {
		this.pinControlID = pinControlID;
	}

	/**
	 * verify the secondary password against with user entered password.
	 */
	public boolean verifyPassword(final byte[] userPassword) {
		return natVerifyPassword(this.pinControlID, userPassword);
	}

	/**
	 * Store the secondary password with STB persistent memory.
	 */
	public void setPassword(final byte[] password) {
		natSetPassword(this.pinControlID, password);
	}

	/**
	 * To check whether the NVRAM persistent the password is default
	 * password/user modified.
	 */
	public boolean isDefaultPassword() {
		boolean flag = false;
		flag = natIsDefaultPassword(this.pinControlID);
		return flag;
	}

	/**
	 * To enable/disable secondary pin control The application can use this
	 * interface to disable and resume the secondary pin control action.
	 */
	public void enablePinControl(final boolean enable) {
		natSetPinControlState(this.pinControlID, enable);
	}

	/**
	 * Get the secondary pin control state from nvram persistent memory.
	 */
	public boolean isPinControlEnabled() {
		return natGetPinControlState(this.pinControlID);
	}

	/**
	 * Native Function
	 */
	private static native boolean natVerifyPassword(int pinControlID,
			byte[] password);

	private static native int natSetPassword(int pinControlID, byte[] password);

	private static native boolean natIsDefaultPassword(int pinControlID);

	private static native int natSetPinControlState(int pinControlID,
			boolean enable);

	private static native boolean natGetPinControlState(int pinControlID);
}
