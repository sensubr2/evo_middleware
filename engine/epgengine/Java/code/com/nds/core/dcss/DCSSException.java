/*****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  DCSS extension to STB
 *  Task/Module Name    :  Proj.com.nds.core.dcss
 *  File Name           :  DCSSException.java
 *  Author              :  Sandesh Mainkar
 *  Originated          :
 *  Description         :  DCSS exception class
 *
 *
 ******************************************************************************/
//[FEATURE_DCSS_REPROGRAMMING_START]//
package com.nds.core.dcss;

import com.nds.buildconfig.BuildConfig;

/**
 * <p>
 * <code>DCSSException</code> provide exceptions which are being handled for
 * dcss feature.
 * </p>
 */
public class DCSSException extends Exception {
	
	/**
	 * Exception raised when getReprogrammingStatus fails.
	 */
	public static final int	GET_REPROGRAM_STATUS_FAILED = 1;
		
	/**
	 *  Exception raised when stopReprogramming is called during Reprogram in progress.
	 */
	public static final int	ILLEGAL_STOP_REPROGRAM = 2;
	
	/**
	 * Exception raised when Null listener object is passed to addlistener.
	 */
	public static final int NULL_LISTENER_OBJECT = 3;
	
	/**
	 * Exception raised when Start Reprogram Test fails.
	 */
	public static final int START_REPROGRAM_TEST_FAILED = 4;
	
	/**
	 * Exception raised Start DCSS Reprogram fails.
	 */
	public static final int START_REPROGRAMMING_FAILED = 5;
	
	/**
	 * Exception raised when Stop Reprogram Test fails.
	 */
	public static final int STOP_REPROGRAM_TEST_FAILED = 6;
	
	/**
	 * Exception raised when Stop DCSS Reprogram fails.
	 */
	public static final int STOP_REPROGRAMMING_FAILED = 7;

	/**
	 * Exception raised when start DCSS Reprogram fails with error code 01.
	 */
	public static final int START_REPGRAMMING_STATUS_INVALID_STAGE = 8;

	/**
	 * Exception raised when Start DCSS Reprogram fails with error code 02 .
	 */
	public static final int START_REPGRAMMING_STATUS_UNAVAILABLE_DATA = 9;

	/**
	 * Exception raised when Start DCSS Reprogram fails with error code 03.
	 */
	public static final int START_REPGRAMMING_STATUS_READ_FAILED = 10;

	/**
	 * Exception raised when Start DCSS Reprogram fails with error code 04.
	 */
	public static final int START_REPGRAMMING_STATUS_FAILED_DOWNLOAD = 11;
	
	/**
	 * Exception raised when Start DCSS Testscan fails with error code 05.
	 */
	public static final int START_TESTSCAN_STATUS_FAILED_DCSS_INCORRECT_DATA_IN_APP = 12;
	
	
	
	/**
	 * Exception ID
	 */
	private int exceptionID;

	/**
	 * Empty constructor
	 */
	public DCSSException() {
		exceptionID = 0;
	}

	/**
	 * Constructs a DCSS Exception with the given ID.
	 * 
	 * @param exceptionID
	 *            exception id
	 * 
	 */
	public DCSSException(final int exceptionID) {
		super(getMessage(exceptionID));
		this.exceptionID = exceptionID;
	}

	/**
	 * Constructs a DCSS Exception with the given ID and message
	 * 
	 * @param exceptionID
	 *            exception id
	 * @param msg
	 */
	public DCSSException(final int exceptionID, final String msg) {
		super(msg);
		this.exceptionID = exceptionID;
	}

	/**
	 * Gets the exception ID.
	 * 
	 * @return Exception Id
	 */
	public int getExceptionID() {
		return this.exceptionID;
	}

	/**
	 * Gets the reason for the message in String
	 * 
	 * @param exceptionID
	 *            exception identifier
	 * 
	 * @return String message Reason for the exception
	 */
	public static String getMessage(final int exceptionID) {

		String message = null;
		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {
			case GET_REPROGRAM_STATUS_FAILED:
				message = "GET_REPROGRAM_STATUS_FAILED";
				break;
			case ILLEGAL_STOP_REPROGRAM:
				message = "ILLEGAL_STOP_REPROGRAM";
				break;
			case NULL_LISTENER_OBJECT:
				message = "NULL_LISTENER_OBJECT";
				break;
			case START_REPROGRAM_TEST_FAILED:
				message = "START_REPROGRAM_TEST_FAILED";
				break;
			case START_REPROGRAMMING_FAILED:
				message = "START_REPROGRAMMING_FAILED";
				break;
			case STOP_REPROGRAM_TEST_FAILED:
				message = "STOP_REPROGRAM_TEST_FAILED";
				break;
			case STOP_REPROGRAMMING_FAILED:
				message = "STOP_REPROGRAMMING_FAILED";
				break;
			case START_REPGRAMMING_STATUS_INVALID_STAGE:
				message = "START_REPGRAMMING_STATUS_INVALID_STAGE";
				break;
			case START_REPGRAMMING_STATUS_UNAVAILABLE_DATA:
				message = "START_REPGRAMMING_STATUS_UNAVAILABLE_DATA";
				break;
			case START_REPGRAMMING_STATUS_READ_FAILED:
				message = "START_REPGRAMMING_STATUS_READ_FAILED";
				break;
			case START_REPGRAMMING_STATUS_FAILED_DOWNLOAD:
				message = "START_REPGRAMMING_STATUS_FAILED_DOWNLOAD";
				break;
			case START_TESTSCAN_STATUS_FAILED_DCSS_INCORRECT_DATA_IN_APP:
				message = "START_TESTSCAN_DCSS_INCORRECT_DATA_IN_APP";
				break;
			default:
				message = "Unkown reason";
				break;
			}
		}
		return message;
	}

}
//[FEATURE_DCSS_REPROGRAMMING_END]//