//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_START]//
/* ******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  Switch Back                                          *
 *  Task/Module Name    :  com.nds.epg.playercontext                            *
 *  File Name           :  SwitchBackAttribute.java                             *
 *  Author              :  Kunal Kishor                                         *
 ********************************************************************************/
package com.nds.epg.playercontext;

import com.nds.epg.appbase.Locator;


/**
 * <code>SwitchBackAttribute</code> provides an class to the application to specify
 * the configuration required for Switch Back.<br> This interface should used only during 
 * ATTRIBUTE_TYPE_SWITCH_BACK for AddOnRequest#setAttributes method. 
 * 
 * @see PlayerContext#tune(Locator locator, TuneParams tuneParams, AddOnRequest addOnRequest)
 * @see AddOnRequest#setAttributes(int key, Object obj)
 * @see AddOnRequest#getAttributes(int key)
 * @see AddOnRequest#ATTRIBUTE_TYPE_SWITCH_BACK
 */

public class SwitchBackAttribute {

	/*
	 * Member to hold value of Service locator
	 */

	private Locator servLoc;

	/**
	 * Method to get switch back Service locator
	 * 
	 * <p>
	 * if the Application has not set any parameter , then it will return the
	 * null object
	 * </p>
	 * 
	 * @return Locator - of the original service
	 */

	public Locator getServiceLocator() {
		return servLoc;

	}

	/**
	 * Method to set Switch back service locator
	 * <p>
	 * Once the switch over happens, a timer runs. On its expiration, this
	 * locator is used to tune back and same is notified through
	 * {@link SwitchBackDataEvent#getServiceLocator()}
	 * </p>
	 * 
	 * @param Locator
	 *            - of the original service
	 * 
	 * @throws IllegalArgumentException
	 *             thrown if Locator Object is invalid.
	 */

	public void setServiceLocator(final Locator loc) throws IllegalArgumentException {
		if (loc == null) {
			throw new IllegalArgumentException();
		}

		this.servLoc = loc;
	}

}
//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_END]//