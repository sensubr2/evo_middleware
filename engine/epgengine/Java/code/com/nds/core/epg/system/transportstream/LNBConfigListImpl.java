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
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.epg.system.TransportStream				*
 *  File Name           :  LNBConfigListImpl.java  	                			*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various TransportStream module*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.3  $$Author:   ramarajb  $$Date:   24 Nov 2006 02:12:26  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.system.transportstream;

import java.util.NoSuchElementException;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.system.transportstream.LNBConfig;
import com.nds.epg.system.transportstream.LNBConfigList;

/**
 * <p>
 * LNBConfigListImpl class to hold the list of lnb configuration.
 * </p>
 */
public class LNBConfigListImpl extends ListIteratorImpl implements
		LNBConfigList {

	/**
	 * 
	 * @throws PersistentStoreException
	 */
	public LNBConfigListImpl() throws PersistentStoreException {
		final int numberOflnbConfig = ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getNumberOfLNBConfigSettings();
		for (int index = 0; index < numberOflnbConfig; index++) {
			this.add(new Integer(index));
		}
		setCurrentIndex(0);
	}

	/**
	 * @see com.nds.epg.system.transportstream.LNBConfigList
	 */
	public Object elementAt(int idx) throws IndexOutOfBoundsException,
			NoSuchElementException {
		final Integer indexObj = (Integer) super.elementAt(idx);
		return this.getLNBConfig(indexObj);
	}

	/**
	 * @see com.nds.epg.system.transportstream.LNBConfigList
	 */
	public Object next() throws java.util.NoSuchElementException {
		final Integer indexObj = (Integer) super.next();
		return this.getLNBConfig(indexObj);
	}

	/**
	 * @see com.nds.epg.system.transportstream.LNBConfigList
	 */
	public Object previous() throws java.util.NoSuchElementException {
		final Integer indexObj = (Integer) super.previous();
		return this.getLNBConfig(indexObj);
	}

	/**
	 * @see com.nds.epg.system.transportstream.LNBConfigList
	 */
	public Object getCurrentElement() throws IndexOutOfBoundsException,
			NoSuchElementException {
		final Integer indexObj = (Integer) super.getCurrentElement();
		return this.getLNBConfig(indexObj);
	}

	/**
	 * 
	 * @param indexObj
	 * @return
	 * @throws NoSuchElementException
	 */
	private LNBConfig getLNBConfig(Integer indexObj)
			throws NoSuchElementException {
		LNBConfig lnbConfig = null;
		try {
			lnbConfig = ((PersistentStoreManagerImpl) PersistentStoreManager
					.getInstance()).getLNBConfigSettings(indexObj.intValue());
		} catch (PersistentStoreException e) {
			throw new NoSuchElementException(
					"elementAt: No such element in LNBConfigList");
		}
		return lnbConfig;
	}
}
