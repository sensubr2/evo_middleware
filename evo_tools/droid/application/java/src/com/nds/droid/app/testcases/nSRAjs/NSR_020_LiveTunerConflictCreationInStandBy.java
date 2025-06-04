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
 *  File Name               :   NSR_020_LiveTunerConflictCreationInStandBy.java
 *  Author                  :   Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.nSRAjs;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.testcases.nSR.nSRSuite;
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
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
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
 * <strong>TestCase title:Create Live Tuner Conflict in stand by </strong><br>
 * 
 * <p>
 * <h5>Test Case steps</h5>
 * <ol>
 * <li>Get the N no of services from service list</li>
 * <li>Get an N number of current event from N number of Services .</li>
 * <li>Go to stand by</li>
 * <li>Put N number of event to record using API xtvMgr.addEventBooking(event,
 * options) and and tune to non -recording normal service wait for conflict
 * notification in conflictNotification(int xtvConflictType, int
 * conflictIdentifier, int conflictReason) call back method</li>
 * 
 * <li>Criteria to pass the test cases :If we get StreamException while tuning
 * to non - recording normal service stating TUNER_NOT_AVAILABLE and Conflict
 * notification with conflict reason ConflictReason.LIVE_CHANNEL_CHANGE pass the
 * test case</li>
 * </ol>
 * </p>
 * <p>
 * <h5>Note</h5>
 * <ol>
 * 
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
public class NSR_020_LiveTunerConflictCreationInStandBy extends TestCase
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
	private SystemManager systemManager;

	public boolean init(String id, TestCaseParam param) {
		TestLog
				.info("NSR_020_LiveTunerConflictCreationInStandBy : init() start ");

		noOfTuners = nSRAjsSuite.noOfTuners;
		recordHelper = new RecordHelper();
		resourceConflictManager = ResourceConflictManager.getInstance();
		streamManager = StreamManager.getInstance();
		timerManager = TimerManager.getInstace();
		systemManager = SystemManager.getInstance();
		try {
			timerManager.registerTimerListener(this);
		} catch (InvalidParameterException e1) {
			TestLog
					.info("NSR_020_LiveTunerConflictCreationInStandBy : init() InvalidParameterException ");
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

			// getting ServiceList from nSRSuite
			epgServiceList = nSRSuite.getEpgServiceList();

			for (int index = 0; index < noOfTuners; index++) {
				service = (Service) epgServiceList.get(index);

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
						.info("NSR_020_LiveTunerConflictCreationInStandBy : init() Size of Event List of service1 is = "
								+ eventList.size());
				if ((eventList != null) && (eventList.size() > 0)) {
					/*
					 * getting current event1 from eventList using
					 * getCurrentEvent() API
					 */
					event = recordHelper.getCurrentEvent(eventList);
					events[index] = event;
				}
			}
			for (int i = 0; i < events.length; i++) {
				Event ev = events[i];
				TestLog.info(" event name " + ev.getEventName());
			}
			if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
				TestLog.info("Now STB in Normal Mode : init() ");
				Stream currentStream = streamManager.getStream();
				currentStream.stop();
				systemManager
						.setSTBOperatingMode(SystemManager.OPERATING_MODE_STANDBY);
				if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY) {
					TestLog.info("Now STB in StandBy Mode : init()");
					timerManager.setWaitTime(nSRAjsSuite.WAIT_FOR_20_SEC);
					stall(noOfTuners * nSRAjsSuite.WAIT_FOR_ONE_MIN);
				}
			}

		} catch (InvalidServiceException e) {
			TestLog
					.info("[NSR_020_LiveTunerConflictCreationInStandBy][init()] InvalidServiceException in getServiceName() "
							+ e.getMessageId());
		} catch (IllegalArgumentException e) {
			TestLog
					.info("[NSR_020_LiveTunerConflictCreationInStandBy][init()] IllegalArgumentException in getServiceName() ");
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_020_LiveTunerConflictCreationInStandBy][init()] Exception Caught:InvalidParameterException ");
		} catch (InvalidEventFilterException e) {
			TestLog
					.info(" [NSR_020_LiveTunerConflictCreationInStandBy][init()] Exception Caught:InvalidEventFilterException ");
		} catch (PersistentStoreException e) {
			TestLog
					.info(" [NSR_020_LiveTunerConflictCreationInStandBy][init()] Exception PersistentStoreException "
							+ e.getExceptionID());
		} catch (StreamException e) {
			TestLog
					.info(" [NSR_020_LiveTunerConflictCreationInStandBy][init()] Exception StreamException "
							+ e.getMessageId());
		}

		return true;
	}

	public void execute() {
		TestLog
				.info("NSR_020_LiveTunerConflictCreationInStandBy : execute() start ");
		try {
			if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY) {
				TestLog.info("Now STB in Normal Mode");
				Stream currentStream = streamManager.getStream();
				currentStream.stop();
				systemManager
						.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
				if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
					TestLog.info("Now STB is in normal mode");
					Service service = (Service) epgServiceList.get(0);
					try {
						StreamManager.getInstance().tune(
								service.getServiceLocator(), true);
						stall(nSRAjsSuite.WAIT_FOR_ONE_MIN);
					} catch (InvalidLocatorException e) {
						TestLog.info("InvalidLocatorException ");
					}
				}
			}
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
		} catch (PersistentStoreException e) {
			TestLog.info("PersistentStoreException : execute() start "
					+ e.getExceptionID());
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.info("PersistentStoreException : execute() start "
					+ e.getMessageId());
		} catch (InvalidParameterException e) {
			TestLog.info("PersistentStoreException : execute() start ");
		} catch (BookingException e) {
			TestLog.info("PersistentStoreException : execute() start "
					+ e.getMessageId());
		}

	}

	// get stream notification
	public void streamStateChanged(int streamType, int newState) {
		TestLog
				.info("NSR_020_LiveTunerConflictCreationInStandBy : streamStateChanged() streamType is "
						+ streamType + " and newState is " + newState);

		if (streamType == StreamType.LIVE
				&& newState == StreamStateListener.STREAM_STARTED) {
			TestLog
					.info("NSR_020_LiveTunerConflictCreationInStandBy : streamStateChanged() inside STREAM_STARTED and LIVE");

		}

	}

	// get record notification
	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		TestLog
				.info("NSR_020_LiveTunerConflictCreationInStandBy : recordNotification Received notification EventLocator : "
						+ eventLocator
						+ " type : "
						+ type
						+ " reason : "
						+ reason);

		if (type == RecordNotificationType.RECORD_STARTED) {
			TestLog
					.info("NSR_020_LiveTunerConflictCreationInStandBy : recordNotification() recording has Started noOfRecoreded "
							+ noOfRecoreded);

			noOfRecoreded++;
			if (noOfRecoreded == noOfTuners) {

				service = (Service) epgServiceList.get(noOfTuners + 1);
				try {
					streamManager.tune(service.getServiceLocator());
					stall(nSRAjsSuite.WAIT_FOR_ONE_MIN);
				} catch (InvalidLocatorException e) {
					TestLog.info("InvalidLocatorException while tuning ");
				} catch (StreamException e) {
					TestLog.info("StreamException whjiel tuning "
							+ e.getMessageId());
				}

			}

		} else {
			TestLog
					.info("NSR_020_LiveTunerConflictCreationInStandBy : recordNotification Record Start has failed.....");
		}
	}

	// get conflict Notification
	public void conflictNotificationEx(ConflictInfo conflictInfo) {
		TestLog
				.info("NSR_020_LiveTunerConflictCreationInStandBy : conflictNotification() conflictInfo : "
						+ conflictInfo);

		if (conflictInfo.getConflictType() == ConflictType.TUNER_IMMEDIATE) {
			TestLog
					.info("NSR_020_LiveTunerConflictCreationInStandBy : conflictNotification() ConflictType.TUNER_IMMEDIATE notification Recieved");
			if (conflictInfo.getConflictReason() == ConflictReason.LIVE_CHANNEL_CHANGE) {
				TestLog
						.info("NSR_020_LiveTunerConflictCreationInStandBy : conflictNotification() ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, PASS");
				resultStatus = true;
			} else {
				if (conflictInfo.getConflictReason() == ConflictReason.RECORD_STARTING
						&& recordHelper.isBoundaryCondition()) {
					TestLog
							.info("NSR_020_LiveTunerConflictCreationInStandBy : conflictNotification() "
									+ " Test case is executed in boundry condition Hence change in conflict reason");
					resultStatus = true;
					stall(nSRSuite.WAIT_CLEAR_TIME);
				} else {
					TestLog
							.info("NSR_020_LiveTunerConflictCreationInStandBy : conflictNotification() not ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, reason "
									+ conflictInfo.getConflictReason());
					resultStatus = false;
				}
			}
		} else {
			TestLog
					.info("NSR_020_LiveTunerConflictCreationInStandBy : conflictNotification() Not ConflictType.TUNER_IMMEDIATE notification Recieved,  type received is "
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
				.info("NSR_020_LiveTunerConflictCreationInStandBy : unInit() start ");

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
			stall(nSRSuite.WAIT_TIME_FOR_DELETE_ALL_EXITING_RECORD);

			// deregistering stream state changed using deRegisterListener() API
			streamManager.deRegisterListener(STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_020_LiveTunerConflictCreationInStandBy][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_020_LiveTunerConflictCreationInStandBy][unInit()] Exception Caught:BookingException ");
		}

		if (resultStatus) {
			TestLog
					.info("NSR_020_LiveTunerConflictCreationInStandBy : unInit() it satisfies all requirement");

			setResult(PASS);
		} else {
			TestLog
					.info("NSR_020_LiveTunerConflictCreationInStandBy : unInit() it does not satisfie all requirement");

			setResult(FAIL);
		}

		recordHelper = null;
		streamManager = null;
	}

	public void waitTimeComplete() {
		TestLog
				.info("NSR_020_LiveTunerConflictCreationInStandBy waitTimeComplete() ");

		if (noOfRecord < noOfTuners) {
			try {
				// To do record event1 using addXTVBooking() API
				recordHelper.addXTVBooking(events[noOfRecord],
						BookingType.SCHEDULER_RECORD);
				if (noOfRecord != noOfTuners - 1)
					timerManager.setWaitTime(nSRAjsSuite.WAIT_FOR_30_SEC);

				noOfRecord++;
				TestLog.info("NSR_020_LiveTunerConflictCreationInStandBy ");
			} catch (InvalidParameterException e) {
				TestLog
						.info("NSR_020_LiveTunerConflictCreationInStandBy InvalidParameterException"
								+ e.getMessage() + e.getMessageId());
				resultStatus = false;
			} catch (BookingException e) {
				TestLog
						.info("NSR_020_LiveTunerConflictCreationInStandBy BookingException"
								+ e.getMessage() + e.getMessageId());
				resultStatus = false;

			} catch (ConflictException e) {
				TestLog
						.info(" NSR_020_LiveTunerConflictCreationInStandBy ConflictException"
								+ e.getMessage() + e.getMessageId());
				resultStatus = false;

			}

		} else {
			TestLog.info(noOfRecord + "  record is intiated ");
		}

	}

}
