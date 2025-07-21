/* ***************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   MHC Droid
 *  Task/Module Name        :   com.nds.droid.app.testcases.nSR
 *  File Name               :   NSR_021_LiveTunerConflictCreation.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.nSRAjs;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamSpeedListener;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ConflictInfo;
import com.nds.epg.xtvsi.rcm.ConflictListenerEx;
import com.nds.epg.xtvsi.rcm.ConflictReason;
import com.nds.epg.xtvsi.rcm.ConflictType;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

/**
 * 
 * <strong>TestCase title: Record Multiple Event And PlayBack With Trick Modes
 * </strong><br>
 * 
 * <p>
 * <h5>Test Case steps</h5>
 * <ol>
 * <li>Get the N no of services from service list</li>
 * <li>Get an N number of current event from N number of Services .</li>
 * <li>Put N number of event to record using API xtvMgr.addEventBooking(event,
 * options) and wait for record started notification in
 * recordNotification(EventLocator eventLocator, int type, int reason) call back
 * method</li>
 * <li>after getting N record start notification play the each event</li>
 * <li>After play back start apply trick modes</li>
 * <li>Criteria to pass the test cases : should get streamSpeedChanged
 * notification with valid speed</li>
 * </ol>
 * </p>
 * <p>
 * <h5>Note</h5>
 * <ol>
 * <li>Before recording an event canceling and deleting all XTV event from
 * catalog or planner .</li>
 * <li>In unInit() of test cases canceling and deleting all XTV event from
 * catalog or planner</li>
 * </ol>
 * 
 * </p>
 * 
 * 
 * */
