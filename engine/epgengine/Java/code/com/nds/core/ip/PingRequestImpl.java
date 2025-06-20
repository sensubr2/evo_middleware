//[FEATURE_IP_SUPPORT_START]//
/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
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
 *  File Name           :  PingRequestImpl.java    								*
 *  Author              :  Surendra Singh                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class to support Ping Request	     				*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.5  $$Author:   surendras  $$Date:   Apr 30 2007 12:28:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.ip;

public class PingRequestImpl implements PingRequest {

	private PingRequestListener reqListener;

	private PingRequestHandler handler;

	private String address;

	private int timeOut;

	private int numOfRetry;

	private int requestHandle;
	
	private int deviceType;
	
	protected PingRequestImpl(String address, int timeOut, int numOfRetry) {
		this.address = address;
		this.timeOut = timeOut;
		this.numOfRetry = numOfRetry;
		this.deviceType = IPManager.DEV_TYPE_INVALID;
		this.reqListener = null;
		this.handler = new PingRequestHandler();
	}
	
	protected PingRequestImpl(String address, int timeOut, int numOfRetry,int deviceType) {
		this.address = address;
		this.timeOut = timeOut;
		this.numOfRetry = numOfRetry;

		this.reqListener = null;
		this.deviceType = deviceType;
		this.handler = new PingRequestHandler();
	}

	public void send() throws IPException {
		final int retVal = natSendPingRequest();

		if (retVal != 0) {
			throw new IPException(IPException.ERROR_UNKNOWN);
		}
	}

	public void cancel() throws IPException {
		final int retVal = natCancelPingRequest();

		if (retVal != 0) {
			throw new IPException(IPException.ERROR_UNKNOWN);
		}
	}

	public void registerPingRequestListener(PingRequestListener reqListener)
			throws NullPointerException {
		if (reqListener == null) {
			throw new NullPointerException();
		}
		this.reqListener = reqListener;
	}

	private class PingRequestHandler {

		public void requestStatus(PingRequest requestor, byte status,
				int errorCode, int roundTripTime) {

			final PingResponseEvent responseEvent = new PingResponseEventImpl(
					requestor, status, errorCode, roundTripTime);

			if (reqListener != null) {
				reqListener.notifyPingResponse(responseEvent);
			}
		}

		protected PingRequestHandler() {
			/* Default constructor */
		}
	}

	private native int natSendPingRequest();

	private native int natCancelPingRequest();
}
//[FEATURE_IP_SUPPORT_END]//