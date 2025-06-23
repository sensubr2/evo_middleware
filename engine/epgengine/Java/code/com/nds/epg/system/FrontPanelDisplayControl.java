/* ******************************************************************************
 *           Copyright (c) 2009       : NDS - News Digital Systems                      *
 *                                                                                      *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L                       *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.                *
 * without whose prior written permission its contents must not be published,           *
 * adapted or reproduced in any form or disclosed or issued to any third party.         *
 ********************************************************************************
 *                                                                                      *
 *  Project Name            :  VMEngine                                                 *
 *  Task/Module Name        :  com.nds.epg.system                                       *
 *  File Name               :  FrontPanelDisplayControl.java                            *
 *  Author                  :  Kalyanasundaram G                                        *
 *  Originated              :                                                           *
 *                                                                                      *
 *  Description             :  Interface to deal with front display control             *
 *                                                                                      *
 ********************************************************************************
 *                                                                                      *
 *  Last Modification  (Ref. PVCS for Modification History)                             *
 *  -------------------------------------------------------                             *
 *                                                                                      *
 ****************************************************************************** */

package com.nds.epg.system;

import com.nds.epg.appbase.InvalidParameterException;

import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * <p>
 * <code>FrontPanelDisplayControl</code> is an interface for managing the front
 * display control. Depends on the front panel type and low level layer support,
 * some of the functionality wont work.In this case, that corresponding
 * functional method will thrown respective exception.
 * </p>
 *
 */
public interface FrontPanelDisplayControl {

    /**
     * Display State Display blank.
     */
    public static final int DISPLAY_BLANK = 0x0000;
    /**
     * Display State Display Current time.
     */
    public static final int DISPLAY_CURRENT_TIME = 0x0001;
    /**
     * Display State Display alphanumeric.
     */
    public static final int DISPLAY_ALPHANUMERIC_NUM = 0x0002;
    /**
     * Display text and current time.
     */
    public static final int DISPLAY_TEXT_AND_CUR_TIME = 0x0003;
    /**
     * notify Display State invalid state.
     */
    public static final int INVALID_TRANSITION_STATE = 0x0004;


    /**
     * Display left alignment.
     */
    public static final int ALIGN_LEFT = 0x0001;
    /**
     * Display right alignment.
     */
    public static final int ALIGN_CENTRE = 0x0002;
    /**
     * Display centre alignment.
     */
    public static final int ALIGN_RIGHT = 0x0003;

    /**
     * Time display format
     */
    public static final int HOUR_12 = 0x0000;

    /**
     * Time display format
     */
    public static final int HOUR_24 = 0x0001;

    /**
     * To set display alignment.
     *
     * This API should be called only for Front Panel Type VFD_DISPLAY_CONTROL.
     * If this API is called for any other Front Panel Type, it will not do
     * anything.
     *
     * @param alignment
     *            <p>
     *            ALIGN_LEFT
     *            </p>
     *            <p>
     *            ALIGN_RIGHT
     *            </p>
     *            <p>
     *            ALIGN_CENTRE
     *            </p>
     */
    public void setAlignment(int alignment) throws FrontPanelDisplayException;

    /**
     * To set the AlphaNumeric value which user wants to set on the front panel.
     *
     * @param displaytString
     *            Its a string that EPG want to display on front panel
     * @throws InvalidParameterException
     *             If displaytString is NULL.
     * @throws FrontPanelDisplayException
     *             If front panel device does not support this functionality.
     */
    public void displayAlphaNumericString(String displaytString)
            throws InvalidParameterException, FrontPanelDisplayException;

    /**
     * Sets the Front Panel Indicator Value, which will switch on or off the
     * given Front Panel Indicator
     *
     * @param frontPanelIndicatorType
     *            frontPanelIndicatorId
     * @param onOff
     *            glowChoice
     * @throws InvalidParameterException
     *             if front panel indicator id is less than INDICATOR_MAIL (0)
     *             or greater than INDICATOR_REWIND (20).
     * @throws FrontPanelDisplayException
     *             If front panel device does not support this functionality.
     * @see FrontPanelIndicatorType
     */
    public void setFrontPanelIndicator(byte frontPanelIndicatorType,
            boolean onOff) throws InvalidParameterException,
            FrontPanelDisplayException;

