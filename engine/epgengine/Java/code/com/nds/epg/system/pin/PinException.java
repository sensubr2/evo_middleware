/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.system.pin								*
 *  File Name           :  PinException.java  	                   				*
 *  Author              :  Saravanan KR                                         *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :                                  						*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/
package com.nds.epg.system.pin;

import com.nds.buildconfig.BuildConfig;

/**
 * This class provides the exception details for the pin related changes
 *
 */
public class PinException extends Exception {

	private int msgId;

	/**
	 * Pin Exception - Current operation is not supported for the given pin type
	 */
	public static final int PIN_TYPE_NOT_SUPPORTED = 1;

	/**
	 * Pin Exception - Pin Lock feature is not supported for the given pin type
	 */
	public static final int PIN_LOCK_NOT_SUPPORTED = 2;

	/**
	 * Pin Exception - Pin Entry is locked as number of invalid tries exceeded
	 * the limit. Application will be notified once the pin is unlocked.
	 */
	public static final int PIN_LOCKED = 3;

	/**
	 * Pin Exception - Unknown failure
	 */
	public static final int PIN_UNKNOWN_FAILURE = 4;

	/**
	 * Pin Exception - Unknown use case
	 */
	public static final int PIN_UNKNOWN_USE_CASE_TYPE = 5;

	/**
	 * Parameterized constructor for Pin Exception
	 *
	 * @param msgId
	 *            Holds the message id
	 */
	public PinException(int msgId) {
		this.msgId = msgId;
	}

	/**
	 * Method to get the message ID of the exception
	 *
	 * @return message ID
	 */
	public int getMessageId() {
		return msgId;
	}

	/**
	 * Method to get the error message of the id specified
	 *
	 * @param msgId
	 *            Exception Message id.
	 * @return Error Message
	 */
	public String getErrorMessage(int msgId) {
		String msg = "";

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (msgId) {
			case PIN_TYPE_NOT_SUPPORTED:
				msg = "Current Operation is not supported for this pin type in this project";
				break;
			case PIN_LOCK_NOT_SUPPORTED:
				msg = "Pin Lock Feature is not supported for this pin in this project";
				break;
			case PIN_LOCKED:
				msg = "Pin is Locked from verifying as number of wrong tries exceeded the limit";
				break;
			case PIN_UNKNOWN_FAILURE:
				msg = "Unknown error occurred";
				break;
			case PIN_UNKNOWN_USE_CASE_TYPE:
				msg = "Unknown use case type";
				break;
			default:
				msg = "This error id ( " + msgId
						+ " ) is not for Pin Exception";
				break;
			}
		}

		return msg;
	}
}
