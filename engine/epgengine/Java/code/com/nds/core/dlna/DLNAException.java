/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :
 *  File Name           :  DLNAException.java
 *  Author              :  Vijay Prakash
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *
 ******************************************************************************/
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

import com.nds.buildconfig.BuildConfig;

/**
 * <br>
 * DLNA Exception will raised under following condition. <br>
 * 1.Whenever requested Initialisation falis. <br>
 * 2.Whenever initialisation is not successful and EPG tries to get Dms device
 * list.<br>
 * 3.Whenever user tries to send more than one request before getting the
 * response for the first one.<br>
 *
 */
public class DLNAException extends Exception {

	/**
	 * HND stack initalisation falied.
	 */
	public static final int DLNA_INITIALISATION_FAILED = 0;

	/**
	 * DLNA Exception raised when HND Object'a metadata is not available.
	 */
	public static final int HND_OBJECT_DATA_NOT_AVAILABLE = 1;

	/**
	 * DLNA Exception raised when HND Object Type is Invalid.
	 */
	public static final int HND_OBJECT_TYPE_NOT_VALID = 2;

	/**
	 * Failed to create a Browse session.
	 */
	public static final int BROWSER_CREATION_FAILED = 3;

	/**
	 * Failed to change the settings of the Device Browser.
	 */
	public static final int BROWSER_SETTINGS_FAILED = 4;

	/**
	 * Indicates that the Browser is not ready yet.
	 */
	public static final int BROWSER_NOT_READY = 5;

	/**
	 * DMS Device is not set properly.
	 */
	public static final int DMS_DEVICE_NOT_SET = 6;

	/**
	 * HND Object is not set.
	 */
	public static final int HND_OBJECT_NOT_SET = 7;

	/**
	 * Indicates that browse request has failed. BROWSE_REQUEST_FAILED
	 */
	public static final int BROWSE_REQUEST_FAILED = 8;

	/**
	 * Indicates that browse response is not available.
	 */
	public static final int BROWSE_RESPONSE_NOT_AVAILABLE = 9;

	/**
	 * Device Discovery Failed..
	 */
	public static final int DLNA_DEVICE_DISCOVERY_FAILED = 10;

	/**
	 * DLNA Device list is not available.
	 */
	public static final int DLNA_DEVICE_NOT_AVAILABLE = 11;

	/**
	 * DLNA Device list is not available.
	 */
	public static final int DLNA_DEVICE_LIST_NOT_AVAILABLE = 12;

	/**
	 * Invalid Session.
	 */
	public static final int DLNA_INVALID_SESSION = 13;

	/**
	 * Discovery start Failed.
	 */
	public static final int DLNA_DEVICE_DISCOVERY_START_FAILED = 14;

	/**
	 * Discovery stop failed.
	 */
	public static final int DLNA_DEVICE_DISCOVERY_STOP_FAILED = 15;

	/**
	 * Failed to configure settings.
	 */
	public static final int DLNA_CONFIGURE_SETTINGS_FAILED = 16;

	/**
	 * Failed to Query Playlist Data.
	 */
	public static final int DLNA_PLAY_LIST_QUERY_FAILED = 17;

	/**
	 * DLNA Exception raised when error code is unknown from CORE.
	 */
	public static final int ERROR_UNKNOWN = 18;

	/**
	 * DLNA Exception raised when MR DVR Server related operations fails.
	 */
	public static final int DLNA_SERVER_OPERATION_FAILED = 19;

	/**
	 * Failed to update the DLNA object details in Server.
	 */
	public static final int DLNA_OBJECT_STORING_FAILED = 20;

	/**
	 * Failed to fetch drm domain id.
	 */
	public static final int DLNA_DOMAIN_ID_UNAVAILABLE = 21;
	/**
	 * Exception ID
	 */
	private int exceptionID;

	/**
	 * Constructs a DLNA Exception object
	 */
	public DLNAException() {
		super();
	}

	public DLNAException(final int exceptionId, final String message) {
		super(message);
		this.exceptionID = exceptionId;
	}

	public DLNAException(final int exceptionId) {
		this.exceptionID = exceptionId;
	}

	/**
	 * Gets the Exception Id of the exception that was thrown
	 *
	 * @return int identifier
	 */
	public int getExceptionId() {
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

		String errorMsg = null;
		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {
			case DLNA_INITIALISATION_FAILED:
				errorMsg = "HND Stack Initialisation is not successful!";
				break;

			case HND_OBJECT_DATA_NOT_AVAILABLE:
				errorMsg = "HND Object's data is not available";
				break;

			case BROWSER_CREATION_FAILED:
				errorMsg = "Failed to create a Device browser.";
				break;

			case BROWSER_NOT_READY:
				errorMsg = "Browser Not ready.";
				break;

			case DMS_DEVICE_NOT_SET:
				errorMsg = "DMS_DEVICE_NOT_SET";
				break;

			case HND_OBJECT_NOT_SET:
				errorMsg = "HND_OBJECT_NOT_SET";
				break;

			case BROWSE_REQUEST_FAILED:
				errorMsg = "BROWSE_REQUEST_FAILED";
				break;

			case BROWSE_RESPONSE_NOT_AVAILABLE:
				errorMsg = "BROWSE_RESPONSE_NOT_AVAILABLE";
				break;

			case DLNA_DEVICE_DISCOVERY_START_FAILED:
				errorMsg = "DLNA_DEVICE_DISCOVERY_START_FAILED";
				break;

			case DLNA_DEVICE_DISCOVERY_STOP_FAILED:
				errorMsg = "DLNA_DEVICE_DISCOVERY_STOP_FAILED";
				break;

			case DLNA_CONFIGURE_SETTINGS_FAILED:
				errorMsg = "DLNA_CONFIGURE_SETTINGS_FAILED";
				break;

			case DLNA_PLAY_LIST_QUERY_FAILED:
				errorMsg = "DLNA_PLAY_LIST_QUERY_FAILED";

			case ERROR_UNKNOWN:
				errorMsg = " Unknown error ";
				break;

			case DLNA_SERVER_OPERATION_FAILED:
				errorMsg = "DLNA_SERVER_OPERATION_FAILED";
				break;

			case DLNA_OBJECT_STORING_FAILED:
				errorMsg = "DLNA_OBJECT_STORING_FAILED";
				break;

			case DLNA_DOMAIN_ID_UNAVAILABLE:
				errorMsg = "DLNA_DOMAIN_ID_UNAVAILABLE";
				break;

			default:
				errorMsg = "Incorrect Exception ID";
				break;
			}
		}
		return errorMsg;
	}
}
//[FEATURE_MEDIA_EXTENDER_END]//