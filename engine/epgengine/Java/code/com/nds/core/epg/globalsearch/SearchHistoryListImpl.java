/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.epg.globalsearch
 *  File Name           :  SearchHistoryListImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 *
 ******************************************************************************/
//[FEATURE_GLOBAL_SEARCH_START]//
package com.nds.core.epg.globalsearch;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.SearchHistoryList;

/**
 * <code>SearchHistoryList</code> provides iteration through all the Search
 * History results obtained.
 * 
 */
public class SearchHistoryListImpl extends ListIteratorImpl implements
		SearchHistoryList {

	/*
	 * Default constructor to ensure application cannot instantiate this object.
	 */
	protected SearchHistoryListImpl() throws GlobalSearchException {
		// Get the search history size.
		int retVal = JNI.ERROR;
		final int historySize = natGetSearchHistorySize();

		// If list size is greater than 0, then only add the info objects.
		if (historySize > 0) {
			for (int i = 0; i < historySize; i++) {
				try {
					this.add(new SearchHistoryItemImpl());
				} catch (UnsupportedOperationException e) {
					retVal = JNI.ERROR;
					break;
				} catch (IllegalStateException e) {
					retVal = JNI.ERROR;
					break;
				}
			}

			// get the list from native.
			retVal = natGetSearchHistory(this.getListObjectArray(), historySize);

			try {
				this.setCurrentIndex(0);
			} catch (IndexOutOfBoundsException e2) {
				retVal = JNI.ERROR;
			}

			if (retVal != JNI.OK) {
				throw new GlobalSearchException(
						GlobalSearchException.RESULT_LIST_CREATION_FAILED,
						"List creation exception");
			}
		}
	}

	/* Native methods. */
	private static native int natGetSearchHistorySize();

	private static native int natGetSearchHistory(Object[] obj, int historySize);
}
//[FEATURE_GLOBAL_SEARCH_END]//

