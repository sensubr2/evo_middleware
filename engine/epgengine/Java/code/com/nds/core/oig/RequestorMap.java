/* ******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name		:  VMEngine                         					*
 *  Task/Module Name	:  com.nds.core.oig										*
 *  File Name           :  RequestMap.java   	                  	       		*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This is a singleton class maintains a Hashtable that *
 *  					   contains all the Requestor objects and their 		*
 *  					   corresponding request id as given by IPmanager 		*
 *  					   of VM engine.										*
 *                                                                             	*
 ********************************************************************************/

//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig;

import java.util.Hashtable;

import com.nds.core.ip.IPRequest;
import com.nds.core.oig.OIGClient.OIGRequestTrackInfo;

/**
 * <P>
 * This is a singleton class maintains a Hashtable that contains all the
 * <code>Requestor</code> objects and their corresponding request id as given by
 * <code>IPManager</code>.
 * 
 * 
 */
final class RequestorMap {

	private Hashtable requestorTable = new Hashtable(100);

	private static RequestorMap requestorMap = null;

	/**
	 * <P>
	 * Private consturctor to make this class as Singleton.
	 * </P>
	 */
	private RequestorMap() {
	}

	/**
	 * A static method that will return the instance of this class.
	 * 
	 * @return an Singleton instance of <code>RequestorMap</code>
	 */
	public static RequestorMap getInstance() {
		if (requestorMap == null) {
			requestorMap = new RequestorMap();
		}
		return requestorMap;
	}

	/**
	 * This method will return the appropriate <code>IPRequestor</code> based on
	 * the request ID given.
	 * 
	 * @param requestId
	 *            provided by the <code>IPManager</code> when sending an
	 *            request.
	 * @return IPRequestor object that made this particular request.
	 */
	public IPRequestor getRequestor(int requestId) {

		OIGRequestTrackInfo trackObject = null;
		trackObject = (OIGRequestTrackInfo) requestorTable.get(new Integer(
				requestId));
		if (trackObject != null) {
			return (IPRequestor) trackObject.getIPRequestor();
		} else {
			return null;
		}
	}

	/**
	 * This method will return the appropriate <code>IPRequest</code> based on
	 * the request ID given.
	 * 
	 * @param requestId
	 *            provided by the <code>IPMangere</code> when sending an
	 *            request.
	 * @return IPRequestor object that made this particular request.
	 */
	public IPRequest getIPRequest(int requestId) {
		OIGRequestTrackInfo trackObject = null;
		trackObject = (OIGRequestTrackInfo) requestorTable.get(new Integer(
				requestId));
		if (trackObject != null) {
			return (IPRequest) trackObject.getIPRequest();
		} else {
			return null;
		}
	}

	/**
	 * This method will store the given requestID and the IPRequestor object.
	 * 
	 * @param requestId
	 *            the ID returned by IPManager.
	 * @param ipRequestor
	 *            the Requestor object that is making the request.
	 */
	public void storeRequestor(int requestId, OIGRequestTrackInfo requestor) {
		requestorTable.put(new Integer(requestId), requestor);
	}

	/**
	 * This method will remove the <code>Requestor</code> from the
	 * <code>Hashtable</code>. This method is not used currently.
	 * 
	 * @param req
	 *            <code>Requestor</code> object
	 */
	public void removeRequestor(int requestID) {
		requestorTable.remove(new Integer(requestID));
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
