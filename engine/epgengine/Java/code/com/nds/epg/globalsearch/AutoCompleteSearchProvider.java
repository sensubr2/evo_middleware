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
 *  File Name           :  AutoCompleteSearchProvider.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.epg.globalsearch;

/**
 * <p>
 * <code>AutoCompleteSearchProvider</code> provides interface for all Suggestion
 * based search related functionality.
 * </p>
 * 
 * <p>
 * <ol>
 * <li> Application can start/stop the Auto Complete search using
 * {@link #startSearch(String)} and {@link #stopSearch()} operations. </li>
 * <li> Application shall dispose the auto complete search by calling
 * {@link #dispose()} </li>
 * <li> Application will be notified with SUCCESS/FAILURE using
 * {@link AutoCompleteSearchListener} </li>
 * </ol>
 * </p>
 * 
 * <p>
 * <strong>Code Snippet and the sequence of call flows:</strong><br>
 * 
 * <pre>
 * // Application gets the AutoCompleteSearchFilter object and fill it with default
 * // parameters.
 * AutoCompleteSearchFilter acFilter = AutoCompleteSearchFilter
 * 		.getAutoCompleteSearchFilter();
 * acFilter.setMaxResults(10);
 * acFilter.setSource(SourceType.ALL);
 * acFilter.setTimeLimit(250);
 * acFilter.setSearchField(SearchFields.TITLE);
 * acFilter.setSearchLanguage(ISO639Lang.English);
 * 
 * // If application is interested in getting the next available character set also
 * acFilter.enableNextCharSupport(true);
 * 
 * // Get the auto complete search object.
 * AutoCompleteSearchProvider acSearch = GlobalSearchManager.getInstance()
 * 		.getAutoCompleteSearch(acFilter, this);
 * 
 * // User entered some characters and waits for the Auto complete List to be
 * // displayed to them.
 * // EPG start the auto complete search
 * acSearch.startSearch(searchString);
 * 
 * // Engine start the search with middleware and then wait for notification when
 * // search is success.
 * // Once available, Engine notifies EPG with the search status.
 * listener.onSearchStart(acSearch, SearchStatus.COMPLETED);
 * 
 * //EPG can now fetch the auto complete result list.
 * AutoCompleteSearchResultList acList = acSearch.getSearchResultList();
 * 
 * // If next character set support was enabled, EPG can fetch the byte array as
 * // below
 * byte[] nextCharacters = acSearch.getSuggestionLetters();
 * 
 * // The list is an iteration and hence EPG can iterate through the list fetching
 * // the elements.
 * //If at any instant of time, if EPG want to stop the on going search
 * // may be because user has entered another character before the previous search
 * // is completed
 * //or may be middleware is taking more time for search
 * acSearch.stopSearch();
 * 
 * //When the auto complete search object is no more in use, then
 * //Application should dispose() the search object to make sure that the search
 * //session is destroyed and all resources are freed properly.
 * acSearch.dispose();
 * </pre>
 * 
 * </p>
 */
public interface AutoCompleteSearchProvider {

