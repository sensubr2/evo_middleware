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
 *  File Name           :  NameResolutionRequest.java    						*
 *  Author              :  Surendra Singh                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface for NameResolutionRequest	        		*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.core.ip;

/**
 * <code>NameResolutionRequest</code> provide interface to JEPG to Resolve
 * Name with Server or Local cache.
 */
public interface NameResolutionRequest {
	/**
	 * Method to Send Name Resolution request to Server or Local cache. if
	 * NameResolutionRequest ojbect is created with request type as Asynchronous
	 * On receipt of response from Server or local cache, JEPG will be notified
	 * by {@link com.nds.core.ip.NameResolutionRequestListener} with the
	 * required response.
	 * 
	 * @throws com.nds.core.ip.IPException
	 *             if error while sending request.
	 */
	public void send() throws IPException;

	/**
	 * Method to Cancel Name Resolution request to Server or Local cache. JEPG
	 * shall call this to cancel the request being made in following cases:<br>
	 * 1. If the request has been processed and response is yet to be sent <br>
	 * 
	 * @throws IPException
	 *             if error while canceling request.
	 * 
	 */
	public void cancel() throws IPException;

	/**
	 * Method to get Response synchronusly. Application shall call this to get
	 * Responce if NameResolutionRequest ojbect is created with request type as
	 * Synchronous.
	 * {@link com.nds.core.ip.IPManager#NAME_RESOLUTION_REQUEST_TYPE_SYNCHRONOUS}
	 * 
	 * @throws IPException
	 *             if NameResolutionRequest ojbect is created with request type
	 *             as Asynchronous and JEPG calls this method.
	 * 
	 */
	public NameResolutionResponseEvent getResponseEvent() throws IPException;

	/**
	 * Method to register the Name Resolution Request Listener.
	 * 
	 * <p>
	 * When response is available, JEPG will be notified using this requested
	 * listener.
	 * </p>
	 * 
	 * @param reqListener
	 *            {@link NameResolutionRequestListener}
	 * 
	 * @throws NullPointerException
	 *             If input is null
	 */
	public void registerNameResolutionRequestListener(
			NameResolutionRequestListener reqListener)
			throws NullPointerException;

}
