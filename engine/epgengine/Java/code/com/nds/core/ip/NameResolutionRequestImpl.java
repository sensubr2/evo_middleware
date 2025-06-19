//[FEATURE_IP_SUPPORT_START]//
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
 *  File Name           :  NameResolutionRequestImpl.java    					*
 *  Author              :  Surendra Singh                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class for NameResolutionRequest	        			*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.core.ip;

public class NameResolutionRequestImpl implements NameResolutionRequest {

	private NameResolutionRequestListener reqListener;

	private NameResolutionRequestHandler handler;

	private NameResolutionResponseEvent responseEvent;

	private String name;

	private int requestType;

	private int lookInCache;

	private int requestHandle;

	protected NameResolutionRequestImpl(String name, int requestType,
			boolean lookInCache) {
		this.name = name;
		this.requestType = requestType;
		this.lookInCache = (lookInCache == true) ? 1 : 0;
		this.responseEvent = null;
		this.reqListener = null;
		this.handler = new NameResolutionRequestHandler();
	}

	public void send() throws IPException {
		if(this.requestType == IPManager.NAME_RESOLUTION_REQUEST_TYPE_SYNCHRONOUS) {
			throw new IPException(IPException.ERROR_UNKNOWN);
		}
		final int retVal = natSendNameResolutionRequest();

		if (retVal != 0) {
			throw new IPException(IPException.ERROR_UNKNOWN);
		} 
	}

	public void cancel() throws IPException {
		final int retVal = natCancelNameResolutionRequest();

		if (retVal != 0) {
			throw new IPException(IPException.ERROR_UNKNOWN);
		}
	}

	public NameResolutionResponseEvent getResponseEvent() throws IPException {
		if (this.requestType == IPManager.NAME_RESOLUTION_REQUEST_TYPE_ASYNCHRONOUS) {
			throw new IPException(IPException.ERROR_UNKNOWN);
		} else {
			
			this.responseEvent = new NameResolutionResponseEventImpl();

			natGetNameResolutionRequestStatus();
			return this.responseEvent;
		}
	}

	public void registerNameResolutionRequestListener(
			NameResolutionRequestListener reqListener)
			throws NullPointerException {
		if (reqListener == null) {
			throw new NullPointerException();
		}
		this.reqListener = reqListener;
	}

	private class NameResolutionRequestHandler {

		public void requestStatus(NameResolutionRequest requestor, byte status) {
			final NameResolutionResponseEvent responseEvent = new NameResolutionResponseEventImpl(
					requestor, status);

			if (reqListener != null) {
				reqListener.notifyNameResolutionResponse(responseEvent);
			}
		}

		protected NameResolutionRequestHandler() {
			/* Default constructor */
		}
	}

	private native int natSendNameResolutionRequest();

	private native int natCancelNameResolutionRequest();
	
	private native void natGetNameResolutionRequestStatus();
}
//[FEATURE_IP_SUPPORT_END]//