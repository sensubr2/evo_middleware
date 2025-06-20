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
 *  File Name           :  BISSConfigList.java      							*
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

import com.nds.core.util.List;
import com.nds.epg.appbase.Locator;

/**
 * <p>
 * <code>BISSConfigList</code> interface has various methods to provides
 * additional functionality on the List.
 * </p>
 */
public interface BISSConfigList extends List {

	/**
	 * Method to get the number of BISS words available in BISS config list for
	 * given locator.
	 *
	 * @param DVBServiceLocator
	 *            {@link com.nds.epg.si.service.DVBServiceLocator}.
	 *
	 * @throws IllegalArgumentException
	 *             If locator object is null or If locator is not a DVB service
	 *             locator.
	 *
	 * @return numBISSWords.
	 */
	public abstract int getNumBISSWords(final Locator locator)
			throws IllegalArgumentException;
}
