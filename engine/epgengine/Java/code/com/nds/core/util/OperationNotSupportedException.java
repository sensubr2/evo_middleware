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
 *  Task/Module Name    :  com.nds.core.util									*
 *  File Name           :  OperationNotSupportedException.java             		*
 *  Author              :  Surendra Singh                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to throw the 								*
 *  						OperationNotSupportedException	          			*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   surendras  $$Date:   Apr 30 2007 12:28:16  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.util;

import com.nds.buildconfig.BuildConfig;

/**
 * <code>OperationNotSupportedException</code> represents the Exception for the
 * Method which could not be be supported.
 */
public class OperationNotSupportedException extends RuntimeException {
	/**
	 * Exception ID -Operation not supported for read only list
	 */
	public static final int OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST = 1;

	/**
	 * Exception ID -Operation not supported for list type LIST_TYPE_UNIQUE
	 */
	public static final int OPERATION_NOT_SUPPORTED_ON_LIST_TYPE_UNIQUE = 2;

	/**
	 * Exception ID -Operation not supported for list type LIST_TYPE_AUTO
	 */
	public static final int OPERATION_NOT_SUPPORTED_ON_LIST_TYPE_AUTO = 3;

	/**
	 * Exception ID -Operation not supported for Profile.
	 */
	public static final int OPERATION_NOT_SUPPORTED_ON_PROFILE = 4;

	/**
	 * Exception ID -Operation not supported for Profile.
	 */
	public static final int SET_OPERATION_NOT_SUPPORTED = 5;

	/**
	 * Exception ID - VideoControl Opeeration not supported in Player Context
	 */
	public static final int VIDEO_CONTROL_OPERATION_NOT_SUPPORTED = 6;

	private int exceptionID;

	/**
	 * Constructor which takes a exception id as the input.
	 * 
	 * @param exceptionID
	 *            exception Id of the Exception.
	 */
	public OperationNotSupportedException(final int exceptionID) {
		super(getMessage(exceptionID));
		this.exceptionID = exceptionID;
	}

	/**
	 * Constructor which takes a exception id and string as the input.
	 * 
	 * @param exceptionID
	 *            exception Id of the Exception.
	 * @param msg
	 *            Message String
	 */
	public OperationNotSupportedException(final int exceptionID, final String msg) {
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

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {
			case OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST:
				message = "Operation not supported on read only list";
				break;

			case OPERATION_NOT_SUPPORTED_ON_LIST_TYPE_UNIQUE:
				message = "Operation not supported on List Type Unique";
				break;
			case SET_OPERATION_NOT_SUPPORTED:
				message = " Set Operation not supported for this method";
				break;
			case VIDEO_CONTROL_OPERATION_NOT_SUPPORTED:
				message = "Video Control operation not supported for this method";
				break;

			default:
				break;
			}
		}
		return message;
	}
}
