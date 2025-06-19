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
 *  File Name           :  SearchFilter.java                   					*
 *  Author              :  Dipankar Dey	                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface for setting the filter criteria while 		*		
 *  					:  doing the search of events 				          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  																			*
 ****************************************************************************** */

package com.nds.epg.search;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.epg.search.SearchFilterImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceCategory;
import com.nds.epg.si.service.ServiceFilter;

/**
 * <code>SearchFilter </code> provides an interface to the application to set a
 * filter criteria to retrieve the list of events.
 * 
 * <p>
 * NOTE: Using this Filter the application can request for the following: 1.
 * List of all programs in stored program schedule, on all channels, sorted
 * alphabetically by program name. 2. List of all programs on all channels with
 * particular event genre, sorted alphabetically by program name. 3. Filter the
 * Sorted list of events by first 2 characters of program name. 4. Filter the
 * Sorted list of events of particular genre by sub genre. 5. Filter the list of
 * events based on the start time. 6. Search for all Box Office movies based on
 * a particular event genre
 * 
 * The application needs to wait for the notification from the engine once the
 * search is complete. The application can retrieve events that have multiple
 * episodes or repeats, using a separate list called the list of Collapsed
 * Events. Collapsed Events are subsequent events after Main Events and that
 * match on event name .
 * </p>
 * 
 * <p>
 * Currently the duration and the max event based filtering is not implemented
 * for ExtendedEventFilter.
 * </p>
 * 
 */
public abstract class SearchFilter implements EventFilter {

	/**
	 * This constant can be used only when application wants to search based on
	 * event main genre.
	 */
	public static final int INVALID_SUB_GENRE = 0xFFFFFFFF;

	/**
	 * This is default number of events to be searched at a single search query
	 */
	public static final int DEFAULT_MAX_SEARCH_EVENTS = 100;

	/**
	 * This will be indicates search type is invalid
	 */
	public static final byte SEARCH_TYPE_INVALID = -1;

	/**
	 * This will be indicating a AZListing search
	 */
	public static final byte SEARCH_TYPE_AZ = 0;

	/**
	 * This will be indicating a special kind of search (e.g BoxOffice)
	 */
	public static final byte SEARCH_TYPE_EPG_INFO = 1;

	/**
	 * This will be indicating a Event Genre based search
	 */
	public static final byte SEARCH_TYPE_GENRE = 2;

	/**
	 * This will be indicating a Word search
	 */
	public static final byte SEARCH_TYPE_WORD = 3;

	/**
	 * This will be indicating a Wildcard search
	 */
	public static final byte SEARCH_TYPE_WILDCARD = 4;

	/**
	 * This will be indicating a Search matching for the starting characters of
	 * the first word.
	 */
	public static final byte SEARCH_TYPE_START_WORD = 5;

	/**
	 * This will be indicating Table type BAT
	 */
	public static final byte TABLE_TYPE_BAT = 0;

	/**
	 * This will be indicating Table type Favourites
	 */
	public static final byte TABLE_TYPE_FAVOURITES = 1;

	public static final boolean featureEnabled = true;

	/**
	 * Get an instance of the SearchFilter
	 * 
	 * @param search
	 * @param search
	 *            type like AZ search or Event Genre or special search
	 * @return SearchFilter Object
	 * @throws InvalidParameterException
	 *             when invalid search type is passed as parameter
	 */
	static public SearchFilter getSearchFilter(byte searchType)
			throws InvalidParameterException {

		switch (searchType) {
		case SEARCH_TYPE_AZ:
//[FEATURE_AZ_SEARCH_START]//
			if (featureEnabled) {
				return new SearchFilterImpl(searchType);
			} else
//[FEATURE_AZ_SEARCH_END]//
			{
				throw new FeatureNotSupportedException(
						FeatureNotSupportedException.FEATURE_AZ_SEARCH);
			}

		case SEARCH_TYPE_WORD:
		case SEARCH_TYPE_WILDCARD:
		case SEARCH_TYPE_START_WORD:
//[FEATURE_ADVANCE_SEARCH_START]//
			if (featureEnabled) {
				return new SearchFilterImpl(searchType);
			} else
//[FEATURE_ADVANCE_SEARCH_END]//
			{
				throw new FeatureNotSupportedException(
						FeatureNotSupportedException.FEATURE_ADVANCE_SEARCH);
			}
		default:
			return new SearchFilterImpl(searchType);
		}
	}

