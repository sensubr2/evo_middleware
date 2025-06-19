/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.search									*
 *  File Name           :  SearchManager.java 									*
 *  Author              :  Dipankar Dey				                            *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Manager class for all kind of event search 			*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.search;

import com.nds.core.epg.search.SearchManagerImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.EventList;

/**
 * This class abstracts all event search related functionality. Using this class
 * application can perform search on AZ event and events across different
 * services. But not both on same time. Application has to stop previous one to
 * start another fresh search.
 */
public abstract class SearchManager {
	private static SearchManager instanceOfSearchManager = null;

	/**
	 * Method returns Singleton SearchManager handle for the application.
	 * Application can perform Search operation using this.
	 * 
	 * @return an Instance of the Search Manager.
	 */
	public static SearchManager getInstance() {
		return (instanceOfSearchManager == null) ? (instanceOfSearchManager = new SearchManagerImpl())
				: instanceOfSearchManager;
	}

	/**
	 * This API starts searching for the list of Events as per the filter given,
	 * by creating a new search session. The Engine notifies the application
	 * upon the completion of the search, stating that the list of events is
	 * ready and the data can be fetched.
	 * 
	 * <p>
	 * NOTE: Using this Filter the application can request for the following: 1.
	 * List of all programs in stored program schedule, on all channels, sorted
	 * alphabetically by program name. 2. List of all programs on all channels
	 * with particular event genre, sorted alphabetically by program name. 3.
	 * Filter the Sorted list of events by first 2 characters of program name.
	 * 4. Filter the Sorted list of events of particular genre by sub genre. 5.
	 * Filter the list of events based on the start time. 6. Search for all Box
	 * Office movies based on a particular event genre.7.Search for all events
	 * by a word which is part of the event name(eg.,'cric' or 'mat' for cricket match)
	 * along with genre,content,rating.8.Search for all events by a word which is part 
	 * event synopsis along with other parameters like genre,content,rating.9.
	 * Search for all events by wild character in event name(eg.,'ri' or 'a' for
	 * cricket match) along with other parameters like genre,content,rating.
	 * 10.Search for all events by wild character in event synopsis along with 
	 * other parameters like genre,content,rating.
	 * </p>
	 * 
	 * <p>
	 * The application needs to wait for the notification from the engine once
	 * the search is complete. The application can succesfully retrieve the main
	 * events only after the notification is recieved. It can retrieve the
	 * events that have multiple episodes or repeats (collapsed events), using a
	 * separate list called the list of Collapsed Events. Collapsed Events are
	 * subsequent events after Main Events and that match on event name .
	 * <B>[Note]</B> : If the search didn't find any event this API will never
	 * send any notification to application. But it monitors all the time for
	 * the events if search is not stopped explicitly by application. So for
	 * example one can get the notification after 2 days.
	 * </p>
	 * 
	 * <p>
	 * NOTE: 1) The EventList searched can be fetched using the getEventList()
	 * API. 2) It is mandatory for the application to register the
	 * SearchListener to receive the notification. 3) The application should
	 * explicitly call stopSearch() to stop the search and to close the search
	 * session.
	 * </p>
	 * 
	 * <p>
	 * NOTE: At a time only search is active and if the application needs to
	 * start a new search, then the currently active search needs to be
	 * explicitly stopped.
	 * </p>
        * <p>
	 * A single buffer is used to provide the result. Once 
	 * a new search is initiated, the old searchList object should not be used to fetch 
	 * the previous search result.
	 * </p>
	 * 
	 * @param SearchFilter
	 *            search criteria
	 * @throws InvalidParameterException
	 *             when an invalid filter is used
	 * @throws SearchException
	 *             when a search is initiated before the previous search is
	 *             completed , or when its unable to start the search with the
	 *             given filter.
	 * 
	 */
	public abstract void startSearch(SearchFilter searchFilter)
			throws InvalidParameterException, SearchException;

	/**
	 * This API stops searching for the Events and closes the search session.
	 * 
	 * @throws SearchException
	 *             when the search session was unable to be stopped.
	 */
	public abstract void stopSearch() throws SearchException;

	/**
	 * Registers the application to receive the notification when the event
	 * search is complete and the data is ready to eb retrieved.
	 * 
	 * @param listener
	 *            SearchListener object to recieve the notification from Engine
	 * @throws InvalidParameterException
	 *             if the listener object being registered is invalid
	 */
	public abstract void registerSearchListener(SearchListener listener)
			throws InvalidParameterException;

	/**
	 * Deregisters the application from recieving the notification from Engine
	 * for event search completion
	 * 
	 * @param listener
	 *            SearchListener object to recieve the notification from Engine
	 * @throws InvalidParameterException
	 *             if the listener object being registered is invalid
	 */
	public abstract void deRegisterSearchListener(SearchListener listener)
			throws InvalidParameterException;

	/**
	 * Get the list of Events that have been searched for.
	 * <p>
	 * Note: This list returned by this API contains only the list of the main
	 * events. The application needs to use DVBEvent.getCollapsedAZEventList()
	 * to get the list of collapsed events for a main event.
	 * 
	 * Collapsed Events are subsequent events after Main Events and that match
	 * on event name .
	 * </p>
	 * 
	 * <p>
	 * A single buffer is used to provide the result. Once 
	 * a new search is initiated, the old searchList object should not be used to fetch 
	 * the previous search result.
	 * </p>	 
	 * @return EventList List of Main Events.
	 * @throws SearchException
	 *             If the list was unable to be retrieved
	 */
	public abstract EventList getEventList() throws SearchException;
	/**
	 * Registers the application to receive the notification when the advance event
	 * search is complete and the data is ready to be retrieved.
	 * 
	 * @param listener
	 *            AdvanceSearchListener object to recieve the notification from Engine
	 * @throws InvalidParameterException
	 *             if the listener object being registered is invalid
	 */

	public abstract void registerAdvanceSearchListener(AdvanceSearchListener listener)
	throws InvalidParameterException;
	/**
	 * Deregisters the application from recieving the notification from Engine
	 * for advance event search completion
	 * 
	 * @param listener
	 *            AdvanceSearchListener object to recieve the notification from Engine
	 * @throws InvalidParameterException
	 *             if the listener object being registered is invalid
	 */
	
	public abstract void deregisterAdvanceSearchListener(AdvanceSearchListener listener)
	throws InvalidParameterException;
	/**
	 * API to Get the list of search results. Application need to give the offset
	 * from which a list of result is required.The size of list is client configurable
	 * and need to be mentioned in client.h.e.g., if offset =20, then starting from
	 * 20th element, get list of result.
	 * @param offset - offset for total no of results,i.e., point from where to get result
	 * @throws searchException 
	 **/

	public abstract AdvanceSearchList getEventList(int offset) throws SearchException;
}
