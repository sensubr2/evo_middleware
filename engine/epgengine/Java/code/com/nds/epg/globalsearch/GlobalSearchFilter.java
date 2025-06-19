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
 *  File Name           :  GlobalSearchFilter.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.epg.globalsearch;

import com.nds.core.epg.globalsearch.GlobalSearchFilterImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.GroupContent;

/**
 * <code>GlobalSearchFilter</code> provides an interface to the application to
 * set a filter criteria to search the events.<br>
 * <p>
 * <h5>Filter criteria can be:</h5>
 * <ol>
 * <li>Setting the Max number of results required from the search engines.</li>
 * <li>Sources from which results can be fetched.</li>
 * <li>Time out, if required explicitly by Application.</li>
 * <li>Advanced Search Criteria.</li>
 * <li>Search field.</li>
 * <li>Threshold results.</li>
 * </ol>
 * </p>
 *
 * <p>
 * <b>NOTE:</b> Using <code>GlobalSearchFilter</code> application can request
 * for the following: <br>
 * <ol>
 * <li>List of Search Results based on string and other criteria provided. <br>
 * </li>
 * <li>Filter the results based on the Source Type. <br>
 * </li>
 * <li>Filter results based on the search fields. <br>
 * </li>
 * <li>Set the timelimit for the SearchResults to be provided to Application. <br>
 * </li>
 * <li>Set the maximum number of results to be searched. <br>
 * </li>
 * </ol>
 * </p>
 *
 * <b>EXTENSIONS:</b> This interface has been extended to facilitate browsing
 * the remote planner content for home networking solutions. <br>
 * <p>
 * Application can now trigger a search for specific content on a server by
 * using a combination of the following filters.<br>
 * <h5>Filters can be:</h5>
 * <ol>
 * <li>DVR Filters - Combination of Booking Type & Event Status filter mask.
 * Content classification type can also be specified for PDL events.</li>
 * <li>Expiry Date.</li>
 * <li>Logical Channel Number.</li>
 * <li>Viewed Status.</li>
 * <li>Resident Status.</li>
 * </ol>
 * </p>
 *
 * <p>
 * <strong>Example: </strong>
 *
 * <pre>
 * Application uses <code>GlobalSearchProvider</code> for search & filtering purposes. <br>
 * To start a search on a remote server, the application needs to do the following,
 *
 * //Create a global search filter object
 * GlobalSearchFilter gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
 *
 * //Set the source as RECORDED.
 * gsFilter.setSource(SourceType.RECORDED);
 *
 * //Set the server UDN using ExtendedSearchParam
 * //Create an object of class ExtendedSearchParam & set the UDN-objectID string.
 * ExtendedSearchParam extendedSearchParam = ExtendedSearchParam.getExtendedSearchParam();
 * extendedSearchParam.setExtendedParam(PARAM_TYPE_SEARCH_LOCATION_URL, udn_objID_string);
 * gsFilter.setExtendedSearchParam(extendedSearchParam)
 *
 * <b>Here are some scenarios:</b>
 * If the application wants to filter for explicit & TBR (manual & recurring) events
 * that have been fully/partial recorded & viewed, it should do the following: <br>
 * //Create an array of DVRFilter objects for 3 booking types. (Please refer ContentFilterConstants.java for
 * filter constants.)
 * DVRFilter[] dvrFilterArray = new DVRFilter[3];
 *
 * //Set the booking type & event status.
 * dvrFilterArray[0] = DVRFilter.getDVRFilter();
 * dvrFilterArray[0].setBookingType(CONTENT_BOOKING_TYPE_FILTER_EXPLICIT)
 * dvrFilterArray[0].setEventStatus(EVENT_STATUS_RECORDED_MASK | EVENT_STATUS_PARTIAL_RECORDED_MASK)
 *
 * dvrFilterArray[1] = DVRFilter.getDVRFilter();
 * dvrFilterArray[1].setBookingType(CONTENT_BOOKING_TYPE_FILTER_SINGLE_TBR)
 * dvrFilterArray[1].setEventStatus(EVENT_STATUS_RECORDED_MASK | EVENT_STATUS_PARTIAL_RECORDED_MASK)
 *
 * dvrFilterArray[2] = DVRFilter.getDVRFilter();
 * dvrFilterArray[2].setBookingType(CONTENT_BOOKING_TYPE_FILTER_RECURRING_TBR)
 * dvrFilterArray[2].setEventStatus(EVENT_STATUS_RECORDED_MASK | EVENT_STATUS_PARTIAL_RECORDED_MASK)
 *
 * //Set the DVRFilters to the global search filter instance.
 * gsFilter.setDVRFilters(dvrFilterArray);
 * //Set the viewed status to TRUE.
 * gsFilter.setContentViewedFilterStatus(SearchFilter.ENABLE);
 *
 * <b>NOTE:</b> The number of DVRFilter array elements depends on the number of booking types
 * being filtered. <b>The booking type must be specified for each element.</b>
 * <br>If the application wants to filter for ALL EPG recorded, partially recorded & downloaded
 * events which are resident & not subject to deletion during conflicts
 * (i.e.KEEP property is enabled), it should do the following: <br>
 * //Create a DVRFilter object
 * DVRFilter[] dvrFilter = new DVRFilter[2];
 * dvrFilter[0] = DVRFilter.getDVRFilter();
 * dvrFilter[0].setBookingType(CONTENT_BOOKING_TYPE_FILTER_EXPLICIT)
 * dvrFilter[0].setEventStatus(EVENT_STATUS_RECORDED_MASK |
 *                             EVENT_STATUS_PARTIAL_RECORDED_MASK)
 *
 * dvrFilter[1] = DVRFilter.getDVRFilter();
 * dvrFilter[1].setBookingType(CONTENT_BOOKING_TYPE_FILTER_DOWNLOAD)
 * dvrFilter[1].setEventStatus(EVENT_STATUS_DOWNLOADED_MASK)
 *
 * //Set the DVRFilters to the global search filter instance.
 * gsFilter.setDVRFilters(dvrFilter);
 * //Set the keep Content Filter to TRUE.
 * gsFilter.setContentResidentStatus(SearchFilter.ENABLE);
 *
 * <br>If the application wants to filter for all downloaded PDL events that are trailers,<br>
 * //Create a DVRFilter
 * DVRFilter[] dvrFilter = new DVRFilter[1];
 * dvrFilter[0] = DVRFilter.getDVRFilter();
 * dvrFilter[0].setBookingType(CONTENT_BOOKING_TYPE_FILTER_DOWNLOAD)
 * dvrFilter[0].setEventStatus(EVENT_STATUS_DOWNLOADED_MASK)
 * //Set the content classification type.
 * dvrFilter[0].setClassificationType(CONTENT_CLASSIFICATION_FILTER_MASK_TRAILER)
 *
 * //Set the DVRFilters to the global search filter instance.
 * gsFilter.setDVRFilters(dvrFilter);
 * </pre>
 *
 * The application has the flexibility to choose a combination of booking type &
 * event status.<br>
 * </p>
 */
