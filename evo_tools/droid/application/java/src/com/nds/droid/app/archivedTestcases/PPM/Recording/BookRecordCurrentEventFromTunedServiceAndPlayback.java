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
 * 	 File Name			:	 BookRecordCurrentEventFromTunedServiceAndPlayback            
 * 	 Author				:	 Asif Kamal                  
 * 	 Date				:	 May 30, 2016        
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM.Recording;

import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.helper.TwoStepPVRInitHelper;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerRecordEvent;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.ppm.PlannerResponseExtraData;
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.stream.PlaybackConfig;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.XTVEventLocator;

/*
 * TestCase Description - Book a current event of tuned service for booking type RECORD 
 * and do the playback once the record is started and clean up.
 */

public class BookRecordCurrentEventFromTunedServiceAndPlayback extends TestCase
		implements PlannerRequestListener, StreamStateListener,
		PlannerEventListener, TimerListener {
	private String mainClassName = "BookRecordCurrentEventFromTunedServiceAndPlayback ";
	private PPMHelper1 pPMHelper1;
	private PlannerRequest plannerRequest;
	private EventLocator dvbEventLocator;
	private ServiceList serList;
	private int indexOfService;
	private Service service;
	private boolean isTuneSucess;
	private boolean bookingSucess;
	private boolean recordStarted;
	private boolean isPlaybackSucess;
	private boolean recordCancelled;
	private boolean eventDeletedSucess;
	private TimerManager timerManager;
	private Event dvbEvent;
	private Locator xtvLocator;
	private static final int tenSecEventStartBuffer = 10 * 1000;
	private static final int fifteenSecForWaitTimeComplete = 15 * 1000;

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#init(java.lang.String,
	 * com.nds.droid.framework.testapp.TestCaseParam)
	 */
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(mainClassName + " init() entry");
		boolean status = false;

		if (TwoStepPVRInitHelper.pvrModeReady) {
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			TestLog.info(mainClassName + " init() service List size "
					+ serList.size());
			try {
				indexOfService = serList
						.findService(PPMContantFields.SERVICE_NUMBER_001);
				service = (Service) serList.elementAt(indexOfService);
				StreamManager.getInstance().registerListener(
						StreamStateListener.STREAM_STATE_LISTENER, this);
				serviceSelector.tuneToChannelByIndex(indexOfService);
				TestLog.info(mainClassName + " init()  Service name = "
						+ service.getServiceName());
				status = true;
				stall(PPMContantFields.WAIT_TIME_FOR_TUNE);
			} catch (Exception e) {
				TestLog.info(mainClassName + " init() Exception");
				PPMHelper1.PrintException(e, mainClassName);
			}
		}

		return status;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#execute()
	 */
	public void execute() {
		TestLog.info(mainClassName + " execute() entry : tune Sucess ??"
				+ isTuneSucess);
		try {
			TestLog.info(mainClassName + " execute()  Service name = "
					+ service.getServiceName());
		} catch (InvalidServiceException e1) {
			TestLog.info(mainClassName + " execute()  InvalidServiceException"
					+ e1.getMessageId());
		}
		if (isTuneSucess) {
			boolean isFutureEvent = false;
			boolean isSeriesEvent = false;

			pPMHelper1 = PPMHelper1.getInstance(this);
			dvbEvent = pPMHelper1.getEvent(service, isFutureEvent,
					isSeriesEvent);
			dvbEventLocator = dvbEvent.getEventLocator();
			plannerRequest = pPMHelper1.createPlannerRequestforRecord(
					dvbEventLocator, this);

			try {
				// send planner request
				plannerRequest.send();
				TestLog.info("Sent planner request. Wait for event to book");
				stall(PPMContantFields.WAIT_TIME_FOR_RECORD);
			} catch (PlannerException e) {
				TestLog.info(mainClassName
						+ " execute() PlannerException while sending request  "
						+ e.getMessageId());
			}
		} else {
			TestLog.info(mainClassName + " execute() tune is not sucess ");
		}
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#unInit()
	 */
	public void unInit() {
		TestLog.info(mainClassName + " unInit() Entry");
		TestLog.info(mainClassName + " unInit() bookingSucess " + bookingSucess);
		TestLog.info(mainClassName + " unInit() notificationRecieved "
				+ recordStarted);
		TestLog.info(mainClassName + " unInit() eventDeletedSucess "
				+ eventDeletedSucess);
		if (pPMHelper1 != null) {
			boolean status = pPMHelper1.destroyInstances(this);
			TestLog.info(mainClassName + " unInit() status " + status);
		}
		if (timerManager != null)
			timerManager.deRegisterTimerListener(this);

		try {
			StreamManager.getInstance().deRegisterListener(
					StreamStateListener.STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.info(mainClassName + " unInit()  InvalidParameterException"
					+ e.getMessageId());
		}

		if (recordStarted && bookingSucess && isPlaybackSucess
				&& recordCancelled && eventDeletedSucess) {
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

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.ppm.PlannerRequestListener#onPlannerResponse(com.nds.epg.
	 * ppm.PlannerResponseEvent)
	 */
	public void onPlannerResponse(PlannerResponseEvent event) {
		TestLog.info(mainClassName
				+ " onPlannerResponse() planner response Event "
				+ event.getRequestStatus());
		TestLog.info(mainClassName
				+ " notifyPlannerResponse() Event locator: "
				+ event.getExtraData().getValue(
						PlannerResponseExtraData.DESTINATION_LOCATOR));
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

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.stream.StreamStateListener#streamStateChanged(int, int)
	 */
	public void streamStateChanged(int streamType, int newState) {

		TestLog.info(mainClassName + " streamStateChanged() streamtype "
				+ streamType + " newState " + newState);
		if (streamType == StreamType.LIVE
				&& newState == StreamState.STREAM_STATE_STARTED) {
			if (!isTuneSucess) {
				isTuneSucess = true;
				stall(PPMContantFields.CLEAR_WAITING_TIME);
			}
		} else if (streamType == StreamType.PLAYBACK
				&& newState == StreamState.STREAM_STATE_STARTED) {
			if (!isPlaybackSucess) {
				isPlaybackSucess = true;
				TestLog.info("isPlaybackSucess " + isPlaybackSucess);
				try {
					StreamManager.getInstance().getStream().stop();
					stall(PPMContantFields.WAIT_TIME_FOR_STREAM_PROCESS);
				} catch (StreamException e) {
					TestLog.info(mainClassName
							+ " streamStateChanged() StreamException"
							+ e.getMessageId());
				}
			}

		} else if (streamType == StreamType.PLAYBACK
				&& newState == StreamState.STREAM_STATE_STOPPED) {
			plannerRequest = pPMHelper1.createplannerRequestForDelete(
					(XTVEventLocator) xtvLocator, this);
			try {
				plannerRequest.send();
				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_DELETE);
			} catch (PlannerException e) {
				TestLog.info(mainClassName
						+ " [streamStateChanged] PlannerException "
						+ e.getMessageId());
			}
		}
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.ppm.PlannerEventListener#onPlannerEvent(com.nds.epg.ppm.
	 * PlannerEvent)
	 */
	public void onPlannerEvent(PlannerEvent event) {
		TestLog.info(mainClassName + "[onPlannerEvent] Entry ");
		TestLog.info(mainClassName + "[onPlannerEvent] Event Locator "
				+ event.getLocator());

		if (event instanceof PlannerRecordEvent
				&& ((PlannerRecordEvent) event).getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED) {
			TestLog.info(mainClassName
					+ "[onPlannerEvent] PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED");
			xtvLocator = event.getLocator();
			if (!recordStarted) {
				try {
					if (dvbEventLocator
							.compareLocator(((XTVEventLocator) xtvLocator)
									.getEventLocator())) {
						TestLog.info(mainClassName
								+ "[onPlannerEvent] Same event locator");
					} else {
						TestLog.info(mainClassName
								+ "[onPlannerEvent] NOT Same event locator");
						return;
					}
				} catch (InvalidLocatorException e) {
					TestLog.info(mainClassName
							+ "[onPlannerEvent] InvalidLocatorException"
							+ e.getMessageId());
					return;
				}
				
				timerManager = TimerManager.getInstace();
				try {
					timerManager.registerTimerListener(this);
					TestLog.info("TimerListener is registered");
				} catch (InvalidParameterException e) {
					TestLog.debug("[" + mainClassName
							+ "][onPlannerEvent()] InvalidParameterException"
							+ e.getMessageId());
				}
				
				if (PPMHelper1.getEventStartWaitTime(dvbEvent) >= 0) {
					// starting timer for event to start.
					stall(PPMHelper1.getEventStartWaitTime(dvbEvent)
							+ fifteenSecForWaitTimeComplete);
					timerManager.setWaitTime(PPMHelper1
							.getEventStartWaitTime(dvbEvent)
							+ tenSecEventStartBuffer);
				} else {
					// waiting for 10 Secs recording to happen before requesting for playback.
					stall(fifteenSecForWaitTimeComplete);
					timerManager.setWaitTime(tenSecEventStartBuffer);
					TestLog.info("waiting for 10 Secs recording to happen before requesting for playback...");
				}
				recordStarted = true;
			}
		} else if (event instanceof PlannerUpdateEvent
				&& ((PlannerUpdateEvent) event).getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_CANCELLED) {
			recordCancelled = true;
			TestLog.info(mainClassName
					+ "[onPlannerEvent] PLANNER_UPDATE_EVENT_TYPE_CANCELLED");
		} else if (((PlannerRecordEvent) event).getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED) {
			TestLog.info(mainClassName
					+ "[onPlannerEvent] PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED");
		}

	}

	private void startPlayback() {
		try {
			StreamManager.getInstance().playback(xtvLocator,
					PlaybackConfig.PLAYBACK_OFFSET_START);
			stall(PPMContantFields.WAIT_TIME_FOR_TUNE);
		} catch (InvalidParameterException e) {
			TestLog.info(mainClassName
					+ "[startPlayback] InvalidParameterException"
					+ e.getMessageId());
		} catch (StreamException e) {
			TestLog.info(mainClassName + "[startPlayback] StreamException"
					+ e.getMessageId());
		}
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.app.helper.TimerListener#waitTimeComplete()
	 */
	public void waitTimeComplete() {
		TestLog.debug(" Inside waitTimeComplete() " + mainClassName);
		startPlayback();
		TestLog.debug(" Leaving waitTimeComplete() " + mainClassName);
	}

}
