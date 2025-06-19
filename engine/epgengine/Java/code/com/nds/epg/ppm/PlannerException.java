/* **************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.ppm
 *  File Name           :  PlannerException.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  class for all kind of exception handling in ppm package.
 *
 ******************************************************************************/
package com.nds.epg.ppm;

import com.nds.buildconfig.BuildConfig;

/**
 * <code>PlannerException</code> class is used to throw exception if any error
 * occurs while trying to perform any planner operations.
 * 
 */
public class PlannerException extends Exception {

	/**
	 * Operation failed.
	 */
	public static final int FAILED = 1;

	/**
	 * One of the parameter is not valid for the request.
	 * 
	 * <p>
	 * Possible reasons for this error are:
	 * <ol>
	 * <li>NULL Pointer as parameter</li>
	 * <li>Value out of expected range (especially enumerations values).</li>
	 * </ol>
	 * </p>
	 */
	public static final int INVALID_PARAMETER = 2;

	/**
	 * Returned when memory is not available for performing the request or
	 * retrieving the property etc.
	 */
	public static final int RESOURCE_UNAVAILABLE = 3;

	/**
	 * Returned when a request is already in progress for the same request
	 * handle.
	 */
	public static final int ILLEGAL_OPERATION = 4;

	/**
	 * Cannot operate (execute / delete) on request as request handle is
	 * invalid.
	 */
	public static final int INVALID_REQUEST_HANDLE = 7;

	/**
	 * Cannot execute the request as listener is not already registered.
	 */
	public static final int LISTENER_NOT_REGISTERED = 9;

	/**
	 * Cannot execute the request as max request count is reached. Destroy
	 * existing planner requests, to execute further requests.
	 */
	public static final int REQUEST_EXCEED_MAX_COUNT = 10;

	/**
	 * Returned when the operation performed by application is invalid like
	 * application is trying to cancel the request which is already cancelled or
	 * completed.
	 */
	public static final int INVALID_OPERATION = 100;

	/**
	 * Exception message ID
	 */
	private int msgID;

	/**
	 * Constructs a new exception with the given messageID and string message as
	 * its detail message.
	 * 
	 * @param msgID
	 *            is the exception Identifier
	 * @param msg
	 *            is the detailed string for the exception
	 */
	public PlannerException(final int msgID, final String msg) {
		super(msg);
		this.msgID = msgID;
	}

	public PlannerException(final int msgID) {
		this.msgID = msgID;
	}

	/**
	 * Gets the message ID of the exception
	 * 
	 * @return message ID for the exception
	 */
	public int getMessageId() {
		return msgID;
	}

	/**
	 * Gets the string corresponding to the exception Id
	 * 
	 * @return The String corresponding to the exception Id
	 * @see java.lang.Throwable#getMessage()
	 */
	public String getMessage() {
		return getMessage(msgID);
	}

	/**
	 * Gets the reason for the exception in String
	 * 
	 * @param messageId
	 *            exception identifier
	 * 
	 * @return String message for the message Id
	 */
	public static String getMessage(final int messageId) {

		String message = null;

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (messageId) {
			case FAILED:
				message = "Operation failed";
				break;
			case INVALID_PARAMETER:
				message = "Invalid parameters";
				break;
			case RESOURCE_UNAVAILABLE:
				message = "Memory / System time not available";
				break;
			case ILLEGAL_OPERATION:
				message = "Previous request is in progress / Request not supported";
				break;
			case INVALID_REQUEST_HANDLE:
				message = "Invalid request handle";
				break;
			case REQUEST_EXCEED_MAX_COUNT:
				message = "Request count threshold";
				break;
			case LISTENER_NOT_REGISTERED:
				message = "Response listener is not registered";
				break;
			case INVALID_OPERATION:
				message = "Invalid operation.";
				break;
			default:
				message = "Unkown reason";
				break;
			}
		}
		return message;
	}

}