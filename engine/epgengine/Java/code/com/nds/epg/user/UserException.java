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
 *  $Revision:   1.1  $$Author:   ajaym  $$Date:   Apr 27 2007 18:59:36  $
 *
 ******************************************************************************/

package com.nds.epg.user;

import com.nds.buildconfig.BuildConfig;

/**
 * This exception is thrown, when the user performs an operation with the
 * invalid filter, or when the user requested operation was not carried out
 * successfully.
 */
public class UserException extends Exception {

	/**
	 * Invalid Filter used to perform the operation
	 */
	public static final int INVALID_USER = 1;

	/**
	 * Operation was unable to be carried out
	 */
	public static final int OPERATION_FAILED = 2;

	/**
	 * Exception ID
	 */
	private int exceptionID;

	/**
	 *
	 * Constructs a UserException object
	 */
	public UserException() {
		super();
	}

	/**
	 * Constructs an UserException object, with the given identifier and message
	 *
	 * @param exceptionId
	 * 			exception identifier corresponding to the exception
	 * @param message
	 *			string corresponding to the exception identifier
	 */
	public UserException(final int exceptionId, final String message) {
		super(message);
		this.exceptionID = exceptionId;
	}

	/**
	 * Constructs a UserException Exception object, with the given identifier
	 * and message
	 *
	 * @param exceptionId
	 *			exception identifier corresponding to the exception
	 */
	public UserException(final int exceptionId) {
		super(getMessage(exceptionId));
		this.exceptionID = exceptionId;
	}

	/**
	 * Gets the Exception Id of the exception that was thrown
	 *
	 * @return int identifier
	 * 			exception identifier corresponding to the exception
	 */
	public int getExceptionId() {
		return this.exceptionID;
	}

	/**
	 * Gets the reason for the message in String
	 *
	 * @param exceptionID
	 *          exception identifier corresponding to the identifier
	 *
	 * @return String message
	 *			string corresponding to the exception identifier
	 */
	public static String getMessage(final int exceptionID) {

		String message = null;

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {

			case INVALID_USER:
				message = "Invalid Filter used";
				break;

			case OPERATION_FAILED:
				message = "Operation failed";
				break;

			default:
				message = "Unrecognized exception";
			}
		}
		
		return message;
	}

}
