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
import com.nds.epg.appbase.InvalidParameterException;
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
import com.nds.epg.ppm.PlannerSessionControlData;
import com.nds.epg.ppm.PlannerSessionEvent;
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.stream.PlaybackConfig;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Download a PDL and Play it back
 * 
 */

public class PDL_017_BookNormallyStoppedPDL extends TestCase implements
		PlannerEventListener, PlannerRequestListener, StreamStateListener {

	private String mainClassName = "PDL_017_BookNormallyStoppedPDL ";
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
	private boolean streamStarted;
	private boolean sessionProgress;
	private boolean playBackSuccess;
	private boolean sessionStopped;
	private boolean sessionDestroyed;
	private boolean bookedAfterStopping;
	private boolean SentForbookedAfterStopping;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info(mainClassName + " [init] Entry");

		// Select service to be TBRed

		try {

			StreamManager.getInstance().registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);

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

			TestLog.info(mainClassName + " [init] IP event Name:"
					+ shortPDL.getEventName());
			TestLog.info(mainClassName + " [init] IP event URL:"
					+ shortPDL.getEventURL());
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
		} catch (InvalidParameterException e) {
			TestLog.info(mainClassName + " [init] InvalidParameterException"
					+ e.getMessageId());
		}

		return status;

	}

	public void execute() {

		TestLog.info(mainClassName + " [execute] Block Entry ");

		if (sessionStopped && sessionDestroyed) {

			// Playing back the recorded event
			try {
				PlaybackConfig playBackConfig = PlaybackConfig
						.getPlaybackConfig();
				playBackConfig
						.setPosition(PlaybackConfig.PLAYBACK_OFFSET_START);
				TestLog.info("SetPosition PLAYBACK_OFFSET_START");

				if (xTVLocator != null) {
					StreamManager.getInstance().playback(xTVLocator,
							playBackConfig);
					TestLog.info("Playback called");
					stall(PPMContantFields.WAIT_TIME_FOR_RECORD);
				}
			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException" + e.getMessageId());
				setResult(FAIL);
			} catch (StreamException e) {
				TestLog.info("StreamException" + e.getMessageId());
				setResult(FAIL);
			} catch (Exception e) {
				TestLog.info("Exception" + e.getMessage());
				setResult(FAIL);
			}

		}
		TestLog.info(mainClassName + " [execute] Block Exit ");

	}

	public void unInit() {

		TestLog.info(mainClassName + " [unInit] Entry");
		TestLog.info(mainClassName + " [unInit] bookingSucess " + bookingSucess);
		TestLog.info(mainClassName + " [unInit] sessionStarted "
				+ sessionStarted);
		TestLog.info(mainClassName + " [unInit] sessionStopped "
				+ sessionStopped);
		TestLog.info(mainClassName + " [unInit] sessionDestroyed "
				+ sessionDestroyed);
		TestLog.info(mainClassName + " [unInit] sessionProgress "
				+ sessionProgress);
		TestLog.info(mainClassName + " [unInit] playBackSuccess "
				+ playBackSuccess);
		TestLog.info(mainClassName + " [unInit] SentForbookedAfterStopping "
				+ SentForbookedAfterStopping);
		TestLog.info(mainClassName + " [unInit] bookedAfterStopping "
				+ bookedAfterStopping);
		TestLog.info(mainClassName + " [unInit] eventDeletedSucess "
				+ eventDeletedSucess);

		boolean status = false;

		if (pPMHelper1 != null)
			status = pPMHelper1.destroyInstances(this);
		TestLog.info(mainClassName + " unInit() status " + status);

		try {
			StreamManager.getInstance().deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.info(mainClassName + " unInit() InvalidParameterException "
					+ e.getMessageId());
		}

		if (bookingSucess && sessionStarted && sessionProgress
				&& sessionDestroyed && sessionStopped && eventDeletedSucess) {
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
			// Delete booked-again PDL
			plannerRequest = pPMHelper1.createplannerRequestForDelete(
					(XTVEventLocator) xTVLocator, this);
			try {
				plannerRequest.send();
				TestLog.info(mainClassName
						+ "[onPlannerEvent] Sent Planner Request for delete");

				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_DELETE);
			} catch (PlannerException e) {
				TestLog.info(mainClassName
						+ "[onPlannerEvent] PlannerException"
						+ e.getMessageId());
			}
			

		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			TestLog.info(mainClassName + "[onPlannerResponse] CANCEL SUCCESS ");
			eventDeletedSucess = true;

		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.SESSION_CONTROL) {
			TestLog.info(mainClassName
					+ "[onPlannerResponse] SESSION_CONTROL SUCCESS ");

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

		TestLog.info(mainClassName + "[onPlannerEvent] Entry  ");
		if (plannerEvent instanceof PlannerUpdateEvent) {

			TestLog.info(mainClassName + "[onPlannerEvent] getBookingType "
					+ ((PlannerUpdateEvent) plannerEvent).getBookingType());
			TestLog.info(mainClassName + "[onPlannerEvent]getEventType  "
					+ ((PlannerUpdateEvent) plannerEvent).getEventType());

			updateEvent = (PlannerUpdateEvent) plannerEvent;

			if (updateEvent.getBookingType() == BookingType.CONTENT_DOWNLOAD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_BOOKED) {
				TestLog.info(mainClassName
						+ "[onPlannerEvent] UPDATE PLANNER_UPDATE_EVENT_TYPE_BOOKED  ");
				if (!SentForbookedAfterStopping) {
					xTVLocator = updateEvent.getLocator();
				} else {
					bookedAfterStopping = true;
					// Delete booked-again PDL
					plannerRequest = pPMHelper1.createplannerRequestForDelete(
							(XTVEventLocator) xTVLocator, this);
					try {
						plannerRequest.send();
						TestLog.info(mainClassName
								+ "[onPlannerEvent] Sent Planner Request for delete");

						stall(PPMContantFields.WAIT_TIME_FOR_EVENT_DELETE);
					} catch (PlannerException e) {
						TestLog.info(mainClassName
								+ "[onPlannerEvent] PlannerException"
								+ e.getMessageId());
					}
				}

			} else if (updateEvent.getBookingType() == BookingType.CONTENT_DOWNLOAD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_CANCELLED) {
				TestLog.info(mainClassName
						+ "[onPlannerEvent] UDPATE PLANNER_UPDATE_EVENT_TYPE_CANCELLED  ");

			} else if (updateEvent.getBookingType() == BookingType.CONTENT_DOWNLOAD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_UPDATED) {
				TestLog.info(mainClassName
						+ "[onPlannerEvent] UPDATE PLANNER_UPDATE_EVENT_TYPE_UPDATED");

			}

		} else if (plannerEvent instanceof PlannerRecordEvent) {

			recordEvent = (PlannerRecordEvent) plannerEvent;
			TestLog.info(mainClassName
					+ "[onPlannerEvent] getNotificationType "
					+ recordEvent.getNotificationType());
			TestLog.info(mainClassName
					+ "[onPlannerEvent]getRecordReasonCode  "
					+ recordEvent.getRecordReasonCode());

			if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED) {
				TestLog.info(mainClassName
						+ "[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED  ");

			} else if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED) {
				TestLog.info(mainClassName
						+ "[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED  ");

			} else if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED) {
				TestLog.info(mainClassName
						+ "[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED  ");

			}

		} else if (plannerEvent instanceof PlannerSessionEvent
				&& !bookedAfterStopping) {

			sessionEvent = (PlannerSessionEvent) plannerEvent;
			TestLog.info(mainClassName + "[onPlannerEvent] getSessionStatus "
					+ sessionEvent.getSessionStatus());
			TestLog.info(mainClassName + "[onPlannerEvent]getSessionType  "
					+ sessionEvent.getSessionType());

			if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_STARTED) {

				TestLog.info(mainClassName
						+ "[onPlannerEvent] SESSION_STATUS_STARTED  ");
				sessionStarted = true;
			} else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_PROGRESS) {

				TestLog.info(mainClassName
						+ "[onPlannerEvent] SESSION_STATUS_PROGRESS  ");
				if (!sessionProgress) {
					sessionProgress = true;
					PlannerSessionControlData PlannerSessCntrlData = PlannerSessionControlData
							.getPlannerSessionControlData();
					PlannerSessCntrlData
							.setOperationType(PlannerParam.SessionParam.SessionOperationType.STOP);
					PlannerSessCntrlData
							.setStopOption(PlannerParam.SessionParam.SessionStopOption.NORMAL);

					plannerRequest = pPMHelper1
							.createplannerRequestForPDLSessionControl(
									PlannerSessCntrlData,
									(XTVEventLocator) sessionEvent.getLocator(),
									this);
					try {
						plannerRequest.send();
					} catch (PlannerException e) {
						TestLog.info(mainClassName
								+ "[onPlannerEvent] PlannerException  "
								+ e.getMessageId());
					}
					stall(PPMContantFields.WAIT_TIME_FOR_PDL_COMPLETE);
				}

			} else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_COMPLETED) {

				TestLog.info(mainClassName
						+ "[onPlannerEvent] SESSION_STATUS_COMPLETED  ");

			} else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_STOPPED) {

				TestLog.info(mainClassName
						+ "[onPlannerEvent] SESSION_STATUS_STOPPED ");
				TestLog.info(mainClassName
						+ "[onPlannerEvent] getSessionData"
						+ sessionEvent
								.getSessionData(PlannerSessionEvent.SESSION_DATA_TYPE_REASON));
				sessionStopped = true;

			} else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_DESTROYED) {

				TestLog.info(mainClassName
						+ "[onPlannerEvent] SESSION_STATUS_DESTROYED  ");
				sessionDestroyed = true;
			} else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_ERROR_OCCURED) {

				TestLog.info(mainClassName
						+ "[onPlannerEvent] SESSION_STATUS_ERROR_OCCURED  ");
			}

		}
	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.info(mainClassName
				+ "[streamStateChanged]Callback for streamstateChanged");
		TestLog.info(mainClassName + "[streamStateChanged] StreamType : "
				+ streamType + "and NewState : " + newState);

		if ((newState == StreamStateListener.STREAM_STARTED) && !streamStarted
				&& (StreamType.PLAYBACK == streamType)) {
			TestLog.info(mainClassName + "[streamStateChanged]STREAM_STARTED 1");
			try {
				streamStarted = true;
				TestLog.info(mainClassName
						+ "[streamStateChanged] STREAM_STARTED");
				StreamManager.getInstance().getStream().stop();
				TestLog.info(mainClassName + "[streamStateChanged] stop sent");
				stall(PPMContantFields.WAIT_TIME_FOR_TUNE);
			} catch (StreamException e) {
				TestLog.info(mainClassName
						+ "[streamStateChanged]Stream Exception in stream state changed "
						+ e.getMessageId());
				playBackSuccess = false;
			}
		}
		if ((newState == StreamStateListener.STREAM_STOPPED) && streamStarted) {
			TestLog.info(mainClassName
					+ "[streamStateChanged] STREAM_STOPPED : Testcase Passed");
			playBackSuccess = true;
			try {
				StreamManager.getInstance().deRegisterListener(
						StreamListener.STREAM_STATE_LISTENER, this);
			} catch (InvalidParameterException e) {
				TestLog.info(mainClassName
						+ "[streamStateChanged]InvalidParameterException in uninit "
						+ e.getMessageId());
				playBackSuccess = true;
			}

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

			TestLog.info(mainClassName + " [streamStateChanged] IP event Name:"
					+ shortPDL.getEventName());
			TestLog.info(mainClassName + " [streamStateChanged] IP event URL:"
					+ shortPDL.getEventURL());
			// Create planner request
			plannerRequest = pPMHelper1.createplannerRequestForPDL(sesConfig,
					shortPDL, this);

			try {
				plannerRequest.send();
				TestLog.info(mainClassName
						+ " [streamStateChanged] Sent for PDL Booking after Stopping");
				stall(PPMContantFields.WAIT_TIME_FOR_PDL_COMPLETE);
				SentForbookedAfterStopping = true;
			} catch (PlannerException e) {
				TestLog.info(mainClassName
						+ " [streamStateChanged] PlannerException"
						+ e.getMessageId());
			}

		}

	}

}