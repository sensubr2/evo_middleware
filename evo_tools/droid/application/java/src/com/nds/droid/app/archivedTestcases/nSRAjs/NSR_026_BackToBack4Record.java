/* ***************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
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
 *  File Name               :   NSR_026_BackToBack4Record.java
 *  Author                  :   Sunil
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

/*Record four events back to back */
public class NSR_026_BackToBack4Record extends TestCase implements
		RecordListener, XTVEventListener, ConflictListenerEx,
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
	private int timeToWait;

	public boolean init(String id, TestCaseParam param) {
		TestLog.info("NSR_028_BackToBack4Record : init() start ");

		recordHelper = new RecordHelper();

		resourceConflictManager = ResourceConflictManager.getInstance();
		streamManager = StreamManager.getInstance();
		timerManager = TimerManager.getInstace();
		try {
			timerManager.registerTimerListener(this);
		} catch (InvalidParameterException e1) {
			TestLog
					.info("NSR_028_BackToBack4Record : init() InvalidParameterException  ");
		}
		events = new Event[4];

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

			// getting ServiceList from nSRSuite
			epgServiceList = nSRAjsSuite.getEpgServiceList();
			if (epgServiceList != null && epgServiceList.size() > 0) {
				service = (Service) epgServiceList.get(0);
				TestLog.info("NSR_028_BackToBack4Record : init() service  "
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
						.info("NSR_028_BackToBack4Record :  Size of Event List of service1 is = "
								+ eventList.size());

				if ((eventList != null) && (eventList.size() > 0)) {
					for (int index = 0; index < 4; index++) {
						/*
						 * getting future event from eventList using
						 * getCurrentEvent() API
						 */
						event = (Event) eventList.elementAt(index);
						TestLog
								.info("NSR_028_BackToBack4Record : init() event  "
										+ event.getEventName());
						events[index] = event;
					}
				} else {
					TestLog
							.info("Event list is empty or  null cant go fowrard ");
					return false;
				}
			} else {
				TestLog.info("Service list is empty or null  cant go fowrard ");
				return false;
			}

			if ((eventList.size() > 0)) {
				for (int i = 0; i < events.length; i++) {
					Event ev = events[i];
					TestLog.info("Current Event to be booked for record ");
					TestLog.info(" Event Name " + ev.getEventName());
					TestLog.info(" Event Duration  " + ev.getEventDuration());
					TestLog.info(" Event Start time   "
							+ ev.getEventStartTime());
					timeToWait = timeToWait + ev.getEventDuration();

				}
				TestLog.info("time to wait for record  " + timeToWait);
			}
			timerManager.setWaitTime(nSRAjsSuite.WAIT_FOR_20_SEC);
			stall(timeToWait + nSRAjsSuite.WAIT_FOR_ONE_MIN);

		} catch (InvalidServiceException e) {
			TestLog.info("IllegalArgumentException in getServiceName() "
					+ e.getMessageId());
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in getServiceName() ");
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_028_BackToBack4Record][init()] Exception Caught:InvalidParameterException ");
		} catch (InvalidEventFilterException e) {
			TestLog
					.info(" [NSR_028_BackToBack4Record][init()] Exception Caught:InvalidEventFilterException ");
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_028_BackToBack4Record][init()] Exception Caught:BookingException ");
		}

		return true;
	}

	public void execute() {
		TestLog.info("NSR_028_BackToBack4Record : execute() start ");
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
				.info("NSR_028_BackToBack4Record : streamStateChanged() streamType is "
						+ streamType + " and newState is " + newState);

		if (streamType == StreamType.LIVE
				&& newState == StreamStateListener.STREAM_STARTED) {
			TestLog
					.info("NSR_028_BackToBack4Record : streamStateChanged() inside STREAM_STARTED and LIVE");

		}

	}

	// get record notification
	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		TestLog
				.info("NSR_028_BackToBack4Record : recordNotification Received notification EventLocator : "
						+ eventLocator
						+ " type : "
						+ type
						+ " reason : "
						+ reason);

		if (type == RecordNotificationType.RECORD_STARTED) {
			TestLog
					.info("NSR_028_BackToBack4Record : recordNotification() recording has Started noOfRecoreded "
							+ noOfRecoreded);

			noOfRecoreded++;
			if (noOfRecoreded == noOfTuners) {
				resultStatus = true;
				service = (Service) epgServiceList.get(noOfTuners);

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
					.info("NSR_028_BackToBack4Record : recordNotification Record Start has failed.....");
		}
	}

	// fail test case if conflict Notification
	public void conflictNotificationEx(ConflictInfo conflictInfo) {
		TestLog
				.info("NSR_028_BackToBack4Record : conflictNotification() conflictInfo : "
						+ conflictInfo);

		if (conflictInfo.getConflictType() == ConflictType.TUNER_IMMEDIATE) {
			TestLog
					.info("NSR_028_BackToBack4Record : conflictNotification() ConflictType.TUNER_IMMEDIATE notification Recieved");
			if (conflictInfo.getConflictReason() == ConflictReason.LIVE_CHANNEL_CHANGE) {
				TestLog
						.info("NSR_028_BackToBack4Record : conflictNotification() ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, PASS");
				resultStatus = false;
			} else {
				if (conflictInfo.getConflictReason() == ConflictReason.RECORD_STARTING
						&& recordHelper.isBoundaryCondition()) {
					TestLog
							.info("NSR_028_BackToBack4Record : conflictNotification() "
									+ " Test case is executed in boundry condition Hence change in conflict reason");
					resultStatus = false;
					stall(nSRAjsSuite.WAIT_CLEAR_TIME);
				} else {
					TestLog
							.info("NSR_028_BackToBack4Record : conflictNotification() not ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, reason "
									+ conflictInfo.getConflictReason());
					resultStatus = false;
				}
			}
		} else {
			TestLog
					.info("NSR_028_BackToBack4Record : conflictNotification() Not ConflictType.TUNER_IMMEDIATE notification Recieved,  type received is "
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
		TestLog.info("NSR_028_BackToBack4Record : unInit() start ");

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
					.info(" [NSR_028_BackToBack4Record][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_028_BackToBack4Record][unInit()] Exception Caught:BookingException ");
		}

		if (resultStatus) {
			TestLog
					.info("NSR_028_BackToBack4Record : unInit() it satisfies all requirement");

			setResult(PASS);
		} else {
			TestLog
					.info("NSR_028_BackToBack4Record : unInit() it does not satisfie all requirement");

			setResult(FAIL);
		}

		recordHelper = null;
		streamManager = null;
	}

	public void waitTimeComplete() {
		TestLog.info("waitTimeComplete start");
		if (noOfRecord < 4) {
			try {
				// To do record event1 using addXTVBooking() API
				recordHelper.addXTVBooking(events[noOfRecord],
						BookingType.SCHEDULER_RECORD);
				timerManager.setWaitTime(30 * 1000);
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
			TestLog.info(noOfRecord + "  record is intiated ");

		}
		TestLog.info("waitTimeComplete start end ");
	}


}
