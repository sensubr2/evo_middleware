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
 *  Task/Module Name    :  com.nds.core.epg										*
 *  File Name           :  BISSConfigListImpl.java      								*
 *  Author              :  Anoop Samar											*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Implementation of BISSConfigList 		          	*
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

import java.util.Vector;

import com.nds.core.util.ListImpl;
import com.nds.core.util.OperationNotSupportedException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.system.ClientProfile;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.videoguard.biss.BISSConfig;
import com.nds.epg.videoguard.biss.BISSConfigList;
import com.nds.epg.videoguard.biss.BISSConfigFilter;

public class BISSConfigListImpl extends ListImpl implements BISSConfigList {

	private Vector bissConfigList;
	private BISSConfigFilter bissFilter;

	public BISSConfigListImpl(final BISSConfigFilter filter)
			throws PersistentStoreException {
		this.bissFilter = filter;
		bissConfigList = new Vector(0, 1);

		// 1. Get the total number of items present in the list according to
		// filter applied
		final int listSize = natGetBISSConfigListSize(filter);

		if (listSize > 0) {
			// 2. Create object array.
			BISSConfig[] bissConfigArray = new BISSConfig[listSize];
			for (int i = 0; i < listSize; i++) {
				bissConfigArray[i] = BISSConfig.createInstance();
			}
			// 3. Fills object thru native
			if (natGetBISSConfigList(bissConfigArray, filter) == JNI.OK) {
				// Create vector.
				for (int i = 0; i < listSize; i++) {
					bissConfigList.addElement(bissConfigArray[i]);
				}
			} else {
				throw new PersistentStoreException(
						PersistentStoreException.NVRAM_GET_FAILED);
			}
		}
	}

	public int getNumBISSWords(final Locator locator) {
		if ((locator == null)
				|| ((locator.getType() != Locator.LOCATOR_TYPE_DVB_SERVICE)
						&& (locator.getType() != Locator.LOCATOR_TYPE_DVB_REF_SERVICE) && (locator
						.getType() != Locator.LOCATOR_TYPE_DVB_TS_SERVICE))) {
			throw new IllegalArgumentException();
		}
		return getNumBissWordForGivenLocator(locator);
	}

	private int getNumBissWordForGivenLocator(final Locator loc) {
		int bissWords = 0;
		boolean found = false;

		for (int i = 0; i < bissConfigList.size(); i++) {
			try {
				found = ((BISSConfig) bissConfigList.elementAt(i)).getLocator()
						.equal(loc);
			} catch (InvalidLocatorException e) {
				e.printStackTrace();
			}
			if (found) {
				bissWords++;
			}
		}

		return bissWords;
	}

	public boolean add(final Object object) {
		boolean ret = false;

		if (object == null) {
			throw new IllegalArgumentException();
		}
		if ((object instanceof BISSConfig) != true) {
			throw new ClassCastException();
		}

		if ((((BISSConfig) object).getBissKeyType() & ((BISSConfigFilter) this
				.getBissConfigListFilter()).getBissKeyTypeMask()) == ((BISSConfig) object)
				.getBissKeyType()) {
			if (bissConfigList.size() < (ClientProfile.getInstance()
					.getClientMaxUserEditableBISSEntries())) {
				bissConfigList.addElement((BISSConfig) object);
				ret = true;
			}
		}
		return ret;
	}

	public boolean remove(final Object object) {
		boolean ret = false;
		if (object == null) {
			throw new IllegalArgumentException();
		}
		if ((object instanceof BISSConfig) != true) {
			throw new ClassCastException();
		}

		ret = bissConfigList.removeElement(object);
		return ret;
	}

	public boolean contains(final Object object) {
		return bissConfigList.contains(object);
	}

	public int size() {
		return bissConfigList.size();
	}

	public Object get(final int index) throws IndexOutOfBoundsException {
		if (index < 0 || index >= bissConfigList.size()) {
			throw new IndexOutOfBoundsException();
		}

		return bissConfigList.elementAt(index);

	}

	public Object set(final int index, final Object object) {
		if ((index < 0) || (index >= bissConfigList.size())) {
			throw new IndexOutOfBoundsException();
		}
		if (object == null) {
			throw new IllegalArgumentException();
		}
		if ((object instanceof BISSConfig) != true) {
			throw new ClassCastException();
		}
		bissConfigList.setElementAt((BISSConfig) object, index);

		return bissConfigList.elementAt(index);
	}

	public boolean removeAll() {
		bissConfigList.removeAllElements();
		return true;
	}

	public BISSConfig[] getBissConfigArray() {
		BISSConfig[] bissConfigArray = null;

		bissConfigArray = new BISSConfig[bissConfigList.size()];
		bissConfigList.copyInto(bissConfigArray);

		return bissConfigArray;
	}

	public BISSConfigFilter getBissConfigListFilter() {
		return this.bissFilter;
	}

	/* TODO : Need to add a new Exception */
	public void add(final int index, final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public Object remove(final int index) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public void destroy() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * **************** Native functions ****************
	 */
	private static native int natGetBISSConfigListSize(BISSConfigFilter filter);

	private static native int natGetBISSConfigList(
			BISSConfig[] bissConfigArray, BISSConfigFilter filter);
}
//[FEATURE_BISS_END]//