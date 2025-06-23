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
 *  Project Name        :  NDS Core EPG Engine                                            	*
 *  Task/Module Name    :  com.nds.core.si.event									*
 *  File Name           :  IEventNotFoundException.java  	           			*
 *  Author              :                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   ruchid  $$Date:   May 03 2007 17:07:12  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.si.event;

//[FEATURE_IXTV_START]//
/**
 * <code>IEventNotFoundException</code> represents the Exception for the event
 * which are not able to locate in the list.

 */
public class IEventNotFoundException extends Exception {
	/**
	 * Message Id of the Exception.
	 */
	private long msgID;

	/**
	 * Constructor which takes a message id is as the input.
	 *
	 * @param msgID
	 * 			Message Id of the Exception
	 */
	public IEventNotFoundException(long msgID) {
		this.msgID = msgID;
	}

	/**
	 * Constructor which takes a message id and strings are the input.
	 *
	 * @param msgID
	 * 			Message Id of the Exception
	 * @param msg
	 * 			Input string
	 */
	public IEventNotFoundException(long msgID, String msg) {
		super(msg);
		this.msgID = msgID;
	}

	/**
	 * Method retrieve the message id.
	 *
	 * @return the message id.
	 */
	public long getMessageId() {
		return msgID;
	}
}
//[FEATURE_IXTV_END]//
