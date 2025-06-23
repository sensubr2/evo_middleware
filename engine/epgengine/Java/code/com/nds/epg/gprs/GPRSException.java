/* ****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  GPRS Support on STB
 *  Task/Module Name    :  com.nds.epg.gprs
 *  File Name           :  GPRSException.java
 *  Author              :  
 *  Originated          :
 *  Description         :  GPRSException class
 *
 *
 ******************************************************************************/
package com.nds.epg.gprs;

import com.nds.buildconfig.BuildConfig;

/**
 * <p>
 * <code>GPRSException</code> provide exceptions which are being handled for
 * GPRS.
 * </p>
 */
public class GPRSException extends Exception {

	/**
	 * If the Call to the API fails this exception will be thrown.
	 */
	public static final int OPERATION_FAILED = 1;

	/**
	 * Exception raised when start scan request fails.This could happen because
	 * Device is in InactiveState<br>
	 */
	public static final int SCAN_REQUEST_FAILED_DEVICE_INACTIVE = 2;

	/**
	 * Exception raised when start scan request fails.This could happen because
	 * Device is in state other than Inactive/Active State<br>
	 */
	public static final int SCAN_REQUEST_FAILED_DEVICE_STATE_UNKNOWN = 3;

	/**
	 * Exception raised if Base station list creation fails at Native.
	 */
	public static final int BASE_STATION_LIST_CREATION_FAILED = 4;

	/**
	 * Returned when memory is not available for performing the request
	 */
	public static final int MEMORY_UNAVAILABLE = 5;

	/**
	 * This Exception will be thrown if the application tries to commit the
	 * station list if the Scan is not sucessful.
	 */
	public static final int COMMIT_FAILED_SCAN_NOT_SUCCESSFUL = 6;

	/**
	 * Exception ID
	 */
	private int exceptionID;

	/**
	 * Empty constructor
	 */
	protected GPRSException() {
		super();
		exceptionID = 0;
	}

	/**
	 * Constructs a GPRS Exception with the given ID.
	 * 
	 * @param exceptionID
	 *            exceptionid
	 * 
	 */
	public GPRSException(final int exceptionID) {
		super(getMessage(exceptionID));
		this.exceptionID = exceptionID;
	}

	/**
	 * Constructs a GPRS Exception with the given ID and message
	 * 
	 * @param exceptionID
	 *            exception id
	 * @param msg
	 */
	protected GPRSException(final int exceptionID, final String msg) {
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
	 * Gets the exception reason in form of the String Message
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

			case OPERATION_FAILED:
				message = "SCAN_REQUEST_FAILED_DEVICE_INACTIVE";
				break;

			case SCAN_REQUEST_FAILED_DEVICE_INACTIVE:
				message = "SCAN_REQUEST_FAILED_DEVICE_INACTIVE";
				break;

			case SCAN_REQUEST_FAILED_DEVICE_STATE_UNKNOWN:
				message = "SCAN_REQUEST_FAILED_DEVICE_STATE_UNKNOWN";
				break;

			case BASE_STATION_LIST_CREATION_FAILED:
				message = "BASE_STATION_LIST_CREATION_FAILED";
				break;

			case MEMORY_UNAVAILABLE:
				message = "MEMORY_UNAVAILABLE";
				break;

			case COMMIT_FAILED_SCAN_NOT_SUCCESSFUL:
				message = "COMMIT_FAILED_SCAN_NOT_SUCCESSFUL";
				break;

			default:
				message = "Unkown reason";
				break;
			}
		}
		return message;
	}
}