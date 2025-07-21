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
 *  File Name               :   NSR_008_ViewingConflictCreation.java
 *  Author                  :   Sunil H
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.nSRAjs;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictListener;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;
/**
 * 
 * <strong>TestCase title: viewing  Time Conflict Creation  
 * </strong><br>
 * 
 * <p>
 * <h5>Test Case steps</h5>
 * <ol>
 * <li>Get the 5 no of services from service list</li>
 * <li>Get an 5 number of overlapping  event from  5 number of Services .</li>
 * <li>Tune to First normal service</li>
 * <li>Put 4 number of  event to future record using API
 * xtvMgr.addEventBooking(event, options)of  tuned normal service wait and add one event for AUTO_RIMIND for
 * conflict notification in conflictNotification(int xtvConflictType, int
 * conflictIdentifier, int conflictReason) call back method</li>
 * <li>After getting an conflict event list check the names with booked event
 * list</li>
 * 
 * <li>Criteria to pass the test cases :if we get conflict reason is
 * ConflictReason.RECORD_STARTING and resolve conflict e</li>
 * </ol>
 * </p>
 * <p>
 * <h5>Note</h5>
 * <ol>
 * <li>This test cases for 4 SR only</li>
 * <li>This test case would resolve RTC and check if tune channel is same and
 * the event canceled recording as stopped</li>
 * <li>Before recording an event canceling and deleting all XTV event from
 * catalog or planner .</li>
 * <li>In unInit() of test cases canceling and deleting all XTV event from
 * catalog or planner</li>
 * </ol>
 * 
 * </p>
 * * 
 * */



