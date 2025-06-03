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
 *  File Name               :  NSR_028_BookCurrentEventForRemind.java
 *  Author                  :   Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.nSRAjs;

import com.nds.droid.app.helper.ReminderOperartion;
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
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.ReminderListener;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.rcm.ConflictException;

/*Book current for  reminder : Negative test case.  */
public class NSR_028_BookCurrentEventForRemind extends TestCase implements
		XTVEventListener, TimerListener, ReminderListener {

	private Service service;

	public boolean ignoreSupriousNotifications = false;

	private DVBEventList eventList = null;
	private EPGServiceList epgServiceList = null;
	private boolean resultStatus;
	private int noOfTuners;
	private Event event;
	private TimerManager timerManager;

	public boolean init(String id, TestCaseParam param) {
		TestLog.info("NSR_028_BookCurrentEventForRemind : init() start ");

		noOfTuners = nSRAjsSuite.noOfTuners;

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

			/*
			 * To register record notifications using registerRecordListener()
			 * API
			 */

			ReminderOperartion.registerReminderListener(this);

			// getting ServiceList from nSRAjsSuite
			epgServiceList = nSRAjsSuite.getEpgServiceList();

			service = (Service) epgServiceList.get(0);
			TestLog.info("NSR_028_BookCurrentEventForRemind : init() service  "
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
					.info("NSR_028_BookCurrentEventForRemind :  Size of Event List of service1 is = "
							+ eventList.size());
			if ((eventList != null) && (eventList.size() > 0)) {
				/*
				 * Get future events
				 */
				event = (Event) eventList.elementAt(2);
				TestLog
						.info("NSR_028_BookCurrentEventForRemind : init() event  "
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
					.info(" [NSR_028_BookCurrentEventForRemind][init()] Exception Caught:InvalidParameterException ");
		} catch (InvalidEventFilterException e) {
			TestLog
					.info(" [NSR_028_BookCurrentEventForRemind][init()] Exception Caught:InvalidEventFilterException ");
		} catch (ArrayIndexOutOfBoundsException e) {
			TestLog
					.info(" [NSR_028_BookCurrentEventForRemind][init()] Exception ArrayIndexOutOfBoundsException ");
		} catch (NullPointerException e) {
			TestLog
					.info(" [NSR_028_BookCurrentEventForRemind][init()] Exception Caught:NullPointerException ");
		}
		return true;
	}

	public void execute() {
		TestLog.info("NSR_028_BookCurrentEventForRemind : execute() start ");

		try {
			ReminderOperartion.deleteAllReminders();
		} catch (InvalidParameterException e) {
			TestLog
					.info("NSR_028_BookCurrentEventForRemind : execute() InvalidParameterException  ");
		} catch (BookingException e) {
			TestLog
					.info("NSR_028_BookCurrentEventForRemind : execute() BookingException  "
							+ e.getMessageId());
		}

		TestLog.info("NSR_028_BookCurrentEventForRemind : execute() end ");
	}

	// get record notification

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		TestLog
				.info("NSR_028_BookCurrentEventForRemind : xtvEventNotification()  "
						+ type);

		resultStatus = true;

	}

	public void unInit() {
		TestLog
				.info("NSR_028_BookCurrentEventForRemind : unInit() start  result status "
						+ resultStatus);

		try {
			// de-register reminder listener
			ReminderOperartion.deRegisterReminderListener(this);
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_028_BookCurrentEventForRemind][unInit()] Exception Caught:InvalidParameterException ");
		}

		if (resultStatus) {
			TestLog
					.info("NSR_028_BookCurrentEventForRemind : unInit() it satisfies all requirement");

			setResult(PASS);
		} else {
			TestLog
					.info("NSR_028_BookCurrentEventForRemind : unInit() it does not satisfie all requirement");

			setResult(FAIL);
		}

	}

	public void waitTimeComplete() {
		TestLog.info("waitTimeComplete start");

		try {
			// book for reminder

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
				.info("NSR_028_BookCurrentEventForRemind reminderNotification got   "
						+ notificationType);
		resultStatus = true;

	}
}
