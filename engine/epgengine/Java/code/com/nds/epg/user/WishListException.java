/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.user
 *  File Name           :  WishListException.java
 *  Author              :  SuniKumar R
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.user;

import com.nds.buildconfig.BuildConfig;

/**
 * <code>WishListException</code> class is used to throw exception if any error
 * occurs while trying to perform operation on {@link WishList}.
 */
public class WishListException extends Exception {
	/**
	 * Operation failed.
	 */
	public static final int FAILED = 1;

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
	public WishListException(final int msgID) {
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
			default:
				message = "Unkown reason";
				break;
			}
		}

		return message;
	}
}
