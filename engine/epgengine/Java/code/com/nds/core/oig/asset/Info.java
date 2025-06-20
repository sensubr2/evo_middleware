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
 *  Task/Module Name	:  com.nds.core.oig.asset								*
 *  File Name           :  Info.java											*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent aasset information				*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import com.nds.core.oig.Response;

/**
 * This class holds the asset info.
 * 
 */
public abstract class Info implements Response {
	// The duration of the asset in seconds
	private long duration;

	// The asset synposis (description)
	private String description;

	// The asset marketing message
	private String mktgMsg;

	private byte[] privateData;

	private boolean isResponseComplete;

	/**
	 * Returns asset synposis (description)
	 * 
	 * @return asset synposis
	 */
	public String getDescription() {
		return description;
	}

	/**
	 * Sets the asset's description (synposis)
	 * 
	 * @param description
	 */
	void setDescription(String description) {
		this.description = description;
	}

	/**
	 * Returns the duration of asset in seconds
	 * 
	 * @return duration
	 */
	public long getDuration() {
		return duration;
	}

	/**
	 * Sets the duration of asset in seconds
	 * 
	 * @param duration
	 */
	public void setDuration(long duration) {
		this.duration = duration;
	}

	/**
	 * Returns the marketing message of asset
	 * 
	 * @return marketing message
	 */
	public String getMarketingMessage() {
		return mktgMsg;
	}

	/**
	 * Sets the marketing message of asset
	 * 
	 * @param mktgMsg
	 */
	void setMarketingMessage(String mktgMsg) {
		this.mktgMsg = mktgMsg;
	}

	/**
	 * Returns the private data of asset
	 * 
	 * @return private data
	 */
	public byte[] getPrivateData() {
		return privateData;
	}

	/**
	 * Sets the private data of asset
	 * 
	 * @param privateData
	 */
	void setPrivateData(byte[] privateData) {
		this.privateData = privateData;
	}

	public boolean isResponseComplete() {
		return isResponseComplete;
	}

	void setResponseComplete(boolean isResponseComplete) {
		this.isResponseComplete = isResponseComplete;
	}

}
//[FEATURE_IP_OIG_CLIENT_END]//