public abstract class GlobalSearchFilter implements SearchFilter {

	/**
	 * Constant to indicate the default maximum number of events that will be
	 * retrieved.
	 *
	 * <p>
	 * This is the default number of events which will be retrieved. If
	 * application want to have more results, in that case they can override it
	 * by calling {@link #setMaxResults(int)}.
	 * </p>
	 */
	public static final int DEFAULT_MAX_GLOBAL_SEARCH_RESULTS = 0x7FFFFFF;

	/**
	 * Constant for specify Carosel mode (circular navigation) ON.
	 * <p>
	 * If application wants to get the search result in carousel mode it can set
	 * circular mode by calling {@link #setCircularMode(int)}. If this parameter
	 * is not specified by application, carousel mode off behaviour is expected.
	 * </p>
	 */
	public static final int CIRCULAR_MODE_ON = 1;

	/**
	 * Constant for specify Carosel mode (circular navigation) OFF.
	 * <p>
	 * If application don't want to get the search result in carousel mode it
	 * can disable circular mode by calling {@link #setCircularMode(int)}. If
	 * this parameter is not specified by application, carousel mode off
	 * behaviour is expected.
	 * </p>
	 */
	public static final int CIRCULAR_MODE_OFF = 2;

	/**
	 * Constant for full string search. If application wants to search for a
	 * full string, this type should be set while calling
	 * {@link #setString(String,int)}.
	 */
	public static final int SEARCH_FULL_STRING = 1;

	/**
	 * Constant for start string search. If application wants to search for a
	 * partial string, this type should be set while calling
	 * {@link #setString(String,int)}. This is for achieving the jump
	 * functionality and this type should not be used for regular search.
	 */
	public static final int SEARCH_START_STRING = 2;

	/**
	 * Constant for end string search. If application wants to search for a
	 * string ending with, this type should be set while calling
	 * {@link #setString(String,int)}. <b>NOTE:</b> This is for future use.
	 * Currently not supported.
	 */
	public static final int SEARCH_END_STRING = 3;

	/**
	 * Constant to filter out content based on the Logical Channel Number. This
	 * is used as input in {@link #setChannelNumber(int, int)}
	 *
	 */
	public static final int LOGICAL = 0;

	/**
	 * Constant to search in forward direction.
	 *
	 * <p>
	 * The application can use this constant to search in forward direction and
	 * get list from  "first" asset starting with next alphabet in the content list
	 * </p>
	 * <pre>
	 * <b> Example:</b>
	 * If assets presents in server are A1,A2,C1,C2,D1,D2,E1,E2. And highlight is on A1 and
	 * pressing >> key on search result list will jump to first asset starting with next alphabet(C)
	 * in the content list .Result list will be C1,C2,D1,D2,...and C1 will be highlighted.
	 *
	 * </pre>
	 */
	public static final int DIRECTION_FORWARD_FIRST = 1;

	/**
	 * The application can use this constant to search in forward direction and get list from
	 * "last" asset starting with next alphabet in the content list <b>NOTE:</b> Currently
	 * this not supported in Headend, can be used if Headend supports.
	 *
	 * <pre>
	 * <b> Example:</b>
	 * If assets presents in server are A1,A2,C1,C2,D1,D2,E1,E2. And highlight is on A1 and
	 * pressing >> key on result list will jump to "last" asset starting with next aplhabet (C)
	 * the content list .Result list will be C2,D1,D2,...and C2 will be highlighted.
	 *
	 * </pre>
	 */
	public static final int DIRECTION_FORWARD_LAST = 2;

	/**
	 * The application can use this constant to search in backward direction and
	 * get list from "first” asset starting with the previous char <b>NOTE:</b> Currently
	 * this not supported in Headend, can be used if Headend supports.
	 *
	 * <pre>
	 * <b> Example:</b>
	 * If assets presents in server are A1,A2,C1,C2,D1,D2,E1,E2. And highlight is on A1 and
	 * pressing << key on result list will jump to "first" asset starting with prev aplhabet (E)
	 * the content list .Result list will be E1,E2,A1,A2,C1,C2...and E1 will be highlighted.
	 *
	 * </pre>
	 */
	public static final int DIRECTION_BACKWARD_FIRST = 3;

	/**
	 * The application can use this constant to search in backward direction and
	 * get list from "last” asset starting with the previous char. <b>NOTE:</b> if
	 * application does not set any constant, by default it will be
	 * {@link#DIRECTION_FORWARD_FIRST}
	 *
	 * <pre>
	 * <b> Example:</b>
	 * If assets presents in server are A1,A2,C1,C2,D1,D2,E1,E2. And highlight is on D1 and
	 * pressing << key on result list will jump to "last" asset starting with prev aplhabet (C)
	 * the content list. Result list will be C2,C1,D1,D2,E1,E2,A1,A2 and C2 will be highlighted.
	 *
	 * </pre>
	 */
	public static final int DIRECTION_BACKWARD_LAST = 4;

	/**
	 * Constant to indicate the selection of the property group with Minimal
	 * fields for Grid request as per the given project configuration. <br>
	 *
	 * Note: The Selection of the PSET value to set with server will be based on
	 * the project configuration.
	 */
	public static final int PROPERTY_GROUP_GRID_MINIMAL = 1;

	/**
	 * Constant for Thumbnail Url Type POSTER.
	 * <p>
	 * If application sets the thumbnailUrlType with this constant, by calling {@link #setThumbNailUrlType(int)},
	 * the search result will be containing a url with POSTER type for thumbnail.
	 * If the parameter thumbnailUrlType is not set by application, 'GCPL_THUMBNAIL_URL_TYPE' specified in the gsa_cmdc_plugin.cfg,
	 * will be picked and the corresponding url will be provided in the search results.
	 * </p>
	 */

	public static final int THUMBNAIL_URL_TYPE_POSTER = 1;

	/**
	 * Constant for Thumbnail Url Type TRAILER.
	 * <p>
	 * If application sets the thumbnailUrlType with this constant, by calling {@link #setThumbNailUrlType(int)},
	 * the search result will be containing a url with TRAILER type for thumbnail.
	 * If the parameter thumbnailUrlType is not set by application, 'GCPL_THUMBNAIL_URL_TYPE' specified in the gsa_cmdc_plugin.cfg,
	 * will be picked and the corresponding url will be provided in the search results.
	 * </p>
	 */

	public static final int THUMBNAIL_URL_TYPE_TRAILER = 2;

	/**
	 * Constant for Thumbnail Url Type BOX COVER.
	 * <p>
	 * If application sets the thumbnailUrlType with this constant, by calling {@link #setThumbNailUrlType(int)},
	 * the search result will be containing a url with BOX COVER type for thumbnail.
	 * If the parameter thumbnailUrlType is not set by application, 'GCPL_THUMBNAIL_URL_TYPE' specified in the gsa_cmdc_plugin.cfg,
	 * will be picked and the corresponding url will be provided in the search results.
	 * </p>
	 */

