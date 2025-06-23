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
 *  File Name           :  XTVRecordNotificationHandler.java
 *  Author              :  Jatinder Pal
 *  Originated          :  For handling XTV SI Recording Events(START/STOP/FAILED)
 *
 ******************************************************************************/
package com.nds.core.epg.xtvsi.plannerupdateproxy;

import com.nds.core.epg.xtvsi.plannerupdateproxy.XTVPlannerUpdateManagerImpl.PlannerEventListenerListProvider;
import com.nds.core.epg.xtvsi.plannerupdateproxy.XTVPlannerUpdateManagerImpl.PlannerEventListenerStatus;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.ppm.IPlannerManagerConstants;
import com.nds.epg.ppm.PlannerRecordEvent;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.XTVManager;

/**
 * The Class XTVRecordNotificationHandler, listens for XTV recording events
 * (START/STOP/FAILED) and notifying to application listeners in form of unified
 * planner record event <code>PlannerRecordEvent</code>
 */
class XTVRecordNotificationHandler extends XTVNotificationHandler implements
		RecordListener {

	/* To maintain the xtv record events listening status with XTVManager */
	private boolean isRegistered;

	XTVRecordNotificationHandler(PlannerEventListenerListProvider listProvider) {
		super(listProvider);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.xtvsi.RecordListener#recordNotification(com.nds.epg.si.event
	 * .EventLocator, int, int)
	 */
	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		PlannerEventListenerStatus[] statusListeners = listProvider
				.getPlannerEventListnerList();
		int plannerNotificationType = XTVRecordNotificationMapper
				.getRecordNotificationType(type);
		int reasonCode = XTVRecordNotificationMapper
				.getRecordReasonCode(reason);

		/*
		 * Creating unified planner update event with the XTV SI record event
		 * information
		 */
		PlannerRecordEvent recEvent = new PlannerRecordEventImpl(eventLocator,
				plannerNotificationType, reasonCode);

		int plrNotificationMask = IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_RECORD_MASK;
		for (int i = 0; i < statusListeners.length; i++) {
			PlannerEventListenerStatus eventLisStatus = statusListeners[i];
			if (isMaskAvailable(eventLisStatus.plannerNotificationMask,
					plrNotificationMask)) {
				eventLisStatus.plannerEventListener.onPlannerEvent(recEvent);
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

		/* registering with XTVManager only if already not registered */
		if (!isRegistered
				&& (isMaskAvailable(
						plannerNotificationMask,
						IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_RECORD_MASK))) {
			try {
				XTVManager.getInstance().registerRecordListener(this);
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
	 * (int)
	 */
	void deregister(int plannerNotificationMask) {

		if (isMaskAvailable(plannerNotificationMask,
				IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_RECORD_MASK)) {
			if (isRegistered && !isRecordMaskInList()) {
				try {
					XTVManager.getInstance().deRegisterRecordListener(this);
					isRegistered = false;
				} catch (InvalidParameterException e) {
					throw new IllegalArgumentException(
							"DeRegistering with XTV manager fails");
				}
			}
		} 
	}

	private boolean isRecordMaskInList() {
		boolean isAvailable = false;
		PlannerEventListenerStatus[] status = listProvider
				.getPlannerEventListnerList();

		int size = (status == null) ? 0 : status.length;
		/* Deregistering with XTVManager only if no one listening */
		for (int i = 0; i < size; i++) {
			if (isMaskAvailable(status[i].plannerNotificationMask,
					IPlannerManagerConstants.PLANNER_EVENT_NOTIFY_RECORD_MASK)) {
				isAvailable = true;
				break;
			}
		}
		return isAvailable;
	}

}
