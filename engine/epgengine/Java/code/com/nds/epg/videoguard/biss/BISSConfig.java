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
 *  File Name           :  BISSConfig.java      								*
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

package com.nds.epg.videoguard.biss;

import com.nds.core.FeatureNotSupportedException;
//[FEATURE_BISS_START]//
import com.nds.core.epg.videoguard.biss.BISSConfigImpl;
//[FEATURE_BISS_END]//
import com.nds.epg.appbase.Locator;

/**
 * <p>
 * <code>BISSConfig</code> class provides methods for accessing BISS config
 * data. E.g. BISS word & service locator.
 * </p>
 */
public abstract class BISSConfig {

	/**
	 * If the Biss key is updated by Broadcaster through EMM, then such biss
	 * keys fall into the category of BISS_KEY_TYPE_BROADCASTED
	 */
	public static final int BISS_KEY_TYPE_BROADCASTED = 0x01;

	/**
	 * If the Biss key is edited by the User, then such biss keys fall into the
	 * category of BISS_KEY_TYPE_USER_EDITED
	 */
	public static final int BISS_KEY_TYPE_USER_EDITED = 0x02;

	/*
	 * default constructor
	 */
	protected BISSConfig() {
		/* Default Constructor*/
	}

	/**
	 * Method to create a <code>BISSConfig</code> object with default values.
	 * Note:- FeatureNotSupportedException will be thrown if FEATURE_BISS is not
	 * used.
	 *
	 * @return <code>BISSConfig</code> object.
	 *
	 */
	static public BISSConfig createInstance() {
//[FEATURE_BISS_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			return new BISSConfigImpl();
		} else
//[FEATURE_BISS_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_BISS);
		}
	}

	/**
	 * Method to get BISS word.
	 *
	 * @return bissWord.
	 */
	public abstract byte[] getBissWord();

	/**
	 * Method to get DVB service locator.
	 *
	 * @return DVBServiceLocator
	 *         {@link com.nds.epg.si.service.DVBServiceLocator}.
	 */
	public abstract Locator getLocator();

	/**
	 * Method to get the Biss Keytype(i.e to know, who edited the BISS key
	 * recently)
	 *
	 * @return The Biss Key type. It can be either of the following.
	 * {@link #BISS_KEY_TYPE_BROADCASTED} or {@link #BISS_KEY_TYPE_USER_EDITED}
	 */
	public abstract int getBissKeyType();

	/**
	 * Method to set BISS word.
	 *
	 * @param bissWord
	 * 		 It is a byte array containing BISS encryption key.
	 *
	 * @throws IllegalArgumentException
	 *             If bissWord length is either less than or equal to 0 or greater
	 *             than EPGE_NV_MAX_BISS_WORD_LENGTH.
	 */
	public abstract void setBissWord(final byte[] bissWord)
			throws IllegalArgumentException;

	/**
	 * Method to set DVB service locator.
	 *
	 * @param DVBServiceLocator
	 *            {@link com.nds.epg.si.service.DVBServiceLocator}.
	 *
	 * @throws IllegalArgumentException
	 *             If locator is not a DVB service locator.
	 */
	public abstract void setLocator(final Locator locator)
			throws IllegalArgumentException;

}