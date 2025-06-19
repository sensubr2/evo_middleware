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
 *  Task/Module Name    :  com.nds.core.voice
 *  File Name           :  ResponseStatus.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.core.voice;

import com.nds.buildconfig.BuildConfig;

public class VoiceRecognitionException extends Exception {

	/**
	 * Constant to indicate that the voice recognition was not started previously.
	 *
	 * <p>
	 * This exception will be thrown when application is trying to stop or
	 * destroy the session which was not at all started previously.
	 * </p>
	 */
	public static final int VR_SESSION_NOT_STARTED_PREVIOUSLY = 0;

	/**
	 * Previous session is active can't start new session
	 */
	public static final int VR_PREVIOUS_SESSION_ACTIVE = 1;

	/**
	 * This exception is thrown when API execution failed.
	 */
	public static final int VR_OPERATION_FAILED = 2;

	/**
	 * Exception message ID
	 */
	private int msgID;

	/**
	 * Constructs a <code>VoiceRecognitionException</code> with no detail
	 * message.
	 */
	public VoiceRecognitionException() {
		super();
	}

	/**
	 * Constructs a new exception with default string as its detail message
	 * corresponding to the msgID
	 *
	 * @param msgID
	 *            is the exception identifier
	 */
	public VoiceRecognitionException(final int msgID) {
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
	public VoiceRecognitionException(final int msgID, final String msg) {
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
			case VR_SESSION_NOT_STARTED_PREVIOUSLY:
				message = "no active session";
				break;
			case VR_PREVIOUS_SESSION_ACTIVE:
				message = "previous session is active";
				break;
			case VR_OPERATION_FAILED:
				message = "unknown operation";
				break;
			default:
				message = "Unkown reason";
				break;
			}
		}
		return message;
	}
}
