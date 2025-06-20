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
 *  File Name           :  OrganisationCredit.java 								*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This class represents Organisation credit.			*	
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.credit;

import com.nds.core.oig.OIGConstants;

/**
 * This class represents Organisation credit. This will be used as filter when
 * getting asset list from OIG Server.
 * 
 */
public final class OrganisationCredit extends Credit {

	// Credit classification Id
	private short classifId;

	// Credit Type
	// 0 - Person
	private byte creditType = OIGConstants.CREDIT_TYPE_ORGANISATION;

	// Organisation name
	private String organisationName;

	/**
	 * Constructor Used to create object Internally. User should not create
	 * object using this constructor
	 */
	OrganisationCredit() {
		// TODO Auto-generated constructor stub
	}

	/**
	 * Gives Classification ID.
	 * 
	 */
	public short getClassificationID() {
		return classifId;
	}

	/**
	 * Sets Classification ID
	 * 
	 */
	void setClassificationID(short id) {
		classifId = id;
	}

	/**
	 * Give Credit Type.
	 * 
	 */
	public byte getType() {
		return creditType;
	}

	/**
	 * Gives Organisation Name
	 * 
	 * @return
	 */
	public String getOrganisationName() {
		return organisationName;
	}

	/**
	 * Sets Organisation Name
	 * 
	 * @param organisationName
	 */
	void setOrganisationName(String organisationName) {
		this.organisationName = organisationName;
	}

}
//[FEATURE_IP_OIG_CLIENT_END]//