	public static final int THUMBNAIL_URL_TYPE_BOX_COVER = 3;

	/**
	 * Constant for Thumbnail Url Type THUMBNAIL.
	 * <p>
	 * If application sets the thumbnailUrlType with this constant, by calling {@link #setThumbNailUrlType(int)},
	 * the search result will be containing a url with THUMBNAIL type for thumbnail.
	 * If the parameter thumbnailUrlType is not set by application, 'GCPL_THUMBNAIL_URL_TYPE' specified in the gsa_cmdc_plugin.cfg,
	 * will be picked and the corresponding url will be provided in the search results.
	 * </p>
	 */

	public static final int THUMBNAIL_URL_TYPE_THUMBNAIL = 4;

	/**
	 * Constant for Thumbnail Url Type BARKER CHANNEL.
	 * <p>
	 * If application sets the thumbnailUrlType with this constant, by calling {@link #setThumbNailUrlType(int)},
	 * the search result will be containing a url with BARKER CHANNEL type for thumbnail.
	 * If the parameter thumbnailUrlType is not set by application, 'GCPL_THUMBNAIL_URL_TYPE' specified in the gsa_cmdc_plugin.cfg,
	 * will be picked and the corresponding url will be provided in the search results.
	 * </p>
	 */

	public static final int THUMBNAIL_URL_TYPE_BARKER_CHANNEL = 5;

	/*
	 * protected constructor
	 */
	protected GlobalSearchFilter() {
		/* Default constructor */
	}

	/**
	 * Method to get the <code>GlobalSearchFilter</code> object with default
	 * values.
	 *
	 * @return <code>GlobalSearchFilter</code> object.
	 *
	 */
	public static GlobalSearchFilter getGlobalSearchFilter() {
		return new GlobalSearchFilterImpl();
	}

	/**
	 * Create a new Global Search Filter object which is an exact clone of this
	 * in data.
	 *
	 * @return <code>GlobalSearchFilter</code> cloned object.
	 */
	public abstract GlobalSearchFilter clone();

	/**
	 * Method to set the threshold limit of the search query
	 *
	 * <p>
	 * On reaching the threshold value every time, application will be notified
	 * with status as {@link SearchStatus#IN_PROGRESS}. Default value of
	 * threshold will be set to 0 and hence application will get only
	 * {@link SearchStatus#COMPLETED} notification.
	 * </p>
	 *
	 * @param thresholdLimit
	 *            Number of elements as the threshold value for the search
	 *
	 * @throws IllegalArgumentException
	 *             If the input size is less than 0.
	 */
	public abstract void setThreshold(int thresholdLimit)
			throws IllegalArgumentException;

	/**
	 * Method to set the search string that needs to be searched. Setting this
	 * string will search in all the fields by default.
	 *
	 * <p>
	 * <b>NOTE:</b> Search Engines will search the database for the string
	 * matches in the following fields: <br>
	 * 1. Title. <br>
	 * 2. Keywords <br>
	 * 3. Credits. <br>
	 * 4. Synopsis. <br>
	 * by default if not set by {@link #setSearchField(int)} <br>
	 * </br> Application can initiate the search without search string also, in
	 * that case at least one of the criteria shall be provided.
	 * </p>
	 *
	 * @param searchString
	 *            String that has to be searched for.
	 *
	 * @throws IllegalArgumentException
	 *             If the input string passed is NULL.
	 */
	public abstract void setSearchString(String searchString)
			throws IllegalArgumentException;

	/**
	 * Sets the content type of the events to be filtered.
	 *
	 * @param contentType
	 *            can be {@link ContentType#ALL},<br> {@link ContentType#AUDIO_ONLY}
	 *            ,<br> {@link ContentType#VIDEO_ONLY}<br>
	 *
	 * @throws IllegalArgumentException
	 *             If value other than {@link ContentType#ALL},<br>
	 *             {@link ContentType#AUDIO_ONLY},<br>
	 *             {@link ContentType#VIDEO_ONLY}<br>
	 *             is passed.
	 */
	public abstract void setContentType(int contentType)
			throws IllegalArgumentException;

	/**
	 * Method to set the final result element property group. <br>
	 * Ex: For content list Query this filter will be applicable for 'content'
	 * fields to be requested for the given group.
	 *
	 * <p>
	 * The default value is all basic properties. This method can be used ONLY
	 * if the default property group needs to be overridden
	 * </p>
	 *
	 * @param propertyGroup
	 *            property group value. possible values are
	 *            {@link #PROPERTY_GROUP_MINIMAL}
	 *
	 * @throws IllegalArgumentException
	 *             If the given argument is not correct.
	 */
	public abstract void setPropertyGroup(int propertyGroup)
			throws IllegalArgumentException;

	/**
	 * Method to get the final result element property group. <br>
	 *
	 * @return propertyGroup property group value set in the filter. possible
	 *         values are {@link #PROPERTY_GROUP_MINIMAL}
	 *
	 */
	public abstract int getPropertyGroup();

	/**
	 * Method to indicate whether application is interested in the collapsed
	 * result set, or the expanded result set.
	 *
	 * <p>
	 * <B>NOTE:</B> This method is required when application need to inform the
	 * result aggregator whether application is interested in grouped result set
	 * if available or concrete result list without grouped results. <br>
	 * <strong>For Example:</strong><br>
	 *
	 * <pre>
	 * // If application can handle the grouped results then
	 * gsFilter.collapseResults(true);
	 * </pre>
	 *
	 * By default collapsing is disabled.
	 *
	 * </p>
	 *
	 * @param enable
	 *            true - If application is interested in collapsed result set <br>
	 *            false - If application is not interested in collapsed result
	 *            set, even though the results may be collapsed
	 */
	public abstract void collapseResults(boolean enable);

	/**
	 * Method to set the content group locator for which the contents can be filtered
	 * for.
	 * <p>
	 * <B>NOTE:</B> groupLocator can be fetched from {@link GroupContent#getLocator()}.
	 * </p>
	 *
	 * @param groupLocator
	 *            Group Content Locator for which content shall be filtered.
	 *
	 * @throws IllegalArgumentException
	 *             If passed value is NULL
	 * @throws InvalidLocatorException
	 *             If passed value is not a content locator.
	 */
	public abstract void setGroupContentLocator(Locator groupLocator)
			throws IllegalArgumentException, InvalidLocatorException;

	/**
	 * Method to set the offer id for which the contents can be filtered for.
	 *
	 * @param offerId
	 *            offer Id for which content shall be filtered.
	 *
	 * @throws IllegalArgumentException
	 *             If passed value is less than or equal to 0
	 */
	public abstract void setOfferId(long offerId)
			throws IllegalArgumentException;

