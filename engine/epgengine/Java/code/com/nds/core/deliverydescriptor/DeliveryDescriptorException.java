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
 *  Task/Module Name    :  com.nds.core.deliverydescriptor						*
 *  File Name           :  DeliverDescriptorException.java               		*
 *  Author              :  Ajith J  	                                       	*
 *  Description         :  Interface to deal with various delivery descriptor	*
 *                         module                                             	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.deliverydescriptor;

import com.nds.buildconfig.BuildConfig;

/**
 * DeliveryDescriptorException
 */
public class DeliveryDescriptorException extends Exception {

	/**
	 * Invalid IP delivery descriptor type
	 */
	public static final int INVALID_IP_DELIVERY_DESC_TYPE = 0;

	private int msgID;

	/**
	 * Constructs a new exception with <code>null</code> as its detail message.
	 * The cause is not initialized, and may subsequently be initialized by a
	 * call to {@link #initCause}.
	 * 
	 * @param msgID
	 */
	public DeliveryDescriptorException(final int msgID) {
		super(getMessage(msgID));
		this.msgID = msgID;
	}

	/**
	 * Constructs a new exception with <code>null</code> as its detail message.
	 * The cause is not initialized, and may subsequently be initialized by a
	 * call to {@link #initCause}.
	 * 
	 * @param msgID
	 * 
	 * @param Message
	 */
	public DeliveryDescriptorException(final int msgID, final String msg) {
		super(msg);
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
			case INVALID_IP_DELIVERY_DESC_TYPE:
				message = 
						"In valid IP delivery descriptor type passed";
				break;
			default:
				message = "Unkown reason";
				break;
			}
		}

		return message;
	}

}
