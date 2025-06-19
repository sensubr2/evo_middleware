//[FEATURE_DUPM_SUPPORT_START]//
/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.user.upm
 *  File Name           :  UserProfileResponseStatus.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *  Description         : Interface to deal with User Profile Response Status
 *
 ******************************************************************************/
package com.nds.epg.user.upm;

/**
 * <code>UserProfileResponseStatus</code> provides interface to application to
 * get the response status
 */
public interface UserProfileResponseStatus {

	/**
	 * Constant to be used to check for response success
	 */
	public static final byte SUCCESS = 0;

	/**
	 * Constant to be used to check for Partial response. <br>
	 * This status can come when application requested for more than one
	 * property and only some of them are success.
	 */
	public static final byte PARTIAL = 1;

	/**
	 * Constant to be used to check for Awaiting response.<br>
	 * This status can come if the requested property information was not
	 * available as of now.
	 */
	public static final byte AWAITING_RESPONSE = 2;

	/**
	 * Constant to be used to check for Error Unauthorized.
	 */
	public static final byte ERROR_UNAUTHORIZED = 3;

	/**
	 * Constant to be used to check for Error Forbidden.
	 */
	public static final byte ERROR_FORBIDDEN = 4;

	/**
	 * Constant to be used to check for Internal server error.
	 */
	public static final byte ERROR_INTERNAL_SERVER_ERROR = 5;

	/**
	 * Constant to be used to when the requested service unavailable.
	 */
	public static final byte ERROR_SERVICE_UNAVAILABLE = 6;
	
	/**
	 * Constant to be used to check for the response failure.
	 */
	public static final byte FAILURE = 7;

	/**
	 * Constant to be used for BAD property request
	 */
	public static final byte ERROR_BAD_REQUEST = 8;

	/**
	 * Constant to be used for property which is not found
	 */
	public static final byte ERROR_NOT_FOUND = 9;

	/**
	 * Response constant to indicate request failed with reason domain name resolution failed.
	 */
	public static final byte ERROR_COULDNT_RESOLVE_HOST = 10;

	/**
	 * Response constant to indicate request failed to connect to server.
	 */
	public static final byte ERROR_COULDNT_CONNECT = 11;

	/**
	 * Response constant to indicate stb failed to place the request with server  
	 */
	public static final byte ERROR_REQUEST_TIMED_OUT = 12;

	/**
	 * Response constant to indicate failed to establish secured connection with server
	 */
	public static final byte ERROR_SSL_COULDNT_CONNECT = 13;

	/**
	 * Response constant to indicate invalid certificate which is required for secure communication
	 */
	public static final byte ERROR_SSL_CERTIFICATE_ISSUE = 14;
}
//[FEATURE_DUPM_SUPPORT_END]//