public class NSR_030_RecordMultipleEventAndPlayBackWithTrickModes extends
		TestCase implements RecordListener, XTVEventListener,
		ConflictListenerEx, StreamStateListener, TimerListener,
		StreamSpeedListener {

	private Service service;
	private RecordHelper recordHelper = null;
	public boolean ignoreSupriousNotifications = false;
	private StreamManager streamManager = null;
	private ResourceConflictManager resourceConflictManager = null;
	private DVBEventList eventList = null;
	private EPGServiceList epgServiceList = null;
	private boolean resultStatus;
	private int noOfTuners;
	private Event event;
	private Event[] events;
	private TimerManager timerManager;
	private int noOfRecord;
	private int noOfRecoreded;
	private int playbackStarted;

	public boolean init(String id, TestCaseParam param) {
		TestLog
				.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes : init() start ");

		noOfTuners = nSRAjsSuite.noOfTuners;
		recordHelper = new RecordHelper();
		resourceConflictManager = ResourceConflictManager.getInstance();
		streamManager = StreamManager.getInstance();
		timerManager = TimerManager.getInstace();

		try {
			timerManager.registerTimerListener(this);
			streamManager.registerListener(STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e1) {
			TestLog
					.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes : init() invalid paramete exception ");
		}
		events = new Event[noOfTuners];

		try {
			/*
			 * To register record notifications using registerRecordListener()
			 * API
			 */
			recordHelper.registerRecordListener(this, this);

			/*
			 * To register conflict Tuner Management using
			 * registerConflictEventListenerEx() API
			 */
			resourceConflictManager.registerConflictEventListenerEx(
					ResourceConflictManager.MASK_ALL, this);

			// registering stream state changed using registerListener() API
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);

			// getting ServiceList from nSRAjsSuite
			epgServiceList = nSRAjsSuite.getEpgServiceList();

			for (int index = 0; index < noOfTuners; index++) {
				service = (Service) epgServiceList.get(index);
				TestLog
						.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes : init() service  "
								+ service.getServiceName());
				DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
						.getDVBEventFilter();
				/*
				 * setting start time as current time in DVBEventFilter object
				 * using setEventFilterStartTime() API
				 */
				eventFilter
						.setEventFilterStartTime(EPGTime.getUTCCurrentTime());

				eventList = (DVBEventList) service
						.getServiceEventList(eventFilter);
				TestLog
						.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes : siTableAquired() Size of Event List of service1 is = "
								+ eventList.size());
				if ((eventList != null) && (eventList.size() > 0)) {
					/*
					 * getting current event1 from eventList using
					 * getCurrentEvent() API
					 */
					event = recordHelper.getCurrentEvent(eventList);
					TestLog
							.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes : init() event  "
									+ event.getEventName());
					events[index] = event;
				}
			}
			for (int i = 0; i < events.length; i++) {
				Event ev = events[i];
				TestLog.info(" event name " + ev.getEventName());
			}

			timerManager.setWaitTime(nSRAjsSuite.WAIT_FOR_20_SEC);
			stall(2 * noOfTuners * nSRAjsSuite.WAIT_FOR_ONE_MIN);

		} catch (InvalidServiceException e) {
			TestLog.info("IllegalArgumentException in getServiceName() "
					+ e.getMessageId());
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in getServiceName() ");
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_030_RecordMultipleEventAndPlayBackWithTrickModes][init()] Exception Caught:InvalidParameterException ");
		} catch (InvalidEventFilterException e) {
			TestLog
					.info(" [NSR_030_RecordMultipleEventAndPlayBackWithTrickModes][init()] Exception Caught:InvalidEventFilterException ");
		}

		return true;
	}

	public void execute() {
		TestLog
				.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes : execute() start ");
		try {
			XTVManager xtvMgr = XTVManager.getInstance();
			XTVEventFilter xEventFilter = (XTVEventFilter) XTVEventFilter
					.getXTVEventFilter();
			xEventFilter.setXTVFilterType(XTVFilterType.RECORD);
			XTVEventList xEventList = (XTVEventList) xtvMgr.getXTVEventList(
					xEventFilter, XTVSortType.EVENT_START_TIME);
			TestLog
					.info("[RecordHelper][deleteAllRecords()] xEventList Size before delete =  "
							+ xEventList.size());
			for (int i = 0; i < xEventList.size(); i++) {
				XTVEvent xtvEvent = (XTVEvent) xEventList.elementAt(i);
				recordHelper.cancelXTVEvent(xtvEvent,
						CancelOption.USER_RECORD_SUSPEND);
			}
		} catch (BookingException e) {
			TestLog.info("BookingException : execute() start ");

		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException : execute() start ");
		}

	}

	// get stream notification
	public void streamStateChanged(int streamType, int newState) {
		TestLog
				.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes : streamStateChanged() streamType is "
						+ streamType + " and newState is " + newState);

		if (streamType == StreamType.PLAYBACK
				&& newState == StreamStateListener.STREAM_STARTED) {
			TestLog
					.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes : streamStateChanged() inside STREAM_STARTED and PlayBack "
							+ playbackStarted);
			playbackStarted++;
			if (playbackStarted == noOfTuners) {
				resultStatus = true;
				TestLog
						.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes ");
				try {
					streamManager.registerListener(STREAM_SPEED_LISTENER, this);
					TestLog.info("STREAM_SPEED_LISTENER registered");
					streamManager.getStream().setSpeed(2000);
					TestLog.info("STREAM Trick modes DONE");
					stall(nSRAjsSuite.WAIT_FOR_ONE_MIN);
				} catch (StreamException streamexception) {
					TestLog.info("StreamException : "
							+ streamexception.getMessageId());
				} catch (IllegalArgumentException illegalargumentexception) {
					TestLog.info("IllegalArgumentException : "
							+ illegalargumentexception.getMessage());
				} catch (InvalidParameterException invalidparameterexception) {
					TestLog.info("InvalidParameterException : "
							+ invalidparameterexception.getMessage());
				}

			}

		}

	}

	// get record notification
	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		TestLog
				.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes : recordNotification Received notification EventLocator : "
						+ eventLocator
						+ " type : "
						+ type
						+ " reason : "
						+ reason);

		if (type == RecordNotificationType.RECORD_STARTED) {
			TestLog
					.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes : recordNotification() recording has Started noOfRecoreded "
							+ noOfRecoreded);

			noOfRecoreded++;
			if (noOfRecoreded == noOfTuners) {
				resultStatus = true;
				// play back all events
				try {
					timerManager.deRegisterTimerListener(null);
					timerManager.registerTimerListener(new TimerMangerImpl());
					timerManager.setWaitTime(nSRAjsSuite.WAIT_FOR_30_SEC);
					stall(noOfTuners * nSRAjsSuite.WAIT_FOR_ONE_MIN);
				} catch (InvalidParameterException e1) {
					TestLog.info("InvalidParameterException");

					e1.printStackTrace();
				}

			}

		} else {
			TestLog
					.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes : recordNotification Record Start has failed.....");
		}
	}

	// fail test case if conflict Notification
	public void conflictNotificationEx(ConflictInfo conflictInfo) {
		TestLog
				.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes : conflictNotification() conflictInfo : "
						+ conflictInfo);

		if (conflictInfo.getConflictType() == ConflictType.TUNER_IMMEDIATE) {
			TestLog
					.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes : conflictNotification() ConflictType.TUNER_IMMEDIATE notification Recieved");
			if (conflictInfo.getConflictReason() == ConflictReason.LIVE_CHANNEL_CHANGE) {
				TestLog
						.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes : conflictNotification() ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, PASS");
				resultStatus = false;
			} else {
				if (conflictInfo.getConflictReason() == ConflictReason.RECORD_STARTING
						&& recordHelper.isBoundaryCondition()) {
					TestLog
							.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes : conflictNotification() "
									+ " Test case is executed in boundry condition Hence change in conflict reason");
					resultStatus = false;
					stall(nSRAjsSuite.WAIT_CLEAR_TIME);
				} else {
					TestLog
							.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes : conflictNotification() not ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, reason "
									+ conflictInfo.getConflictReason());
					resultStatus = false;
				}
			}
		} else {
			TestLog
					.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes : conflictNotification() Not ConflictType.TUNER_IMMEDIATE notification Recieved,  type received is "
							+ conflictInfo.getConflictType());
			resultStatus = false;

		}

	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {

		/*
		 * When i call registerRecordListener() to registeration record then it
		 * takes XTVEventListener instance as a parameter and this
		 * XTVEventListener interface has unimplemented xtvEventNotification()
		 * api. But i am not using this api in this scenario. So i am overriding
		 * this api only.
		 */

	}

	public void unInit() {
		TestLog
				.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes : unInit() start ");

		try {
			/*
			 * deRegister Conflict Event Listener using
			 * deRegisterConflictEventListenerEx() API
			 */
			ResourceConflictManager
					.getInstance()
					.deRegisterConflictEventListenerEx(
							ResourceConflictManager.TUNER_IMMEDIATE_MASK
									| ResourceConflictManager.DISK_IMMEDIATE_MASK,
							this);

			// de register recording using deRegisterRecordListener() API
			recordHelper.deRegisterRecordListener(this, this);

			// stop all start recording using deleteAllRecords() API
			recordHelper.deleteAllRecords();

			// de registering stream state changed using deRegisterListener()
			// API
			streamManager.deRegisterListener(STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_030_RecordMultipleEventAndPlayBackWithTrickModes][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_030_RecordMultipleEventAndPlayBackWithTrickModes][unInit()] Exception Caught:BookingException ");
		}

		if (resultStatus) {
			TestLog
					.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes : unInit() it satisfies all requirement");

			setResult(PASS);
		} else {
			TestLog
					.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes : unInit() it does not satisfie all requirement");

			setResult(FAIL);
		}

		recordHelper = null;
		streamManager = null;
	}

	public void waitTimeComplete() {

		if (noOfRecord < noOfTuners) {
			try {
				// To do record event1 using addXTVBooking() API
				recordHelper.addXTVBooking(events[noOfRecord],
						BookingType.SCHEDULER_RECORD);
				if (noOfRecord != 3)
					timerManager.setWaitTime(nSRAjsSuite.WAIT_FOR_30_SEC);

				noOfRecord++;
			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException" + e.getMessage()
						+ e.getMessageId());
				resultStatus = false;
			} catch (BookingException e) {
				TestLog.info("BookingException" + e.getMessage()
						+ e.getMessageId());
				resultStatus = false;

			} catch (ConflictException e) {
				TestLog.info("ConflictException" + e.getMessage()
						+ e.getMessageId());
				resultStatus = false;

			}

		} else {
			TestLog.info("waitTimeComplete " + noOfRecord);

		}

	}

	

	private class TimerMangerImpl implements TimerListener {

		public void waitTimeComplete() {
			TestLog
					.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes TimerMangerImpl : waittimeToComplete() play back an evnt");
			if (playbackStarted < noOfTuners) {
				try {
					XTVManager xtvMgr = XTVManager.getInstance();
					XTVEventFilter xEventFilter = (XTVEventFilter) XTVEventFilter
							.getXTVEventFilter();
					xEventFilter.setXTVFilterType(XTVFilterType.RECORD);
					XTVEventList xEventList = (XTVEventList) xtvMgr
							.getXTVEventList(xEventFilter,
									XTVSortType.EVENT_START_TIME);
					TestLog
							.info("[NSR_030_RecordMultipleEventAndPlayBackWithTrickModes] xEventList Size before delete =  "
									+ xEventList.size());
					XTVEvent xtvEvent = (XTVEvent) xEventList
							.elementAt(playbackStarted);
					streamManager.playback((XTVEventLocator) xtvEvent
							.getEventLocator(), 0);
					timerManager.setWaitTime(nSRAjsSuite.WAIT_FOR_30_SEC);
					TestLog
							.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes TimerMangerImpl : waittimeToComplete() playback intiated ");
				} catch (BookingException e) {
					TestLog
							.info("NSR_030_RecordMultipleEventAndPlayBackWithTrickModes TimerMangerImpl : waitTimeComplete() "
									+ e.getMessageId());
				} catch (InvalidParameterException e) {
					TestLog
							.info(" NSR_030_RecordMultipleEventAndPlayBackWithTrickModes sTimerMangerImpl : waitTimeComplete()  ");
				} catch (StreamException e) {
					TestLog
							.info(" NSR_030_RecordMultipleEventAndPlayBackWithTrickModesTimerMangerImpl : waitTimeComplete()  "
									+ e.getMessageId());
				}
			}
		}
	}

	public void streamSpeedChanged(int streamType, int newSpeed) {

		TestLog.info("streamstateChanged callback");
		TestLog.info("streamType : " + streamType + " newSpeed : " + newSpeed);

		if (streamType == StreamType.PLAYBACK && newSpeed == 2000) {
			TestLog.info("Stream position changed : Test case pass");
			resultStatus = true;

		}

	}

}
