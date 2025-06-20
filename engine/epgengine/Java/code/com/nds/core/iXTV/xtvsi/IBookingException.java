//[FEATURE_IXTV_START]//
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
 *  Task/Module Name    :  com.nds.core.iXTV.xtvsi									*
 *  File Name           :  IBookingException.java         			*
 *  Author              :  Sunil H                                     	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Booking related Exceptions          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.3  $$Author:   dipankard  $$Date:   Jun 04 2007 23:10:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.iXTV.xtvsi;

import com.nds.buildconfig.BuildConfig;

/**
 * <code>IBookingException</code> represents the Exception for the event which
 * are related to the booking.
 * <p>
 * It will be thrown on different booking operations.
 * </p>
 */
public class IBookingException extends Exception {

	/**
	 * Exception raised due to Invalid Parameters
	 */
	public static final int INVALID_PARAMETER = 0;

	/**
	 * Exception raised due to Booking Failure
	 */
	public static final int BOOKING_FAILED = 1;

	/**
	 * Exception raised if Cancel Fails
	 */
	public static final int CANCEL_FAILED = 2;

	/**
	 * Exception raised if event not found
	 */
	public static final int EVENT_NOT_FOUND = 3;

	/**
	 * Exception raised in case of Invalid Event
	 */
	public static final int INVALID_EVENT = 4;

	/**
	 * Exception raised in case of invalid filters
	 */
	public static final int INVALID_FILTER = 5;

	/**
	 * Exception raised if Get Failed
	 */
	public static final int GET_FAILED = 6;

	/**
	 * Exception raised if set fails
	 */
	public static final int SET_FAILED = 7;

	/**
	 * Exception raised if list is empty
	 */
	public static final int LIST_EMPTY = 8;

	/**
	 * Exception raised if list creation fails
	 */
	public static final int LIST_CREATION_FALIED = 9;

	/**
	 * Exception raised if event is not recorded
	 */
	public static final int EVENT_NOT_RECORDED = 11;

	/**
	 * Exception raised if XTV Fails
	 */
	public static final int XTV_FAILED = 12;

	/**
	 * Exception Raised if event is already booked
	 */
	public static final int ALREADY_BOOKED = 13;

	/**
	 * Exception Raised if maximum number of bookings is exceeded
	 */
	public static final int EXCEEDS_MAX_BOOKINGS = 14;

	/**
	 * Exception Raised if maximum number of collection bookings is exceeded
	 */
	public static final int EXCEEDS_MAX_COLLECTION_BOOKINGS = 20;

	/**
	 * Exception raised if maximum number of Series link bookings is exceeded
	 */
	public static final int UNSUPPORTED_OPERATION = 21;

	/**
	 * Exception raised if system time is not available.
	 */
	public static final int SYSTEM_TIME_NOT_AVAILABLE = 22;

	/**
	 * Exception raised if smart card is not authorized for recording.
	 */
	public static final int XTV_NOT_SUPPORTED = 25;

	/**
	 * Exception raised if smart card is not inserted for current tuned
	 * scrambled service
	 */
	public static final int CARD_NOT_INSERTED = 26;

	/**
	 * Exception raised if smart card is not paired with box for current tuned
	 * scrambled service
	 */
	public static final int CARD_NOT_PAIRED = 27;

	/**
	 * Exception raised if Engine fails to get OPPV Identifier from Catalog.
	 */
	public static final int OPPV_IDENTIFIER_QUERY_FAILED = 29;


	

	/**
	 * Message Id of the Exception.
	 */
	private int msgID;

	/**
	 * Constructor which takes a message id is as the input.
	 * 
	 * @param msgID
	 */
	public IBookingException(final int msgID) {
		this.msgID = msgID;
	}

	/**
	 * Constructor which takes a message id and strings are the input.
	 * 
	 * @param msgID
	 * @param msg
	 */
	public IBookingException(final int msgID, final String msg) {
		super(msg);
		this.msgID = msgID;
	}

	/**
	 * Method returns the message id.
	 * 
	 * @return the message id.
	 */
	public long getMessageId() {
		return msgID;
	}

	/**
	 * Gets the reason for the message in String
	 * 
	 * @see java.lang.Throwable#getMessage()
	 */
	public String getMessage() {
		return getMessage(msgID);
	}

	/**
	 * Gets the reason for the message in String
	 * 
	 * @param exceptionID
	 *            exception identifier range 0 - 14
	 * 
	 * @return String message
	 */
	public static String getMessage(final int exceptionID) {

		String message = null;

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {
			case INVALID_PARAMETER:
				message = "Invalid parameter type";
				break;
			case BOOKING_FAILED:
				message = "Booking an event Failed";
				break;
			case CANCEL_FAILED:
				message = "Booking cancel Failed";
				break;
			case EVENT_NOT_FOUND:
				message = "Event not found";
				break;
			case INVALID_EVENT:
				message = "Invalid Event";
				break;
			case INVALID_FILTER:
				message = "Invalid Filter";
				break;
			case GET_FAILED:
				message = "Unable to get";
				break;
			case SET_FAILED:
				message = "Unable to set";
				break;
			case LIST_EMPTY:
				message = "List Empty";
				break;
			case LIST_CREATION_FALIED:
				message = "List creation failed";
				break;
			case EVENT_NOT_RECORDED:
				message = "Event not recorded";
				break;
			case XTV_FAILED:
				message = "XTV general exception";
				break;
			case UNSUPPORTED_OPERATION:
				message = "Operation not supported";
				break;

			case SYSTEM_TIME_NOT_AVAILABLE:
				message = "System Time Not Available";
				break;

			case OPPV_IDENTIFIER_QUERY_FAILED:
				message = "Unable to get OPPV ID";
				break;

			default:
				message = "Unkown reason";
				break;
			}
		}

		return message;
	}

}
//[FEATURE_IXTV_END]//
