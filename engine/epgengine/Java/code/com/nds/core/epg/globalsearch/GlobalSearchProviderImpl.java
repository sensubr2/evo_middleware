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
 *  Project Name        :  NDS Core EPG Engine - Core 4.0 Implementation
 *  Task/Module Name    :  com.nds.core.epg.globalsearch
 *  File Name           :  GlobalSearchProviderImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 *******************************************************************************/
//[FEATURE_GLOBAL_SEARCH_START]//
package com.nds.core.epg.globalsearch;

import com.nds.epg.appbase.JNI;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.globalsearch.SearchFailureReason;
import com.nds.epg.globalsearch.SearchFailureResponse;

public class GlobalSearchProviderImpl implements GlobalSearchProvider {

    /*
     * Constant for indicating the INVALID Handle.
     */
    protected static final int INVALID_HANDLE = 0;

    /*
     * Sort Criteria
     */
    private SortCriteria[] sortCriteria;

    /*
     * Global Search Filter
     */
    private GlobalSearchFilter globalSearchFilter;

    /*
     * Global Search Handler
     */
    private GlobalSearchHandler globalSearchHandler;

    /*
     * Result list.
     */
    private GlobalSearchResultList resultList;

    /*
     * Session Handle
     */
    private long sessionHandle = INVALID_HANDLE;

    /*
     * Protected Constructor
     */
    protected GlobalSearchProviderImpl() {
        globalSearchFilter = null;
        globalSearchHandler = null;
        sessionHandle = INVALID_HANDLE;
        sortCriteria = null;
        resultList = null;
    }

    /*
     * Protected constructor which returns the <code>GlobalSearchProvider</code>
     * object.
     */
    protected GlobalSearchProviderImpl(final GlobalSearchFilter filter, final SortCriteria sortFilter,
            final GlobalSearchListener listener) {
        globalSearchFilter = filter;
        sortCriteria = new SortCriteria[1];
        sortCriteria[0] = sortFilter;
        globalSearchHandler = new GlobalSearchHandler(listener);
        sessionHandle = INVALID_HANDLE;
        resultList = null;
    }

    protected GlobalSearchProviderImpl(final long sessionHandler, final GlobalSearchFilter filter,
                                        final SortCriteria[] sortFilter){
        globalSearchFilter = filter;
        sortCriteria = sortFilter;
        globalSearchHandler = null;
        sessionHandle = sessionHandler;
        resultList = null;
    }
    
    public GlobalSearchProviderImpl(final GlobalSearchFilter filter,
            final SortCriteria[] sortFilter, final GlobalSearchListener listener) {
        globalSearchFilter = filter;
        sortCriteria = sortFilter;
        globalSearchHandler = new GlobalSearchHandler(listener);
        sessionHandle = INVALID_HANDLE;
        resultList = null;
    }

    /*
     * (non-Javadoc)
     *
     * @see com.nds.epg.globalsearch.GlobalSearchProvider#startSearch()
     */
    public void startSearch() throws GlobalSearchException {

        /* Check whether application is trying to do the start again or not. */
        if (sessionHandle != INVALID_HANDLE) {
            throw new GlobalSearchException(
                    GlobalSearchException.PREVIOUS_SEARCH_NOT_COMPLETED);
        }
        
        final int status = natSearchStart();

        if (status != JNI.OK) {
            throw new GlobalSearchException(status);
        }
    }

    /*
     * (non-Javadoc)
     *
     * @see com.nds.epg.globalsearch.GlobalSearchProvider#stopSearch()
     */
    public void stopSearch() throws GlobalSearchException {

        if (sessionHandle == INVALID_HANDLE) {
            throw new GlobalSearchException(
                    GlobalSearchException.SEARCH_NOT_STARTED_PREVIOUSLY);
        }

        final int status = natSearchStop();

        if (status != JNI.OK) {
            throw new GlobalSearchException(status);
        }
    }

    /*
     * (non-Javadoc)
     *
     * @see com.nds.epg.globalsearch.GlobalSearchProvider#dispose()
     */
    public void dispose() throws GlobalSearchException {
        if (sessionHandle == INVALID_HANDLE) {
            /* No requirement of throwing any exception as the search is not
               started previously. */
            return;
        }

        final int status = natSearchClose();

        if (status != JNI.OK) {
            throw new GlobalSearchException(status);
        }
    }

