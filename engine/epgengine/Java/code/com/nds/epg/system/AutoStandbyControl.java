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
 *  File Name           :  AutoStandbyControl.java                   				*
 *  Author              :  Anbalagan R                                          	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with Auto standby control settings	    *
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
package com.nds.epg.system;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * The AutoStandbyControl provides an interface to enable and disable the Auto standby mode, and to confitures
 * the Auto standby settings.
 */
public interface AutoStandbyControl {

	/**
	 * Auto standby mode enabled.
	 */
	public static final byte MODE_DISABLE = 0;

	/**
	 * Auto standby mode disabled.
	 */
	public static final byte MODE_ENABLE = 1;

	/**
	 * Enable or Disable the Auto standby mode. 
	 * 
	 * @param mode
	 * 			MODE_ENABLE - to enable
	 
	*			MODE_DISABLE - to disable
	 */
	public abstract void setAutoStandbyMode(byte mode);

	/**
	 * Gets the Auto standby mode.
	 * 
	 * @return
	 * 			MODE_ENABLE if Auto standby mode is enabled
	 *			MODE_DISABLE if Auto Standby Mode is disabled.
	 *
	 */
	public abstract byte getAutoStandbyMode();
	
	/**
	 * Sets the Auto standby operating period start time
	 *
	 * <p>
	 * <strong>NOTE:</strong> Maximum operating period(i.e. difference between
	 * inactivity start time and inactivity end time) that can be entered by
	 * user is 23:59 i.e. 1 minute less than 24 hours. Hence value other than
	 * this will be treated as window period less than 24 hours.
	 * </p>
	 *
	 * @param startTime
	 * 			The start time in hours:minute format, e.g: 9:30 PM should be represented by the string "2130"
	 * 
	 * @throws InvalidParameterException
	 * 			if the start time is invalid 
	 */
	public abstract void setOperatingPeriodStartTime(String startTime) throws InvalidParameterException;
	
	/**
	 * Gets the Auto standby operating period start time
	 *  
	 * @return
	 * 			Auto standby operating period start time in hours:minute format, e.g: 9:30 PM is represented by the string "2130"
	 * 
	 */
	public abstract String getOperatingPeriodStartTime();

	/**
	 * Sets the Auto standby operating period end time
	 *
	 * <p>
	 * <strong>NOTE:</strong> Maximum operating period(i.e. difference between
	 * inactivity start time and inactivity end time) that can be entered by
	 * user is 23:59 i.e. 1 minute less than 24 hours. Hence value other than
	 * this will be treated as window period less than 24 hours.
	 * </p>
	 *
	 * @param endTime
	 * 			The end time in hours:minute format, e.g: 06:00 AM should be represented by the string "0600"
	 * 
	 * @throws InvalidParameterException
	 * 			if the end time is invalid 
	 */
	public abstract void setOperatingPeriodEndTime(String endTime) throws InvalidParameterException;
	
	/**
	 * Gets the Auto standby operating period end time
	 *  
	 * @return
	 * 			Auto standby operating period end time in hours:minute format, e.g: 06:00 PM is represented by the string "0600"
	 */
	public abstract String getOperatingPeriodEndTime();

	/**
	 * Sets the Auto standby inactivity time period. If the STB is continuously idle (with out user interaction) for this time period,
	 * the engine will give warning notification to EPG
	 * 
	 * @param timePeriod
	 * 			The time duration in minutes, it should fall between the valid time range 02:00 to 05:00 hours
	 *			e.g: 02:30 hours should be represented in minutes as an integer value 150
	 * 
	 * @throws InvalidParameterException
	 * 			if the end time is invalid 
	 */
	public abstract void setInactivityTimePeriod(int timePeriodInMinutes) throws InvalidParameterException;
	
	/**
	 * Gets the Auto standby operating period end time
	 *  
	 * @return
	 * 			Auto standby timer notification time period in hours:minutes format, e.g: 2:00 hours is represented as 0200
	 */
	public abstract int getInactivityTimePeriod();

	/**
	 * Sets the Auto standby warning period, that is the time interval for warning notification in prior to entering Auto standby mode.
	 * 
	 * @param warningPeriod
	 * 			The warning time duration in minutes, the range is 1 ~ 60
	 * 
	 * @throws InvalidParameterException
	 * 			if the warning time period is invalid 
	 */
	public abstract void setWarningPeriod(byte warningPeriod) throws InvalidParameterException;
	
	/**
	 * Gets the Auto standby timer warning period in minutes
	 *  
	 * @return
	 * 			Auto standby timer warning time period in minutes, the range is 1~60
	 */
	public abstract byte getWarningPeriod();

}
