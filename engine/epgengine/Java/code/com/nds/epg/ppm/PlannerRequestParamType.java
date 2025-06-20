/* **************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.ppm
 *  File Name           :  PlannerRequestParamType.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface class for all kind Planner request parameters.
 *
 ******************************************************************************/
package com.nds.epg.ppm;

/**
 * <code>PlannerRequestParamType</code> provides different planner request
 * parameter types to application for making the planner requests.
 * 
 * @see PlannerRequest
 * @see PlannerRequestInfo#setRequestParams(java.util.Hashtable[])
 */

public interface PlannerRequestParamType {

	/**
	 * Constant to indicate the locator to be used in booking.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Locator} object as the corresponding value for it and locator
	 * object must be having valid event or service reference based on type of
	 * booking .
	 * </p>
	 */
	public static final int LOCATOR = 1;

	/**
	 * Constant to indicate the target type for the booking.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Integer} object as the corresponding value for it and Integer
	 * object must be having any one value from {@link PlannerParam.TargetType}.
	 * </p>
	 * 
	 */
	public static final int TARGET_TYPE = 2;

	/**
	 * Constant to indicate the target name for the booking.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link String} object as the corresponding value for it and String object
	 * must be having target string as UDN .It can be used for set the MDN
	 * (server location) for home network booking.
	 * </p>
	 * 
	 * 
	 */
	public static final int TARGET_NAME = 3;

	/**
	 * Constant to indicate the type of booking.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Integer} object as the corresponding value for it and Integer
	 * object must be having valid booking type i.e. one among
	 * {@link PlannerParam.BookingType}.
	 * </p>
	 */
	public static final int BOOKING_TYPE = 4;

	/**
	 * Constant to indicate the type of recurrence booking.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Integer} object as the corresponding value for it and Integer
	 * object must be having valid booking recurrence i.e. one among
	 * {@link PlannerParam.BookingRecurrence}.
	 * </p>
	 */
	public static final int BOOKING_RECURRENCE = 5;

	/**
	 * Constant to indicate the booking strategy
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Integer} object as the corresponding value for it and Integer
	 * object must be having valid booking recurrence i.e. one among
	 * {@link PlannerParam.BookingStrategy}.
	 * </p>
	 */
	public static final int BOOKING_STRATEGY = 6;

	/**
	 * Constant to indicate the priority for booking.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Integer} object as the corresponding value for it and Integer
	 * object must be having a valid priority value.i.e one among
	 * {@link PlannerParam.BookingPriority}.
	 * </p>
	 */
	public static final int BOOKING_PRIORITY = 7;

	/**
	 * Constant to indicate the update type for an existing booking.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Integer} object as the corresponding value for it and Integer
	 * object must be having any one value from
	 * {@link PlannerParam.BookingUpdateType}.
	 * </p>
	 * 
	 */

	public static final int BOOKING_UPDATE_TYPE = 8;

	/**
	 * Constant to indicate the cancellation type for the booking.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Integer} object as the corresponding value for it and Integer
	 * object must be having any one value from
	 * {@link PlannerParam.BookingCancellationType}.
	 * </p>
	 * 
	 */
	public static final int CANCELLATION_TYPE = 9;

	/**
	 * Constant to indicate the TBR ifno type for the booking.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link PlannerTBRInfo} object as the corresponding value for it .
	 * </p>
	 */
	public static final int TIME_BASED_RECORDING_INFO = 10;

	/**
	 * Constant to indicate the lock option for booking.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Boolean} object as the corresponding value for it and Boolean
	 * object must be TRUE if application wants to lock the booking (i.e. pin
	 * protected).
	 * </p>
	 */
	public static final int LOCK_OPTION = 11;

	/**
	 * Constant to indicate the keep option for booking (i.e. To avoid the event
	 * deletion during auto deletion).
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Boolean} object as the corresponding value for it and Boolean
	 * object must be TRUE if application wants to keep the booking lock.
	 * </p>
	 */
	public static final int KEEP_OPTION = 12;

	/**
	 * Constant to indicate the copy flag option for booking (i.e. To avoid the
	 * event copy).
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Boolean} object as the corresponding value for it and Boolean
	 * object must be TRUE if application wants to set the copy flag.
	 * </p>
	 */
	public static final int COPY_FLAG = 13;

	/**
	 * Constant to indicate the auto delete option for booking (i.e. To delete
	 * automatically during disk space conflict).
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Boolean} object as the corresponding value for it and Boolean
	 * object must be TRUE if application wants to set the auto deletion flag.
	 * </p>
	 */
	public static final int AUTO_DELETE_OPTION = 14;

	/**
	 * Constant to indicate the save from review buffer option for booking (i.e.
	 * Save the review buffer recording to disk).
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Boolean} object as the corresponding value for it and Boolean
	 * object must be TRUE if application wants to save the review buffer
	 * content in disk.
	 * </p>
	 */
	public static final int SAVE_FROM_RB_OPTION = 15;

	/**
	 * Constant to indicate the ignore conflict option while booking (i.e. To
	 * avoid the conflict raises from system during booking).
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Boolean} object as the corresponding value for it and Boolean
	 * object must be TRUE if application wants to ignore the conflicts during
	 * booking.
	 * </p>
	 */
	public static final int IGNORE_CONFLICT = 16;

	/**
	 * Constant to indicate the viewed flag for an existing booking (i.e. To
	 * mark event as viewed).
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Boolean} object as the corresponding value for it and Boolean
	 * object must be TRUE if application wants to set the viewed flag.
	 * </p>
	 */
	public static final int IS_VIEWED = 17;

