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
 *  File Name               :   NSR_010_CreateRTCCancelFirstEventToResolve.java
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
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ConflictListener;
import com.nds.epg.xtvsi.rcm.ConflictReason;
import com.nds.epg.xtvsi.rcm.ConflictType;
import com.nds.epg.xtvsi.rcm.QueryType;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

/**
 * 
 * <strong>TestCase title: Recording Time Conflict, Resolve by canceling the
 * first event Confirm Resolve </strong><br>
 * 
 * <p>
 * <h5>Test Case steps</h5>
 * <ol>
 * <li>Get the 5 no of services from service list</li>
 * <li>Get an 4 number of current event from other 4 number of Services .</li>
 * <li>Tune to First normal service</li>
 * <li>Put 4 number of current event to record using API
 * xtvMgr.addEventBooking(event, options)of non tuned normal service wait for
 * conflict notification in conflictNotification(int xtvConflictType, int
 * conflictIdentifier, int conflictReason) call back method</li>
 * <li>After getting an conflict event list cancel first recording event from
 * the conflict event list</li>
 * 
 * <li>Criteria to pass the test cases :if we get conflict reason is
 * ConflictReason.RECORD_STARTING and resolve conflict by canceling the first
 * event should success</li>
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
public class NSR_010_CreateRTCCancelFirstEventToResolve extends TestCase
		implements RecordListener, XTVEventListener, ConflictListener,
		StreamStateListener {

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service1 = null;
	private Service service2 = null;
	private Service service3 = null;
	int indexOfService = 0;
	int indexOfService1 = 0;
	int indexOfService2 = 0;
	int indexOfService3 = 0;
	boolean notificationRecieved = false;
	boolean isRecoringTimeConflictResolved = false;
	RecordHelper recordHelper = null;
	ServiceSelector serviceSelector = null;
	Event event1 = null;
	Event event2 = null;
	boolean ignoreSupriousNotifications = false;
	boolean isFirstEventEndTimeLessthan20Seconds = false;
	boolean isSecondEventEndTimeLessthan20Seconds = false;
	int loopCount = 0;
	private Service service4;
	private int indexOfService4;
	private Service service5;
	private int indexOfService5;
	private boolean isThirdEventEndTimeLessthan20Seconds;
	private boolean isFourthEventEndTimeLessthan20Seconds;
	private Event event3;
	private Event event4;
	private StreamManager streamManager;

	public boolean init(String id, TestCaseParam param) {

		TestLog
				.info(" Inside init NSR_010_CreateRTCCancelFirstEventToResolve... ");

		try {
			recordHelper = new RecordHelper();
			recordHelper.registerRecordListener(this, this);
			recordHelper.registerRCMListener(this);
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
								.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][init()] "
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
								.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][init()] "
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
								.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][init()] "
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
								.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][init()] "
										+ "Service LTC name = "
										+ service4.getServiceName()
										+ "indexOfService4 = "
										+ indexOfService4);
						indexOfService++;
						break;
					} else {
						indexOfService++;
					}
				}
				/* Get the third service */
				while (indexOfService < serList.size()) {
					service5 = (Service) serList.elementAt(indexOfService);
					if (service3 != null) {
						/* copy the index of service3 */
						indexOfService5 = indexOfService;
						TestLog
								.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][init()] "
										+ "Service LTC name = "
										+ service5.getServiceName()
										+ "indexOfService5 = "
										+ indexOfService5);
						break;
					} else {
						indexOfService++;
					}
				}
			}
			streamManager = StreamManager.getInstance();
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			streamManager.tune(service1.getServiceLocator(), true);
			TestLog.info("Tuned to service: Service name  "
					+ service1.getServiceName());

			stall(EventListHelper.WAIT_FOR_TUNE);

		} catch (InvalidLocatorException e) {
			TestLog
					.info("[init()] InvalidLocatorException"
							+ e.getMessageId());
			return false;
		} catch (StreamException e) {
			TestLog.info("[init()] StreamException" + e.getMessageId());
			return false;
		} catch (IllegalArgumentException e) {
			TestLog.info("[init()] IllegalArgumentException" + e.getMessage());
			return false;
		} catch (InvalidServiceException e) {
			TestLog.info("[init()] InvalidServiceException "
					+ e.getMessageId());
			return false;
		} catch (InvalidParameterException e) {
			TestLog.info("[init()] InvalidParameterException "
					+ e.getMessageId());
			return false;
		} catch (BookingException e) {
			TestLog.info("[init()] BookingException " + e.getMessageId());
			return false;
		}
		return true;
	}

	public void execute() {
		try {

			TestLog
					.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter
					.setEventFilterMaxEvent(EventListHelper.EVENT_FILTER_MAX_EVENT_SIZE);
			do {

				if (loopCount >= 1) {
					TestLog
							.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][execute()] Conflicted events having timing issue."
									+ "booking event1 and event2 again for recording");
				}

				DVBEventList eventList = (DVBEventList) service2
						.getServiceEventList(eventFilter);
				if ((eventList != null) && (eventList.size() > 0)) {
					TestLog
							.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][execute()] Size of Event List is = "
									+ eventList.size());
					event1 = recordHelper.getCurrentEvent(eventList);
					/*
					 * used for conflict validation whether both the event1 and
					 * event2 fall in less than/more than 20 second category
					 */
					isFirstEventEndTimeLessthan20Seconds = RecordHelper.isEventEndTimeLessThan20Seconds;

				} else {
					TestLog
							.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][execute()] Size of Event List for service1 is not greater than zero. Testcase Fail"
									+ " eventList.size()= " + eventList.size());
					setResult(FAIL);
				}

				eventList = (DVBEventList) service3
						.getServiceEventList(eventFilter);
				if ((eventList != null) && (eventList.size() > 0)) {
					TestLog
							.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][execute()] Size of Event List3 is = "
									+ eventList.size());
					event2 = recordHelper.getCurrentEvent(eventList);
					/*
					 * used for conflict validation whether both the event1 and
					 * event2 fall in less than/more than 20 second category
					 */
					isSecondEventEndTimeLessthan20Seconds = RecordHelper.isEventEndTimeLessThan20Seconds;
				} else {
					TestLog
							.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][execute()] Size of Event List for service2 is not greater than zero. Testcase Fail"
									+ " eventList.size()= " + eventList.size());
					setResult(FAIL);
				}
				eventList = (DVBEventList) service4
						.getServiceEventList(eventFilter);
				if ((eventList != null) && (eventList.size() > 0)) {
					TestLog
							.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][execute()] Size of Event List4 is = "
									+ eventList.size());
					event3 = recordHelper.getCurrentEvent(eventList);
					/*
					 * used for conflict validation whether both the event1 and
					 * event2 fall in less than/more than 20 second category
					 */
					isThirdEventEndTimeLessthan20Seconds = RecordHelper.isEventEndTimeLessThan20Seconds;
				} else {
					TestLog
							.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][execute()] Size of Event List for service2 is not greater than zero. Testcase Fail"
									+ " eventList.size()= " + eventList.size());
					setResult(FAIL);
				}
				eventList = (DVBEventList) service5
						.getServiceEventList(eventFilter);
				if ((eventList != null) && (eventList.size() > 0)) {
					TestLog
							.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][execute()] Size of Event List2 is = "
									+ eventList.size());
					event4 = recordHelper.getCurrentEvent(eventList);
					/*
					 * used for conflict validation whether both the event1 and
					 * event2 fall in less than/more than 20 second category
					 */
					isFourthEventEndTimeLessthan20Seconds = RecordHelper.isEventEndTimeLessThan20Seconds;
				} else {
					TestLog
							.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][execute()] Size of Event List for service2 is not greater than zero. Testcase Fail"
									+ " eventList.size()= " + eventList.size());
					setResult(FAIL);
				}

				TestLog
						.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][execute()] Event1 name = "
								+ event1.getEventName());

				TestLog
						.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][execute()] Event1 Current time = "
								+ EPGTime.getUTCCurrentTime());
				TestLog
						.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][execute()] Event1 start time = "
								+ event1.getEventStartTime());

				TestLog
						.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][execute()] Event2 name= "
								+ event2.getEventName());

				TestLog
						.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][execute()] Event2 Current time = "
								+ EPGTime.getUTCCurrentTime());

				TestLog
						.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][execute()] Event2 start time = "
								+ event2.getEventStartTime());

				loopCount++;
			} while (((isFirstEventEndTimeLessthan20Seconds == true)
					&& (isSecondEventEndTimeLessthan20Seconds == false)
					&& (isThirdEventEndTimeLessthan20Seconds == false) && (isFourthEventEndTimeLessthan20Seconds == false))
					|| ((isFirstEventEndTimeLessthan20Seconds == true)
							&& (isSecondEventEndTimeLessthan20Seconds == true)
							&& (isThirdEventEndTimeLessthan20Seconds == false) && (isFourthEventEndTimeLessthan20Seconds == false))
					|| ((isFirstEventEndTimeLessthan20Seconds == true)
							&& (isSecondEventEndTimeLessthan20Seconds == false)
							&& (isThirdEventEndTimeLessthan20Seconds == true) && (isFourthEventEndTimeLessthan20Seconds == false))
					|| ((isFirstEventEndTimeLessthan20Seconds == true)
							&& (isSecondEventEndTimeLessthan20Seconds == false)
							&& (isThirdEventEndTimeLessthan20Seconds == false) && (isFourthEventEndTimeLessthan20Seconds == true))
					&& (loopCount <= 1));/*
										 * conflict validation whether both the
										 * event1 and event2 fall in less
										 * than/more than 20 second category
										 */

			/* Book for recording 4 current events to cause RTC */
			recordHelper.addXTVBooking(event1, BookingType.SCHEDULER_RECORD);
			recordHelper.addXTVBooking(event2, BookingType.SCHEDULER_RECORD);
			recordHelper.addXTVBooking(event3, BookingType.SCHEDULER_RECORD);
			recordHelper.addXTVBooking(event4, BookingType.SCHEDULER_RECORD);

			TestLog.info("Four record intiated ");
			
			streamManager = StreamManager.getInstance();
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			streamManager.tune(service5.getServiceLocator(), true);
			TestLog.info("Tuned to service: Service name  fifth service "
					+ service5.getServiceName());
			
			stall(nSRAjsSuite.WAIT_FOR_TWO_MIN + nSRAjsSuite.WAIT_FOR_TWO_MIN);

		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][execute()] Exception Caught:InvalidParameterException "
							+ e.getMessageId());
		} catch (NoSuchElementException e) {
			TestLog
					.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][execute()] Exception Caught:NoSuchElementException "
							+ e.getMessage());
		} catch (InvalidEventFilterException e) {
			TestLog
					.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][execute()] Exception Caught:InvalidEventFilterException "
							+ e.getMessageId());
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][execute()] Exception Caught: BookingException"
							+ e.getMessageId());
		} catch (Exception e) {
			TestLog
					.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][execute()] Exception Caught"
							+ e.getMessage());
			if (e.getMessage() == "Tuner is not available") {
				/* wait for notification */
				stall(EventListHelper.WAIT_FOR_TASKS_TO_COMPLETE);
			}
		}
	}

	public void unInit() {
		TestLog
				.info(" Inside uninit NSR_010_CreateRTCCancelFirstEventToResolve... ");

		try {
			if ((notificationRecieved == true)
					&& (isRecoringTimeConflictResolved == true)) {
				TestLog
						.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][unInit()] LTC notification recieved and recording time conflict resolved. Testcase PASS");
				setResult(PASS);
			} else {
				TestLog
						.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][unInit()] LTC notification not recieved or record time conflict not resolved"
								+ "Testcase FAIL"
								+ "notificationRecieved"
								+ notificationRecieved
								+ "isRecoringTimeConflictResolved"
								+ isRecoringTimeConflictResolved);
				setResult(FAIL);
			}
			recordHelper.deRegisterRCMListener(this);
			recordHelper.deRegisterRecordListener(this, this);
			recordHelper.deleteAllRecords();
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][unInit()] Exception Caught:InvalidParameterException "
							+ e.getMessageId());
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][unInit()] Exception Caught:BookingException "
							+ e.getMessageId());
			setResult(FAIL);
		}
		recordHelper = null;
		serviceSelector = null;
		serList = null;
		return;
	}

	public boolean conflictNotification(int xtvConflictType,
			int conflictIdentifier, int conflictReason) {
		int conflictSession = 0;
		XTVEventLocator xtvEventLoc = null;
		Event eventAffected = null;
		XTVEventList conflictEventList = null;
		int i = 0;
		boolean foundEvent = false;

		if (ignoreSupriousNotifications) {
			return true;
		}

		ignoreSupriousNotifications = true;

		try {
			notificationRecieved = true;
			if (xtvConflictType == ConflictType.TUNER_IMMEDIATE) {
				TestLog
						.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][conflictNotification] ConflictType.TUNER_IMMEDIATE notification Recieved");
				if (conflictReason == ConflictReason.RECORD_STARTING) {
					TestLog
							.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][conflictNotification] ConflictReason.RECORD_STARTING notification Recieved");
					/* Cancel the first event and check resolution */
					conflictSession = ResourceConflictManager.getInstance()
							.openConflictSession(conflictIdentifier);

					/* Get the conflicting event list */
					conflictEventList = (XTVEventList) ResourceConflictManager
							.getInstance().getConflictEventList(
									conflictIdentifier, conflictSession,
									QueryType.MONITORING_AFFECTING_SET);
					TestLog
							.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][conflictNotification()] Got conflcit xtv Event List size "
									+ conflictEventList.size());
					for (i = 0; i < conflictEventList.size(); i++) {
						xtvEventLoc = (XTVEventLocator) conflictEventList
								.getEventLocatorAt(i);
						if (xtvEventLoc != null) {
							/* Check if Affecting Event */
							if (xtvEventLoc.getXTVEventId() != ResourceConflictManager.LIVE_LOCATOR_ID) {
								foundEvent = true;
								/* First Affecting Event, Use for resolving */
								eventAffected = (XTVEvent) XTVManager
										.getInstance().getXTVEvent(xtvEventLoc);
								TestLog
										.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][conflictNotification()] Resolve by cancelling Event Name "
												+ eventAffected.getEventName());
								ResourceConflictManager.getInstance()
										.cancelEventInResolution(
												conflictIdentifier,
												conflictSession,
												(EventLocator) xtvEventLoc);
								if (ResourceConflictManager.getInstance()
										.commitResolution(conflictIdentifier,
												conflictSession, true)) {
									TestLog
											.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][conflictNotification()] Committed and Resolved Success, PASS");
									isRecoringTimeConflictResolved = true;
									break;
								} else {
									TestLog
											.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][conflictNotification()] Committed Resolved Failed");
								}
							}
						}
					}

					if (!foundEvent) {
						TestLog
								.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][conflictNotification()] Did not get the required event for test, FAIL");
					}

					/* Close Open Session */
					ResourceConflictManager.getInstance().closeConflictSession(
							conflictIdentifier, conflictSession);

				} else {
					TestLog
							.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][conflictNotification] not ConflictReason.RECORD_STARTING notification Recieved, reason "
									+ conflictReason);
				}
			} else {
				TestLog
						.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][conflictNotification] Not ConflictType.TUNER_IMMEDIATE notification Recieved,  type received is "
								+ xtvConflictType);
			}

			/* Release ConflictIdentifier */
			ResourceConflictManager.getInstance().releaseConflictIdentifier(
					conflictIdentifier);
		} catch (ConflictException e) {
			TestLog
					.info("[NSR_010_CreateRTCCancelFirstEventToResolve] [conflictNotification()] ConflictException"
							+ e.getMessageId());
			setResult(FAIL);
		} catch (InvalidParameterException e) {
			TestLog
					.info("[[NSR_010_CreateRTCCancelFirstEventToResolve] conflictNotification()] InvalidParameterException"
							+ e.getMessageId());
		} catch (InvalidLocatorException e) {
			TestLog
					.info("[NSR_010_CreateRTCCancelFirstEventToResolve] [conflictNotification()] InvalidLocatorException"
							+ e.getMessageId());
		} catch (BookingException e) {
			TestLog
					.info("[NSR_010_CreateRTCCancelFirstEventToResolve][conflictNotification()] BookingException"
							+ e.getMessageId());
		}
		return true;
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {

		/*
		 * This notification happens when an event is booked for recording other
		 * than tuned channel
		 */

		TestLog
				.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][xtvEventNotification] Received notification type "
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
				.info(" [NSR_010_CreateRTCCancelFirstEventToResolve][recordNotification] Received notification type "
						+ type);
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog
				.info("NSR_010_CreateRTCCancelFirstEventToResolve : streamStateChanged() streamType is "
						+ streamType + " and newState is " + newState);

		if (streamType == StreamType.LIVE
				&& newState == StreamStateListener.STREAM_STARTED) {
			TestLog
					.info("NSR_010_CreateRTCCancelFirstEventToResolve : streamStateChanged() inside STREAM_STARTED and LIVE ");

		}

	}
}
