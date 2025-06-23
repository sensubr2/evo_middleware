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
 *  File Name           :  NameResolutionResponseEvent.java    					*
 *  Author              :  Surendra Singh                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface for Name Resolution Response.	  			*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.core.ip;

public class NameResolutionResponseEventImpl implements
		NameResolutionResponseEvent {
	private NameResolutionRequest requestor;

	private int status;

	protected NameResolutionResponseEventImpl(NameResolutionRequest requestor,
			byte status) {
		this.requestor = requestor;
		this.status = status;
	}

	protected NameResolutionResponseEventImpl() {
		this.requestor = null;
		this.status = NameResolutionResponseEvent.FAILURE;
	}

	public byte getStatus() {
		return (byte) this.status;
	}

	public NameResolutionRequest getRequest() {
		return this.requestor;
	}
}
//[FEATURE_IP_SUPPORT_END]//