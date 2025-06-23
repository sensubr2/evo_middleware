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
 *  Task/Module Name    :  com.nds.core.epg.globalsearch						*
 *  File Name           :  GlobalSearchManagerImpl.java							*
 *  Author              :  Abhoy Goyal				                            *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Manager class for all kind of search (Suggestion or	*
 *                      :  Global)                                             	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_GLOBAL_SEARCH_START]//
package com.nds.core.epg.globalsearch;

import com.nds.epg.appbase.JNI;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;
import com.nds.epg.globalsearch.AutoCompleteSearchListener;
import com.nds.epg.globalsearch.AutoCompleteSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchMultiFilter;
import com.nds.epg.globalsearch.GlobalSearchMultiListener;
import com.nds.epg.globalsearch.GlobalSearchMultiProvider;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.SearchHistoryList;
import com.nds.epg.globalsearch.SortCriteria;

public class GlobalSearchManagerImpl extends GlobalSearchManager {
	
	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchManager#getAutoCompleteSearch(com.nds.epg.globalsearch.AutoCompleteSearchFilter,
	 *      com.nds.epg.globalsearch.AutoCompleteSearchListener)
	 */
	public AutoCompleteSearchProvider getAutoCompleteSearchProvider(
			final AutoCompleteSearchFilter filter, final AutoCompleteSearchListener listener)
			throws IllegalArgumentException {
		if ((filter == null) || (listener == null)) {
			throw new IllegalArgumentException();
		}

		return new AutoCompleteSearchProviderImpl(filter, listener);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchManager#getGlobalSearch(com.nds.epg.globalsearch.GlobalSearchFilter,
	 *      com.nds.epg.globalsearch.SortCriteria,
	 *      com.nds.epg.globalsearch.GlobalSearchListener)
	 */
	public GlobalSearchProvider getGlobalSearchProvider(final GlobalSearchFilter filter,
			final SortCriteria sortCriteria, final GlobalSearchListener listener)
			throws IllegalArgumentException {
		if ((filter == null) || (listener == null) || (sortCriteria == null)) {
			throw new IllegalArgumentException();
		}

		return new GlobalSearchProviderImpl(filter, sortCriteria, listener);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.globalsearch.GlobalSearchManager#getGlobalSearchProvider(
	 * com.nds.epg.globalsearch.GlobalSearchFilter,
	 * com.nds.epg.globalsearch.SortCriteria[],
	 * com.nds.epg.globalsearch.GlobalSearchListener)
	 */
	public GlobalSearchProvider getGlobalSearchProvider(final GlobalSearchFilter filter,
			final SortCriteria[] sortCriteria, final GlobalSearchListener listener)
			throws IllegalArgumentException {
		if ((filter == null) || (listener == null) || (sortCriteria == null) ||
				(sortCriteria.length == 0)) {
			throw new IllegalArgumentException();
		}

		for (int count = 0; count < sortCriteria.length; count++) {
			if (sortCriteria[count] == null) {
				throw new IllegalArgumentException();
			}
		}

		return new GlobalSearchProviderImpl(filter, sortCriteria, listener);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchManager#getSearchHistory()
	 */
	public SearchHistoryList getSearchHistory()
			throws GlobalSearchException {
		return new SearchHistoryListImpl();
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchManager#clearHistory()
	 */
	public void clearHistory() throws GlobalSearchException {
		final int ret = natClearSearchHistory();

		if (ret != JNI.OK) {
			throw new GlobalSearchException(
					GlobalSearchException.CLEARING_HISTORY_FAILED);
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see
	 * com.nds.epg.globalsearch.GlobalSearchManager#getGlobalSearchMultiProvider
	 */
	public GlobalSearchMultiProvider getGlobalSearchMultiProvider(
			final GlobalSearchMultiFilter filter,
			final SortCriteria[] sortCriteria,
			final GlobalSearchMultiListener listener) {

		if ((filter == null) || (listener == null) || (sortCriteria == null)
				|| (sortCriteria.length == 0)) {
			throw new IllegalArgumentException();
		}
		return new GlobalSearchMultiProviderImpl(filter, sortCriteria, listener);
	}
	
	/* Native function */
	private static native int natClearSearchHistory();
}
//[FEATURE_GLOBAL_SEARCH_END]//

