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
 *  Project Name        :  Unified Planner update
 *  Task/Module Name    :  com.nds.epg.ppm
 *  File Name           :  IPlannerManagerConstants.java
 *  Author              :  Jatinder Pal
 *  Originated          :  Interface for all kind of planner update constants
 *  
 ******************************************************************************/
package com.nds.epg.ppm;

public interface IPlannerManagerConstants {

	/**
	 * Mask can be used to add the planner event listener using
	 * {@link PlannerUpdateManager#addPlannerEventListener(int, PlannerEventListener)}
	 * to get the booking notification[i.e.
	 * {@link PlannerUpdateEvent#PLANNER_UPDATE_EVENT_TYPE_BOOKED}].
	 */
	public static final int PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK = 0X0001;

	/**
	 * Mask can be used to add the planner event listener using
	 * {@link PlannerUpdateManager#addPlannerEventListener(int, PlannerEventListener)}
	 * to get the planner event cancellation notification[i.e.
	 * {@link PlannerUpdateEvent#PLANNER_UPDATE_EVENT_TYPE_CANCELLED}].
	 */
	public static final int PLANNER_EVENT_UPDATE_NOTIFY_CANCELLED_MASK = 0X0002;

	/**
	 * Mask can be used to add the planner event listener using
	 * {@link PlannerUpdateManager#addPlannerEventListener(int, PlannerEventListener)}
	 * to get the planner event Update(property change) notification [i.e.
	 * {@link PlannerUpdateEvent#PLANNER_UPDATE_EVENT_TYPE_UPDATED}].
	 */
	public static final int PLANNER_EVENT_UPDATE_NOTIFY_CHANGE_MASK = 0X0004;

	/**
	 * Mask can be used to add the planner event listener using
	 * {@link PlannerUpdateManager#addPlannerEventListener(int, PlannerEventListener)}
	 * to get record notifications [i.e. {@link PlannerRecordEvent}]
	 */
	public static final int PLANNER_EVENT_NOTIFY_RECORD_MASK = 0X0008;

	/**
	 * Mask can be used to add the planner event listener using
	 * {@link PlannerUpdateManager#addPlannerEventListener(int, PlannerEventListener)}
	 * to get reminder related notifications [i.e. {@link PlannerReminderEvent}]
	 */
	public static final int PLANNER_EVENT_NOTIFY_REMINDER_MASK = 0X0010;

	/**
	 * Mask can be used to add the planner event listener using
	 * {@link PlannerUpdateManager#addPlannerEventListener(int, PlannerEventListener)}
	 * to get content session status related notifications [i.e.
	 * {@link PlannerSessionEvent}]
	 */
	public static final int PLANNER_EVENT_NOTIFY_SESSION_STATUS_MASK = 0X0020;

	/**
	 * Mask can be used to add the planner event listener using
	 * {@link PlannerUpdateManager#addPlannerEventListener(int, PlannerEventListener)}
	 * to get all planner related notification. [i.e]: <li>
	 * {@link PlannerUpdateEvent}</li> <li>{@link PlannerRecordEvent}</li> <li>
	 * {@link PlannerReminderEvent}</li> <li>{@link PlannerSessionEvent}</li>
	 */
	public static final int PLANNER_EVENT_NOTIFY_ALL_MASK = 0XFFFF;

}