    /*
     * (non-Javadoc)
     *
     * @see com.nds.epg.globalsearch.GlobalSearchProvider#retrievePage(int,
     * com.nds.epg.globalsearch.RetrievalConfig)
     */
    public void retrievePage(final RetrievalConfig retrievalConfig)
            throws GlobalSearchException, IllegalArgumentException {
        if (retrievalConfig == null) {
            throw new NullPointerException();
        }

        if (sessionHandle == INVALID_HANDLE) {
            throw new GlobalSearchException(
                    GlobalSearchException.SEARCH_NOT_STARTED_PREVIOUSLY);
        }

        /*
         * New page is requested to be retrieved. Hence invalidate the previous
         * page result set.
         */
        resultList = null;

        if ((((GlobalSearchFilterImpl) globalSearchFilter)
              .getResultElementType() & SearchFilter.RESULT_ELEMENT_TYPE_GRID_ITEM) == SearchFilter.RESULT_ELEMENT_TYPE_GRID_ITEM) {
			throw new GlobalSearchException(
					GlobalSearchException.ILLEGAL_OPERATION);
		}

		/*
		 * {@link RetrievalDirection.JUMP_LOCATOR_PAGE} should be set only when
		 * {@link GlobalSearchFilter#setJumpLocator}.
		 */
		if ((retrievalConfig.getDirection() == RetrievalDirection.JUMP_LOCATOR_PAGE)
				&& (null == ((GlobalSearchFilterImpl) globalSearchFilter)
						.getJumpLocator())) {
			throw new GlobalSearchException(
					GlobalSearchException.ILLEGAL_OPERATION);
		}

        final int status = natRetrievePage(retrievalConfig);

        if (status != JNI.OK) {
            throw new GlobalSearchException(status);
        }
    }

    /*
     * (non-Javadoc)
     *
     * @see com.nds.epg.globalsearch.GlobalSearchProvider#getResultCount()
     */
    public int getResultCount() throws GlobalSearchException {
        if (sessionHandle == INVALID_HANDLE) {
            throw new GlobalSearchException(
                    GlobalSearchException.SEARCH_NOT_STARTED_PREVIOUSLY);
        }

        return natGetResultCount();
    }

    /*
     * (non-Javadoc)
     *
     * @see com.nds.epg.globalsearch.GlobalSearchProvider#expandResults(int, int)
     */
    public void expandResults(final String collapseId, final int source)
            throws GlobalSearchException, IllegalArgumentException {
        if ((source < SourceType.BROADCAST) || (source > SourceType.ALL)) {
            throw new IllegalArgumentException();
        }
        if (collapseId == null) {
            throw new NullPointerException();
        }

        if (sessionHandle == INVALID_HANDLE) {
            throw new GlobalSearchException(
                    GlobalSearchException.SEARCH_NOT_STARTED_PREVIOUSLY);
        }

        final int ret = natExpandResults(collapseId, source);

        if (ret != JNI.OK) {
            throw new GlobalSearchException(ret);
        }
    }

    /*
     * (non-Javadoc)
     *
     * @see com.nds.epg.globalsearch.GlobalSearchProvider#getSearchResultList()
     */
    public GlobalSearchResultList getSearchResultList()
            throws GlobalSearchException {
        if (sessionHandle == INVALID_HANDLE) {
            throw new GlobalSearchException(
                    GlobalSearchException.SEARCH_NOT_STARTED_PREVIOUSLY);
        }
        if (resultList == null) {
            resultList = new GlobalSearchResultListImpl(sessionHandle, globalSearchFilter);
        }

        return resultList;
    }

    /*
     * (non-Javadoc)
     *
     * @see com.nds.epg.globalsearch.GlobalSearchProvider#getExpandedSearchResultList(long)
     */
    public GlobalSearchResultList getExpandedSearchResultList(final String collapseId)
            throws GlobalSearchException {
        if (sessionHandle == INVALID_HANDLE) {
            throw new GlobalSearchException(
                    GlobalSearchException.SEARCH_NOT_STARTED_PREVIOUSLY);
        }

        return new GlobalSearchResultListImpl(sessionHandle, globalSearchFilter);
    }

    /*
     * (non-Javadoc)
     *
     * @see com.nds.epg.globalsearch.GlobalSearchProvider#saveRecentSearchQuery()
     */
    public void saveRecentSearchQuery() throws GlobalSearchException {
        final int ret = natSaveRecentSearchQuery();

        if (ret != JNI.OK) {
            throw new GlobalSearchException(ret);
        }
    }

    /*
     * (non-Javadoc)
     *
     * @see com.nds.epg.globalsearch.GlobalSearchProvider#getLastRetrievedStartIndex()
     */
    public int getLastRetrievedStartIndex(){
        return natGetLastRetrievedStartIndex();
    }

