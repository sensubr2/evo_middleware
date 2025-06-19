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
 *  File Name           :  PlannerReminderEvent.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface class for all event reminder notification.
 *
 ******************************************************************************/
package com.nds.epg.ppm;

/**
 * <code>PlannerReminderEvent</code> is used to notify the event reminder
 * notification to application.
 * <p>
 * This interface provides application to get the notification type & locator .
 * </p>
 * 
 * @see PlannerManager#addPlannerEventListener(int, PlannerEventListener)
 * @see PlannerEventListener#onPlannerEvent(PlannerEvent)
 */
public interface PlannerReminderEvent extends PlannerEvent {
	/**
	 * Notification type indicate that event is booked for reminder.
	 */
	public static final int PLANNER_REMINDER_NOTIFICATION_TYPE_REMINDER = 1;
	/**
	 * Notification type indicate that event is booked for auto tune reminder.
	 */
	public static final int PLANNER_REMINDER_NOTIFICATION_TYPE_AUTO_TUNE = 2;

	/**
	 * Method to get the reminder notification event type.<br>
	 * Reminder event could be because of event booked for reminder is expired.
	 * 
	 * @return This method will return one of the reminder notification type i.e
	 *         {@link #PLANNER_REMINDER_NOTIFICATION_TYPE_REMINDER} &
	 *         {@link #PLANNER_REMINDER_NOTIFICATION_TYPE_AUTO_TUNE}.
	 */
	public int getNotificationType();

}