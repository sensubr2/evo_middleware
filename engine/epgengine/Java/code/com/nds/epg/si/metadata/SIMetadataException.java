/****************************************************************************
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
 *  Task/Module Name    :  com.nds.epg.si.metadata
 *  File Name           :  SIMetadataException.java
 *  Author              :  Surendra Singh
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.si.metadata;

import com.nds.buildconfig.BuildConfig;
/**
 * <code>SIMetadataException</code> class is used to throw exception if any
 * error occurs while trying to perform operation.
 * 
 */
public class SIMetadataException extends Exception {
	/**
	 * Operation failed.
	 */
	public static final int FAILED = 1;

	/**
	 * Returned when memory is not available for performing the request.
	 */
	public static final int MEMORY_UNAVAILABLE = 2;

	/**
	 * Returned when a request is already in progress for the same request
	 * handle.
	 */
	public static final int REQUEST_IN_PROGRESS = 3;

	/**
	 * Returned when the operation performed by application is invalid like
	 * application is trying to cancel the request which is already canceled or
	 * completed.
	 */
	public static final int INVALID_OPERATION = 4;

	/**
	 * Exception message ID
	 */
	private int msgID;

	/**
	 * Constructs a new exception with default string as its detail message
	 * corresponding to the msgID
	 * 
	 * @param msgID
	 *            is the exception identifier
	 */
	public SIMetadataException(final int msgID) {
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
	public SIMetadataException(final int msgID, final String msg) {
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
			case FAILED:
				message = "Operation failed.";
				break;
			case MEMORY_UNAVAILABLE:
				message = "Memory not available.";
				break;
			case REQUEST_IN_PROGRESS:
				message = "Previous request is in progress";
				break;
			case INVALID_OPERATION:
				message = "Invalid Opertion";
				break;
			default:
				message = "Unkown reason";
				break;
			}
		}
		return message;
	}
}
