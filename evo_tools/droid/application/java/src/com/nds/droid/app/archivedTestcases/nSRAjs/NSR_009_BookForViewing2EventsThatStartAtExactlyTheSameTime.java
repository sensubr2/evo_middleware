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
 *  File Name               :   NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime.java
 *  Author                  :   Sunil H
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.nSRAjs;

import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.testcases.nSR.nSRSuite;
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
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.ReminderListener;
import com.nds.epg.xtvsi.ReminderNotificationType;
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
import com.nds.epg.xtvsi.rcm.ConflictType;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

/**
 * 
 * <strong>TestCase title: Book For Viewing, two Events That Start At Exactly
 * The Same Time </strong><br>
 * 
 * <p>
 * <h5>Test Case steps</h5>
 * <ol>
 * <li>Get the 2 event which start at same time from 2 different normal services
 * </li>
 * <li>Put 2 event for AUTO_TUNE REMINDER using API
 * xtvMgr.addEventBooking(event, options)</li>
 * <li>NOw check conflict using API conflictManager.checkConflict()</li>
 * 
 * <li>Criteria to pass the test cases :if we return type of
 * conflictManager.checkConflict() as TUNER_PREDICTED_STARTTIME_REMINDERS_MASK
 * then pass the test case</li>
 *</ol>
 *</p>
 * 
 * <p>
 * <h5>Note</h5>
 * <ol>
 * <li>This test cases for 4 SR only</li>
 * <li>Before adding an reminder an event canceling and deleting all XTV event
 * from catalog or planner .</li>
 * <li>In unInit() of test cases canceling and deleting all XTV event from
 * catalog or planner</li>
 * </ol>
 * 
 * </p>
 * *
 * */
