/****************************************************************************
 *  Copyright (c) 2019 Synamedia. All rights reserved
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia. Without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.epg.system.report
 *  File Name           :  SystemReportException.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.system.report;

import com.nds.buildconfig.BuildConfig;

public class SystemReportException extends Exception {

	/**
	 * It is a generic error.
	 */
	public static final int OPERATION_FAILED = 1;


	/**
	 * Below errors are internal to EPGEngine.
	 * This exception is thrown when requested data is not available.
	 */
	public static final int DATA_NOT_AVAILABLE = 100;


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
	public SystemReportException(final int msgID) {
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
	public SystemReportException(final int msgID, final String msg) {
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
			case OPERATION_FAILED:
				message = "operation failed";
				break;
			default:
				message = "unknown reason";
				break;
			}
		}

		return message;
	}
}