	/**
	 * Method to set the skip count that content need to be filtered while
	 * retrieving the list. Application can specify positive or negative value
	 * for skip count. If application specifies a positive count, from the
	 * iterated list those many items will be skipped in Forward direction. If
	 * application specifies a negative count, from the iterated list those many
	 * items will be added in Reverse direction.
	 * <p>
	 * Example: See {@link GlobalSearchFilter#setString}
	 * </p>
	 *
	 * @param count
	 *            A Positive or Negative value.
	 */
	public abstract void setSkipCount(int count);

	/**
	 * Method to set the circular mode. circular mode is used to enable /
	 * desable circular list retrival. If this parameter is not specified by
	 * application, carousel mode off behaviour is expected.
	 *
	 * Example:If application want to see the search results in circular manner,
	 * GlobalSearchFilter gsFilter = new GlobalSearchFilterImpl();
	 * gsFilter.setCircularMode(GlobalSearchFilter.CIRCULAR_MODE_ON);
	 *
	 * @param mode
	 *            . {@link GlobalSearchFilter#CIRCULAR_MODE_ON} or
	 *            {@link GlobalSearchFilter#CIRCULAR_MODE_OFF}
	 *
	 * @throws IllegalArgumentException
	 *             If passed value is other than above mentioned.
	 */
	public abstract void setCircularMode(int mode)
			throws IllegalArgumentException;

	/**
	 * Method to set the search string that content need to be filtered while
	 * retrieving the list.
	 *
	 * Example: If JEPG requires results starts from chareter 'b' and requires
	 * two previous items as well in retreived list then JEPG has to set below
	 * filter property.
	 *
	 * <pre>
	 *      GlobalSearchFilter gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
	 *  	GlobalSearchManager  gsSearchMgr = GlobalSearchManager.getInstance();
	 *  	SortCriteria sortCriteria = new SortCriteria();
	 *  	GlobalSearchProvider gsProvider = null;
	 *
	 *      sortCriteria.setOrder(sortCriteria.SORT_ORDER_DESCENDING);
	 *      sortCriteria.setType(sortCriteria.SORT_TYPE_START_TIME);
	 *      gsFilter.setString("b",GlobalSearchFilter.SEARCH_START_STRING);
	 *      gsFilter.setSkipCount(-2);
	 *      gsFilter.setCircularMode(GlobalSearchFilter.CIRCULAR_MODE_OFF);
	 *      gsProvider = gsSearchMgr.getGlobalSearchProvider(gsFilter, sortCriteria, gsListener);
	 *      try {
	 *      gsProvider.startSearch(); }
	 *
	 * </pre>
	 *
	 * If JEPG requires results for a full string search say 'Event1' then JEPG
	 * has to set below filter property. {@link
	 * GlobalSearchFilter#setString("Event1",GlobalSearchFilter.
	 * SEARCH_FULL_STRING)}
	 *
	 * @param string
	 *            Search string.
	 * @param type
	 *            {@link GlobalSearchFilter#SEARCH_FULL_STRING} or
	 *            {@link GlobalSearchFilter#SEARCH_START_STRING}
	 *
	 * @throws NullPointerException
	 *             If passed input is null string.
	 * @throws IllegalArgumentException
	 *             if type is invalid.
	 */
	public abstract void setString(String string, int type);

	/**
	 * Method to enable or disable entitlement based filtering i.e. if
	 * application is interested in listing the purchased assets, which user is
	 * entitled, then this method should be called with entitlement as
	 * {@link SearchFilter#ENABLE}.
	 *
	 * <p>
	 * When entitlement filtering is enabled, the purchased assets and free
	 * assets are listed.
	 * </p>
	 *
	 * @param entitlement
	 *            integer to indicate whether to {@link SearchFilter#ENABLE}/{@link SearchFilter#DISABLE}/
	 *            {@link SearchFilter#IGNORE} entitlement based filtering.
	 *
	 * @throws IllegalArgumentException
	 *             If input passed is other than the values specified above.
	 */
	public abstract void setEntitlement(int entitlement)
			throws IllegalArgumentException;

	/**
	 * Method to set the expiry date for which the content can be filtered.
	 *
	 * <p>
	 * <b>For Example:</b> the application can filter for content which will
	 * expire by a certain date say June 1, 2012. In that case, set the expiry
	 * date filter to the number of seconds since Jan 1, 1970 i.e. (yrs * days*
	 * hours * minutes * seconds)= (15482 * 365 * 24 *60 * 60 ) = 1337644800
	 * seconds.
	 * </p>
	 *
	 * @param expiryDate
	 *            Expiry Date in UTC format for which content shall be filtered.
	 *            It's the standard ANSI time in seconds (from Jan 1970)
	 *
	 * @throws IllegalArgumentException
	 *             If expiryDate value is less than 0.
	 */
	public abstract void setExpiryDate(long expiryDate)
			throws IllegalArgumentException;

	/**
	 * Method to set the Channel Number for which the contents can be filtered.
	 *
	 * @param channelType
	 *            Type of the channel. Currently only {@link #LOGICAL} is supported. It
	 *            can be extended to support PSEUDO as well.
	 * @param channelNumber
	 *            channel number for which content shall be filtered.
	 *
	 * @throws IllegalArgumentException
	 *             If the channelNumber value is less than 0 or if channelType is not {@link #LOGICAL}.
	 */
	public abstract void setChannelNumber(int channelType, int channelNumber)
			throws IllegalArgumentException;

	/**
	 * Method to filter out content based on whether it is resident or
	 * non-resident.
	 *
	 * @param contentResidentFilter
	 * <br>
	 *            {@link SearchFilter#ENABLE} - If application wants to filter for resident
	 *            content (which is stored permanently on the disk).<br>
	 *            {@link SearchFilter#DISABLE} - If application wants to filter for non
	 *            resident content (which is not guarded from deletion).<br>
	 *            {@link SearchFilter#IGNORE} - If the application does not want to use this
	 *            filter.
	 *
	 *            <p>
	 *            By default {@link SearchFilter#IGNORE} will be set if the application does
	 *            not want to use this filter.
	 *            </p>
	 *
	 * @throws IllegalArgumentException
	 *             If contentResidentFilter is not any of the above mentioned
	 *             values.
	 */
	public abstract void setContentResidentStatus(int contentResidentFilter)
			throws IllegalArgumentException;

	/**
	 * Method to filter out content depending on whether it has been viewed or
	 * not.
	 *
	 * @param contentViewedFilter
	 * <br>
	 *            {@link SearchFilter#ENABLE} - If application wants to filter for viewed
	 *            content.<br>
	 *            {@link SearchFilter#DISABLE} - If application wants to filter for unviewed
	 *            content.<br>
	 *            {@link SearchFilter#IGNORE} - If the application does not not want to use
	 *            this filter.
	 *
	 *            <p>
	 *            By default {@link SearchFilter#IGNORE} will be set if the application does
	 *            not want to use this filter.
	 *            </p>
	 *
	 * @throws IllegalArgumentException
	 *             If contentViewedFilter is not any of the above mentioned
	 *             values.
	 */
	public abstract void setContentViewedStatus(int contentViewedFilter)
			throws IllegalArgumentException;

