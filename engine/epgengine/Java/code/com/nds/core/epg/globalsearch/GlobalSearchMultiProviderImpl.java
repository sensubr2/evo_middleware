//[FEATURE_GLOBAL_SEARCH_START]//
/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.0 Implementation
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  GlobalSearchMultiProviderImpl.java
 *  Author              :  Satish Ambati
 *  Originated          :
 *
 *******************************************************************************/
package com.nds.core.epg.globalsearch;

import com.nds.epg.appbase.JNI;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchMultiFilter;
import com.nds.epg.globalsearch.GlobalSearchMultiListener;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchMultiProvider;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;

public class GlobalSearchMultiProviderImpl implements GlobalSearchMultiProvider {

	/*
	 * GlobalSearch Filter criteria array. NOTE: Each GlobalSearch Filter
	 * criteria will have association with complete sortCriteria array object.
	 * i.e. globalSearchFilter[0] will consider sortCriteria array, but not
	 * sortCriteria[0].
	 */
	private GlobalSearchFilter[] globalSearchFilters;

	/*
	 * Sort Criteria
	 */
	private SortCriteria[] sortCriteria;

	/*
	 * Multi Search Handler
	 */
	private GlobalSearchMultiHandler globalSearchMultiHandler;

	/*
	 * Session Handle
	 */
	private long sessionHandle = GlobalSearchProviderImpl.INVALID_HANDLE;

	/*
	 * Session current status
	 */
	private int sessionStatus;
	
	/*
	 * Constructor to get the <code>GlobalSearchMultiProviderImpl</code> object.
	 * by passing filter, sortCriteria and listener <br>
	 */
	protected GlobalSearchMultiProviderImpl(
			final GlobalSearchMultiFilter filter,
			final SortCriteria[] sortCriteria,
			final GlobalSearchMultiListener listener) {
		this.sortCriteria = sortCriteria;
		this.globalSearchFilters = ((GlobalSearchMultiFilterImpl)filter).getGSFilterObjectArray();
		this.globalSearchMultiHandler = new GlobalSearchMultiHandler(listener);
		this.sessionHandle = GlobalSearchProviderImpl.INVALID_HANDLE;
		this.sessionStatus = 0;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.GlobalSearchMultiProviderImpl#startSearch()
	 */
	public void startSearch() throws GlobalSearchException {

		if (sessionHandle != GlobalSearchProviderImpl.INVALID_HANDLE) {
			throw new GlobalSearchException(
					GlobalSearchException.PREVIOUS_SEARCH_NOT_COMPLETED);
		}
		
		final int status = natMultiSearchStart();

		if (status != JNI.OK) {
			throw new GlobalSearchException(status);
		}
		this.sessionStatus = SearchStatus.IN_PROGRESS;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.GlobalSearchMultiProviderImpl#stopSearch()
	 */
	public void stopSearch() throws GlobalSearchException {

		if (this.sessionHandle == GlobalSearchProviderImpl.INVALID_HANDLE) {
			throw new GlobalSearchException(
					GlobalSearchException.SEARCH_NOT_STARTED_PREVIOUSLY);
		}
		
		final int status = natMultiSearchStop();

		if (status != JNI.OK) {
			throw new GlobalSearchException(status);
		}
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.GlobalSearchMultiProviderImpl#dispose()
	 */
	public void dispose() throws GlobalSearchException {

		if (this.sessionHandle == GlobalSearchProviderImpl.INVALID_HANDLE) {
			throw new GlobalSearchException(
					GlobalSearchException.SEARCH_NOT_STARTED_PREVIOUSLY);
		}
		
		/*
		 * EPG calling the method before they received the
		 * SearchStatus.COMPLETED. Then inorder to ensure the proper cleaning,
		 * all the 'GlobalSearchProvider' objects needs to be disposed.
		 */
		if (this.sessionStatus == SearchStatus.IN_PROGRESS
				|| this.sessionStatus == SearchStatus.INITIATED) {
			GlobalSearchProvider[] providerArray = null;
			try {
				providerArray = getResults();
				if (providerArray != null) {
					for (int i = 0; i < providerArray.length; i++) {
						providerArray[i].dispose();
					}
				}
			} catch (GlobalSearchException e1) {
				e1.printStackTrace();
			}
		}
		
		final int status = natMultiSearchClose();

		/* Invalidate the result List */
		this.sessionHandle = GlobalSearchProviderImpl.INVALID_HANDLE;

		if (status != JNI.OK) {
			throw new GlobalSearchException(status);
		}
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.globalsearch.GlobalSearchMultiProvider#getResults()
	 */
	public GlobalSearchProvider[] getResults() throws GlobalSearchException {

		GlobalSearchProvider[] globalSearchProvider = null;
		int index = 0;

		if (this.sessionHandle == GlobalSearchProviderImpl.INVALID_HANDLE) {
			throw new GlobalSearchException(
					GlobalSearchException.SEARCH_NOT_STARTED_PREVIOUSLY);
		}
		
		final long[] sessionHandleList = new long[this.globalSearchFilters.length];
		
		/* Returns the number of session Handles filled */
		final int count = natMultiSearchGetSessionHandles(sessionHandleList);

		if (count > 0) {
			globalSearchProvider = new GlobalSearchProviderImpl[count];

			for (index = 0; index < count; index++) {
				globalSearchProvider[index] = new GlobalSearchProviderImpl(
						sessionHandleList[index],
						globalSearchFilters[index],
						sortCriteria);
			}
		}
		return globalSearchProvider;
	}

	/* Native functions. */
	private native int natMultiSearchStart();

	private native int natMultiSearchStop();

	private native int natMultiSearchClose();

	private native int natMultiSearchGetSessionHandles(long[] sessionHandle);
	
	/*
	 * Private GlobalSearchMultiHandler class to handle the notifications.
	 */
	private class GlobalSearchMultiHandler {

		private GlobalSearchMultiListener listener = null;

		public void searchStatusNotification(final byte status,
				final GlobalSearchMultiProvider provider) {

			if (listener != null) {
				sessionStatus = status;
				switch (status) {

				case SearchStatus.COMPLETED:
					listener.onGlobalSearchStart(provider, status);
					break;

				case SearchStatus.STOP_SUCCESS:
					listener.onGlobalSearchStop(provider, status);
					break;

				case SearchStatus.FAILED:
				case SearchStatus.STOP_FAILED:
					listener.onGlobalSearchError(provider, status);
					break;

				default:
					break;
				}

			}
		}

		protected GlobalSearchMultiHandler(
				final GlobalSearchMultiListener listener) {
			this.listener = listener;
		}
	}
}
//[FEATURE_GLOBAL_SEARCH_END]//
