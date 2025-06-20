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
 *  Task/Module Name    :  com.nds.core.media									*
 *  File Name           :  MediaException.java                     				*
 *  Author              :  Vijay Prakash  	                                    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Exception class for Media package.					*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification                      										*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   vijayp  $$Date:     						$ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.media;

import com.nds.buildconfig.BuildConfig;

/**
 * This exception is raised by MEDIA classes to indicate various error
 * conditions
 */
public class MediaException extends Exception {

	/** An exception code to signal that no Ethernet connection is available. */
	public static final int MEDIA_ERROR_NO_ETHERNET_CONN = 1;

	/** An exception code to signal that no IP network connection is available. */
	public static final int MEDIA_ERROR_NO_IP_NETWORK_CONN = 2;

	/** An exception code to signal that no OIG connection is available. */
	public static final int MEDIA_ERROR_NO_OIG_CONN = 3;

	/** An exception code to signal that an unknown error has occured. */
	public static final int MEDIA_ERROR_UNKNOWN = 4;

	/** An exception code to signal that no SRM connection is available. */
	public static final int MEDIA_ERROR_NO_SRM_CONN = 5;

	/** An exception code to signal that no video server connection is available. */
	public static final int MEDIA_ERROR_NO_SERVER_CONN = 6;

	/**
	 * An exception code to signal that the requested operation is not
	 * supported.
	 */
	public static final int MEDIA_ERROR_FEATURE_NOT_SUPPORTED = 7;

	/**
	 * An exception code to signal that the STB has already been tuned to the IP
	 * stream associated with the session
	 */
	public static final int MEDIA_ERROR_ALREADY_TUNED = 8;

	/**
	 * An exception code to signal that the STB is not having the MEDIA
	 * Diagnostics information.
	 */
	public static final int MEDIA_DIAGNOSTICS_NOT_AVAILIBLE = 9;

	/**
	 * An exception code to signal that fail to set SNMP information with lower
	 * layers.
	 */
	public static final int MEDIA_SNMP_SET_FAILED = 10;

	/**
     * An exception code to signal that ip carrier are not present.
     */
     public static final int MEDIA_IP_CARRIER_NOT_PRESENT = 34 ;

	/**
	 * MEDIA GROUP ID ACQUISATION STATUS
	 */
	/** An exception code to signal that the group id has not acquired Yet */
	public static final int STATUS_GROUP_ID_NOT_ACQUIRED_YET = 0xFFEE;

	/**
	 * An exception code to signal that the group id has not acquired bcz of
	 * network conectivity lost
	 */
	public static final int STATUS_NETWORK_CONNECTIVITY_LOST = 0xFFEF;

	/** An exception code to signal that the group id acquistion is asynchronous */
	public static final int STATUS_ASYNCHRONOUS = 0xFFF0;

	/** An exception code to signal that the group id acquisation is in progress */
	public static final int STATUS_GROUP_ID_ACQUISITION_IN_PROGRESS = 0xFFED;

	/** An exception code to signal that error in group id acquisation * */
	public static final int STATUS_GROUP_ID_ACQ_ERROR = 0xFFFF;

	// /////////////////////////////
	// // private members ///////
	// /////////////////////////////
	/**
	 * The actual code associated with this exception.
	 */
	private int errorCode;

	/**
	 * Default constructor. The error code would be set to MEDIA_ERROR_UNKNOWN.
	 */
	public MediaException() {
		super();
		errorCode = MEDIA_ERROR_UNKNOWN;
	}

	/**
	 * Constructor.
	 * 
	 * @param code
	 *            the error code. Must be one of constants specified in this
	 *            class.
	 */
	public MediaException(final int code) {
		errorCode = code;
	}

	/**
	 * Constructor.
	 * 
	 * @param code
	 *            the error code. Must be one of constants specified in this
	 *            class.
	 * @param msg
	 *            the exception msg.
	 */
	public MediaException(final int code, final String msg) {
		super(msg);
		errorCode = code;
	}

	/**
	 * Constructor. The error code would be set to MEDIA_ERROR_UNKNOWN
	 * 
	 * @param msg
	 *            the exception msg.
	 */
	public MediaException(final String msg) {
		super(msg);
		errorCode = MEDIA_ERROR_UNKNOWN;
	}

	/**
	 * Gets the error code conveyed in this exception object.
	 * 
	 * @return int code the error code.
	 */
	public int getCode() {
		return errorCode;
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

		String errMsg = null;

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {

			case MEDIA_ERROR_NO_ETHERNET_CONN:
				errMsg = "MEDIA_ERROR_NO_ETHERNET_CONN";
				break;

			case MEDIA_ERROR_NO_IP_NETWORK_CONN:
				errMsg = "MEDIA_ERROR_NO_IP_NETWORK_CONN";
				break;

			case MEDIA_ERROR_NO_OIG_CONN:
				errMsg = "MEDIA_ERROR_NO_OIG_CONN";
				break;

			case MEDIA_ERROR_UNKNOWN:
				errMsg = "MEDIA_ERROR_UNKNOWN";
				break;

			case MEDIA_ERROR_NO_SRM_CONN:
				errMsg = "MEDIA_ERROR_NO_SRM_CONN";
				break;
			case MEDIA_ERROR_NO_SERVER_CONN:
				errMsg = "MEDIA_ERROR_NO_SERVER_CONN";
				break;
			case MEDIA_ERROR_FEATURE_NOT_SUPPORTED:
				errMsg = "MEDIA_ERROR_FEATURE_NOT_SUPPORTED";
				break;
			case MEDIA_ERROR_ALREADY_TUNED:
				errMsg = "MEDIA_ERROR_ALREADY_TUNED";
				break;
			case MEDIA_DIAGNOSTICS_NOT_AVAILIBLE:
				errMsg = "MEDIA_DIAGNOSTICS_NOT_AVAILIBLE";
				break;
			case MEDIA_SNMP_SET_FAILED:
				errMsg = "MEDIA_SNMP_SET_FAILED";
				break;
			case MEDIA_IP_CARRIER_NOT_PRESENT:
				errMsg = "MEDIA_IP_CARRIER_NOT_PRESENT";
				break;
			case STATUS_GROUP_ID_NOT_ACQUIRED_YET:
				errMsg = "STATUS_GROUP_ID_NOT_ACQUIRED_YET";
				break;
			case STATUS_NETWORK_CONNECTIVITY_LOST:
				errMsg = "STATUS_NETWORK_CONNECTIVITY_LOST";
				break;
			case STATUS_ASYNCHRONOUS:
				errMsg = "STATUS_ASYNCHRONOUS";
				break;
			case STATUS_GROUP_ID_ACQUISITION_IN_PROGRESS:
				errMsg = " STATUS_GROUP_ID_ACQUISITION_IN_PROGRESS";
				break;	
			default:
				errMsg = "Incorrect Exception ID";
				break;
			}
		}

		return errMsg;
	}
}
