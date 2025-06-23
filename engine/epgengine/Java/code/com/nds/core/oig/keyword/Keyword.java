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
 *  Task/Module Name	:  com.nds.core.oig.Keyword								*
 *  File Name           :  Keyword.java 										*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This class represents keyword string private data.	*	
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.keyword;

/**
*
*	This class is super class of different Keyword types like string, private data.
*
**/

public final class Keyword {
	// Keyword string
	private String keyword;

	private byte[] privateData;

	/**
	 * Constructor Used to create object Internally. User should not create
	 * object using this constructor
	 */
	Keyword() {
		/* Default constructor */
	}

	/**
	 * Returns the private data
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
	 * Returns the keyword string
	 * 
	 * @return String keyword
	 */
	public String getKeyword() {
		return keyword;
	}

	/**
	 * Sets the keyword string
	 * 
	 * @param keyword
	 */
	void setKeyword(String keyword) {
		this.keyword = keyword;
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