	/**
	 * Method to set the Result Window Size. Result Window size is the number of
	 * results that shall be cached in the Client on each request to Server.
	 * Result Window size is different than PageSize which is set by Application
	 * while retrieving the result list. Page Size determines the number of
	 * results to be displayed in a Page to the User whereas <i>Result Window
	 * Size</i> is the number of results that the GSA plugin will query from the
	 * Server on each request of Application irrespective of Page Size.
	 * <B>NOTE:</B> Result Window Size must always be more than Page Size,
	 * preferably two or three times greater than Page Size
	 *
	 * <p>
	 * <br>
	 * <B> Example: </B> If Application sets the <i>Result Window size</i> to be
	 * 6 and page Size is 3 with 15 total available results, then when
	 * Application requests for the First page, GSA plugin will request the
	 * server to give result list of size <i> Result Window Size </i>
	 * irrespective of page size set by Application. So on first request, 6
	 * results would be fetched form Server and cached in the Client but GSA
	 * will return only 3 results(page size) to App as requested. When
	 * Application requests for the next page, GSA does not need to fire the
	 * query again to the Server as already six results were cached in the last
	 * query itself. By this, we are reducing the overhead of the querying the
	 * results each time from the server.
	 * </p>
	 *
	 * @param windowSize
	 *            Number of results to be stored in Client on one request to
	 *            Server.
	 *
	 * @throws IllegalArgumentException
	 *             - If windowSize is less than or equal to 0.
	 */
	public abstract void setResultWindowSize(int windowSize);

	/**
	 * Method to get the threshold of the search query
	 *
	 * <p>
	 * <B>NOTE:</B> If not set by application by {@link #setThreshold(int)},
	 * then default value of 0 will be returned.
	 * </p>
	 *
	 * @return thresholdLimit
	 */
	public abstract int getThreshold();

	/**
	 * Method to get the search string that is set in the filter.
	 *
	 * <p>
	 * <B>NOTE:</B> If not set by application by
	 * {@link #setSearchString(String)}, then default value of null will be
	 * returned.
	 * </p>
	 *
	 * @return searchString string to be searched.
	 */
	public abstract String getSearchString();

	/**
	 * Get the content type that is set with the filter.
	 *
	 * <p>
	 * <B>NOTE:</B> If not set by application by {@link #setContentType(int)},
	 * then default value of {@link ContentType#ALL} will be returned.
	 * </p>
	 *
	 * @return {@link ContentType}
	 */
	public abstract int getContentType();

	/**
	 * Method to get whether collapsing of results is enabled or not.
	 *
	 * @return collapseEnabled
	 */
	public abstract boolean isCollapseEnabled();

	/**
	 * Method to get the content group locator, which was set in the filter
	 * previously {@link #setGroupContentLocator(Locator)}.
	 *
	 * @return contentGroupId set with filter
	 */
	public abstract Locator getGroupContentLocator();

	/**
	 * Method to get the offer id, which was set in the filter previously
	 * {@link #setOfferId(long)}.
	 *
	 * @return offerId set with filter
	 */
	public abstract long getOfferId();

	/**
	 * Method to get the Skip count which gives information about skip count and
	 * direction. Positive count indicates, from the iterated list those many
	 * items will be skipped in Forward direction. Negative count indicates,
	 * from the iterated list those many items will be added in Reverse
	 * direction.
	 *
	 * @return skip count. Positive or Negative value.
	 *
	 */
	public abstract int getSkipCount();

	/**
	 * Method to get the circular mode. circular mode is used to enable /
	 * desable circular list retrival.
	 *
	 * @return mode. {@link GlobalSearchFilter#CIRCULAR_MODE_ON} or
	 *         {@link GlobalSearchFilter#CIRCULAR_MODE_OFF}
	 *
	 */
	public abstract int getCircularMode();

	/**
	 * Method to set the classification key for dynamic classifications
	 *
	 * @param key
	 * <br>
	 *            {@link #String} - If application wants dynamic classification
	 *            <br>
	 */
	public abstract void setFilterClassificationKeys(String[] keys);

	/**
	 * Method to get the search string that content need to be filtered while
	 * retrieving the list.
	 *
	 * @param type
	 *            {@link GlobalSearchFilter#SEARCH_FULL_STRING} or
	 *            {@link GlobalSearchFilter#SEARCH_START_STRING}
	 *
	 * @return start string.
	 */
	public abstract String getString(int type) throws IllegalArgumentException;

	/**
	 * Method to get whether the entitlement based filtering was enabled or
	 * disabled or ignored based on the previous call to
	 * {@link #setEntitlement(int)}.
	 *
	 * <p>
	 * <b>NOTE:</b> If not set any value previously by application this method
	 * will return {@link SearchFilter#IGNORE}.
	 * </p>
	 *
	 * @return entitlement, whether {@link SearchFilter#ENABLE}/{@link SearchFilter#DISABLE}/
	 *         {@link SearchFilter#IGNORE}.
	 */
	public abstract int getEntitlement();

	/**
	 * Method to get the expiry date that was previously set with the filter,
	 * {@link #setExpiryDate(long)}
	 *
	 * @return expiryDate that was set by the application.
	 */
	public abstract long getExpiryDate();

	/**
	 * Method to get the Channel Number that was set with the filter,
	 * {@link #setChannelNumber(int, int)}
	 *
	 * @param channelType
	 *            Currently supports only {@link #LOGICAL}. Can be extended to
	 *            support pseudo channel as well.
	 *
	 * @throws IllegalArgumentException
	 *             if the channelType is not {@link #LOGICAL}
	 *
	 * @return channelNumber that was set by the application.
	 */
	public abstract int getChannelNumber(int channelType)
			throws IllegalArgumentException;

	/**
	 * Method to get the disk store type that was previously set with the
	 * filter, {@link #setContentResidentStatus(int)}.<br>
	 *
	 * <p>
	 * If not set by the application a default value of {@link #IGNORE} will be
	 * returned.
	 * </p>
	 *
	 * @return contentResidentFilter that was set by the application.
	 */
	public abstract int getContentResidentStatus();

	/**
	 * Method to get the viewed content filter that was previously set with the
	 * filter, {@link #setContentViewedStatus(int)}.<br>
	 *
	 * <p>
	 * If not set by the application, a default value of {@link #IGNORE} will be
	 * returned.
	 * </p>
	 *
	 * @return contentViewedFilter that was set by the application.
	 */
	public abstract int getContentViewedStatus();

