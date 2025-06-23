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
 *  Task/Module Name    :  com.nds.epg.xtvsi.rcm								*
 *  File Name           :  QueryType.java                   				    *
 *  Author              :  Satish Ambati                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various xtv system	     	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.2  $$Author:   satisha  $$Date:   May 14 2007 14:10:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi.rcm;

/**
 * <p>
 * <code>QueryType</code> is an interface represents the Query type.
 * </p>
 * 
 * <p>
 * <code>QueryType</code> is an interface used while getting the Conflict
 * event lists.
 * </p>
 */

public interface QueryType {

	/**
	 * Related to predicted tuner conflict when an event is booked for RECORD.
	 * <p>
	 * This Query type has to be used to get all overlapping events booked for
	 * RECORD with the conflicting booking.
	 * </p>
	 */
	public static final int BOOKING_CONFLICTING_RECORDINGS = 1;

	/**
	 * Related to predicted tuner conflict when an event is booked for REMIND.
	 * <p>
	 * This Query type has to be used to get all overlapping events with the
	 * conflicting event.
	 * </p>
	 */
	public static final int BOOKING_CONFLICTING_REMINDERS = 2;

	/**
	 * Related to predicted tuner conflict when an event is booked for REMIND.
	 * <p>
	 * This Query type has to be used to get the events that have same starting
	 * time and booked for REMIND
	 * </p>
	 */
	public static final int BOOKING_CONFLICTING_SAME_START_TIME_REMINDERS = 3;

	/**
	 * Related to Disk immediate conflict only.
	 * <p>
	 * This Query type has to be used to get the lowest priority recording on
	 * disk to be deleted in order to continue the current recordings.
	 * </p>
	 */
	public static final int DISK_RECORDED_SINGLE_EVENT = 4;

	/**
	 * Related to Disk immediate conflict only.
	 * <p>
	 * This Query type has to be used to get the lowest priority sufficient
	 * recordings set on disk to be deleted in order to make enough space to
	 * continue the current recordings.
	 * </p>
	 * 
	 * <p>
	 * This Query type can used when the deletion mode is set to WARNING.
	 * </p>
	 */
	public static final int DISK_RECORDED_SUFFICIENT_SET = 5;

	/**
	 * Related to Tuner immediate conflict only.
	 * <p>
	 * All the Recordings that are affecting and LIVE involved in the conflict
	 * will be included in the list.
	 * </p>
	 */
	public static final int MONITORING_AFFECTING_SET = 6;

	/**
	 * Related to predicted tuner conflict when an event is booked for RECORD.
	 * <p>
	 * This Query type has to be used to get lowest priority set of events
	 * booked for RECORD that if cancelled will resolve the conflict.
	 * </p>
	 */
	public static final int BOOKING_CONFLICTING_SUFFICIENT_SET = 8;

	/**
	 * Related to Disk immediate conflict only.
	 * <p>
	 * The query offers a set of recorded events for deletion which will free
	 * enough space on the target quota to the recording to be saved.
	 * </p>
	 * <b>Note:</b> This query type is applicable only for conflicts type of
	 * {@link ConflictType#DISK_SAVE}
	 */
	public static final int DISK_QUOTA_FREE_FOR_SAVE_OFFER = 9;
}
