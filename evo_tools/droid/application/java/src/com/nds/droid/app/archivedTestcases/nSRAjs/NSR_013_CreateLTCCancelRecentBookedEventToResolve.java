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
 *  File Name               :   NSR_013_CreateLTCCancelRecentBookedEventToResolve.java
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
 * <strong>TestCase title: Create LTC , Resolve by canceling the
 * recent booked  event  and Confirm Resolve </strong><br>
 * <p>
 * <h5>Test Case steps</h5>
 * <ol>
 * <li>Get the 5 no of services from service list</li>
 * <li>Get an 4 number of current event from N number of Services .</li>
 * <li>Put 4 number of event to record using API xtvMgr.addEventBooking(event,
 * options) and and tune to 5th non -recording normal service wait for conflict
 * notification in conflictNotification(int xtvConflictType, int
 * conflictIdentifier, int conflictReason) call back method</li>
 * <li>Get the conflict event name and cancel the recent event booked to resolve conflict</li>
 * 
 * <li>Criteria to pass the test cases :If we get StreamException while tuning
 * to non - recording normal service stating TUNER_NOT_AVAILABLE and Conflict
 * notification with conflict reason ConflictReason.LIVE_CHANNEL_CHANGE and if
 * cancel conflict is success, pass the test case</li>
 * </ol>
 * </p>
 * <p>
 * <h5>Note</h5>
 * <ol>
 * <li>This test cases for 4 SR only</li>
 * <li>This test case would resolve LTC and check if tune channel happened and
 * the event canceled recording as stopped</li>
 * <li>Before recording an event canceling and deleting all XTV event from
 * catalog or planner .</li>
 * <li>In unInit() of test cases canceling and deleting all XTV event from
 * catalog or planner</li>
 * </ol>
 * </p>
 * 
 * */
