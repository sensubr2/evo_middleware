/* **************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  PPM
 *  Task/Module Name    :  com.nds.epg.ppm
 *  File Name           :  PlannerEventListener.java
 *  Author              :  SHIV KEDIA
 *  Originated          :  Interface for receiving different types of planner events
 *  
 ******************************************************************************/
package com.nds.epg.ppm;

/**
 * <P>
 * <B>1 Add <code>PlannerEventListener</code> interface to receive the event
 * notification which was booked for reminder.</B> <br>
 * </br>
 * <li>Application will get notification with the registered reminder listener
 * using
 * {@link PlannerManager#addPlannerEventListener(int, PlannerEventListener)}
 * <li>On receiving the call-back, application need to get the event locator &
 * notification type using {@link PlannerEvent#getLocator()} &
 * {@link PlannerReminderEvent#getNotificationType()}.
 * <li>Application can remove the reminder lister using
 * {@link PlannerManager#removePlannerEventListener(int, PlannerEventListener)}
 * when no more reminder notification are required.</li>
 * <li><Note><B>See also</B> {@link PlannerReminderEvent} and
 * {@link PlannerManager#PLANNER_EVENT_NOTIFY_REMINDER_MASK}
 * </P>
 * <br>
 * <P>
 * <B>2 Add <code>PlannerEventListener</code> interface to receive the event
 * notification which was booked for record.</B> <br>
 * </br>
 * <li>Application will get notification with the registered record listener
 * using
 * {@link PlannerManager#addPlannerEventListener(int, PlannerEventListener)}
 * <li>On receiving the call-back, application need to get the event locator,
 * notification type & record reason code object via
 * {@link PlannerEvent#getLocator()},
 * {@link PlannerRecordEvent#getNotificationType()} &
 * {@link PlannerRecordEvent#getRecordReasonCode()}.
 * <li>Application can remove the reminder lister using
 * {@link PlannerManager#removePlannerEventListener(int, PlannerEventListener)}
 * when no more record notification are required.</li>
 * <li><Note><B>See also</B> {@link PlannerRecordEvent}and
 * {@link PlannerManager#PLANNER_EVENT_NOTIFY_RECORD_MASK}
 * </P>
 * <br>
 * <P>
 * <B>3 Add <code>PlannerEventListener</code> interface to receive the event
 * notification for event booked, cancelled or property updated.</B> <br>
 * </br>
 * <li>Application will get notification with the registered reminder listener
 * using
 * {@link PlannerManager#addPlannerEventListener(int, PlannerEventListener)}
 * 
 * <li>On receiving the call-back, application need to get the booking type and
 * changed property via {@link PlannerUpdateEvent#getBookingType()} and
 * {@link PlannerUpdateEvent#getChangedProperty()} <br>
 * <li>Application can remove the update lister using
 * {@link PlannerManager#removePlannerEventListener(int, PlannerEventListener)}
 * when no more update notification are required.
 * <li><Note><B>See also</B> {@link PlannerUpdateEvent},
 * {@link PlannerManager#PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK},
 * {@link PlannerManager#PLANNER_EVENT_UPDATE_NOTIFY_CANCELLED_MASK} and
 * {@link PlannerManager#PLANNER_EVENT_UPDATE_NOTIFY_CHANGE_MASK}
 * </P>
 * <br>
 * <P>
 * <B>4 Add <code>PlannerEventListener</code> interface to receive the event
 * notification for session status.</B> <br>
 * <li>Application will get notification with the registered session status
 * listener using
 * {@link PlannerManager#addPlannerEventListener(int, PlannerEventListener)}
 * 
 * <li>On receiving the call-back, application need to get the event locator,
 * session type and session notification reason using
 * {@link PlannerEvent#getLocator()},
 * {@link PlannerSessionEvent#getSessionType()} and
 * {@link PlannerSessionEvent#getSessionNotificationReason()}.
 * <li>Application can remove the session status listener lister using
 * {@link PlannerManager#removePlannerEventListener(int, PlannerEventListener)}
 * when no more session status notification are required.
 * 
 * <li><Note><B>See also</B> {@link PlannerSessionEvent} and
 * {@link PlannerManager#PLANNER_EVENT_NOTIFY_SESSION_STATUS_MASK}
 */
public interface PlannerEventListener {
	/**
	 * 
	 * Call-back method that notifies application with the planner event
	 * 
	 * @param plannerEvent
	 *            {@link PlannerEvent}
	 */
	void onPlannerEvent(PlannerEvent plannerEvent);
}