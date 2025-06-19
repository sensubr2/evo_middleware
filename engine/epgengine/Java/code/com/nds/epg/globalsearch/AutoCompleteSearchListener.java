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
 *  File Name           :  AutoCompleteListener.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 *
 ******************************************************************************/

package com.nds.epg.globalsearch;

/**
 * <p>
 * <code>AutoCompleteSearchListener</code> interface is used to handle auto
 * complete search events that are triggered to indicate the status of the
 * search. The auto complete search status events are notification to
 * application for: <br>
 * <ol>
 * <li> For the search start status through
 * {@link #onSearchStart(AutoCompleteSearchProvider, int)}.</li>
 * <li> For the search stop status through
 * {@link #onSearchStop(AutoCompleteSearchProvider, int)}.</li>
 * <li> For the session destroy status through
 * {@link #onSearchDestroy(AutoCompleteSearchProvider, int)}.</li>
 * <li> For the session error status through
 * {@link #onSearchError(AutoCompleteSearchProvider, int)}.</li>
 * </ol>
 * </p>
 * 
 * <table border="2" bordercolor="#336699" cellpadding="2" cellspacing="2" * width="100%" summary="This table provides input to Application about the * callback notified on recieving the corresponding event. ">
 * <CAPTION><EM>This
 * table provides input to Application about the callback notified on recieving
 * the corresponding event. </EM></CAPTION>
 * <tr>
 * <th bgcolor="#cccccc">Status Event</th>
 * <th bgcolor="#cccccc">callback Method to Application</th>
 * </tr>
 * <tr>
 * <td>COMPLETED<br>
 * TIMEOUT_RESULTS_AVAILABLE<br>
 * </td>
 * <td>onSearchStart()</td>
 * </tr>
 * <tr>
 * <td>STOP_SUCCESS</td>
 * <td>onSearchStop()</td>
 * </tr>
 * <tr>
 * <td>DISPOSE_SUCCESS</td>
 * <td>onSearchDestroy()</td>
 * </tr>
 * <tr>
 * <td>FAILED<br>
 * TIMEDOUT<br>
 * STOP_FAILED<br>
 * DISPOSE_FAILED<br>
 * </td>
 * <td>onSearchError()</td>
 * </tr>
 * </table>
 * 
 */
public interface AutoCompleteSearchListener {

	/**
	 * Callback method through which application will be notified about the auto
	 * complete search start status.
	 * 
	 * @param autoCompleteProvider
	 *            <code>AutoCompleteSearchProvider</code> object that the status
	 *            relates to.
	 * @param status
	 *            status that caused the method to be called. Could be: <br>
	 *            {@link SearchStatus#COMPLETED},
	 *            {@link SearchStatus#TIMEOUT_RESULTS_AVAILABLE}
	 */
	public void onSearchStart(AutoCompleteSearchProvider autoCompleteProvider,
			int status);

	/**
	 * Callback method through which application will be notified about the auto
	 * complete search stop status.
	 * 
	 * @param autoCompleteProvider
	 *            <code>AutoCompleteSearchProvider</code> object that the status
	 *            relates to.
	 * @param status
	 *            status that caused the method to be called. Could be: <br>
	 *            {@link SearchStatus#STOP_SUCCESS}
	 */
	public void onSearchStop(AutoCompleteSearchProvider autoCompleteProvider,
			int status);

	/**
	 * Callback method through which application will be notified about the auto
	 * complete search destroy status.
	 * 
	 * @param autoCompleteProvider
	 *            <code>AutoCompleteSearchProvider</code> object that the status
	 *            relates to.
	 * @param status
	 *            status that caused the method to be called. Could be: <br>
	 *            {@link SearchStatus#DISPOSE_SUCCESS}
	 */
	public void onSearchDestroy(
			AutoCompleteSearchProvider autoCompleteProvider, int status);

	/**
	 * Callback method through which application will be notified about the auto
	 * complete search error status.
	 * 
	 * @param autoCompleteProvider
	 *            <code>AutoCompleteSearchProvider</code> object that the status
	 *            relates to.
	 * @param status
	 *            status that caused the method to be called. Could be: <br>
	 *            {@link SearchStatus#FAILED}, {@link SearchStatus#TIMEDOUT}
	 *            {@link SearchStatus#STOP_FAILED}
	 *            {@link SearchStatus#DISPOSE_FAILED}
	 */
	public void onSearchError(AutoCompleteSearchProvider autoCompleteProvider,
			int status);
}
//[FEATURE_GLOBAL_SEARCH_END]//
