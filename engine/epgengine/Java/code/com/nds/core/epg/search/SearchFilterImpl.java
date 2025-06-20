/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  VMEngine                                             *
 *  Task/Module Name    :  com.nds.epg.si.event                                 *
 *  File Name           :  AZEventFilterImpl.java                               *
 *  Author              :  Raghu G                                              *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface for setting the filter criteria while      *
 *                      :  retrieving the A-Z Feature Listing                   *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *                                                                              *
 ****************************************************************************** */

package com.nds.core.epg.search;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.epg.si.service.DVBServiceCategoryImpl;
import com.nds.core.epg.si.service.DVBServiceFilterImpl;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.search.AdvanceSearchField;
import com.nds.epg.search.AdvanceSearchSortField;
import com.nds.epg.search.SearchException;
import com.nds.epg.search.SearchFilter;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.EventCategory;
import com.nds.epg.si.event.GenericEventCategory;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceCategory;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.user.UserManager;

/**
 * <code>ExtendedEventFilterImpl </code> implements the interface to the
 * application to set a filter criteria to retrieve the A-Z listing.
 *
 */
public class SearchFilterImpl extends SearchFilter {

	/**
	 * Event Category to be filtered in the search. The main event category and
	 * the sub event category are both included.
	 */
    private GenericEventCategory eventCategory;

	/**
	 * Service Category to be filtered in the search
	 */
	private DVBServiceCategoryImpl serviceCategory;

	/**
	 * DVB Service filter to be used during search
	 */
	private DVBServiceFilterImpl serviceFilter = null;

	/**
	 * String to be filtered
	 */
	private String searchString;

	/**
	 * EPG Information byte used in the filtering
	 */
	private byte[] epgInfoBytes;

	/**
	 * Time at which events being searched are broadcasted.
	 */
	private int searchTime;

	/**
	 * The number of events to be search at a single search query.
	 */
	private int windowNumberOfEvents;

	/**
	 *
	 */
	private int windowDuration;

	/**
	 *
	 */
	private int windowEventFilterMaskId;

	/**
	 *
	 */
	private int eventStartTime;

	/**
	 * Event type to search for : EVENT_TYPE_NORMAL, EVENT_TYPE_MAIN_COLLAPSED
	 * or EVENT_TYPE_COLLAPSED
	 */
	private int eventType;

	/**
	 * This field indicates which search among AZListing, Event Genre based or
	 * Special kind of search(e.g BoxOffice) application wants.
	 */
	private int searchType;

	/**
	 * This field indicates which table to be searched for service i.e. BAT or
	 * Favourite
	 */
	private int tableType;

	/**
	 * This field indicates the current active user ID
	 */
	private int userId;

	public static final boolean featureEnabled = true;

	/**field on what to search-SEARCH_FIELD_EVENT_NAME,SEARCH_FIELD_EVENT_SYNOPSIS,
	 * SEARCH_FIELD_EVENT_GENRE,SEARCH_FIELD_EVENT_CONTENT,SEARCH_FIELD_EVENT_RATING
	 */
	private int searchField;

	/**on what field to sort results- SORT_FIELD_INVALID, SORT_NONE,SORT_BY_EVENT_NAME,
	 * SORT_BY_EVENT_GENRE,SORT_BY_EVENT_SYNOPSIS,SORT_BY_EVENT_CONTENT,SORT_BY_EVENT_RATING
	 */
	private int sortField;

	private int searchEndTime;

	private byte eventRating;

	private byte eventContent;

	/**
	 * Constructor
	 */
	public SearchFilterImpl(final byte searchType) throws InvalidParameterException {
		if (searchType <= SEARCH_TYPE_INVALID
				|| searchType > SEARCH_TYPE_START_WORD) {
			throw new InvalidParameterException(
					SearchException.INVALID_SEARCH_TYPE,
					"Invalid search type has been passed");
		}

		this.searchType = searchType;
		this.tableType = SearchFilter.TABLE_TYPE_BAT;
		this.userId = UserManager.ALL_USER;
		eventType = JNI.ERROR;
		serviceCategory = null;
		eventCategory = null;
		searchString = null;
		epgInfoBytes = null;
		eventStartTime = EPGTime.getUTCCurrentTime();
		searchEndTime = 0;
		windowNumberOfEvents = SearchFilter.DEFAULT_MAX_SEARCH_EVENTS;
		windowDuration = DVBEventFilter.EVT_DEFAULT_DURATION;
		windowEventFilterMaskId = DVBEventFilter.EVT_FILTER_NONE_MASK;
		eventRating = 0;
		eventContent = 0;
		searchField = 0;
		sortField = AdvanceSearchSortField.SORT_NONE;
		searchTime = EPGTime.getUTCCurrentTime();
	}