public class NSR_013_CreateLTCCancelRecentBookedEventToResolve extends TestCase
		implements RecordListener, XTVEventListener, ConflictListener {

	ServiceList serList = null;
	private Service service1 = null;
	private Service service2 = null;
	int indexOfService = 0;
	int indexOfService1 = 0;
	int indexOfService2 = 0;
	int indexOfService3 = 0;
	int loopCount = 0;
	private int count;

	
	RecordHelper recordHelper = null;
	ServiceSelector serviceSelector = null;
	
	boolean isConflictResolved = false;
	boolean isConflictReasonRecStarting = false;
	boolean notificationRecieved = false;
	boolean ignoreSupriousNotifications = false;
	boolean isFirstEventEndTimeLessthan20Seconds = false;
	boolean isSecondEventEndTimeLessthan20Seconds = false;
	
	private Event event1;
	private Event event2;
	private Event event3;
	private Event event4;
	
	private Service service3;
	private Service service4;
	private Service service5;
	private int indexOfService5;
	private int indexOfService4;
	private boolean isFourthEventEndTimeLessthan20Seconds;
	private boolean isThirdEventEndTimeLessthan20Seconds;
	
	public boolean init(String id, TestCaseParam param) {

		TestLog
				.info(" Inside init NSR_013_CreateLTCCancelRecentBookedEventToResolve... ");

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
								.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][init()] "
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
								.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][init()] "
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
								.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][init()] "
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
								.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][init()] "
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
				/* Get the 5 service */
				while (indexOfService < serList.size()) {
					service5 = (Service) serList.elementAt(indexOfService);
					if (service5 != null) {
						/* copy the index of service3 */
						indexOfService5 = indexOfService;
						TestLog
								.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][init()] "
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

			/* Tune to a service1 */
			serviceSelector.tuneToChannelByIndex(indexOfService1);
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
		} catch (ServiceNotFoundException e) {
			TestLog.info("[init()] ServiceNotFoundException "
					+ e.getMessageId());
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
					.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter
					.setEventFilterMaxEvent(EventListHelper.EVENT_FILTER_MAX_EVENT_SIZE);
			do {

				if (loopCount >= 1) {
					TestLog
							.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][execute()] Conflicted events having timing issue."
									+ "booking event1 and event2 again for recording");
				}

				DVBEventList eventList = (DVBEventList) service1
						.getServiceEventList(eventFilter);
				TestLog
						.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][execute()] Size of Event List is = "
								+ eventList.size());

				event1 = recordHelper.getCurrentEvent(eventList);

				/*
				 * used for conflict validation whether both the event1 and
				 * event2 fall in less than/more than 20 second category
				 */
				isFirstEventEndTimeLessthan20Seconds = RecordHelper.isEventEndTimeLessThan20Seconds;

				eventList = (DVBEventList) service2
						.getServiceEventList(eventFilter);
				TestLog
						.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][execute()] Size of Event List2 is = "
								+ eventList.size());

				event2 = recordHelper.getCurrentEvent(eventList);
				/*
				 * used for conflict validation whether both the event1 and
				 * event2 fall in less than/more than 20 second category
				 */
				isSecondEventEndTimeLessthan20Seconds = RecordHelper.isEventEndTimeLessThan20Seconds;

				TestLog
						.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][execute()] Event name = "
								+ event1.getEventName());
				TestLog
						.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][execute()] Event name2 = "
								+ event2.getEventName());

				eventList = (DVBEventList) service3
						.getServiceEventList(eventFilter);
				if ((eventList != null) && (eventList.size() > 0)) {
					TestLog
							.info(" [ConflictManagementTestCase1][execute()] Size of Event List2 is = "
									+ eventList.size());
					event3 = recordHelper.getCurrentEvent(eventList);
					/*
					 * used for conflict validation whether both the event1 and
					 * event2 fall in less than/more than 20 second category
					 */
					isThirdEventEndTimeLessthan20Seconds = RecordHelper.isEventEndTimeLessThan20Seconds;
				}
				eventList = (DVBEventList) service4
						.getServiceEventList(eventFilter);
				if ((eventList != null) && (eventList.size() > 0)) {
					TestLog
							.info(" [ConflictManagementTestCase1][execute()] Size of Event List2 is = "
									+ eventList.size());
					event4 = recordHelper.getCurrentEvent(eventList);
					/*
					 * used for conflict validation whether both the event1 and
					 * event2 fall in less than/more than 20 second category
					 */
					isFourthEventEndTimeLessthan20Seconds = RecordHelper.isEventEndTimeLessThan20Seconds;
				} else {
					TestLog
							.info(" [ConflictManagementTestCase1][execute()] Size of Event List for service2 is not greater than zero. Testcase Fail"
									+ " eventList.size()= " + eventList.size());
					setResult(FAIL);
				}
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

			/* Book for recording 4 current events */
			recordHelper.addXTVBooking(event1, BookingType.SCHEDULER_RECORD);
			recordHelper.addXTVBooking(event2, BookingType.SCHEDULER_RECORD);
			recordHelper.addXTVBooking(event3, BookingType.SCHEDULER_RECORD);
			recordHelper.addXTVBooking(event4, BookingType.SCHEDULER_RECORD);

			stall(EventListHelper.WAIT_FOR_RECORDINGS);

			/* Changing service should cause LTC */
			serviceSelector.tuneToChannelByIndex(indexOfService5);

		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][execute()] Exception Caught:InvalidParameterException "
							+ e.getMessageId());
		} catch (NoSuchElementException e) {
			TestLog
					.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][execute()] Exception Caught:NoSuchElementException "
							+ e.getMessage());
		} catch (InvalidEventFilterException e) {
			TestLog
					.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][execute()] Exception Caught:InvalidEventFilterException "
							+ e.getMessageId());
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][execute()] Exception Caught: BookingException"
							+ e.getMessageId());
		} catch (InvalidServiceException e) {
			TestLog
					.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][execute()] Exception Caught: InvalidServiceException"
							+ e.getMessageId());
		} catch (ConflictException e) {
			TestLog
					.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][execute()] Exception Caught: ConflictException"
							+ e.getMessageId());
		} catch (IllegalArgumentException e) {
			TestLog
					.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][execute()] Exception Caught: IllegalArgumentException"
							+ e.getMessage());
		} catch (ServiceNotFoundException e) {
			TestLog
					.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][execute()] Exception Caught: ServiceNotFoundException"
							+ e.getMessageId());
		} catch (InvalidLocatorException e) {
			TestLog
					.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][execute()] Exception Caught: InvalidLocatorException"
							+ e.getMessageId());
		} catch (StreamException e) {
			TestLog
					.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][execute()] Exception Caught: StreamException"
							+ e.getMessageId());
		} catch (Exception e) {
			TestLog
					.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][execute()] Exception Caught"
							+ e.getMessage());
			if (e.getMessage() == "Tuner is not available") {
				/* wait for notification */
				stall(EventListHelper.WAIT_FOR_TASKS_TO_COMPLETE);
			}
		}
	}

	public void unInit() {
		TestLog
				.info(" Inside uninit NSR_013_CreateLTCCancelRecentBookedEventToResolve... ");

		try {
			if ((notificationRecieved == true)
					&& ((isConflictResolved == true) || (isConflictReasonRecStarting == true))) {
				TestLog
						.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][unInit()] LTC notification recieved and conflict is resolved. Testcase PASS");
				setResult(PASS);
			} else {
				TestLog
						.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][unInit()] LTC notification not recieved or conflict not resolved."
								+ "Testcase FAIL"
								+ "notificationRecieved"
								+ notificationRecieved
								+ "isConflictResolved"
								+ isConflictResolved
								+ "isConflictReasonRecStarting"
								+ isConflictReasonRecStarting);
				setResult(FAIL);
			}
			recordHelper.deRegisterRCMListener(this);
			recordHelper.deRegisterRecordListener(this, this);
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][unInit()] Exception Caught:InvalidParameterException ");
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][unInit()] Exception Caught:BookingException ");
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
						.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][conflictNotification] ConflictType.TUNER_IMMEDIATE notification Recieved");
				if (conflictReason == ConflictReason.LIVE_CHANNEL_CHANGE) {
					TestLog
							.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][conflictNotification] ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved");
					/* Cancel the first event and check resolution */
					conflictSession = ResourceConflictManager.getInstance()
							.openConflictSession(conflictIdentifier);

					/* Get the conflicting event list */
					conflictEventList = (XTVEventList) ResourceConflictManager
							.getInstance().getConflictEventList(
									conflictIdentifier, conflictSession,
									QueryType.MONITORING_AFFECTING_SET);
					TestLog
							.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][conflictNotification()] Got conflcit xtv Event List size "
									+ conflictEventList.size());
					for (i = 0; i < conflictEventList.size(); i++) {
						ResourceConflictManager RCManager = ResourceConflictManager
								.getInstance();
						xtvEventLoc = (XTVEventLocator) conflictEventList
								.getEventLocatorAt(i);
						TestLog.info("Affected event xtvEventLoc "
								+ xtvEventLoc);
						if (xtvEventLoc != null) {
							/* Check if Affecting Event */
							if (xtvEventLoc.getXTVEventId() != ResourceConflictManager.LIVE_LOCATOR_ID) {

								foundEvent = true;
								if (count != conflictEventList.size()) {
									count++;
									TestLog.info("count " + count);
									continue;
								}

								/* Last Affecting Event, Use for resolving */
								eventAffected = (XTVEvent) XTVManager
										.getInstance().getXTVEvent(xtvEventLoc);
								TestLog
										.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][conflictNotification()] Resolve by cancelling Event Name "
												+ eventAffected.getEventName());
								RCManager.cancelEventInResolution(
										conflictIdentifier, conflictSession,
										(EventLocator) xtvEventLoc);
								TestLog
										.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][conflictNotification()] Checking resolve, Success, Now commit");
								if (RCManager.commitResolution(
										conflictIdentifier, conflictSession,
										true)) {
									TestLog
											.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][conflictNotification()] Committed and Resolved Success, PASS");
									isConflictResolved = true;
									stall(0);
									break;
								} else {
									TestLog
											.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][conflictNotification()] Committed Resolved Failed");
								}
							} else {
								TestLog
										.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][conflictNotification()] LIVE Locator id ");
								isConflictResolved = true;
							}
						}
					}

					if (!foundEvent) {
						TestLog
								.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][conflictNotification()] Did not get the required event for test, FAIL");
					}

					/* Close Open Session */
					ResourceConflictManager.getInstance().closeConflictSession(
							conflictIdentifier, conflictSession);

				} else {
					if (conflictReason == ConflictReason.RECORD_STARTING
							&& recordHelper.isBoundaryCondition()) {
						TestLog
								.info("[NSR_013_CreateLTCCancelRecentBookedEventToResolve] [conflictNotification]"
										+ " Test case is executed in boundry condition Hence change in conflict reason");
						isConflictReasonRecStarting = true;
					} else {
						TestLog
								.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][conflictNotification] not ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, reason "
										+ conflictReason);
					}
				}
			} else {
				TestLog
						.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][conflictNotification] Not ConflictType.TUNER_IMMEDIATE notification Recieved,  type received is "
								+ xtvConflictType);
			}

			/* Release ConflictIdentifier */
			ResourceConflictManager.getInstance().releaseConflictIdentifier(
					conflictIdentifier);
		} catch (ConflictException e) {
			TestLog.info("[conflictNotification()] ConflictException"
					+ e.getMessageId());
		} catch (InvalidLocatorException e) {
			TestLog.info("[conflictNotification()] InvalidLocatorException"
					+ e.getMessageId());
		} catch (BookingException e) {
			TestLog.info("[conflictNotification()] BookingException "
					+ e.getMessageId());
		} catch (InvalidParameterException e) {
			TestLog.info("[conflictNotification()] InvalidParameterException "
					+ e.getMessageId());
		} catch (Exception e) {
			TestLog.info("[conflictNotification()] Exception ");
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
				.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][xtvEventNotification] Received notification type "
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
				.info(" [NSR_013_CreateLTCCancelRecentBookedEventToResolve][recordNotification] Received notification type "
						+ type);
	}

}
