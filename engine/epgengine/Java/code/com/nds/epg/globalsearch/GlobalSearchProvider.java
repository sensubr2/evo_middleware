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
 *  File Name           :  GlobalSearchProvider.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 *******************************************************************************/
package com.nds.epg.globalsearch;

/**
 * <p>
 * <code>GlobalSearchProvider</code> abstracts all the Global Search related
 * functionality.
 * </p>
 *
 * <p>
 * <ol>
 * <li> Application can start/stop or close the search by calling
 * {@link #startSearch()}/{@link #stopSearch()} or {@link #dispose()} </li>
 * <li> Application can navigate to the first page, next page or previous page
 * results by calling {@link #retrievePage(RetrievalConfig)}. <br>
 * <B>NOTE:</B> Prior to this Application shall set the retrieval size by calling
 * {@link RetrievalConfig#setSize(int)}. If not set then a default value of
 * {@link RetrievalConfig#DEFAULT_RETRIEVAL_SIZE} will be used.</li>
 * <li> Application can request to expand a collapsed result by calling
 * {@link #expandResults(long, int)}. </li>
 * <li> Application will be notified with the SUCCESS/FAILURE status using the
 * <code>GlobalSearchListener</code>. </li>
 * <li> Application can get the <code>GlobalSearchResultList</code> by calling
 * {@link #getSearchResultList()} </li>
 * </ol>
 * </p>
 *
 * <p>
 * <strong>Code Snippet and the sequence of call flows:</strong><br>
 *
 * <pre>
 * // If application want to filter the search results by providing advanced
 * // criteria,
 * // like if they want to filter on broadcast events, which will be broadcasted
 * // between 10 AM and 10 PM,
 * //with genre ALL, with parental rating as 13 and star rating between 2 - 5
 * // Application gets the GlobalSearchFilter object and fill it with required
 * // parameters.
 * GlobalSearchFilter gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
 * gsFilter.setSource(SI);
 * gsFilter.setMaxEvent(5);
 * gsFilter.setString(searchString);
 *
 * //Fills the advanced criteria
 * gsFilter.setStartTime(startTime); // startTime i.e. 10 AM in UTC format.
 * gsFilter.setEndTime(endTime); // endTime i.e. 10 PM in UTC format.
 * gsFilter.setCategory(MAIN_CATEGORY_ALL, SUB_CATEGORY_ALL);
 * gsFilter.setMinParentalRating(0);
 * gsFilter.setMaxParentalRating(13);
 * gsFilter.setMinStarRating(2);
 * gsFilter.setMaxStarRating(5);
 *
 * gsFilter.setTimeLimit(1500); // 1.5 secs
 * gsFilter.setSearchField(TITLE); //search only in title.
 *
 * //Sort criteria
 * SortCriteria sortCriteria = new SortCriteria();
 * sortCriteria.setOrder(SORT_ORDER_ASCENDING);
 * sortCriteria.setType(SORT_TYPE_TITLE);
 *
 * //Get the global search object.
 * GlobalSearchProvider gsSearch = GlobalSearchManager.getInstance()
 * 		.getGlobalSearch(gsFilter, sortCriteria, this);
 *
 * // EPG start the global search
 * gsSearch.startSearch();
 *
 * // Engine start the search with middleware and then wait for notification when
 * // search is success.
 * // Once available, Engine notifies EPG with the search status.
 * listener.onGlobalSearchStart(gsSearch, SearchStatus.INITIATED);
 * //Application can update the UI indicating the initiated status.
 *
 * //Engine notifies the in progress notification.
 * listener.onGlobalSearchStart(gsSearch, SearchStatus.IN_PROGRESS);
 *
 * // EPG can now call the retrieve API to fetch the results.
 * RetrievalConfig retrievalConfig = new RetrievalConfig();
 *
 * retrievalConfig.setSize(10);
 * retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);
 *
 * gsSearch.retrievePage(retrievalConfig);
 *
 * //Engine notifies the retrieve status.
 * listener.onGlobalSearchRetrieve(gsSearch, SearchStatus.RETRIEVAL_SUCCESS);
 *
 * //EPG can now display the result list.
 * GlobalSearchResultList gsList = gsSearch.getSearchResultList();
 *
 * // The list is an iteration and hence EPG can iterate through the list fetching
 * // the elements.
 *
 * //If at any instant of time, if EPG want to stop the on going search
 * //may be because user has pressed back key or explicitly stopped.
 * gsSearch.stopSearch();
 *
 * //When the global search object is no more in use, then
 * //Application should dispose() the search object to make sure that the search
 * //session is destroyed and all resources are freed properly.
 * gsSearch.dispose();
 * </pre>
 *
 * </p>
 */
public interface GlobalSearchProvider {

