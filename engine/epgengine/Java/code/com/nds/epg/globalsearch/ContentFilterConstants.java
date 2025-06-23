/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.epg.globalsearch
 *  File Name           :  ContentFilterConstants.java
 *  Author              :  Enen Lobo
 *  Originated          :  18/04/2012
 *
 ******************************************************************************/
//[FEATURE_GLOBAL_SEARCH_START]//
package com.nds.epg.globalsearch;

/**
 * <code>ContentFilterConstants</code> provides an interface to the application
 * to filter out events based on the event status or the booking type or the
 * classification type.<br>
 * Content can be differentiated based on the Booking Type or its status in
 * storage. The idea behind providing this interface, is for the application to
 * have the flexibility to filter out content of it's choice. <br>
 *
 * <p>
 * <B>NOTE:</B> This will be used in collaboration with the DVR filters.<br>
 * {@link DVRFilter#setBookingType(int)}, {@link DVRFilter#setEventStatus(long)}
 * , {@link DVRFilter#setClassificationType(int)},
 * {@link DVRFilter#setPlayableState(int)} use the constants defined in this
 * interface.
 * </p>
 *
 * @see DVRFilter
 * @see GlobalSearchFilter
 */
public interface ContentFilterConstants {

	/**
	 * No filter is set.
	 */
	public static final int CONTENT_FILTER_UNDEF = 0;

	/*
	 * If the below defined event status masks are changed, the corresponding
	 * EVENT_STATUS_MAX_MASK value defined in DVRFilterImpl.java should be
	 * updated.
	 */
	
	/**
	 * A constant used to filter all the items that have been booked for
	 * recording.
	 */
	public static final int EVENT_STATUS_BOOKED_FOR_RECORDING_MASK = 0x00000001;

	/**
	 * A constant used to filter all the items which are starting recording..
	 */
	public static final int EVENT_STATUS_STARTING_RECORDING_MASK = 0x00000002;

	/**
	 * A constant used to filter all the items that are currently being
	 * recorded..
	 */
	public static final int EVENT_STATUS_RECORDING_IN_PROGRESS_MASK = 0x00000004;

	/**
	 * A constant used to filter all the items where the recording is being
	 * stopped.
	 */
	public static final int EVENT_STATUS_STOPPING_RECORDING_MASK = 0x00000008;

	/**
	 * A constant used to filter all the items that are recorded.
	 */
	public static final int EVENT_STATUS_RECORDED_MASK = 0x00000010;

	/**
	 * A constant used to filter all the items where the recording is suspended.
	 */
	public static final int EVENT_STATUS_SUSPENDED_RECORDING_MASK = 0x00000020;

	/**
	 * A constant used to filter all the items that failed to record.
	 */
	public static final int EVENT_STATUS_FAILED_RECORDING_MASK = 0x00000040;

	/**
	 * A constant used to filter all the items that are partially recorded i.e.
	 * the recording is complete but marked as partial since the recording did
	 * not start from the beginning of the content or the recording was
	 * interrupted due to a signal loss or the STB being switched off for a
	 * while in between the recording.
	 */
	public static final int EVENT_STATUS_PARTIAL_RECORDED_MASK = 0x00000080;

	/**
	 * A constant used to filter all the items that are being recorded & marked
	 * as partial i.e. the recording is in progress but may not have started
	 * from the beginning of the event or the recording was interrupted due to a
	 * signal loss or the STB was switched off for a while in between the
	 * recording.
	 */
	public static final int EVENT_STATUS_PARTIAL_RECORDING_MASK = 0x00000100;

	/**
	 * A constant used to filter all the items that are booked for download.
	 */
	public static final int EVENT_STATUS_BOOKED_FOR_DOWNLOAD_MASK = 0x00000200;

	/**
	 * A constant used to filter all the items that are starting to download.
	 */
	public static final int EVENT_STATUS_STARTING_DOWNLOAD_MASK = 0x00000400;

	/**
	 * A constant used to filter all the items that are being downloaded.
	 */
	public static final int EVENT_STATUS_DOWNLOAD_IN_PROGRESS_MASK = 0x00000800;

	/**
	 * A constant used to filter all the items that are stopping download.
	 */
	public static final int EVENT_STATUS_STOPPING_DOWNLOAD_MASK = 0x00001000;

	/**
	 * A constant used to filter all the items that are downloaded.
	 */
	public static final int EVENT_STATUS_DOWNLOADED_MASK = 0x00002000;

	/**
	 * A constant used to filter all the items where the download was suspended.
	 */
	public static final int EVENT_STATUS_SUSPENDED_DOWNLOAD_MASK = 0x00004000;

	/**
	 * A constant used to filter all the items that failed to download.
	 */
	public static final int EVENT_STATUS_FAILED_DOWNLOAD_MASK = 0x00008000;

