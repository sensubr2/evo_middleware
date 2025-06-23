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
 *  File Name           :  PlannerUpdateEvent.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface class for all Planner update notification information.
 *
 ******************************************************************************/
package com.nds.epg.ppm;

/**
 * <code>PlannerUpdateEvent</code> is used to notify the update in planner
 * event.
 * 
 * <p>
 * This interface provides application to get the update type,locator & changed
 * property.
 * </p>
 * 
 * @see PlannerManager#addPlannerEventListener(int, PlannerEventListener)
 * @see PlannerEventListener#onPlannerEvent(PlannerEvent)
 */

public interface PlannerUpdateEvent extends PlannerEvent {

	/*
	 * Planner update event notification type NONE.
	 */
	/* Define and use it in Impl class. No need to expose it to EPG */
	// public static final int PLANNER_UPDATE_EVENT_TYPE_NONE = 0;
	/**
	 * Planner update event notification if an event is booked
	 */
	public static final int PLANNER_UPDATE_EVENT_TYPE_BOOKED = 1;

	/**
	 * Planner update event notification if an event is canceled
	 */
	public static final int PLANNER_UPDATE_EVENT_TYPE_CANCELLED = 2;

	/**
	 * Planner update event notification if an event updated [Property update]
	 */
	public static final int PLANNER_UPDATE_EVENT_TYPE_UPDATED = 3;

	/**
	 * Constant to indicate the change in start time which cause the planner
	 * update event with event type {@link #PLANNER_UPDATE_EVENT_TYPE_UPDATED}.
	 */
	public static final int PLANNER_PROPERTY_CHANGE_TYPE_START_TIME = 1;
	/**
	 * Constant to indicate the change in duration which cause the planner
	 * update event with event type {@link #PLANNER_UPDATE_EVENT_TYPE_UPDATED}.
	 */
	public static final int PLANNER_PROPERTY_CHANGE_TYPE_DURATION = 2;

	/**
	 * Constant to indicate the change in keep property which cause the planner
	 * update event with event type {@link #PLANNER_UPDATE_EVENT_TYPE_UPDATED}.
	 */
	public static final int PLANNER_PROPERTY_CHANGE_TYPE_KEEP_FLAG = 3;

	/**
	 * Constant to indicate the transcode booking status which cause the planner
	 * update event with event type {@link #PLANNER_UPDATE_EVENT_TYPE_UPDATED}.
	 */
	public static final int PLANNER_PROPERTY_TRANSCODE_BOOKING_STATUS = 4;

	/**
	 * Constant to indicate event is being transferred which cause the planner
	 * update event with event type {@link #PLANNER_UPDATE_EVENT_TYPE_UPDATED}.
	 */
	public static final int PLANNER_PROPERTY_IS_BEING_TRANSFERRED = 5;

	/**
	 * Constant to indicate the total transfer count which cause the planner
	 * update event with event type {@link #PLANNER_UPDATE_EVENT_TYPE_UPDATED}.
	 */
	public static final int PLANNER_PROPERTY_TOTAL_TRANSFER_COUNT = 6;

	/**
	 * Constant to indicate that transcoding failed which cause the planner
	 * update event with event type {@link #PLANNER_UPDATE_EVENT_TYPE_UPDATED}.
	 */
	public static final int PLANNER_PROPERTY_TRANSCODING_FAILED = 7;

	/**
	 * Method to get the planner update event type.<br>
	 * planner update event could be because of event booked ,canceled or
	 * updated.
	 * 
	 * @return This method will return one of the update event type i.e
	 *         {@link #PLANNER_UPDATE_EVENT_TYPE_BOOKED},
	 *         {@link #PLANNER_UPDATE_EVENT_TYPE_CANCELLED},
	 *         {@link #PLANNER_UPDATE_EVENT_TYPE_UPDATED}
	 */
	public int getEventType();

	/**
	 * Method to get the booking type is case of planner update event for type
	 * {@link #PLANNER_UPDATE_EVENT_TYPE_BOOKED} &
	 * {@link #PLANNER_UPDATE_EVENT_TYPE_CANCELLED}.<br>
	 * 
	 * @return {@link PlannerParam.BookingType}
	 */
	public int getBookingType();

	/**
	 * Method to get the changed property type is case of planner update event
	 * for type {@link #PLANNER_UPDATE_EVENT_TYPE_UPDATED} .<br>
	 * 
	 * @return {@link #PLANNER_PROPERTY_CHANGE_TYPE_START_TIME} or
	 *         {@link #PLANNER_PROPERTY_CHANGE_TYPE_DURATION} or
	 *         {@link #PLANNER_PROPERTY_CHANGE_TYPE_KEEP_FLAG} or
	 *         {@link #PLANNER_PROPERTY_TRANSCODE_BOOKING_STATUS} or
	 *         {@link #PLANNER_PROPERTY_IS_BEING_TRANSFERRED} or
	 *         {@link #PLANNER_PROPERTY_TOTAL_TRANSFER_COUNT} or
	 *         {@link #PLANNER_PROPERTY_TRANSCODING_FAILED}.
	 */
	public int getChangedProperty();
	
	/**
	* Method to get the booking strategy in case of planner update event for type
	* {@link #PLANNER_UPDATE_EVENT_TYPE_BOOKED} &
	* {@link #PLANNER_UPDATE_EVENT_TYPE_CANCELLED}.<br>
	* 
	 * @return {@link PlannerParam.BookingStrategy}
	*/
	public int getBookingStrategy();

	/**
	* Method to get the booking recurrence in case of planner update event for type
	* {@link #PLANNER_UPDATE_EVENT_TYPE_BOOKED} &
	* {@link #PLANNER_UPDATE_EVENT_TYPE_CANCELLED}.<br>
	* 
	 * @return {@link PlannerParam.BookingRecurrence}
	*/
	public int getBookingRecurrence();	
}