	/**
	 * Method to set the search direction. Search direction specifies that
	 * search in forward or backward direction. If parameter is not specified by
	 * the application, forward search will be expected.
	 *
	 * <pre>
	 * <B> Example Scenario:</B> Illustrating Sequence of assets which
	 * gets on performing backward and forward search. If assets presents in
	 * server are A1,A2,C1,C2,D1,D2,E1,E2. On Initial search server gives
	 * results in following sequence A1 A2 C1 C2 D1 D2 E1 E2 and EPG displays in
	 * below manner A1 A2 C1 C2 D1 D2 E1 E2 and Highlight on A1.
	 *
	 * On pressing >> key (Jumps to asset starting with next char),
	 * Press >> C1 C2 D1 D2 E1 E2 A1 A2.
	 * Press >> D1 D2 E1 E2 A1 A2 C1 C2.
	 *
	 * On pressing << key (Jumps to asset starting with prev char),
	 * Press << C1 C2 D1 D2 E1 E2 A1 A2.
	 * Press << A1 A2 C1 C2 D1 D2 E1 E2.
	 *
	 * To search(on << key press) in backward direction Application has to set
	 * BACKWARD direction
	 * </pre>
	 *
	 * <pre>
	 * <B>For Example:</B> To set direction to search backward,
	 * application needs to do following to set filter
	 *
	 * GlobalSearchFilter gsFilter = new GlobalSearchFilterImpl();
	 * gsFilter.setSearchDirection(GlobalSearchFilter#DIRECTION_BACKWARD);
	 * </pre>
	 *
	 * <p>
	 * <b>NOTE:</b> If EPG created session with direction FORWARD, later if EPG
	 * wants search results in backward direction then EPG needs to destroy
	 * current session and should create new session with direction forward. No
	 * change in result retrieval part.
	 * </p>
	 *
	 * @param direction
	 *          {@link GlobalSearchFilter#DIRECTION_FORWARD_FIRST} or
	 * 			{@link GlobalSearchFilter#DIRECTION_FORWARD_LAST} or
	 * 			{@link GlobalSearchFilter#DIRECTION_BACKWARD_FIRST} or
	 *          {@link GlobalSearchFilter#DIRECTION_BACKWARD_LAST}
	 *
	 * @throws IllegalArgumentException
	 *             If passed value is other than above mentioned.
	 */
	public abstract void setSearchDirection(int direction)
			throws IllegalArgumentException;

	/**
	 * Method to enable or disable <b>purchasableProperty</b> property based
	 * filtering i.e. if application is interested in listing only the
	 * purchasable assets which are not expired, then this method should be
	 * called with <b>purchasableProperty</b> as {@link SearchFilter#ENABLE}.
	 *
	 * <p>
	 * <B>NOTE:</B> If application sets the <b>purchasableProperty</b> flag
	 * value as {@link SearchFilter#IGNORE}, then this filter will be ignored and no action
	 * will be performed on this filter. <br>
	 * </p>
	 *
	 * @param purchasableProperty
	 *            integer to indicate whether to {@link SearchFilter#ENABLE}/{@link SearchFilter#DISABLE}/
	 *            {@link SearchFilter#IGNORE} <b>purchasableProperty</b> flag based
	 *            filtering.
	 *
	 * @throws IllegalArgumentException
	 *             If input passed is other than the values specified above.
	 */
	public abstract void setPurchasableProperty(int purchasableProperty);

	/**
	 * Method to set the group type based on which group results will be formed
	 * while returning the result elements.
	 *
	 * <p>
	 * <strong>NOTE: </strong><br>
	 * If group type passed is {@link GroupContent#GROUP_TYPE_SERIES} then the
	 * grouping will be performed based on the content's series identifier
	 * whereas if {@link GroupContent#GROUP_TYPE_ACTIVE_SERIES} is passed, then
	 * the grouping will be performed based on the content's which are actively
	 * booked/recorded as series and are still active. <br>
	 * See below table for more details: <br>
	 *
	 * <table border="2" bordercolor="#336699" cellpadding="2" cellspacing="2" * width="100%" summary="This table indicates what results are returned based on result element type and group type filter.">
	 * <CAPTION>
	 * <EM>This table indicates what results are returned based on result element type and group type filter.</EM>
	 * </CAPTION>
	 * <tr>
	 * <th bgcolor="#cccccc">Result Element Type</th>
	 * <th bgcolor="#cccccc">Group Type</th>
	 * <th bgcolor="#cccccc">Results contain...</th>
	 * </tr>
	 * <tr>
	 * <td>Nothing specified by application i.e. by default it will be taken as
	 * {@link SearchFilter#RESULT_ELEMENT_TYPE_GROUP} |
	 * {@link SearchFilter#RESULT_ELEMENT_TYPE_INDIVIDUAL}<br>
	 * </td>
	 * <td>{@link GroupContent#GROUP_TYPE_SERIES} or
	 * {@link GroupContent#GROUP_TYPE_ACTIVE_SERIES} or anything else</td>
	 * <td>Results will contain both individual and GroupContents and
	 * GroupContents grouped based on the series/active series identifier.</td>
	 * </tr>
	 * <tr>
	 * <td>{@link SearchFilter#RESULT_ELEMENT_TYPE_INDIVIDUAL}<br>
	 * </td>
	 * <td>{@link GroupContent#GROUP_TYPE_SERIES}</td>
	 * <td>Results will contain only individual elements and
	 * {@link #setGroupType(int)} filter will be ignored.</td>
	 * </tr>
	 * <tr>
	 * <td>{@link SearchFilter#RESULT_ELEMENT_TYPE_GROUP}<br>
	 * </td>
	 * <td>{@link GroupContent#GROUP_TYPE_SERIES}</td>
	 * <td>Results will contain GroupContents and grouped based on the series
	 * identifier.</td>
	 * </tr>
	 * <tr>
	 * <td>{@link SearchFilter#RESULT_ELEMENT_TYPE_GROUP}<br>
	 * </td>
	 * <td>{@link GroupContent#GROUP_TYPE_ACTIVE_SERIES}</td>
	 * <td>Results will contain GroupContents and grouped based on the active
	 * series identifier.</td>
	 * </tr>
	 * <tr>
	 * <td>{@link SearchFilter#RESULT_ELEMENT_TYPE_GROUP} |
	 * {@link SearchFilter#RESULT_ELEMENT_TYPE_INDIVIDUAL}<br>
	 * </td>
	 * <td>{@link GroupContent#GROUP_TYPE_ACTIVE_SERIES}</td>
	 * <td>Results will contain both individual and GroupContents and
	 * GroupContents grouped based on the active series identifier.</td>
	 * </tr>
	 * </table>
	 * </p>
	 *
	 * @param groupType
	 *            integer to indicate the group type based on which grouping
	 *            will take place as defined in {@link GroupContent}
	 *
	 * @throws IllegalArgumentException
	 *             If input passed is other than the values specified above.
	 */
	public abstract void setGroupType(int groupType);

