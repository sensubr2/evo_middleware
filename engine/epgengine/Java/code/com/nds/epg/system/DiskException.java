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
 *  Project Name        :  
 *  Task/Module Name    :  com.nds.epg.videoguard
 *  File Name           :  VideoGuardException.java
 *  Author              :  Latish Gianchandani
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.1  $$Author:   satisha  $$Date:   Apr 27 2007 18:01:22  $
 *
 ******************************************************************************/

package com.nds.epg.system;

import com.nds.buildconfig.BuildConfig;

/**
 * This exception is thrown, whenever the disk related operations to be
 * performed are unsuccessful. 
 */
public class DiskException extends Exception {

	/**
	 * Disk Operation like, format disk etc. failed
	 */
	public static final int DISK_OPERATION_FAILED = 1;

	/**
	 * Disk info not avaiable
	 */
	public static final int DISK_INFO_UNAVAILABLE = 2;

	/**
	 * Unable to get the parameter
	 */
	public static final int GET_FAILED = 3;

	/**
	 * Unable to set the parameter
	 */
	public static final int SET_FAILED = 4;



	/**
	 * Exception ID
	 */
	private int exceptionID;

	/**
	 * Constructs a Disk Exception object
	 */
	public DiskException() {
		super();
	}

	/**
	 * Constructs a Disk Exception object, with the given identifier and
	 * message
	 * 
	 * @param exceptionId
	 * 		  Disk Exception Id In between 1-4 
	 * @param message
	 */
	public DiskException(final int exceptionId, final String message) {
		super(message);
		this.exceptionID = exceptionId;
	}

	/**
	 * Constructs a Disk Exception object, with the given identifier and
	 * message
	 * 
	 * @param exceptionId
	 * 		  Disk Exception Id must be between 1-4
	 * @param message
	 */
	public DiskException(final int exceptionId) {
		super(getMessage(exceptionId));
		this.exceptionID = exceptionId;
	}

	/**
	 * Gets the Exception Id of the exception that was thrown
	 * 
	 * @return Exception Id in between 1-4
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
	 * 			DISK_OPERATION_FAILED
	 * 			DISK_INFO_UNAVAILABLE
	 * 			GET_FAILED
	 * 			SET_FAILED
	 */
	public static String getMessage(final int exceptionID) {

		String message = null;

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {

			case DISK_INFO_UNAVAILABLE:
				message = "Disk info unavailable";
				break;

			case DISK_OPERATION_FAILED:
				message = "Disk operation failed";
				break;

			case GET_FAILED:
				message = "Get operation failed";
				break;

			case SET_FAILED:
				message = "Set operation failed";
				break;

			default:
				message = "Unrecognised exception";
			}
		}
		
		return message;
	}
}
