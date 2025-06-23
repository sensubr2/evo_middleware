/* ***************************************************************************
 *  Copyright (c) 2006  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.AppBase
 *  File Name           :  InvalidLocatorException.java
 *  Author              :  Ramaraj Bijur
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.1  $$Author:   raghug  $$Date:   Apr 26 2006 18:35:36  $
 *
 ******************************************************************************/

package com.nds.epg.appbase;

/**
 * The <code>InvalidLocatorException</code> exception is thrown when the
 * Locator Object is invalid.
 * 
 */
public class InvalidLocatorException extends Exception {
	/**
	 * Message ID representing the type of exception
	 */
	private long msgID;

	/**
	 * Constructs an InvalidLocatorException object with the given message id
	 * 
	 * @param msgID
	 *            id of the exception
	 */
	public InvalidLocatorException(long msgID) {
		this.msgID = msgID;
	}

	/**
	 * Constructs an InvalidLocatorException object with the given message id
	 * and the String message
	 * 
	 * @param msgID
	 *            id of the exception
	 * @param msg
	 *            string message
	 */
	public InvalidLocatorException(long msgID, String msg) {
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