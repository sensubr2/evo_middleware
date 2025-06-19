/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Interface
 *  Task/Module Name    :  com.nds.epg.system.hd
 *  File Name           :  HDException.Java
 *  Author              :  Dipankar Dey
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.system.hd;

import com.nds.buildconfig.BuildConfig;

/**
 * This exception is thrown, whenever any set/get operation w.r.t HD has failed
 */
public class HDException extends Exception {
	/**
	 * If the port is not enabled and trying to set some properties against this
	 * port then this exception will be thrown.
	 */
	public static final int PORT_NOT_ENABLED = 0;

	/**
	 * Invalid parameter is passed during set/get HD settings
	 */
	public static final int HD_INVALID_PARAM = 1;

	/**
	 * During the retrieval of the supported resolutions for a port, if it is
	 * not possible to read the EDID blocks then this exception is thrown.
	 */
	public static final int HD_EDID_BLOCK_READ_ERROR = 2;

	/**
	 * Error in obtaining the video service diagnostic information
	 */
	public static final int HD_DIAGNOSTIC_INFO_ERROR = 3;

	/**
	 * Error raised if Get Fails
	 */
	public static final int GET_FAILED = 4;

	/**
	 * Error raised if set fails
	 */
	public static final int SET_FAILED = 5;

	/**
	 * Error raised if list creation is failed
	 */
	public static final int LIST_CREATION_FAILED = 6;

	private int exceptionID;

	/**
	 * Default constructor. Exception id is set to 0
	 */
	public HDException() {
		exceptionID = 0;
	}

	/**
	 * Constructs a HDException with the given ID and message
	 * 
	 * @param exceptionID
	 *            Id for the exception that is raised
	 * @param msg
	 *            String message corresponding to the exception
	 */
	public HDException(final int exceptionID, final String msg) {
		super(msg);
		this.exceptionID = exceptionID;
	}

	/**
	 * Constructs a HDException with the given ID with a standard string
	 * information
	 * 
	 * @param exceptionID
	 *            Id for the exception that is raised
	 * 
	 */
	public HDException(final int exceptionId) {
		super(getMessage(exceptionId));
		this.exceptionID = exceptionId;
	}

	/**
	 * Gets the Exception Id of the exception that was thrown
	 * 
	 * @return exception identifier
	 */
	public int getExceptionId() {
		return this.exceptionID;
	}

	/**
	 * Gets the reason for the message in String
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

			case PORT_NOT_ENABLED:
				message = "Port not enabled";
				break;

			case HD_INVALID_PARAM:
				message = "Invalid HD Parameter";
				break;

			case HD_EDID_BLOCK_READ_ERROR:
				message = "Cannot Read HD EDID Block";
				break;

			case HD_DIAGNOSTIC_INFO_ERROR:
				message = "HD Diagnostic Error";
				break;

			case GET_FAILED:
				message = "Get Failed";
				break;

			case SET_FAILED:
				message = "Set Failed";
				break;

			default:
				message = "HD Error";

			}
		}
		
		return message;
	}
}
