/* ***************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  DTV
 *  Task/Module Name    :  com.nds.epg.system.setup
 *  File Name           :  ControlException.java
 *  Author              :  Raghug
 *  Originated          :
 *  Description         :
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.system;

import com.nds.buildconfig.BuildConfig;

/**
 * <code> ControlException </code> is thrown when a control operation failed.
 * This class also gives the reason for the exception being thrown .
 */
public class ControlException extends Exception {

	/**
	 * Exception ID - Get Operation Failed
	 */
	public static final int GET_OPERATION_FAILED = 0;

	/**
	 * Exception ID -Set operation failed
	 */
	public static final int SET_OPERATION_FAILED = 1;

	/**
	 * Exception ID -operation unsupported
	 */
	public static final int OPERATION_UNSUPPORTED = 2;

	/**
	 * Exception ID - hardware limitation
	 */
	public static final int HARDWARE_LIMITATION = 3;

	/**
	 * Exception ID - invalid parameter
	 */
	public static final int INVALID_PARAMETER = 4;
	
	/**
	 * Exception ID - DHCP Server not available to get IP Diagnostics
	 */
	public static final int DHCP_SERVER_NOT_AVAILABLE = 5;

	/**
	  * Exception ID - beep sound couldnt be made
	  */
	public static final int BLEEP_FAILED = 6;

	/**
	  * Exception ID - software download operation fails
	  */
	public static final int DOWNLOAD_OPERATION_FAILED = 7;

	/**
	  * Exception ID - set timer failed
	  */
	public static final int SET_TIMER_FAILED = 8;

	/**
	  * Exception ID - third party software download operation fails
	  */
	public static final int TP_SOFTWARE_DOWNLOAD_FAILED = 9;

	/**
	  * Exception ID - unable to get third party software info
	  */
	public static final int GET_TP_SOFTWARE_INFO_FAILED = 10;
	
	/**
	 * Exception ID - tries to enable/disable SIMonitoring feature when
	 * SIMonitoring is already in enabled/disabled state.
	 */
	public static final int SI_MONITORING_IN_SAME_STATE = 11;
	
	/**
	 * stores the Exception ID
	 */
	private int exceptionID;

	/**
	 * Empty constructor
	 */
	public ControlException() {
		exceptionID = 0;
	}

	/**
	 * Constructs a PersistentStoreException with the given ID and message
	 * 
	 * @param exceptionID
	 *			In between 0-3		
	 *
	 */
	public ControlException(final int exceptionID) {
		super(getMessage(exceptionID));
		this.exceptionID = exceptionID;
	}

	/**
	 * Constructs a PersistentStoreException with the given ID and message
	 * 
	 * @param exceptionID
	 * 			In between 0-3
	 * @param msg
	 */
	public ControlException(final int exceptionID, final String msg) {
		super(msg);
		this.exceptionID = exceptionID;
	}

	/**
	 * Gets the exception ID
	 * 
	 * @return Exception Id in between 0 -3 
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
	 * @return String message 
	 * 			The cause for the exception
	 */
	public static String getMessage(final int exceptionID) {

		String message = null;
		
		if (BuildConfig.IS_DEBUG_BUILD) {

			switch (exceptionID) {

				case GET_OPERATION_FAILED:
					message = "Get operation failed";
					break;

				case HARDWARE_LIMITATION:
					message = "Hardware Limitation";
					break;

				case OPERATION_UNSUPPORTED:
					message = "Operation unsopported";
					break;

				case SET_OPERATION_FAILED:
					message = "Operation Failed";
					break;

				case INVALID_PARAMETER:
					message = "Invalid Parameter";
					break;
					
				case DHCP_SERVER_NOT_AVAILABLE:
					message = "DHCP Server is not Available to get IP Diganostics";
					break;

				case BLEEP_FAILED:
					message = "beep sound couldnt be made";
					break;
					
				case DOWNLOAD_OPERATION_FAILED:
					message = "Download operation failed";
					break;
					
				case SET_TIMER_FAILED:
					message = "timer could not be set";
					break;
					
				case TP_SOFTWARE_DOWNLOAD_FAILED:
					message = "Third party software download operation failed";
					break;
					
				case GET_TP_SOFTWARE_INFO_FAILED:
					message = "Unable to get third party software info";
					break;
					
				default:
					message = "Unrecognised exception";
			}
		}
		return message;
    }
}
