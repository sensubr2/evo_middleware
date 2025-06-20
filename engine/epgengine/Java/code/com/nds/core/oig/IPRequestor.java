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
 *  File Name           :  IPRequestor.java       	                  	        *
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  Interface to create OIG request					   	*
 *                                                                             	*
 ********************************************************************************/

//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig;

/**
 * <P>
 * This is a supporting class for the OIGClient that will help in encapsulating
 * the <code>Requestor</code> and the request type.
 * </P>
 */
class IPRequestor {

	private RequestListener requestListener;

	private int requestType;

	public IPRequestor(RequestListener requestor, int requestType) {
		this.requestListener = requestor;
		this.requestType = requestType;
	}

	public int getRequestType() {
		return requestType;
	}

	public RequestListener getRequestListener() {
		return requestListener;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
