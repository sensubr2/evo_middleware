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
 *  Task/Module Name    :  com.nds.epg.system.promo
 *  File Name           :  PromoException.java
 *  Author              :  Mohan T
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.epg.system.promo;

import com.nds.buildconfig.BuildConfig;

/**
 * <p>
 * <code>PromoException</code>This Interface defines various exceptions on
 * accessing Promotional information
 * </p>
 */

public class PromoException extends Exception {

	/**
	 * The URL is not present in STB.
	 */
	public static final int URL_NOT_FOUND = -10;

	/**
	 * The required list is not available
	 */
	public static final int LIST_NOT_FOUND = -11;

	/**
	 * The Poster has not been set by broadcaster.
	 */
	public static final int POSTER_NOT_FOUND = -12;

	/**
	 * The Poster has not been downloaded yet.
	 */
	public static final int POSTER_NOT_DOWNLOADED = -13;

	/*
	 * Message Id of the Exception.
	 */
	private int msgID;

	/**
	 * Constructor which takes a message id and string as the input
	 * 
	 * @param msgID
	 *            Message Id of the Exception.
	 * @param msg
	 *            Input string
	 */
	public PromoException(int msgID, String msg) {
		super(msg);
		this.msgID = msgID;
	}

	/**
	 * 
	 * @param msgID
	 */
	public PromoException(int msgID) {
		this.msgID = msgID;

	}

	/**
	 * Gets the message ID of the exception
	 * 
	 * @return message ID
	 */
	public int getMessageId() {
		return msgID;
	}

	/**
	 * Gets the error message of the id specified
	 * 
	 * @param msgId
	 *            Exception Message id.
	 * @return Error Message
	 */
	public String getErrorMessage(int msgId) {
		String msg = "";

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (msgId) {
			case URL_NOT_FOUND:
				msg = "Unable to get the URL";
				break;
			case LIST_NOT_FOUND:
				msg = "Unable to find the list";
				break;
			case POSTER_NOT_FOUND:
				msg = "Unable to find the poster";
				break;
			case POSTER_NOT_DOWNLOADED:
				msg = "Poster not downloaded yet ";
				break;
			default:
				msg = "This error id ( " + msgId
						+ " ) is not for PromoException";
				break;
			}
		}
		return msg;
	}
}
