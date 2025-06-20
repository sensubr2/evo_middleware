/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.device.swUPDATE
 *  File Name           :  SoftwareUpdateException.java
 *  Author              :
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.softwareupdate;

import com.nds.buildconfig.BuildConfig;

/**
 * SoftwareUpdateException used by device software update module to represent
 * various types of exceptions
 */
public class SoftwareUpdateException extends Exception {

	/**
	 * This exception is thrown API status of AppEngine
	 */
	public static final int STATUS_OK = 0;

	/**
	 * This exception is thrown when API execution failed.
	 */
	public static final int STATUS_NOT_OK = 1;

	/**
	 * This exception is thrown when maximum session is exceeded
	 */
	public static final int SESSION_EXCEEDED = 4;

	/**
	 * This exception is thrown when invalid remote id
	 */
	public static final int DEVICE_NOT_FOUND = 5;

	/**
	 * This exception is thrown when file not found or source corrupted
	 */
	public static final int DOWNLOAD_NOT_REACHABLE = 6;

	/**
	 * This exception is thrown when update params are not set
	 */
	public static final int DOWNLOAD_INFO_UNAVAILABLE = 7;

	/**
	 * This exception is thrown No reply occures when adaptor not returns while calling from proxy
	 */
	public static final int DBUS_ERROR_NO_REPLY = 8;

	/**
	 * This exception is thrown Service Unknown for when calling wrong api from proxy if not available in adaptor
	 */
	public static final int DBUS_ERROR_SERVICE_UNKNOWN = 9;

	/**
	 * This exception is thrown unkown error from DBUS API
	 */
	public static final int DBUS_ERROR_UNKNOWN = 10;

	/**
	 * Constant to indicate that the UPDATE session was not started previously.
	 *
	 * <p>
	 * This exception will be thrown when application is trying to stop or
	 * destroy the session which was not at all started previously.
	 * </p>
	 */
	public static final int SESSION_NOT_STARTED_PREVIOUSLY = 101;

	/**
	 * This exception is thrown when provider is asked with wrong device object
	 */
	public static final int INVALID_DEVICE= 102;

	/**
	 * Exception message ID
	 */
	private int msgID;

	/**
	 * Constructs a <code>SoftwareUpdateException</code> with no detail message.
	 */
	public SoftwareUpdateException() {
		super();
	}

	/**
	 * Constructs a new exception with default string as its detail message
	 * corresponding to the msgID
	 *
	 * @param msgID
	 *            is the exception identifier
	 */
	public SoftwareUpdateException(final int msgID) {
		super(getMessage(msgID));
		this.msgID = msgID;
	}

	/**
	 * Constructs a new exception with the given messageID and string message as
	 * its detail message.
	 *
	 * @param msgID
	 *            is the exception Identifier
	 * @param msg
	 *            is the detailed string for the exception
	 */
	public SoftwareUpdateException(final int msgID, final String msg) {
		super(msg);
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
		return (getMessage(msgID));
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
				case STATUS_OK:
					message = "Status Ok";
					break;
				case STATUS_NOT_OK:
					message = "Status Ok";
					break;
				case SESSION_EXCEEDED:
					message = "Session Exceeded";
				break;
				case DEVICE_NOT_FOUND:
					message = "Device not found";
				break;
				case DOWNLOAD_NOT_REACHABLE:
					message = "Download not reachable";
				break;
				case DOWNLOAD_INFO_UNAVAILABLE:
					message = "Download info not available";
					break;
				case DBUS_ERROR_NO_REPLY:
					message = "Dbus error no reply";
					break;
				case DBUS_ERROR_SERVICE_UNKNOWN:
					message = "Dbus error service unknown";
					break;
				case DBUS_ERROR_UNKNOWN:
					message = "Unknown dbus error";
					break;
				case SESSION_NOT_STARTED_PREVIOUSLY:
					message = "No active session";
					break;
				case INVALID_DEVICE:
					message = "invald device";
					break;
			default:
				message = "Unkown reason";
				break;
			}
		}
		return message;
	}
}