public class NSR_008_ViewingConflictCreation extends TestCase implements
		RecordListener, XTVEventListener, ConflictListener {

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service1 = null;
	private Service service2 = null;
	private Service service3 = null;
	private Service service4 = null;
	private Service service5 = null;
	private int indexOfService = 0;
	private int indexOfService1 = 0;
	private int indexOfService2 = 0;
	private int indexOfService3 = 0;
	private int indexOfService4 = 0;
	private int indexOfService5 = 0;
	static int maxEvent = 20;
	boolean isBookingTimeConflictOccured = false;
	RecordHelper recordHelper = null;
	ServiceSelector serviceSelector = null;
	DVBEventList eventList1 = null, eventList2 = null, eventList3 = null,
			eventList4 = null, eventList5 = null;

	Event event1 = null, event2 = null, event3 = null, event4 = null,
			event5 = null;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.info(" Inside init NSR_008_ViewingConflictCreation... ");

		try {
			recordHelper = new RecordHelper();
			recordHelper.registerRecordListener(this, this);
			recordHelper.deleteAllRecords();
			serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			if ((serList != null) && (serList.size() > 0)) {
				getServices();
			}
			/* Tune to a service1 */
			serviceSelector.tuneToChannelByIndex(indexOfService1);
			stall(EventListHelper.WAIT_FOR_TUNE);
			getEventList();
			/*
			 * Find the 5 events which overlaps and will cause booking time
			 * conflict
			 */
			if (false == findOverlappingEvents()) {
				TestLog
						.info(" [NSR_008_ViewingConflictCreation][init()] Did not find overlapping events,"
								+ " test cannot continue ");
			}

		} catch (InvalidLocatorException e) {
			TestLog
					.info("[init()] InvalidLocatorException"
							+ e.getMessageId());
		} catch (StreamException e) {
			TestLog.info("[init()] StreamException" + e.getMessageId());
		} catch (IllegalArgumentException e) {
			TestLog.info("[init()] IllegalArgumentException" + e.getMessage());
		} catch (ServiceNotFoundException e) {
			TestLog.info("[init()] ServiceNotFoundException "
					+ e.getMessageId());
		} catch (InvalidParameterException e) {
			TestLog.info("[init()] InvalidParameterException "
					+ e.getMessageId());
		} catch (BookingException e) {
			TestLog.info("[init()] BookingException " + e.getMessageId());
		}
		return true;
	}

	private void getServices() {

		TestLog.info("getService start ");
		try {
			/* Get the first service */
			while (indexOfService < serList.size()) {
				TestLog.info("indexOfService " + indexOfService);
				service1 = (Service) serList.elementAt(indexOfService);
				if (service1 != null) {
					/* copy the index of service1 */
					indexOfService1 = indexOfService;
					TestLog
							.info(" [NSR_008_ViewingConflictCreation][getService()] "
									+ "Service 1  name = "
									+ service1.getServiceName()
									+ " indexOfService1 = " + indexOfService1);
					indexOfService++;
					break;
				} else {
					indexOfService++;
				}

			}

			/* Get the second service */
			while (indexOfService < serList.size()) {
				TestLog.info("indexOfService " + indexOfService);
				service2 = (Service) serList.elementAt(indexOfService);
				if (service2 != null) {
					/* copy the index of service2 */
					indexOfService2 = indexOfService;
					TestLog
							.info(" [NSR_008_ViewingConflictCreation][getService()] "
									+ "Service 2  name = "
									+ service2.getServiceName()
									+ " indexOfService2 = " + indexOfService2);
					indexOfService++;
					break;
				} else {
					indexOfService++;
				}
			}

			/* Get the third service */
			while (indexOfService < serList.size()) {
				TestLog.info("indexOfService " + indexOfService);
				service3 = (Service) serList.elementAt(indexOfService);
				if (service3 != null) {
					/* copy the index of service3 */
					indexOfService3 = indexOfService;
					TestLog
							.info(" [NSR_008_ViewingConflictCreation][getService()] "
									+ "Service 3 name =  "
									+ service3.getServiceName()
									+ " indexOfService3 =  " + indexOfService3);
					indexOfService++;
					break;
				} else {
					indexOfService++;
				}
			}
			/* Get the Fourth service */
			while (indexOfService < serList.size()) {
				TestLog.info("indexOfService " + indexOfService);
				service4 = (Service) serList.elementAt(indexOfService);
				if (service4 != null) {
					/* copy the index of service3 */
					indexOfService4 = indexOfService;
					TestLog
							.info(" [NSR_008_ViewingConflictCreation][getService()] "
									+ "Service 4 name = "
									+ service4.getServiceName()
									+ " indexOfService4 = " + indexOfService4);
					indexOfService++;
					break;
				} else {
					indexOfService++;
				}
			}
			/* Get the Fifth service */
			while (indexOfService < serList.size()) {
				TestLog.info("indexOfService " + indexOfService);
				service5 = (Service) serList.elementAt(indexOfService);
				if (service5 != null) {
					/* copy the index of service3 */
					indexOfService5 = indexOfService;
					TestLog
							.info(" [NSR_008_ViewingConflictCreation][getService()] "
									+ "Service 5 name = "
									+ service5.getServiceName()
									+ " indexOfService5 =  " + indexOfService5);
					indexOfService++;
					break;
				} else {
					indexOfService++;
				}
			}
		} catch (InvalidServiceException e) {
			TestLog.info("[getService()] InvalidServiceException "
					+ e.getMessageId());
		}
		TestLog.info("getService end  ");
	}

	private void getEventList() {
		TestLog.info("getEventList start");

		try {
			/* Create event list for the 3 services */
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterMaxEvent(maxEvent);

			eventList1 = (DVBEventList) service1
					.getServiceEventList(eventFilter);
			TestLog
					.info(" [NSR_008_ViewingConflictCreation][getEventList()] Size of Event List 1 is = "
							+ eventList1.size());
			

			eventList2 = (DVBEventList) service2
					.getServiceEventList(eventFilter);
			TestLog
					.info(" [NSR_008_ViewingConflictCreation][getEventList()] Size of Event List 2 is = "
							+ eventList2.size());
			

			eventList3 = (DVBEventList) service3
					.getServiceEventList(eventFilter);
			TestLog
					.info(" [NSR_008_ViewingConflictCreation][getEventList()] Size of Event List 3 is = "
							+ eventList3.size());
			
			eventList4 = (DVBEventList) service4
					.getServiceEventList(eventFilter);
			TestLog
					.info(" [NSR_008_ViewingConflictCreation][getEventList()] Size of Event List 4 is = "
							+ eventList4.size());
			

			eventList5 = (DVBEventList) service5
					.getServiceEventList(eventFilter);
		
			TestLog
					.info(" [NSR_008_ViewingConflictCreation][getEventList()] Size of Event List 5 is = "
							+ eventList5.size());
		} catch (InvalidEventFilterException e) {
			TestLog.info("[getEventList()] InvalidEventFilterException "
					+ e.getMessageId());
		} catch (InvalidParameterException e) {
			TestLog.info("[getEventList()] InvalidParameterException "
					+ e.getMessageId());
		} catch (InvalidServiceException e) {
			TestLog.info("[getEventList()] InvalidServiceException "
					+ e.getMessageId());
		}
		TestLog.info("getEventList end");
	}

	public void execute() {
		BookingOptions options = null;
		XTVEventLocator eventLocator = null;

		try {

			TestLog
					.info(" [NSR_008_ViewingConflictCreation][execute()] called  ");

			TestLog.info(" Event 1 info  .. ");
			printEventInfo(event1);
			TestLog.info(" Event 1 info  .. ");
			printEventInfo(event2);
			TestLog.info(" Event 3 info  .. ");
			printEventInfo(event3);
			TestLog.info(" Event 4 info  .. ");
			printEventInfo(event4);
			TestLog.info(" Event 5 info  .. ");
			printEventInfo(event5);

			/* Book for recording 4 future events */
			recordHelper.addXTVBooking(event1, BookingType.SCHEDULER_RECORD);
			recordHelper.addXTVBooking(event2, BookingType.SCHEDULER_RECORD);
			recordHelper.addXTVBooking(event3, BookingType.SCHEDULER_RECORD);
			recordHelper.addXTVBooking(event4, BookingType.SCHEDULER_RECORD);
			stall(EventListHelper.WAIT_FOR_RECORDINGS);
			/* Book for view : the 5rd event which should cause conflict */

			options = BookingOptions
					.getBookingOptions(BookingType.AUTO_TUNE_REMIND);
			eventLocator = (XTVEventLocator) XTVManager.getInstance()
					.addEventBooking(event5, options);
			TestLog.info("Fith event is booked for auto tune remider ");

			XTVManager.getInstance().commitEventBooking(eventLocator,
					BookingCommitOptions.IGNORE_ALL_CONFLICT);

			/* Check if tuner predicted conflict */
			if (0 != ResourceConflictManager.getInstance().checkConflict(
					eventLocator, ResourceConflictManager.TUNER_PREDICTED_MASK)) {
				TestLog
						.info(" [NSR_008_ViewingConflictCreation][execute()] Booking time conflict occured, PASS ");
				isBookingTimeConflictOccured = true;
			} else {
				TestLog
						.info(" [NSR_008_ViewingConflictCreation][execute()] Booking time conflict did not occur, FAIL ");
			}
			/* Releasing the conflict */
			/*
			 * int conflictIdentifier = ResourceConflictManager.getInstance()
			 * .getConflictIdentifier(eventLocator,
			 * ConflictType.TUNER_PREDICTED);
			 * ResourceConflictManager.getInstance().releaseConflictIdentifier(
			 * conflictIdentifier);
			 */

			/* Max wait time for notification 10 seconds */
			int time = event5.getEventStartTime() - EPGTime.getUTCCurrentTime();
			TestLog.info("NSR_008_ViewingConflictCreation Time " + time);

			stall(event5.getEventStartTime() - EPGTime.getUTCCurrentTime() * 1
					* 60 * 1000);
			TestLog
					.info(" Inside Excute NSR_008_ViewingConflictCreation... Current time "
							+ EPGTime.getUTCCurrentTime());
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_008_ViewingConflictCreation][execute()] Exception Caught:InvalidParameterException "
							+ e.getMessageId());
		} catch (NoSuchElementException e) {
			TestLog
					.info(" [NSR_008_ViewingConflictCreation][execute()] Exception Caught:NoSuchElementException "
							+ e.getMessage());
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_008_ViewingConflictCreation][execute()] Exception Caught: BookingException"
							+ e.getMessageId());
		} catch (Exception e) {
			TestLog
					.info(" [NSR_008_ViewingConflictCreation][execute()] Exception Caught"
							+ e.getMessage());
			if (e.getMessage() == "Tuner is not available") {
				/* wait for notification */
				stall(EventListHelper.WAIT_FOR_TASKS_TO_COMPLETE);
			}
		}
	}

	public void unInit() {
		TestLog
				.info(" Inside uninit NSR_008_ViewingConflictCreation... Current time "
						+ EPGTime.getUTCCurrentTime());

		try {

			if (isBookingTimeConflictOccured == true) {
				TestLog
						.info(" [NSR_008_ViewingConflictCreation][unInit()] booking time conflict recieved. Testcase PASS");
				setResult(PASS);
			} else {
				TestLog
						.info(" [NSR_008_ViewingConflictCreation][unInit()]  booking time conflict not recieved"
								+ "Testcase FAIL"
								+ "isBookingTimeConflictOccured"
								+ isBookingTimeConflictOccured);
				setResult(FAIL);
			}
			recordHelper.deRegisterRecordListener(this, this);
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_008_ViewingConflictCreation][unInit()] Exception Caught:InvalidParameterException ");
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_008_ViewingConflictCreation][unInit()] Exception Caught:BookingException ");
			setResult(FAIL);
		}
		return;
	}

	public boolean conflictNotification(int xtvConflictType,
			int conflictIdentifier, int conflictReason) {

		/* This notifies any immediate conflicts */
		TestLog
				.info(" [NSR_008_ViewingConflictCreation][conflictNotification] Received notification conflict type "
						+ xtvConflictType + " Reason " + conflictReason);

		return false;
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {

		/*
		 * This notification happens when an event is booked for recording other
		 * than tuned channel
		 */

		TestLog
				.info(" [NSR_008_ViewingConflictCreation][xtvEventNotification] Received notification type "
						+ type);

		/* Need not consider this callback in this testcase scenario */
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		/*
		 * This notification happens when an watching (tuned service) event is
		 * booked for recording
		 */
		TestLog
				.info(" [NSR_008_ViewingConflictCreation][recordNotification] Received notification type "
						+ type);
	}

	/*
	 * This function finds the events which overlap with each other required to
	 * test the conflcit
	 */
	private boolean findOverlappingEvents() {
		int i = 0, j = 0, k = 0, l = 0, m = 0;
		boolean eventsOverlap = false;

		for (i = 1; i < maxEvent; i++) {
			/*
			 * Take the non current event of service 1 and check if it overlaps
			 * with service 2 event
			 */
			event1 = (Event) eventList1.elementAt(0);
			for (j = 1; j < maxEvent; j++) {
				event2 = (Event) eventList2.elementAt(0);
				if ((event1.getEventStartTime() <= event2.getEventStartTime()) ? (((event1
						.getEventStartTime() + (event1.getEventDuration() / 1000)) > event2
						.getEventStartTime()))
						: (((event2.getEventStartTime() + (event2
								.getEventDuration() / 1000)) > event1
								.getEventStartTime()))) {
					/* Both events overlapping, check with 3 rd event */
					for (k = 1; k < maxEvent; k++) {
						event3 = (Event) eventList3.elementAt(0);
						if ((event2.getEventStartTime() <= event3
								.getEventStartTime()) ? (((event2
								.getEventStartTime() + (event2
								.getEventDuration() / 1000)) > event3
								.getEventStartTime())) : (((event3
								.getEventStartTime() + (event3
								.getEventDuration() / 1000)) > event2
								.getEventStartTime()))) {
							/* All three events overlapping */

							for (l = 1; l < maxEvent; l++) {
								event4 = (Event) eventList4.elementAt(0);
								if ((event3.getEventStartTime() <= event4
										.getEventStartTime()) ? (((event3
										.getEventStartTime() + (event3
										.getEventDuration() / 1000)) > event4
										.getEventStartTime())) : (((event4
										.getEventStartTime() + (event4
										.getEventDuration() / 1000)) > event3
										.getEventStartTime()))) {
									/* All 4 events overlapping */
									for (m = 1; m < maxEvent; m++) {
										event5 = (Event) eventList5
												.elementAt(0);
										if ((event4.getEventStartTime() <= event5
												.getEventStartTime()) ? (((event4
												.getEventStartTime() + (event4
												.getEventDuration() / 1000)) > event5
												.getEventStartTime()))
												: (((event5.getEventStartTime() + (event5
														.getEventDuration() / 1000)) > event4
														.getEventStartTime()))) {
											/* All events overlapping */
											eventsOverlap = true;
											return eventsOverlap;
										}
									}
								}
							}
						}
					}
					break;
				}
			}
		}
		return eventsOverlap;
	}

	private void printEventInfo(Event event) {
		TestLog
				.info(" [NSR_008_ViewingConflictCreation][execute()] Event name = "
						+ event.getEventName()
						+ "start time "
						+ event.getEventStartTime()
						+ " Dur seconds "
						+ event.getEventDuration() / 1000);

		TestLog
				.info(" [NSR_008_ViewingConflictCreation][execute()] Event name = "
						+ event.getEventName());

		TestLog
				.info(" [NSR_008_ViewingConflictCreation][execute()] Event Current time = "
						+ EPGTime.getUTCCurrentTime());
		TestLog
				.info(" [NSR_008_ViewingConflictCreation][execute()] Event start time = "
						+ event.getEventStartTime());

	}

}
