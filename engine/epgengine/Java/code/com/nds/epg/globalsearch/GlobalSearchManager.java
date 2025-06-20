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
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  GlobalSearchManager.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

import com.nds.core.epg.globalsearch.GlobalSearchManagerImpl;

/**
 * <code>GlobalSearchManager</code> class abstracts global search related
 * functionalities, whether it is suggestion(auto complete) search or whether it
 * is Event related search across the various related sources.
 * 
 * <p>
 * <h4>Application need to follow below steps for performing Auto Complete
 * operation:</h4>
 * <ol>
 * <li> Application need to create {@link AutoCompleteSearchFilter}. </li>
 * <li>Application need to call
 * {@link #getAutoCompleteSearchProvider(AutoCompleteSearchFilter, AutoCompleteSearchListener)}
 * to get the <code>AutoCompleteSearchProvider</code> object.</li>
 * <li>Wait for user to input the characters.</li>
 * <li>After character entry, application shall start the auto complete search
 * i.e. {@link AutoCompleteSearchProvider#startSearch(String)}</li>
 * <li>Engine will notify application about the search status once the results
 * are available. On success notification application shall retrieve the auto
 * complete result list by calling
 * {@link AutoCompleteSearchProvider#getSearchResultList()}</li>
 * </ol>
 * </p>
 * 
 * <p>
 * <h4>Application need to follow below steps for performing Global Search:</h4>
 * <ol>
 * <li> Application need to create {@link GlobalSearchFilter} and
 * {@link SortCriteria} and fill it accordingly. </li>
 * <li>Application need to call
 * {@link #getGlobalSearchProvider(GlobalSearchFilter, SortCriteria, GlobalSearchListener)}
 * to get the <code>GlobalSearchProvider</code> object.</li>
 * <li>Application shall start the global search i.e.
 * {@link GlobalSearchProvider#startSearch()}</li>
 * <li>Application shall set the retrieval size by calling
 * {@link RetrievalConfig#setSize(int)}</li>
 * <li>Engine will notify application about the search status once the results
 * are available. On success notification application shall call
 * {@link GlobalSearchProvider#retrievePage(RetrievalConfig)} method to retrieve
 * the page result list.</li>
 * <li>After retrieval success notification, application can get the result list
 * by calling {@link GlobalSearchProvider#getSearchResultList()}</li>
 * </ol>
 * 
 * <p>
 * <strong>Please Note:</strong> <br>
 * In Global search, if the search is Grid based using
 * {@link SearchFilter#RESULT_ELEMENT_TYPE_GRID_ITEM} then the step of setting
 * the {@link RetrievalConfig} is not required as the search is Time window
 * based. So on Search Complete, the search results can be retrieved. </br>
 * </p>
 * 
 * <p>
 * <strong>Please Note:</strong> <br>
 * Application programmers should be aware that there are limited number of
 * session that can be kept opened whether it is <code>Global Search</code> or
 * it is <code>Suggestion (Auto Completion)</code>. Hence they must use the
 * provider objects in an efficient way. </br>
 * </p>
 * 
 * @see AutoCompleteSearchProvider
 * @see GlobalSearchProvider
 * @see AutoCompleteSearchFilter
 * @see GlobalSearchFilter
 * @see SortCriteria
 * 
 */
public abstract class GlobalSearchManager {
	/*
	 * Instance of GlobalSearchManager
	 */
	private static GlobalSearchManager _Instance = null;

	/*
	 * Protected constructor
	 */
	protected GlobalSearchManager() {
		/* Default constructor */	
	}

	/**
	 * <code>GlobalSearchManager</code> class is a singleton, so do not allow
	 * access to constructor but do offer a <code>getInstance()</code> method.
	 * 
	 * <p>
	 * Application can get the instances of
	 * <code>AutoCompleteSearchProvider</code> and
	 * <code>GlobalSearchProvider</code> using
	 * {@link #getAutoCompleteSearchProvider(AutoCompleteSearchFilter, AutoCompleteSearchListener)}
	 * and
	 * {@link #getGlobalSearchProvider(GlobalSearchFilter, SortCriteria, GlobalSearchListener)}
	 * respectively. <br>
	 * Application can get the list of the searched string history using
	 * {@link #getSearchHistory()}
	 * </p>
	 * 
	 * @return The instance of <code>GlobalSearchManager</code>.
	 */
	public static GlobalSearchManager getInstance() {
		if (_Instance == null) {
			_Instance = new GlobalSearchManagerImpl();
		}
		return _Instance;
	}

	/**
	 * Method to get the <code>AutoCompleteSearchProvider</code> object. Each
	 * object of <code>AutoCompleteSearchProvider</code> is an unique instance
	 * of search session. In-order to have multiple auto complete search session
	 * active at same time, application needs to get different object and needs
	 * to handle callback/further operations accordingly.
	 * 
	 * @param filter
	 *            {@link AutoCompleteSearchFilter}
	 * @param listener
	 *            {@link AutoCompleteSearchListener}
	 * 
	 * @return <code>AutoCompleteSearchProvider</code> object.
	 * @throws IllegalArgumentException
	 *             If input parameters are null.
	 */
	public abstract AutoCompleteSearchProvider getAutoCompleteSearchProvider(
			AutoCompleteSearchFilter filter, AutoCompleteSearchListener listener)
			throws IllegalArgumentException;

