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
 *  Task/Module Name        :   com.nds.droid.app.testcases.nSRAjs
 *  File Name               :   NSR_022a_RebootJustBeforeEndOfRecordedEvent.java
 *  Author                  :   Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.nSRAjs;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.TestCaseEx;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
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
 * <strong>TestCase title: Reboot Just Before End Of Recorded Event</strong><br>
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
 * <li> Reboot Just Before End Of Recorded Event </li> 
 * <li>Criteria to pass the test cases : After reboot if event is not finished and we got N number of record start 
 * notification then pass the test cases </li>
 * <li>if event is finished then XTV event list should be N number of events </li> 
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
 * */
public class NSR_022a_RebootJustBeforeEndOfRecordedEvent extends TestCaseEx
		implements RecordListener, XTVEventListener, ConflictListenerEx,
		StreamStateListener, TimerListener {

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
	private int waitTime;
	private boolean waitTimeGot;
	private boolean recordStarted;

	public boolean init(String id, TestCaseParam param) {
		TestLog
				.info("NSR_022a_RebootJustBeforeEndOfRecordedEvent : init() start ");

		noOfTuners = nSRAjsSuite.noOfTuners;
		recordHelper = new RecordHelper();

		resourceConflictManager = ResourceConflictManager.getInstance();
		streamManager = StreamManager.getInstance();
		timerManager = TimerManager.getInstace();
		try {
			timerManager.registerTimerListener(this);
		} catch (InvalidParameterException e1) {
			TestLog
					.info("NSR_022a_RebootJustBeforeEndOfRecordedEvent : init() InvalidParameterException  ");
		}
		events = new Event[noOfTuners];

		try {
			recordHelper.deleteAllRecords();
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
						.info("NSR_022a_RebootJustBeforeEndOfRecordedEvent : init() service  "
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
						.info("NSR_022a_RebootJustBeforeEndOfRecordedEvent :  Size of Event List of service1 is = "
								+ eventList.size());
				if ((eventList != null) && (eventList.size() > 0)) {
					/*
					 * getting current event1 from eventList using
					 * getCurrentEvent() API
					 */
					event = recordHelper.getCurrentEvent(eventList);
					TestLog
							.info("NSR_022a_RebootJustBeforeEndOfRecordedEvent : init() event  "
									+ event.getEventName());
					events[index] = event;
				}
			}
			if ((eventList.size() > 0)) {
				for (int i = 0; i < events.length; i++) {
					Event ev = events[i];
					TestLog.info("Current Event to be booked for record ");
					TestLog.info(" Event Name " + ev.getEventName());
					TestLog.info(" Event Duration  " + ev.getEventDuration());
					TestLog.info(" Event start time   "
							+ ev.getEventStartTime());
					TestLog.info(" Currect Time  "
							+ EPGTime.getUTCCurrentTime());
					int id1 = ((DVBEventLocator) ev.getEventLocator())
							.getEventId();
					TestLog.info("id   " + id1);
					if (waitTimeGot) {
						int durationOfEvent = ev.getEventDuration() - 20;
						waitTime = EPGTime.getUTCCurrentTime()
								+ durationOfEvent;
						waitTimeGot = true;
					}

				}
			}

			timerManager.setWaitTime(nSRAjsSuite.WAIT_FOR_20_SEC);
			stall(noOfTuners * nSRAjsSuite.WAIT_FOR_ONE_MIN);

		} catch (InvalidServiceException e) {
			TestLog
					.info("NSR_022a_RebootJustBeforeEndOfRecordedEventIllegalArgumentException in [init()]() "
							+ e.getMessageId());
		} catch (IllegalArgumentException e) {
			TestLog
					.info("NSR_022a_RebootJustBeforeEndOfRecordedEvent IllegalArgumentException in [init()]() ");
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_022a_RebootJustBeforeEndOfRecordedEvent][init()] Exception Caught:InvalidParameterException ");
		} catch (InvalidEventFilterException e) {
			TestLog
					.info(" [NSR_022a_RebootJustBeforeEndOfRecordedEvent][init()] Exception Caught:InvalidEventFilterException ");
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_022a_RebootJustBeforeEndOfRecordedEvent][init()] Exception Caught:BookingException ");
		} catch (ArrayIndexOutOfBoundsException e) {
			TestLog
					.info(" [NSR_022a_RebootJustBeforeEndOfRecordedEvent][init()] Exception ArrayIndexOutOfBoundsException ");
		} catch (NullPointerException e) {
			TestLog
					.info(" [NSR_022a_RebootJustBeforeEndOfRecordedEvent][init()] Exception Caught:NullPointerException ");
		}
		return true;
	}

	public void execute() {
		TestLog
				.info("NSR_022a_RebootJustBeforeEndOfRecordedEvent : execute() start ");

		try {
			XTVManager xtvMgr = XTVManager.getInstance();
			XTVEventFilter xEventFilter = (XTVEventFilter) XTVEventFilter
					.getXTVEventFilter();
			xEventFilter.setXTVFilterType(XTVFilterType.RECORD);
			XTVEventList xEventList = (XTVEventList) xtvMgr.getXTVEventList(
					xEventFilter, XTVSortType.EVENT_START_TIME);
			TestLog
					.info("[NSR_022a_RebootJustBeforeEndOfRecordedEvent][execute()] xEventList Size before delete =  "
							+ xEventList.size());
			for (int i = 0; i < xEventList.size(); i++) {
				XTVEvent xtvEvent = (XTVEvent) xEventList.elementAt(i);
				TestLog.info("xtv event to be canceld " + xtvEvent.getName());
				recordHelper.cancelXTVEvent(xtvEvent,
						CancelOption.USER_RECORD_SUSPEND);
				resultStatus = true;

			}
		} catch (BookingException e) {
			TestLog.info("BookingException : execute() start ");

		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException : execute() start ");
		}

		stall(nSRAjsSuite.WAIT_FOR_ONE_MIN);
		TestLog
				.info("NSR_022a_RebootJustBeforeEndOfRecordedEvent : execute() end ");
	}

	// get stream notification
	public void streamStateChanged(int streamType, int newState) {
		TestLog
				.info("NSR_022a_RebootJustBeforeEndOfRecordedEvent : streamStateChanged() streamType is "
						+ streamType + " and newState is " + newState);

		if (streamType == StreamType.LIVE
				&& newState == StreamStateListener.STREAM_STARTED) {
			TestLog
					.info("NSR_022a_RebootJustBeforeEndOfRecordedEvent : streamStateChanged() inside STREAM_STARTED and LIVE");

		}

	}

	// get record notification
	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		TestLog
				.info("NSR_022a_RebootJustBeforeEndOfRecordedEvent : recordNotification Received notification EventLocator : "
						+ eventLocator
						+ " type : "
						+ type
						+ " reason : "
						+ reason);
		System.out
				.println("NSR_022a_RebootJustBeforeEndOfRecordedEvent : recordNotification Received notification EventLocator : "
						+ eventLocator
						+ " type : "
						+ type
						+ " reason : "
						+ reason);
		int xtvId = ((XTVEventLocator) eventLocator).getXTVEventId();
		TestLog.info("XTV id" + xtvId);
		System.out.println("Sunil  h noOfRecoreded " + noOfRecoreded);
		if (type == RecordNotificationType.RECORD_STARTED) {
			TestLog
					.info("NSR_022a_RebootJustBeforeEndOfRecordedEvent : recordNotification() recording has Started noOfRecoreded "
							+ noOfRecoreded);
			noOfRecoreded++;
			if (noOfRecoreded == noOfTuners - 1) {
				recordStarted = true;
				TestLog.info("Test case pass as 4 record is intiated ");
			}
		} else {
			TestLog
					.info("NSR_022a_RebootJustBeforeEndOfRecordedEvent : recordNotification Record Start has failed.....");
		}
	}

	// fail test case if conflict Notification
	public void conflictNotificationEx(ConflictInfo conflictInfo) {
		TestLog
				.info("NSR_022a_RebootJustBeforeEndOfRecordedEvent : conflictNotification() conflictInfo : "
						+ conflictInfo);

		if (conflictInfo.getConflictType() == ConflictType.TUNER_IMMEDIATE) {
			TestLog
					.info("NSR_022a_RebootJustBeforeEndOfRecordedEvent : conflictNotification() ConflictType.TUNER_IMMEDIATE notification Recieved");
			if (conflictInfo.getConflictReason() == ConflictReason.LIVE_CHANNEL_CHANGE) {
				TestLog
						.info("NSR_022a_RebootJustBeforeEndOfRecordedEvent : conflictNotification() ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, PASS");
				resultStatus = false;
			} else {
				if (conflictInfo.getConflictReason() == ConflictReason.RECORD_STARTING
						&& recordHelper.isBoundaryCondition()) {
					TestLog
							.info("NSR_022a_RebootJustBeforeEndOfRecordedEvent : conflictNotification() "
									+ " Test case is executed in boundry condition Hence change in conflict reason");
					resultStatus = false;
					stall(nSRAjsSuite.WAIT_CLEAR_TIME);
				} else {
					TestLog
							.info("NSR_022a_RebootJustBeforeEndOfRecordedEvent : conflictNotification() not ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, reason "
									+ conflictInfo.getConflictReason());
					resultStatus = false;
				}
			}
		} else {
			TestLog
					.info("NSR_022a_RebootJustBeforeEndOfRecordedEvent : conflictNotification() Not ConflictType.TUNER_IMMEDIATE notification Recieved,  type received is "
							+ conflictInfo.getConflictType());
			resultStatus = false;

		}

	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		TestLog
				.info("NSR_022a_RebootJustBeforeEndOfRecordedEvent : xtvEventNotification() type "
						+ type);

	}

	public void unInit() {
		TestLog
				.info("NSR_022a_RebootJustBeforeEndOfRecordedEvent : unInit() start  result status "
						+ resultStatus);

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

			// deregister recording using deRegisterRecordListener() API
			recordHelper.deRegisterRecordListener(this, this);

			// stop all start recording using deleteAllRecords() API
			recordHelper.deleteAllRecords();

			// deregistering stream state changed using deRegisterListener() API
			streamManager.deRegisterListener(STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_022a_RebootJustBeforeEndOfRecordedEvent][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_022a_RebootJustBeforeEndOfRecordedEvent][unInit()] Exception Caught:BookingException ");
		}

		if (resultStatus) {
			TestLog
					.info("NSR_022a_RebootJustBeforeEndOfRecordedEvent : unInit() it satisfies all requirement");

			setResult(PASS);
		} else {
			TestLog
					.info("NSR_022a_RebootJustBeforeEndOfRecordedEvent : unInit() it does not satisfie all requirement");

			setResult(FAIL);
		}

		recordHelper = null;
		streamManager = null;
	}

	public void waitTimeComplete() {
		TestLog.info("waitTimeComplete start");
		if (noOfRecord < noOfTuners) {
			try {
				// To do record event1 using addXTVBooking() API

				recordHelper.addXTVBooking(events[noOfRecord],
						BookingType.SCHEDULER_RECORD);
				if (noOfRecord != 3)
					timerManager.setWaitTime(nSRAjsSuite.WAIT_FOR_30_SEC);

				if (noOfRecord == 4)
					timerManager.setWaitTime(waitTime);

				TestLog.info("event is booked for record "
						+ events[noOfRecord].getEventName());
				TestLog.info("waitTime  " + waitTime);

				System.out.println("event is booked for record is intiated "
						+ events[noOfRecord].getEventName());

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

		}

		if (recordStarted) {
			TestLog.info(noOfRecord + "  record is intiated ");
			setReboot();
		}
		TestLog.info("waitTimeComplete start end ");
	}

	public void resume(String sequenceId, TestCaseParam param) {

		try {
			XTVManager xtvMgr = XTVManager.getInstance();
			XTVEventFilter xEventFilter = (XTVEventFilter) XTVEventFilter
					.getXTVEventFilter();
			xEventFilter.setXTVFilterType(XTVFilterType.RECORD);
			XTVEventList xEventList = (XTVEventList) xtvMgr.getXTVEventList(
					xEventFilter, XTVSortType.EVENT_START_TIME);
			TestLog
					.info("[NSR_022a_RebootJustBeforeEndOfRecordedEvent][resume()] xEventList Size before delete =  "
							+ xEventList.size());

			for (int i = 0; i < xEventList.size(); i++) {
				XTVEvent xtvEvent = (XTVEvent) xEventList.elementAt(i);
				TestLog.info("xtv event  " + xtvEvent.getName());
				TestLog.info("xtv event : record status "
						+ xtvEvent.getEventRecordStatus());

			}
		} catch (BookingException e) {
			TestLog.info("BookingException : resume() start ");

		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException : resume() start ");
		}

	}
}