	/**
	 * This API starts searching for the list of <code>Content</code> as per
	 * the <code>GlobalSearchFilter</code> given, by creating a new search
	 * session. Engine notifies the application upon the completion of the
	 * search, stating that the GlobalSearchResult list is ready and the data
	 * can be fetched.
	 *
	 * <p>
	 * The application needs to wait for the notification from the engine once
	 * the search is complete. The application can successfully retrieve the
	 * Events list only after the notification is received. <br>
	 * <B>[Note]</B> : If a timeout is not provided then the search will
	 * continue until an explicit call to {@link #stopSearch()} is made. <br>
	 * </p>
	 *
	 * <p>
	 * <b>NOTE:</b>
	 * <ol>
	 * <li> The {@link GlobalSearchResultList} searched can be fetched using the
	 * {@link #getSearchResultList()} </li>
	 * <li> The application should explicitly call {@link #stopSearch()} to stop
	 * the search. </li>
	 * <li> The application should explicitly call {@link #dispose()} to close
	 * the search session when no more in use. <B>[IMPORTANT]</B> Once stopped,
	 * application cannot restart the search again.</li>
	 * <li> At a time only one search session is active.</li>
	 * <li> A single buffer is used to provide the result. Once a new search is
	 * initiated, the old ResultList object should not be used to fetch the
	 * previous search result.</li>
	 * </ol>
	 * </p>
	 *
	 * @throws GlobalSearchException
	 *             If the start operation fails.<br>
	 */
	public void startSearch() throws GlobalSearchException;

	/**
	 * This method stops the previously started global search request.
	 *
	 * <p>
	 * <b>IMPORTANT:</b> This will only stop the search. The search session is
	 * still valid and all the resources are not freed. <br>
	 * <b>NOTE:</b> Once the search session is stopped, it cannot be restarted.
	 * </p>
	 *
	 * @throws GlobalSearchException
	 *             <br>
	 *             If the search was not initiated previously <br>
	 *             If stop search operation fails.
	 */
	public void stopSearch() throws GlobalSearchException;

	/**
	 * Method to destroy the search session.
	 * <p>
	 * <b>[Note]:</b> This is the must to call method after global search is
	 * over. This will free up the resources which was allocated for this
	 * session.
	 * </p>
	 *
	 * @throws GlobalSearchException
	 *             <br>
	 *             If the search was never started.<br>
	 *             If destroy function fails.
	 */
	public void dispose() throws GlobalSearchException;

	/**
	 * Method to retrieve the first/next/previous page set from the result list.
	 *
	 * <p>
	 * <strong>NOTE:</strong> Using this method application can get the result
	 * list based on the index also. This is helpful for application in
	 * scenarios where user is navigating the pages quickly without waiting for
	 * the results.<br>
	 * </p>
	 *
	 * @param retrievalConfig
	 *            Retrieval configuration. It may specify number of elements to
	 *            skipped in +ve or -ve direction and the retrieval direction.
	 *
	 * @throws GlobalSearchException
	 *             In case of any failure in the operation
	 * @throws IllegalArgumentException
	 *             If invalid parameters are passed.
	 *
	 * @see RetrievalConfig
	 */
	public void retrievePage(RetrievalConfig retrievalConfig)
			throws GlobalSearchException, IllegalArgumentException;

	/**
	 * Method returns the number of elements present in the search.
	 *
	 * <p>
	 * If the search is not completed and partially updated, the result size
	 * will be updated based on the size of the search query elements. <br>
	 * For each threshold limit, a notification {@link SearchStatus#IN_PROGRESS}
	 * will be sent to application.
	 * </p>
	 *
	 * to application mentioning the search query is partially updated.
	 *
	 * @return size Size of the search query
	 */
	public int getResultCount() throws GlobalSearchException;

	/**
	 * This method to expand the result if they are part of collapsed event.
	 *
	 * <p>
	 * After retrieval of search results, if a particular result is collapsed,
	 * application can call this method to expand the collapsed result into a
	 * expanded result set. <br>
	 * <B>NOTE:</B> Application shall call this method only after getting the
	 * search result set. Application shall pass the collapse identifier
	 * associated with the collapsed result, in order to get the expanded result
	 * set.
	 * </p>
	 *
	 * @param collapseId
	 *            Collapsed result list Id.
	 *
	 * @param source
	 *            {@link SourceType}, from which source the expanded result is
	 *            required.
	 *
	 * @throws GlobalSearchException
	 *             If expand operation fails.
	 *
	 * @throws IllegalArgumentException
	 *             If passed source type is unrecognised.
	 */
	public void expandResults(String collapseId, int source)
			throws GlobalSearchException, IllegalArgumentException;

