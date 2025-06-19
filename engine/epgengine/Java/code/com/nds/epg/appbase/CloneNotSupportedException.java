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
 *  File Name           :  CloneNotSupportedException.java
 *  Author              :  Ramaraj Bijur
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   preethin  $$Date:   Apr 25 2007 10:00:04  $
 *
 ******************************************************************************/

package com.nds.epg.appbase;

/**
 * The <code>CloneNotSupportedException</code> exception is thrown when the
 * clone operation for an object failed
 * 
 */
public class CloneNotSupportedException extends Exception {
	/**
	 * Message ID representing the type of exception
	 */
	private long msgID;

	/**
	 * Constructs a CloneNotSupportedException object with the given message id
	 * 
	 * @param msgID message ID for the exception occurred
	 */
	public CloneNotSupportedException(long msgID) {
		this.msgID = msgID;
	}

	/**
	 * Constructs a CloneNotSupportedException object with the given message id
	 * and the String message
	 * 
	 * @param msgID message ID for the exception occurred
	 * @param msg string corresponding to the exception
	 */
	public CloneNotSupportedException(long msgID, String msg) {
		super(msg);
		this.msgID = msgID;
	}

	/**
	 * Returns the message ID of the Exception
	 * 
	 * @return message ID for the exception
	 */
	public long getMessageId() {
		return msgID;
	}
}