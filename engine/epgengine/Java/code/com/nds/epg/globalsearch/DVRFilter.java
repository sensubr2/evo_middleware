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
 *  File Name           :  DVRFilter.java
 *  Author              :  Enen Lobo
 *  Originated          :  15/05/2012
 *
 ******************************************************************************/

package com.nds.epg.globalsearch;

import com.nds.core.content.ContentOriginType;
import com.nds.core.epg.globalsearch.DVRFilterImpl;

/**
 * <code>DVRFilter</code> provides an interface to the application to set a
 * combination of booking type, event status & classification type when
 * searching for specific content.<br>
 * 
 * <p>
 * 
 * <B>USAGE:</b>
 * If the application wants to filter for explicit & TBR (manual & recurring) events 
 * that have been fully/partial recorded, it should do the following: <br>
 * //Create an array of DVRFilter objects for 3 booking types. (Please refer ContentFilterConstants.java for
 * filter values.)
 * <pre>
 * DVRFilter[] dvrFilterArray = new DVRFilter[3];
 * 
 * //Set the booking type & event status.
 * dvrFilterArray[0] = DVRFilter.getDVRFilter();
 * dvrFilterArray[0].setBookingType({@link ContentFilterConstants#CONTENT_BOOKING_TYPE_FILTER_EXPLICIT})
 * dvrFilterArray[0].setEventStatus({@link ContentFilterConstants#EVENT_STATUS_RECORDED_MASK} | {@link ContentFilterConstants#EVENT_STATUS_PARTIAL_RECORDED_MASK})
 * 
 * dvrFilterArray[1] = DVRFilter.getDVRFilter();
 * dvrFilterArray[1].setBookingType({@link ContentFilterConstants#CONTENT_BOOKING_TYPE_FILTER_SINGLE_TBR})
 * dvrFilterArray[1].setEventStatus({@link ContentFilterConstants#EVENT_STATUS_RECORDED_MASK} | {@link ContentFilterConstants#EVENT_STATUS_PARTIAL_RECORDED_MASK})
 * 
 * dvrFilterArray[2] = DVRFilter.getDVRFilter();
 * dvrFilterArray[2].setBookingType({@link ContentFilterConstants#CONTENT_BOOKING_TYPE_FILTER_RECURRING_TBR})
 * dvrFilterArray[2].setEventStatus({@link ContentFilterConstants#EVENT_STATUS_RECORDED_MASK} | {@link ContentFilterConstants#EVENT_STATUS_PARTIAL_RECORDED_MASK})
 * </pre>
 * 
 * If the application wants to filter for all downloaded PDL events that are marketing videos,<br>
 * <pre>
 * //Create a DVRFilter
 * DVRFilter[] dvrFilter = new DVRFilter[1];
 * dvrFilter[0] = DVRFilter.getDVRFilter();
 * dvrFilter[0].setBookingType({@link ContentFilterConstants#CONTENT_BOOKING_TYPE_FILTER_DOWNLOAD})
 * dvrFilter[0].setEventStatus({@link ContentFilterConstants#EVENT_STATUS_DOWNLOADED_MASK})
 * //Set the content classification type.
 * dvrFilter[0].setClassificationType({@link ContentFilterConstants#CONTENT_CLASSIFICATION_FILTER_MASK_MARKETING_VIDEO})
 * </pre>
 * 
 * If the application wants to filter for all downloading PDL events that are playable,<br>
 * <pre>
 * //Create a DVRFilter
 * DVRFilter[] dvrFilter = new DVRFilter[1];
 * dvrFilter[0] = DVRFilter.getDVRFilter();
 * dvrFilter[0].setBookingType({@link ContentFilterConstants#CONTENT_BOOKING_TYPE_FILTER_DOWNLOAD})
 * dvrFilter[0].setEventStatus({@link ContentFilterConstants#EVENT_STATUS_DOWNLOAD_IN_PROGRESS_MASK})
 * //Set the playable flag filter.
 * dvrFilter[0].setPlayableFlag({@link ContentFilterConstants#PLAYABLE_STATE_PLAYABLE})
 * </pre>
 * 
 * </p>
 * 
 * <br>
 * <p>
 * The application can choose a combination of booking type & event statuses
 * that it wants to filter.<br>
 * The booking type should always be specified & cannot be
 * {@link ContentFilterConstants#CONTENT_FILTER_UNDEF}. The event status filter
 * can be undefined {@link ContentFilterConstants#CONTENT_FILTER_UNDEF}
 * </p>
 * 
 * @see GlobalSearchFilter
 */

