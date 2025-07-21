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
 *  File Name               :   NSR_006a_BTCCreationCheckEventsName.java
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
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ConflictListener;
import com.nds.epg.xtvsi.rcm.ConflictType;
import com.nds.epg.xtvsi.rcm.QueryType;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

/**
 * 
 * <strong>TestCase title: Booking Time Conflict creation and check event name
 * </strong><br>
 * 
 * <p>
 * <h5>Test Case steps</h5>
 * <ol>
 * <li>Get the 5 no of services from service list</li>
 * <li>Get an 5 number of future event from N number of Services which is having
 * same start time .</li>
 * <li>Book 5 number of event to record using API xtvMgr.addEventBooking(event,
 * options)</li>
 * <li>After 5 events booked check for conflict
 * ResourceConflictManager.getInstance().checkConflict()</li>
 * <li>compare conflict event list with booked event list</li>
 * <li>Criteria to pass the test cases : if both conflict events name same as
 * booked events name pass the test cases</li>
 * </ol>
 * </p>
 * <p>
 * <h5>Note</h5>
 * <ol>
 * 
 * <li>This test cases for 4 SR only</li>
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

public class NSR_006a_BTCCreationCheckEventsName extends TestCase implements
		RecordListener, XTVEventListener, ConflictListener {

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service1 = null;
	private Service service2 = null;
	private Service service3 = null;
	int indexOfService = 0;
	int indexOfService1 = 0;
	int indexOfService2 = 0;
	int indexOfService3 = 0;
	RecordHelper recordHelper = null;
	boolean isConflictAllEventNamesChecked = false;
	ServiceSelector serviceSelector = null;
	DVBEventList eventList1 = null, eventList2 = null, eventList3 = null;
	static int maxEvent = 20;
	Event event1 = null, event2 = null, event3 = null;
	private Service service4;
	private int indexOfService4;
	private Service service5;
	private int indexOfService5;
	private DVBEventList eventList4;
	private DVBEventList eventList5;
	private Event event4;
	private Event event5;

	public boolean init(String id, TestCaseParam param) {

		TestLog.info(" Inside init NSR_006a_BTCCreationCheckEventsName... ");

		try {
			recordHelper = new RecordHelper();
			recordHelper.registerRecordListener(this, this);
			recordHelper.deleteAllRecords();
			serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			if ((serList != null) && (serList.size() > 0)) {
				/* Get the first service */
				while (indexOfService < serList.size()) {
					service1 = (Service) serList.elementAt(indexOfService);
					if (service1 != null) {
						/* copy the index of service1 */
						indexOfService1 = indexOfService;
						TestLog
								.info(" [NSR_006a_BTCCreationCheckEventsName][init()] "
										+ "Service1 name = "
										+ service1.getServiceName()
										+ "indexOfService1 = "
										+ indexOfService1);
						indexOfService++;
						break;
					} else {
						indexOfService++;
					}

				}

				/* Get the second service */
				while (indexOfService < serList.size()) {
					service2 = (Service) serList.elementAt(indexOfService);
					if (service2 != null) {
						/* copy the index of service2 */
						indexOfService2 = indexOfService;
						TestLog
								.info(" [NSR_006a_BTCCreationCheckEventsName][init()] "
										+ "Service2 name = "
										+ service2.getServiceName()
										+ "indexOfService2 = "
										+ indexOfService2);
						indexOfService++;
						break;
					} else {
						indexOfService++;
					}
				}

				/* Get the third service */
				while (indexOfService < serList.size()) {
					service3 = (Service) serList.elementAt(indexOfService);
					if (service3 != null) {
						/* copy the index of service3 */
						indexOfService3 = indexOfService;
						TestLog
								.info(" [NSR_006a_BTCCreationCheckEventsName][init()] "
										+ "Service LTC name = "
										+ service3.getServiceName()
										+ "indexOfService3 = "
										+ indexOfService3);
						indexOfService++;
						break;
					} else {
						indexOfService++;
					}
				}
				/* Get the 4 service */
				while (indexOfService < serList.size()) {
					service4 = (Service) serList.elementAt(indexOfService);
					if (service4 != null) {
						/* copy the index of service3 */
						indexOfService4 = indexOfService;
						TestLog
								.info(" [NSR_006a_BTCCreationCheckEventsName][init()] "
										+ "Service LTC name = "
										+ service4.getServiceName()
										+ "indexOfService4 = "
										+ indexOfService3);
						indexOfService++;
						break;
					} else {
						indexOfService++;
					}
				}
				/* Get the 5 service */
				while (indexOfService < serList.size()) {
					service5 = (Service) serList.elementAt(indexOfService);
					if (service5 != null) {
						/* copy the index of service3 */
						indexOfService5 = indexOfService;
						TestLog
								.info(" [NSR_006a_BTCCreationCheckEventsName][init()] "
										+ "Service LTC name = "
										+ service5.getServiceName()
										+ "indexOfService5 = "
										+ indexOfService3);

						break;
					} else {
						indexOfService++;
					}
				}
			}

			/* Tune to a service1 */
			serviceSelector.tuneToChannelByIndex(indexOfService1);
			stall(EventListHelper.WAIT_FOR_TUNE);

			/* Create event list for the 3 services */
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterMaxEvent(maxEvent);

			eventList1 = (DVBEventList) service1
					.getServiceEventList(eventFilter);
			event1 = (Event) eventList1.elementAt(0);
			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][init()] Size of Event List 1 is = "
							+ eventList1.size());
			eventList2 = (DVBEventList) service2
					.getServiceEventList(eventFilter);
			event2 = (Event) eventList2.elementAt(0);
			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][init()] Size of Event List 2 is = "
							+ eventList2.size());
			eventList3 = (DVBEventList) service3
					.getServiceEventList(eventFilter);
			event3 = (Event) eventList3.elementAt(0);
			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][init()] Size of Event List 3 is = "
							+ eventList3.size());
			eventList4 = (DVBEventList) service4
					.getServiceEventList(eventFilter);
			event4 = (Event) eventList4.elementAt(0);
			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][init()] Size of Event List 3 is = "
							+ eventList4.size());
			eventList5 = (DVBEventList) service5
					.getServiceEventList(eventFilter);
			event5 = (Event) eventList5.elementAt(0);
			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][init()] Size of Event List 3 is = "
							+ eventList5.size());
			/*
			 * Find the 3 events which overlaps and will cause booking time
			 * conflict
			 */
			/*
			 * if (false == findOverlappingEvents()) { TestLog.info(
			 * " [NSR_006a_BTCCreationCheckEventsName][init()] Did not find overlapping events,"
			 * + " test cannot continue "); }
			 */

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
		} catch (InvalidServiceException e) {
			TestLog.info("[init()] InvalidServiceException "
					+ e.getMessageId());
		} catch (InvalidParameterException e) {
			TestLog.info("[init()] InvalidParameterException "
					+ e.getMessageId());
		} catch (BookingException e) {
			TestLog.info("[init()] BookingException " + e.getMessageId());
		} catch (InvalidEventFilterException e) {
			TestLog.info("[init()] InvalidEventFilterException "
					+ e.getMessageId());
		}
		return true;
	}

	public void execute() {
		BookingOptions options = null;
		XTVEventLocator eventLocator = null;

		try {

			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] called ");

			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Event name = "
							+ event1.getEventName()
							+ "start time "
							+ event1.getEventStartTime()
							+ " Dur seconds "
							+ event1.getEventDuration() / 1000);
			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Event name2 = "
							+ event2.getEventName()
							+ "start time "
							+ event2.getEventStartTime()
							+ " Dur seconds "
							+ event2.getEventDuration() / 1000);
			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Event name3 = "
							+ event3.getEventName()
							+ "start time "
							+ event3.getEventStartTime()
							+ " Dur seconds "
							+ event3.getEventDuration() / 1000);
			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Event name3 = "
							+ event4.getEventName()
							+ "start time "
							+ event4.getEventStartTime()
							+ " Dur seconds "
							+ event4.getEventDuration() / 1000);
			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Event name3 = "
							+ event5.getEventName()
							+ "start time "
							+ event5.getEventStartTime()
							+ " Dur seconds "
							+ event5.getEventDuration() / 1000);
			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Event1 name = "
							+ event1.getEventName());

			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Event1 Current time = "
							+ EPGTime.getUTCCurrentTime());
			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Event1 start time = "
							+ event1.getEventStartTime());

			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Event2 name= "
							+ event2.getEventName());

			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Event2 Current time = "
							+ EPGTime.getUTCCurrentTime());

			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Event2 start time = "
							+ event2.getEventStartTime());
			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Event2 name= "
							+ event3.getEventName());

			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Event2 Current time = "
							+ EPGTime.getUTCCurrentTime());

			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Event2 start time = "
							+ event3.getEventStartTime());

			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Event2 name= "
							+ event4.getEventName());

			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Event2 Current time = "
							+ EPGTime.getUTCCurrentTime());

			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Event2 start time = "
							+ event4.getEventStartTime());
			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Event2 name= "
							+ event5.getEventName());

			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Event2 Current time = "
							+ EPGTime.getUTCCurrentTime());

			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Event2 start time = "
							+ event5.getEventStartTime());

			/* Book for recording 2 future events */
			recordHelper.addXTVBooking(event1, BookingType.SCHEDULER_RECORD);
			TestLog.info("event1 is booked ");

			recordHelper.addXTVBooking(event2, BookingType.SCHEDULER_RECORD);
			TestLog.info("event2 is booked ");
			recordHelper.addXTVBooking(event3, BookingType.SCHEDULER_RECORD);
			TestLog.info("event3 is booked ");
			recordHelper.addXTVBooking(event4, BookingType.SCHEDULER_RECORD);
			TestLog.info("event4 is booked ");
			stall(EventListHelper.WAIT_FOR_RECORDINGS);
			/* Book the 5rd event which should cause conflict */
			options = BookingOptions
					.getBookingOptions(BookingType.SCHEDULER_RECORD);
			eventLocator = (XTVEventLocator) XTVManager.getInstance()
					.addEventBooking(event5, options);
			XTVManager.getInstance().commitEventBooking(eventLocator,
					BookingCommitOptions.IGNORE_ALL_CONFLICT);

			/* Check if tuner predicted conflict */
			int g = ResourceConflictManager.getInstance().checkConflict(
					eventLocator, ResourceConflictManager.TUNER_PREDICTED_MASK);

			TestLog.info("[NSR_006a_BTCCreationCheckEventsName] Conflict g "
					+ g);
			if (0 != ResourceConflictManager.getInstance().checkConflict(
					eventLocator, ResourceConflictManager.TUNER_PREDICTED_MASK)) {
				TestLog
						.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Booking time conflict occured ");
				TestLog
						.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Booking time conflict occured ");
				if (true == checkConflictEventNames(eventLocator, event1,
						event2, event3, event4, event5)) {
					TestLog
							.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Booking time conflict event names match ");
					isConflictAllEventNamesChecked = true;
				} else {
					TestLog
							.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Booking time conflict event names dont match ");
				}
			} else {
				TestLog
						.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Booking time conflict did not occur, FAIL ");
			}
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Exception Caught:InvalidParameterException "
							+ e.getMessageId());
		} catch (NoSuchElementException e) {
			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Exception Caught:NoSuchElementException "
							+ e.getMessage());
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Exception Caught: BookingException"
							+ e.getMessageId());
		} catch (Exception e) {
			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][execute()] Exception Caught"
							+ e.getMessage());
			if (e.getMessage() == "Tuner is not available") {
				/* wait for notification */
				stall(EventListHelper.WAIT_FOR_TASKS_TO_COMPLETE);
			}
		}
	}

	public void unInit() {
		TestLog.info(" Inside uninit NSR_006a_BTCCreationCheckEventsName... ");

		try {
			TestLog.info("checkConflictEventNames.............10");
			if (isConflictAllEventNamesChecked == true) {
				TestLog
						.info(" [NSR_006a_BTCCreationCheckEventsName][unInit()] All conlict event names are checked. Testcase PASS");
				setResult(PASS);
			} else {
				TestLog
						.info(" [NSR_006a_BTCCreationCheckEventsName][unInit()] Conflict event names are not correct"
								+ "Testcase FAIL"
								+ "isConflictAllEventNamesChecked"
								+ isConflictAllEventNamesChecked);
				setResult(FAIL);
			}

			recordHelper.deRegisterRecordListener(this, this);
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][unInit()] Exception Caught:InvalidParameterException "
							+ e.getMessageId());
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][unInit()] Exception Caught:BookingException "
							+ e.getMessageId());
			setResult(FAIL);
		}
		return;
	}

	public boolean conflictNotification(int xtvConflictType,
			int conflictIdentifier, int conflictReason) {

		/* This notifies any immediate conflicts */
		TestLog
				.info(" [NSR_006a_BTCCreationCheckEventsName][conflictNotification] Received notification conflict type "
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
				.info(" [NSR_006a_BTCCreationCheckEventsName][xtvEventNotification] Received notification type "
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
				.info(" [NSR_006a_BTCCreationCheckEventsName][recordNotification] Received notification type "
						+ type);
	}

	/*
	 * This function finds the events which overlap with each other required to
	 * test the conflict
	 */
	private boolean findOverlappingEvents() {
		int i = 0, j = 0, k = 0, l = 0, m = 0;
		boolean eventsOverlap = false;

		for (i = 1; i < maxEvent; i++) {
			/*
			 * Take the non current event of service 1 and check if it overlaps
			 * with service 2 event
			 */
			event1 = (Event) eventList1.elementAt(i);
			for (j = 1; j < maxEvent; j++) {
				event2 = (Event) eventList2.elementAt(j);
				if ((event1.getEventStartTime() <= event2.getEventStartTime()) ? (((event1
						.getEventStartTime() + (event1.getEventDuration() / 1000)) > event2
						.getEventStartTime()))
						: (((event2.getEventStartTime() + (event2
								.getEventDuration() / 1000)) > event1
								.getEventStartTime()))) {
					/* Both events overlapping, check with 3 rd event */
					for (k = 1; k < maxEvent; k++) {
						event3 = (Event) eventList3.elementAt(k);
						if ((event2.getEventStartTime() <= event3
								.getEventStartTime()) ? (((event2
								.getEventStartTime() + (event2
								.getEventDuration() / 1000)) > event3
								.getEventStartTime())) : (((event3
								.getEventStartTime() + (event3
								.getEventDuration() / 1000)) > event2
								.getEventStartTime()))) {
							/* All events overlapping */
							for (l = 1; l < maxEvent; l++) {
								event4 = (Event) eventList4.elementAt(l);
								if ((event3.getEventStartTime() <= event4
										.getEventStartTime()) ? (((event3
										.getEventStartTime() + (event3
										.getEventDuration() / 1000)) > event4
										.getEventStartTime())) : (((event4
										.getEventStartTime() + (event4
										.getEventDuration() / 1000)) > event3
										.getEventStartTime()))) {
									/* All events overlapping */
									for (m = 1; m < maxEvent; m++) {
										event5 = (Event) eventList5
												.elementAt(m);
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

	private boolean checkConflictEventNames(XTVEventLocator eventLocator,
			Event ev1, Event ev2, Event ev3, Event ev4, Event ev5) {
		int conflictSession = 0;
		XTVEventLocator xtvEventLoc = null;
		Event eventAffected = null;
		XTVEventList conflictEventList = null;
		boolean foundEvent1 = false, foundEvent2 = false, foundEvent3 = false, foundEvent4 = false;
		int i = 0;
		int conflictIdentifier = 0;
		boolean foundAll = false;

		try {
			conflictIdentifier = ResourceConflictManager.getInstance()
					.getConflictIdentifier(eventLocator,
							ConflictType.TUNER_PREDICTED);/* NMJ Test */
			/* Check the conflict affected event names are matching */
			conflictSession = ResourceConflictManager.getInstance()
					.openConflictSession(conflictIdentifier);
			/* Get the conflicting event list */
			conflictEventList = (XTVEventList) ResourceConflictManager
					.getInstance().getConflictEventList(conflictIdentifier,
							conflictSession,
							QueryType.BOOKING_CONFLICTING_RECORDINGS);
			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][checkConflictEventNames()] Got conflcit xtv Event List size "
							+ conflictEventList.size());

			for (i = 0; i < conflictEventList.size(); i++) {
				xtvEventLoc = (XTVEventLocator) conflictEventList
						.getEventLocatorAt(i);
				if (xtvEventLoc != null) {
					/* Check if Live locator */
					if (xtvEventLoc.getXTVEventId() != ResourceConflictManager.LIVE_LOCATOR_ID) {
						/* Affecting Event, check with event name */
						eventAffected = (XTVEvent) XTVManager.getInstance()
								.getXTVEvent(xtvEventLoc);
						TestLog
								.info(" [NSR_006a_BTCCreationCheckEventsName][checkConflictEventNames()] Event Name "
										+ eventAffected.getEventName());
						if (0 == ev1.getEventName().compareTo(
								eventAffected.getEventName())) {
							TestLog
									.info(" [NSR_006a_BTCCreationCheckEventsName][checkConflictEventNames()] Found Event1 ");
							foundEvent1 = true;
						} else if (0 == ev2.getEventName().compareTo(
								eventAffected.getEventName())) {
							TestLog
									.info(" [NSR_006a_BTCCreationCheckEventsName][checkConflictEventNames()] Found Event2 ");
							foundEvent2 = true;
						} else if (0 == ev3.getEventName().compareTo(
								eventAffected.getEventName())) {
							TestLog
									.info(" [NSR_006a_BTCCreationCheckEventsName][checkConflictEventNames()] Found Event3 ");
							foundEvent3 = true;
						} else if (0 == ev4.getEventName().compareTo(
								eventAffected.getEventName())) {
							TestLog
									.info(" [NSR_006a_BTCCreationCheckEventsName][checkConflictEventNames()] Found Event4 ");
							foundEvent4 = true;
						} else {
							/* Nothing To do */
						}
					}
				}
			}
			/* Close Open Session */
			ResourceConflictManager.getInstance().closeConflictSession(
					conflictIdentifier, conflictSession);

			/* Release ConflictIdentifier */
			ResourceConflictManager.getInstance().releaseConflictIdentifier(
					conflictIdentifier);

			/* Check if all events are found */
			if (foundEvent1 && foundEvent2 && foundEvent3 && foundEvent4) {
				TestLog
						.info(" [NSR_006a_BTCCreationCheckEventsName][checkConflictEventNames()] All names found, PASS");
				foundAll = true;
			} else {
				TestLog
						.info(" [NSR_006a_BTCCreationCheckEventsName][checkConflictEventNames()] All names not found, foundEvent1 "
								+ foundEvent1 + "foundEvent2 " + foundEvent2);
				foundAll = false;
			}
		} catch (ConflictException e) {
			TestLog
					.info("[NSR_006a_BTCCreationCheckEventsName][checkConflictEventNames()] ConflictException"
							+ e.getMessageId());
		} catch (InvalidLocatorException e) {
			TestLog
					.info("[NSR_006a_BTCCreationCheckEventsName][checkConflictEventNames()]InvalidLocatorException"
							+ e.getMessageId());
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][checkConflictEventNames()] Exception Caught:InvalidParameterException "
							+ e.getMessageId());
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_006a_BTCCreationCheckEventsName][checkConflictEventNames()] Exception Caught:BookingException "
							+ e.getMessageId());
		}
		TestLog.info("checkConflictEventNames.............end ");
		return foundAll;

	}

}
