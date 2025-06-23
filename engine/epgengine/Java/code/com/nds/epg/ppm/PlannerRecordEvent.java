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
 *  File Name           :  PlannerRecordEvent.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface class for all event record related notification.
 *
 ******************************************************************************/
package com.nds.epg.ppm;

/**
 * <code>PlannerRecordEvent</code> is used to notify the event record related
 * notification to application.
 * <p>
 * This interface provides application to get the record notification type &
 * locator .
 * </p>
 * 
 * @see <li>
 *      {@link PlannerManager#addPlannerEventListener(PlannerManager.PLANNER_EVENT_NOTIFY_RECORD_MASK, PlannerEventListener)}
 *      </li>
 * @see <li> {@link PlannerEventListener#onPlannerEvent(PlannerEvent)}</li>
 */
public interface PlannerRecordEvent extends PlannerEvent {

	/**
	 * Notification type record started.
	 */
	public static final int PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED = 1;
	/**
	 * Notification type record stopped.
	 */
	public static final int PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED = 2;
	/**
	 * Notification type record failed.
	 */
	public static final int PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED = 3;

	/**
	 * Method to get the record notification event type.<br>
	 * Record event could be because of event change is status which was booked
	 * for record.
	 * 
	 * @return This method will return one of the record notification type i.e
	 *         {@link #PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED} or
	 *         {@link #PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED}.
	 */
	public int getNotificationType();

	/**
	 * Method to get the record reason.
	 * 
	 * @return : {@link #RecordReasonCode}.
	 */
	public int getRecordReasonCode();
}