	/**
	 * This API will return the last search type which application has been
	 * performed
	 * 
	 * @return --- search type of the last search performed
	 */
	public abstract byte getSearchType();

	/**
	 * This API can be used to set the search type among AZListing, Event Genre
	 * based or Special kind of search(e.g BoxOffice) application wants.
	 * 
	 * @param searchType
	 * 
	 *            Application can use
	 *            com.nds.epg.si.event.ExtendedEventFilter.SEARCH_TYPE_AZ,
	 *            com.nds.epg.si.event.ExtendedEventFilter.SEARCH_TYPE_EPG_INFO
	 *            or
	 *            com.nds.epg.si.event.ExtendedEventFilter.SEARCH_TYPE_EVENT_GENRE
	 *            depending upon application's requirment to set proper value
	 *            for search type.
	 * 
	 *            public abstract void setSearchType(byte searchType);
	 */

	/**
	 * Gets the AZ event type that is being filtered if and only if it was an
	 * AZSearch other wise it return JNI.ERROR.
	 * 
	 * @return The event type corresponding to the AZ search
	 * @see com.nds.epg.si.event.DVBEvent#getAZEventType() AZEventType
	 */
	public abstract int getAZEventType();

	/**
	 * Gets the service category that is being filtered.
	 * 
	 * @return ServiceCategory Object
	 */
	public abstract ServiceCategory getServiceCategory();

	/**
	 * Gets the starting name of the events that is set in the filter while
	 * retrieving the list. For example, the search string "AB" can be set if
	 * the application needs to search for all the events starting with the
	 * alphabets "AB".
	 * 
	 * @return search string used for the search
	 */
	public abstract String getSearchString();

	/**
	 * Gets the epg info mask that is set in the filter.
	 * <p>
	 * One or more of the following mask values can be used to set the Box
	 * Office Mask : BOX_OFFICE_MOVIES (0x80), ENGLISH_MOVIES (0xC0),
	 * HINDI_MOVIES (0xA0), SPORTS_AND_EVENTS (0x10), or REGIONAL_MOVIES (0x88).
	 * </p>
	 * 
	 * @return an array of bytes containing the epg info mask.
	 */
	public abstract byte[] getEpgInfoMask();

	/**
	 * Sets the event type that needs to be filtered while retrieving the list
	 * 
	 * @param eventType
	 *            that needs to be filtered.
	 * @throws InvalidParameterException
	 *             when the search type is not AZ search type when the event
	 *             type is invalid
	 */
	public abstract void setAZEventType(int eventType)
			throws InvalidParameterException;

	/**
	 * Sets the search string that needs to be filtered while retrieving the
	 * list
	 * 
	 * @param searchString
	 *            that has to be filtered
	 * @throws InvalidParameterException
	 *             when the searchString is null or when the search type is AZ
	 *             search type
	 */
	public abstract void setSearchString(String searchString)
			throws InvalidParameterException;

	/**
	 * Sets the box office mask that needs to be filtered while retrieving the
	 * list. This is to be used only if the box office listed events are to be
	 * retrieved. <p> For example, one or more of the following mask values can
	 * be used to set the Box Office Mask : BOX_OFFICE_MOVIES (0x80),
	 * ENGLISH_MOVIES (0xC0), HINDI_MOVIES (0xA0), SPORTS_AND_EVENTS (0x10), or
	 * REGIONAL_MOVIES (0x88). </p>
	 * 
	 * @param epgInfoBytes
	 * @throws InvalidParameterException
	 *             when the epgInfoBytes is null or when the search Type is
	 *             SEARCH_TYPE_GENRE
	 */
	public abstract void setEpgInfoMask(byte[] epgInfoBytes)
			throws InvalidParameterException;

	/**
	 * Sets the table type to identrify the table used for filtering the events
	 * list
	 * 
	 * @param tableType
	 *            which can be either TABLE_TYPE_BAT or TABLE_TYPE_FAVOURITES.
	 * 
	 * @throws InvalidParameterException
	 *             when the tableType is invalid
	 */

	public abstract void setTableType(int tableType)
			throws InvalidParameterException;

	/**
	 * Sets the User Id if table type is set to Favourites
	 * 
	 * @param userId
	 * @throws InvalidParameterException
	 *             when the tableType is BAT
	 * 
	 */
	public abstract void setUserId(int userId) throws InvalidParameterException;

