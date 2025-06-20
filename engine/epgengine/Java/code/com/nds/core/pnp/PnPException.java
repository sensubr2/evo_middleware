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
 *  Task/Module Name    :  Proj.com.nds.core.PnP                  				*
 *  File Name           :  PnPException.java	     	        				*
 *  Author              :  Rajesh Jain                                	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Plug and Play Device Exceptions                    	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *
 *                                                                             	*
 ****************************************************************************** */



package com.nds.core.pnp;

import com.nds.buildconfig.BuildConfig;

public class PnPException extends Exception {

	/**
	 * Exception ID - Invalid Action Type
	 */
	public static final int INVALID_ACTION_TYPE = 0;

	/**
	* Exception ID - No Information Available.
	*/

	public static final int NO_INFORMATION_AVAILABLE = 1;

	/**
	 *  Exception ID
	 */
	private int exceptionID;

	/**
	 * Empty constructor
	 */
	public PnPException() {
		exceptionID = 0;
	}

	/**
	 * Constructs a PnPException with the given ID
	 *
	 * @param exceptionID
	 *			exception id
	 *
	 */
	public PnPException(final int exceptionID) {
		super(getMessage(exceptionID));
		this.exceptionID = exceptionID;
	}

	/**
	 * Constructs a PnPException with the given ID and message
	 *
	 * @param exceptionID
	 * 			exception id
	 * @param msg
	 */
	public PnPException(final int exceptionID, final String msg) {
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
	 * @return String message
	 * 			Reason for the exception
	 */
	public static String getMessage(final int exceptionID) {

		String message = null;

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {
			case INVALID_ACTION_TYPE:
				message = "Invalid Action Type";
				break;
			case NO_INFORMATION_AVAILABLE:
				message = "No Information Available";

			default:
				message = "Unrecognised exception";
			}
		}
		
		return message;
	}
}

