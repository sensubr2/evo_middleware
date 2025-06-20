/****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Unified planner update
 *  Task/Module Name    :  com.nds.core.epg.xtvsi.plannerupdateproxy
 *  File Name           :  XTVReminderNotificationHandler.java
 *  Author              :  Jatinder Pal
 *  Originated          :  For handling XTV SI Reminder Events(REMIND/TUNE)
 *
 ******************************************************************************/
package com.nds.core.epg.xtvsi.plannerupdateproxy;

import com.nds.core.epg.xtvsi.plannerupdateproxy.XTVPlannerUpdateManagerImpl.PlannerEventListenerListProvider;
import com.nds.core.epg.xtvsi.plannerupdateproxy.XTVPlannerUpdateManagerImpl.PlannerEventListenerStatus;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.ppm.IPlannerManagerConstants;
import com.nds.epg.ppm.PlannerReminderEvent;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.ReminderListener;
import com.nds.epg.xtvsi.XTVManager;

/**
 * The Class XTVReminderNotificationHandler, listens for XTV reminder events
 * (REMIND/TUNE) and notifying to application listeners in form of unified
 * planner record event <code>PlannerReminderEvent</code>
 */
class XTVReminderNotificationHandler extends XTVNotificationHandler
		implements ReminderListener {

	/** The is registered. */
	private boolean isRegistered = false;

	/**
	 * Instantiates a new xTV reminder notification handler.
	 * 
	 * @param listProvider
	 *            the list provider
	 */
	XTVReminderNotificationHandler(PlannerEventListenerListProvider listProvider) {
		super(listProvider);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.core.epg.xtvsi.plannerupdateproxy.XTVNotificationHandler#register
	 * register only if Reminder mask is passed and not alreafy registered.
	 * (int)
	 */
	void register(int plannerNotificationMask) {
		if (!isRegistered
				&& isMaskAvailable(
						plannerNotificationMask,
						IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_REMINDER_MASK)) {
			try {
				XTVManager.getInstance().registerReminderListener(this);
				isRegistered = true;
			} catch (InvalidParameterException e) {
				throw new IllegalArgumentException(
						"Registering with XTV manager fails");
			}
		}
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.core.epg.xtvsi.plannerupdateproxy.XTVNotificationHandler#deregister
	 * Deregister only if no one is listening to reminder callback and already registered/
	 * (int)
	 */
	void deregister(int plannerNotificationMask) {
		if (isRegistered
				&& isMaskAvailable(
						plannerNotificationMask,
						IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_REMINDER_MASK)
				&& !isReminderMaskInRegisteredList()) {
			try {
				XTVManager.getInstance().deRegisterReminderListener(this);
				isRegistered = false;
			} catch (InvalidParameterException e) {
				throw new IllegalArgumentException(
						"Deregistering with XTV manager fails");
			}
		}
	}

	/**
	 * Checks if is reminder mask in registered list.
	 * 
	 * @return true, if is reminder mask in registered list
	 */
	private boolean isReminderMaskInRegisteredList() {
		boolean isAvailable = false;
		PlannerEventListenerStatus[] list = listProvider
				.getPlannerEventListnerList();
		int list_length = (list == null) ? 0 : list.length;
		for (int i = 0; i < list_length; i++) {
			if (isMaskAvailable(list[i].plannerNotificationMask,
					IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_REMINDER_MASK)) {
				isAvailable = true;
				break;
			}
		}
		return isAvailable;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.xtvsi.ReminderListener#reminderNotification(com.nds.epg.si
	 * .event.EventLocator, int)
	 */
	public void reminderNotification(EventLocator eventLocator,
			int notificationType) {
		int plannerNotificationType = XTVReminderNotificationMapper
				.getRemindNotificationType(notificationType);
		PlannerEventListenerStatus[] list = listProvider
				.getPlannerEventListnerList();
		int list_length = (list == null) ? 0 : list.length;
		PlannerReminderEvent remindEvent = new PlannerReminderEventImpl(
				eventLocator, plannerNotificationType);
		for (int i = 0; i < list_length; i++) {
			if (isMaskAvailable(list[i].plannerNotificationMask,
					IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_REMINDER_MASK)) {
				list[i].plannerEventListener.onPlannerEvent(remindEvent);
			}
		}
	}
}
