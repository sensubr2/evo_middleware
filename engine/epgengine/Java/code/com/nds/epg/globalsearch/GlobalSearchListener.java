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
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  globalSearchListener.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

/**
 * <p>
 * <code>GlobalSearchListener</code> interface is used to handle global search
 * events that are triggered to indicate the status of the search. The global
 * search status events are notification to application for: <br>
 * <ol>
 * <li> For the search start status through
 * {@link #onGlobalSearchStart(GlobalSearchProvider, int)}.</li>
 * <li> For the search stop status through
 * {@link #onGlobalSearchStop(GlobalSearchProvider, int)}.</li>
 * <li> For the search close status through
 * {@link #onGlobalSearchClose(GlobalSearchProvider, int)}.</li>
 * <li> For the session error status through
 * {@link #onGlobalSearchError(GlobalSearchProvider, int)}.</li>
 * <li> For the session expansion status through
 * {@link #onGlobalSearchExpand(GlobalSearchProvider, int)}.</li>
 * </ol>
 * </p>
 * 
 * <table border="2" bordercolor="#336699" cellpadding="2" cellspacing="2" * width="100%" summary="This table gives mapping between the callback method * that would be called on the event recieved.">
 * <CAPTION><EM>This table gives
 * mapping between the callback method that would be called on the event
 * recieved.</EM></CAPTION>
 * <tr>
 * <th bgcolor="#cccccc">Status Event</th>
 * <th bgcolor="#cccccc">callback Method to Application</th>
 * </tr>
 * <tr>
 * <td>COMPLETED<br>
 * IN_PROGRESS<br>
 * INITIATED<br>
 * TIMEOUT_RESULTS_AVAILABLE<br>
 * </td>
 * <td>onGlobalSearchStart()</td>
 * </tr>
 * <tr>
 * <td>DISPOSE_SUCCESS</td>
 * <td>onGlobalSearchClose()</td>
 * </tr>
 * <tr>
 * <td>RETRIEVAL_SUCCESS<br>
 * RETRIEVAL_INSUFFICIENT<br>
 * </td>
 * <td>onGlobalSearchRetrieval()</td>
 * </tr>
 * <tr>
 * <td>STOP_SUCCESS</td>
 * <td>onGlobalSearchStop()</td>
 * </tr>
 * <tr>
 * <td>EXPAND_RESULT_SUCCESS</td>
 * <td>onGlobalSearchExpand()</td>
 * </tr>
 * <tr>
 * <td>FAILED<br>
 * INTERRUPTED<br>
 * TIMEDOUT_STOP_FAILED<br>
 * TIMEDOUT<br>
 * DISPOSE_FAILED<br>
 * RETRIEVAL_FAILED<br>
 * STOP_FAILED<br>
 * EXPAND_RESULT_FAILED<br>
 * </td>
 * <td>onGlobalSearchError()</td>
 * </tr>
 * </table>
 * 
 * @see SearchStatus
 */
public interface GlobalSearchListener {

	/**
	 * Callback method through which engine notifies the application about the
	 * search start status
	 * 
	 * @param globalSearchProvider
	 *            <code>GlobalSearchProvider</code> object that the status event
	 *            relates to.
	 * @param status
	 *            status that caused the method to be called. Could be: <br>
	 *            {@link SearchStatus#COMPLETED},<br>
	 *            {@link SearchStatus#IN_PROGRESS},<br>
	 *            {@link SearchStatus#INITIATED},<br>
	 *            {@link SearchStatus#TIMEOUT_RESULTS_AVAILABLE},<br>
	 *            </br>
	 */
	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status);

	/**
	 * Callback method through which engine notifies the application about the
	 * search close status
	 * 
	 * @param globalSearchProvider
	 *            <code>GlobalSearchProvider</code> object that the status event
	 *            relates to.
	 * @param status
	 *            status that caused the method to be called. Could be: <br>
	 *            {@link SearchStatus#DISPOSE_SUCCESS}<br>
	 *            </br>
	 */
	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status);

	/**
	 * Callback method through which engine notifies the application about the
	 * search retrieval status
	 * 
	 * @param globalSearchProvider
	 *            <code>GlobalSearchProvider</code> object that the status event
	 *            relates to.
	 * @param status
	 *            status that caused the method to be called. Could be: <br>
	 *            {@link SearchStatus#RETRIEVAL_SUCCESS}<br>
	 *            {@link SearchStatus#RETRIEVAL_INSUFFICIENT}<br>
	 *            </br>
	 */
	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status);

	/**
	 * Callback method through which engine notifies the application about the
	 * search stop status
	 * 
	 * @param globalSearchProvider
	 *            <code>GlobalSearchProvider</code> object that the status event
	 *            relates to.
	 * @param status
	 *            status that caused the method to be called. Could be: <br>
	 *            {@link SearchStatus#STOP_SUCCESS}<br>
	 *            </br>
	 */
	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status);

	/**
	 * Callback method through which engine notifies the application about the
	 * search start status
	 * 
	 * @param globalSearchProvider
	 *            <code>GlobalSearchProvider</code> object that the status event
	 *            relates to.
	 * @param status
	 *            status that caused the method to be called. Could be: <br>
	 *            {@link SearchStatus#FAILED},<br> {@link SearchStatus#INTERRUPTED},<br>
	 *            {@link SearchStatus#TIMEDOUT_STOP_FAILED},<br>
	 *            {@link SearchStatus#TIMEDOUT}<br>
	 *            {@link SearchStatus#DISPOSE_FAILED},<br>
	 *            {@link SearchStatus#RETRIEVAL_FAILED},<br>
	 *            {@link SearchStatus#STOP_FAILED},<br>
	 *            {@link SearchStatus#EXPAND_RESULT_FAILED}<br>
	 *            </br>
	 */
	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status);

	/**
	 * Callback method through which engine notifies the application about the
	 * search start status
	 * 
	 * @param globalSearchProvider
	 *            <code>GlobalSearchProvider</code> object that the status event
	 *            relates to.
	 * @param status
	 *            status that caused the method to be called. Could be: <br>
	 *            {@link SearchStatus#EXPAND_RESULT_SUCCESS}<br>
	 *            </br>
	 */
	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status);
}
//[FEATURE_GLOBAL_SEARCH_END]//
