/*****************************************************************************
 *  Copyright (c) 2014  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 PPM
 * 	 Task/Module Name 	:	 Personal  Planner Management
 * 	 File Name			:	 REC_004_LockBookedRecord.java
 * 	 Author				:	 silambarasanm
 * 	 Date				:	 Nov 20,2014
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM.CDVR;

import java.util.Hashtable;

import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerParam.BookingCancellationType;
import com.nds.epg.ppm.PlannerParam.BookingStrategy;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestParamType;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.ppm.PlannerResponseExtraData;
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Book an event for recording on the Network PVR from DVRlite box
 */

public class REC_005_UnlockBookedRecord extends TestCase implements
		PlannerRequestListener, PlannerEventListener, TimerListener {
	private String mainClassName = "REC_005_UnlockBookedRecord ";
	private PPMHelper1 pPMHelper1;
	private PlannerRequest plannerRequest;
	private Hashtable reqTable;
	private PlannerRequestInfo plannerRequestInfo;
	private EventLocator dvbEventLocator;
	private ServiceList serList;
	private int indexOfService;
	private Service service;
	private boolean bookingSucess;
	private Event event;
	private TimerManager timerManager;
	private XTVEventLocator eventLocator;
	private boolean lockUpdateSuccess;
	private boolean deleteSuccess;
	private boolean unLockRequestSent;
	private boolean unLockSuccess;

	/**
	 * Get the event from service to be booked for record
	 *
	 * */
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(mainClassName + " init[] entry");
		boolean status = false;
		timerManager = TimerManager.getInstace();

		ServiceSelector serviceSelector = new ServiceSelector();
		serList = serviceSelector.getServiceList();
		TestLog.info(mainClassName + " init[] serList size " + serList.size());
		try {
			indexOfService = serList.findService(150);
			service = (Service) serList.elementAt(indexOfService);
			TestLog.info(mainClassName + " init[]  Service name = "
					+ service.getServiceName());
			stall(PPMContantFields.WAIT_TIME_FOR_TUNE);
			status = true;
		} catch (Exception e) {
			TestLog.info(mainClassName + " init[] Exception ");
			PPMHelper1.PrintException(e, mainClassName);
		}

		boolean isFutureEvent = false;
		boolean isSereisEvent = false;

		pPMHelper1 = PPMHelper1.getInstance(this);
		event = pPMHelper1.getEvent(service, isFutureEvent, isSereisEvent);
		dvbEventLocator = event.getEventLocator();
		stall(40 * 1000);

		try {
			timerManager.registerTimerListener(this);
			if (pPMHelper1.checkForBoundaryCondition(event) == -1) {

				timerManager.setWaitTime(30 * 1000);

			} else {
				timerManager.setWaitTime(10);
			}
		} catch (InvalidParameterException e) {
			TestLog.info(mainClassName
					+ " init[] InvalidParameterException ID:"
					+ e.getMessageId());
		}

		TestLog.info(mainClassName + " init[] exit");
		return status;
	}

	public void execute() {
		TestLog.info(mainClassName + " execute[] entry ");

		if (bookingSucess) {
			reqTable.clear();
			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
					eventLocator);
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
					new Integer(PlannerParam.TargetType.ANY));
			reqTable.put(
					new Integer(PlannerRequestParamType.CANCELLATION_TYPE),
					new Integer(BookingCancellationType.DELETE_ITEM));
			plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
					PlannerRequestType.CANCEL_BOOKING, reqTable);
			plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
					plannerRequestInfo);
			try {
				plannerRequest.send();
				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
			} catch (PlannerException e) {
				TestLog.info(mainClassName
						+ " execute[] PlannerException while sending request  "
						+ e.getMessageId());
			}
		} else {

			TestLog.info(mainClassName
					+ " execute[] Booking Failed. Cannot continue with deleting");
		}

		TestLog.info(mainClassName + " execute[] exit ");
	}

	public void unInit() {
		TestLog.info(mainClassName + " unInit[] Entry");
		TestLog.info(mainClassName + " unInit[] bookingSucess " + bookingSucess);
		TestLog.info(mainClassName + " unInit[] lockUpdateSuccess "
				+ lockUpdateSuccess);
		TestLog.info(mainClassName + " unInit[] unLockRequestSent "
				+ unLockRequestSent);
		TestLog.info(mainClassName + " unInit[] unLockSuccess " + unLockSuccess);
		TestLog.info(mainClassName + " unInit[] deleteSuccess " + deleteSuccess);

		boolean destroyStatus = pPMHelper1.destroyInstances(this);
		TestLog.info(mainClassName + " unInit[] Destroy Instance Status "
				+ destroyStatus);
		if (bookingSucess && lockUpdateSuccess && unLockSuccess
				&& deleteSuccess) {
			TestLog.info(mainClassName + " unInit[] Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(mainClassName + " unInit[] Test case FAIL");
			setResult(FAIL);
		}

		plannerRequestInfo = null;
		reqTable = null;
		serList = null;
		service = null;
		pPMHelper1 = null;
		System.gc();
	}

	public void onPlannerResponse(PlannerResponseEvent event) {
		TestLog.info(mainClassName
				+ " onPlannerResponse[] planner response Event "
				+ event.getRequestStatus());
		TestLog.info(mainClassName
				+ " onPlannerResponse[] planner request type  "
				+ event.getPlannerRequest().getRequestInfo().getRequestType());

		if ((event.getRequestStatus() == PlannerRequestStatus.SUCCESS)
				&& (event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK)) {
			TestLog.info(mainClassName
					+ "onPlannerResponse[] BOOKING an event is SUCCESS");
			bookingSucess = true;

			// Lock the event once it is booked
			eventLocator = (XTVEventLocator) event.getExtraData()
					.getValue(PlannerResponseExtraData.DESTINATION_LOCATOR);

			if (eventLocator != null) {
				reqTable.clear();
				reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
						eventLocator);
				reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
						new Integer(PlannerParam.TargetType.ANY));
				reqTable.put(new Integer(PlannerRequestParamType.LOCK_OPTION),
						new Boolean(true));
				plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
						PlannerRequestType.UPDATE, reqTable);
				plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
						plannerRequestInfo);
				try {
					plannerRequest.send();
				} catch (PlannerException e) {
					TestLog.info(mainClassName
							+ "onPlannerResponse[] PlannerException while Locking"
							+ e.getMessageId());
				}
				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
			} else {

				TestLog.info(mainClassName
						+ "onPlannerResponse[] Cannot LOCK since locator is NULL");
			}

		} else if ((event.getRequestStatus() == PlannerRequestStatus.SUCCESS)
				&& (event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING)) {

			TestLog.info(mainClassName
					+ "onPlannerResponse[] DELETING an event is SUCCESS");
			deleteSuccess = true;

		} else if ((event.getRequestStatus() == PlannerRequestStatus.SUCCESS)
				&& (event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.UPDATE)) {

			TestLog.info(mainClassName
					+ "onPlannerResponse[]  UDPATING an event is SUCCESS");
			lockUpdateSuccess = true;

			if (eventLocator != null) {
				if (!unLockRequestSent) {
					reqTable.clear();
					reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
							eventLocator);
					reqTable.put(new Integer(
							PlannerRequestParamType.TARGET_TYPE), new Integer(
							PlannerParam.TargetType.ANY));
					reqTable.put(new Integer(
							PlannerRequestParamType.LOCK_OPTION), new Boolean(
							true));
					plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
							PlannerRequestType.UPDATE, reqTable);
					plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
							plannerRequestInfo);
					try {
						plannerRequest.send();
						unLockRequestSent = true;
					} catch (PlannerException e) {
						TestLog.info(mainClassName
								+ "onPlannerResponse[] PlannerException while Locking"
								+ e.getMessageId());
					}
					stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
				} else {

					unLockSuccess = true;

				}
			} else {

				TestLog.info(mainClassName
						+ "onPlannerResponse[] Cannot UNLOCK since locator is NULL");
			}

		} else if (event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName
					+ "onPlannerResponse[] BOOKING an event is FAILED. PlannerRequestStatus"
					+ event.getRequestStatus());

		} else if (event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			TestLog.info(mainClassName
					+ "onPlannerResponse[] CANCELLING an event is FAILED. PlannerRequestStatus"
					+ event.getRequestStatus());

		} else if (event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.UPDATE) {
			TestLog.info(mainClassName
					+ "onPlannerResponse[] CANCELLING an event is FAILED. PlannerRequestStatus"
					+ event.getRequestStatus());

		} else {
			TestLog.info(mainClassName
					+ "onPlannerResponse[] UNKNOWN Error. Request type:"
					+ event.getPlannerRequest().getRequestInfo()
							.getRequestType() + "Request Status:"
					+ event.getRequestStatus());

		}
		boolean isDestroyed = pPMHelper1.destroyPlannerRequest(event
				.getPlannerRequest());
		TestLog.info(mainClassName
				+ "onPlannerResponse[] is planner request destroyed "
				+ isDestroyed);
	}

	public void onPlannerEvent(PlannerEvent event) {

		TestLog.debug(mainClassName + "onPlannerEvent[] Entry");

		if (!(event instanceof PlannerUpdateEvent)) {

			TestLog.debug(mainClassName
					+ " onPlannerEvent[] Event is not PlannerUpdateEvent event");
			return;
		}

		if (((PlannerUpdateEvent) event).getBookingType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_BOOKED) {
			TestLog.debug(mainClassName
					+ " onPlannerEvent[] PLANNER_UPDATE_EVENT_TYPE_BOOKED");

		} else if (((PlannerUpdateEvent) event).getBookingType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_UPDATED) {
			TestLog.debug(mainClassName
					+ " onPlannerEvent[] PLANNER_UPDATE_EVENT_TYPE_UPDATED");

		} else if (((PlannerUpdateEvent) event).getBookingType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_CANCELLED) {
			TestLog.debug(mainClassName
					+ " onPlannerEvent[] PLANNER_UPDATE_EVENT_TYPE_CANCELLED");

		} else {
			TestLog.debug("Default Booking Type: "
					+ ((PlannerUpdateEvent) event).getBookingType());

		}

	}

	public void waitTimeComplete() {

		TestLog.info(mainClassName + "waitTimeComplete[] Entry");
		String dvbEventName = null;

		event = pPMHelper1.getEvent(service, false, false);
		reqTable = new Hashtable();
		dvbEventName = event.getEventName();
		TestLog.info("Event Name: " + dvbEventName);

		if (dvbEventLocator != null) {
			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
					dvbEventLocator);
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
					new Integer(PlannerParam.TargetType.ANY));
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
					new Integer(BookingStrategy.SCHEDULE));
			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
					new Integer(BookingType.RECORD));
			reqTable.put(
					new Integer(PlannerRequestParamType.BOOKING_RECURRENCE),
					new Integer(PlannerParam.BookingRecurrence.SINGLE));
			plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
					PlannerRequestType.BOOK, reqTable);
			plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
					plannerRequestInfo);
			try {
				plannerRequest.send();
				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
			} catch (PlannerException e) {
				TestLog.info(mainClassName
						+ " waitTimeComplete[] PlannerException:"
						+ e.getMessageId());
			}
		} else {

			TestLog.info(mainClassName
					+ "waitTimeComplete[] Event locator is NULL. Cannot Book");

		}

	}

}
