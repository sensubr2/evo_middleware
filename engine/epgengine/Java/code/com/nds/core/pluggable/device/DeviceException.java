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
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  com.nds.core.pluggable.device                  		*
 *  File Name           :  DeviceException.java	     	        				*
 *  Author              :  Surendra Singh                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Device Exceptions                    				*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *																				*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.pluggable.device;

import com.nds.buildconfig.BuildConfig;

/**
 * Class provides Device Exception.
 */
public class DeviceException extends Exception {

	/**
	 * Exception ID - Operation not supported by the Device.
	 */
	public static final int OPERATION_NOT_SUPPORTED = 1;

	/**
	 * Exception ID - Invalid Operation.
	 */

	public static final int INVALID_OPERATION = 2;

	/**
	 * Exception ID - Operation failed.
	 */

	public static final int OPERATION_FAILED = 3;

	/**
	 * Exception ID
	 */
	private int exceptionID;

	/**
	 * Empty constructor
	 */
	public DeviceException() {
		exceptionID = 0;
	}

	/**
	 * Constructs a PnPException with the given ID
	 * 
	 * @param exceptionID
	 *            exception id
	 * 
	 */
	public DeviceException(final int exceptionID) {
		super(getMessage(exceptionID));
		this.exceptionID = exceptionID;
	}

	/**
	 * Constructs a PnPException with the given ID and message
	 * 
	 * @param exceptionID
	 *            exception id
	 * @param msg
	 */
	public DeviceException(final int exceptionID, final String msg) {
		super(msg);
		this.exceptionID = exceptionID;
	}

	/**
	 * Gets the exception ID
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
			case OPERATION_NOT_SUPPORTED:
				message = "Operation not supported by the device";
				break;
			case INVALID_OPERATION:
				message = "Invalid operation on device";
				break;
			case OPERATION_FAILED:
				message = "Operation failed on device";
				break;
			default:
				message = "Unrecognised exception";
				break;
			}
		}
		return message;
	}
}
