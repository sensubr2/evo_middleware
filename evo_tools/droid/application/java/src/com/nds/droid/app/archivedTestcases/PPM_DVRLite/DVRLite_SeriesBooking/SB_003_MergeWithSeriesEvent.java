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
 * 	 File Name			:	 REC_001_BookCurrentEventFromTunedService            
 * 	 Author				:	 silambarasanm                  
 * 	 Date				:	 June 3, 2013           
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_SeriesBooking;

import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Book a single event for record and update it to series booking(Merging)
 **/

public class SB_003_MergeWithSeriesEvent extends TestCase implements
		PlannerRequestListener, PlannerEventListener {
	private String mainClassName = "SB_003_MergeWithSeriesEvent ";
	private PPMHelper1 pPMHelper1;
	private PlannerRequest plannerRequest;
	private EventLocator dvbEventLocator;
	private ServiceList serList;
	private int indexOfService;
	private Service service;
	private boolean bookingSucess;
	private boolean eventDeletedSucess;
	private String dvbEventName;
	private boolean eventUpdateSucess;
	private PlannerUpdateEvent updateEvent;
	private boolean deleteSent;
	private boolean updatetoSeriesSent;

	/**
	 * Init(): Get the service for booking and tune to it
	 * */
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(mainClassName + " init() entry");
		boolean status = false;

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

	public void execute() {
		TestLog.info(mainClassName + " execute() entry ");

		boolean isFutureEvent = true;
		boolean isSeriesEvent = true;

		pPMHelper1 = PPMHelper1.getInstance(this);
		Event event = pPMHelper1.getFutureSeriesEvent(service, isFutureEvent,
				isSeriesEvent);
		dvbEventName = event.getEventName();
		TestLog.info("dvbEventName: " + dvbEventName);
		dvbEventLocator = event.getEventLocator();

		if (dvbEventLocator != null)
			plannerRequest = pPMHelper1.createPlannerRequestforRecord(
					dvbEventLocator, this);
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
		TestLog.info(mainClassName + " unInit() eventDeletedSucess "
				+ eventDeletedSucess);
		TestLog.info(mainClassName + " unInit() eventUpdateSucess "
				+ eventUpdateSucess);
		boolean status = pPMHelper1.destroyInstances(this);

		TestLog.info(mainClassName + " unInit() status " + status);
		if (eventUpdateSucess && bookingSucess && eventDeletedSucess) {
			TestLog.info(mainClassName + " unInit() Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(mainClassName + " unInit() Test case FAIL");
			setResult(FAIL);
		}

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
					+ "onPlannerResponse Booking is sucess :  ");
			bookingSucess = true;

		} else if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& ((event.getPlannerRequest()).getRequestInfo()
						.getRequestType()) == PlannerRequestType.CANCEL_BOOKING) {

			eventDeletedSucess = true;
			TestLog.info(mainClassName
					+ "onPlannerResponse deleteing an event is sucess ");

		} else if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& ((event.getPlannerRequest()).getRequestInfo()
						.getRequestType()) == PlannerRequestType.UPDATE) {

			eventUpdateSucess = true;
			TestLog.info(mainClassName
					+ "onPlannerResponse Updating an event is sucess ");

		} else {
			TestLog.info(mainClassName
					+ "onPlannerResponse Booking is fail : Test cases fail");

		}

		boolean isDestroyed = pPMHelper1.destroyPlannerRequest(event
				.getPlannerRequest());
		TestLog.info(mainClassName
				+ "onPlannerResponse() is planner request destroyed "
				+ isDestroyed);
	}

	public void onPlannerEvent(PlannerEvent event) {
		TestLog.debug("[onPlannerEvent]Entry ");

		if ((event instanceof PlannerUpdateEvent)) {
			updateEvent = (PlannerUpdateEvent) event;
			TestLog.debug("[onPlannerEvent] PlannerUpdateEvent.");
			TestLog.debug("[onPlannerEvent]getBookingType "
					+ updateEvent.getBookingType());
			TestLog.debug("[onPlannerEvent]getEventType "
					+ updateEvent.getEventType());
			if (updateEvent.getBookingType() == BookingType.RECORD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_BOOKED
					&& !updatetoSeriesSent && !deleteSent) {
				TestLog.debug("[onPlannerEvent] PlannerUpdateEvent. PLANNER_UPDATE_EVENT_TYPE_BOOKED");
				if (dvbEventLocator != null)
					plannerRequest = pPMHelper1
							.createplannerRequestForRecordToSeries(
									(EventLocator) updateEvent.getLocator(),
									this);
				try {
					plannerRequest.send();
					updatetoSeriesSent = true;
					TestLog.info("Sent planner request. Wait for event to book");
					stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
				} catch (PlannerException e) {
					TestLog.info(mainClassName
							+ " onPlannerEvent() PlannerException while sending request  "
							+ e.getMessageId());
				}

			} else if (updateEvent.getBookingType() == BookingType.RECORD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_BOOKED
					&& !deleteSent && updatetoSeriesSent) {
				TestLog.debug("[onPlannerEvent] PlannerUpdateEvent. PLANNER_UPDATE_EVENT_TYPE_UPDATED");
				plannerRequest = pPMHelper1
						.createplannerRequestForDeleteSeries(
								(XTVEventLocator) updateEvent.getLocator(),
								this);
				try {
					plannerRequest.send();
					deleteSent = true;
					stall(PPMContantFields.WAIT_TIME_FOR_EVENT_DELETE);
				} catch (PlannerException e) {
					TestLog.info(" onPlannerEvent() PlannerException "
							+ e.getMessageId());
				}
			}

		}
	}
}
