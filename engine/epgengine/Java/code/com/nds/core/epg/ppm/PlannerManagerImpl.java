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
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.ppm
 *  File Name           :  PlannerManagerImpl.java
 *  Author              :  ShrinivasK
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.ppm;

import java.util.Vector;

import com.nds.core.epg.appbase.ContentUtilImpl;
import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerManager;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestType;

public class PlannerManagerImpl extends PlannerManager {

	protected static final long INVALID_HANDLE = 0xFFFFFFFF;

	private PlannerEventHandler plannerEventHandler;

	public PlannerManagerImpl() {
		this.plannerEventHandler = null;
	}

	/* Native methods */
	private static native void natSetPPMNotificationCallback(
			final Object listener);

	/* ************************************** */

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerManager#createPlannerRequestInfo(int)
	 */
	public PlannerRequestInfo createPlannerRequestInfo(
			final int plannerRequestType) {
		if ((plannerRequestType < PlannerRequestType.BOOK)
				|| (plannerRequestType > PlannerRequestType.FETCH)) {
			throw new IllegalArgumentException();
		}

		return new PlannerRequestInfoImpl(plannerRequestType);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerManager#createPlannerRequest(com.nds.epg.ppm.
	 * PlannerRequestInfo)
	 */
	public PlannerRequest createPlannerRequest(final PlannerRequestInfo reqInfo)
			throws PlannerException {
		if (reqInfo == null) {
			throw new IllegalArgumentException();
		}

		if (reqInfo.getRequestParams() == null) {
			throw new PlannerException(PlannerException.INVALID_PARAMETER);
		}

		return new PlannerRequestImpl(reqInfo);
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerManager#addPlannerEventListener(int,
	 * com.nds.epg.ppm.PlannerEventListener)
	 */

	public void addPlannerEventListener(final int plannerNotificationMask,
			final PlannerEventListener listener) {
		if ((listener == null)
				|| (plannerNotificationMask < PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK)
				|| (plannerNotificationMask > PLANNER_EVENT_NOTIFY_ALL_MASK)) {
			throw new IllegalArgumentException();
		}

		if (plannerEventHandler == null) {
			plannerEventHandler = new PlannerEventHandler();
		}
		plannerEventHandler.addPlannerEventListener(listener,
				plannerNotificationMask);

	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerManager#removePlannerEventListener(int,
	 * com.nds.epg.ppm.PlannerEventListener)
	 */

	public void removePlannerEventListener(final int plannerNotificationMask,
			final PlannerEventListener listener) {
		if ((listener == null)
				|| (plannerNotificationMask < PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK)
				|| (plannerNotificationMask > PLANNER_EVENT_NOTIFY_ALL_MASK)) {
			throw new IllegalArgumentException();
		}
		if (this.plannerEventHandler != null) {
			plannerEventHandler.removePlannerEventListener(listener,
					plannerNotificationMask);
		}
	}

	/*
	 * Method to throw the appropriate PlannerException corresponding to the
	 * return status returned from the native.
	 */
	protected static void throwPPMExceptionFromReturnStatus(final int retVal)
			throws PlannerException {
		switch (retVal) {
		case JNI.OK:
			break;
		case PlannerException.INVALID_PARAMETER:
		case PlannerException.ILLEGAL_OPERATION:
		case PlannerException.RESOURCE_UNAVAILABLE:
		case PlannerException.INVALID_OPERATION:
		case PlannerException.FAILED:
		case PlannerException.REQUEST_EXCEED_MAX_COUNT:
		case PlannerException.INVALID_REQUEST_HANDLE:
		case PlannerException.LISTENER_NOT_REGISTERED:
			throw new PlannerException(retVal);
		default:
			throw new PlannerException(PlannerException.FAILED);
		}
	}

	private class PlannerEventHandler {

