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
 *  Task/Module Name	:  com.nds.core.oig.credit								*
 *  File Name           :  Credit.java 											*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This class is super class of different credit types.	*	
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.credit;

/**
 * This class is super class of different credit types like Character, Person
 * and Organisation.
 * 
 */
public abstract class Credit {

	/** Gives classification ID. 
	 * 
	 * @return
	 */
	public abstract short getClassificationID();

	/** Sets classification ID.
	 * 
	 * @param id
	 */
	abstract void setClassificationID(short id);

	protected abstract byte getType();

	private byte[] privateData;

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
}
//[FEATURE_IP_OIG_CLIENT_END]//