    /*
     * (non-Javadoc)
     *
     * @see com.nds.epg.globalsearch.GlobalSearchProvider#getSearchFailureReason()
     */
    public int getSearchFailureReason() throws GlobalSearchException {
        if (sessionHandle == INVALID_HANDLE) {
            throw new GlobalSearchException(
                    GlobalSearchException.SEARCH_NOT_STARTED_PREVIOUSLY);
        }

        return natGetSearchFailureReason();
    }

    /*
     * (non-Javadoc)
     *
     * @see com.nds.epg.globalsearch.GlobalSearchProvider#getSearchFailureResponse()
     */
    public SearchFailureResponse getSearchFailureResponse() throws GlobalSearchException {

        SearchFailureResponse objFailureResponse = null;

        if (sessionHandle == INVALID_HANDLE) {
            throw new GlobalSearchException(
                    GlobalSearchException.SEARCH_NOT_STARTED_PREVIOUSLY);
        }

        objFailureResponse = new SearchFailureResponseImpl();

        final int ret = natGetSearchFailureResponse(objFailureResponse);

        if (ret != JNI.OK) {
            throw new GlobalSearchException(
                    GlobalSearchException.OPERATION_FAILED);
        }
        return objFailureResponse;
    }

    /* Native functions. */
    private native int natSearchStart();

    private native int natSearchStop();

    private native int natSearchClose();

    private native int natRetrievePage(RetrievalConfig retrievalConfig);

    private native int natGetResultCount();

    private native int natExpandResults(String collapseId, int source);

    private native int natSaveRecentSearchQuery();

    private native int natGetLastRetrievedStartIndex();

    private native int natSetSearchListener();

    private native int natGetSearchFailureReason();

    private native int natGetSearchFailureResponse(SearchFailureResponse objFailureResponse);
    /*
     * Private globalSearchHandler class to handle the notifications.
     *
     */
    private class GlobalSearchHandler {
        /*
         * Listener for notifying application of the global search status
         */
        private GlobalSearchListener listener = null;

        public void searchStatus(final byte status, final GlobalSearchProvider provider) {

            if (listener != null) {
                switch (status) {
                case SearchStatus.INITIATED:
                case SearchStatus.IN_PROGRESS:
                case SearchStatus.COMPLETED:
                case SearchStatus.TIMEOUT_RESULTS_AVAILABLE:
                    listener.onGlobalSearchStart(provider, status);
                    break;

                case SearchStatus.STOP_SUCCESS:
                    listener.onGlobalSearchStop(provider, status);
                    break;

                case SearchStatus.DISPOSE_SUCCESS:
                    sessionHandle = INVALID_HANDLE;
                    /* Invalidate the result list. */
                    resultList = null;
                    listener.onGlobalSearchClose(provider, status);
                    break;

                case SearchStatus.RETRIEVAL_SUCCESS:
                case SearchStatus.RETRIEVAL_INSUFFICIENT:
                    listener.onGlobalSearchRetrieval(provider, status);
                    break;

                case SearchStatus.EXPAND_RESULT_SUCCESS:
                    listener.onGlobalSearchExpand(provider, status);
                    break;

                case SearchStatus.FAILED:
                case SearchStatus.INTERRUPTED:
                case SearchStatus.TIMEDOUT:
                case SearchStatus.TIMEDOUT_STOP_FAILED:
                case SearchStatus.DISPOSE_FAILED:
                case SearchStatus.RETRIEVAL_FAILED:
                case SearchStatus.STOP_FAILED:
                case SearchStatus.EXPAND_RESULT_FAILED:
                    listener.onGlobalSearchError(provider, status);
                    break;

                default:
                    break;
                }
            }
        }

        /*
         * Protected constructor
         *
         * @param listener Global Search Listener
         */
        protected GlobalSearchHandler(final GlobalSearchListener listener) {
            this.listener = listener;
        }
    }

    /*
     * (non-Javadoc)
     *
     * @see com.nds.epg.globalsearch.GlobalSearchProvider#getSearchFilter()
     * 
     */
    public SearchFilter getSearchFilter() {
        return globalSearchFilter;
    }

    /*
     * (non-Javadoc)
     *
     * @see com.nds.epg.globalsearch.GlobalSearchProvider#getSearchSort()
     * 
     */
    public SortCriteria[] getSearchSort() {
        return sortCriteria;
    }

    /*
     * (non-Javadoc)
     *
     * @see com.nds.epg.globalsearch.GlobalSearchProvider#setSearchListener()
     */
    public void setSearchListener(final GlobalSearchListener listener) {
        if (listener == null) {
            throw new IllegalArgumentException();
        }

        /* Updating of search Listener will not be allowed */
        if (globalSearchHandler == null) {
            globalSearchHandler = new GlobalSearchHandler(listener);
            natSetSearchListener();
        }
    }
    
}
//[FEATURE_GLOBAL_SEARCH_END]//
