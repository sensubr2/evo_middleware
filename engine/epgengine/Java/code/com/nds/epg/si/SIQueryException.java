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
 *  Task/Module Name    :  com.nds.core.epg.si									*
 *  File Name           :  SIQueryResponse.java                   				*
 *  Author              :  Dipankar Dey                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Generic SI Query Response object    					*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     $$Author:     $$Date:   May 03 2007 16:50:14  $				*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.si;

import com.nds.buildconfig.BuildConfig;

public class SIQueryException extends Exception {
	public static final int INVALID_QUERY_TYPE = 0;

	public static final int UNABLE_TO_CANCEL_REQUEST = 1;

	public static final int INVALID_QUERY_HANDLE_PASSED_TO_CANCEL_REQUEST = 2;

	/**
	 * Message Id of the Exception.
	 */
	private long msgID;

	/**
	 * Constructor which takes a message id is as the input.
	 * 
	 * @param msgID
	 *            Message Id of the Exception.
	 */
	public SIQueryException(final long msgID) {
		super(getMessage((int) msgID));
		this.msgID = msgID;
	}

	/**
	 * Constructor which takes a message id and string as the input
	 * 
	 * @param msgID
	 *            Message Id of the Exception.
	 * @param msg
	 *            Input string
	 */
	public SIQueryException(final long msgID, final String msg) {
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

	private static String getMessage(final int id) {
		String str = null;
		if (BuildConfig.IS_DEBUG_BUILD){
			switch (id) {
			case INVALID_QUERY_TYPE:
				str = "Invalid query type passed!!";
				break;
			case UNABLE_TO_CANCEL_REQUEST:
				str = "Unable to cancel the request!!";
				break;
			case INVALID_QUERY_HANDLE_PASSED_TO_CANCEL_REQUEST:
				str = "Invalid query handle passed to cancel the request!!";
				break;
			default:
				str = "SIQueryException:: Unknown reason!!";
			}
		}
		return str;
	}
}
