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
 *  File Name           :  PingResponseEventImpl.java    						*
 *  Author              :  Surendra Singh                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class for Ping  Response	     						*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.core.ip;

public class PingResponseEventImpl implements PingResponseEvent {
	private PingRequest requestor;

	private int errorCode;

	private int roundTripTime;

	private byte status;

	protected PingResponseEventImpl(PingRequest requestor, byte status,
			int errorCode, int roundTripTime) {
		this.requestor = requestor;
		this.status = status;
		this.errorCode = errorCode;
		this.roundTripTime = roundTripTime;
	}

	public byte getStatus() {
		return this.status;
	}

	public int getErrorCode() {
		return this.errorCode;
	}

	public int getRoundTripTime() {
		return this.roundTripTime;
	}

	public PingRequest getRequest() {
		return this.requestor;
	}
}
//[FEATURE_IP_SUPPORT_END]//