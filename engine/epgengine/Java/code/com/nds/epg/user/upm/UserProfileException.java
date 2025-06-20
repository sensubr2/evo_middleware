//[FEATURE_DUPM_SUPPORT_START]//
/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.user.upm
 *  File Name           :  UserProfileException.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *  Description         :  Exception class for User Profile package.
 *
 ******************************************************************************/
package com.nds.epg.user.upm;

import com.nds.buildconfig.BuildConfig;

/**
 * <code>UserProfileException</code> class is used to throw exception if any
 * error occurs while trying to perform extended operation on User Profile
 * Manager.
 */
public class UserProfileException extends Exception {

	/**
	 * Operation failed.
	 */
	public static final int FAILED = 1;

	/**
	 * Constant to be used to check for Network not connected
	 */
	public static final int NETWORK_NOT_CONNECTED = 2;

	/**
	 * Constant to be used to check for Invalid Parameter. If the request sent
	 * for not supported inputs. Ex. if get user user rating is not supported in
	 * lower layer and the request called, etc.
	 */
	public static final int INVALID_PARAMETER = 3;

	/**
	 * Returned when a request is already in progress for the same request
	 * handle.
	 */
	public static final int REQUEST_IN_PROGRESS = 4;

	/**
	 * Returned when SAC is not available.
	 */
	public static final int SAC_FAILURE = 5;

	/**
	 * Returned when the operation performed by application is invalid like
	 * application is trying to cancel the request which is already canceled or
	 * completed.
	 */
	public static final int INVALID_OPERATION = 100;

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
	public UserProfileException(final int msgID) {
		super(getMessage(msgID));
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
				message = "Invalid Parameter";
				break;
			case NETWORK_NOT_CONNECTED:
				message = "Network not connected";
				break;
 			case REQUEST_IN_PROGRESS:
				message = "Request in progress";
				break;
			case INVALID_OPERATION:
				message = "Invalid operation";
				break;
			case SAC_FAILURE:
				message = "SAC not available";
				break;
			default:
				message = "Unkown reason";
				break;
			}
		}

		return message;
	}
}
//[FEATURE_DUPM_SUPPORT_END]//
