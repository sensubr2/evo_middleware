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
 *  File Name           :  PersonCredit.java 									*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This class represents Person credit.					*	
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.credit;

import com.nds.core.oig.OIGConstants;

/**
 * This class represents Person credit. This will be used as filter when
 * getting asset list from OIG Server.
 *
 */
public final class PersonCredit extends Credit {

	PersonCredit() {
		// TODO Auto-generated constructor stub
	}

	// Credit classification Id
	private short classifId;

	// Credit Type
	// 0 - Person
	private byte creditType = OIGConstants.CREDIT_TYPE_PERSON;

	// Family name
	private String familyName;

	// Given name
	private String givenName;

	// Title
	private String title;

	/**
	 * <p>Gets Classification ID.</p>
	 */
	public short getClassificationID() {
		return classifId;
	}

	/**
	 * <p>Sets Classification ID.</p>
	 */
	void setClassificationID(short id) {
		classifId = id;
	}

	/**
	 * <p>Gets credit type.</p>
	 */
	public byte getType() {
		return creditType;
	}

	/**
	 * <p>Gets Family Name.</p>
	 */
	public String getFamilyName() {
		return familyName;
	}

	/**
	 * <p>Sets family Name.</p>
	 */
	void setFamilyName(String familyName) {
		this.familyName = familyName;
	}

	/**
	 * <p>Gets given Name.</p>
	 */
	public String getGivenName() {
		return givenName;
	}

	/**
	 * <p>Sets given Name.</p>
	 */
	void setGivenName(String givenName) {
		this.givenName = givenName;
	}

	/**
	 * <p>Gets title.</p>
	 */
	public String getTitle() {
		return title;
	}

	/**
	 * <p>Sets title.</p>
	 */
	void setTitle(String title) {
		this.title = title;
	}

}
//[FEATURE_IP_OIG_CLIENT_END]//
