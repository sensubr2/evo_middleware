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
 *  Task/Module Name	:  com.nds.core.oig.Media								*
 *  File Name           :  Media.java 											*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This class holds the attributes of media entry of	* 	
 *  						an asset.											*	
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.media;

/**
 * This class holds the attributes of media entry of an asset.
 * 
 */
public abstract class Media {
	// Media key
	String mediaKey;

	// Media classification id
	int classifId;

	// ISO 639 Language code
	String langCode;

	// Private data
	byte[] privateData;

	/**
	 * Constructor Used to create object Internally. User should not create
	 * object using this constructor
	 */
	Media() {
		// TODO Auto-generated constructor stub
	}

	/**
	 * Returns ISO 639 language code
	 * 
	 * @return language code
	 */
	public String getLanguageCode() {
		return langCode;
	}

	/**
	 * Sets ISO 639 language code
	 * 
	 * @param langCode
	 */
	void setLanguageCode(String langCode) {
		this.langCode = langCode;
	}

	/**
	 * Returns media key
	 * 
	 * @return media key
	 */
	public String getKey() {
		return mediaKey;
	}

	/**
	 * Sets the media key
	 * 
	 * @param mediaKey
	 */
	void setKey(String mediaKey) {
		this.mediaKey = mediaKey;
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
	 * Sets the private data
	 * 
	 * @param privateData
	 */
	void setPrivateData(byte[] privateData) {
		this.privateData = privateData;
	}

	/**
	 * Returns media classification identifier
	 * 
	 * @return media classification identifier
	 */
	public int getClassificationID() {
		return classifId;
	}

	/**
	 * Sets media classification identifier
	 * 
	 * @param classifId
	 */
	void setClassificationID(int classifId) {
		this.classifId = classifId;
	}

}
//[FEATURE_IP_OIG_CLIENT_END]//
