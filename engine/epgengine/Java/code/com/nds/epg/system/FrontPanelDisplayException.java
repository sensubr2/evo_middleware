/* ******************************************************************************
 *           Copyright (c) 2009       : NDS - News Digital Systems             		*
 *                                                                             					*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              			*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             					*
 *  Project Name          :  VMEngine                                            			*
 *  Task/Module Name  :  com.nds.epg.system								*
 *  File Name           	:  FrontPanelDisplayException.java 		     			*
 *  Author              	:  Kalyanasundaram G                                       		*
 *  Originated          	:									                  	*
 *                                                                             					*
 *  Description         	:  Interface to front panel display exception          		*
 *                                                                             					*
 ********************************************************************************
 *                                                                             					*
 *  Last Modification  (Ref. PVCS for Modification History)                    		*
 *  -------------------------------------------------------                *
 *                                                                             					*
 ****************************************************************************** */

package com.nds.epg.system;

import com.nds.buildconfig.BuildConfig;

/**
 * This exception is thrown, whenever the front panel control failed to
 * display the data on front panel. In this case, those respective action may not be 
 * supported in low level layer.
 */

public class FrontPanelDisplayException extends Exception {

	/**
	 * Channel number display problem
	 */
	public static final int CHANNEL_NUMBER_DISPLAY_FAILED = 1;

	/**
	 * Alpha numeric string display problem
	 */
	public static final int ALPHA_NUMERIC_STRING_DISPLAY_FAILED = 2;

	/**
	 * Front panel indicator display problem
	 */
	public static final int FRONT_PANEL_INDICATOR_DISPLAY_FAILED = 3;

	/**
	 * Current date and time display problem
	 */
	public static final int CURRENT_TIME_DISPLAY_FAILED = 4;

	/**
	 * Alpha numeric time out string display problem.
	 */
	public static final int ALPHA_NUMERIC_TIME_OUT_STRING_DISPLAY_FAILED = 5;

	/**
	 * Transition state modification problem 
	 */
	public static final int TRANSITION_STATE_FAILED = 6;
	
	/**
	 * Item display failed 
	 */
	public static final int ITEM_DISPLAY_FAILED = 7;


	/**
	 * Exception ID
	 */
	private int exceptionID;


	/**
	 * Constructs a VideoGuard Exception object
	 */
	public FrontPanelDisplayException() {
		super();
	}

	/**
	 * Constructs a VideoGuard Exception object, with the given identifier and
	 * message
	 * 
	 * @param exceptionId
	 * @param message
	 */
	public FrontPanelDisplayException(final int exceptionId, final String message) {
		super(message);
		this.exceptionID 	= exceptionId;
	}

	/**
	 * Constructs a VideoGuard Exception object, with the given identifier
	 * 
	 * @param exceptionId
	 */
	public FrontPanelDisplayException(final int exceptionId){
		super(getMessage(exceptionId));
		this.exceptionID 	= exceptionId;
	}

	/**
	 * Gets the Exception Id of the exception that was thrown
	 * 
	 * @return integer identifier
	 */
	public int getExceptionId() {
		return this.exceptionID;
	}


	/**
	 * Gets the error message of the id specified
	 * 
	 * @param exceptionID
	 *            exception identifier
	 * 
	 * @return String message
	 */
	public static String getMessage(final int exceptionID) {

		String message 			= null;

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {

			case CHANNEL_NUMBER_DISPLAY_FAILED:
				message = "Unable to display the channel number";
				break;

			case ALPHA_NUMERIC_STRING_DISPLAY_FAILED:
				message = "Unable to display the alpha numeric string";
				break;

			case FRONT_PANEL_INDICATOR_DISPLAY_FAILED:
				message = "Display front panel indicator failed";
				break;

			case CURRENT_TIME_DISPLAY_FAILED:
				message = "Display current time failed";
				break;

			case ALPHA_NUMERIC_TIME_OUT_STRING_DISPLAY_FAILED:
				message = "Unable to display the time out string";
				break;

			case TRANSITION_STATE_FAILED:
				message = "Change transition failed";
				break;

			default:
				message = "Unrecognised exception";
			}
		}

		return (message);
	}
}


