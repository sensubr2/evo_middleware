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
 *  Task/Module Name    :  com.nds.core.rcuconfig
 *  File Name           :  RCUConfigException.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.epg.rcuconfig;

import com.nds.buildconfig.BuildConfig;

/**
 * <p>
 * <code>RCUConfigException</code> interface used to hold the RCU Config
 * exception related information
 * </p>
 */
public class RCUConfigException extends Exception {
	/**
	 * RCU configuration status failed.
	 */
	public static final int NOT_OK = 1;

	/**
	 * RCU configuration status, invalid parameter passed.
	 */
	public static final int INVALID_PARAMETER = 2;

	/**
	 * RCU configuration status, timed out.
	 */
	public static final int TIMED_OUT = 3;

	/**
	 * RCU configuration status, existing request is in-progress.
	 */
	public static final int REQUEST_IN_PROGRESS = 4;

	/**
	 * Constant to indicate that the RCU config session was not started
	 * previously.
	 *
	 * <p>
	 * This exception will be thrown when application is trying to stop or
	 * destroy the session which was not at all started previously.
	 * </p>
	 */
	public static final int SESSION_NOT_STARTED_PREVIOUSLY = 101;

	/**
	 * Exception message ID
	 */
	private int msgID;
	
	/*
	 * Provides the errorID and error source.
	 */
	private RCUConfigError rcuConfigError;
	
	/**
	 * Constructs a <code>RCUConfigException</code> with no detail message.
	 */
	public RCUConfigException() {
		super();
		this.rcuConfigError = new RCUConfigError();
	}

	/**
	 * Constructs a new exception with default string as its detail message
	 * corresponding to the msgID
	 *
	 * @param msgID
	 *            is the exception identifier
	 */
	public RCUConfigException(final int msgID) {
		super(getMessage(msgID));
		this.msgID = msgID;
		this.rcuConfigError = new RCUConfigError();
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
	public RCUConfigException(final int msgID, final String msg) {
		super(msg);
		this.msgID = msgID;
		this.rcuConfigError = new RCUConfigError();
	}
	
	/**
	 * Constructs a new exception with the given messageID, errorID and
	 * errorSource
	 * 
	 * @param msgID
	 *            is the exception Identifier
	 * @param rcuConfigError
	 * 			  {@link RCUConfigError}
	 */
	public RCUConfigException(final int msgID, RCUConfigError rcuConfigError) {
		super(getMessage(msgID));
		this.msgID = msgID;
		this.rcuConfigError = rcuConfigError;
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
	 * Gets {@link RCUConfigError}
	 * @return rcuConfigError
	 */
	public RCUConfigError getRcuConfigError() {
		return rcuConfigError;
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
			case NOT_OK:
				message = "status failed";
				break;
			case INVALID_PARAMETER:
				message = "Invalid parameter";
				break;
			case TIMED_OUT:
				message = "request is timed out";
				break;
			case REQUEST_IN_PROGRESS:
				message = "request is in-progess";
				break;
			default:
				message = "Unkown reason";
				break;
			}
		}
		return message;
	}
}
