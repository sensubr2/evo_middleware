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
 *  File Name           :  ResponseEventImpl.java   	                  	    *
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This is a final class to prepare response object.	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig;

final class ResponseEventImpl implements ResponseEvent {

	private int status;

	private Response response;

	private int id;

	private int type;

	public int getID() {
		return id;
	}

	public Response getResponse() {
		return response;
	}

	public int getStatus() {
		return status;
	}

	public int getType() {
		return type;
	}

	void setStatus(int status) {
		this.status = status;
	}

	void setResponse(Response response) {
		this.response = response;
	}

	void setID(int id) {
		this.id = id;
	}

	void setType(int type) {
		this.type = type;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//