public abstract class DVRFilter {

	/**
	 * protected constructor with default values. The filters are set to {@link
	 * ContentFilterConstants#CONTENT_FILTER_UNDEF}
	 */
	protected DVRFilter(){
		/* Default constructor */
	}
	
	/**
	 * Method to get the <code>DVRFilter</code> object with default values. The
	 * bookingType, eventStatus & classificationType are set to
	 * {@link ContentFilterConstants#CONTENT_FILTER_UNDEF}
	 * 
	 * @return <code>DVRFilter</code> object.
	 * 
	 */
	public static DVRFilter getDVRFilter() {
		return new DVRFilterImpl();
	}
	
	/**
	 * Method to set the booking type for which the content can be filtered.
	 * 
	 * <p>
	 * <B>NOTE:</B> The application can specify the booking types that it wants
	 * to filter on & values are specified in
	 * {@link com.nds.epg.globalsearch.ContentFilterConstants}<br>
	 * For each booking type, the application can specify a set of event status
	 * filter masks via {@link #setEventStatus(long)}
	 * </p>
	 * 
	 * @param bookingType
	 *            Booking type for which content shall be filtered. Values are:<br>
	 *            {@link ContentFilterConstants#CONTENT_BOOKING_TYPE_FILTER_EXPLICIT}
	 *            ,<br>
	 *            {@link ContentFilterConstants#CONTENT_BOOKING_TYPE_FILTER_SINGLE_TBR}
	 *            ,<br>
	 *            {@link ContentFilterConstants#CONTENT_BOOKING_TYPE_FILTER_RECURRING_TBR}
	 *            ,<br>
	 *            {@link ContentFilterConstants#CONTENT_BOOKING_TYPE_FILTER_PUSH}
	 *            ,<br>
	 *            {@link ContentFilterConstants#CONTENT_BOOKING_TYPE_FILTER_DOWNLOAD}
	 *            ,<br>
	 *            {@link ContentFilterConstants#CONTENT_BOOKING_TYPE_FILTER_REMOTE_RECORD}
	 *            ,<br>
	 *            {@link ContentFilterConstants#CONTENT_BOOKING_TYPE_FILTER_REMOTE_REMINDER}
	 *            ,<br>
	 *            {@link ContentFilterConstants#CONTENT_BOOKING_TYPE_FILTER_SERIES}
	 *            ,<br>
	 *            {@link ContentFilterConstants#CONTENT_BOOKING_TYPE_FILTER_REMINDER}
	 *            ,<br>
	 *            {@link ContentFilterConstants#CONTENT_BOOKING_TYPE_FILTER_AUTOTUNE}
	 *            ,<br>
	 *            {@link ContentFilterConstants#CONTENT_BOOKING_TYPE_FILTER_PRIME}
	 * <br>
	 * 
	 * @throws IllegalArgumentException
	 *             if the bookingType is lesser than
	 *             {@link ContentFilterConstants#CONTENT_BOOKING_TYPE_FILTER_EXPLICIT}
	 *             or if it is greater than
	 *             {@link ContentFilterConstants#CONTENT_BOOKING_TYPE_FILTER_PRIME}
	 */
	public abstract void setBookingType(int bookingType)
			throws IllegalArgumentException;
	
	/**
	 * Method to set the event status filter masks that the application can use
	 * to search for specific content.
	 * 
	 * @param eventStatus
	 *            Filter mask used by the application to search for specific
	 *            content. Input values are taken from
	 *            com.nds.epg.globalsearch.ContentFilterConstants<br>
	 *            They range from
	 *            {@link ContentFilterConstants#EVENT_STATUS_BOOKED_FOR_RECORDING_MASK}
	 * <br>
	 *            to
	 *            {@link ContentFilterConstants#EVENT_STATUS_FAILED_REMINDER_MASK}
	 * 
	 * @throws IllegalArgumentException
	 *             if the eventStatus is less than
	 *             {@link ContentFilterConstants#CONTENT_FILTER_UNDEF} or greater
	 *             than the max possible mask value.
	 * 
	 */
	public abstract void setEventStatus(long eventStatus)
			throws IllegalArgumentException;

