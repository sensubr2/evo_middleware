/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :
 *  Task/Module Name    :  com.nds.epg.videoguard
 *  File Name           :  InvalidFilterException.java
 *  Author              :  Raghu G
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   baskara  $$Date:   Jul 02 2007 14:38:20  $
 *
 ******************************************************************************/

package com.nds.epg.user;

import com.nds.buildconfig.BuildConfig;

/**
 * This exception is thrown, when the user performs an operation with the
 * invalid filter, or when the user requested operation was not carried out
 * successfully.
 */
public class InvalidFilterException extends Exception {

	/**
	 * Invalid Filter used to perform the operation
	 */
	public static final int INVALID_FILTER_TYPE = 1;

	/**
	 * Operation was unable to be carried out
	 */
	public static final int OPERATION_FAILED = 2;

	/**
	 * operation not allowed for this user
	 */
	public static final int OPERATION_NOT_ALLOWED_FOR_THIS_USER = 3;

	/**
	 * Exception ID
	 */
	private int exceptionID;

	/**
	 * Constructs a InvalidFilterException object
	 */
	public InvalidFilterException() {
		super();
	}

	/**
	 * Constructs an InvalidFilterException object, with the given identifier
	 * and message
	 *
	 * @param exceptionId
	 *            int dentifier corresponding to the exception
	 * @param message
	 *			  string identifier corresponding to the exception
	 *
	 */
	public InvalidFilterException(final int exceptionId, final String message) {
		super(message);
		this.exceptionID = exceptionId;
	}

	/**
	 * Constructs a InvalidFilterException object, with the given identifier
	 *
	 * @param exceptionId
	 *			int identifier corresponding to the exception
	 *
	 */
	public InvalidFilterException(final int exceptionId) {
		super(getMessage(exceptionId));
		this.exceptionID = exceptionId;
	}

	/**
	 * Gets the Exception Id of the exception that was thrown
	 *
	 * @return int identifier corresponding to the exception
	 */
	public int getExceptionId() {
		return this.exceptionID;
	}

	/**
	 * Gets the reason for the message in String
	 *
	 * @param exceptionID
	 *            int identifier corresponding to the exception
	 *
	 * @return String message
	 *			  string identifier corresponding to the exception
	 *
	 */
	public static String getMessage(final int exceptionID) {

		String message = null;

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {

			case INVALID_FILTER_TYPE:
				message = "Invalid Filter used";
				break;

			case OPERATION_FAILED:
				message = "Operation failed";
				break;

			default:
				message = "  exception";
			}
		}
		
		return message;
	}

}
