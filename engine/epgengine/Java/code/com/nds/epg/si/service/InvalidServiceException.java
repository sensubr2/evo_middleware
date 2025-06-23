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
 *  Task/Module Name    :  com.nds.epg.si.service								*
 *  File Name           :  InvalidServiceException.java             			*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   ruchid  $$Date:   Apr 30 2007 12:28:16  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.si.service;

/**
 * <code>InvalidServiceException</code> represents the Exception for the
 * invalid service.
 * <p>
 * It will be thrown on different si operation.
 * </p>
 */
public class InvalidServiceException extends Exception {
	/**
	 * Message Id of the Exception.
	 */
	private long msgID;

	/**
	 * Constructor which takes a message id as the input.
	 * 
	 * @param msgID
	 */
	public InvalidServiceException(long msgID) {
		this.msgID = msgID;
	}

	/**
	 * Constructor which takes a message id and string as the input.
	 * 
	 * @param msgID
	 *            Message Id of the Exception.
	 * @param msg
	 *            Input String
	 */
	public InvalidServiceException(long msgID, String msg) {
		super(msg);
		this.msgID = msgID;
	}

	/**
	 * Method retrieves the message id.
	 * 
	 * @return the message id.
	 */
	public long getMessageId() {
		return msgID;
	}
}