	/**
	 * This method returns the Search result list to Application.
	 * <p>
	 * Note: Application should wait for retrieval notification before calling
	 * this API. The list returned by this API contains only the list of the
	 * main contents. The application needs to call
	 * {@link #expandResults(long, int)} if the result is collapsed. After
	 * receiving the expand notification application can get the expanded result
	 * list by calling {@link #getExpandedSearchResultList(long)}.
	 * </p>
	 * 
	 * 
	 * <p>
	 * <strong>Please Note:</strong> <br>
	 * In Global search, if the search is Grid based using
	 * {@link SearchFilter#RESULT_ELEMENT_TYPE_GRID_ITEM} then the step of
	 * setting the {@link RetrievalConfig} is not required as the search is Time
	 * window based. So on Search Complete, the search results can be retrieved.
	 * </br>
	 * </p>
	 * 
	 * <p>
	 * A single buffer is used to provide the result. Once a new search is
	 * initiated, the old result list object should not be used to fetch the
	 * previous search result.
	 * </p>
	 * 
	 * @return {@link GlobalSearchResultList}
	 * @throws GlobalSearchException
	 *             If the search was never started or is disposed already.
	 * 
	 * @see SearchResultItem
	 * @see SearchResultGridItem
	 */
	public GlobalSearchResultList getSearchResultList()
			throws GlobalSearchException;

	/**
	 * This method returns the expanded result list to Application.
	 *
	 * <p>
	 * This method shall be called by application after a list is expanded which
	 * was previously collapsed. Application should wait for expansion
	 * notification before calling this API.
	 * </p>
	 *
	 * <p>
	 * A single buffer is used to provide the result. Once a new search is
	 * initiated, the old list object should not be used to fetch the previous
	 * search result.
	 * </p>
	 *
	 * @param collapseId
	 *            Unique id to identify the collapsed results.
	 *
	 * @return {@link GlobalSearchResultList}
	 * @throws GlobalSearchException
	 *             <br>
	 *             If the search was never started or is disposed already.</br>
	 */
	public GlobalSearchResultList getExpandedSearchResultList(String collapseId)
			throws GlobalSearchException;

	/**
	 * This method saves the recent search.
	 *
	 * <p>
	 * <code>saveRecentSearchQuery()</code> should be called by application to
	 * save the recent searches done by user. Application should call this
	 * method after initiating the search or before destroying the object. <br>
	 * <strong>NOTE:</strong> This function does not validate whether the search
	 * was made previously or not. Even if the search was performed with null
	 * string, the same will be stored in NVRAM.
	 * </p>
	 *
	 * @throws GlobalSearchException
	 *             If operation fails.
	 */
	public void saveRecentSearchQuery() throws GlobalSearchException;

	/**
	 * This method returns the index of the last successful page retrieval.
	 *
	 * <p>
	 * The application maintains a page caching mechanism for faster display of
	 * the retrieved result. When the application requests for a page that is
	 * not in cache it sets the skip count via
	 * {@link RetrievalConfig#setSkipCount(int)}. In order to set the skip count
	 * to retrieve the correct page, the application should know the start index
	 * of the last page that was retrieved successfully.<br>
	 * <code>getLastRetrievedStartIndex()</code> returns this value. Please
	 * note, that the last retrieved index is not affected by a call to
	 * {@link #expandResults(String, int)}
	 * </p>
	 *
	 * @return start index of the last retrieved page.
	 */
	public int getLastRetrievedStartIndex();

	/**
	 * Associates the search listener with session.
	 * 
	 * <p>
	 * Applicable only when the <code>GlobalSearchProvider</code> object is an
	 * output of the {@link GlobalSearchMultiProvider#getResults()}
	 * </p>
	 * 
	 * @param listener
	 *            object on which further operation status will be returned back
	 *            i.e. {@link GlobalSearchListener}
	 * 
	 * @throws IllegalArgumentException
	 *             If the input parameters are null.
	 */
	public void setSearchListener(GlobalSearchListener listener);

	/**
	 * Method to get the search filter associated with session.<br>
	 * 
	 * Application can use this method to get the global search filter with in
	 * the global search provider
	 * 
	 * @return the global search filter object
	 */
	public SearchFilter getSearchFilter();

	/**
	 * Method to get the search sort associated with session.<br>
	 * 
	 * Application can use this method to get the search sort criteria with in
	 * the global search provider
	 * 
	 * @return the search sort object
	 */
	public SortCriteria[] getSearchSort();

 	/**
 	 * Method returns the search failure reason.
 	 *
 	 * <p>
 	 * If the search is failed, application uses this method to
 	 * get the failure reason with in global search provider. <br>
 	 * </p>
 	 *
 	 * to application mentioning the search query is partially updated.
 	 *
 	 * @see SearchFailureReason
 	 */
        public int getSearchFailureReason() throws GlobalSearchException;

 	/**
 	 * Method returns the search failure response.
 	 *
 	 * <p>
 	 * If the search is failed, application uses this method to
 	 * get the failure response with in global search provider. <br>
 	 * </p>
 	 *
 	 * to application mentioning the search query is partially updated.
 	 *
 	 * @see SearchFailureResponse
 	 */
        public SearchFailureResponse getSearchFailureResponse() throws GlobalSearchException;
}
//[FEATURE_GLOBAL_SEARCH_END]//