		private Vector plannerEventListenerList = null;
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/*
		 * data[0], data[1], data[2] and data[3] are interpreted in different
		 * ways depending on eventType. Check below for the particular event
		 */
		public void plannerEventStatus(final String contentIdentifier,
				final int[] data, final int eventType) {
			PlannerEvent plannerEvent = null;
			handlerState = AbstractListenerUtil.STATE_ACTIVE;

			final Locator contentLoc = ContentUtilImpl
					.getLocator(contentIdentifier);

			if (null != data) {
				if ((null != contentLoc)
						&& ((PLANNER_EVENT_UPDATE_NOTIFY_BOOKED_MASK == eventType)
								|| (PLANNER_EVENT_UPDATE_NOTIFY_CANCELLED_MASK == eventType) || (PLANNER_EVENT_UPDATE_NOTIFY_CHANGE_MASK == eventType))) {
					// data0 = update notification type
					// data1 = booking type / property changed depending on
					// notification type
					plannerEvent = new PlannerUpdateEventImpl(contentLoc,
							data[0], data[1], data[2], data[3]);
				} else if ((null != contentLoc)
						&& (PLANNER_EVENT_NOTIFY_RECORD_MASK == eventType)) {
					// data0 = record type
					// data1 = record reason
					plannerEvent = new PlannerRecordEventImpl(data[0],
							contentLoc, data[1]);
				} else if ((null != contentLoc)
						&& (PLANNER_EVENT_NOTIFY_REMINDER_MASK == eventType)) {
					// data0 = reminder type
					plannerEvent = new PlannerReminderEventImpl(data[0],
							contentLoc);
				} else if (PLANNER_EVENT_NOTIFY_SESSION_STATUS_MASK == eventType) {
					// data0 = session type
					// data1 = session status
					// data2 = last error
					// data3 = session data1
					// data4 = session data2
					plannerEvent = new PlannerSessionEventImpl(contentLoc,
							data[0], data[1], data[2], data[3], data[4]);
				}
			}

			if (plannerEvent != null) {
				for (int i = 0; i < plannerEventListenerList.size(); i++) {
					final AbstractListener abstractListener = (AbstractListener) plannerEventListenerList
							.elementAt(i);
					if ((abstractListener.getState() == AbstractListener.STATE_ALIVE)
							&& ((abstractListener.getListenerData() & eventType) != 0)) {
						final PlannerEventListener listener = (PlannerEventListener) abstractListener
								.getListener();
						listener.onPlannerEvent(plannerEvent);
					}
				}
			}
			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(plannerEventListenerList);
			}
			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		void addPlannerEventListener(final PlannerEventListener listener,
				final int mask) {

			AbstractListener abstractListenerObj = null;

			if (plannerEventListenerList.isEmpty()) {
				natSetPPMNotificationCallback(this);
			}

			/* add abstract listener object to the list of listeners registered */
			abstractListenerObj = AbstractListenerUtil.getAbstractListener(
					plannerEventListenerList, listener);
			if (null == abstractListenerObj) {
				if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
						|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {

					abstractListenerObj = new AbstractListener(listener,
							AbstractListener.STATE_TO_ADD, mask);
					this.handlerState = AbstractListenerUtil.STATE_DIRTY;
				} else {
					abstractListenerObj = new AbstractListener(listener,
							AbstractListener.STATE_ALIVE, mask);
				}
				plannerEventListenerList.addElement(abstractListenerObj);
			} else {
				int listenerData = abstractListenerObj.getListenerData();
				listenerData |= mask;
				abstractListenerObj.setListenerData(listenerData);
			}

		}

		void removePlannerEventListener(final PlannerEventListener listener,
				final int mask) {

			if (!plannerEventListenerList.isEmpty()) {

				final AbstractListener obj = AbstractListenerUtil
						.getAbstractListener(plannerEventListenerList, listener);
				if (obj != null) {
					int listenerData = obj.getListenerData();
					listenerData &= ~mask;
					if (listenerData == 0) {
						if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
								|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
							obj.setState(AbstractListener.STATE_TO_REMOVE);
							this.handlerState = AbstractListenerUtil.STATE_DIRTY;
						} else {
							plannerEventListenerList.removeElement(obj);
							if (plannerEventListenerList.isEmpty()) {
								natSetPPMNotificationCallback(null);
							}
						}
					} else {
						obj.setListenerData(listenerData);
					}
				}
			}
		}

		public PlannerEventHandler() {
			final int LIST_SIZE = 5;
			plannerEventListenerList = new Vector(LIST_SIZE);
		}
	}

}