	/**
	 * Method to get the Search direction which was previously set with filter,
	 * {@link #setSearchDirection(int)}.<br>
	 *
	 * <p>
	 * If not set by the application, a default value of
	 * {@link #DIRECTION_FORWARD_FIRST} will be returned.
	 * </p>
	 *
	 * @return direction. {@link GlobalSearchFilter#DIRECTION_FORWARD_FIRST} or
	 * 			{@link GlobalSearchFilter#DIRECTION_FORWARD_LAST} or
	 * 			{@link GlobalSearchFilter#DIRECTION_BACKWARD_FIRST} or
	 *         {@link GlobalSearchFilter#DIRECTION_BACKWARD_LAST}
	 */
	public abstract int getSearchDirection();

	/**
	 * Method to get whether the <b>purchasableProperty</b> property based
	 * filtering was enabled or disabled or ignored based on the previous call
	 * to {@link #setPurchasableProperty(int)}.
	 *
	 * <p>
	 * <b>NOTE:</b> If not set any value previously by application this method
	 * will return {@link SearchFilter#IGNORE}.
	 * </p>
	 *
	 * @return purchasableProperty, whether {@link SearchFilter#ENABLE}/{@link SearchFilter#DISABLE}/
	 *         {@link SearchFilter#IGNORE}.
	 */
	public abstract int getPurchasableProperty();

	/**
	 * Method to get the group type configured previously using
	 * {@link #setGroupType(int)} filter.
	 *
	 * @return groupType group types defined in {@link GroupContent}
	 */
	public abstract int getGroupType();

	/**
	 * Method to set the {@link CollapsedInfo} object for which the contents can
	 * be filtered.
	 *
	 * <p>
	 * Application can set this filter for expanding the collapsed results by providing
	 * the collapsed information returned previously.
	 * </p>
	 *
	 * <pre>
	 * <b>For Example:</b> <br> To set {@link CollapsedInfo} object filter,
	 *  application needs to get the {@link CollapsedInfo} object from the previous
	 *  searched result (i.e. using {@link SearchResultItem#getCollapsedInfo}).
	 *
	 *  GlobalSearchFilter gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
	 *  SortCriteria sortCriteria = new SortCriteria();
	 *
	 *  // Application shall set all the filter properties set in the previous provider
	 *  // which returned the collapsed content except group locator, enable collapse etc.
	 *  gsFilter.setSource(SourceType.VOD);
	 *  gsFilter.setCategory(evtCategory);
	 *  ...
	 *  ...
	 *  // Set the collapsed info returned as part of previous provider result element
	 *  // i.e. collapsedInfo = searchResultElement.getCollapsedInfo();
	 *  gsFilter.setCollapsedInfo(collapsedInfo);
	 *
	 *  sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);
	 *
	 *  GlobalSearchProvider gsProvider = GlobalSearchManager.getGlobalSearchProvider(gsFilter, sortCriteria, gsListener);
	 *  gsProvider.startSearch();
	 * </pre>
	 *
	 * <p>
	 * <b>NOTE:</b> For this search session (i.e. with {@link CollapsedInfo} filter),
	 *  Application has to re-set previously created session filters except some of the
	 *  filters like {@link #setGroupContentLocator(Locator)}, {@link #setString(String, type)},
	 *  {@link #collapseResults(boolean)}. <br>
	 *  This filter will not be stored in search history.
	 * </p>
	 *
	 *
	 * @param collapsedInfo
	 *                                            {@link CollapsedInfo} object.
	 *
	 * @throws IllegalArgumentException
	 *                                            If the  {@link CollapsedInfo} object is null.
	 */
	public abstract void setCollapsedInfo(CollapsedInfo collapsedInfo);

	/**
	 * Method to get the {@link CollapsedInfo} object which was set previously using
	 * {@link #setCollapsedinfo(CollapsedInfo)} call else default
	 * value will be returned i.e. null.
	 *
	 * @return {@link CollapsedInfo} object.
	 */
	public abstract CollapsedInfo getCollapsedInfo();

	/**
	 * Method to get the Result Window Size which was set previously
	 * {@link GlobalSearchFilter#setResultWindowSize(int)}.
	 *
	 * @return resultWindowSize - Number of results cached in the Client on each
	 *         request to the Server.
	 */
	public abstract int getResultWindowSize();

	/**
	 * Method to set the EPG info Bit Mask for filtering the contents.
	 * <p>
	 * On Setting this filter, Application gets the list of all the events
	 * matched with the passed EPG info mask. As of now this filter is supported
	 * only for {@link SourceType.RECORDED}.
	 * </p>
	 *
	 * @param epgInfoMask
	 *            the int value consisting of the byte mask.<br>
	 *            NOTE: Application has to set the zeroth byte of epgInfoBits in
	 *            0x00FF of epgInfoMask and first byte in 0xFF00 of epgInfoMask
	 *            and so on. <br>
	 * @param negate
	 *            false – means this param is ignored.<br>
	 *            true – means the result of the epgInfoMask match is negated.
	 *
	 * @throws IllegalArgumentException
	 *             If the epgInfoMask value is less than 0.
	 */
	public abstract void setEPGInfoMask(int epgInfoMask, boolean negate);

	/**
	 * Method to get the EPG info Bit Mask which was set previously
	 * {@link GlobalSearchFilter#setEPGInfoMask(int, boolean).
	 *
	 * @return epgInfoMask -the int value consisting of the byte mask.
	 */
	public abstract int getEPGInfoMask();

	/**
	 * Method to get whether EPG Info Mask is negated or not.
	 *
	 * @return negateEpgInfoMask.
	 */
	public abstract boolean isEPGInfoMaskNegated();

	/**
     * Method to choose whether to include the GSA clientId or not while querying.
     *
     * @param enable - Boolean value.
     *					true if clientId has to be considered, false otherwise.
     *
     * By default the parameter is set to true, i.e., Client Id is always enabled.
     */
    public abstract void includeClientId(boolean enable);

    /**
     * Method to get whether the sending of GSA Client Id is enabled or not
     *
     * @return isClientIdEnabled
     */
    public abstract boolean isClientIdEnabled();
	/**
	 * Method sets the grid direction for global search query.
	 * It can be forward search(liner events) or reverse search(REPG events)
	 *
	 * @param gridQueryDirection
	 *     should be GRID_QUERY_DIRECTION_FORWARD or GRID_QUERY_DIRECTION_REVERSE
	 *
	 * @throws IllegalArgumentException
	 *             If gridQueryDirection passed is 0 or less than 0 or greater than GRID_QUERY_DIRECTION_REVERSE
	 */
	public abstract void setGridQueryDirection(final int gridQueryDirection);

	/**
	 * Method returns the grid direction(GRID_QUERY_DIRECTION_FORWARD/GRID_QUERY_DIRECTION_REVERSE)
	 *
	 * @return gridQueryDirection
	 */
	public abstract int getGridQueryDirection();

