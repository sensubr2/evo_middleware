/* ****************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :
 *  Task/Module Name    :  Proj.com.nds.core.ip
 *  File Name           :  IPException.java
 *  Author              :  SHIV KEDIA
 *  Originated          :
 *  Description         : Interface for Exception in set/get server request/response,
 *  					  IPProvision and Diagnostics information.
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/
package com.nds.core.ip;

import com.nds.buildconfig.BuildConfig;

/**
 * <br>
 * IP Exception will raised under following condition. <br>
 * 1.Whenever requested IPDiagnostics information is not available. <br>
 * 2.Whenever requested IPProvision information is not available. <br>
 * 3.Whenever user tries to send more than one request before getting the
 * response for the first one. <br>
 * 4.Whenever user tries to cancel the request that has been sent to server.
 *
 */
public class IPException extends Exception {

	/**
	 * IP Exception raised when cancel request fails.
	 */
	public static final int CANCEL_REQUEST_FAILED = 1;

	/**
	 * This exception is thrown when user tries to make more than one concurrent
	 * requests.
	 */
	public static final int MULTIPLE_REQUESTS_LIMIT = 2;

	/**
	 * IP Exception raised when the server information type requested by user is
	 * not available.
	 */
	public static final int SERVER_INFO_NOT_AVAILABLE = 3;

	/**
	 * IP Exception raised when diagnostics information is not available.
	 */
	public static final int DIAGNOSTICS_INFO_NOT_AVAILABLE = 4;

	/**
	 * IP Exception raised when server info list creation goes failed.
	 */
	public static final int SERVER_INFO_LIST_CREATION_FALIED = 5;

	/**
	 * IP Exception raised when server name is not available.
	 */
	public static final int SERVER_NAME_NOT_AVAILABLE = 6;

	/**
	 * IP Exception raised when server protocol is not available.
	 */
	public static final int SERVER_PROTOCOL_TYPE_NOT_AVAILABLE = 7;

	/**
	 * IP Exception raised when server port number is not available.
	 */
	public static final int SERVER_PORT_NUMBER_NOT_AVAILABLE = 8;

	/**
	 * IP Exception raised when server user info is not available.
	 */
	public static final int SERVER_NAME_USER_INFO_NOT_AVAILABLE = 9;

	/**
	 * IP Exception raised when server timeout is not available.
	 */
	public static final int SERVER_TIMEOUT_NOT_AVAILABLE = 10;

	/**
	 * IP Exception raised when server retries is not available.
	 */
	public static final int SERVER_RETRIES_NOT_AVAILABLE = 11;

	/**
	 * IP Exception raised when server valid URl is not available.
	 */
	public static final int SERVER_URL_NOT_AVAILABLE = 12;

    /**
      * IP Exception raised when OIG response is not available.
      */
        public static final int OIG_RESPONSE_NOT_AVAILABLE = 13;

    /**
      * IP Exception raised when OIG send request return status OIG_NETWORK_CONNECTIVITY_LOST.
      */
        public static final int OIG_NETWORK_CONNECTIVITY_LOST = 14;
    /**
      * IP Exception raised when error code is unknown from CORE.
      */
        public static final int ERROR_UNKNOWN = 15;

	/**
	 * IP Exception raised during a failure in setting the diagnostics Error info.
	 */
	public static final int SET_DIAGNOSTICS_ERROR_INFO_FAILED = 16;

	/**
	 * Exception Raised if list creation fails
	 */
	public static final int LIST_CREATION_FAILED = 17;

	/**
	 * IP Exception raised when ip provisioning information could not be
	 * retrived successfuly.
	 */
	public static final int UNABLE_TO_RETRIVE_IPPROVISIONING_INFORMATION = 18;

	/**
	 * IP Exception raised when operator id is not available.
	 */
	public static final int OPERATOR_ID_UNAVAILABLE = 19;

	/**
	 * IP Exception raised when server IP address is not available.
	 */
	public static final int SERVER_IP_ADDRESS_NOT_AVAILABLE = 20;

	/**
	 * Exception ID
	 */
	private int exceptionID;

	/**
	 * Constructs a IP Exception object
	 */
	public IPException() {
		super();
	}

	public IPException(final int exceptionId, final String message) {
		super(message);
		this.exceptionID = exceptionId;
	}

	public IPException(final int exceptionId) {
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

		String ErrMsg = null;

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {

			case CANCEL_REQUEST_FAILED:
				ErrMsg = "CANCEL_REQUEST_FAILED";
				break;

			case DIAGNOSTICS_INFO_NOT_AVAILABLE:
				ErrMsg = "DIAGNOSTICS_INFO_NOT_AVAILABLE";
				break;

			case MULTIPLE_REQUESTS_LIMIT:
				ErrMsg = "MULTIPLE_REQUESTS_LIMIT";
				break;

			case SERVER_INFO_NOT_AVAILABLE:
				ErrMsg = "SERVER_INFO_NOT_AVAILABLE";
				break;

			case SERVER_INFO_LIST_CREATION_FALIED:
				ErrMsg = "SERVER_INFO_LIST_CREATION_FALIED";
				break;
			case SERVER_NAME_NOT_AVAILABLE:
				ErrMsg = "SERVER_NAME_NOT_AVAILABLE";
				break;
			case SERVER_PROTOCOL_TYPE_NOT_AVAILABLE:
				ErrMsg = "SERVER_PROTOCOL_TYPE_NOT_AVAILABLE";
				break;
			case SERVER_PORT_NUMBER_NOT_AVAILABLE:
				ErrMsg = "SERVER_PORT_NUMBER_NOT_AVAILABLE";
				break;
			case SERVER_NAME_USER_INFO_NOT_AVAILABLE:
				ErrMsg = "SERVER_NAME_USER_INFO_NOT_AVAILABLE";
				break;
			case SERVER_TIMEOUT_NOT_AVAILABLE:
				ErrMsg = "SERVER_TIMEOUT_NOT_AVAILABLE";
				break;
			case SERVER_RETRIES_NOT_AVAILABLE:
				ErrMsg = "SERVER_RETRIES_NOT_AVAILABLE";
				break;
			case SERVER_URL_NOT_AVAILABLE:
				ErrMsg = "SERVER_URL_NOT_AVAILABLE";
				break;
			case OIG_RESPONSE_NOT_AVAILABLE:
				ErrMsg = "OIG_RESPONSE_NOT_AVAILABLE";
				break;
			case OIG_NETWORK_CONNECTIVITY_LOST:
				ErrMsg = " OIG send request failed because of network connectivity lost";
				break;
			case ERROR_UNKNOWN:
				ErrMsg = " Unknown error ";
				break;
			case SET_DIAGNOSTICS_ERROR_INFO_FAILED:
				ErrMsg = "SET_DIAGNOSTICS_ERROR_INFO_FAILED";
				break;

			case LIST_CREATION_FAILED:
				ErrMsg = "LIST_CREATION_FAILED";
				break;

			case UNABLE_TO_RETRIVE_IPPROVISIONING_INFORMATION:
				ErrMsg = "UNABLE TO RETRIVE IPPROVISIONING INFORMATION";
				break;
			case OPERATOR_ID_UNAVAILABLE:
				ErrMsg = "OPERATOR ID IS NOT AVAILABLE";
				break;
		    case SERVER_IP_ADDRESS_NOT_AVAILABLE:
				ErrMsg = "SERVER_IP_ADDRESS_NOT_AVAILABLE";
				break;
			default:
				ErrMsg = "Incorrect Exception ID";
				break;
			}
		}

		return ErrMsg;
	}
}

