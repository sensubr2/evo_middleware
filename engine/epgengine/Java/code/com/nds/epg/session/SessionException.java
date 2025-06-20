//[FEATURE_IP_PDL_START]//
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
 *  Project Name        :  IP Progressive Download
 *  Task/Module Name    :  Session
 *  File Name           :  SessionException.java
 *  Author              :  Sreenath R
 *  Originated          :  Sreenath R
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sushovans  $$Date:   Nov 09 2005 13:46:30  $
 *
 ******************************************************************************/

package com.nds.epg.session;

import com.nds.buildconfig.BuildConfig;

/**
 * This <CODE>SessionException</CODE> class is used to throw exception if any
 * error occurs while trying to perform Session operations.
 */

public class SessionException extends Exception {
	/**
	 * Session General Error
	 */
	public static final int SESSION_ERR = 1;

	/**
	 * It is thrown when memory allocation failed while session creation.
	 */
	public static final int SESSION_ALLOC_FAILED = 2;

	/**
	 * It is thrown when initialization being failed.
	 */
	public static final int SESSION_INIT_FAILED = 3;

	/**
	 * It is thrown when application tries invalid operation.
	 */
	public static final int SESSION_INVALID_HANDLE = 4;

	/**
	 * It is thrown when invalid request has been performed.
	 */
	public static final int SESSION_INVALID_REQUEST = 5;

	/**
	 * Unable to create session list.
	 */
	public static final int UNABLE_TO_CREATE_SESSION_LIST = 6;

	/**
	 * Unable to find a session.
	 */
	public static final int SESSION_NOT_FOUND = 7;

	/**
	 * Session Configuration data not available.
	 */
	public static final int SESSION_CONFIG_NOT_AVAILABLE = 8;

	/**
	 * Failed to suspend Download Sessions.
	 */
	public static final int SESSION_SUSPEND_FAILED = 9;
	
	/**
	 * Failed to resume Download Sessions.
	 */
	public static final int SESSION_RESUME_FAILED = 10;

	/**
	 * It is thrown when session is not initialized.
	 */
	public static final int SESSION_FAILED = 11;

	/**
	 * Exception ID
	 */
	private int exceptionID;

	/**
	 * Constructs a Session Exception object
	 */
	public SessionException() {
		super();
	}

	/**
	 * Constructs a Session Exception object, with the given identifier and
	 * message
	 * 
	 * @param The
	 *            integer specifying exceptionId
	 * @param The
	 *            String specifying message
	 */
	public SessionException(final int exceptionId, final String message) {
		super(message);
		this.exceptionID = exceptionId;
	}

	/**
	 * Constructs a Session Exception object, with the given identifier and
	 * message
	 * 
	 * @param The
	 *            integer specifying exceptionId
	 * @param The
	 *            String specifying message
	 */
	public SessionException(final int exceptionId) {
		super(getMessage(exceptionId));
		this.exceptionID = exceptionId;
	}

	/**
	 * Gets the Exception Id of the exception that was thrown
	 * 
	 * @return The integer specifying identifier
	 */
	public int getExceptionId() {
		return this.exceptionID;
	}

	/**
	 * Gets the reason for the message in String
	 * 
	 * @param The
	 *            integer specifying exceptionID exception identifier
	 * 
	 * @return String specifying message
	 */
	public static String getMessage(final int exceptionID) {
		String message = null;

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {
			case SESSION_ERR:
				message = "Session General Error";
				break;
			case SESSION_ALLOC_FAILED:
				message = "Session Allocation Failed";
				break;
			case SESSION_INIT_FAILED:
				message = "Session Initialization Failed";
				break;
			case SESSION_INVALID_HANDLE:
				message = "Session Invalid Handle";
				break;
			case SESSION_INVALID_REQUEST:
				message = "Session Invalid Request";
				break;
			case UNABLE_TO_CREATE_SESSION_LIST:
				message = "Unable to create session list";
				break;
			case SESSION_NOT_FOUND:
				message = "Session not found";
				break;
			case SESSION_CONFIG_NOT_AVAILABLE:
				message = "Session Configuration not available";
				break;
				
			case SESSION_SUSPEND_FAILED:
				message = "Failed to suspend all Download sessions";
				break;
				
			case SESSION_RESUME_FAILED:
				message = "Failed to resume all Download sessions";
				break;
			case SESSION_FAILED:
				message = "Session failed";
				break;
				
			default:
				message = "Unrecognised exception";
			}
		}
		
		return message;
	}
}
//[FEATURE_IP_PDL_END]//
