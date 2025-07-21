/*****************************************************************************
 *  
Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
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
 * 	 File Name			:	 TBR_001_BookSingleSequenceNPlayBack.java            
 * 	 Author				:	 silambarasanm                  
 * 	 Date				:	 Oct 24, 2013           
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM.TBR;

import com.nds.core.content.Content;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.Locator;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.ppm.PlannerParam.TBRFrequency;
import com.nds.epg.ppm.PlannerRecordEvent;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Book a single TBR with sequence MONDAY,TUESDAY,WEDNESDAY..SUNDAY.
 * 
 */

public class TBR_030_BookTwoMultipleSameTime extends TestCase implements
		PlannerEventListener, PlannerRequestListener {

	private String mainClassName = "TBR_030_BookTwoMultipleSameTime ";
	private static final int ONE_MIN = 60 * 1000;
	private ServiceList serList;
	private int indexOfService;
	private Service service;
	private PPMHelper1 pPMHelper1;
	private boolean status;
	private ServiceLocator serviceLocator;
	private PlannerRequest plannerRequest;
	private boolean bookingSucess;
	private PlannerUpdateEvent updateEvent;
	private PlannerRecordEvent recordEvent;
	TimerManager timerManager;
	String title;

	private GlobalSearchProvider globalSearchProvider;
	private Locator xTVLocator;
	private int recordStartTime;
	private int recordDuration;
	private boolean multipleRequestSent;
	private boolean testCase;
	private boolean deleteSuccess;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info(mainClassName + " [init] Entry");

		// Select service to be TBRed

		try {

			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			TestLog.info(mainClassName + " init() serList size "
					+ serList.size());
			indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_101);
			service = (Service) serList.elementAt(indexOfService);
			TestLog.info(mainClassName + " [init] Service Name"
					+ service.getServiceName());
			serviceLocator = service.getServiceLocator();

			// Fill planner request Info to create planner request
			title = "TBR_SINGLE_RECORD";
			recordStartTime = EPGTime.getLocalCurrentTime()
					+ PPMContantFields.FUTURE_TIME_SECS;
			recordDuration = ONE_MIN;
			pPMHelper1 = PPMHelper1.getInstance(this);
			// Create planner request
			plannerRequest = pPMHelper1.createplannerRequestForTBRMultiple(
					serviceLocator, title, recordStartTime, recordDuration,
					TBRFrequency.WEEKLY, this);

			plannerRequest.send();
			TestLog.info(mainClassName + " [init] Sent for TBR Record");
			stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
			status = true;
		} catch (PlannerException e) {
			TestLog.info(mainClassName + " [init] PlannerException"
					+ e.getMessageId());
			status = false;
		} catch (ServiceNotFoundException e) {
			TestLog.info(mainClassName + " [init] ServiceNotFoundException"
					+ e.getMessageId());
			status = false;
		} catch (InvalidServiceException e) {
			TestLog.info(mainClassName + " [init] InvalidServiceException"
					+ e.getMessageId());
			status = false;
		}

		return status;

	}

	public void execute() {

		TestLog.info(mainClassName + " [execute] Entry");
		if (testCase) {

			plannerRequest = pPMHelper1.createplannerRequestForDeleteSeries(
					(XTVEventLocator) xTVLocator, this);
			try {
				plannerRequest.send();
				TestLog.info(mainClassName + " "
						+ ":execute (): Sent Planner Request for delete");

				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_DELETE);
			} catch (PlannerException e) {
				TestLog.info(mainClassName + " "
						+ ":execute (): PlannerException" + e.getMessageId());
			}
		}

	}

	public void unInit() {

		TestLog.info(mainClassName + " [unInit] Entry");
		TestLog.info(mainClassName + " [unInit] bookingSucess " + bookingSucess);
		TestLog.info(mainClassName + " [unInit] deleteSuccess " + deleteSuccess);
		TestLog.info(mainClassName + " [unInit] testCase " + testCase);

		boolean status = false;

		if (pPMHelper1 != null)
			status = pPMHelper1.destroyInstances(this);
		TestLog.info(mainClassName + " unInit() status " + status);
		if (globalSearchProvider != null) {
			try {
				globalSearchProvider.dispose();
			} catch (GlobalSearchException e) {
				TestLog.info(mainClassName + " [unInit] GlobalSearchException"
						+ e.getMessageId());
			}
		}
		if (testCase && deleteSuccess) {
			TestLog.info(mainClassName + " [unInit] Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(mainClassName + " [unInit] Test case FAIL");
			setResult(FAIL);
		}

		serList = null;
		service = null;
		pPMHelper1 = null;
		System.gc();
		TestLog.info(mainClassName + " [unInit] Exit");

	}

	public void onPlannerResponse(PlannerResponseEvent responseEvent) {

		TestLog.info(mainClassName + " [onPlannerResponse] getRequestStatus "
				+ responseEvent.getRequestStatus());

		TestLog.info(mainClassName
				+ " [onPlannerResponse]getRequestType "
				+ responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType());

		if (responseEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName
					+ "[onPlannerResponse] Booking SUCCESS :  ");
			bookingSucess = true;

		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.FAILED
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName + "[onPlannerResponse] Booking FAIL :  ");

		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			TestLog.info(mainClassName + "[onPlannerResponse] CANCEL SUCCESS ");

			deleteSuccess = true;

		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.ALREADY_BOOKED
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName
					+ "[onPlannerResponse] ALREADY BOOKED :  ");
			testCase = true;

		} else {
			TestLog.info(mainClassName
					+ "onPlannerResponse Booking is fail : Test cases fail");
		}

		boolean isDestroyed = pPMHelper1.destroyPlannerRequest(responseEvent
				.getPlannerRequest());
		TestLog.info(mainClassName
				+ "onPlannerResponse() is planner request destroyed "
				+ isDestroyed);

	}

	public void onPlannerEvent(PlannerEvent plannerEvent) {

		TestLog.debug("[onPlannerEvent] Entry  ");
		if (plannerEvent instanceof PlannerUpdateEvent) {

			TestLog.debug("[onPlannerEvent] getBookingType "
					+ ((PlannerUpdateEvent) plannerEvent).getBookingType());
			TestLog.debug("[onPlannerEvent]getEventType  "
					+ ((PlannerUpdateEvent) plannerEvent).getEventType());

			updateEvent = (PlannerUpdateEvent) plannerEvent;

			if (updateEvent.getBookingType() == BookingType.RECORD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_BOOKED) {
				TestLog.debug("[onPlannerEvent] UPDATE PLANNER_UPDATE_EVENT_TYPE_BOOKED  ");

				if (!multipleRequestSent) {
					xTVLocator = updateEvent.getLocator();
					// Create planner request
					try {
						plannerRequest = pPMHelper1
								.createplannerRequestForTBRMultiple(
										serviceLocator, title, recordStartTime,
										recordDuration, TBRFrequency.WEEKLY,
										this);
						plannerRequest.send();
						multipleRequestSent = true;
						TestLog.debug("[onPlannerEvent] Planner Request sent for Multiple TBR Again ");
					} catch (PlannerException e) {
						TestLog.debug("[onPlannerEvent] PLANNER_UPDATE_EVENT_TYPE_BOOKED: PlannerException  "
								+ e.getMessageId());
					}
					TestLog.info(mainClassName + " [init] Sent for TBR Record");
					stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
				}

			} else if (updateEvent.getBookingType() == BookingType.RECORD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_CANCELLED) {
				TestLog.debug("[onPlannerEvent] UDPATE PLANNER_UPDATE_EVENT_TYPE_CANCELLED  ");

			} else if (updateEvent.getBookingType() == BookingType.RECORD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_UPDATED) {
				TestLog.debug("[onPlannerEvent] UPDATE PLANNER_UPDATE_EVENT_TYPE_UPDATED");

			}

		} else if (plannerEvent instanceof PlannerRecordEvent) {

			recordEvent = (PlannerRecordEvent) plannerEvent;
			TestLog.debug("[onPlannerEvent] getNotificationType "
					+ recordEvent.getNotificationType());
			TestLog.debug("[onPlannerEvent]getRecordReasonCode  "
					+ recordEvent.getRecordReasonCode());

			if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED) {
				TestLog.debug("[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED  ");

			} else if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED) {
				TestLog.debug("[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED  ");

			} else if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED) {
				TestLog.debug("[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED  ");

			}

		}
	}

}