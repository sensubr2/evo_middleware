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
 *  File Name           :  ProviderInfo.java									*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represen aasset ProviderI information		*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

/**
 * This class represents Asset Provider info.
 * 
 */
public final class ProviderInfo {
	private String providerId;

	private String providerName;

	private String providerDescription;

	private byte[] privateData;

	/**
	 * Constructor Used to create object Internally. User should not create
	 * object using this constructor
	 */
	ProviderInfo() {
		// TODO Auto-generated constructor stub
	}

	/**
	 * Returns private data
	 * 
	 * @return private data
	 */
	public byte[] getPrivateData() {
		return privateData;
	}

	/**
	 * Sets private data.
	 * 
	 * @param privateData
	 */
	void setPrivateData(byte[] privateData) {
		this.privateData = privateData;
	}

	/**
	 * Returns provider description
	 * 
	 * @return provider description
	 */
	public String getProviderDescription() {
		return providerDescription;
	}

	/**
	 * Sets provider description.
	 * 
	 * @param providerDescription
	 */
	void setProviderDescription(String providerDescription) {
		this.providerDescription = providerDescription;
	}

	/**
	 * Returns provider id
	 * 
	 * @return provider id
	 */
	public String getProviderId() {
		return providerId;
	}

	/**
	 * Sets provider id.
	 * 
	 * @param providerId
	 */
	void setProviderId(String providerId) {
		this.providerId = providerId;
	}

	/**
	 * Returns provider name
	 * 
	 * @return provider name
	 */
	public String getProviderName() {
		return providerName;
	}

	/**
	 * Sets the provider name
	 * 
	 * @param providerName
	 */
	void setProviderName(String providerName) {
		this.providerName = providerName;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
