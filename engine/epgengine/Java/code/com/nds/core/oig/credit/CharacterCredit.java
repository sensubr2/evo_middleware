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
 *  File Name           :  CharacterCredit.java 								*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This class represents Character credit.				*	
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.credit;

import com.nds.core.oig.OIGConstants;

/**
 * This class represents Character credit. This will be used as filter when
 * getting asset list from OIG Server.
 * 
 */
public final class CharacterCredit extends Credit {

	// Credit classification Id
	private short classifId;

	// Credit Type
	// 0 - Person
	private byte creditType = OIGConstants.CREDIT_TYPE_CHARACTER;

	// Family name
	private String familyName;

	// Given name
	private String givenName;

	// Title
	private String title;

	/**
	 * Constructor Used to create object Internally. User should not create
	 * object using this constructor
	 */
	CharacterCredit() {
		/* Default constructor */
	}

	/**
	 * Gives classification ID.
	 * 
	 */
	public short getClassificationID() {
		return classifId;
	}

	/**
	 * Sets Classification ID.
	 * 
	 */
	void setClassificationID(short id) {
		classifId = id;
	}

	/**
	 * Gives credit type.
	 * 
	 */
	public byte getType() {
		return creditType;
	}

	/**
	 * Gives Family Name
	 * 
	 * @return
	 */
	public String getFamilyName() {
		return familyName;
	}

	/**
	 * Sets Family name.
	 * 
	 * @param familyName
	 */
	void setFamilyName(String familyName) {
		this.familyName = familyName;
	}

	/**
	 * Gives given name
	 * 
	 * @return
	 */
	public String getGivenName() {
		return givenName;
	}

	/**
	 * Sets Given Name
	 * 
	 * @param givenName
	 */
	void setGivenName(String givenName) {
		this.givenName = givenName;
	}

	/**
	 * Gives title.
	 * 
	 * @return
	 */
	public String getTitle() {
		return title;
	}

	/**
	 * Sets Title.
	 * 
	 * @param title
	 */
	void setTitle(String title) {
		this.title = title;
	}

}
//[FEATURE_IP_OIG_CLIENT_END]//
