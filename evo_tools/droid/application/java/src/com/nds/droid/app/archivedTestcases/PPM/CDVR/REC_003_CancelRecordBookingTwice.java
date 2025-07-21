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
 * 	 File Name			:	 CDVR_001_BookForRecording.java
 * 	 Author				:	 silambarasanm
 * 	 Date				:	 Oct 20,2014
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
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Book an event for recording on the Network PVR from DVRlite box
 */

public class REC_003_CancelRecordBookingTwice extends TestCase implements
		PlannerRequestListener, PlannerEventListener, TimerListener {
	private String mainClassName = "REC_003_CancelRecordBookingTwice ";
	private PPMHelper1 pPMHelper1;
	private PlannerRequest plannerRequest;
	private Hashtable reqTable;
	private PlannerRequestInfo plannerRequestInfo;
	private EventLocator dvbEventLocator;
	private ServiceList serList;
	private int indexOfService;
	private Service service;
	private boolean bookingSucess;
	private boolean eventDeletedSucess;
	private boolean plannerBooked;
	private Event event;
	private TimerManager timerManager;
	private XTVEventLocator xtvEventLocator;
	private boolean deleteFailure;

	/**
	 * <li>Get service list</li> <li>tune to required service from service list</li>
	 * <li>wait for notification</li>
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
		TestLog.info(mainClassName + " execute[] entry ");
		boolean isFutureEvent = false;
		boolean isSereisEvent = false;

		TestLog.info(mainClassName + " execute[] dvbEventLocator "
				+ dvbEventLocator);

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
					+ " execute() Exception checkForBoundaryCondition");
		}

		return status;
	}

	public void execute() {

		TestLog.info(mainClassName + " execute[] entry");
		if (bookingSucess) {

			reqTable.clear();
			// set the Locator
			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
					xtvEventLocator);

			// set the target type
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
					new Integer(PlannerParam.TargetType.ANY));
			// set the booking type
			reqTable.put(
					new Integer(PlannerRequestParamType.CANCELLATION_TYPE),
					new Integer(BookingCancellationType.DELETE_ITEM));
			// get planner request info from helper class
			plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
					PlannerRequestType.CANCEL_BOOKING, reqTable);
			// get planner request from helper class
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

	}

	public void unInit() {
		TestLog.info(mainClassName + " unInit[] Entry");
		TestLog.info(mainClassName + " unInit[] bookingSucess " + bookingSucess);
		TestLog.info(mainClassName + " unInit[] eventDeletedSucess "
				+ eventDeletedSucess);
		TestLog.info(mainClassName + " unInit[] eventDeletedSucess "
				+ eventDeletedSucess);
		TestLog.info(mainClassName + " unInit[] deleteFailure " + deleteFailure);
		boolean status = pPMHelper1.destroyInstances(this);

		TestLog.info(mainClassName + " unInit[] status " + status);
		if (deleteFailure) {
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
					+ "onPlannerResponse[] BOOKING SUCCESS. XTV LOCATOR: "
					+ event.getExtraData().getValue(PlannerResponseExtraData.DESTINATION_LOCATOR));
			xtvEventLocator = (XTVEventLocator) event.getExtraData()
					.getValue(PlannerResponseExtraData.DESTINATION_LOCATOR);
			TestLog.info(mainClassName + " onPlannerResponse[] XProg ID:  "
					+ xtvEventLocator.getXTVEventId());
			bookingSucess = true;

		} else if ((event.getRequestStatus() == PlannerRequestStatus.SUCCESS)
				&& (event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING)) {

			TestLog.info(mainClassName
					+ "onPlannerResponse[] DELETE EVENT SUCCESS ");
			eventDeletedSucess = true;

			reqTable.clear();
			// set the Locator
			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
					xtvEventLocator);

			// set the target type
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
					new Integer(PlannerParam.TargetType.ANY));
			// set the booking type
			reqTable.put(
					new Integer(PlannerRequestParamType.CANCELLATION_TYPE),
					new Integer(BookingCancellationType.DELETE_ITEM));
			// get planner request info from helper class
			plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
					PlannerRequestType.CANCEL_BOOKING, reqTable);
			// get planner request from helper class
			plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
					plannerRequestInfo);
			try {
				plannerRequest.send();
				TestLog.info(mainClassName
						+ "onPlannerResponse[] Sending DELETE EVENT again after delete success");
				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
			} catch (PlannerException e) {
				TestLog.info(mainClassName
						+ " execute[] PlannerException while sending request  "
						+ e.getMessageId());
			}

		} else if (((event.getRequestStatus() == PlannerRequestStatus.RESOURCE_DOES_NOT_EXIST) ||
                    (event.getRequestStatus() == PlannerRequestStatus.OBJECT_ID_DOES_NOT_EXIST))
				&& (event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING)) {

			if (bookingSucess && eventDeletedSucess) {

				deleteFailure = true;

			}

		} else {
			TestLog.info(mainClassName
					+ "onPlannerResponse[] Booking is fail : Test cases fail");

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
			plannerBooked = true;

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

	public void streamStateChanged(int streamType, int newState) {

		TestLog.info(mainClassName + " streamStateChanged[] streamtype "
				+ streamType + " newState " + newState);
		if (streamType == StreamType.LIVE
				&& newState == StreamState.STREAM_STATE_STARTED) {
			stall(PPMContantFields.CLEAR_WAITING_TIME);
		}
	}

	public void waitTimeComplete() {

		TestLog.info(mainClassName + "waitTimeComplete[] Entry");
		event = pPMHelper1.getEvent(service, false, false);
		String dvbEventName = event.getEventName();
		TestLog.info("dvbEventName: " + dvbEventName);

		reqTable = new Hashtable();
		if (dvbEventLocator != null)
			// set the Locator
			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
					dvbEventLocator);

		// set the target type
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.ANY));
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(BookingStrategy.SCHEDULE));
		// set the booking type
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Integer(BookingType.RECORD));
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_RECURRENCE),
				new Integer(PlannerParam.BookingRecurrence.SINGLE));
		// get planner request info from helper class
		plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
				PlannerRequestType.BOOK, reqTable);
		// get planner request from helper class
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

	}

}