    /**
     * Sets the pending transition state and the time out time *
     *
     * @param transitionState
     *            pending transition state,
     * @param timeOutTime
     *            time out time
     * @throws InvalidParameterException
     *             if transition state is less than DISPLAY_BLANK(0) or
     *             transition state is greater than or equals to
     *             INVALID_TRANSITION_STATE(3) or time out time is less than 0.
     * @throws FrontPanelDisplayException
     *             If front panel device does not support this functionality.
     */
    public void setTransitionState(int transitionState, int timeOutTime)
            throws InvalidParameterException, FrontPanelDisplayException;

    /**
     * Sets the alphanumeric string to be displayed
     *
     * @param alphanumericString
     *            alphanumeric string
     * @throws InvalidParameterException
     *             if the alphanumeric string is null.
     * @throws FrontPanelDisplayException
     *             If front panel device does not support this functionality.
     */
    public void setAlphanumericTimeoutString(String alphanumericString)
            throws InvalidParameterException, FrontPanelDisplayException;

    /**
     * Display the Current time
     * <p>
     * HOUR_12
     * </p>
     * <p>
     * HOUR_24
     * </p>
     *
     * @throws FrontPanelDisplayException
     *             If front panel device does not support this functionality.
     */
    public void displayCurrentTime(int timeFormat)
            throws FrontPanelDisplayException;

    /**
     * Display Blank
     */
    public void displayBlank();

    /**
     * Register listener for notify the transition state change notification.
     */
    public void registerFrontPanelTransitionStateListener(
            FrontPanelTransitionStateListener listener);

    /**
     * De register the transition state listener .
     */
    public void deRegisterFrontPanelTransitionStateListener(
            FrontPanelTransitionStateListener listener);

    /**
     * Displays the given items on the front panel display. If a text item and time items
     * are given then both are displayed simultaneously.
     * For SSD, displaying more than an item dosen't make sense. So if multiple
     * items passed then only the last item would be considered as the sole item
     * to be displayed.
     *
     * @param item
     *            array of front panel display item objects
     * @throws IllegalArgumentException
     *             if item is null or
     *             if alignments for more than an item are same or
     *             if types for more than an item are same
     * @throws FrontPanelDisplayException
     *             If front panel device does not support this functionality.
     */
    public void displayItems (FrontPanelDisplayItem item[])
            throws IllegalArgumentException, FrontPanelDisplayException;
    
	/**
	 * Method to get the front panel display. If the front panel display is
	 * enabled then the luminosity/intensity of the front panel is changed 
     	 * to Y% in standby. If the front panel display is disabled then  the 
	 * front panel display is switched off in standby. Currently this is 
	 * supported only for seven segment display.
	 * 
	 * @return true/false. 
    	 *             If nvram read fails, the configuration set by the client will be read.
	 * @throws FrontPanelDisplayException
	 *             If the standby setting is not supported for the front panel
	 *             display.
	 */
	public boolean isStandbyDisplayEnabled() throws FrontPanelDisplayException;

	/**
	 * Method to set the front panel display. If the front panel display is
	 * enabled then the front panel display is enabled and luminosity of the
	 * front panel is changed to Y% in standby. If the front panel display is
	 * disable then the front panel display is switched off in standby.
	 * Currently this is supported only for seven segment display.
	 * 
	 * @param true/false
	 * @return void
	 * @throws FrontPanelDisplayException
	 *             If the standby setting is not supported for the front panel
	 *             display. supported.
	 * @throws PersistentStoreException
	 *             If the NVRAM operation failed.
	 */
	public void setStandbyDisplayStatus(boolean enable)
			throws FrontPanelDisplayException, PersistentStoreException;   
    
}
