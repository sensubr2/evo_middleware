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
 *  Task/Module Name    :  com.nds.core.ip
 *  File Name           :  IPRequest.java 
 *  Author              :  Senapathyt
 *  Originated          :
 *  Description         : Interface to set/get server request/response
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Modification History)
 *  -------------------------------------------------------
 *  
 ******************************************************************************/

package com.nds.core.ip;

/**
 * <br>
 * This is a generic class that represent a request over IP for all protocols.</br>
 * <br>
 * This interface will provide the vital parameters like file name,server name,
 * protocol type etc., which can be used by user to get the information from
 * server. The current protocol supported is OQTP for OIG queries. <br>
 * Format of the URL: &lt protocol &gt://&lt address&gt:&lt port&gt/&lt
 * package&gt/
 * 
 * <br>
 * Where, <br>
 * &lt protocol &gt is the protocol to use to access the OIG. Supported
 * protocols are (1) OQTP & (2) TFTP <br>
 * &lt address &gt can be either a dotted quad, host name or FQDN <br>
 * &lt port &gt is optional <br>
 * &lt package &gt can be VOD/UTIL
 */
public interface IPRequest {

	/**
	 * Set the request to be sent to server as string. For VOD asset list, the
	 * request would be /VOD/AIGL/request
	 * 
	 * @param request
	 *            is the request query to be sent to OIG server
	 * @throws IllegalArgumentException
	 *             whenever passed parameters are not valid.
	 */
	public void setRequestString(String request)
			throws IllegalArgumentException;

	/**
	 * Set the request to be sent to server as byte array for VOD asset list,
	 * the request would be /VOD/AIGL/request
	 * 
	 * @param request
	 *            is the request query to be sent to OIG server
	 * @throws IllegalArgumentException
	 *             whenever passed parameters are not valid.
	 */
	public void setRequest(byte[] request) throws IllegalArgumentException;

	/**
	 * Get the request to be sent to server as string.
	 * 
	 * @return request get the request query, as a string object, that is to be
	 *         sent to OIG server
	 */
	public String getRequestString();

	/**
	 * Get the request to be sent to server as byte array
	 * 
	 * @return request string as byte[]
	 */
	public byte[] getRequest();

	/**
	 * Set the URL to which the request is to be sent. <br>
	 * The server url data can be obtained from IPProvision
	 * 
	 * @param url -
	 *            The server address from where the data is required
	 * @throws IllegalArgumentException
	 *             whenever passed parameters are not valid.
	 */
	public void setURL(String url) throws IllegalArgumentException;

	/**
	 * Get the URL to which the request will be sent. <br>
	 * This should be called only after the url is been set using setURL else,
	 * the string will be null.
	 * 
	 * @return the url string
	 */
	public String getURLString();

	/**
	 * Get the URL to which the request will be sent. <br>
	 * This should be called only after the url is been set using setURL else,
	 * the string will be null.
	 * 
	 * @return the url
	 */
	public byte[] getURL();

	/**
	 * Set the timeout duration for this request. The unit for time out period
	 * is 'Seconds'.
	 * 
	 * @param timeOut
	 *            -how long system will wait for the response.
	 * @throws IllegalArgumentException
	 *             whenever passed parameters are not valid.
	 */
	public void setTimeOut(long timeOut) throws IllegalArgumentException;

	/**
	 * Get the timeout for request.
	 * 
	 * @return the timeout duration - how long system will wait for the
	 *         response.
	 */
	public long getTimeOut();

	/**
	 * Set the maximum number of times the request should be sent if the
	 * previous request fails. The unit for time out period is 'Seconds'.
	 * 
	 * @param numRetry
	 * @throws IllegalArgumentException
	 *             whenever passed parameters are not valid.
	 */
	public void setNumberOfRetries(int numRetry)
			throws IllegalArgumentException;

	/**
	 * Get the number of retries that will undertaken, till the request succeeds
	 * 
	 * @return number of retries
	 */
	public int getNumberOfRetries();

	/**
	 * Get the request id for this request. This is the unique identifier to
	 * identify the request. <br>
	 * Note that this will be a valid ID only after the request has been sent
	 * using the send method of IPReqeust.java.
	 * 
	 * @return request ID identifying this request.
	 */
	public int getRequestID();
	

    /**
	 * Send the request to server, represented by IPRequest object <p/> <p/>
     * This help to get information on-demand over the network from HeadEnd.
     * This could be used to request on-demand information like VOD related
     * data, CA data, or Configuration related to information from OIG server.
     * <p/> Application makes a request by sending the formatted request. This
     * formatted request could be a filename or path where the information could
     * be found in the server <p/> On receipt of response from server,
     * application will be notified by
     * {@link com.nds.core.ip.IPResponseListener#notifyResponse} with the
     * required response. <p/> When multiple servers are available, it's the
     * responsibility of application to make the request the second server if it
     * fails to get the data from primary server.
     *
     * @param request
     *            The IPRequest object is passed with the information that are
     *            needed by the system to fetch the data required from the
     *            server.
     * @return reqeustTag ID for the current request that is made.
     * @throws com.nds.core.ip.IPException
     *             when user tries to send more than one request before getting
     *             the response for the first one.
     *             {@link com.nds.core.ip.IPException#MULTIPLE_REQUESTS}
     */
    public int send() throws IPException;
    

	/**
	 * Application shall call this to cancel the request being made. <p/> The
	 * request shall be cancelled in either of the following two cases: <br>
	 * 1. If the request has not yet being sent to server <br>
	 * 2. If the request has been processed and response is yet to be sent.
	 * 
	 * @param request
	 *            the IPRequest object that made the request,
	 *            {@link com.nds.core.ip.IPReqeust #send}, is passed
	 *            here for cancellation
	 * @throws IPException
	 *             Failed to cancel, as the request is been sent to server.
	 * @throws IllegalArgumentException
	 *             whenever passed parameters are not valid.
	 */
	public void cancel() throws IPException;
    
	
}

