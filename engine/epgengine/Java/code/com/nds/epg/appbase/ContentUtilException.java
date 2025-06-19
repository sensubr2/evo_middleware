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
 *  Task/Module Name    :  com.nds.epg.AppBase
 *  File Name           :  ContentUtilException.java
 *  Author              :  Shivesh Gupta
 *  Originated          :
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.1  $$Author:           $$Date:     $
 *
 ******************************************************************************/
package com.nds.epg.appbase;

/**
 * The <code>ContentUtilException</code> exception is thrown when an error
 * occurs in ContentUtil while creating a locator.
 * 
 */
public class ContentUtilException extends Exception {
	
	/**
	 * This exception is thrown when invalid or bad parameters are passed.
	 */
	public static final int INVALID_PARAM = 1;
	
	/**
	 * This exception is thrown if the operation failed.
	 */
	public static final int OPERATION_FAILED = 2;

	/**
	 * Message ID representing the type of exception
	 */
	private long msgID;

	/**
	 * Constructs an ContentUtilException object with the given message id
	 * 
	 * @param msgID
	 *            id of the exception
	 */
	public ContentUtilException(final long msgID) {
		this.msgID = msgID;
	}

	/**
	 * Constructs an ContentUtilException object with the given message id
	 * and the String message
	 * 
	 * @param msgID
	 *            id of the exception
	 * @param msg
	 *            string message
	 */
	public ContentUtilException(final long msgID, final String msg) {
		super(msg);
		this.msgID = msgID;
	}

	/**
	 * Returns the message ID of the Exception
	 * 
	 * @return message ID
	 */
	public long getMessageId() {
		return msgID;
	}
}
