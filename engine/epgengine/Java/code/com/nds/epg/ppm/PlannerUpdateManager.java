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
 *  Project Name        :  Unified Planner update manager
 *  Task/Module Name    :  com.nds.epg.ppm
 *  File Name           :  PlannerUpdateManager.java
 *  Author              :  Jatinder Pal
 *  Originated          :  Manager class for notifying the unified planner updates.
 *
 ******************************************************************************/
package com.nds.epg.ppm;

/**
 * <code>PlannerUpdateManager</code> is a singleton manager class to notify
 * unified record/remind/property <code>PlannerEvent</code> for application.
 * <p>
 * After introduction of PPM feature, EPG Engine has to introduce new Record and
 * Update listeners from PPM module. But there is a legacy Record and Update
 * listeners from xtvsi package of Engine. As EPG code is common for legacy and
 * PPM feature, in EPGEngine introduced a new interface which will be common for
 * legacy and PPM. Based on the enabled FD(PPM/XTVSI) corresponding
 * implementation will be used.
 * </p>
 * 
 * <strong>For example:</strong> <br>
 * If application wants o listen recorded events then application has to
 * register listener with <code>PlannerUpdateManager</code> in following manner.
 * </br>
 * <ol>
 * <li>Create Planner update manager instance using
 * {@link PlannerUpdateManager#getInstance()}</li>
 * 
 * <li>Add the record listener using mask
 * {@link IPlannerManagerConstants#PLANNER_EVENT_NOTIFY_RECORD_MASK} and API
 * {@link PlannerUpdateManager#addPlannerEventListener(int, PlannerEventListener)}
 * </li>
 * 
 * <li>Add the planner update listener using mask
 * {@link IPlannerManagerConstants#PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK} or
 * {@link IPlannerManagerConstants#PLANNER_EVENT_UPDATE_NOTIFY_CANCELLED_MASK}
 * or {@link IPlannerManagerConstants#PLANNER_EVENT_UPDATE_NOTIFY_CHANGE_MASK}
 * and API
 * {@link PlannerUpdateManager#addPlannerEventListener(int, PlannerEventListener)}
 * </li>
 * 
 * <li>Add the reminder listener using the mask
 * {@link IPlannerManagerConstants#PLANNER_EVENT_NOTIFY_REMINDER_MASK} and API
 * {@link PlannerUpdateManager#addPlannerEventListener(int, PlannerEventListener)}
 * </li>
 * 
 * <li>On any planner update application will receive notification via
 * {@link PlannerEventListener#onPlannerEvent(PlannerEvent)} as
 * {@link PlannerUpdateEvent}</li>
 * <li>On any schedule recording status update application will receive
 * notification via {@link PlannerEventListener#onPlannerEvent(PlannerEvent)} as
 * {@link PlannerRecordEvent}</li>
 * <li>On any reminder notification application will receive notification via
 * {@link PlannerEventListener#onPlannerEvent(PlannerEvent)} as
 * {@link PlannerReminderEvent}</li>
 * </ol>
 * 
 * <p>
 * <B>Code Snippet:</B>
 * 
 * <pre>
 * *** <B>Listening planner update events in EPG screen</B> *******
 *  public class BannerScreen implements PlannerEventListener {
 * 	
 *      // <B> Create planner manager instance and register all listener</B>
 * 		PlannerUpdateManager pUpdateManager = PlannerUpdateManager.getInstance();
 * 
 *      pUpdateManager.addPlannerEventListener(
 *              IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK, this);
 *      pManager.addPlannerEventListener(
 *              IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_RECORD_MASK, this);
 *              
 *  	public void onPlannerEvent(PlannerEvent plannerEvent) {
 *      	// Handle planner events such as reminder, record etc
 * 		}
 * 	}
 * 
 * </pre>
 * 
 * </p>
 */
public abstract class PlannerUpdateManager {

	private static PlannerUpdateManager instance;

	protected PlannerUpdateManager() {
		/* singleton so making constructor protected */
	}

	public static PlannerUpdateManager getInstance() {

		//[FEATURE_UNIFIED_PLANNER_SUPPORT_START]//
		if (instance == null) {
			instance = new com.nds.core.epg.ppm.plannerupdateproxy.PlannerUpdateManagerImpl();
		}
		//[FEATURE_UNIFIED_PLANNER_SUPPORT_END]//

		/*
		 * Only if PPM disabled, getting the instance of XTVPlannerUpdateManager
		 * to listen XTV SI events
		 */
		if (instance == null) {
			instance = new com.nds.core.epg.xtvsi.plannerupdateproxy.XTVPlannerUpdateManagerImpl();
		}

		return instance;
	}

	/**
	 * Method to add the listener for planner event notifications.
	 * 
	 * @param plannerNotificationMask
	 *            <li>
	 *            {@link #PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK} or <li>
	 *            {@link #PLANNER_EVENT_UPDATE_NOTIFY_CANCELLED_MASK} or <li>
	 *            {@link #PLANNER_EVENT_UPDATE_NOTIFY_CHANGE_MASK} or <li>
	 *            {@link #PLANNER_EVENT_NOTIFY_RECORD_MASK} or <li>
	 *            {@link #PLANNER_EVENT_NOTIFY_REMINDER_MASK} or <li>
	 *            {@link #PLANNER_EVENT_NOTIFY_SESSION_STATUS_MASK} or <li>
	 *            {@link #PLANNER_EVENT_NOTIFY_ALL_MASK}
	 *            <p>
	 * @param listener
	 *            : {@link PlannerEventListener}
	 * @throws IllegalArgumentException
	 *             Invalid input mask.[Other than above listed
	 *             plannerNotificationMask] or if listener object is null.
	 */
	public abstract void addPlannerEventListener(int plannerNotificationMask,
			PlannerEventListener listener);

	/**
	 * Method to remove the planner event listener when planner notification are
	 * no more required.
	 * 
	 * @param plannerNotificationMask
	 *            <li>
	 *            {@link #PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK} or <li>
	 *            {@link #PLANNER_EVENT_UPDATE_NOTIFY_CANCELLED_MASK} or <li>
	 *            {@link #PLANNER_EVENT_UPDATE_NOTIFY_CHANGE_MASK} or <li>
	 *            {@link #PLANNER_EVENT_NOTIFY_RECORD_MASK} or <li>
	 *            {@link #PLANNER_EVENT_NOTIFY_REMINDER_MASK} or <li>
	 *            {@link #PLANNER_EVENT_NOTIFY_SESSION_STATUS_MASK} or <li>
	 *            {@link #PLANNER_EVENT_NOTIFY_ALL_MASK}
	 *            <p>
	 * @param listener
	 *            : {@link PlannerEventListener}
	 * @throws IllegalArgumentException
	 *             Invalid input mask.[Other than above listed
	 *             plannerNotificationMask] Or if listener object is null.
	 */
	public abstract void removePlannerEventListener(
			int plannerNotificationMask, PlannerEventListener listener);

}
