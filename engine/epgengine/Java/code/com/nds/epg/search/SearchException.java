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
 *  Task/Module Name    :  com.nds.epg.search									*
 *  File Name           :  SearchException.java 								*
 *  Author              :  Raghu G				                              	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Exception class for Search 				          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.search;

import com.nds.buildconfig.BuildConfig;


/**
 * <code>SearchException </code> is thrown when the search was unsuccesful. The
 * reason of failure could be : a) invalid filter used, b) previous search not
 * complete or c) search failed
 * 
 */
public class SearchException extends Exception {

	/**
	 * Invalid number of events passed as an argument to update(...) method of
	 * SearchList.
	 */
	public static final int INVALID_NUMBER_OF_EVENTS = -1;

	/**
	 * Invalid Search criteria
	 */
	public static final int INVALID_SEARCH_FILTER = 0;

	/**
	 * duplicate search condition
	 */
	public static final int DUPLICATE_SEARCH = 1;

	/**
	 * previous search not yet complete.
	 */
	public static final int PREVIOUS_SEARCH_NOT_COMPLETE = 2;

	/**
	 * Search failed
	 */
	public static final int SEARCH_FAILED = 3;

	/**
	 * Thrown when an Invalid Event is asking for AZ Exception
	 */
	public static final int INVALID_EVENT = 4;

	/**
	 * Thrown when an Invalid search type has been provided
	 */
	public static final int INVALID_SEARCH_TYPE = 5;

	/**
	 * Thrown when failed to create result list
	 */
	public static final int RESULT_LIST_CREATION_FAILED = 6;

	/**
	 * Exception message ID
	 */
	private int msgID;

	/**
	 * Constructs a new exception with default string as its detail
	 * message corresponding to the msgID
	 * @param msgID is the exception identifier
	 */
	public SearchException(final int msgID) {
		super(getMessage(msgID));
		this.msgID = msgID;
	}

	/**
	 * Constructs a new exception with the given messageID and string message as
	 * its detail message.
	 * @param msgID is the exception Identifier
	 * @param msg is the detailed string for the exception
	 */
	public SearchException(final int msgID, final String msg) {
		super(msg);
		this.msgID = msgID;
	}

	/**
	 * Gets the message ID of the exception
	 * 
	 * @return message ID for the exception
	 */
	public int getMessageId() {
		return msgID;
	}

	/**
	 * Gets the string corresponding to the exception Id
	 * 
	 * @return The String corresponding to the exception Id
	 * @see java.lang.Throwable#getMessage()
	 */
	public String getMessage() {
		return (getMessage(msgID));
	}

	/**
	 * Gets the reason for the exception in String
	 * 
	 * @param messageId
	 *            exception identifier
	 * 
	 * @return String message for the message Id
	 */
	public static String getMessage(final int messageId) {

		String message = null;

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (messageId) {
			case DUPLICATE_SEARCH:
				message = "Duplicate search";
				break;
			case INVALID_SEARCH_FILTER:
				message = "Invalid Filter";
				break;
			case PREVIOUS_SEARCH_NOT_COMPLETE:
				message = "Previous search incomplete";
				break;
			case SEARCH_FAILED:
				message = "Searching failed";
				break;
			case INVALID_EVENT:
				message = "Invalid Event";
				break;
			case INVALID_SEARCH_TYPE:
				message = "Invalid Search Type";
				break;
			case INVALID_NUMBER_OF_EVENTS:
				message = 
						"Invalid number of events passed as an argument to update(...)";
				break;
			case RESULT_LIST_CREATION_FAILED:
				message = "Failed to create result list";
				break;
			default:
				message = "Unkown reason";
				break;
			}
		}
		
		return message;
	}
}
