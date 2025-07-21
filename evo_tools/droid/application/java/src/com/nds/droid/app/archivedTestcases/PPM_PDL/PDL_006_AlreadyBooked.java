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
 * 	 File Name			:	 PDL_001_PDLPlayBack.java            
 * 	 Author				:	 silambarasanm                  
 * 	 Date				:	 Feb 17, 2014           
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM_PDL;

import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.Locator;
import com.nds.epg.ppm.PlannerDownloadSessionConfig;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.ppm.PlannerRecordEvent;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.ppm.PlannerSessionConfig;
import com.nds.epg.ppm.PlannerSessionEvent;
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Download a PDL and Play it back
 * 
 */

public class PDL_006_AlreadyBooked extends TestCase implements
		PlannerEventListener, PlannerRequestListener {

	private String mainClassName = "PDL_006_AlreadyBooked ";
	private PPMHelper1 pPMHelper1;
	private boolean status;
	private PlannerRequest plannerRequest;
	private boolean bookingSucess;
	private boolean eventDeletedSucess;
	private PlannerUpdateEvent updateEvent;
	private PlannerRecordEvent recordEvent;
	private boolean sessionStarted;
	TimerManager timerManager;
	String title;

	private Locator xTVLocator;

	private IPEvent shortPDL;

	private PlannerDownloadSessionConfig sesConfig;
	private PlannerSessionEvent sessionEvent;
	private boolean sessionCompleted;
	private boolean sessionProgress;
	private boolean eventAlreadyBooked;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info(mainClassName + " [init] Entry");

		// Select service to be TBRed

		try {

			pPMHelper1 = PPMHelper1.getInstance(this);
			shortPDL = PPM_PDLSuite.ShortPDLEventList[0];

			// Create Session Config Info
			sesConfig = (PlannerDownloadSessionConfig) PlannerSessionConfig
					.getPlannerSessionConfig(PlannerParam.SessionParam.SessionType.DOWNLOAD);
			sesConfig
					.setSessionStartType(PlannerParam.SessionParam.SessionStartType.IMMEDIATE);
			sesConfig
					.setSessionQueueOption(PlannerParam.SessionParam.SessionQueueOption.ADD_TO_TOP);
			sesConfig
					.setSessionConfigInfo(PlannerParam.SessionParam.SessionConfigInfo.RESERVE_DISK_ON_START_FLAG);

			// Create planner request
			plannerRequest = pPMHelper1.createplannerRequestForPDL(sesConfig,
					shortPDL, this);

			plannerRequest.send();
			TestLog.info(mainClassName + " [init] Sent for PDL Booking");
			stall(PPMContantFields.WAIT_TIME_FOR_PDL_COMPLETE);
			status = true;
		} catch (PlannerException e) {
			TestLog.info(mainClassName + " [init] PlannerException"
					+ e.getMessageId());
			status = false;
		}

		return status;

	}

	public void execute() {

		// Cleanup the event after playing back
		plannerRequest = pPMHelper1.createplannerRequestForDelete(
				(XTVEventLocator) xTVLocator, this);
		try {
			plannerRequest.send();
			TestLog.info(mainClassName + " "
					+ ":streamStateChanged (): Sent Planner Request for delete");

			stall(PPMContantFields.WAIT_TIME_FOR_EVENT_DELETE);
		} catch (PlannerException e) {
			TestLog.info(mainClassName + " "
					+ ":streamStateChanged (): PlannerException"
					+ e.getMessageId());
		}

	}

	public void unInit() {

		TestLog.info(mainClassName + " [unInit] Entry");
		TestLog.info(mainClassName + " [unInit] bookingSucess " + bookingSucess);
		TestLog.info(mainClassName + " [unInit] sessionStarted "
				+ sessionStarted);
		TestLog.info(mainClassName + " [unInit] sessionProgress "
				+ sessionProgress);
		TestLog.info(mainClassName + " [unInit] sessionCompleted "
				+ sessionCompleted);
		TestLog.info(mainClassName + " [unInit] eventAlreadyBooked "
				+ eventAlreadyBooked);
		TestLog.info(mainClassName + " [unInit] eventDeletedSucess "
				+ eventDeletedSucess);

		boolean status = false;

		if (pPMHelper1 != null)
			status = pPMHelper1.destroyInstances(this);
		TestLog.info(mainClassName + " unInit() status " + status);

		if (bookingSucess && sessionStarted && sessionProgress
				&& sessionCompleted && eventAlreadyBooked && eventDeletedSucess) {
			TestLog.info(mainClassName + " [unInit] Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(mainClassName + " [unInit] Test case FAIL");
			setResult(FAIL);
		}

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
			eventAlreadyBooked = true;

		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			TestLog.info(mainClassName + "[onPlannerResponse] CANCEL SUCCESS ");
			eventDeletedSucess = true;

		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.ALREADY_BOOKED
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName + "[onPlannerResponse] CANCEL SUCCESS ");
			eventAlreadyBooked = true;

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

		TestLog.debug(mainClassName + "[onPlannerEvent] Entry  ");
		if (plannerEvent instanceof PlannerUpdateEvent) {

			TestLog.debug(mainClassName + "[onPlannerEvent] getBookingType "
					+ ((PlannerUpdateEvent) plannerEvent).getBookingType());
			TestLog.debug(mainClassName + "[onPlannerEvent]getEventType  "
					+ ((PlannerUpdateEvent) plannerEvent).getEventType());

			updateEvent = (PlannerUpdateEvent) plannerEvent;

			if (updateEvent.getBookingType() == BookingType.CONTENT_DOWNLOAD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_BOOKED) {
				TestLog.debug(mainClassName + "[onPlannerEvent] UPDATE PLANNER_UPDATE_EVENT_TYPE_BOOKED  ");
				xTVLocator = updateEvent.getLocator();

			} else if (updateEvent.getBookingType() == BookingType.CONTENT_DOWNLOAD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_CANCELLED) {
				TestLog.debug(mainClassName + "[onPlannerEvent] UDPATE PLANNER_UPDATE_EVENT_TYPE_CANCELLED  ");

			} else if (updateEvent.getBookingType() == BookingType.CONTENT_DOWNLOAD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_UPDATED) {
				TestLog.debug(mainClassName + "[onPlannerEvent] UPDATE PLANNER_UPDATE_EVENT_TYPE_UPDATED");

			}

		} else if (plannerEvent instanceof PlannerRecordEvent) {

			recordEvent = (PlannerRecordEvent) plannerEvent;
			TestLog.debug(mainClassName + "[onPlannerEvent] getNotificationType "
					+ recordEvent.getNotificationType());
			TestLog.debug(mainClassName + "[onPlannerEvent]getRecordReasonCode  "
					+ recordEvent.getRecordReasonCode());

			if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED) {
				TestLog.debug(mainClassName + "[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED  ");

			} else if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED) {
				TestLog.debug(mainClassName + "[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED  ");

			} else if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED) {
				TestLog.debug(mainClassName + "[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED  ");

			}

		} else if (plannerEvent instanceof PlannerSessionEvent) {

			sessionEvent = (PlannerSessionEvent) plannerEvent;
			TestLog.debug(mainClassName + "[onPlannerEvent] getSessionStatus "
					+ sessionEvent.getSessionStatus());
			TestLog.debug(mainClassName + "[onPlannerEvent]getSessionType  "
					+ sessionEvent.getSessionType());

			if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_STARTED) {

				TestLog.debug(mainClassName + "[onPlannerEvent] SESSION_STATUS_STARTED  ");
				sessionStarted = true;
			} else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_PROGRESS) {

				TestLog.debug(mainClassName + "[onPlannerEvent] SESSION_STATUS_PROGRESS  ");
				sessionProgress = true;
			} else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_COMPLETED) {

				TestLog.debug(mainClassName + "[onPlannerEvent] SESSION_STATUS_COMPLETED  ");
				sessionCompleted = true;

				sesConfig
						.setSessionStartType(PlannerParam.SessionParam.SessionStartType.MANUAL);
				sesConfig
						.setSessionQueueOption(PlannerParam.SessionParam.SessionQueueOption.ADD_TO_TOP);
				sesConfig
						.setSessionConfigInfo(PlannerParam.SessionParam.SessionConfigInfo.RESERVE_DISK_ON_START_FLAG);

				// Create planner request
				plannerRequest = pPMHelper1.createplannerRequestForPDL(
						sesConfig, shortPDL, this);

				try {
					plannerRequest.send();
					TestLog.info(mainClassName + " [init] Sent for PDL MANUAL");
					stall(PPMContantFields.WAIT_TIME_FOR_PDL_COMPLETE);
				} catch (PlannerException e) {
					TestLog.debug(mainClassName + "[onPlannerEvent]PlannerException  "
							+ e.getMessageId());
				}

			} else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_DESTROYED) {

				TestLog.debug(mainClassName + "[onPlannerEvent] SESSION_STATUS_DESTROYED  ");
			}

		}
	}

}