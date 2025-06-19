/* ****************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L 
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  
 *  Task/Module Name    :  Proj.com.nds.core.oig
 *  File Name           :  OIGException.java 
 *  Author              :  SHIV KEDIA
 *  Originated          :
 *  Description         : Interface for Exception at OIG client.  
 *  
 ******************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig;

/**
 * <br>
 * OIG Exception will raised under following condition. <br>
 * 1.Whenever user tries to send more than one request before getting the
 * response for the first one. </br><br>
 * 2.Whenever user tries to cancel the request that has been sent to server.
 * </br>
 * 
 */
public class OIGException extends Exception {

	/**
	 * OIG Exception raised when cancel request fails.
	 */
	public static final int CANCEL_REQUEST_FAILED = 1;

	/**
	 * This exception is thrown when user tries to make more than one concurrent
	 * requests.
	 */
	public static final int MULTIPLE_REQUESTS_LIMIT = 2;

	/**
	 * OIG Exception raised when the server information type requested by user
	 * is not available.
	 */
	public static final int SERVER_INFO_NOT_AVAILABLE = 3;

	/**
	 * OIG Exception raised when server protocol is not available.
	 */
	public static final int SERVER_PROTOCOL_TYPE_NOT_AVAILABLE = 7;

	/**
	 * OIG Exception raised when server port number is not available.
	 */
	public static final int SERVER_PORT_NUMBER_NOT_AVAILABLE = 8;

	/**
	 * OIG Exception raised when OIG request type is invalid
	 */
	public static final int INVALID_OIG_REQUEST_TYPE = 9;

	/**
	 * OIG Exception raised when server valid URl is not available.
	 */
	public static final int SERVER_URL_NOT_AVAILABLE = 12;

	/**
	 * OIG Exception raised when OIG response is not available.
	 */
	public static final int OIG_RESPONSE_NOT_AVAILABLE = 13;

	/**
	 * OIG Exception raised when OIG send request return status
	 * OIG_NETWORK_CONNECTIVITY_LOST.
	 */
	public static final int OIG_NETWORK_CONNECTIVITY_LOST = 14;

	/**
	 * OIG Exception raised when error code is unknown from CORE.
	 */
	public static final int ERROR_UNKNOWN = 15;

	/**
	 * OIG Exception raised when classification key is null.
	 */
	public static final int CLASSIFICATION_KEY_INVALID = 16;

	/**
	 * OIG Exception raised when asset id is null.
	 */
	public static final int INVALID_ASSET_ID = 17;

	/**
	 * OIG Exception raised when provider id is null.
	 */
	public static final int INVALID_PROVIDER_ID = 18;

	/**
	 * OIG Exception raised when input value is not in the range
	 */
	public static final int INVALID_INPUT_VALUE = 19;

	/**
	 * OIG Exception raised when user nibble are not available
	 */
	public static final int USER_NIBBLE_NOT_AVAILABLE = 20;

	/**
	 * OIG Exception raised when element was not found
	 */
	public static final int NO_SUCH_ELEMENT = 21;

	/**
	 * OIG Exception raised when index is out of range
	 */
	public static final int INDEX_OUT_OF_RANGE = 22;
	
	/**
	 * OIG Exception raised when purchase init fails
	 */
	public static final int OIG_PURCHASE_INITIALISATION_FAILED = 23;
	
	/**
	 * Exception ID
	 */
	private int exceptionID;

	/**
	 * Constructs a OIG Exception object
	 */
	public OIGException() {
		super();
	}

	public OIGException(final int exceptionId, final String message) {
		super(message);
		this.exceptionID = exceptionId;
	}

	public OIGException(final int exceptionId) {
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

		switch (exceptionID) {

		case CANCEL_REQUEST_FAILED:
			ErrMsg = "CANCEL_REQUEST_FAILED";
			break;
		case MULTIPLE_REQUESTS_LIMIT:
			ErrMsg = "MULTIPLE_REQUESTS_LIMIT";
			break;
		case SERVER_INFO_NOT_AVAILABLE:
			ErrMsg = "SERVER_INFO_NOT_AVAILABLE";
			break;
		case SERVER_PROTOCOL_TYPE_NOT_AVAILABLE:
			ErrMsg = "SERVER_PROTOCOL_TYPE_NOT_AVAILABLE";
			break;
		case SERVER_PORT_NUMBER_NOT_AVAILABLE:
			ErrMsg = "SERVER_PORT_NUMBER_NOT_AVAILABLE";
			break;
		case SERVER_URL_NOT_AVAILABLE:
			ErrMsg = "SERVER_URL_NOT_AVAILABLE";
			break;
		case OIG_RESPONSE_NOT_AVAILABLE:
			ErrMsg = "OIG_RESPONSE_NOT_AVAILABLE";
			break;
		case OIG_NETWORK_CONNECTIVITY_LOST:
			ErrMsg = 
					" OIG send request failed because of network connectivity lost";
			break;
		case INVALID_OIG_REQUEST_TYPE:
			ErrMsg = "Invalid OIG request type";
			break;
		case CLASSIFICATION_KEY_INVALID:
			ErrMsg = "Invalid OIG Classification Key";
			break;
		case INVALID_ASSET_ID:
			ErrMsg = "Invalid OIG Asset ID";
			break;
		case INVALID_PROVIDER_ID:
			ErrMsg = "Invalid OIG provider ID";
			break;
		case INVALID_INPUT_VALUE:
			ErrMsg = "Invalid value";
			break;
		case USER_NIBBLE_NOT_AVAILABLE:
			ErrMsg = "No User Nibble";
			break;
		case NO_SUCH_ELEMENT:
			ErrMsg = "No such element found";
			break;
		case INDEX_OUT_OF_RANGE:
			ErrMsg = "Index out of range";
			break;
		case OIG_PURCHASE_INITIALISATION_FAILED:
			ErrMsg = "OIG_PURCHASE_INITIALISATION_FAILED";
			break;
			
		case ERROR_UNKNOWN:
			ErrMsg = " Unknown error ";
			break;
		default:
			ErrMsg = "Incorrect Exception ID";
			break;
		}

		return ErrMsg;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//