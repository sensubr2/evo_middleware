/* ***************************************************************************
 *  Copyright (c) 2006  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.AppBase
 *  File Name           :  InvalidParameterException.java
 *  Author              :  Ramaraj Bijur
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.1  $$Author:   raghug  $$Date:   Apr 26 2006 18:35:36  $
 *
 ******************************************************************************/

package com.nds.epg.appbase;

import com.nds.buildconfig.BuildConfig;

/**
 * The <code>InvalidParameterException</code> exception is thrown when the
 * Parameter passed to a method is invalid.
 * 
 */
public class InvalidParameterException extends Exception {

	public static final int FEATURE_NOT_SUPPORTED = 127;

	/**
	 * Exception ID - Invalid Time
	 */
	public static final int INVALID_TIME = 2;

	/**
	 * Exception ID - Invalid Duration
	 */
	public static final int INVALID_DURATION = 3;

	/**
	 * Message ID representing the type of exception
	 */
	private long msgID;

	/**
	 * Constructs an InvalidParameterException object with the given message id
	 * 
	 * @param msgID
	 *            id of the exception
	 */
	public InvalidParameterException(final long msgID) {
		this.msgID = msgID;
	}

	/**
	 * Constructs an InvalidParameterException object with the given message id
	 * and the String message
	 * 
	 * @param msgID
	 *            id of the exception
	 * @param msg
	 *            string message
	 */
	public InvalidParameterException(final long msgID, final String msg) {
		super(msg);
		this.msgID = msgID;
	}

	/**
	 * Returns the message ID of the Exception
	 * 
	 * @return message ID
	 */
	public long getMessageId() {
		return msgID;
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
		String message = null;
		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {
			case INVALID_TIME:
				message = "Invalid time";
				break;
			case INVALID_DURATION:
				message = "Invalid Duration";
				break;
			case FEATURE_NOT_SUPPORTED:
				message = "Feature not supported";
				break;
			default:
				break;

			}
		}
		return message;
	}
}