	/**
	 * Method to get the <code>GlobalSearchProvider</code> object. Each object
	 * of <code>GlobalSearchProvider</code> is an unique instance of search
	 * session. In-order to have multiple global search session active at same
	 * time, application needs to get different object and needs to handle
	 * callback/further operations accordingly.
	 * 
	 * @param filter
	 *            Filter criteria object i.e. {@link GlobalSearchFilter}
	 * @param sortCriteria
	 *            Sort criteria i.e. {@link SortCriteria}
	 * @param listener
	 *            Listener object on which operation status will be returned
	 *            back i.e. {@link GlobalSearchListener}
	 * 
	 * @throws IllegalArgumentException
	 *             If the input parameters are null.
	 * 
	 * @return <code>GlobalSearchProvider</code> object.
	 */
	public abstract GlobalSearchProvider getGlobalSearchProvider(
			GlobalSearchFilter filter, SortCriteria sortCriteria,
			GlobalSearchListener listener) throws IllegalArgumentException;

	/**
	 * Method to get the <code>GlobalSearchProvider</code> object. Each object
	 * of <code>GlobalSearchProvider</code> is an unique instance of search
	 * session. In-order to have multiple global search session active at same
	 * time, application needs to get different object and needs to handle
	 * callback/further operations accordingly.
	 * 
	 * <p>
	 * <strong>NOTE: </strong> With this, application can indicate secondary or
	 * tertiary level of sorting which should be applied in cases where there
	 * are clashes between 2 results after applying the first level of sorting.<br>
	 * Moreover as sort criteria is also stored as part of search history, only
	 * primary sort criteria will be stored in history even if application has
	 * provided multiple sort criterias.
	 * </p>
	 * 
	 * @param filter
	 *            Filter criteria object i.e. {@link GlobalSearchFilter}
	 * @param sortCriteria
	 *            Array of Sort criteria i.e. {@link SortCriteria}
	 * @param listener
	 *            Listener object on which operation status will be returned
	 *            back i.e. {@link GlobalSearchListener}
	 * 
	 * @throws IllegalArgumentException
	 *             If the input parameters are null.
	 * 
	 * @return <code>GlobalSearchProvider</code> object.
	 */
	public abstract GlobalSearchProvider getGlobalSearchProvider(
			GlobalSearchFilter filter, SortCriteria[] sortCriteria,
			GlobalSearchListener listener) throws IllegalArgumentException;

	/**
	 * Method to get the <code>GlobalSearchMultiProvider</code> object. Each
	 * object of <code>GlobalSearchMultiProvider</code> is an unique instance of
	 * search session. <br>
	 * In-order to make multi search request, application can use this instance
	 * for request.
	 * 
	 * @param filter
	 *            composite Filter criteria object i.e.
	 *            {@link GlobalSearchMultiFilter} which array global search
	 *            filter objects. <br>
	 *            One filter object in composite filter will be used to create
	 *            an instance of new search request. Which means number of
	 *            internal search requests made is equal to the size of
	 *            composite filter.<br>
	 *            NOTE: All the search type for the input filters should be
	 *            unique.
	 * @param sortCriteria
	 *            Array of Sort criteria i.e. {@link SortCriteria}. <br>
	 *            Same sort criteria are applicable for the each instance of
	 *            internal new search request.
	 *            <p>
	 *            <strong>NOTE: </strong> With this, application can indicate
	 *            secondary or tertiary level of sorting which should be applied
	 *            in cases where there are clashes between 2 results after
	 *            applying the first level of sorting.<br>
	 *            Moreover as sort criteria is also stored as part of search
	 *            history, only primary sort criteria will be stored in history
	 *            even if application has provided multiple sort criterias.
	 *            </p>
	 * @param listener
	 *            Listener object on which Multi provider operation status will
	 *            be returned back i.e. {@link GlobalSearchMultiListener}
	 * 
	 * @throws IllegalArgumentException
	 *             If the input parameters are null.
	 * 
	 * @return <code>GlobalSearchMultiProvider</code> object.
	 */
	public abstract GlobalSearchMultiProvider getGlobalSearchMultiProvider(
			GlobalSearchMultiFilter filter, SortCriteria[] sortCriteria,
			GlobalSearchMultiListener listener);

	/**
	 * Method to get the search history list.
	 * 
	 * <p>
	 * If application has done some search previously, then this list will
	 * contain the set of last such search. Each element will have the related
	 * information like search string, sources on which the string was searched
	 * etc. stored <br>
	 * If no search was performed previously then no list will be returned to
	 * application rather <code>GlobalSearchException</code> will be thrown to
	 * application.
	 * </p>
	 * 
	 * @return SearchHistoryList List of previously searched strings with the
	 *         associated parameters also.
	 * @throws GlobalSearchException
	 *             If getting the history failed.
	 */
	public abstract SearchHistoryList getSearchHistory()
			throws GlobalSearchException;
	
	/**
	 * Method to clear the history list from the persistent storage.
	 * 
	 * <p>
	 * At any point of time application can clear the search history list by
	 * calling <code>clearHistory()</code>. This gives the user a measure of
	 * privacy, if they do not wish for their recent searches to be replayed by
	 * other users of the device (via suggestions).
	 * </p>
	 * 
	 * @throws GlobalSearchException
	 *             If clearing the search history is failed.
	 */
	public abstract void clearHistory() throws GlobalSearchException;
}
//[FEATURE_GLOBAL_SEARCH_END]//