	/**
	 * A constant used to filter all the items that are booked as reminders.
	 */
	public static final int EVENT_STATUS_BOOKED_FOR_REMINDER_MASK = 0x00010000;;

	/**
	 * A constant used to filter all the items that have already been reminded.
	 */
	public static final int EVENT_STATUS_REMINDED_MASK = 0x00020000;

	/**
	 * A constant used to filter all the items which failed to be set as
	 * reminders.
	 */
	public static final int EVENT_STATUS_FAILED_REMINDER_MASK = 0x00040000;

	/*
	 * The next set of filters will be used by the application to set the
	 * booking type filters. These are mapped to GSA_DVR_BOOKING_TYPE in gsa.h
	 * Any changes to that enum should be reflected here
	 */

	/**
	 * A constant used to filter all the items whose booking type is EPG record.
	 */
	public static final int CONTENT_BOOKING_TYPE_FILTER_EXPLICIT = 1;

	/**
	 * A constant used to filter all the items whose booking type is manual
	 * record once.
	 */
	public static final int CONTENT_BOOKING_TYPE_FILTER_SINGLE_TBR = 2;

	/**
	 * A constant used to filter all the items whose booking type is manual
	 * record recurring.
	 */
	public static final int CONTENT_BOOKING_TYPE_FILTER_RECURRING_TBR = 3;

	/**
	 * A constant used to filter all the items whose booking type is xpush.
	 */
	public static final int CONTENT_BOOKING_TYPE_FILTER_PUSH = 4;

	/**
	 * A constant used to filter all the items whose booking type is pull (PDL).
	 */
	public static final int CONTENT_BOOKING_TYPE_FILTER_DOWNLOAD = 5;

	/**
	 * A constant used to filter all the items whose booking type is remote
	 * record.
	 */
	public static final int CONTENT_BOOKING_TYPE_FILTER_REMOTE_RECORD = 6;

	/**
	 * A constant used to filter all the items whose booking type is remote
	 * download.
	 */
	public static final int CONTENT_BOOKING_TYPE_FILTER_REMOTE_DOWNLOAD = 7;

	/**
	 * A constant used to filter all the items whose booking type is remote
	 * reminder.
	 */
	public static final int CONTENT_BOOKING_TYPE_FILTER_REMOTE_REMINDER = 8;

	/**
	 * A constant used to filter all the items whose booking type is series.
	 */
	public static final int CONTENT_BOOKING_TYPE_FILTER_SERIES = 9;

	/**
	 * A constant used to filter all the items whose booking type is reminder.
	 */
	public static final int CONTENT_BOOKING_TYPE_FILTER_REMINDER = 10;

	/**
	 * A constant used to filter all the items whose booking type is autotune
	 * reminder.
	 */
	public static final int CONTENT_BOOKING_TYPE_FILTER_AUTOTUNE = 11;
	
	/**
	* A constant used to filter all the items whose booking type is prime time recording.
	*/
	public static final int CONTENT_BOOKING_TYPE_FILTER_PRIME = 12;

	/*
	 * The next set of filter masks will be used by the application to set the
	 * classification type filters for filtering specific type of PDL events.
	 * These are mapped to GSA_CONTENT_CLASSIFICATION_TYPE in gsa.h. Any changes
	 * to that enum should be reflected here. Also if the classification type
	 * masks are changed, the corresponding CONTENT_CLASSIFICATION_MAX_MASK
	 * value defined in DVRFilterImpl.java should be updated.
	 */

	/**
	 * A constant used to filter all the PDL items whose content classification
	 * is regular.
	 */
	public static final int CONTENT_CLASSIFICATION_FILTER_MASK_REGULAR = 0x01;

	/**
	 * A constant used to filter all the PDL items whose content classification
	 * is trailer.
	 */
	public static final int CONTENT_CLASSIFICATION_FILTER_MASK_TRAILER = 0x02;

	/**
	 * A constant used to filter all the PDL items whose content classification
	 * is marketing video.
	 */
	public static final int CONTENT_CLASSIFICATION_FILTER_MASK_MARKETING_VIDEO = 0x04;

	/**
	 * A constant used to filter all the PDL items whose content classification
	 * is help video.
	 */
	public static final int CONTENT_CLASSIFICATION_FILTER_MASK_HELP_VIDEO = 0x08;

	/*
	 * The next set of filters will be used by the application filter out the
	 * contents based on the playable state and below given are the possible
	 * playable state constants.
	 */
	
	/**
	 * A constant used to filter all the contents which are playable.
	 */
	public static final int PLAYABLE_STATE_PLAYABLE = 1;

	/**
	 * A constant used to filter all the contents which are not playable.
	 */
	public static final int PLAYABLE_STATE_NOT_PLAYABLE = 2;
}
//[FEATURE_GLOBAL_SEARCH_END]//
