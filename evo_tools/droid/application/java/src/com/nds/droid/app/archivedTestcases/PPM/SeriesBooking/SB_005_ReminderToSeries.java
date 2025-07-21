/*****************************************************************************
 *  Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested inCisco Video Technologies India 
 *  Pvt Ltd. without whose prior written permission its contents must not be 
 *  published,adapted or reproduced in any form or disclosed or issued to any 
 *  third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 PPM         
 * 	 Task/Module Name 	:	 Personal  Planner Management
 * 	 File Name			:	 SB_005_ReminderToSeries            
 * 	 Author				:	 silambarasanm                  
 * 	 Date				:	 Sept 6, 2013           
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM.SeriesBooking;

import java.util.Hashtable;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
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
import com.nds.epg.ppm.PlannerParam.BookingUpdateType;
import com.nds.epg.ppm.PlannerParam.TargetType;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestParamType;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.BookingException;

/**
 * Book a single event for reminder and update it to series booking
 **/

public class SB_005_ReminderToSeries extends TestCase implements
		PlannerRequestListener, PlannerEventListener {
	private String mainClassName = "SB_005_ReminderToSeries ";
	private PPMHelper1 pPMHelper1;
	private PlannerRequest plannerRequest;
	private Hashtable reqTable;
	private PlannerRequestInfo plannerRequestInfo;
	private EventLocator dvbEventLocator;
	private ServiceList serList;
	private int indexOfService;
	private Service service;
	private boolean bookingSucess;
	private boolean recordStarted;
	private boolean eventDeletedSucess;
	private String dvbEventName;
	private boolean eventMergedToseries;
	private boolean eventUpdateSucess;

	/**
	 * Init(): Get the service for booking and tune to it
	 * */
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(mainClassName + " init() entry");
		boolean status = false;
		RecordHelper recordHelper = null;
		recordHelper = new RecordHelper();
		/*
		 * try { recordHelper.deleteAllSeriesRecords(); } catch
		 * (InvalidParameterException e1) { TestLog.info(mainClassName +
		 * " init() Delete Record Invalid Parameter exception" +
		 * e1.getMessage()); } catch (BookingException e1) {
		 * TestLog.info(mainClassName +
		 * " init() Delete Record Booking exception" + e1.getMessage()); }
		 */

		ServiceSelector serviceSelector = new ServiceSelector();
		serList = serviceSelector.getServiceList();
		TestLog.info(mainClassName + " init() service List size "
				+ serList.size());
		try {
			indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_109);
			service = (Service) serList.elementAt(indexOfService);
			TestLog.info(mainClassName + " init()  Service name = "
					+ service.getServiceName());
			status = true;
		} catch (Exception e) {
			TestLog.info(mainClassName + " init() Exception");
			PPMHelper1.PrintException(e, mainClassName);
		}

		return status;
	}

	// Book for reminder in this block
	public void execute() {
		TestLog.info(mainClassName + " execute() entry");

		try {
			TestLog.info(mainClassName + " init()  Service name = "
					+ service.getServiceName());
		} catch (InvalidServiceException e1) {
			// TODO Auto-generated catch block
			e1.printStackTrace();
		}

		boolean isFutureEvent = true;
		boolean isSeriesEvent = true;

		pPMHelper1 = PPMHelper1.getInstance(this);
		Event event = pPMHelper1
				.getEvent(service, isFutureEvent, isSeriesEvent);
		dvbEventName = event.getEventName();
		TestLog.info("dvbEventName: " + dvbEventName);
		dvbEventLocator = event.getEventLocator();
		if (dvbEventLocator != null)

			// get planner request from helper class
			plannerRequest = pPMHelper1.createPlannerRequestforReminder(
					dvbEventLocator, this, false);

		try {

			// send planner request
			plannerRequest.send();
			TestLog.info("Sent planner request. Wait for event to book");
			stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
		} catch (PlannerException e) {
			TestLog.info(mainClassName
					+ " execute() PlannerException while sending request  "
					+ e.getMessageId());
		}

	}

	public void unInit() {
		TestLog.info(mainClassName + " unInit() Entry");
		TestLog.info(mainClassName + " unInit() bookingSucess " + bookingSucess);
		TestLog.info(mainClassName + " unInit() notificationRecieved "
				+ recordStarted);
		TestLog.info(mainClassName + " unInit() eventDeletedSucess "
				+ eventDeletedSucess);

		boolean status = pPMHelper1.destroyInstances(this);
		TestLog.info(mainClassName + " unInit() status " + status);

		if (eventUpdateSucess && bookingSucess && eventDeletedSucess) {
			TestLog.info(mainClassName + " unInit() Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(mainClassName + " unInit() Test case FAIL");
			setResult(FAIL);
		}

		plannerRequestInfo = null;
		reqTable = null;
		serList = null;
		service = null;
		pPMHelper1 = null;
		System.gc();
		TestLog.info(mainClassName + " unInit() Exit");
	}

	/**
	 * Call-back method that notifies application with the planner request
	 * status.
	 * 
	 * @param responseEvent
	 *            response event object i.e. {@link PlannerResponseEvent}
	 * 
	 *            On receiving the call-back, application need to get the status
	 *            object via {@link PlannerResponseEvent#getRequestStatus()}. <br>
	 *            If the request status returned by
	 *            {@link PlannerResponseEvent#getRequestStatus()} method is
	 *            {@link PlannerRequestStatus#SUCCESS}, it indicate the request
	 *            sent previously for the planner operation is completed and the
	 *            expected out data is available. <br>
	 * @see PlannerResponseEvent
	 * 
	 * 
	 */
	public void onPlannerResponse(PlannerResponseEvent event) {

		TestLog.info(mainClassName
				+ " onPlannerResponse() planner response Event "
				+ event.getRequestStatus());

		TestLog.info(mainClassName
				+ " onPlannerResponse() planner request Type "
				+ event.getPlannerRequest().getRequestInfo().getRequestType());
		if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& ((event.getPlannerRequest()).getRequestInfo()
						.getRequestType()) == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName
					+ "onPlannerResponse() Booking is sucess :  ");
			bookingSucess = true;

		} else if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& ((event.getPlannerRequest()).getRequestInfo()
						.getRequestType()) == PlannerRequestType.CANCEL_BOOKING) {

			eventDeletedSucess = true;
			TestLog.info(mainClassName
					+ "onPlannerResponse() deleteing an event is sucess ");

		} else if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& ((event.getPlannerRequest()).getRequestInfo()
						.getRequestType()) == PlannerRequestType.UPDATE) {

			eventUpdateSucess = true;
			TestLog.info(mainClassName
					+ "onPlannerResponse() deleteing an event is sucess ");

		} else {
			TestLog.info(mainClassName
					+ "onPlannerResponse() Booking is fail : Test cases fail");

		}

		boolean isDestroyed = pPMHelper1.destroyPlannerRequest(event
				.getPlannerRequest());
		TestLog.info(mainClassName
				+ "onPlannerResponse() is planner request destroyed "
				+ isDestroyed);
	}

	public void onPlannerEvent(PlannerEvent event) {
		TestLog.debug("[onPlannerEvent] getBookingType() "
				+ ((PlannerUpdateEvent) event).getBookingType());
		TestLog.debug("[onPlannerEvent] getEventType()  "
				+ ((PlannerUpdateEvent) event).getEventType());
		if (!eventMergedToseries) {

			reqTable = new Hashtable();
			if (dvbEventLocator != null)
				// set the Locator
				reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
						event.getLocator());

			// set the target type
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
					new Integer(PlannerParam.TargetType.LOCAL_PVR));

			reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
					new Integer(BookingStrategy.SCHEDULE));

			// set the booking type
			reqTable.put(new Integer(
					PlannerRequestParamType.BOOKING_UPDATE_TYPE), new Integer(
					BookingUpdateType.UPDATE_REMINDER_TO_SERIES));

			// get planner request info from helper class
			plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
					PlannerRequestType.UPDATE, reqTable);

			// get planner request from helper class
			plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
					plannerRequestInfo);

			try {

				// send planner request
				plannerRequest.send();
				eventMergedToseries = true;
				TestLog.info("Sent planner request. Wait for event to book");
				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
			} catch (PlannerException e) {
				TestLog.info(mainClassName
						+ " onPlannerEvent() PlannerException while sending request  "
						+ e.getMessageId());
			}

		} else {

			reqTable = new Hashtable();
			// set the Locator
			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
					event.getLocator());
			// set the target type
			reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
					new Integer(TargetType.LOCAL_PVR));
			// set the booking type
			reqTable.put(
					new Integer(PlannerRequestParamType.CANCELLATION_TYPE),
					new Integer(BookingCancellationType.DELETE_SERIES));
			plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
					PlannerRequestType.CANCEL_BOOKING, reqTable);
			plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
					plannerRequestInfo);
			try {
				plannerRequest.send();
				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_DELETE);
			} catch (PlannerException e) {
				TestLog.info(" onPlannerEvent() PlannerException "
						+ e.getMessageId());
			}
		}

	}

}
