//[FEATURE_IP_SUPPORT_START]//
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
 *  Task/Module Name    :  com.nds.epg.ip
 *  File Name           :  IPRequestImpl.java 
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


class IPRequestImpl implements IPRequest {

	protected String requestQuery;

	protected String url;

	protected long timeout;

	protected int requestTag;

	protected int retries;

	protected int protocolType;

	/**
	 * The local member data used to raise MULTIPLE_REQUESTS exception. Whenever
	 * the Engine Native layer found no free OIG buffer, this this error will be
	 * raised.
	 */
	private static final int OIG_ERROR_BUFFER_OVERFLOW = 0xF0;

	/**
	 * The local member data used to raise OIG_NETWORK_CONNECTIVITY_LOST exception. Whenever
	 * the APIOigSendRequest() will return OIG_NETWORK_CONNECTIVITY_LOST = 7 in apioig.h.
	 */
	private static final int OIG_NETWORK_CONNECTIVITY_LOST = 0x07;
	
	private static final int OK = 0;
	private static final int ERROR = -1;

	protected IPRequestImpl() {

		this.requestQuery = null;
		this.url = null;
		this.timeout = -1;
		this.requestTag = -1;
		this.retries = -1;
		this.protocolType = -1;
	}

	protected IPRequestImpl(String reqString, long timeOut, int numOfRetry, String url)
			throws IllegalArgumentException {

		if ((reqString == null) || (timeOut < 0) || (numOfRetry < 0)
				|| (url == null)) {

			throw new IllegalArgumentException("Invalid Arugments");
		}

		this.requestQuery = reqString;
		this.timeout = timeOut;
		this.retries = numOfRetry;
		this.url = url;
	}

	/**
	 * Set the request to be sent to server as string.
	 * 
	 * @param request
	 * 
	 */
	public void setRequestString(String request)
			throws IllegalArgumentException {

		if (request == null) {
			throw new IllegalArgumentException("Request String is NULL");
		}
		this.requestQuery = request;
	}

	/**
	 * Set the request to be sent to server as byte array
	 * 
	 * @param request
	 * 
	 */
	public void setRequest(byte[] request) throws IllegalArgumentException {

		if (request == null) {
			throw new IllegalArgumentException("Request String is NULL");
		}
		this.requestQuery = new String(request);
	}

	/**
	 * Get the request to be sent to server as string.
	 * 
	 * @return request string
	 */
	public String getRequestString() {

		return this.requestQuery;
	}

	/**
	 * Get the request to be sent to server as byte array
	 * 
	 * @return request string
	 */
	public byte[] getRequest() {

		if (this.requestQuery != null) {
			return this.requestQuery.getBytes();
		}

		return null;
	}

	/**
	 * Set the URL to which the request is to be sent.
	 * 
	 * @param url
	 * 
	 */
	public void setURL(String url) throws IllegalArgumentException {

		if (url == null) {
			throw new IllegalArgumentException("URL is NULL");
		}
		this.url = url;
	}

	/**
	 * Get the URL to which the request will be sent.
	 * 
	 * @return the url byte[]
	 */
	public byte[] getURL() {

		if (this.url != null) {
			return this.url.getBytes();
		}

		return null;
	}

	/**
	 * Get the URL to which the request will be sent.
	 * 
	 * @return the url string
	 */
	public String getURLString() {

		return this.url;
	}

	/**
	 * Set the timeout duration for this request.
	 * 
	 * @param timeoutDuration
	 * 
	 */
	public void setTimeOut(long timeoutDuration)
			throws IllegalArgumentException {

		if (timeoutDuration < 0) {
			throw new IllegalArgumentException("TimeOut Duration is < 0");
		}
		this.timeout = timeoutDuration;
	}

	/**
	 * Get the timeout for request.
	 * 
	 * @return the time out duration
	 */
	public long getTimeOut() {

		return this.timeout;
	}

	/**
	 * Set the maximum number of times the request should be sent if the
	 * previous request fails.
	 * 
	 * @param numRetry
	 * 
	 */
	public void setNumberOfRetries(int numRetry)
			throws IllegalArgumentException {

		if (numRetry < 0) {
			throw new IllegalArgumentException("Number of Retry count is < 0");
		}
		this.retries = numRetry;
	}

	/**
	 * Get the number of retries that will undertaken, till the request succeeds
	 * 
	 * @return number of retries
	 */
	public int getNumberOfRetries() {

		return this.retries;
	}

	/**
	 * Get the request id for this request. Note that this will be a valid ID
	 * only after the request has been sent using the send method of
	 * IPRequest.
	 * 
	 * @return request ID identifying this request.
	 */
	public int getRequestID() {

		return this.requestTag;
	}

	/**
	 * Send the request to server <p/> <p/>
	 * This help to get information on-demand over the network from HeadEnd.
	 * This could be used to request on-demand information like VOD related
	 * data, CA data, or Configuration related to information from OIG server.
	 * <p/> Application makes a request by sending the formatted request. This
	 * formatted request could be a filename or path where the information could
	 * be found in the server <p/> On receipt of response from server,
	 * application will be notified by
	 * {@link com.nds.core.ip.IPResponseListener#notifyResponse} with the
	 * required response. <p/> When multiple servers are available, it's the
	 * responsibility of application to request the second server, if it
	 * fails to get the data from primary server.
	 * 
	 * @return reqeustTag ID for the current request that is made.
	 * @throws com.nds.core.ip.IPException
	 *             when user tries to send more than the allowed number of 
	 *             requests concurrently
	 *             {@link com.nds.core.ip.IPException#MULTIPLE_REQUESTS_LIMIT}
	 */
	public int send() throws IPException {

		int status = ERROR;

		status = natOIGSendRequest(this);

		switch(status)
		{
			case OK:
				break;
				
			case OIG_ERROR_BUFFER_OVERFLOW:
				throw new IPException(IPException.MULTIPLE_REQUESTS_LIMIT);
				
			case OIG_NETWORK_CONNECTIVITY_LOST:
				throw new IPException(IPException.OIG_NETWORK_CONNECTIVITY_LOST);
				
			default:
				throw new IPException(IPException.ERROR_UNKNOWN);
		}
		return this.requestTag;
	}


	/**
	 * Application shall call this to cancel the request being made. <p/> The
	 * request shall be cancelled in either of the following two cases: <br>
	 * 1. If the request has not yet being sent to server <br>
	 * 2. If the request has been processed and response is yet to be sent.
	 * 
	 * @throws com.nds.core.ip.IPException
	 *             Failed to cancel, as the request is been sent to server.
	 */
	public void cancel() throws IPException {

		int status = ERROR;

		status = natOIGCancelRequest(requestTag);

		if (ERROR == status) {
			throw new IPException((IPException.CANCEL_REQUEST_FAILED));
		}
	}
	
	
	private static native int natOIGSendRequest(IPRequest request);

	private static native int natOIGCancelRequest(int RequestTag);
}
//[FEATURE_IP_SUPPORT_END]//
