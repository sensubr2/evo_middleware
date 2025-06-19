//[FEATURE_GLOBAL_SEARCH_START]//
/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine 
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  SearchStatus.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

/**
 * The <code>SearchStatus</code> interface provide application information about
 * the search statuses that are passed to application through
 * {@link AutoCompleteSearchListener} and {@link GlobalSearchListener} callback
 * functions.
 * 
 * @see GlobalSearchListener
 * @see AutoCompleteSearchListener
 * 
 */
public interface SearchStatus {

	/**
	 * Search Status Initiated.
	 * 
	 * <p>
	 * This status will be notified to application when the search is initiated
	 * with the different content sources. <br>
	 * <B>NOTE:</B> This status will notified to application for global search
	 * only.
	 * </p>
	 */
	public static final byte INITIATED = 0;

	/**
	 * Search is in progress.
	 * 
	 * <p>
	 * This status indicate application that the search results are available
	 * and can be retrieved from now on. If application tried to retrieve the
	 * results before obtaining this notification, the results will not be
	 * provided because of insufficient results availability.<br>
	 * <B>NOTE:</B> This status will notified to application for global search
	 * only.
	 * </p>
	 */
	public static final byte IN_PROGRESS = 1;

	/**
	 * Search completed.
	 * 
	 * <p>
	 * This status indicate to application that search is completed and all the
	 * results to be retrieved from the server.
	 * </p>
	 */
	public static final byte COMPLETED = 2;

	/**
	 * Search interrupted.
	 * 
	 * <p>
	 * This status will be notified to application if application has
	 * interrupted the current on going search by calling
	 * {@link GlobalSearchProvider#stopSearch()}, which could immediately be
	 * followed by {@link #STOP_SUCCESS} or {@link #STOP_FAILED} notification. <br>
	 * <B>NOTE:</B> This status will notified to application for global search
	 * only.
	 * </p>
	 */
	public static final byte INTERRUPTED = 3;

	/**
	 * Search stopped after the configured timeout.
	 * 
	 * <p>
	 * This status will be notified to application if no results are retrieved
	 * in the configured timeout. This status also indicate that the search is
	 * stopped successfully, hence application does not need to call
	 * {@link GlobalSearchProvider#stopSearch()} or
	 * {@link AutoCompleteSearchProvider#stopSearch()} explicitly for stopping
	 * the search.
	 * </p>
	 */
	public static final byte TIMEDOUT = 4;

	/**
	 * Search stop failed even after the the configured timeout timer expired.
	 * 
	 * <p>
	 * This status will be notified to application if no results are retrieved
	 * in the configured timeout. This status also indicate that the search is
	 * not stopped successfully, hence application should call
	 * {@link GlobalSearchProvider#stopSearch()} explicitly for stopping the
	 * search. <br>
	 * <B>NOTE:</B> This status will notified to application for global search
	 * only.
	 * </p>
	 */
	public static final byte TIMEDOUT_STOP_FAILED = 5;

	/**
	 * Search failed.
	 * 
	 * <p>
	 * This status indicate that starting the search operation failed. Hence no
	 * results could be retrieved for display to user.
	 * </p>
	 */
	public static final byte FAILED = 6;

	/**
	 * Search stop success.
	 */
	public static final byte STOP_SUCCESS = 7;

	/**
	 * Search stop failed
	 */
	public static final byte STOP_FAILED = 8;

	/**
	 * Search close success.
	 */
	public static final byte DISPOSE_SUCCESS = 9;

	/**
	 * Search close failed
	 */
	public static final byte DISPOSE_FAILED = 10;

	/**
	 * Search retrieval success.
	 * 
	 * <p>
	 * This status indicate that the retrieval operation is successful and not
	 * application can get the search result list by calling
	 * {@link GlobalSearchProvider#getSearchResultList()}. <br>
	 * <B>NOTE:</B> This status will notified to application for global search
	 * only.
	 * </p>
	 */
	public static final byte RETRIEVAL_SUCCESS = 11;

	/**
	 * Search retrieval failed.
	 * 
	 * <p>
	 * This status indicate that the search results cannot be retrieved due to
	 * some failure and hence application shall not call
	 * {@link GlobalSearchProvider#getSearchResultList()} for getting the result
	 * list. <br>
	 * <B>NOTE:</B> This status will notified to application for global search
	 * only.
	 * </p>
	 */
	public static final byte RETRIEVAL_FAILED = 12;

	/**
	 * Search insufficient results available.
	 * 
	 * <p>
	 * This status indicate that the search results cannot be retrieved due to
	 * insufficient result set available and hence application shall not call
	 * {@link GlobalSearchProvider#getSearchResultList()} for getting the result
	 * list. <br>
	 * <B>NOTE:</B> This status will notified to application for global search
	 * only.
	 * </p>
	 */
	public static final byte RETRIEVAL_INSUFFICIENT = 13;

	/**
	 * Expansion for the collapsed result item succeeded.
	 * 
	 * <p>
	 * This status indicate that the expansion for the collapsed result is
	 * successful. Application can now get the expanded result set by calling
	 * {@link GlobalSearchProvider#getExpandedSearchResultList(long)} <br>
	 * <B>NOTE:</B> This status will notified to application for global search
	 * only.
	 * </p>
	 */
	public static final byte EXPAND_RESULT_SUCCESS = 14;

	/**
	 * Expansion for the collapsed result item failed.
	 * 
	 * <p>
	 * This status indicate that the expansion for the collapsed result is
	 * failed. Application should not call
	 * {@link GlobalSearchProvider#getExpandedSearchResultList(long)} to get the
	 * expanded result list. <br>
	 * <B>NOTE:</B> This status will notified to application for global search
	 * only.
	 * </p>
	 */
	public static final byte EXPAND_RESULT_FAILED = 15;

	/**
	 * Search time out results available.
	 * 
	 * <p>
	 * This status indicate that the search session is timed out but some
	 * results are available. Application can get those results by calling
	 * {@link GlobalSearchProvider#retrievePage(RetrievalConfig)} <br>
	 * </p>
	 */
	public static final byte TIMEOUT_RESULTS_AVAILABLE = 16;
	
	/**
	 * Search completed and data ready.
	 * 
	 * <p>
	 * This status indicate to application that search is completed and all the
	 * results are ready. EPG can get the search results. <br>
	 * This event is mutual exclusive to the {@link #COMPLETED}
	 * </p>
	 */
	public static final byte COMPLETED_AND_DATA_READY = 17;
}
//[FEATURE_GLOBAL_SEARCH_END]//
