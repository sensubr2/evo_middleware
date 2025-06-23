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
 *  Task/Module Name    :  com.nds.core.lang									*
 *  File Name           :  ClassLoaderException.java         					*
 *  Author              :  Satish Ambati                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with class loader module	        *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.3  $$Author:   dipankard  $$Date:   Jun 04 2007 23:10:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.lang;

/**
 * <code>ClassLoaderException</code> represents the Exception which are
 * related to the class loading.
 */
public class ClassLoaderException extends Exception {

	/**
	 * Exception Raised due to Invalid Parameters
	 */
	public static final byte INVALID_PARAMETER = 0;

	/**
	 * Exception Raised due to memory not available
	 */
	public static final byte MEMORY_NOT_AVAILABLE = 1;

	/**
	 * Exception Raised when maximum allowed fdr loading exceeds.
	 */
	public static final byte EXCEEDS_MAX_ALLOWED_FDR_LOADING = 2;

	/**
	 * Exception Raised due to unknown format of FDR file.
	 */
	public static final byte UNKNOWN_FORMAT = 3;

	/**
	 * Exception Raised due to virtual machine failure.
	 */
	public static final byte VM_ERROR = 4;

	/**
	 * Exception Raised due to the invalid fdr handle passed.
	 */
	public static final int INVALID_FDR_HANDLE = 5;

	/**
	 * Exception Raised when the maximum class limit exceeds.
	 */
	public static final int ERROR_EXCEEDS_CLASS_LIMIT = 6;

	/**
	 * Message Id of the Exception.
	 */
	private int msgID;

	/**
	 * Constructor which takes a message id is as the input.
	 *
	 * @param msgID  Identifier for the exception.
	 */
	public ClassLoaderException(final int msgID) {
		this.msgID = msgID;
	}

	/**
	 * Constructor which takes a message id and strings are the input.
	 *
	 * @param msgID    Identifier for the exception.
	 * @param msg      Message describing the exception.
	 */
	public ClassLoaderException(final int msgID, final String msg) {
		super(msg);
		this.msgID = msgID;
	}

	/**
	 * Method to retrieve the message id for the exception.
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
	 *            exception identifier range 0 - 5
	 * 
	 * @return String message
	 */
	public static String getMessage(final int exceptionID) {
		String message = null;

		/*if (BuildConfig.IS_DEBUG_BUILD) {*/
		switch (exceptionID) {
		case INVALID_PARAMETER:
			message = "Invalid parameter type";
			break;

		case MEMORY_NOT_AVAILABLE:
			message = "Memory not available";
			break;

		case EXCEEDS_MAX_ALLOWED_FDR_LOADING:
			message = "Exceed for max allowed fdr loading";
			break;

		case UNKNOWN_FORMAT:
			message = "Fdr file unknown format";
			break;

		case VM_ERROR:
			message = "VM error in initialization";
			break;

		case INVALID_FDR_HANDLE:
			message = "Invalid file handle";
			break;

		case ERROR_EXCEEDS_CLASS_LIMIT:
			message = "Exceeds the class limit";
			break;

		default:
			message = "Unknown reason";
			break;
		}
		/*}*/
		return message;
	}
}