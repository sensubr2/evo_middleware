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
 *  File Name           :  XTVUpdateNotificationHandler.java
 *  Author              :  Jatinder Pal
 *  Originated          :  For handling XTV SI Update Events(BOOKED/CANCELLED/UPDATED)
 *
 ******************************************************************************/
package com.nds.core.epg.xtvsi.plannerupdateproxy;

import com.nds.core.epg.xtvsi.plannerupdateproxy.XTVPlannerUpdateManagerImpl.PlannerEventListenerListProvider;
import com.nds.core.epg.xtvsi.plannerupdateproxy.XTVPlannerUpdateManagerImpl.PlannerEventListenerStatus;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.ppm.IPlannerManagerConstants;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVManager;

/**
 * The Class XTVUpdateNotificationHandler, listens for XTV update events
 * (BOOKED/CANCELLED/UPDATED) and notifying to application listeners in form of
 * unified planner event <code>PlannerUpdateEvent</code>
 */
class XTVUpdateNotificationHandler extends XTVNotificationHandler implements
		XTVEventListener {
	/* To maintain the update events listening status with XTVManager */
	private boolean isRegistered = false;

	XTVUpdateNotificationHandler(PlannerEventListenerListProvider listProvider) {
		super(listProvider);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.xtvsi.XTVEventListener#xtvEventNotification(com.nds.epg.si
	 * .event.EventLocator, int, int)
	 */
	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		PlannerEventListenerStatus[] listenerStatus = listProvider
				.getPlannerEventListnerList();
		int eventType = XTVUpdateNotificationMapper
				.getPlannerUpdateEventType(type);
		int bookingtType = XTVUpdateNotificationMapper.getEventBookingType(
				type, eventPropertyType);
		int changedProp = XTVUpdateNotificationMapper.getChangedPropertyType(
				type, eventPropertyType);
		int bookingStrategy = XTVUpdateNotificationMapper
				.getEventBookingStrategy(type, eventPropertyType);
		int bookingRecurrence = XTVUpdateNotificationMapper
				.getEventBookingRecurrence(type, eventPropertyType);
		/*
		 * Creating unified planner update event with the XTV SI event
		 * information
		 */
		PlannerEvent updateEvent = new PlannerUpdateEventImpl(eventLocator,
				eventType, bookingtType, changedProp, bookingRecurrence,
				bookingStrategy);

		int size = listenerStatus == null ? 0 : listenerStatus.length;
		for (int i = 0; i < size; i++) {
			PlannerEventListenerStatus eventLisStatus = listenerStatus[i];
			int plrNotificationMask = XTVUpdateNotificationMapper
					.getPlannerNotificationMask(type);
			if (isMaskAvailable(eventLisStatus.plannerNotificationMask,
					plrNotificationMask)) {
				eventLisStatus.plannerEventListener.onPlannerEvent(updateEvent);
			}
		}
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.core.epg.xtvsi.plannerupdateproxy.XTVNotificationHandler#register
	 * (int)
	 */
	void register(int plannerNotificationMask) {
		/* Checks mask for registration */
		/* registering with XTVManager only if already not registered */
		if (!isRegistered && (isUpdateMaskAvailable(plannerNotificationMask))) {
			try {
				XTVManager.getInstance().registerXTVListener(
						XTVManager.XTV_NOTIFY_ALL_MASK, this);
				isRegistered = true;
			} catch (InvalidParameterException e) {
				throw new IllegalArgumentException();
			}
		}
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.core.epg.xtvsi.plannerupdateproxy.XTVNotificationHandler#deregister
	 * (int)
	 */
	void deregister(int plannerNotificationMask) {
		/* Checks mask for deregistration */
		if (isUpdateMaskAvailable(plannerNotificationMask)) {
			/* Deregistering with XTVManager only if no one listening */
			if (isRegistered && !isUpdateMaskInList()) {
				try {
					XTVManager.getInstance().deRegisterXTVListener(
							XTVManager.XTV_NOTIFY_ALL_MASK, this);
					isRegistered = false;
				} catch (InvalidParameterException e) {
					throw new IllegalArgumentException();
				}
			}
		}
	}

	/*
	 * Method to check anyone from listener list is listening for XTV I update
	 * events
	 */
	private boolean isUpdateMaskInList() {
		boolean isAvailable = false;
		PlannerEventListenerStatus[] status = listProvider
				.getPlannerEventListnerList();
		int size = (status == null) ? 0 : status.length;
		for (int i = 0; i < size; i++) {
			if (isUpdateMaskAvailable(status[i].plannerNotificationMask)) {
				isAvailable = true;
				break;
			}
		}
		return isAvailable;
	}

	private boolean isUpdateMaskAvailable(int mask1) {
		boolean isAvailable = false;

		if (isMaskAvailable(
				mask1,
				IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK)
				|| isMaskAvailable(
						mask1,
						IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_CANCELLED_MASK)
				|| isMaskAvailable(
						mask1,
						IPlannerManagerConstants.PLANNER_EVENT_UPDATE_NOTIFY_CHANGE_MASK)) {
			isAvailable = true;
		}
		return isAvailable;
	}

}
