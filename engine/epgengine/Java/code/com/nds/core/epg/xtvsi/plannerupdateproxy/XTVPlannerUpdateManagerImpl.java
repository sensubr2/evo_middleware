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
 *  File Name           :  XTVPlannerUpdateManagerImpl.java
 *  Author              :  Jatinder Pal
 *  Originated          :  Implementation class for unified planner update interface
 *
 ******************************************************************************/
package com.nds.core.epg.xtvsi.plannerupdateproxy;

import java.util.Vector;

import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerUpdateManager;
import com.nds.epg.xtvsi.XTVManager;

/**
 * The Class XTVPlannerUpdateManagerImpl which takes care of getting the XTV SI
 * events from XTVManger and notifying those events in form of unified planner
 * update events
 */
public class XTVPlannerUpdateManagerImpl extends PlannerUpdateManager {

	/** The update handler. */
	private XTVNotificationHandler[] notificationHandlers;

	/** The xtv booked event listener list. */
	private Vector xtvEventListenerList;
	/** The xtv manager. */
	private XTVManager xtvManager;

	public XTVPlannerUpdateManagerImpl() {
		xtvEventListenerList = new Vector();
		PlannerEventListenerListProvider listProvider = new PlannerEventListenerListProvider();

		notificationHandlers = new XTVNotificationHandler[2];
		notificationHandlers[0] = new XTVUpdateNotificationHandler(listProvider);
		notificationHandlers[1] = new XTVRecordNotificationHandler(listProvider);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerUpdateManager#addPlannerEventListener(int,
	 * com.nds.epg.ppm.PlannerEventListener)
	 */
	public void addPlannerEventListener(int plannerNotificationMask,
			PlannerEventListener listener) {
		if (listener == null ){
			throw new IllegalArgumentException("listener object is null");
		}
			
		int newMask = addPlannerEventListenerStatus(listener,
				plannerNotificationMask);
		/*
		 * Triggering unified notification handlers to listen from XTV manager
		 * for new notification masks
		 */
		if (newMask != 0) {
			for (int i = 0; i < notificationHandlers.length; i++) {
				notificationHandlers[i].register(newMask);
			}
		}
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerUpdateManager#removePlannerEventListener(int,
	 * com.nds.epg.ppm.PlannerEventListener)
	 */
	public void removePlannerEventListener(int plannerNotificationMask,
			PlannerEventListener listener) {
		if (listener == null ){
			throw new IllegalArgumentException("listener object is null");
		}
		
		boolean isRemoved = removePlannerEventListenerStatus(
				plannerNotificationMask, listener);

		/*
		 * Triggering unified notification handlers not to listen from XTV
		 * manager for the notification masks given from application
		 */
		if (isRemoved) {
			for (int i = 0; i < notificationHandlers.length; i++) {
				notificationHandlers[i].deregister(plannerNotificationMask);
			}
		}
	}

	private boolean removePlannerEventListenerStatus(final int mask,
			final PlannerEventListener listener) {
		PlannerEventListenerStatus listenerObject = null;
		boolean isRemoved = false;

		/* Checks listener object exists in list */
		for (int i = 0; i < xtvEventListenerList.size(); i++) {
			listenerObject = (PlannerEventListenerStatus) (xtvEventListenerList
					.elementAt(i));
			if (listenerObject.plannerEventListener == listener) {
				/* Checking unregistered mask given for deregistration */
				if ((listenerObject.plannerNotificationMask & ~mask) != listenerObject.plannerNotificationMask) {
					/* Updating the mask for deregistration */
					listenerObject.plannerNotificationMask &= ~mask;
					isRemoved = true;
				}
				break;
			}
			listenerObject = null;
		}

		/* If mask is 0 nothing to listen so listener removed from the list */
		if (listenerObject != null
				&& listenerObject.plannerNotificationMask == 0) {
			xtvEventListenerList.removeElement(listenerObject);
			isRemoved = true;
		}
		return isRemoved;
	}

	private int addPlannerEventListenerStatus(
			final PlannerEventListener listener, final int mask) {
		int newMask = mask;
		PlannerEventListenerStatus listenerObject = null;

		/* Checks listener object exists in list */
		for (int i = 0; i < xtvEventListenerList.size(); i++) {
			listenerObject = (PlannerEventListenerStatus) (xtvEventListenerList
					.elementAt(i));
			if (listenerObject.plannerEventListener == listener) {
				if ((listenerObject.plannerNotificationMask | mask) == listenerObject.plannerNotificationMask) {
					newMask = 0;
				} else {
					/* finding new mask additionally added for listening */
					newMask = (~listenerObject.plannerNotificationMask) & mask;
					/* updating the notification masks to listen */
					listenerObject.plannerNotificationMask |= mask;
				}
				break;
			}
			listenerObject = null;
		}

		/* Adding listener object to the list if not exists in list */
		if (listenerObject == null) {
			listenerObject = new PlannerEventListenerStatus(listener, mask);
			xtvEventListenerList.addElement(listenerObject);
		}
		return newMask;
	}

	/*
	 * Inner class for maintaining listeners
	 */
	class PlannerEventListenerStatus {
		PlannerEventListener plannerEventListener;
		int plannerNotificationMask;

		PlannerEventListenerStatus(PlannerEventListener plannerEventListener,
				int plannerNotificationMask) {
			this.plannerEventListener = plannerEventListener;
			this.plannerNotificationMask = plannerNotificationMask;
		}

		public boolean equals(Object obj) {
			PlannerEventListenerStatus statusObj = (PlannerEventListenerStatus) obj;
			return ((statusObj.plannerEventListener == plannerEventListener) && (statusObj.plannerNotificationMask == plannerNotificationMask));
		}

		public int hashCode() {
			return plannerNotificationMask;
		}
	}

	/*
	 * Inner class for maintaining listeners list
	 */
	class PlannerEventListenerListProvider {
		int getSize() {
			return xtvEventListenerList.size();
		}

		PlannerEventListenerStatus[] getPlannerEventListnerList() {
			PlannerEventListenerStatus[] statusArray = new PlannerEventListenerStatus[xtvEventListenerList
					.size()];
			xtvEventListenerList.copyInto(statusArray);
			return statusArray;
		}
	}
}
