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
 *  File Name           :  STBException.java             						*
 *  Author              :  Surendra Singh                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class  to deal with STBException	          			*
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
 * <code>STBException</code> represents the Exception Where Standard Java
 * throws Run Time Exception.
 */
public class STBException extends Exception {
	/**
	 * Exception ID -Illegal Argument.
	 */

	public static final byte ILLEGAL_ARGUMENT = 1;

	/**
	 * Exception ID -Unable to retrieve from NVRAM
	 */
	public static final int NVRAM_GET_FAILED = 2;

	/**
	 * Exception ID -Unable to write in to NVRAM
	 */
	public static final int NVRAM_SET_FAILED = 3;

	/**
	 * Exception ID -Data is not available
	 */
	public static final int DATA_NOT_AVAILABLE = 4;

	private int exceptionID;

	/**
	 * Constructor which takes an exception id as the input.
	 * 
	 * @param exceptionID
	 *            exception Id of the Exception.
	 */
	public STBException(final int exceptionID) {
		super(getMessage(exceptionID));
		this.exceptionID = exceptionID;
	}

	/**
	 * Constructor which takes an exception id and string as the input.
	 * 
	 * @param exception
	 *            exception Id of the Exception.
	 * 
	 * @param msg
	 *            Message String
	 * 
	 */

	public STBException(final int exceptionID, final String msg) {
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

	public static String getMessage(final int exceptionID) {
		String message = null;
		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {
			case ILLEGAL_ARGUMENT:
				message = "Arguments are Illegal";
				break;
			case NVRAM_GET_FAILED:
				message = "NVRAM Get Failed";
				break;

			case NVRAM_SET_FAILED:
				message = "NVRAM Set Failed";
				break;

			case DATA_NOT_AVAILABLE:
				message = "Data Not Available";
				break;

			default:
				message = "";
				break;
			}
		}
		return message;
	}
}
