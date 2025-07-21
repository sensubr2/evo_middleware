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
 *  File Name               :   NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished.java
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
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.rcm.ConflictListener;

/**
 * 
 * <strong>TestCase title: Tune To Other Service After One Of Recordings Is Finished  </strong><br>
 * 
 * <p>
 * <h5>Test Case steps</h5>
 * <ol>
 * <li>Get the 4 no of services from service list</li>
 * <li>Get an  4 number of future event from 4 number of Services which is overlapping each other</li>
 * <li>Book 4 number of event to record using API xtvMgr.addEventBooking(event,options)</li>
 * <li>After finishing the first event recording tune to the 5th normal service  </li>
 * 
 * <li>Criteria to pass the test cases :5th Tune success and all event  recording should success </li>
 * </ol>
 * </p>
 * <p>
 * <h5>Note</h5>
 * <ol>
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

public class NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished extends
		TestCase implements RecordListener, XTVEventListener, ConflictListener,
		StreamStateListener {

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
	static int maxEvent = 10;
	boolean isBookingTimeConflictOccured = false;
	RecordHelper recordHelper = null;
	ServiceSelector serviceSelector = null;
	DVBEventList eventList1 = null, eventList2 = null, eventList3 = null,
			eventList4 = null, eventList5 = null;

	Event event1 = null, event2 = null, event3 = null, event4 = null,
			event5 = null;
	private int noOfRecoreded;
	private boolean recordIsStopped;
	private boolean isTestcasePass;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog
				.info(" Inside init NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished... ");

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
			 * Find the 4 events which overlaps and will cause booking time
			 * conflict
			 */
			if (false == findOverlappingEvents()) {
				TestLog
						.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][init()] Did not find overlapping events,"
								+ " test cannot continue ");
			}

		} catch (InvalidLocatorException e) {
			TestLog.info("[init()] InvalidLocatorException" + e.getMessageId());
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
				service1 = (Service) serList.elementAt(indexOfService);
				if (service1 != null) {
					/* copy the index of service1 */
					indexOfService1 = indexOfService;
					TestLog
							.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][getService()] "
									+ "Service1 name = "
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
				service2 = (Service) serList.elementAt(indexOfService);
				if (service2 != null) {
					/* copy the index of service2 */
					indexOfService2 = indexOfService;
					TestLog
							.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][getService()] "
									+ "Service2 name = "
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
				service3 = (Service) serList.elementAt(indexOfService);
				if (service3 != null) {
					/* copy the index of service3 */
					indexOfService3 = indexOfService;
					TestLog
							.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][getService()] "
									+ "Service3  = "
									+ service3.getServiceName()
									+ " indexOfService3 = " + indexOfService3);
					indexOfService++;
					break;
				} else {
					indexOfService++;
				}
			}
			/* Get the Fourth service */
			while (indexOfService < serList.size()) {
				service4 = (Service) serList.elementAt(indexOfService);
				if (service4 != null) {
					/* copy the index of service4 */
					indexOfService4 = indexOfService;
					TestLog
							.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][getService()] "
									+ "Service4  = "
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
				service5 = (Service) serList.elementAt(indexOfService);
				if (service5 != null) {
					/* copy the index of service3 */
					indexOfService5 = indexOfService;
					TestLog
							.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][getService()] "
									+ "Service LTC name = "
									+ service5.getServiceName()
									+ " indexOfService5 = " + indexOfService5);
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
					.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][getEventList()] Size of Event List of service "
							+ service1.getServiceName()
							+ " is = "
							+ eventList1.size());
			eventList2 = (DVBEventList) service2
					.getServiceEventList(eventFilter);
			TestLog
					.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][getEventList()] Size of Event List of "
							+ service2.getServiceName()
							+ "  is = "
							+ eventList2.size());
			eventList3 = (DVBEventList) service3
					.getServiceEventList(eventFilter);
			TestLog
					.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][getEventList()] Size of Event List "
							+ service3.getServiceName()
							+ "  is = "
							+ eventList3.size());
			eventList4 = (DVBEventList) service4
					.getServiceEventList(eventFilter);
			TestLog
					.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][getEventList()] Size of Event List "
							+ service4.getServiceName()
							+ "  is = "
							+ eventList4.size());

			eventList5 = (DVBEventList) service5
					.getServiceEventList(eventFilter);
			TestLog
					.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][getEventList()] Size of Event List "
							+ service5.getServiceName()
							+ "  is = "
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
					.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][execute()] called ");

			TestLog.info(" Event 1 info  .. ");
			printEventInfo(event1);
			TestLog.info(" Event 2 info  .. ");
			printEventInfo(event2);
			TestLog.info(" Event 3 info  .. ");
			printEventInfo(event3);
			TestLog.info(" Event 4 info  .. ");
			printEventInfo(event4);

			/* Book for recording 4 future events */
			recordHelper.addXTVBooking(event1, BookingType.SCHEDULER_RECORD);
			recordHelper.addXTVBooking(event2, BookingType.SCHEDULER_RECORD);
			recordHelper.addXTVBooking(event3, BookingType.SCHEDULER_RECORD);
			recordHelper.addXTVBooking(event4, BookingType.SCHEDULER_RECORD);
			stall(nSRAjsSuite.WAIT_TIME_FOR_FIVE_MINUTE);
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][execute()] Exception Caught:InvalidParameterException "
							+ e.getMessageId());
		} catch (NoSuchElementException e) {
			TestLog
					.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][execute()] Exception Caught:NoSuchElementException "
							+ e.getMessage());
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][execute()] Exception Caught: BookingException"
							+ e.getMessageId());
		} catch (Exception e) {
			TestLog
					.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][execute()] Exception Caught "
							+ e.getMessage());
			if (e.getMessage() == "Tuner is not available") {
				/* wait for notification */
				stall(EventListHelper.WAIT_FOR_TASKS_TO_COMPLETE);
			}
		}
	}

	public void unInit() {
		TestLog
				.info(" Inside uninit NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished... ");

		try {

			if (isTestcasePass == true) {
				TestLog
						.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][unInit()] booking time conflict recieved. Testcase PASS");
				setResult(PASS);
			} else {
				TestLog
						.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][unInit()]  booking time conflict not recieved"
								+ "Testcase FAIL"
								+ "isBookingTimeConflictOccured"
								+ isBookingTimeConflictOccured);
				setResult(FAIL);
			}
			recordHelper.deRegisterRecordListener(this, this);
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][unInit()] Exception Caught:InvalidParameterException ");
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][unInit()] Exception Caught:BookingException ");
			setResult(FAIL);
		}
		return;
	}

	public boolean conflictNotification(int xtvConflictType,
			int conflictIdentifier, int conflictReason) {

		/* This notifies any immediate conflicts */
		TestLog
				.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][conflictNotification] Received notification conflict type "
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
				.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][xtvEventNotification] Received notification type "
						+ type);

		/* Need not consider this callback in this testcase scenario */
	}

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
					.info("NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished : recordNotification() recording has Started noOfRecoreded "
							+ noOfRecoreded);
			noOfRecoreded++;
			stall(event1.getEventDuration() + nSRAjsSuite.WAIT_FOR_30_SEC);

		} else if (type == RecordNotificationType.RECORD_STOPED) {
			TestLog
					.info("NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished : recordNotification() recording has RecordNotificationType.RECORD_STOPED  ");

			if (recordIsStopped) {

				try {
					StreamManager.getInstance().registerListener(
							StreamListener.STREAM_STATE_LISTENER, this);
					StreamManager.getInstance().tune(
							service5.getServiceLocator());
					stall(nSRAjsSuite.WAIT_FOR_ONE_MIN);
					recordIsStopped = true;
				} catch (InvalidLocatorException e) {
					TestLog
							.info("NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished : recordNotification() InvalidLocatorException  ");
				} catch (StreamException e) {
					TestLog
							.info("NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished : recordNotification() StreamException   "
									+ e.getMessageId());
				} catch (InvalidParameterException e) {
					TestLog
							.info("NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished : recordNotification() InvalidParameterException   ");
				}

			}

		}
	}

	/*
	 * This function finds the events which overlap with each other required to
	 * test the conflcit
	 */
	private boolean findOverlappingEvents() {
		int i = 0, j = 0, k = 0, l = 0, m = 0;
		boolean eventsOverlap = false;

		TestLog.info("findOverlappingEvents start ");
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
							/* All three events overlapping */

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
									// All events overlapping
									eventsOverlap = true;
									return eventsOverlap;
								}
							}
						}
					}
					break;
				}
			}
		}
		TestLog.info("findOverlappingEvents end  eventsOverlap ??? "
				+ eventsOverlap);
		return eventsOverlap;
	}

	private void printEventInfo(Event event) {
		TestLog
				.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][execute()] Event name = "
						+ event.getEventName()
						+ "start time "
						+ event.getEventStartTime()
						+ " Dur seconds "
						+ event.getEventDuration() / 1000);

		TestLog
				.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][execute()] Event name = "
						+ event.getEventName());

		TestLog
				.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][execute()] Event Current time = "
						+ EPGTime.getUTCCurrentTime());
		TestLog
				.info(" [NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][execute()] Event start time = "
						+ event.getEventStartTime());

	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog
				.info("[NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][streamStateChanged()] stream type "
						+ streamType + " newState " + newState);
		if (streamType == StreamType.LIVE
				&& newState == StreamState.STREAM_STATE_STARTED) {
			TestLog
					.info("[NSR_021_TuneToOtherServiceAfterOneOfRecordingsIsFinished][streamStateChanged()]  Test case pass");
			isTestcasePass = true;
		}

	}

}
