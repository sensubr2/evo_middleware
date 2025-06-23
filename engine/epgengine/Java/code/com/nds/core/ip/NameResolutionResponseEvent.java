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
 *  File Name           :  NameResolutionResponseEvent.java    					*
 *  Author              :  Surendra Singh                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface for Name Resolution Response.	  			*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.core.ip;

/**
 * <code>NameResolutionResponseEvent</code> provide interface to JEPG to Get
 * Name Resolution Response.
 */
public interface NameResolutionResponseEvent {
	/**
	 * Constant to be used to check for request success
	 */
	public static final byte SUCCESS = 0;

	/**
	 * Constant to be used to check for request failure
	 */
	public static final byte FAILURE = 1;

	/**
	 * Constant to be used to check for request name resolve error
	 */
	public static final byte NAME_RESOLVE_ERROR = 2;

	/**
	 * Constant to be used to check for request overload
	 */
	public static final byte REQUEST_OVERLOAD = 3;

	/**
	 * Constant to be used to check for request sent
	 */
	public static final byte REQUEST_SENT = 4;

	/**
	 * Constant to be used to check for request time out
	 */
	public static final byte TIMED_OUT = 5;

	/**
	 * Method to get the Name Resolution Status as part of response to the
	 * {@link com.nds.core.ip.NameResolutionRequest#send()} call .
	 * 
	 * @return status - {@link #SUCCESS } or {@link #FAILURE} or {@link #NAME_RESOLVE_ERROR} or
	 * {@link #REQUEST_OVERLOAD} or {@link #REQUEST_SENT} or {@link #TIMED_OUT}
	 */
	public byte getStatus();

	/**
	 * Method to return the Name Resolution request object for which this
	 * response belongs to.
	 * 
	 * @return {@link NameResolutionRequest}
	 */
	public NameResolutionRequest getRequest();

}
