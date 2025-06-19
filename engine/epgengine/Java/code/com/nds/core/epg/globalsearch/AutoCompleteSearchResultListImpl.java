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
 *  File Name           :  AutoCompeteSearchResultListImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
//[FEATURE_GLOBAL_SEARCH_START]//
package com.nds.core.epg.globalsearch;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.globalsearch.AutoCompleteSearchResultList;
import com.nds.epg.globalsearch.GlobalSearchException;

/**
 * <p>
 * <code>AutoCompleteSearchResultListImpl</code> provides an interface to the
 * application to access the list of auto complete results.
 * </p>
 */
public class AutoCompleteSearchResultListImpl extends ListIteratorImpl implements
		AutoCompleteSearchResultList {

	/*
	 * Protected constructor.
	 */
	private AutoCompleteSearchResultListImpl() {
		
	}

	/*
	 * Constructor. Creates the AutoComplete search result list.
	 * 
	 * @throws GlobalSearchException If the list size is less than 0.
	 */
	protected AutoCompleteSearchResultListImpl(final long sessionHandle)
			throws GlobalSearchException {
		// Create the event Cache list.
		final int autoCompleteSize = natCreateAutoCompleteListCache(sessionHandle);
		int retVal = JNI.OK;

		// If list size is greater than 0, then only add the info objects.
		if (autoCompleteSize > 0) {
			for (int i = 0; i < autoCompleteSize; i++) {
				try {
					this.add(new AutoCompleteSearchResultItemImpl());
				} catch (UnsupportedOperationException e) {
					retVal = JNI.ERROR;
					break;
				} catch (IllegalStateException e) {
					retVal = JNI.ERROR;
					break;
				}
			}
			if (retVal != JNI.OK) {
				throw new GlobalSearchException(
						GlobalSearchException.RESULT_LIST_CREATION_FAILED);
			}

			// get the list from native.
			retVal = natFillAutoCompleteListCache(sessionHandle, this
					.getListObjectArray(), autoCompleteSize);

			try {
				this.setCurrentIndex(0);
			} catch (IndexOutOfBoundsException e2) {
				retVal = JNI.ERROR;
			}

			if (retVal != JNI.OK) {
				throw new GlobalSearchException(
						GlobalSearchException.RESULT_LIST_CREATION_FAILED);
			}
		}
	}

	/* Native Functions */
	private static native int natCreateAutoCompleteListCache(long sessionHandle);

	private static native int natFillAutoCompleteListCache(long sessionHandle,
			Object[] autoCompleteEntry, int listSize);

}
//[FEATURE_GLOBAL_SEARCH_END]//