	/**
	 * Method to set the service specific filter, that the application can use
	 * to search for specific content.
	 *
	 * <p>
	 * <B>NOTE:</B> The application has to create a ServiceFilter object &
	 * use {@link ServiceFilter#setServiceTypeMask(long)} to filter out content
	 * of it's choice.
	 * </p>
	 *
	 *
	 * @param serviceFilter
	 *            ServiceFilter object.
	 *
	 * @throws IllegalArgumentException
	 *             If the object is not an instance of ServiceFilter.
	 *
	 * @see ServiceFilter
	 */
	public abstract void setServiceFilter(ServiceFilter serviceFilter);

	/**
	 * Method to get the service specific filter set in the filter object.
	 *
	 * @return ServiceFilter object that was set by the application.
	 *
	 * @see ServiceFilter
	 */
	public abstract ServiceFilter getServiceFilter();

	/**
	 * Method to set the locator for which the contents can be filtered
	 *
	 * <p>
	 * This filter can be used when a specific locator has to be searched in a
	 * set (SI list, planner etc). When this filter is set, MW looks for the
	 * requested locator in specified set and if it finds the locator then it
	 * will cache the index value where the locator has been found. And when
	 * Application ask for result page with
	 * {@link RetrievalDirection.JUMP_LOCATOR_PAGE}, it returns the result from
	 * the corresponding index. If the requested locator entry is not found then
	 * index value will be set to zero and while returning results it will
	 * behave as first page retrieval.
	 * </p>
	 *
	 * <p>
	 * <B>NOTE:</B> Currently this filter is supported only with EMD and PPVR
	 * feature. So for now this can be used only with PPVR plug-in and not with
	 * any other plug-in or aggregation use cases.
	 * </p>
	 *
	 * @param Locator
	 *            Locator for which content shall be filtered.
	 *
	 * @throws IllegalArgumentException
	 *             If passed value is NULL
	 */
	public abstract void setJumpLocator(Locator locator);

	/**
	 * Method to get the locator, which was set in the filter previously
	 * {@link #setJumpLocator(Locator)}.
	 *
	 * @return Locator set with filter
	 */
	public abstract Locator getJumpLocator();
	/**
	 * Method to set the Thumbnail URL type.
	 *
	 * <p>
	 * <B>NOTE:</B> This filter is used to set the ThumbnailUrlType.
	 * If this is not set by application, 'GCPL_THUMBNAIL_URL_TYPE' specified in the gsa_cmdc_plugin.cfg,
	 * will be picked and the corresponding url will be provided in the search results.
	 * This property should be set for On Demand contents only.
	 * </p>
	 *
	 * @param thumbnailUrlType
	 *          {@link GlobalSearchFilter#THUMBNAIL_URL_TYPE_POSTER} or
	 *          {@link GlobalSearchFilter#THUMBNAIL_URL_TYPE_TRAILER} or
	 *          {@link GlobalSearchFilter#THUMBNAIL_URL_TYPE_BOX_COVER} or
	 *          {@link GlobalSearchFilter#THUMBNAIL_URL_TYPE_THUMBNAIL} or
 	 *          {@link GlobalSearchFilter#THUMBNAIL_URL_TYPE_BARKER_CHANNEL}
	 *
	 * @throws IllegalArgumentException
	 *             If passed value is less than GlobalSearchFilter#THUMBNAIL_URL_TYPE_POSTER or
	 *             greater than GlobalSearchFilter#THUMBNAIL_URL_TYPE_BARKER_CHANNEL
	 */

	public abstract void setThumbNailUrlType(final int thumbnailUrlType)
			throws IllegalArgumentException;

	/**
	 * Sets the episode number of a season to be filtered.
	 *
	 * <p>
	 * <strong>NOTE:</strong> Zero is not a valid episode number
	 * </p>
	 *
	 * @param episodeNumber
	 *            Episode Number intrested.
	 * @throws IllegalArgumentException
	 *             If passed value is less than 1.
	 */
	public abstract void setEpisodeNumber(final int episodeNumber);


	/**
	 * Get the episode number set with the filter.
	 *
	 * <p>
	 * <B>NOTE:</B> If not set by application by {@link #setEpisodeNumber(int)},
	 * then default value of 0 will be returned.
	 * </p>
	 *
	 * @return int 
	 */
	public abstract int getEpisodeNumber();
	
	/**
	 * Sets the season/series number of a season/series to be filtered.
	 *
	 * <p>
	 * <strong>NOTE:</strong> Zero is not a valid season/series number
	 * </p>
	 *
	 * @param seasonNumber
	 *            season/series Number intrested.
	 * @throws IllegalArgumentException
	 *             If passed value is less than 1.
	 */
	public abstract void setSeasonNumber(final int seasonNumber);


	/**
	 * Get the season/series number set with the filter.
	 *
	 * <p>
	 * <B>NOTE:</B> If not set by application by {@link #setSeasonNumber(int)},
	 * then default value of 0 will be returned.
	 * </p>
	 *
	 * @return int 
	 */
	public abstract int getSeasonNumber();

	/**
	 * Sets the CMDC content locator string. This can be set for content list query.
	 * CMDC returns contents from this content locator.
	 *
	 * <p>
	 * <B>NOTE:</B> Use this CMDC locator returned in SearchResultItem {@link #IPEvent.getCMDCContentLoctor()}
	 * </p>
	 *
	 * @param contentLocator
	 *      cmdc content locator
	 * @throws IllegalArgumentException
	 *          If passed contentLocator is null
	 */

	public abstract void setCMDCContentLocator(String contentLocator);

	/**
	 * Method to get the content locator string, which was set with the filter previously
	 * {@link #setCMDCContentLocator(contentLocator)}.
	 *
	 * <p>
	 * <B>NOTE:</B> If not set by application by {@link #setCMDCContentLocator(String)},
	 * then default value of null will be returned.
	 * </p>
	 * 
	 * @return Locator set with filter
	 */
	public abstract String getCMDCContentLocator();

	/**
	* Method to filter out content depending on whether it has been archieved or
	* not.
	*
	* @param contentArchivedFilter
	* <br>
	* {@link SearchFilter#ENABLE} - If application wants to filter for archieved content.
	* <br>
	* {@link SearchFilter#DISABLE} - If application wants to filter for not archieved content.
	* <br>
	* {@link SearchFilter#IGNORE} - If the application does not not want to use this filter.
	* <br>
	*
	* <p>
	* By default {@link SearchFilter#IGNORE} will be set if the application does
	* not want to use this filter.
	* </p>
	*
	* @throws IllegalArgumentException
	* If contentArchivedFilter is not any of the above mentioned values.
	*
	*/
	public abstract void setContentArchivedStatus(int contentArchivedFilter);

	/**
	* Method to get the archieved content filter that was previously set with the
	* filter, {@link #setContentArchivedStatus(int)}.<br>
	*
	* <p>
	* If not set by the application, a default value of {@link #IGNORE} will be
	* returned.
	* </p>
	*
	* @return contentArchivedFilter that was set by the application.
	*/
	public abstract int getContentArchievedStatus();

}
//[FEATURE_GLOBAL_SEARCH_END]//
