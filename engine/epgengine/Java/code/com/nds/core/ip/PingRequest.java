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
 *  File Name           :  PingRequest.java    									*
 *  Author              :  Surendra Singh                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to support Ping Request	     			*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/
 
package com.nds.core.ip;

/**
 * <code>PingRequest</code> provide interface to JEPG to ping to an IP
 * Address.
 */
public interface PingRequest {
	/**
	 * Method to Send Ping request to IP address provided by JEPG. On receipt of
	 * response from IP Address, application will be notified by
	 * {@link com.nds.core.ip.PingRequestListener} with the required response.
	 * <p/>
	 * 
	 * @throws com.nds.core.ip.IPException
	 *             if error while sending request.
	 */
	public void send() throws IPException;

	/**
	 * Method to Cancel Ping request to IP address provided by JEPG. JEPG
	 * shall call this to cancel the request being made in following cases:<br>
	 * 1. If the request has been processed and response is yet to be sent <br>
	 * 
	 * @throws IPException
	 *             if error while canceling request.
	 * 
	 */
	public void cancel() throws IPException;

	/**
	 * Method to register the Ping Request Listener.
	 * 
	 * <p>
	 * When response is available, JEPG will be notified using this
	 * requested listener.
	 * </p>
	 * 
	 * @param reqListener
	 *            {@link PingRequestListener}
	 * 
	 * @throws NullPointerException
	 *             If input is null
	 */
	public void registerPingRequestListener(PingRequestListener reqListener)
			throws NullPointerException;
}
