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
 *  File Name           :  AutoStandbyControlImpl.java                   				*
 *  Author              :  Anbalagan R                                          	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Implementation to deal with Auto standby control settings	    *
 *  					  					                                	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   pramodk  $$Date:   Jan 20 2008 16:14:34  $ 	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_AUTO_STANDBY_START]//
package com.nds.core.epg.system;

import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.AutoStandbyControl;

/**
 * <code>AutoStandbyControlImpl</code> is the implementation of the
 * <code>AutoStandbyControl</code> abstract class
 * 
 */
public class AutoStandbyControlImpl implements AutoStandbyControl {

	/**
	 * Auto standby mode operating period start time
	 */
	private String operatingStartTime;

	/**
	 * Auto standby mode operating period end time
	 */
	private String operatingEndTime;

	/**
	 * Auto standby mode Enable/Disable
	 */
	private int autoStandbyMode;

	/**
	 * Auto standby warning period
	 */
	private int warningPeriod;

	/**
	 * Auto standby inactive time period
	 */
	private int inactivePeriod;

	/**
	 * Constructs an <code>AutoStandbyControlImpl</code> object
	 */
	public AutoStandbyControlImpl() {
		/* Initialise attributes to default values */
		autoStandbyMode = JNI.ERROR;
		warningPeriod = JNI.ERROR;
		inactivePeriod = JNI.ERROR;
		operatingStartTime = null;
		operatingEndTime = null;
	}

	/**
	 * Enable/Disable the Auto standby mode
	 * 
	 * @param enable
	 *            Boolean flag to indicate whether the Auto standby mode should
	 *            be enable or disabled.
	 */
	public void setAutoStandbyMode(final byte mode) {
		autoStandbyMode = mode;
	}

	/**
	 * Gets the Auto standby mode.
	 * 
	 * @return <CODE>true</CODE> if Auto standby mode is enabled
	 */
	public byte getAutoStandbyMode() {
		return (byte) autoStandbyMode;
	}

	/**
	 * Sets the Auto standby operating period start time
	 * 
	 * @param startTime
	 *            The Auto standby operating period start time in hours:minutes
	 *            format, e.g: 9:30 PM should be represented by a sring "2130
	 * 
	 * @throws InvalidParameterException
	 *             if the start time is invalid
	 */
	public void setOperatingPeriodStartTime(final String startTime)
			throws InvalidParameterException {

		if (startTime == null) {
			throw new InvalidParameterException(0, "Invalid start time");
		}

		this.operatingStartTime = startTime;
	}

	/**
	 * Gets the Auto standby operating period start time
	 * 
	 * @return Auto standby operating period start time in hours:minute format,
	 *         e.g: 9:30 PM is represented by a string "2130"
	 * 
	 */
	public String getOperatingPeriodStartTime() {
		return operatingStartTime;
	}

	/**
	 * Sets the Auto standby operating period end time
	 * 
	 * @param endTime
	 *            The Auto standby operating period end time in hours:minute
	 *            format, e.g: 06:00 AM should be represented by a string "0600"
	 * 
	 * @throws InvalidParameterException
	 *             if the end time is invalid
	 */
	public void setOperatingPeriodEndTime(final String endTime)
			throws InvalidParameterException {

		if (endTime == null) {
			throw new InvalidParameterException(0, "Invalid end time");
		}

		this.operatingEndTime = endTime;
	}

	/**
	 * Gets the Auto standby operating period end time
	 * 
	 * @return Auto standby operating period end time in hours:minute format,
	 *         e.g: 6:00 PM is represented by a string "0600"
	 */
	public String getOperatingPeriodEndTime() {
		return operatingEndTime;
	}

	/**
	 * Sets the Auto standby inactivity time period. If the STB is continuously
	 * idle (with out user interaction) for this time period, the engine will
	 * give warning notification to EPG
	 * 
	 * @param timePeriod
	 *            The time duration in minutes e.g: 02:30 hours should be
	 *            represented in minutes as an integer value 150
	 * 
	 * @throws InvalidParameterException
	 *             if the end time is invalid
	 */
	public void setInactivityTimePeriod(final int timePeriodInMinutes)
			throws InvalidParameterException {

		if (timePeriodInMinutes == 0) {
			throw new InvalidParameterException(0, "Invalid inactive time");
		}

		this.inactivePeriod = timePeriodInMinutes;
	}

	/**
	 * Gets the Auto standby operating period end time
	 * 
	 * @return Auto standby timer notification time period in terms of seconds,
	 *         e.g: 2:00 hours is represented in minutes as an integer value 120
	 */
	public int getInactivityTimePeriod() {
		return inactivePeriod;
	}

	/**
	 * Sets the Auto standby warning period, that is the time interval for
	 * warning notification in prior to entering Auto standby mode.
	 * 
	 * @param warningPeriod
	 *            The warning time duration in minutes, the range is 0 ~ 60
	 * 
	 * @throws InvalidParameterException
	 *             if the warning time period is invalid
	 */
	public void setWarningPeriod(final byte warningPeriod)
			throws InvalidParameterException {

		if (warningPeriod < 0 || warningPeriod > 60) {
			throw new InvalidParameterException(0, "Invalid warning time");
		}

		this.warningPeriod = warningPeriod;
	}

	/**
	 * Gets the Auto standby timer warning period in minutes
	 * 
	 * @return Auto standby timer warning time period in minutes, the range is
	 *         1~60
	 */
	public byte getWarningPeriod() {
		return (byte) warningPeriod;
	}

}
//[FEATURE_AUTO_STANDBY_END]//
