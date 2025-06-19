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
 *  Task/Module Name    :  com.nds.epg.xtvsi									*
 *  File Name           :  CancelOption.java                           	*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   dipankard  $$Date:   Jun 04 2007 23:10:36  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.xtvsi;

/**
 * Interface provides the values of Cancel options of the Event.
 */

public interface CancelOption {

	/**
	 * Delete the event permantenly from disk including event information.
	 */
	public static int DELETE = 1;

	/**
	 * Delete the event MPEG content from disk with keeping event information as
	 * history.
	 */
	public static int USER_HISTORY = 2;

	/**
	 * User has interuppted the recording
	 */
	public static int USER_RECORD_SUSPEND = 3;

	/**
	 * Recording is stopped due to conflict
	 */
	public static int CONFLICTED_RECORD_SUSPEND = 4;

	/**
	 * Delete the event MPEG content from disk with keeping event information as
	 * conflicted.
	 */
	public static int CONFLICTED_HISTORY = 5;

	/**
	 * Delete the event & allow the XPUSH engine to rebook the future item
	 */
	public static int CONFLICTED_DELETE = 6;
	
	/**
	 * Delete all the episodes of the Series
	 */
	public static int DELETE_ALL_EPISODES = 7;
	
	/**
	 * Delete all the episodes and retain the already recorded episodes on disk
	 */
	public static int DELETE_ALL_EPISODES_RETAIN_RECORDED = 8;
	
	/**
	 * Delete all the recorded episodes of the series on disk and retain the
	 * sign up
	 */
	public static int DELETE_ALL_RECORDED_RETAIN_EPISODES = 9;
	/**
	 * Delete all the episodes of the series and retain the
	 * sign up and the already recorded episodes on disk
	 */
	public static int DELETE_ALL_EPISODES_RETAIN_RECORDED_AND_SIGNUP = 10;

	/**
	 * Delete stream & meta data files but Retain catalog entry.
	 */
	public static int ARCHIVE_STREAM_CONTENT = 16;

	/**
	 * This indicates the Invalid value for the deletion preference.
	 */
	public static final int DELETION_PREF_TYPE_INVALID = 0;

	/**
	 * This indicates to use series id during deletion of recorded events.
	 */
	public static final int DELETION_PREF_TYPE_SERIES = 1;

	/**
	 * This indicates to use signup id during deletion of recorded events
	 */
	public static final int DELETION_PREF_TYPE_SIGNUP = 2;
	
	/**
	 * This indicates to use pdl group id during deletion of pdl events
	 */
	public static final int DELETION_PREF_TYPE_PDL_GROUP = 3;
	

	/**
	 * Sets the deletion type <br>
	 * This takes the values of com.nds.epg.xtvsi.CancelOption.
	 * 
	 * @param deleteType
	 *            takes the values of {@link CancelOption}
	 * 
	 * @throws IllegalArgumentException
	 *             If deleteType value passed is lesser than
	 *             {@link CancelOption#DELETE} or greater than
	 *             {@link CancelOption#DELETE_ALL_RECORDED_RETAIN_EPISODES}
	 */
	public void setDeleteType(int deleteType);

	/**
	 * Returns the deletion type.
	 * 
	 * @return deleteType Returns the values of {@link CancelOption}
	 */
	public int getDeleteType();

	/**
	 * Sets the Preference type whether to use Series Id or Signup Id during
	 * deletion of the recorded events
	 * 
	 * @param preference
	 *            this can be {@link #DELETION_PREF_TYPE_SERIES} or
	 *            {@link #DELETION_PREF_TYPE_SIGNUP} This is applicable only
	 *            when deletion types are {@link #DELETE_ALL_EPISODES},
	 *            {@link #DELETE_ALL_EPISODES_RETAIN_RECORDED},
	 *            {@link #DELETE_ALL_RECORDED_RETAIN_EPISODES} Default deletion
	 *            preference is {@link #DELETION_PREF_TYPE_SIGNUP}
	 * 
	 * @throws IllegalArgumentException
	 *             If preference value is other than
	 *             {@link #DELETION_PREF_TYPE_SERIES},
	 *             {@link #DELETION_PREF_TYPE_SIGNUP}
	 */
	public void setDeletionPreference(int preference);

	/**
	 * Gets the Preference type whether to use Series Id or Signup Id during
	 * deletion of the recorded events
	 * 
	 * @return preference this can be {@link #DELETION_PREF_TYPE_SERIES} or
	 *            {@link #DELETION_PREF_TYPE_SIGNUP}
	 */
	public int getDeletionPreference();

	/**
	 * This field indicates whether to consider Explicit Bookings during
	 * deletion of recorded events
	 * 
	 * @param isExplicit
	 *            true - If application is interested in deleting explicit
	 *            booking <br>
	 *            false - If application is not interested in deleting explicit
	 *            booking.<br>
	 *            Default value of this is false
	 */
	public void includeExplicitBooking(boolean isExplicit);

	/**
	 * This field indicates returns the Explicit Bookings Option set
	 * 
	 * @return explicitBooking true - If application is interested in deleting
	 *         explicit booking <br>
	 *            false - If application is not interested in deleting explicit
	 *            booking.
	 */
	public boolean getExplicitBookingOption();
	
	/**
	 * Get the target type set for booking cancellation
	 *
	 * @return the values of {@link XTVManager#TARGET_TYPE_LOCAL_PVR} or
	 *         {@link XTVManager#TARGET_TYPE_HOME_NETWORK_PVR}
	 */
	public abstract int getTargetType();

	/**
	 * Set the target type where the booking has to be canceled.
	 * 
	 * @param targetType
	 *            can be either {@link XTVManager#TARGET_TYPE_LOCAL_PVR} or
	 *            {@link XTVManager#TARGET_TYPE_HOME_NETWORK_PVR}
	 *
	 * @throws IllegalArgumentException
	 *             if targetType other than
	 *             {@link XTVManager#TARGET_TYPE_LOCAL_PVR} or
	 *             {@link XTVManager#TARGET_TYPE_HOME_NETWORK_PVR}
	 */
	public abstract void setTargetType(int targetType);
}