	/**
	 * Sets the field where to search, like name,genre,rating. This can be given
	 * as combinations also
	 * 
	 * @param searchField
	 * @throws InvalidParameterException
	 *             when the search field is invalid
	 * 
	 */

	public abstract void setSearchField(int searchField)
			throws InvalidParameterException;

	/**
	 * Get the field where to search, like name,genre,rating
	 * 
	 * @return the search field that was set to this filter
	 * 
	 */
	public abstract int getSearchField();

	/**
	 * Sets the type of sorting once the search results are ready. Results can
	 * be sort by name,genre etc
	 * 
	 * @param sortField
	 * @throws InvalidParameterException
	 *             when the sortfield is invalid
	 * 
	 */
	public abstract void setSortType(int sortField)
			throws InvalidParameterException;

	/**
	 * Get the field of sort set to this search filter, like name,genre,rating
	 * 
	 * @return the sort type that was set to this filter
	 * @throws InvalidParameterException
	 * 
	 * 
	 */
	public abstract int getSortType();

	/**
	 * Sets the event content to the search filter. search will be done based on
	 * the content
	 * 
	 * @param evtContent
	 * 
	 */
	public abstract void setEventContent(byte evtContent);

	/**
	 * Gets the event content that is set in this search filter object for which
	 * the events should be searched for
	 * 
	 *@return the event content set to this search filter
	 * 
	 */

	public abstract int getEventContent();

	/**
	 * Set the rating for which search need to be done
	 * 
	 * @param evtRating
	 * 
	 */

	public abstract void seteventRating(byte evtRating);

	/**
	 * Sets the parental rating on which events should be searched for
	 * 
	 * @return the parental rating set to this filter
	 * 
	 */

	public abstract int geteventRating();

	/**
	 * This method supports two functionalities.<br> Sets the search time at
	 * which events need to be searched using the mask
	 * {@link AdvanceSearchField#SEARCH_FIELD_EVENTS_AT_TIME}. <br> Sets the
	 * search date and time at which events need to be searched using the mask
	 * {@link AdvanceSearchField#SEARCH_FIELD_EVENT_AT_DATE}. <br> NOTE: BOTH
	 * THE MASKS ARE EXPLICIT AND CANNOT BE COMBINED WITH EACH OTHER. This will
	 * be supported in future. <br>
	 * 
	 * When the mask {@link AdvanceSearchField#SEARCH_FIELD_EVENTS_AT_TIME} is
	 * set, Start time need to be set by EPG. This method is used to search for
	 * events present in given start time on current day. Date will not be
	 * considered.<br>
	 * 
	 * When the mask {@link AdvanceSearchField#SEARCH_FIELD_EVENT_AT_DATE} is
	 * set, Start date and time need to be set by EPG. <br>This method is used
	 * to search for events present from given start date and time upto next 24
	 * Hrs. EPG should give UTC time corresponding to local time. For example in
	 * INDIA, if EPG wants to search for events which are available at 15th and
	 * time as 00:00, then EPG should set startDate as 14th date with the time
	 * as 18.30 in GMT. It will search events available on 15th.
	 * 
	 * @param searchTime
	 *            - Date & Time in UTC format at which events are broadcasted.
	 * @throws InvalidParameterException
	 *             - When invalid time or invalid date is given.
	 */

	public abstract void setSearchTime(int searchTime)
			throws InvalidParameterException;

	/**
	 * Method returns the running time set in Search Filter, at which the events
	 * being run are searched.
	 * 
	 * @param searchTime
	 *            - Time at which events are broadcasted.
	 */
	public abstract int getSearchTime();

	/**
	 * Sets the DVB Service filter.
	 * 
	 * @param filter
	 *            Service Filter to set.Check all the mask supported by
	 *            DVBServiceFilter at
	 *            {@link com.nds.epg.si.service.DVBServiceFilter}
	 * @throws InvalidServiceFilterException
	 *             if passed Service Filter is invalid
	 */
	public abstract void setServiceFilter(ServiceFilter filter)
			throws InvalidServiceFilterException;

	/**
	 * Gets the service filter that is being filtered.
	 * 
	 * @return DVB ServiceFilter Object
	 */
	public abstract ServiceFilter getServiceFilter();

}
