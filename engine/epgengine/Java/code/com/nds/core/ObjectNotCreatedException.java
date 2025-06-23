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
 *  Task/Module Name    :  com.nds.core											*
 *  File Name           :  ObjectNotCreatedException.java             			*
 *  Author              :  Surendra Singh                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   surendras  $$Date:   Apr 30 2007 12:28:16  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core;

import com.nds.buildconfig.BuildConfig;

/**
 * <code>ObjectNotCreatedException</code> represents the Exception for the
 * Object which could not be created
 */

public class ObjectNotCreatedException extends Exception {
	/**
	 * Exception ID -Number of List exceeded the MAX Limit
	 */
	public static final int NUM_LIST_EXCEED_MAX_GENERAL_LIST_CAPACITY = 1;

	/**
	 * Exception ID -Number of List exceeded the MAX Limit for Favourite List
	 */
	public static final int NUM_LIST_EXCEED_MAX_FAVOURITE_LIST_CAPACITY = 2;

	/**
	 * Exception ID -Number of List exceeded the MAX Limit for Block List
	 */
	public static final int NUM_LIST_EXCEED_MAX_BLOCK_LIST_CAPACITY = 3;

	/**
	 * Exception ID -Number of List exceeded the MAX Limit for Category List
	 */
	public static final int NUM_LIST_EXCEED_MAX_CATEGORY_LIST_CAPACITY = 4;

	/**
	 * Exception ID -Number of List exceeded the MAX Limit for Search Other
	 * Network List.
	 */
	public static final int NUM_LIST_EXCEED_MAX_OTHER_NETWORK_SEARCH_LIST_CAPACITY = 5;
	/**
	 * Exception ID -Number of List exceeded the MAX Limit for Stored Other
	 * Network List.
	 */
	public static final int NUM_LIST_EXCEED_MAX_OTHER_NETWORK_STORED_LIST_CAPACITY = 6;

	/**
	 * Exception ID -Number of List exceeded the MAX Limit device list
	 */
	public static final int NUM_LIST_EXCEED_MAX_DEVICE_LIST_CAPACITY = 7;

	/**
	 * Exception ID -Number of List exceeded the MAX Limit for Auto Favourite list.
	 */
	public static final int NUM_LIST_EXCEED_MAX_AUTO_FAVOURITES_LIST_CAPACITY = 8;

	/**
	 * Exception ID -Number of List exceeded the MAX Limit for Profile Service
	 * list.
	 */
	public static final int NUM_LIST_EXCEED_MAX_PROFILE_SERVICE_LIST_CAPACITY = 9;
	
	private int exceptionID;

	/**
	 * Constructor which takes a exception id as the input.
	 * 
	 * @param exceptionID
	 *            exception Id of the Exception.
	 */
	public ObjectNotCreatedException(final int exceptionID) {
		super(getMessage(exceptionID));
		this.exceptionID = exceptionID;
	}

	/**
	 * Constructor which takes a exception id and string as the input.
	 * 
	 * @param exception
	 *            exception Id of the Exception.
	 * @param msg
	 *            Message String
	 */
	public ObjectNotCreatedException(final int exceptionID, final String msg) {
		super(msg);
		this.exceptionID = exceptionID;
	}

	/**
	 * Method is used to get the exception id.
	 * 
	 * @return the exception id.
	 */
	public int getExceptionID() {
		return this.exceptionID;
	}

	/**
	 * Gets the error message of the id specified
	 * 
	 * @param exceptionID
	 *            exception identifier
	 * 
	 * @return String message
	 */
	public static String getMessage(final int exceptionID) {
		String message = null;

		if (BuildConfig.IS_DEBUG_BUILD){
			switch (exceptionID) {
			case NUM_LIST_EXCEED_MAX_GENERAL_LIST_CAPACITY:
				message = "Number of List exceeded the MAX Limit";
				break;
			case NUM_LIST_EXCEED_MAX_FAVOURITE_LIST_CAPACITY:
				message = 
						"Number of List exceeded the MAX Limit for Favourite List";
				break;
			case NUM_LIST_EXCEED_MAX_BLOCK_LIST_CAPACITY:
				message = 
						"Number of List exceeded the MAX Limit for Block List";
				break;
			case NUM_LIST_EXCEED_MAX_CATEGORY_LIST_CAPACITY:
				message = 
						"Number of List exceeded the MAX Limit for Service Category List";
				break;
			case NUM_LIST_EXCEED_MAX_OTHER_NETWORK_SEARCH_LIST_CAPACITY:
				message = 
						"Number of List exceeded the MAX Limit for Other Network Search List";
				break;
			case NUM_LIST_EXCEED_MAX_OTHER_NETWORK_STORED_LIST_CAPACITY:
				message = 
						"Number of List exceeded the MAX Limit for Other Network Stored List";
				break;
			case NUM_LIST_EXCEED_MAX_DEVICE_LIST_CAPACITY:
				message = 
						"Number of List exceeded the MAX Limit for Device List";
				break;
			case NUM_LIST_EXCEED_MAX_AUTO_FAVOURITES_LIST_CAPACITY:
				message = 
						"Number of List exceeded the MAX Limit for Auto Favourite List";
				break;
			default:
				message = "Number of List exceeded the MAX Limit";
				break;
			}
		}
		return message;
	}
}
