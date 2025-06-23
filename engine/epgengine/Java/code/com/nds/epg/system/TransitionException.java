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
 *  Task/Module Name    :  com.nds.epg.xtvsi									*
 *  File Name           :  BookingException.java         			*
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
 *  $Revision:   1.3  $$Author:   dipankard  $$Date:   Jun 04 2007 23:10:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */

 package com.nds.epg.system;

import com.nds.buildconfig.BuildConfig;

 /**
 * <code> TransitionException </code> is thrown when a there is no itv transition
 * information is available.
 * This class also gives the reason for the exception being thrown .
 */

 public class TransitionException extends Exception	{

 	/**
	 * Exception Raised due to Invalid Parameters
	 */
	public static final int INVALID_PARAMETER = 0;

 	/**
	 * Exception Raised due to Locator Not Found
	 */

	 public static final int LOCATOR_NOT_FOUND = 1;

	 /**
	  * Exception Raised due to Key Code query for non key press event
	  */
	 
	  public static final int NON_KEY_PRESS_EVENT = 2;

	/**
	 * Exception Raised due to device has not found.
	 */

	public static final int DEVICE_NOT_FOUND = 3;

	/**
	 * Exception Raised when no device information is available.
	 */

	public static final int DATA_NOT_AVAILABLE = 4;

	/**
	 * Message Id of the Exception.
	 */
     private int msgID;

     /**
	 * Constructor which takes a message id is as the input.
	 * 
	 * @param msgID
	 */
	public TransitionException(final int msgID) {
		this.msgID = msgID;
	}

	/**
	 * Constructor which takes a message id and strings are the input.
	 * 
	 * @param msgID
	 * @param msg
	 */
	public TransitionException(final int msgID, final String msg) {
		super(msg);
		this.msgID = msgID;
	}

	/**
	 * Method reterview the message id.
	 * 
	 * @return the message id.
	 */
	public int getMessageId() {
		return msgID;
	}

	/**
	 * Gets the reason for the message in String
	 * 
	 * @see java.lang.Throwable#getMessage()
	 */
	public String getMessage() {
		return (getMessage(msgID));
	}

	/**
	 * Gets the reason for the message in String
	 * 
	 * @param exceptionID
	 *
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

			case LOCATOR_NOT_FOUND:
				message = "Locator not found";
				break;

			case DEVICE_NOT_FOUND:
				message = "Device not found";
				break;

			case DATA_NOT_AVAILABLE:
				message = "Data not available";
				break;

			default:
				message = "Unkown reason";
				break;
			}
		}
		
		return message;
	}

}
			

