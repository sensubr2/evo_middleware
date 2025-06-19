/*******************************************************************************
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
 *  Task/Module Name	:  com.nds.core.oi.asset								*
 *  File Name           :  DeliveryInfo.java		 					      	*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent DeliveryInfo response			   	*
 *                                                                             	*
 ********************************************************************************/

//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.Response;

/**
 * This class holds the asset delivery info.
 * 
 */
public final class DeliveryInfo implements Response {
	// URI
	private String uri;

	// Private data
	private byte[] privateData;

	public DeliveryInfo(byte[] byteArray) {
		/* */
	}

	/**
	 * Constructor Used to create object Internally. User should not create
	 * object using this constructor
	 */
	DeliveryInfo() {
		// TODO Auto-generated constructor stub
	}

	/**
	 * Returns private data
	 * 
	 * @return
	 */
	public byte[] getPrivateData() {
		return privateData;
	}

	/**
	 * Sets private data
	 * 
	 * @param privateData
	 */
	void setPrivateData(byte[] privateData) {
		this.privateData = privateData;
	}

	/**
	 * Returns delivery URI
	 * 
	 * @return delivery URI
	 */
	public String getURI() {
		return uri;
	}

	/**
	 * Sets the delivery URI
	 * 
	 * @param uri
	 */
	void setURI(String uri) {
		this.uri = uri;
	}

	public int getType() {
		return OIGConstants.REQUEST_TYPE_ASSET_DELINFO;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
