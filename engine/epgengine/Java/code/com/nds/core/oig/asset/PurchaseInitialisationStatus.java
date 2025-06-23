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
 *  File Name           :  PurchaseInitialisationStatus.java					*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  class for initialisation of purchase	by application	*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig.asset;

import com.nds.core.oig.OIGException;


/**
* <P>
* This class provides the status of the purchase initialized (fail or success).
* </P>
*/

public class PurchaseInitialisationStatus {
	/**
	* <P>
	* PURCHASE_INITIALISATION_FAILED = 0
	* </P>
	*/
	public static final int PURCHASE_INITIALISATION_FAILED = 0;
	/**
	* <P>
	* PURCHASE_INITIALISATION_SUCCESS = 1
	* </P>
	*/
	public static final int PURCHASE_INITIALISATION_SUCCESS = 1;

	private FECM fecm = null;

	/**
	* <P>
	* Status = 0/1 (PURCHASE_INITIALISATION_FAILED/ PURCHASE_INITIALISATION_SUCESS)
	* </P>
	*/
	protected int status = 0;

	/**
	* <P>
	* Constructor which creates an object of this class.
	* </P>
	*/
	public PurchaseInitialisationStatus(int status) {
		this.status = status;
	}

	void setFecm(FECM fecm) {
		this.fecm = fecm;
	}

	void setStatus(int status) {
		this.status = status;
	}

	/**
	* <P>
	* Get status of purchase initialization.
	* </P>
	*/
	public int getStatus() {
		return this.status;
	}

	/**
	* <P>
	* Method to get the Physical content ID.
	* </P>
	*/
	public String getPhysicalContentID() throws OIGException {
		if (status == PURCHASE_INITIALISATION_FAILED || fecm == null)
			throw new OIGException(
					OIGException.OIG_PURCHASE_INITIALISATION_FAILED);

		return fecm.getPhysicalContentID();
	}

	/**
	* <P>
	* Method to get the Offer Number.
	* </P>
	*/
	public int getOfferNumber() throws OIGException {
		if (status == PURCHASE_INITIALISATION_FAILED || fecm == null)
			throw new OIGException(
					OIGException.OIG_PURCHASE_INITIALISATION_FAILED);

		return fecm.getOfferNumber();
	}

	/**
	* <P>
	* Method to get the Private data.
	* </P>
	*/
	public byte[] getPrivateData() throws OIGException {
		if (status == PURCHASE_INITIALISATION_FAILED || fecm == null)
			throw new OIGException(
					OIGException.OIG_PURCHASE_INITIALISATION_FAILED);

		return fecm.getPrivateData();
	}
}
//[FEATURE_IP_OIG_CLIENT_END]//
