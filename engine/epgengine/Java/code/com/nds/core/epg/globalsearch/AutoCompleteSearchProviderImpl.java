/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  Global Search                                        *
 *  Task/Module Name    :  com.nds.core.search                                  *
 *  File Name           :  AutoCompleteSearchProviderImpl.java                  *
 *  Author              :  Abhoy Goyal                                          *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  This class performs all the operations for Auto      *
 *                         search.                                              *
 *                      :                                                       *
 *                                                                              *
 ****************************************************************************** */
//[FEATURE_GLOBAL_SEARCH_START]//
package com.nds.core.epg.globalsearch;

import com.nds.epg.appbase.JNI;
import com.nds.epg.globalsearch.AutoCompleteSearchResultList;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.AutoCompleteSearchProvider;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;
import com.nds.epg.globalsearch.AutoCompleteSearchListener;
import com.nds.epg.globalsearch.SearchStatus;

public class AutoCompleteSearchProviderImpl implements AutoCompleteSearchProvider {

    /*
     * Constant for indicating the INVALID Handle.
     */
    private static final long INVALID_HANDLE = 0;

    /*
     * Private class instance to handle the auto complete events.
     */
    private AutoCompleteSearchHandler searchHandler = null;

    /*
     * Auto Complete filter associated with this search session.
     */
    private AutoCompleteSearchFilter searchFilter = null;

    /*
     * Auto complete search result list
     */
    private AutoCompleteSearchResultList resultList = null;

    /*
     * Auto Complete session handle.
     */
    private long sessionHandle;

    /*
     * Protected Constructor to ensure Application can not instantiate.
     */
    private AutoCompleteSearchProviderImpl() {

    }

    /*
     * Protected constructor for getting the <code>AutoCompleteSearchProviderImpl</code>
     * object.
     * 
     */
    protected AutoCompleteSearchProviderImpl(final AutoCompleteSearchFilter filter,
            final AutoCompleteSearchListener listener) {
        this.searchFilter = filter;
        this.searchHandler = new AutoCompleteSearchHandler(listener);
        this.sessionHandle = INVALID_HANDLE;
    }

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.epg.globalsearch.AutoCompleteSearchProvider#startSearch(java.lang.String)
     */
    public void startSearch(final String searchStr) throws GlobalSearchException,
            IllegalArgumentException {
        if (searchStr == null)
            throw new IllegalArgumentException();

        /*
         * Invalidate the previous result cache.
         */
        resultList = null;
        
        /*
         * Start the search. If session is not created, will be created at the
         * native layer.
         */
        final int ret = natStartSearch(searchStr);

        if (ret != JNI.OK)
            throw new GlobalSearchException(ret);

    }

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.epg.globalsearch.AutoCompleteSearchProvider#stopSearch()
     */
    public void stopSearch() throws GlobalSearchException {
        /*
         * Check whether the session is already created or not. If not, then
         * throw the exception.
         */
        if (this.sessionHandle == INVALID_HANDLE) {
            throw new GlobalSearchException(
                    GlobalSearchException.SEARCH_NOT_STARTED_PREVIOUSLY);
        }

        /* Stop the search. */
        final int ret = natStopSearch();
        
        if (ret != JNI.OK)
            throw new GlobalSearchException(ret);
    }

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.epg.globalsearch.AutoCompleteSearchProvider#dispose()
     */
    public void dispose() throws GlobalSearchException {
        /*
         * Check whether the session is already created or not. If not, then
         * throw the exception.
         */
        if (this.sessionHandle == INVALID_HANDLE) {
            /* No requirement of throwing any exception as the search is not
               started previously. */
            return;
        }

        final int ret = natDestroy();

        if (ret != JNI.OK)
            throw new GlobalSearchException(ret);

    }

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.epg.globalsearch.AutoCompleteSearchProvider#getSearchResultList()
     */
    public AutoCompleteSearchResultList getSearchResultList()
            throws GlobalSearchException {
        if (this.sessionHandle == INVALID_HANDLE)
            throw new GlobalSearchException(
                    GlobalSearchException.SEARCH_NOT_STARTED_PREVIOUSLY);

        /*
         * Protecting the call by checking whether the previous list is fetched or not.
         */
        if (resultList == null) {
            resultList = new AutoCompleteSearchResultListImpl(this.sessionHandle);
        }
        
        return resultList; 
    }

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.epg.globalsearch.AutoCompleteSearchProvider#
     * getSuggestionLetters()
     */
    public String getSuggestionLetters() throws GlobalSearchException {
        if (this.sessionHandle == INVALID_HANDLE)
            throw new GlobalSearchException(
                    GlobalSearchException.SEARCH_NOT_STARTED_PREVIOUSLY);

        return natGetSuggestionLetters();
    }

    /*
     * The <code>AutoCompleteSearchHandler</code> is a private internal class
     * which handles the Auto Complete Search notifications.
     * 
     */
    private class AutoCompleteSearchHandler {

        /*
         * listener for notifying application of the auto complete status.
         */
        private AutoCompleteSearchListener listener = null;

        public void eventStatus(final byte status, final AutoCompleteSearchProvider provider) {
            if (listener != null) {
                switch (status) {
                case SearchStatus.DISPOSE_SUCCESS:
                    //InValidate the Session
                    sessionHandle = INVALID_HANDLE;
                    resultList = null;
                    listener.onSearchDestroy(provider, status);                 
                    break;

                case SearchStatus.COMPLETED:
                case SearchStatus.TIMEOUT_RESULTS_AVAILABLE:
                    listener.onSearchStart(provider, status);
                    break;

                case SearchStatus.STOP_SUCCESS:
                    listener.onSearchStop(provider, status);
                    break;

                case SearchStatus.DISPOSE_FAILED:
                case SearchStatus.FAILED:
                case SearchStatus.TIMEDOUT:
                case SearchStatus.STOP_FAILED:
                    listener.onSearchError(provider, status);
                    break;

                default:
                    break;
                }
            }
        }

        /*
         * Default protected constructor.
         * 
         * @param listener Auto complete Search Listener
         */
        protected AutoCompleteSearchHandler(final AutoCompleteSearchListener listener) {
            this.listener = listener;
        }
    }

    /* Native Methods. */
    private native int natStartSearch(String str);

    private native int natStopSearch();

    private native int natDestroy();

    private native String natGetSuggestionLetters();
}
//[FEATURE_GLOBAL_SEARCH_END]//
