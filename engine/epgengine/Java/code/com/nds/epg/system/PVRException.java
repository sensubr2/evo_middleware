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
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  PVRException.java             						*
 *  Author              :  Kunal Kishor                                         *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class to deal with PVR Exceptions          			*
 *                      :                                                      	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system;

import com.nds.buildconfig.BuildConfig;

/**
 * <code>PVRException</code> is thrown, whenever the PVR related system 
 * operations to be performed are unsuccessful. i.e setting PVR mode 
 * with XTV has failed. 
 */
public class PVRException extends Exception {

	/**
	 * Exception ID - Unable to enable PVR mode
	 * 
	 *  @see SystemManager#enablePVRMode()
	 */
	public static final int PVR_MODE_SET_FAILED = 1;

	/**
      * Exception ID - Unable to enable Degraded mode
      * 
      *  @see SystemManager#enableDegradedMode()
      */
       public static final int DEGRADED_MODE_SET_FAILED = 2;


	private int exceptionID;

	/**
	 * Constructor which takes an exception id as the input.
	 * 
	 * @param exceptionID
	 *            exception Id of the Exception.
	 */
	public PVRException(final int exceptionID) {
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

	public PVRException(final int exceptionID, final String msg) {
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
			case PVR_MODE_SET_FAILED:
				message = "Enable PVR MODE Failed";
				break;
			default:
				message = "Unknown Error";
				break;
			}
		}
		return message;
	}
}
