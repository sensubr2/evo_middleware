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
 *  Task/Module Name	:  com.nds.core.oig.Classification						*
 *  File Name           :  ClassificationAttribute.java 			      	   	*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class to represent the attributes of classification.	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.classification;

/**
 * This class represent attributes of a Classification like id, key, value and
 * calssification type.
 * 
 */
public final class ClassificationAttribute {
	private int id;

	private String key;

	private String value;

	private byte type;

	// Private data
	private byte[] privateData;

	/**
	 * Constructor Used to create object Internally. User should not create
	 * object using this constructor
	 */
	ClassificationAttribute() {
		/* Default constructor */
	}

	/**
	 * Returns Attribute classification identifier
	 * 
	 * @return Attribute classification identifier
	 */
	public int getID() {
		return id;
	}

	/**
	 * Sets Attribute classification identifier
	 * 
	 * @param id
	 *            Attribute classification identifier
	 */
	void setID(int id) {
		this.id = id;
	}

	/**
	 * Returns Attribute classification key.
	 * 
	 * @return Attribute classification key.
	 */
	public String getKey() {
		return key;
	}

	/**
	 * Sets Attribute classification key.
	 * 
	 * @param key
	 *            Attribute classification key
	 */
	void setKey(String key) {
		this.key = key;
	}

	/**
	 * Returns Attribute classification category type.
	 * 
	 * @return Attribute classification category type.
	 */
	public byte getType() {
		return type;
	}

	/**
	 * Sets Attribute classification category type.
	 * 
	 * @param type
	 *            Attribute classification category type.
	 */
	void setType(byte type) {
		this.type = type;
	}

	/**
	 * Returns Attribute classification value.
	 * 
	 * @return Attribute classification value.
	 */
	public String getValue() {
		return value;
	}

	/**
	 * Sets Attribute classification value.
	 * 
	 * @param value
	 */
	void setValue(String value) {
		this.value = value;
	}

	/**
	 * Returns private data of the classification.
	 * 
	 * @return private data
	 */
	public byte[] getPrivateData() {
		return privateData;
	}

	/**
	 * Sets private data of the classification.
	 * 
	 * @param privateData
	 *            PRivate Data
	 */
	void setPrivateData(byte[] privateData) {
		this.privateData = privateData;
	}

}
//[FEATURE_IP_OIG_CLIENT_END]//
