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
 *  File Name           :  InvalidServiceFilterException.java         			*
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
 *  $Revision:   1.2  $$Author:   ruchid  $$Date:   Apr 30 2007 12:28:16  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.si.service;

/**
 * <code>InvalidServiceFilterException</code> represents the Exception for the
 * invalid service filter.
 * <p>
 * It will be thrown on different si operation.
 * </p>
 */
public class InvalidServiceFilterException extends Exception {

	public static int INVALID_FILTER_TYPE = 0;

	/**
	 * Message Id of the Exception.
	 */
	private long msgID;

	/**
	 * Constructor which takes a message id as the input.
	 * 
	 * @param msgID
	 *            Message Id of the Exception.
	 */
	public InvalidServiceFilterException(long msgID) {
		this.msgID = msgID;
	}

	/**
	 * Constructor which takes a message id and string as the input.
	 * 
	 * @param msgID
	 *            Message Id of the Exception.
	 * @param msg
	 *            Input string
	 */
	public InvalidServiceFilterException(long msgID, String msg) {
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