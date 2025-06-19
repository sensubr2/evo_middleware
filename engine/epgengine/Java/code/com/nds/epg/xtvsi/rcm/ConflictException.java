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
 *  Task/Module Name    :  com.nds.epg.xtvsi									*
 *  File Name           :  ConflictException.java                   			*
 *  Author              :  Satish Ambati                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various RCM module          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   satisha  $$Date:   Apr 13 2007 19:37:06  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.xtvsi.rcm;

import com.nds.buildconfig.BuildConfig;

/**
 * <code>ConflictException</code> represents the Exception for the event which
 * are related to the conflicts.
 * <p>
 * It will be thrown on different conflict operations.
 * </p>
 */
public class ConflictException extends Exception {

	public static final int INVALID_PARAMETER = 0;

	public static final int EVENT_NOT_FOUND = 1;

	public static final int INVALID_EVENT = 2;

	public static final int GET_FAILED = 3;

	public static final int SET_FAILED = 4;

	public static final int LIST_EMPTY = 5;

	public static final int LIST_CREATION_FALIED = 6;

	public static final int XTV_FAILED = 7;

	/**
	 * Message Id of the Exception.
	 */
	private int msgID;

	/**
	 * Constructor which takes a message id is as the input.
	 * 
	 * @param msgID
	 */
	public ConflictException(final int msgID) {
		this.msgID = msgID;
	}

	/**
	 * Constructor which takes a message id and strings are the input.
	 * 
	 * @param msgID
	 * @param msg
	 */
	public ConflictException(final int msgID, final String msg) {
		super(msg);
		this.msgID = msgID;
	}

	/**
	 * Method reterview the message id.
	 * 
	 * @return the message id.
	 */
	public long getMessageId() {
		return msgID;
	}

	/**
	 * Gets the reason for the message in String
	 * 
	 * @see java.lang.Throwable#getMessage()
	 */
	public String getMessage() {
		return (getMessage(msgID));
	}

	/**
	 * Gets the reason for the message in String
	 * 
	 * @param exceptionID
	 *            exception identifier
	 * 
	 * @return String message
	 */
	public static String getMessage(final int exceptionID) {

		String message = null;

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {
			case INVALID_PARAMETER:
				message = "Invalid parameter type";
				break;
			case EVENT_NOT_FOUND:
				message = "Event not found";
				break;
			case INVALID_EVENT:
				message = "Invalid Event";
				break;
			case GET_FAILED:
				message = "Unable to get";
				break;
			case SET_FAILED:
				message = "Unable to set";
				break;
			case LIST_EMPTY:
				message = "List Empty";
				break;
			case LIST_CREATION_FALIED:
				message = "List creation failed";
				break;
			case XTV_FAILED:
				message = "XTV general exception";
				break;
			default:
				message = "Unkown reason";
				break;
			}
		}
		
		return message;
	}

}