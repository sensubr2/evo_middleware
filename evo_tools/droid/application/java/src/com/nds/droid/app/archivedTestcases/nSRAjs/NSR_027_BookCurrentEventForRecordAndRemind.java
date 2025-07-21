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
 *  File Name               :  NSR_027_BookCurrentEventForRecordAndRemind.java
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
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.ReminderListener;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.xtvsi.rcm.ConflictException;

/*Book current for record and reminder : Negative test case.  */
public class NSR_027_BookCurrentEventForRecordAndRemind extends TestCase
		implements RecordListener, XTVEventListener, TimerListener,
		ReminderListener {

	private Service service;
	private RecordHelper recordHelper = null;

	public boolean ignoreSupriousNotifications = false;
	private StreamManager streamManager = null;

	private DVBEventList eventList = null;
	private EPGServiceList epgServiceList = null;
	private boolean resultStatus;
	private int noOfTuners;
	private Event event;
	private TimerManager timerManager;
	private int noOfRecoreded;

	public boolean init(String id, TestCaseParam param) {
		TestLog
				.info("NSR_027_BookCurrentEventForRecordAndRemind : init() start ");

		noOfTuners = nSRAjsSuite.noOfTuners;
		recordHelper = new RecordHelper();

		streamManager = StreamManager.getInstance();
		timerManager = TimerManager.getInstace();

		try {
			ReminderOperartion.deleteAllReminders();
			ReminderOperartion.registerReminderListener(this);
			timerManager.registerTimerListener(this);
		} catch (InvalidParameterException e1) {
			TestLog.info("InvalidParameterException ");
		} catch (BookingException e) {
			TestLog.info("BookingException " + e.getMessageId());

		}

		try {
			recordHelper.deleteAllRecords();
			/*
			 * To register record notifications using registerRecordListener()
			 * API
			 */
			recordHelper.registerRecordListener(this, this);
			ReminderOperartion.registerReminderListener(this);

			// getting ServiceList from nSRAjsSuite
			epgServiceList = nSRAjsSuite.getEpgServiceList();

			service = (Service) epgServiceList.get(0);
			TestLog
					.info("NSR_027_BookCurrentEventForRecordAndRemind : init() service  "
							+ service.getServiceName());
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			/*
			 * setting start time as current time in DVBEventFilter object using
			 * setEventFilterStartTime() API
			 */
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());

			eventList = (DVBEventList) service.getServiceEventList(eventFilter);
			TestLog
					.info("NSR_027_BookCurrentEventForRecordAndRemind :  Size of Event List of service1 is = "
							+ eventList.size());
			if ((eventList != null) && (eventList.size() > 0)) {
				/*
				 * Get future events
				 */
				event = (Event) eventList.elementAt(2);
				TestLog
						.info("NSR_027_BookCurrentEventForRecordAndRemind : init() event  "
								+ event.getEventName());

			}

			TestLog.info("Current Event to be booked for record ");
			TestLog.info(" Event Name " + event.getEventName());
			TestLog.info(" Event Duration  " + event.getEventDuration());
			TestLog.info(" Event start time   " + event.getEventStartTime());
			TestLog.info(" Currect Time  " + EPGTime.getUTCCurrentTime());
			int id1 = ((DVBEventLocator) event.getEventLocator()).getEventId();
			TestLog.info("event id   " + id1);

			timerManager.setWaitTime(nSRAjsSuite.WAIT_FOR_20_SEC);
			stall(noOfTuners * nSRAjsSuite.WAIT_FOR_ONE_MIN);

		} catch (InvalidServiceException e) {
			TestLog.info("IllegalArgumentException in getServiceName() "
					+ e.getMessageId());
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in getServiceName() ");
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_027_BookCurrentEventForRecordAndRemind][init()] Exception Caught:InvalidParameterException ");
		} catch (InvalidEventFilterException e) {
			TestLog
					.info(" [NSR_027_BookCurrentEventForRecordAndRemind][init()] Exception Caught:InvalidEventFilterException ");
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_027_BookCurrentEventForRecordAndRemind][init()] Exception Caught:BookingException ");
		} catch (ArrayIndexOutOfBoundsException e) {
			TestLog
					.info(" [NSR_027_BookCurrentEventForRecordAndRemind][init()] Exception ArrayIndexOutOfBoundsException ");
		} catch (NullPointerException e) {
			TestLog
					.info(" [NSR_027_BookCurrentEventForRecordAndRemind][init()] Exception Caught:NullPointerException ");
		}
		return true;
	}

	public void execute() {
		TestLog
				.info("NSR_027_BookCurrentEventForRecordAndRemind : execute() start ");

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
				TestLog.info("xtv event to be canceld " + xtvEvent.getName());
				recordHelper.cancelXTVEvent(xtvEvent,
						CancelOption.USER_RECORD_SUSPEND);

			}
		} catch (BookingException e) {
			TestLog.info("BookingException : execute() start ");

		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException : execute() start ");
		}

		stall(nSRAjsSuite.WAIT_FOR_TWO_MIN);
		TestLog
				.info("NSR_027_BookCurrentEventForRecordAndRemind : execute() end ");
	}

	// get record notification
	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		TestLog
				.info("NSR_027_BookCurrentEventForRecordAndRemind : recordNotification Received notification EventLocator : "
						+ eventLocator
						+ " type : "
						+ type
						+ " reason : "
						+ reason);

		int xtvId = ((XTVEventLocator) eventLocator).getXTVEventId();
		TestLog.info("XTV id" + xtvId);

		if (type == RecordNotificationType.RECORD_STARTED) {
			TestLog
					.info("NSR_027_BookCurrentEventForRecordAndRemind : recordNotification() recording has Started noOfRecoreded "
							+ noOfRecoreded);

			resultStatus = true;
			service = (Service) epgServiceList.get(noOfTuners - 1);
			try {
				streamManager.tune(service.getServiceLocator());
				stall(nSRAjsSuite.WAIT_FOR_ONE_MIN);
			} catch (InvalidLocatorException e) {
				TestLog.info("InvalidLocatorException while tuning ");
			} catch (StreamException e) {
				TestLog
						.info("StreamException while tuning "
								+ e.getMessageId());
			}

		} else {
			TestLog
					.info("NSR_027_BookCurrentEventForRecordAndRemind : recordNotification Record Start has failed.....");
		}
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		TestLog
				.info("NSR_027_BookCurrentEventForRecordAndRemind : xtvEventNotification()  "
						+ type);

		resultStatus = true;

	}

	public void unInit() {
		TestLog
				.info("NSR_027_BookCurrentEventForRecordAndRemind : unInit() start  result status "
						+ resultStatus);

		try {

			// deregister recording using deRegisterRecordListener() API
			recordHelper.deRegisterRecordListener(this, this);

			// stop all start recording using deleteAllRecords() API
			recordHelper.deleteAllRecords();

			// de-register reminder listener
			ReminderOperartion.deRegisterReminderListener(this);
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_027_BookCurrentEventForRecordAndRemind][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_027_BookCurrentEventForRecordAndRemind][unInit()] Exception Caught:BookingException ");
		}

		if (resultStatus) {
			TestLog
					.info("NSR_027_BookCurrentEventForRecordAndRemind : unInit() it satisfies all requirement");

			setResult(PASS);
		} else {
			TestLog
					.info("NSR_027_BookCurrentEventForRecordAndRemind : unInit() it does not satisfie all requirement");

			setResult(FAIL);
		}

		recordHelper = null;
		streamManager = null;
	}

	public void waitTimeComplete() {
		TestLog.info("waitTimeComplete start");

		try {
			// To do record event1 using addXTVBooking() API

			recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
			ReminderOperartion.addXTVBooking(event,
					BookingType.AUTO_TUNE_REMIND);

			TestLog.info("event is booked for record " + event.getEventName());

		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
			resultStatus = false;
		} catch (BookingException e) {
			TestLog
					.info("BookingException" + e.getMessage()
							+ e.getMessageId());
			resultStatus = true;

		} catch (ConflictException e) {
			TestLog.info("ConflictException" + e.getMessage()
					+ e.getMessageId());
			resultStatus = false;

		}

		TestLog.info("waitTimeComplete  end ");
	}

	public void reminderNotification(EventLocator eventLocator,
			int notificationType) {

		TestLog
				.info("NSR_027_BookCurrentEventForRecordAndRemind reminderNotification got   "
						+ notificationType);
		resultStatus = true;

	}
}