	/**
	 * @see SearchFilter
	 */
	public byte getSearchType() {
		return (byte) searchType;
	}

	/**
	 * @see SearchFilter
	 * 
	 *      public void setSearchType(byte searchType) { this.searchType =
	 *      searchType; }
	 */

	/**
	 * Gets the event type that is being filtered.
	 */
	public int getAZEventType() {
		//[FEATURE_AZ_SEARCH_START]//
		if (featureEnabled) {
			return eventType;
		} else
		//[FEATURE_AZ_SEARCH_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_AZ_SEARCH);
		}
	}

	/**
	 * Gets the service category that is being filtered.
	 *
	 * @return ServiceCategory Object
	 */
	public ServiceCategory getServiceCategory() {
		return serviceCategory;
	}

	/**
	 * The string that is being searched
	 *
	 * @return search string
	 */
	public String getSearchString() {
		return searchString;
	}

	/**
	 * Gets the EPG Information byte.
	 *
	 * @return
	 */
	public byte[] getEpgInfoMask() {
		return epgInfoBytes;
	}

	/*
	 * public byte getEpgInfoMask() { return (byte) epgInfoBytes; }/*
	 * 
	 * /** Sets the event type that needs to be filtered while retrieving the
	 * list
	 * 
	 * @param eventType @throws InvalidParameterException
	 */
	public void setAZEventType(final int eventType) throws InvalidParameterException {
		//[FEATURE_AZ_SEARCH_START]//
		if (featureEnabled) {
			if (searchType != SEARCH_TYPE_AZ) {
				throw new InvalidParameterException(0,
						"Invalid parameter for the current search type ");
			}
			if ((eventType < DVBEvent.AZ_EVENT_TYPE_NORMAL)
					|| (eventType > DVBEvent.AZ_EVENT_TYPE_MAIN_COLLAPSED)) {
				throw new InvalidParameterException(0, "Invalid event Type");
			}
			this.eventType = eventType;
		} else
		//[FEATURE_AZ_SEARCH_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_AZ_SEARCH);
		}
	}

	/**
	 * Sets the search string that needs to be filtered while retrieving the
	 * list
	 *
	 * @param searchString
	 * @throws InvalidParameterException
	 */
	public void setSearchString(final String searchString)
			throws InvalidParameterException {

		if (searchString == null && searchType != SEARCH_TYPE_AZ) {
			throw new InvalidParameterException(0,
					"Invalid parameter for the current search type ");
		}
		this.searchString = searchString;
	}

	/**
	 * Sets the epg information bit that needs to be filtered while retrieving
	 * the list
	 *
	 * @param epgInfoBytes
	 * @throws InvalidParameterException
	 */
	public void setEpgInfoMask(final byte[] epgInfoBytes)
			throws InvalidParameterException {
		if (null == epgInfoBytes) {
			throw new InvalidParameterException(0,
					"Passed null byte array object");
		}
		if (searchType == SEARCH_TYPE_GENRE) {
			throw new InvalidParameterException(0,
					"Invalid parameter for the current search type");
		}
		this.epgInfoBytes = new byte[epgInfoBytes.length];
		for (int i = 0; i < this.epgInfoBytes.length; i++) {
			this.epgInfoBytes[i] = epgInfoBytes[i];
		}
	}

	/**
	 * Method returns the event search start time set in the filter.
	 *
	 * @return
	 */
	public int getEventFilterStartTime() {
		return eventStartTime;
	}

	/**
	 * Method sets the event search start time in the filter
	 *
	 * @param startTime
	 * @return
	 */
	public void setEventFilterStartTime(final int startTime)
			throws InvalidParameterException {
		if (searchType == SEARCH_TYPE_AZ) {
			throw new InvalidParameterException(0,
					"Invalid parameter for the current search type ");
		}
		this.eventStartTime = startTime;
	}

	/**
	 * Method returns the events duration which is set in the filter.
	 *
	 * @return
	 */
	public int getEventFilterDuration() {
		return windowDuration;
	}

	/**
	 * Method sets the filter to retrieve events whose duration is as given in
	 * the parameter
	 * <p>
	 * Note: This should not be used along with set max number of events. As
	 * duration & max events are mutual exclusive properties.
	 * </p>
	 *
	 * @param duration
	 * @return
	 */
	public void setEventFilterDuration(final int duration)
			throws InvalidParameterException {
		this.windowDuration = duration;
		this.windowEventFilterMaskId &= ~DVBEventFilter.EVT_DEFAULT_MAX_EVENTS;
		this.windowEventFilterMaskId |= DVBEventFilter.EVT_FILTER_DURATION_MASK;
	}

	/**
	 * Method returns the max events to retrieve, that is set in the filter.
	 *
	 * @return
	 */
	public int getEventFilterMaxEvent() {
		return windowNumberOfEvents;
	}

	/**
	 * Method sets the maximum number of events to retrieve
	 * <p>
	 * Note: This should not be used along with set duration. As duration & max
	 * events are mutual exclusive properties.
	 * </p>
	 *
	 * @param maxEventNumber
	 * @return
	 */
	public void setEventFilterMaxEvent(final int maxEventNumber)
			throws InvalidParameterException {
		this.windowNumberOfEvents = maxEventNumber;
		this.windowEventFilterMaskId &= ~DVBEventFilter.EVT_FILTER_DURATION_MASK;
		this.windowEventFilterMaskId |= DVBEventFilter.EVT_DEFAULT_MAX_EVENTS;
	}

	/**
	 * Gets the main and the sub event category that is being filtered.
	 *
	 * @return DVBEventCategory Object that contains an event category and a dvb
	 *         event category
	 */
	public EventCategory getEventFilterCategory() {
		return eventCategory;
	}

	/**
	 * Sets the event category that needs to be filtered while retrieving the
	 * list
	 *
	 * @param EventCategory
	 */
	public void setEventFilterCategory(final EventCategory evtCategory)
			throws InvalidParameterException {
		if (null == evtCategory) {
			throw new InvalidParameterException(0,
					"Passed null event category object");
		}
		this.eventCategory = (GenericEventCategory) evtCategory;
	}

	public int getTableType() {
		return tableType;
	}

	/**
	 * Sets the table type to identrify the table used for filtering the events
	 * list
	 *
	 * @param tableType
	 *            which can be either BAT ot Favourites
	 * @throws InvalidParameterException
	 *             when the tableType is invalid
	 *
	 */
	public void setTableType(final int tableType) throws InvalidParameterException {
		if (tableType < TABLE_TYPE_BAT || tableType > TABLE_TYPE_FAVOURITES) {
			throw new InvalidParameterException(0,
					"Invalid parameter for the current search type ");
		}
		this.tableType = tableType;
	}

	/**
	 * Sets the User Id if table type is set to Favourites
	 *
	 * @param userId
	 * @throws InvalidParameterException
	 *             when the tableType is BAT
	 *
	 */
	public void setUserId(final int userId) throws InvalidParameterException {
		if (this.getTableType() == TABLE_TYPE_BAT) {
			throw new InvalidParameterException(0,
					"Invalid parameter for the current search type ");
		}
		this.userId = userId;
	}

	public void setSearchEndTime(final int endTime) throws InvalidParameterException {
		//[FEATURE_ADVANCE_SEARCH_START]//
		if (featureEnabled) {
			this.searchEndTime = endTime;
		} else
		//[FEATURE_ADVANCE_SEARCH_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_ADVANCE_SEARCH);
		}
	}

	/**
	 * Method returns the event search end time set in the filter.
	 *
	 * @return searchEndTime
	 */
	public int getSearchEndTime() {
		//[FEATURE_ADVANCE_SEARCH_START]//
		if (featureEnabled) {
			return searchEndTime;
		} else
		//[FEATURE_ADVANCE_SEARCH_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_ADVANCE_SEARCH);
		}
	}

	/**
	 * Sets the field where to search, like name,genre,rating.
	 * This can be given as combinations also
	 * @param searchField
	 * @throws InvalidParameterException
	 *             when the search field is invalid
	 *
	 */
	public void setSearchField(final int searchField)
			throws InvalidParameterException {
		//[FEATURE_ADVANCE_SEARCH_START]//
		if (featureEnabled) {

			if (searchField < AdvanceSearchField.SEARCH_FIELD_EVENT_NAME
					|| searchField > AdvanceSearchField.SEARCH_FIELD_COMBO_MAX_VALUE) {
				throw new InvalidParameterException(0,
						"Invalid search field has been passed");
			}
			this.searchField = searchField;
		} else
		//[FEATURE_ADVANCE_SEARCH_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_ADVANCE_SEARCH);
		}

	}

	/**
	 * Get the field where to search, like name,genre,synopsis,content,rating
	 *
	 * @return the search field that was set to this filter
	 *
	 */

	public int getSearchField() {
		//[FEATURE_ADVANCE_SEARCH_START]//
		if (featureEnabled) {
			return searchField;
		} else
		//[FEATURE_ADVANCE_SEARCH_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_ADVANCE_SEARCH);
		}

	}

	/**
	 * Sets the type of sorting once the search results are ready.
	 * This can be sort by name,genre,synopsis,content,rating
	 *
	 * @param sortField
	 * @throws InvalidParameterException
	 *             when the sortfield is invalid
	 *
	 */

	public void setSortType(final int sortField) throws InvalidParameterException {
		//[FEATURE_ADVANCE_SEARCH_START]//
		if (featureEnabled) {
			if (sortField <= AdvanceSearchSortField.SORT_FIELD_INVALID
					|| sortField > AdvanceSearchSortField.SORT_BY_EVENT_TIME) {
				throw new InvalidParameterException(0,
						"Invalid sort field has been passed");
			}
			this.sortField = sortField;
		} else
		//[FEATURE_ADVANCE_SEARCH_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_ADVANCE_SEARCH);
		}
	}

	/**
	 * Get the field on what to sort, like name,genre,synopsis,content,rating
	 *
	 * @return the sort type that was set to this filter
	 *
	 */

	public int getSortType() {
		//[FEATURE_ADVANCE_SEARCH_START]//
		if (featureEnabled) {
			return sortField;
		} else
		//[FEATURE_ADVANCE_SEARCH_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_ADVANCE_SEARCH);
		}
	}

	/**
	 * Sets the event content to the search filter.
	 * search will be done based on the content
	 *
	 * @param evtContent
	 *
	 */

	public void setEventContent(final byte evtContent) {
		//[FEATURE_ADVANCE_SEARCH_START]//
		if (featureEnabled) {
			this.eventContent = evtContent;
		} else
		//[FEATURE_ADVANCE_SEARCH_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_ADVANCE_SEARCH);
		}
	}

	/**
	 * Gets the event content for which the events should be searched for
	 *
	 *@return the event content set to this search filter
	 *
	 */

	public int getEventContent() {
		//[FEATURE_ADVANCE_SEARCH_START]//
		if (featureEnabled) {
			return eventContent;
		} else
		//[FEATURE_ADVANCE_SEARCH_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_ADVANCE_SEARCH);
		}
	}

	/**
	 * Set the rating for which search need to be done
	 *
	 * @param evtRating
	 *
	 */

	public void seteventRating(final byte evtRating) {
		//[FEATURE_ADVANCE_SEARCH_START]//
		if (featureEnabled) {
			this.eventRating = evtRating;
		} else
		//[FEATURE_ADVANCE_SEARCH_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_ADVANCE_SEARCH);
		}
	}

	/**
	 * Sets the parental rating on which events should be searched for
	 *
	 * @return the parental rating set to this filter
	 *
	 */

	public int geteventRating() {
		//[FEATURE_ADVANCE_SEARCH_START]//
		if (featureEnabled) {
			return eventRating;
		} else
		//[FEATURE_ADVANCE_SEARCH_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_ADVANCE_SEARCH);
		}
	}

	/**
	 * Sets the search time at which events run being searched.
	 *
	 * @param searchTime - Time at which events are broadcasted.
	 * @throws  InvalidParameterException
	 *
	 */

	public void setSearchTime(final int searchTime) throws InvalidParameterException {
		//[FEATURE_ADVANCE_SEARCH_START]//
		if (featureEnabled) {
			if (searchTime <= 0) {
				throw new InvalidParameterException(0, "Invalid Time");
			}
			this.searchTime = searchTime;
		} else
		//[FEATURE_ADVANCE_SEARCH_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_ADVANCE_SEARCH);
		}
	}

	/**
	 * Method returns the running time set in Search Filter, at which the events being run are searched.
	 *
	 * @return searchTime - Search Time set in the Search Filter.
	 */
	public int getSearchTime() {
		//[FEATURE_ADVANCE_SEARCH_START]//
		if (featureEnabled) {
			return searchTime;
		} else
		//[FEATURE_ADVANCE_SEARCH_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_ADVANCE_SEARCH);
		}
	}

	/*
	 * Set the DVB service filter to filter out the search based on service
	 * filter
	 */
	public void setServiceFilter(final ServiceFilter filter)
			throws InvalidServiceFilterException {
		if (filter == null) {
			throw new InvalidServiceFilterException(0,
					"DVB filter object is NULL");
		}
		this.serviceFilter = new DVBServiceFilterImpl(filter);
	}

	/*
	 * Gets the DVB service filter that is being filtered.
	 */
	public ServiceFilter getServiceFilter() {
		return this.serviceFilter;
	}

    public void negateEventFilterCategory(final boolean negationRequired){
        throw new FeatureNotSupportedException();
    }

    public boolean isEventFilterCategoryNegated(){
        throw new FeatureNotSupportedException();
    }
}

