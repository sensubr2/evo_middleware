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
 *  File Name           :  GlobalSearchMultiProvider.java
 *  Author              :  Satish Ambati
 *  Originated          :
 *
 *******************************************************************************/
package com.nds.epg.globalsearch;

/**
 * <p>
 * <code>GlobalSearchMultiProvider</code> abstracts all the Global Search Multi
 * session request related functionality.
 * </p>
 * 
 * <p>
 * <ol>
 * <li>Application can start/stop or close the search by calling
 * {@link #startSearch()}/{@link #stopSearch()} or {@link #dispose()}</li>
 * 
 * <li>Application will be notified with the SUCCESS/FAILURE status using the
 * <code>GlobalSearchMultiListener</code>.</li>
 * <li>Application can get the multi provider search results output as array of
 * <code>GlobalSearchProvider</code> by calling {@link #getResults()}. <br>
 * The order of the search results will be in the same order of input filters
 * given for the multi search provider
 * {@link GlobalSearchManager#getGlobalSearchMultiProvider()}</li>
 * </ol>
 * </p>
 * 
 * <p>
 * <strong>Code Snippet and the sequence of call flows:</strong><br>
 * 
 * <pre>
 * // If application want to start the multi search request by creating the multi
 * // search provider with filter criteria as,
 * // like if they want to filter on VOD events, which are under some
 * // classifications,
 * 
 * //Sort criteria
 * SortCriteria sortCriteria = new SortCriteria();
 * sortCriteria.setOrder(SORT_ORDER_ASCENDING);
 * sortCriteria.setType(SORT_TYPE_TITLE);
 * 
 * GlobalSearchFilter gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
 * 
 * // For each instance of filter
 * gsFilter.setSource(VOD);
 * gsFilter.setMaxEvent(1000);
 * gsFilter.setClassificationIds(classificationId);
 * // Fills the advanced criteria
 * gsFilter.setTimeLimit(1500); // 1.5 secs
 * 
 * GlobalSearchMultiFilter gsMultiFilter = GlobalSearchMultiFilter
 * 		.getSearchMultiFilter();
 * 
 * gsMultiFilter.add(gsFilter); //add Filter1
 * 
 * // Overide the classification Id
 * gsFilter.setClassificationIds(classificationId);
 * 
 * gsMultiFilter.add(gsFilter); //add Filter2
 * 
 * // Get the global search object.
 * GlobalSearchMultiProvider gsSearch = GlobalSearchManager.getInstance()
 * 		.getGlobalSearchMultiProvider(gsMultiFilter, sortCriteria, this);
 * 
 * // EPG start the global search
 * gsSearch.startSearch();
 * 
 * // Engine start the search with middleware and then wait for notification when
 * // search is success.
 * 
 * // Once available,Engine notifies the Complete notification.
 * listener.onGlobalSearchStart(gsSearch, SearchStatus.COMPLETED);
 * 
 * // EPG can now gets the result sessions provider.
 * GlobalSearchProvider[] gsList = gsSearch.getResults();
 * 
 * // The list is an array and hence EPG can iterate through and fetching
 * // the elements.
 * 
 * // If at any instant of time, if EPG want to stop the on going search
 * // may be because user has pressed back key or explicitly stopped.
 * gsSearch.stopSearch();
 * 
 * // When the global search object is no more in use, then
 * // Application should dispose() the search object to make sure that the search
 * // session is destroyed and all resources are freed properly.
 * gsSearch.dispose();
 * </pre>
 * 
 * </p>
 */
public interface GlobalSearchMultiProvider {

	/**
	 * This API starts the search request which in turn makes the multiple
	 * requests by creating search sessions for the list of <code>Content</code>
	 * as per the <code>GlobalSearchFilter</code> given, by creating a new
	 * search session.<br>
	 * Engine notifies the application upon the completion of the search via
	 * {@link GlobalSearchMultiListener#onGlobalSearchStart()}, stating that the
	 * individual search session list is ready.
	 * 
	 * <p>
	 * The application needs to wait for the notification from the engine once
	 * the search is complete. The application can successfully retrieve the
	 * result list only after the notification is received. <br>
	 * </p>
	 * 
	 * <p>
	 * <b>NOTE:</b>
	 * <ol>
	 * <li>The searched results can be fetched using the {@link #getResults()}</li>
	 * <li>The application should explicitly call {@link #stopSearch()} to stop
	 * the search.</li>
	 * <li>The application should explicitly call {@link #dispose()} to close
	 * the search session when no more in use. <B>[IMPORTANT]</B> Once stopped,
	 * application cannot restart the search again.</li>
	 * <li>At a time only one search session is active.</li>
	 * </ol>
	 * </p>
	 * 
	 * @throws GlobalSearchException
	 *             If the start operation fails.<br>
	 */
	public void startSearch() throws GlobalSearchException;

	/**
	 * This method stops the previously started global search request.<br>
	 * The search stop status is notifed via
	 * {@link GlobalSearchMultiListener#onGlobalSearchStop()}
	 * 
	 * <p>
	 * <b>IMPORTANT:</b> This will only stop the multi search request. The
	 * search results which are GloablSearchProvider objects are still valid. <br>
	 * <b>NOTE:</b> Once the search session is stopped, it cannot be restarted.
	 * </p>
	 * 
	 * @throws GlobalSearchException
	 *             If the search was not initiated previously <br>
	 *             If stop search operation fails.
	 */
	public void stopSearch() throws GlobalSearchException;

	/**
	 * Method to destroy the search session.
	 * 
	 * <p>
	 * <b>[Note]:</b> This is the must to call method after global search multi
	 * request is over. This will free up the resources which was allocated for
	 * this session.
	 * </p>
	 * 
	 * @throws GlobalSearchException
	 *             If the search was never started.<br>
	 *             If destroy function fails.
	 */
	public void dispose() throws GlobalSearchException;

	/**
	 * This method returns the Search result list to Application.
	 * <p>
	 * Note: Application should wait for search complete notification on multi
	 * search provider before calling this API. <br>
	 * The list returned by this API contains only the list of the search
	 * sessions {@link GlobalSearchProvider} in {@link SearchStatus#COMPLETED}
	 * state.<br>
	 * Application just need to
	 * {@link GlobalSearchProvider#retrievePage(RetrievalConfig)} to get the
	 * results.
	 * </p>
	 * 
	 * <p>
	 * <b>IMPORTANT:</b> The search results are still valid even after the multi
	 * search request is stopped/destroyed. <br>
	 * </p>
	 * 
	 * @return array of {@link GlobalSearchProvider} instances
	 * 
	 * @throws GlobalSearchException
	 *             If the search was never started or is disposed already or
	 *             search not completed.
	 */
	public GlobalSearchProvider[] getResults() throws GlobalSearchException;

}
//[FEATURE_GLOBAL_SEARCH_END]//