	/**
	 * <code>startSearch()</code> starts searching for the list of Suggestions
	 * by creating a new search session, if not created previously. Engine
	 * notifies the application upon the completion of the search, stating that
	 * the Suggestion list is ready and the data can be fetched.
	 * 
	 * <p>
	 * The application needs to wait for the notification from the engine once
	 * the search is complete. Application can successfully retrieve the
	 * Suggestion list only after the notification is received. <br>
	 * <strong>[IMPORTANT]:</strong> If a time limit set is 0, then the search
	 * will continue until an explicit call to {@link #stopSearch()} is made. <br>
	 * </p>
	 * 
	 * <p>
	 * <B>NOTE:</B><br>
	 * <ol>
	 * <li>The {@link AutoCompleteSearchResultList} searched can be fetched
	 * using the {@link #getSearchResultList()}</li>
	 * <li>If {@link AutoCompleteSearchFilter#enableNextCharSupport(boolean)} is
	 * true, then application can fetch the next available character's byte
	 * array by calling {@link #getSuggestionLetters()}</li>
	 * <li>The application should explicitly call {@link #stopSearch()} to stop
	 * the search if previous search is not completed yet.</li>
	 * <li>The application should explicitly call {@link #dispose()} to close
	 * the search session when no more in use. <b>This is a mandatory call for
	 * application</b></li>
	 * </ol>
	 * </p>
	 * 
	 * <p>
	 * At a time only one search session is active and hence application can
	 * call {@link #startSearch(String)} and {@link #stopSearch()} in repeated
	 * manner but when the AutoCompleteSearchProvider is no more required,
	 * application should call {@link #dispose()} to close the search session
	 * and release all the resources allocated for this session.
	 * </p>
	 * 
	 * <p>
	 * A single buffer is used to provide the result. Once a new search is
	 * initiated, the old ResultList object should not be used to fetch the
	 * previous search result.
	 * </p>
	 * 
	 * <p>
	 * <b>NOTE:</b> <font color="red">The input string provided can be empty
	 * also but should not be <b>null<b>.</font>
	 * </p>
	 * 
	 * @param searchStr
	 *            String entered by user which needs to be auto completed
	 * @throws GlobalSearchException
	 *             If the start operation fails.
	 * @throws IllegalArgumentException
	 *             If input string is null.
	 */
	public void startSearch(String searchStr) throws GlobalSearchException,
			IllegalArgumentException;

	/**
	 * This method stops the previously started auto completed search request.
	 * 
	 * <p>
	 * <B>IMPORTANT:</B> This function should be called mandatorily by
	 * Application in the below scenario:
	 * 
	 * <ol>
	 * <li>Application has started the auto complete search and waiting for
	 * results. Before the results are retrieved by the middleware, user has
	 * entered another character. </li>
	 * <li>Application has set timeout of 0 in the auto complete search filter
	 * as a criteria. Thus middleware will keep on waiting until results are
	 * provided from the server. If there are no results matching the criteria
	 * or if the search is stuck because of no response from server, then before
	 * starting another search, Application should call {@link #stopSearch()}
	 * method.</li>
	 * </ol>
	 * 
	 * <B>NOTE:</B> Application can avoid calling this method if search is
	 * completed.
	 * </p>
	 * 
	 * @throws GlobalSearchException
	 *             <br>
	 *             If the search was not initiated previously<br>
	 *             If stop search operation fails.
	 */
	public void stopSearch() throws GlobalSearchException;

	/**
	 * Method to destroy the AutoComplete search session when it is no more in
	 * use.
	 * 
	 * <p>
	 * <b>[Note]:</b> This is the must to call method after auto complete search
	 * is no more required by application. This will free up the resources which
	 * was allocated for this session.
	 * </p>
	 * 
	 * @throws GlobalSearchException
	 *             <br>
	 *             If the search was never started.<br>
	 *             If destroy function fails.
	 */
	public void dispose() throws GlobalSearchException;

	/**
	 * <code>getSearchResultList()</code> method returns the AutoComplete search
	 * result list to Application.
	 * 
	 * <p>
	 * <B>NOTE:</B> Application shall call this method only after receiving the
	 * {@link SearchStatus#COMPLETED} notification.
	 * </p>
	 * 
	 * <p>
	 * A single buffer is used to provide the result. Once a new search is
	 * initiated, the old result list object should not be used to fetch the
	 * previous search result.
	 * </p>
	 * 
	 * @return {@link AutoCompleteSearchResultList}
	 * @throws GlobalSearchException
	 *             <br>
	 *             If the search was never started or is disposed already.</br>
	 */
	public AutoCompleteSearchResultList getSearchResultList()
			throws GlobalSearchException;

	/**
	 * <code>getSuggestionLetters()</code> method returns a string of available
	 * letters for the provided search string to Application.
	 * 
	 * <p>
	 * <B>NOTE:</B> Application shall call this method only after receiving the
	 * {@link SearchStatus#COMPLETED} notification.
	 * </p>
	 * 
	 * @return the nextLetters, a String containing available letters for the
	 *         input search string, can be null also.
	 * 
	 * @throws GlobalSearchException
	 *             If the search was never started or is disposed already.
	 */
	public String getSuggestionLetters() throws GlobalSearchException;
}
//[FEATURE_GLOBAL_SEARCH_END]//
