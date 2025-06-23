//[FEATURE_GLOBAL_SEARCH_START]//
/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.globalsearch
 *  File Name           :  PurchaseHistoryFilterParamImpl.java
 *  Author              :  Roshini Hegde
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.core.epg.globalsearch;

import java.util.Enumeration;
import java.util.Hashtable;

import com.nds.epg.globalsearch.ExtendedFilterParam;
import com.nds.epg.globalsearch.PurchaseHistoryFilterParam;
import com.nds.epg.globalsearch.PurchaseHistoryFilterTypes;

/*
 * PurchaseHistFilterParamImpl sets the purchase history related filter parameters.
 *
 */
public class PurchaseHistoryFilterParamImpl extends PurchaseHistoryFilterParam {

	private Hashtable filterHashTable;
	private FilterInfo filterInfo;

	/* Constructor */
	public PurchaseHistoryFilterParamImpl() {
		this.filterHashTable = null;
		this.filterInfo = null;
	}

	protected PurchaseHistoryFilterParamImpl(
			final PurchaseHistoryFilterParamImpl historyFilter) {
		if ((historyFilter != null) && (historyFilter.filterHashTable != null)
				&& (historyFilter.filterHashTable.size() > 0)) {
			this.filterHashTable = new Hashtable();
			Integer key = null;
			Object value = null;
			int count = 0;

			while (historyFilter.filterHashTable.keys().hasMoreElements()) {
				key = (Integer) historyFilter.filterHashTable.keys()
						.nextElement();
				value = historyFilter.filterHashTable.get(key);
				this.filterHashTable.put(key, value);

				if (validateHashValue(key.intValue(), value) == true) {
					this.filterInfo.filterType[count] = key.intValue();
					this.filterInfo.filterData[count] = value;
					count++;
				} else {
					throw new IllegalArgumentException();
				}
			}
		}
	}
	
	public void setParam(final Hashtable filterParam) {
		if (filterParam == null) {
			throw new IllegalArgumentException();
		}

		final int size = filterParam.size();
		if (size == 0) {
			throw new IllegalArgumentException();
		}

		this.filterInfo = new FilterInfo(size);

		/*
		 * Copy the filter type and data object corresponding to that in the
		 * above created filterInfo object
		 */
		int count = 0;
		final Enumeration keySet = filterParam.keys();
		Object value = null;
		Integer key = null;

		while (keySet.hasMoreElements()) {
			key = (Integer) keySet.nextElement();

			/* Get the value corresponding to this key.*/
			value = filterParam.get(key);

			/* validate the value and key passed. */
			if (validateHashValue(key.intValue(), value) == true) {
				/* Save these values in the array.*/
				this.filterInfo.filterType[count] = key.intValue();
				this.filterInfo.filterData[count] = value;
				count++;
			} else {
				throw new IllegalArgumentException();
			}
		}

		this.filterHashTable = filterParam;
	}

	public Hashtable getParam() {
		return this.filterHashTable;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.ExtendedFilterParam#getParamType()
	 */
	public int getParamType() {
		return ExtendedFilterParam.FILTER_PARAM_TYPE_PURCHASE_HISTORY;
	}

	/*
	 * Method to validate the key value pair passed by application.
	 */
	private boolean validateHashValue(final int key, final Object value) {
		boolean retVal = false;

		switch (key) {
		case PurchaseHistoryFilterTypes.DEVICE_ID:
		case PurchaseHistoryFilterTypes.START_DATE:
			if (value instanceof Long) {
				retVal = true;
			}
			break;
		default:
			break;
		}
		return retVal;
	}

	/*
	 * Private class for storing the key and object array passed as part of
	 * {@link PurchaseHistoryFilterParam#setParam(Hashtable)} API.
	 */
	private static class FilterInfo {
		public Object[] filterData;
		public int[] filterType;

		protected FilterInfo(final int size) {
			filterType = new int[size];
			filterData = new Object[size];
		}
	}
}
//[FEATURE_GLOBAL_SEARCH_END]//

