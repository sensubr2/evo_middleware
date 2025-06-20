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
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.cam										*
 *  File Name           :  CAMException.java      								*
 *  Author              :  Latish Gianchandani									*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Exception Class for CAM related exceptions			*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   barathirajab  $$Date:   Apr 30 2007 18:36:32  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard.cam;

import com.nds.buildconfig.BuildConfig;

/**
 * This exception is thrown, whenever the CAM related operations to be performed
 * are unsuccessful.
 */

public class CAMException extends Exception {
	/**
	 * CAM List creation failed.
	 */
	public static final int CAM_LIST_CREATION_FAILED = 1;

	/**
	 * CAM info not available.
	 */
	public static final int CAM_INFO_NOT_AVAILABLE = 2;

	/**
	 * CAM message get failed.
	 */
	public static final int CAM_MESSAGE_GET_FAILED = 3;

	/**
	 * CAM message request failed.
	 */
	public static final int CAM_MESSAGE_REQUEST_FAILED = 4;

	/**
	 * CAM message destroy failed.
	 */
	public static final int CAM_MESSAGE_DESTROY_FAILED = 5;

	/**
	 * Failed to set the response for a CAM Message.
	 */
	public static final int CAM_MESSAGE_RESPONSE_FAILED = 6;

	public static final int FEATURE_NOT_SUPPORTED = 127;

	/**
	 * Exception ID
	 */
	private int exceptionID;

	/**
	 * Constructs a CAM Exception object
	 */
	public CAMException() {
		super();
	}

	/**
	 * Constructs a CAM Exception object, with the given identifier and message
	 * 
	 * @param exceptionId
	 * @param message
	 */
	public CAMException(final int exceptionId, final String message) {
		super(message);
		this.exceptionID = exceptionId;
	}

	/**
	 * Constructs a CAM Exception object, with the given identifier
	 * 
	 * @param exceptionId
	 */
	public CAMException(final int exceptionId) {
		super(getMessage(exceptionId));
		this.exceptionID = exceptionId;
	}

	/**
	 * Gets the Id of the exception that was thrown
	 * 
	 * @return int Exception identifier
	 */
	public int getExceptionId() {
		return this.exceptionID;
	}

	/**
	 * Gets the reason for the message in String
	 * 
	 * @param exceptionID
	 *            exception identifier
	 * 
	 * @return String message
	 */
	public static String getMessage(final int exceptionID) {

		String message = null;

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {

			case CAM_LIST_CREATION_FAILED:
				message = "Failed to Create CAM List";
				break;

			case CAM_INFO_NOT_AVAILABLE:
				message = "CAM Info not available";
				break;

			case CAM_MESSAGE_GET_FAILED:
				message = "Fetching of CAM Message failed";
				break;

			case CAM_MESSAGE_REQUEST_FAILED:
				message = "Request for CAM Message unsuccessful";
				break;

			case CAM_MESSAGE_DESTROY_FAILED:
				message = "Removing of CAM Message unsucessful";
				break;

			case CAM_MESSAGE_RESPONSE_FAILED:
				message = "Failed to set the response for a CAM Message";
				break;

			case FEATURE_NOT_SUPPORTED:
				message = "Feature Not supported";
				break;

			default:
				message = "Unrecognised exception";
			}
		}
		
		return message;
	}
}
