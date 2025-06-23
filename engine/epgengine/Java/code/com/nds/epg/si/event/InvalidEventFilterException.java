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
 *  Task/Module Name    :  com.nds.epg.si.event									*
 *  File Name           :  InvalidEventFilterException.java 					*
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
 *  $Revision:   1.1  $$Author:   ruchid  $$Date:   May 03 2007 17:08:44  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.si.event;

public class InvalidEventFilterException extends Exception {
	/**
	 * Message Id of the Exception.
	 */
	private long msgID;

	/**
	 * Constructor which takes a message id is as the input.
	 * @param msgID
	 * 		 Message Id of the Exception.
	 */
	public InvalidEventFilterException(long msgID) {
		this.msgID = msgID;
	}

	/**
	 * Constructor which takes a message id and string as the
	 * input
	 * @param msgID
	 * 			Message Id of the Exception.
	 * @param msg
	 * 			Input string 
	 */
	public InvalidEventFilterException(long msgID, String msg) {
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
}