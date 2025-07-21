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
 *  File Name               :   NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices.java
 *  Author                  :   Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.nSRAjs;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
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
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.ReminderListener;
import com.nds.epg.xtvsi.ReminderNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventListener;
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
 * <strong>TestCase title: One Live , One futer event reminder And Record N -2
 * current Event On DiffServices</strong><br>
 * 
 * <p>
 * <h5>Test Case steps</h5>
 * <ol>
 * <li>Get the N-1 number of services from service list</li>
 * <li>Get an N-1 number of current event from N number of Services .</li>
 * <li>Tune to the first service from the service list and wait for notification
 * in streamStateChanged() call back method.</li>
 * <li>Put one future event for reminder using API xtvMgr.addEventBooking(event,
 * options) and wait for record started notification in
 * reminderNotification(EventLocator eventLocator, int notificationType) call
 * back method</li>
 * <li>Put N-2 number of event to record using API xtvMgr.addEventBooking(event,
 * options) and wait for record started notification in
 * recordNotification(EventLocator eventLocator, int type, int reason) call back
 * method</li>
 * <li>Criteria to pass the test cases : if we got one tune success notification
 * and reminder success and N-2 number of record start notification pass the
 * test cases if any conflict occur fail the test cases</li>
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
 * */
public class NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices extends
		TestCase implements RecordListener, XTVEventListener,
		ConflictListenerEx, StreamStateListener, TimerListener,
		ReminderListener {

	private Service service;
	private RecordHelper recordHelper = null;
	public boolean ignoreSupriousNotifications = false;
	private StreamManager streamManager = null;
	private ResourceConflictManager resourceConflictManager = null;
	private DVBEventList eventList = null;
	private EPGServiceList epgServiceList = null;
	private int noOfTuners;
	private Event event;
	private Event[] events;
	private TimerManager timerManager;
	private int noOfRecord;
	private int noOfRecoreded;
	private Service serviceToTune;
	private boolean reminder;
	private boolean gotRemider;
	private boolean gotRecord;
	private boolean resultStatus;

	public boolean init(String id, TestCaseParam param) {
		TestLog
				.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices : init() start ");

		noOfTuners = nSRAjsSuite.noOfTuners;
		recordHelper = new RecordHelper();

		resourceConflictManager = ResourceConflictManager.getInstance();
		streamManager = StreamManager.getInstance();
		timerManager = TimerManager.getInstace();
		try {
			timerManager.registerTimerListener(this);
		} catch (InvalidParameterException e1) {
			TestLog
					.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices :InvalidParameterException : init()  ");
		}
		/* Get N- 1 events */
		events = new Event[noOfTuners - 1];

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
			serviceToTune = (Service) epgServiceList.get(0);

			/**
			 * get Service from index 1
			 * */
			for (int index = 0; index < noOfTuners - 1; index++) {
				service = (Service) epgServiceList.get(index + 1);
				TestLog
						.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices : init() service  "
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
						.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices :  Size of Event List of service1 is = "
								+ eventList.size());
				if ((eventList != null) && (eventList.size() > 0)) {
					/*
					 * getting current event1 from eventList using
					 * getCurrentEvent() API
					 */
					event = recordHelper.getCurrentEvent(eventList);
					TestLog.info("index " + index);
					if (index == 2) {
						// Get future event
						event = (Event) eventList.elementAt(1);

					}
					TestLog
							.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices : init() event  "
									+ event.getEventName());
					events[index] = event;
				}
			}

			for (int i = 0; i < events.length; i++) {
				Event ev = events[i];
				TestLog.info("NO of events to be booked for record  "
						+ events.length);
				TestLog.info(" Event Name " + ev.getEventName());
				TestLog.info(" Event Duration  " + ev.getEventDuration());
				TestLog.info(" Event start time   " + ev.getEventStartTime());
				TestLog.info(" Currect Time  " + EPGTime.getUTCCurrentTime());

			}

			/* tune to first service */
			streamManager.tune(serviceToTune.getServiceLocator(), true);
			stall(nSRAjsSuite.WAIT_FOR_ONE_MIN);

		} catch (InvalidServiceException e) {
			TestLog.info("IllegalArgumentException in getServiceName() "
					+ e.getMessageId());
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in getServiceName() ");
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices][init()] Exception Caught:InvalidParameterException ");
		} catch (InvalidEventFilterException e) {
			TestLog
					.info(" [NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices][init()] Exception Caught:InvalidEventFilterException ");
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices][init()] Exception Caught:BookingException "
							+ e.getMessageId());
		} catch (InvalidLocatorException e) {
			TestLog
					.info(" [NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices][init()] Exception InvalidLocatorException ");
		} catch (StreamException e) {
			TestLog
					.info(" [NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices][init()] Exception StreamException "
							+ e.getMessageId());
		}

		return true;
	}

	public void execute() {
		TestLog
				.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices : execute() start ");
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
			for (int i = 0; i < xEventList.size() - 1; i++) {
				XTVEvent xtvEvent = (XTVEvent) xEventList.elementAt(i);
				TestLog.info("xtv event to be canceld " + xtvEvent.getName());
				recordHelper.cancelXTVEvent(xtvEvent,
						CancelOption.USER_RECORD_SUSPEND);

			}
		} catch (BookingException e) {
			TestLog.info("BookingException : execute() start ");

		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException : execute() start ");
		}

		stall(nSRAjsSuite.WAIT_FOR_20_SEC);
		TestLog
				.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices : execute() end ");
	}

	// get stream notification
	public void streamStateChanged(int streamType, int newState) {
		TestLog
				.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices : streamStateChanged() streamType is "
						+ streamType + " and newState is " + newState);

		if (streamType == StreamType.LIVE
				&& newState == StreamStateListener.STREAM_STARTED) {
			TestLog
					.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices : streamStateChanged() inside STREAM_STARTED and LIVE");
			// tune is success now record n-1 events
			timerManager.setWaitTime(20 * 1000);
			stall(2 * nSRAjsSuite.WAIT_FOR_TWO_MIN);

		}

	}

	// get record notification
	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		TestLog
				.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices : recordNotification Received notification EventLocator : "
						+ eventLocator
						+ " type : "
						+ type
						+ " reason : "
						+ reason);

		if (type == RecordNotificationType.RECORD_STARTED) {
			TestLog
					.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices : recordNotification() recording has Started noOfRecoreded "
							+ noOfRecoreded);

			noOfRecoreded++;
			if (noOfRecoreded == noOfTuners - 2) {
				gotRecord = true;
				resultStatus = true;
				TestLog
						.info(" NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices Test case pass ");

			}

		} else {
			TestLog
					.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices : recordNotification Record Start has failed.....");
		}
	}

	// fail test case if conflict Notification
	public void conflictNotificationEx(ConflictInfo conflictInfo) {
		TestLog
				.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices : conflictNotification() conflictInfo : "
						+ conflictInfo);

		if (conflictInfo.getConflictType() == ConflictType.TUNER_IMMEDIATE) {
			TestLog
					.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices : conflictNotification() ConflictType.TUNER_IMMEDIATE notification Recieved");
			if (conflictInfo.getConflictReason() == ConflictReason.LIVE_CHANNEL_CHANGE) {
				TestLog
						.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices : conflictNotification() ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, PASS");
				resultStatus = false;
			} else {
				if (conflictInfo.getConflictReason() == ConflictReason.RECORD_STARTING
						&& recordHelper.isBoundaryCondition()) {
					TestLog
							.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices : conflictNotification() "
									+ " Test case is executed in boundry condition Hence change in conflict reason");
					resultStatus = false;
					stall(nSRAjsSuite.WAIT_CLEAR_TIME);
				} else {
					TestLog
							.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices : conflictNotification() not ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, reason "
									+ conflictInfo.getConflictReason());
					resultStatus = false;
				}
			}
		} else {
			TestLog
					.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices : conflictNotification() Not ConflictType.TUNER_IMMEDIATE notification Recieved,  type received is "
							+ conflictInfo.getConflictType());
			resultStatus = false;

		}

	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {

		TestLog
				.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices : xtvEventNotification() type  "
						+ type);

	}

	public void unInit() {
		TestLog
				.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices : unInit() start ");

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
					.info(" [NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices][unInit()] Exception Caught:BookingException ");
		}

		if (gotRemider && gotRecord && resultStatus) {
			TestLog
					.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices : unInit() it satisfies all requirement");

			setResult(PASS);
		} else {
			TestLog
					.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices : unInit() it does not satisfie all requirement");

			setResult(FAIL);
		}

		recordHelper = null;
		streamManager = null;
	}

	public void waitTimeComplete() {
		TestLog
				.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices waitTimeComplete start");

		/* Record only N-1 events */
		if (noOfRecord < noOfTuners - 2) {
			try {
				// book one event for reminder
				if (!reminder) {
					ReminderOperartion.registerReminderListener(this);
					ReminderOperartion.deleteAllReminders();
					ReminderOperartion.addXTVBooking(events[2],
							BookingType.AUTO_TUNE_REMIND);
					ReminderOperartion.commit();
					reminder = true;

				} else {
					recordHelper.addXTVBooking(events[noOfRecord],
							BookingType.SCHEDULER_RECORD);
					recordHelper.commit();
					noOfRecord++;
				}
				timerManager.setWaitTime(nSRAjsSuite.WAIT_FOR_30_SEC);

			} catch (InvalidParameterException e) {
				TestLog
						.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices InvalidParameterException"
								+ e.getMessage() + e.getMessageId());
				resultStatus = false;
			} catch (BookingException e) {
				TestLog
						.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices BookingException"
								+ e.getMessage() + e.getMessageId());
				resultStatus = false;

			} catch (ConflictException e) {
				TestLog
						.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices ConflictException"
								+ e.getMessage() + e.getMessageId());
				resultStatus = false;

			}

		} else {
			TestLog.info(noOfRecord + "  record is intiated ");
		}
		TestLog
				.info("NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices waitTimeComplete start end ");
	}

	public void reminderNotification(EventLocator eventLocator,
			int notificationType) {

		TestLog
				.info(" [NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices][reminderNotification()] called ");

		switch (notificationType) {
		case ReminderNotificationType.REMINDER:
			TestLog
					.info(" [NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices][reminderNotification()] Notification for REMINDER ");
			gotRemider = true;
			resultStatus = true;
			stall(ReminderOperartion.waitForActionCompletion);
			break;

		case ReminderNotificationType.TUNE:
			TestLog
					.info(" [NSR_003_OneLiveOneBookForViewRecordNEventOnDiffServices][reminderNotification()] Notification for TUNE ");
			/* When reminder event start TUNE notification will come */
			resultStatus = true;
			break;
		}
	}

}