public class NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime extends
		TestCase implements XTVEventListener, ConflictListenerEx,
		StreamStateListener, ReminderListener {

	private Service serviceOne;
	public boolean ignoreSupriousNotifications = false;
	private StreamManager streamManager = null;
	private ResourceConflictManager resourceConflictManager = null;
	private DVBEventList eventListOne = null;
	private EPGServiceList epgServiceList = null;
	private boolean resultStatus;
	private Event[] events = new Event[2];
	private TimerManager timerManager;
	private Service serviceTwo;
	private DVBEventList eventListTwo;
	private Event eventOne;
	private Event eventTwo;
	private boolean gottoEvent;
	private XTVManager xtvMgr;
	private XTVEventLocator currLoc;
	private int checkConflict;
	private boolean isBookingTimeConflictOccured;

	public boolean init(String id, TestCaseParam param) {
		TestLog
				.info("NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime : init() start ");

		resourceConflictManager = ResourceConflictManager.getInstance();
		streamManager = StreamManager.getInstance();
		timerManager = TimerManager.getInstace();

		try {
			ReminderOperartion.deleteAllReminders();
		} catch (InvalidParameterException e1) {
			TestLog
					.info("NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime InvalidParameterException init() ");
		} catch (BookingException e) {
			TestLog
					.info("NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime  BookingException  init()"
							+ e.getMessageId());
		}

		try {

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
			TestLog.info("EPG serive list " + epgServiceList.size());
			if (epgServiceList.size() > 1) {
				serviceOne = (Service) epgServiceList.get(0);
				serviceTwo = (Service) epgServiceList.get(1);
			}
			TestLog
					.info("NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime : init() service  "
							+ serviceOne.getServiceName());
			TestLog
					.info("NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime : init() service  "
							+ serviceTwo.getServiceName());
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			/*
			 * setting start time as current time in DVBEventFilter object using
			 * setEventFilterStartTime() API
			 */
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());

			eventListOne = (DVBEventList) serviceOne
					.getServiceEventList(eventFilter);
			eventListTwo = (DVBEventList) serviceTwo
					.getServiceEventList(eventFilter);
			TestLog
					.info("NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime :Size of Event List of service one "
							+ serviceOne.getServiceName()
							+ " is = "
							+ eventListOne.size());
			TestLog
					.info("NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime :Size of Event List of service two "
							+ serviceTwo.getServiceName()
							+ " is = "
							+ eventListTwo.size());
			if ((eventListOne != null && eventListTwo != null)
					&& (eventListOne.size() > 0 && eventListTwo.size() > 0)) {

				for (int i = 1; i < eventListOne.size(); i++) {
					eventOne = (Event) eventListOne.elementAt(i);
					TestLog.info("Event start time eventOne  "
							+ eventOne.getEventStartTime());

					for (int j = 1; j < eventListTwo.size(); j++) {
						eventTwo = (Event) eventListTwo.elementAt(j);
						TestLog.info("Event start time eventTwo  "
								+ eventTwo.getEventStartTime());
						if (eventOne.getEventStartTime() == eventTwo
								.getEventStartTime()
								&& gottoEvent == false) {
							TestLog
									.info("Both event is are having same start tiem ");
							events[0] = eventOne;
							events[1] = eventTwo;
							gottoEvent = true;
							break;
						}
					}
					if (gottoEvent)
						break;
				}

			}

			for (int i = 0; i < events.length; i++) {
				Event ev = events[i];
				TestLog.info(" event name " + ev.getEventName());
				TestLog.info(" event Start time  " + ev.getEventStartTime());
				TestLog.info(" Current time   " + EPGTime.getUTCCurrentTime());
			}

			try {
				// To do record event1 using addXTVBooking() API
				ReminderOperartion.registerReminderListener(this);
				ReminderOperartion.deleteAllReminders();
				xtvMgr = XTVManager.getInstance();
				BookingOptions options = BookingOptions
						.getBookingOptions(BookingType.AUTO_TUNE_REMIND);
				TestLog
						.info("[NSR_008_ViewingConflictCreation] [init] Options "
								+ options
								+ "booking options type"
								+ options.getBookingType());
				currLoc = (XTVEventLocator) xtvMgr.addEventBooking(events[0],
						options);
				xtvMgr.commitEventBooking(currLoc,
						BookingCommitOptions.IGNORE_ALL_CONFLICT);
				TestLog
						.info("[NSR_008_ViewingConflictCreation] [init] Event one  is booked for remind "
								+ events[0]);
				currLoc = (XTVEventLocator) xtvMgr.addEventBooking(events[1],
						options);
				TestLog
						.info("[NSR_008_ViewingConflictCreation] [init] Event two  is booked for remind "
								+ events[1]);
				/*
				 * xtvMgr.commitEventBooking(currLoc,
				 * BookingCommitOptions.IGNORE_ALL_CONFLICT);
				 */
				// Check if tuner predicted conflict
				ResourceConflictManager conMgr = ResourceConflictManager
						.getInstance();
				checkConflict = conMgr
						.checkConflict(
								currLoc,
								ResourceConflictManager.TUNER_PREDICTED_STARTTIME_REMINDERS_MASK);
				TestLog
						.info(" [NSR_008_ViewingConflictCreation] [init] checkConflict  1 >>> "
								+ checkConflict);

				if ((checkConflict & ResourceConflictManager.TUNER_PREDICTED_STARTTIME_REMINDERS_MASK) == ResourceConflictManager.TUNER_PREDICTED_STARTTIME_REMINDERS_MASK) {
					isBookingTimeConflictOccured = true;
					resultStatus = true;
				} else {
 					checkConflict = conMgr.checkConflict(currLoc,
							ResourceConflictManager.TUNER_PREDICTED_MASK);
					TestLog
							.info("[NSR_008_ViewingConflictCreation] [init]  checkConflict  2 >>> "
									+ checkConflict);
					if ((checkConflict & ResourceConflictManager.TUNER_PREDICTED_MASK) == ResourceConflictManager.TUNER_PREDICTED_MASK) {
						isBookingTimeConflictOccured = true;
					}
				}
				// Releasing the conflict
				int conflictIdentifier = ResourceConflictManager.getInstance()
						.getConflictIdentifier(currLoc,
								ConflictType.TUNER_PREDICTED);
				ResourceConflictManager.getInstance()
						.releaseConflictIdentifier(conflictIdentifier);

				/* Max wait time for notification 10 seconds */
				TestLog
						.info(" events[0] .getEventStartTime()-EPGTime.getUTCCurrentTime()  time to wait "
								+ (events[0].getEventStartTime() - EPGTime
										.getUTCCurrentTime()));
				stall(events[0].getEventStartTime()
						- EPGTime.getUTCCurrentTime() + 100);
			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException" + e.getMessage()
						+ " message id " + e.getMessageId());
				resultStatus = false;
			} catch (BookingException e) {
				TestLog.info("BookingException" + e.getMessage()
						+ e.getMessageId());
				resultStatus = false;

			} catch (ConflictException e) {
				TestLog.info("ConflictException msg " + e.getMessage() + " id "
						+ +e.getMessageId());
				resultStatus = false;

			}

		} catch (InvalidServiceException e) {
			TestLog.info("IllegalArgumentException in getServiceName() "
					+ e.getMessageId());
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in getServiceName() ");
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime][init()] Exception Caught:InvalidParameterException ");
		} catch (InvalidEventFilterException e) {
			TestLog
					.info(" [NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime][init()] Exception Caught:InvalidEventFilterException ");
		}

		return true;
	}

	public void execute() {
		TestLog
				.info("NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime : execute() start ");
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
				ReminderOperartion.deleteReminder(xtvEvent);
			}
		} catch (BookingException e) {
			TestLog
					.info(" NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime BookingException : execute()  "
							+ e.getMessageId());

		} catch (InvalidParameterException e) {
			TestLog
					.info(" NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime InvalidParameterException : execute() ");
		}

	}

	// get stream notification
	public void streamStateChanged(int streamType, int newState) {
		TestLog
				.info("NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime : streamStateChanged() streamType is "
						+ streamType + " and newState is " + newState);

		if (streamType == StreamType.LIVE
				&& newState == StreamStateListener.STREAM_STARTED) {
			TestLog
					.info("NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime : streamStateChanged() inside STREAM_STARTED and LIVE");

		}

	}

	// fail test case if conflict Notification
	public void conflictNotificationEx(ConflictInfo conflictInfo) {
		TestLog
				.info("NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime : conflictNotification() conflictInfo : "
						+ conflictInfo);
		resultStatus = false;

	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {

		TestLog
				.info("NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime : xtvEventNotification() type : "
						+ type);

		resultStatus = false;

	}

	public void unInit() {
		TestLog
				.info("NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime : unInit() start ");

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

			// delete all the reminders
			ReminderOperartion.deleteAllReminders();
			ReminderOperartion.deRegisterReminderListener(this);

			// deregistering stream state changed using deRegisterListener() API
			streamManager.deRegisterListener(STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime][unInit()] Exception Caught:BookingException "
							+ e.getMessageId());
		}

		if (resultStatus) {
			TestLog
					.info("NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime : unInit() it satisfies all requirement");

			setResult(PASS);
		} else {
			TestLog
					.info("NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime : unInit() it does not satisfie all requirement");

			setResult(FAIL);
		}

		streamManager = null;
	}

	public void reminderNotification(EventLocator eventLocator,
			int notificationType) {

		TestLog
				.info(" [NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime][reminderNotification()] called ");

		switch (notificationType) {
		case ReminderNotificationType.REMINDER:
			TestLog
					.info(" [NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime][reminderNotification()] Notification for REMINDER ");
			resultStatus = true;
			stall(ReminderOperartion.waitForActionCompletion);
			break;

		case ReminderNotificationType.TUNE:
			TestLog
					.info(" [NSR_009_BookForViewing2EventsThatStartAtExactlyTheSameTime][reminderNotification()] Notification for TUNE ");
			resultStatus = false;
			break;
		}
	}

}