	/**
	 * Method to set the classification type for which the contents can be
	 * filtered. Currently this is used only for filtering PDL events. The
	 * classification type can be regular or marketing video or help video or
	 * trailer.
	 * 
	 * @param classificationType
	 *            Classification type for which PDL content shall be filtered.
	 *            It can be a combination of the following masks: <br>
	 *            {@link ContentFilterConstants#CONTENT_CLASSIFICATION_FILTER_MASK_REGULAR}
	 *            ,<br>
	 *            {@link ContentFilterConstants#CONTENT_CLASSIFICATION_FILTER_MASK_TRAILER}
	 *            ,<br>
	 *            {@link ContentFilterConstants#CONTENT_CLASSIFICATION_FILTER_MASK_MARKETING_VIDEO}
	 *            ,<br>
	 *            {@link ContentFilterConstants#CONTENT_CLASSIFICATION_FILTER_MASK_HELP_VIDEO}
	 * <br>
	 * 
	 * @throws IllegalArgumentException
	 *             if the classificationType is less than
	 *             {@link ContentFilterConstants#CONTENT_FILTER_UNDEF} or greater
	 *             than the max possible max value.
	 * 
	 */
	public abstract void setClassificationType(int classificationType)
			throws IllegalArgumentException;

	/**
	 * Method to set the playable filter, that the application shall use
	 * to filter out the contents, which are playable. <br>
	 * <strong>NOTE:</strong> If this filter is not set, by default both playable
	 * and not playable contents will be filtered.
	 *
	 * @param playableState
	 *            playable state, for which PDL contents shall be filtered.<br>
	 *            It can be any of the following:<br>
	 *            {@link ContentFilterConstants#PLAYABLE_STATE_PLAYABLE}
	 *            {@link ContentFilterConstants#PLAYABLE_STATE_NOT_PLAYABLE}
	 * <br>
	 *
	 * @throws IllegalArgumentException
	 *             if the playableFlag is less than
	 *             {@link ContentFilterConstants#CONTENT_FILTER_UNDEF} or
	 *             greater than the
	 *             {@link ContentFilterConstants#PLAYABLE_STATE_NOT_PLAYABLE}
	 *
	 */
	public abstract void setPlayableState(int playableState);

	/**
	 * Method to set the search origin for the corresponding DVRFilter criteria.
	 * 
	 * @param origin
	 *            - array of origin on which to perform search
	 *            {@link ContentOriginType#LOCAL} or
	 *            {@link ContentOriginType#REMOTE_NETWORK} or
	 *            {@link ContentOriginType#HOME_NETWORK} or any combination<br>
	 * 
	 *            <b>Note:</b> Default value will be all of them if not set
	 * 
	 * @throws IllegalArgumentException
	 *             - If origin is null or origin length zero.
	 */
	public abstract void setOrigin(int[] origin);

	/**
	 * Method to get the booking type that was set with the filter,
	 * {@link #setBookingType(int)}. If not set by the application, a default
	 * value of
	 * {@link ContentFilterConstants#CONTENT_FILTER_UNDEF}
	 * will be returned.
	 * 
	 * @return bookingType that was set by the application.
	 */
	public abstract int getBookingType();
	
	/**
	 * Method to get the event status filter mask that the application had set with
	 * {@link #setEventStatus(long)}. If not set by the application a
	 * default value of
	 * {@link ContentFilterConstants#CONTENT_FILTER_UNDEF} will be
	 * returned.
	 * 
	 * @return eventStatus used by the application to filter specific
	 *         content.
	 */
	public abstract long getEventStatus();

	/**
	 * Method to get the classification type that was set with the filter,
	 * {@link #setClassificationType(int)}.<br>
	 * If not set by the application, a default value of
	 * {@link ContentFilterConstants#CONTENT_FILTER_UNDEF} will be returned.
	 * 
	 * @return classificationType that was set by the application.
	 */
	public abstract int getClassificationType();

	/**
	 * Method to get the playable state that was set with the filter,
	 * {@link #setPlayableState(int)}.<br>
	 * If not set by the application, a default value of
	 * {@link ContentFilterConstants#CONTENT_FILTER_UNDEF} will be returned.
	 *
	 * @return playableState that was set by the application.
	 */
	public abstract int getPlayableState();

	/**
	 * Method to get the origin configured previously using
	 * {@link #setOrigin(int[])}
	 * 
	 * @return array of origin set earlier.
	 */
	public abstract int[] getOrigin();
}
//[FEATURE_GLOBAL_SEARCH_END]//