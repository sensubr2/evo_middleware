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
 *  File Name           :  LedCotrol.java                        				*
 *  Author              :  Satish Ambati                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with LED display control       	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.3  $$Author:   satisha  $$Date:   Apr 27 2007 18:05:42  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system;

import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;

/**
 * <p>
 * <code>LedDisplayControl</code> is an interface for managing the LED
 * display. On enabling the LED will be displayed with current time. Tuned
 * service Pseudo channel number is displayed when a tuning is sucessesfull.
 * This channel number display for a certain period of time, which is client
 * specific time.
 * </p>
 *  
 */
public interface LedDisplayControl {

	/**
	 * Display State Display blank.
	 */
	public static final short DISPLAY_BLANK = 0x0000;

	/**
	 * Display State Display channel number.
	 */
	public static final short DISPLAY_CHANNEL_NUM = 0x0001;

	/**
	 * Display State Display alphanumeric.
	 */
	public static final short DISPLAY_ALPHANUMERIC_NUM = 0x0002;

	/**
	 * Display State Display Current time.
	 */
	public static final short DISPLAY_CURRENT_TIME = 0x0003;

	/**
	 * notify Display State invalid state.
	 */
	public static final short INVALID_TRANSITION_STATE = 0x0004;

	/**
	 * @deprecated replaced by {@link #enable(boolean alignment)}<br>
	 *             This method is to enabel/disable the LED display.
	 * @param enableDisplay
	 *            <p>
	 *            TRUE - If LED has to display the current time & Tuned service
	 *            number.
	 *            </p>
	 *            <p>
	 *            FALSE - If to disable the LED display.
	 *            </p>
	 * @param alignment
	 *            Valid only if the first parameter is TRUE
	 *            <p>
	 *            0 - If LED has to display alignement as left to right.
	 *            </p>
	 *            <p>
	 *            1 - If LED has to display alignement as right to left.
	 *            </p>
	 *  
	 */

	public void enable(boolean enableDisplay, boolean alignment);

	/**
	 * To enabel/disable the LED display.
	 * 
	 * @param alignment
	 *            <p>
	 *            0 - If LED has to display alignement as left to right.
	 *            </p>
	 *            <p>
	 *            1 - If LED has to display alignement as right to left.
	 *            </p>
	 */
	public void enable(boolean alignment);

	/**
	 * To set the channel number of the tuned service on the LED.
	 * 
	 * @param serviceLocator
	 *            serviceLocator of the tuned service.
	 * @throws InvalidLocatorException
	 *             If invalid service locator is specified.
	 */
	public void setChannelNumber(Locator serviceLocator)
			throws InvalidLocatorException;

	/**
	 * To set the channel number of the tuned service on the LED, given the
	 * pseudo channel number.
	 * 
	 * @param pseudoChannelNumber
	 *            pseudo channel number should be less than 1000
	 * @throws InvalidParameterException
	 *             If channel number is less than 0
	 */
	public void setChannelNumber(int pseudoChannelNumber)
			throws InvalidParameterException;

	/**
	 * To set the AlphaNumeric value which user wants to set on the LED.
	 * 
	 * @param displaytString
	 *            Its a string that EPG want to display on Seven Segment Display
	 * @throws InvalidParameterException
	 *             If displaytString is NULL or timeOutTime is less than 0.
	 *  
	 */
	public void setAlphaNumericValue(String displaytString)
			throws InvalidParameterException;

	/**
	 * Sets the Front Panel Indicator Value, which will switch on or off the
	 * given Front Panel Indicator
	 * 
	 * @param byte
	 *            frontPanelIndicatorId , boolean glowChoice
	 * @return @throws
	 *         InvalidParameterException if front panel indicator id is less
	 *         than INDICATOR_MAIL (0) or greater than INDICATOR_REWIND (20).
	 * @see FrontPanelIndicatorType
	 */
	public void setFrontPanelIndicator(byte frontPanelIndicatorType,
			boolean onOff) throws InvalidParameterException;

	/**
	 * Sets the pending transition state and the time out time *
	 * 
	 * @param short
	 *            pending transition state,
	 * @param int
	 *            time out time
	 * @return @throws
	 *         InvalidParameterException if transition state is less than 0 or
	 *         time out time is less than 0.
	 */
	public void setTransitionState(short transitionState, int timeOutTime)
			throws InvalidParameterException;

	/**
	 * Sets the alphanumeric string to be displayed
	 * 
	 * @param String
	 *            alphanumeric string
	 * @return @throws
	 *         InvalidParameterException if the alphanumeric string is null.
	 */
	public void setAlphanumericTimeoutString(String alphanumericString)
			throws InvalidParameterException;

	/**
	 * Dispaly the Current time
	 * 
	 * @param void
	 * @return @throws
	 *         none
	 */
	public void displayCurrentTime();

	/**
	 * Dispaly Blank
	 * 
	 * @param void
	 * @return @throws
	 *         none
	 */

	public void displayBlank();
}

