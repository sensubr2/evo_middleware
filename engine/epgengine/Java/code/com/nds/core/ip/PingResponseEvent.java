/* ******************************************************************************
 *           Copyright (c) 2012       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.ip										*
 *  File Name           :  PingResponseEvent.java    							*
 *  Author              :  Surendra Singh                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface for Ping  Response	     					*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.core.ip;

/**
 * <code>PingResponseEvent</code> provide interface to JEPG to Get Ping
 * Response.
 */
public interface PingResponseEvent {
	/**
	 * Constant to be used to check for request success
	 */
	public static final byte SUCCESS = 0;

	/**
	 * Constant to be used to check for request failure
	 */
	public static final byte FAILURE = 1;

	/**
	 * Constant to indicate that ERROR is due to Timeout.
	 */
	public static final int ERROR_CODE_TIMEOUT = 1;

	/**
	 * Constant to indicate that ERROR because number of requests reached to
	 * Maximum Limit.
	 */
	public static final int ERROR_CODE_MAX_REQUEST_REACHED = 2;

	/**
	 * Constant to indicate that ERROR is due to Socket ERROR.
	 */
	public static final int ERROR_CODE_SOCKET_ERROR = 3;

	/**
	 * Constant to indicate that ERROR is due to Socket Callback ERROR.
	 */
	public static final int ERROR_CODE_SOCKET_SOCKET_CALLBACK_ERROR = 4;

	/**
	 * Constant to indicate that ERROR is due to DNS Resolution ERROR.
	 */
	public static final int ERROR_CODE_DNS_RESOLUTION_ERROR = 5;

	/**
	 * Constant to indicate that ERROR is due to Resource unavailability.
	 */
	public static final int ERROR_CODE_RESOURCE_UNAVAILABLE = 6;

	/**
	 * Constant to indicate that ERROR is due to Internal ERROR.
	 */
	public static final int ERROR_CODE_INTERNAL_ERROR = 7;

	/**
	 * Method to get the Ping status as part of response to the
	 * {@link IPManager#createPingRequest(String, long, int)} call.
	 * 
	 * @return status - {@link #SUCCESS } or {@link #FAILURE}
	 */
	public byte getStatus();

	/**
	 * Method to get the error code.
	 * 
	 * <p>
	 * <strong>NOTE:</strong> This method should be called only when
	 * {@link #getStatus()} returns {@link #FAILURE}
	 * </p>
	 * 
	 * @return the errorCode - could be any one of 
	 *         {@link #ERROR_CODE_TIMEOUT},
	 *         {@link #ERROR_CODE_MAX_REQUEST_REACHED},
	 *         {@link #ERROR_CODE_SOCKET_ERROR},{@link #ERROR_CODE_SOCKET_SOCKET_CALLBACK_ERROR},
	 *         {@link #ERROR_CODE_DNS_RESOLUTION_ERROR},{@link #ERROR_CODE_RESOURCE_UNAVAILABLE},
	 *         {@link #ERROR_CODE_INTERNAL_ERROR}.
	 */
	public int getErrorCode();

	/**
	 * Method to get the round trip time for ping request.
	 * 
	 * @return time - round trip time in miliseconds.
	 */
	public int getRoundTripTime();

	/**
	 * Method to return the ping request object for which this response belongs
	 * to.
	 * 
	 * @return {@link PingRequest}
	 */
	public PingRequest getRequest();
}
