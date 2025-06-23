/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.biss										*
 *  File Name           :  BISSConfigImpl.java      							*
 *  Author              :  Anoop Samar											*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with BISS module		          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_BISS_START]//
package com.nds.core.epg.videoguard.biss;

import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.system.ClientProfile;
import com.nds.epg.videoguard.biss.BISSConfig;

public class BISSConfigImpl extends BISSConfig {

	private Locator locator;
	private byte[] bissWord;
	private int bissKeyType;

	public BISSConfigImpl() {
		this.bissWord = null;
		this.locator = new DVBServiceLocatorImpl();
		this.bissKeyType = BISSConfig.BISS_KEY_TYPE_USER_EDITED;
	}

	/*
	 * Method to get the BISS word.
	 */
	public byte[] getBissWord() {
		return this.bissWord;
	}

	/*
	 * Method to get DVB service locator.
	 */
	public Locator getLocator() {
		return this.locator;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.videoguard.biss.BISSConfig#getBissKeyType()
	 */
	public int getBissKeyType() {
		return this.bissKeyType;
	}

	/*
	 * Method to set BISS word. Engine sets the Biss Key Type as User edited as
	 * this API is always invoked by Application and it can set biss key type as
	 * only User Edited Biss key type.
	 */
	public void setBissWord(final byte[] bissWord) {
		if ((bissWord == null)
				|| (((bissWord.length) <= 0) || ((bissWord.length) > (ClientProfile
						.getInstance().getClientMaxBISSWordLength())))) {
			throw new IllegalArgumentException();
		}
		this.bissWord = new byte[bissWord.length];
		System.arraycopy(bissWord, 0, this.bissWord, 0, this.bissWord.length);
		this.bissKeyType = BISSConfig.BISS_KEY_TYPE_USER_EDITED;
	}

	/*
	 * Method to set DVB service locator.
	 */
	public void setLocator(final Locator locator) {
		if ((locator == null)
				|| ((locator.getType() != Locator.LOCATOR_TYPE_DVB_SERVICE)
						&& (locator.getType() != Locator.LOCATOR_TYPE_DVB_REF_SERVICE) && (locator
						.getType() != Locator.LOCATOR_TYPE_DVB_TS_SERVICE))) {
			throw new IllegalArgumentException();
		}
		this.locator = locator;
	}

	/*
	 * Method to Check object equality.
	 */
	public boolean equals(final Object object) {
		boolean isEqual = false;

		if (object == null) {
			throw new IllegalArgumentException();
		}
		try {
			if ((this.locator.equal(((BISSConfig) object).getLocator()))
					&& (this.bissKeyType == ((BISSConfig) object).getBissKeyType())
					&& (areBISSWordsEqual(this.bissWord, ((BISSConfig) object).getBissWord()))) {
				isEqual = true;
			}
		} catch (InvalidLocatorException e) {
			isEqual = false;
		}
		return isEqual;
	}

	private boolean areBISSWordsEqual(final byte[] bissWord1, final byte[] bissWord2) {
		boolean areEqual = true;

		if (bissWord1 == null && bissWord2 == null) {
			areEqual = true;
		}

		if (bissWord1 == null || bissWord2 == null) {
			areEqual = false;
		}
		
		if (bissWord1 != null && bissWord2 != null) {
			if (bissWord2.length != bissWord1.length) {
				areEqual = false;
			}

			for (int i = 0; i < bissWord1.length; i++) {
				if (bissWord1[i] != bissWord2[i]) {
					areEqual = false;
				}
			}
		}
		return areEqual;
	}
	
	/* If equals() is overridden, hashCode() must also be overridden*/
	public int hashCode() {
		return 0;
	}
	
	
	
}
//[FEATURE_BISS_END]//