	/**
	 * Constant to indicate the last viewed position for an exisitng booking.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Integer} object as the corresponding value for it.
	 * </p>
	 */
	public static final int LAST_VIEWED_POSITION = 18;

	/**
	 * Constant to indicate the series id or group id for a planner operation.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Long} object as the corresponding value for it. Planner manager
	 * will decided the series id or push id based on booking type or
	 * cancellation type.
	 * </p>
	 */
	public static final int GROUP_ID = 19;

	/**
	 * Constant to indicate the final expiry date for booking.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Long} object as the corresponding value for it and Long object
	 * must be having a valid final expiry date.
	 */
	public static final int FINAL_EXPIRY_DATE = 20;

	/**
	 * Constant to to specify whether the progressive playback is allowed or
	 * not. This can be used to set the playback option for booking of IP event
	 * for progressive download.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Boolean} object as the corresponding value for it. Boolean object
	 * must have true or false to specify whether the progressive playback is
	 * allowed or not.
	 */
	public static final int PROGRESSIVE_PLAYBACK_OPTION = 21;

	/**
	 * Constant to indicate the Session configuration for a session.
	 * <p>
	 * When application is setting this as the parameter type, Application need
	 * to pass {@link PlannerSessionConfig} object as the corresponding value
	 * for it.
	 */
	public static final int SESSION_CONFIGURATION = 22;

	/**
	 * Constant to indicate the Session control data.
	 * <p>
	 * When application is setting this as the parameter type, Application need
	 * to pass {@link PlannerSessionControlData} object as the corresponding
	 * value for it.
	 */
	public static final int SESSION_CONTROL_DATA = 23;

	/**
	 * Constant to indicate the IP event information for booking of an event for
	 * download.(PDL use case)
	 * <p>
	 * When application is setting this as the parameter type, Application need
	 * to pass {@link IPEvent} object as the corresponding value for it.
	 */
	public static final int IP_EVENT_INFORMATION = 24;

	/**
	 * Constant to indicate the purchase data for booking of already purchased
	 * event.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Purchase} object as the corresponding value for it and Purchase
	 * object must be having all valid PPV data.
	 * 
	 */
	public static final int PURCHASE_INFO = 25;

	/**
	 * Constant to indicate the DVBEvent information for booking of a DVB Event
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link DVBEvent} object as the corresponding value for it.
	 */
	public static final int DVB_EVENT_INFORMATION = 26;

	/**
	 * Constant to indicate the folder
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Folder} object as the corresponding value for it. This property is
	 * used to set the folder under which the events will be presented.
	 * </p>
	 */
	public static final int FOLDER = 27;

	/* Value 28 is reserved for service information */

	/**
	 * Constant to indicate if the reminder type is auto tune reminder.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Boolean} object as the corresponding value for it.Boolean object
	 * must be true to specify that auto tune option is required.
	 */
	public static final int AUTO_TUNE_OPTION = 29;

	/**
	 * Constant to indicate collection title. This parameter type will be
	 * relevant only for Series / Recurrence TBR booking.
	 * <p>
	 * When application is setting this as parameter type they need to pass
	 * {@link String} object as corresponding value for it. This property is
	 * used to set title of the collection.
	 */
	public static final int COLLECTION_TITLE = 30;

	/**
	 * Constant to indicate max allowed recorded events under a collection.This
	 * parameter type will be relevant only for Series / Recurrence TBR booking.
	 * <p>
	 * When application is setting this as parameter type they need to pass
	 * {@link Integer} object as corresponding value for it. This property is
	 * used to set the maximum number of episodes stored onto the disk for given
	 * collection.
	 */
	public static final int COLLECTION_MAX_RECORDED_EVENTS = 31;

	/**
	 * Constant to indicate purchase auxiliary data associated with Head End
	 * Purchase.
	 * <p>
	 * 
	 * When application is setting this as the parameter type, they need to pass
	 * {@link PurchaseAuxiliaryData} object as the corresponding value for it.
	 */
	public static final int PURCHASE_AUX_DATA = 32;

	/**
	 * Constant to indicate if the reminder has been accepted by the
	 * application.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Boolean} object as the corresponding value for it.Boolean object
	 * must be true to specify that reminder has been accepted. Boolean false
	 * has no effect
	 */
	public static final int REMINDER_ACCEPTED = 39;

	/**
	 * Constant to indicate what kind of data to be fetched.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Integer} object as the corresponding value for it and Integer
	 * object must be having valid data type i.e. one among
	 * {@link PlannerParam.FetchDataType}.
	 * </p>
	 */
	public static final int FETCH_DATA_TYPE = 40;

	/**
	 * Constant to indicate disk partition type.
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link Integer} object as the corresponding value for it and Integer
	 * object must be having valid Partition type i.e. one among
	 * {@link PlannerParam.DiskPartitionType}.
	 * </p>
	 */
	public static final int DISK_PARTITION_TYPE = 41;

	/*
	 * Below constants are specific to Engine and not mapped to PPM parameter
	 * type.If application passes purchase options than engine need to map it to
	 * expected purchase info by PPM
	 */
	/**
	 * <p>
	 * When application is setting this as the parameter type, they need to pass
	 * {@link PurchaseOption} object as the corresponding value for it and
	 * PurchaseOption object must be having all valid PPV data.
	 */
	public static final int PURCHASE_OPTIONS = 501;

	/**
	 * Constant to indicate purchase type for PPV booking.
	 * <p>
	 * 
	 * When application is setting this as the parameter type, they need to pass
	 * PPVType as the corresponding value for it.
	 */
	public static final int PPV_TYPE = 502;

}
