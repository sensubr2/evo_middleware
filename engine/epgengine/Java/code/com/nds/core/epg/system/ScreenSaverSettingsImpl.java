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
 *  Task/Module Name    :  com.nds.core.epg.system								*
 *  File Name           :  ScreenSaverSettingsImpl.java                   		*
 *  Author              :  VijayP                                          		*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Allows user to set & get Screen Saver settings.  	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification                                                           *
 *  -------------------------------------------------------                    	*
 *  $Revision:     $$Author:     $$Date:   		$ 								*
 *                                                                             	*
 ********************************************************************************/

package com.nds.core.epg.system;

import com.nds.epg.system.ScreenSaverSettings;

/**
 * <code> ScreenSaverSettings </code>Interface to control the Screensaver
 * settings.
 * <p>
 * This class provides APIs to retreive or change the screensaver settings.
 * </p>
 * 
 */

public class ScreenSaverSettingsImpl implements ScreenSaverSettings {

	/**
	 * Mask Constants
	 */
	private static final int COMMIT_NONE_MASK = 0x0000;

	private static final int COMMIT_SCREENSAVER_ENABLE_MASK = 0x0001;

	private static final int COMMIT_TIMEOUT_MASK = 0x0002;

	private static final int COMMIT_SCREENSAVER_TYPE_MASK = 0x0004;

	// Data Members

	/**
	 * To know whether Screen Saver is On / Off.
	 */

	private boolean isEnabled;

	/*
	 * Screensaver Timeout duration.
	 */
	private int timeoutDuration;

	/*
	 * Screensaver Type.
	 */
	private int screenSaverType;

	/**
	 * Commit Mask
	 */
	private int commitMask;

	/**
	 * Constructs a Screen Saver object
	 */
	public ScreenSaverSettingsImpl() {
		this.isEnabled = false;
		this.timeoutDuration = 0;
		this.screenSaverType = -1;
	}

	public boolean isScreenSaverEnabled() {
		return this.isEnabled;
	}

	public void enableScreenSaver(final boolean enable) {
		if (this.isEnabled != enable) {
			this.isEnabled = enable;
			commitMask |= COMMIT_SCREENSAVER_ENABLE_MASK;
		}
	}

	public int getTimeOut() {
		return this.timeoutDuration;
	}

	public void setTimeOut(final int duration) throws IllegalArgumentException {
		if (duration <= 0) {
			throw new IllegalArgumentException("Invalid duration.");
		}
		if (this.timeoutDuration != duration) {
			this.timeoutDuration = duration;
			commitMask |= COMMIT_TIMEOUT_MASK;
		}
	}

	public int getType() {
		return this.screenSaverType;
	}

	public void setType(final int type) throws IllegalArgumentException {
		if (type < 0) {
			throw new IllegalArgumentException("Invalid Screensaver Type.");
		}
		if (this.screenSaverType != type) {
			this.screenSaverType = type;
			commitMask |= COMMIT_SCREENSAVER_TYPE_MASK;
		}
	}

	public int getCommitMask() {
		return commitMask;
	}

	/**
	 * Used to clear the commitMask. This method should be called once the
	 * setScreenSaverSettings() method is called.
	 */
	public void clearCommitMask() {
		commitMask = COMMIT_NONE_MASK;
	}

}
