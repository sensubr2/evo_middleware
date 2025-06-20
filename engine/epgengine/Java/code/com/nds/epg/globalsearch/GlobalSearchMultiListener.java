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
 *  File Name           :  GlobalSearchMultiListener.java
 *  Author              :  Satish Ambati
 *  Originated          :  
 *
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

/**
 * <p>
 * <code>GlobalSearchMultiListener</code> interface is used to handle Global
 * Search Multi Provider events that are triggered to indicate the status of the
 * search. The global search status events are notification to application for:
 * <br>
 * <ol>
 * <li>For the search start status through
 * {@link #onGlobalSearchStart(GlobalSearchMultiProvider, int)}.</li>
 * <li>For the search stop status through
 * {@link #onGlobalSearchStop(GlobalSearchMultiProvider, int)}.</li>
 * <li>For the session error status through
 * {@link #onGlobalSearchError(GlobalSearchMultiProvider, int)}.</li>
 * </ol>
 * </p>
 * 
 * <table border="2" bordercolor="#336699" cellpadding="2" cellspacing="2" * width="100%" summary="This table gives mapping between the callback method * that would be called on the event recieved.">
 * <CAPTION>This table gives mapping between the callback method that would be
 * called on the event recieved.</CAPTION>
 * <tr>
 * <th bgcolor="#cccccc">Status Event</th>
 * <th bgcolor="#cccccc">Callback Method to Application</th>
 * </tr>
 * 
 * <tr>
 * <td>COMPLETED</td>
 * <td>onGlobalSearchStart()</td>
 * </tr>
 * 
 * <tr>
 * <td>STOP_SUCCESS</td>
 * <td>onGlobalSearchStop()</td>
 * </tr>
 * 
 * <tr>
 * <td>FAILED<br>
 * STOP_FAILED</td>
 * <td>onGlobalSearchError()</td>
 * </tr>
 * 
 * </table>
 * 
 * @see SearchStatus
 */
public interface GlobalSearchMultiListener {

	/**
	 * Callback method through which engine notifies the application about the
	 * search start status
	 * 
	 * @param globalSearchProvider
	 *            <code>GlobalSearchMultiProvider</code> object that the status
	 *            event relates to.
	 * @param status
	 *            status that caused the method to be called. Could be: <br>
	 *            {@link SearchStatus#COMPLETED}
	 */
	public void onGlobalSearchStart(
			GlobalSearchMultiProvider globalSearchProvider, int status);

	/**
	 * Callback method through which engine notifies the application about the
	 * search stop status
	 * 
	 * @param globalSearchProvider
	 *            <code>GlobalSearchMultiProvider</code> object that the status
	 *            event relates to.
	 * @param status
	 *            status that caused the method to be called. Could be: <br>
	 *            {@link SearchStatus#STOP_SUCCESS}
	 * 
	 */
	public void onGlobalSearchStop(
			GlobalSearchMultiProvider globalSearchProvider, int status);

	/**
	 * Callback method through which engine notifies the application about the
	 * search start status
	 * 
	 * @param globalSearchProvider
	 *            <code>GlobalSearchMultiProvider</code> object that the status
	 *            event relates to.
	 * @param status
	 *            status that caused the method to be called. Could be: <br>
	 *            {@link SearchStatus#FAILED},<br> {@link SearchStatus#STOP_FAILED}
	 */
	public void onGlobalSearchError(
			GlobalSearchMultiProvider globalSearchProvider, int status);

}
//[FEATURE_GLOBAL_SEARCH_END]//
