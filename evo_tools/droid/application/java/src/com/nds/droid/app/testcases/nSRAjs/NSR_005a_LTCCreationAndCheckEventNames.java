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
 *  File Name               :   NSR_005a_LTCCreationAndCheckEventNames.java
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
import com.nds.epg.si.SIManager;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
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
 * <strong>TestCase title: Live Tuner Conflict Creation and check effected event
 * name </strong><br>
 * 
 * <p>
 * <h5>Test Case steps</h5>
 * <ol>
 * <li>Get the N no of services from service list</li>
 * <li>Get an N number of current event from N number of Services .</li>
 * <li>Put N number of event to record using API xtvMgr.addEventBooking(event,
 * options) and and tune to non -recording normal service wait for conflict
 * notification in conflictNotification(int xtvConflictType, int
 * conflictIdentifier, int conflictReason) call back method</li>
 * <li>Get the conflict event name and compare with booked event name</li>
 * 
 * <li>Criteria to pass the test cases :If we get StreamException while tuning
 * to non - recording normal service stating TUNER_NOT_AVAILABLE and Conflict
 * notification with conflict reason ConflictReason.LIVE_CHANNEL_CHANGE and
 * conflict effected event name should match with event which is booked pass the
 * test case</li>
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
public class NSR_005a_LTCCreationAndCheckEventNames extends TestCase implements
		RecordListener, XTVEventListener, ConflictListener {

	ServiceList serList = null;
	private Service service1 = null;
	private Service service2 = null;
	private Service service3 = null;
	int indexOfService = 0;
	int indexOfService1 = 0;
	int indexOfService2 = 0;
	int indexOfService3 = 0;
	boolean notificationRecieved = false;
	boolean checkAllEventNames = false;
	boolean isConflictReasonRecStarting = false;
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
	private boolean foundEvent3;
	private boolean foundEvent4;

	public boolean init(String id, TestCaseParam param) {

		TestLog.info(" Inside init NSR_005a_LTCCreationAndCheckEventNames... ");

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
								.info(" [NSR_005a_LTCCreationAndCheckEventNames][init()] "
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
								.info(" [NSR_005a_LTCCreationAndCheckEventNames][init()] "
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
								.info(" [NSR_005a_LTCCreationAndCheckEventNames][init()] "
										+ "Service 3 name = "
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
								.info(" [NSR_005a_LTCCreationAndCheckEventNames][init()] "
										+ "Service 4 name = "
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
								.info(" [NSR_005a_LTCCreationAndCheckEventNames][init()] "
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
			TestLog.info("[init()] InvalidLocatorException" + e.getMessageId());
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
			TestLog
					.info("[init()] InvalidServiceException "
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
					.info(" [NSR_005a_LTCCreationAndCheckEventNames][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter
					.setEventFilterMaxEvent(EventListHelper.EVENT_FILTER_MAX_EVENT_SIZE);
			do {

				if (loopCount >= 1) {
					TestLog
							.info(" [NSR_005a_LTCCreationAndCheckEventNames][execute()] Conflicted events having timing issue."
									+ "booking event1 and event2 again for recording");
				}

				DVBEventList eventList = (DVBEventList) service1
						.getServiceEventList(eventFilter);
				TestLog
						.info(" [NSR_005a_LTCCreationAndCheckEventNames][execute()] Size of Event List is = "
								+ eventList.size());

				event1 = recordHelper.getCurrentEvent(eventList);
				System.out.println("DROID event1 " + event1);

				/*
				 * used for conflict validation whether both the event1 and
				 * event2 fall in less than/more than 20 second category
				 */
				isFirstEventEndTimeLessthan20Seconds = RecordHelper.isEventEndTimeLessThan20Seconds;

				eventList = (DVBEventList) service2
						.getServiceEventList(eventFilter);
				TestLog
						.info(" [NSR_005a_LTCCreationAndCheckEventNames][execute()] Size of Event List2 is = "
								+ eventList.size());

				event2 = recordHelper.getCurrentEvent(eventList);
				System.out.println("DROID event2 " + event2);
				/*
				 * used for conflict validation whether both the event1 and
				 * event2 fall in less than/more than 20 second category
				 */
				isSecondEventEndTimeLessthan20Seconds = RecordHelper.isEventEndTimeLessThan20Seconds;

				eventList = (DVBEventList) service3
						.getServiceEventList(eventFilter);
				if ((eventList != null) && (eventList.size() > 0)) {
					TestLog
							.info(" [ConflictManagementTestCase1][execute()] Size of Event List3 is = "
									+ eventList.size());
					event3 = recordHelper.getCurrentEvent(eventList);
					System.out.println("DROID event3 " + event3);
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
							.info(" [ConflictManagementTestCase1][execute()] Size of Event List4 is = "
									+ eventList.size());
					event4 = recordHelper.getCurrentEvent(eventList);
					System.out.println("DROID event4 " + event4);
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
				TestLog
						.info(" [NSR_005a_LTCCreationAndCheckEventNames][execute()] Event name = "
								+ event1.getEventName());
				TestLog
						.info(" [NSR_005a_LTCCreationAndCheckEventNames][execute()] Event name2 = "
								+ event2.getEventName());
				TestLog
						.info(" [NSR_005a_LTCCreationAndCheckEventNames][execute()] Event name2 = "
								+ event3.getEventName());
				TestLog
						.info(" [NSR_005a_LTCCreationAndCheckEventNames][execute()] Event name2 = "
								+ event4.getEventName());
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

			stall(nSRAjsSuite.WAIT_FOR_FOUR_MIN);

			/* Changing service should cause LTC */
			serviceSelector.tuneToChannelByIndex(indexOfService5);
			TestLog
					.info(" [NSR_005a_LTCCreationAndCheckEventNames][execute()] Tunned to channel ");

		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_005a_LTCCreationAndCheckEventNames][execute()] Exception Caught:InvalidParameterException "
							+ e.getMessageId());
		} catch (NoSuchElementException e) {
			TestLog
					.info(" [NSR_005a_LTCCreationAndCheckEventNames][execute()] Exception Caught:NoSuchElementException "
							+ e.getMessage());
		} catch (InvalidEventFilterException e) {
			TestLog
					.info(" [NSR_005a_LTCCreationAndCheckEventNames][execute()] Exception Caught:InvalidEventFilterException "
							+ e.getMessageId());
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_005a_LTCCreationAndCheckEventNames][execute()] Exception Caught: BookingException"
							+ e.getMessageId());
		} catch (InvalidServiceException e) {
			TestLog
					.info(" [NSR_005a_LTCCreationAndCheckEventNames][execute()] Exception Caught: InvalidServiceException"
							+ e.getMessageId());
		} catch (ConflictException e) {
			TestLog
					.info(" [NSR_005a_LTCCreationAndCheckEventNames][execute()] Exception Caught: ConflictException"
							+ e.getMessageId());
		} catch (IllegalArgumentException e) {
			TestLog
					.info(" [NSR_005a_LTCCreationAndCheckEventNames][execute()] Exception Caught: IllegalArgumentException"
							+ e.getMessage());
		} catch (ServiceNotFoundException e) {
			TestLog
					.info(" [NSR_005a_LTCCreationAndCheckEventNames][execute()] Exception Caught: ServiceNotFoundException"
							+ e.getMessageId());
		} catch (InvalidLocatorException e) {
			TestLog
					.info(" [NSR_005a_LTCCreationAndCheckEventNames][execute()] Exception Caught: InvalidLocatorException"
							+ e.getMessageId());
		} catch (StreamException e) {
			TestLog
					.info(" [NSR_005a_LTCCreationAndCheckEventNames][execute()] Exception Caught: StreamException"
							+ e.getMessageId());

			if (e.getMessageId() == StreamException.TUNER_NOT_AVAILABLE) {
				/* wait for notification */
				TestLog
						.info("[NSR_005a_LTCCreationAndCheckEventNames][execute()]  Stream exception TUNER NOT AVAILABLE (Excepted  behaviour)");
				stall(nSRAjsSuite.WAIT_FOR_FOUR_MIN);
			}
		} catch (Exception e) {
			TestLog
					.info(" [NSR_005a_LTCCreationAndCheckEventNames][execute()] Exception Caught"
							+ e.getMessage());
			if (e.getMessage() == "Tuner is not available") {
				/* wait for notification */
				stall(EventListHelper.WAIT_FOR_TASKS_TO_COMPLETE);
			}
		}
	}

	public void unInit() {
		TestLog
				.info(" Inside uninit NSR_005a_LTCCreationAndCheckEventNames... ");

		try {
			if ((notificationRecieved == true)
					&& ((checkAllEventNames == true) || (isConflictReasonRecStarting == true))) {
				TestLog
						.info(" [NSR_005a_LTCCreationAndCheckEventNames][unInit()] LTC notification with correct conflict reason Recieved and all event names checked. Testcase PASS");
				setResult(PASS);
			} else {
				TestLog
						.info(" [NSR_005a_LTCCreationAndCheckEventNames][unInit()] LTC notification not recieved or event names check failed."
								+ "Testcase FAIL"
								+ "notificationRecieved"
								+ notificationRecieved
								+ "checkAllEventNames"
								+ checkAllEventNames
								+ "isConflictReasonRecStarting"
								+ isConflictReasonRecStarting);
				setResult(FAIL);
			}
			recordHelper.deRegisterRCMListener(this);
			recordHelper.deRegisterRecordListener(this, this);
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_005a_LTCCreationAndCheckEventNames][unInit()] Exception Caught:InvalidParameterException "
							+ e.getMessageId());
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_005a_LTCCreationAndCheckEventNames][unInit()] Exception Caught:BookingException "
							+ e.getMessageId());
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
		boolean foundEvent1 = false, foundEvent2 = false, foundLTCService = false;
		int i = 0;

		if (ignoreSupriousNotifications) {
			return true;
		}

		ignoreSupriousNotifications = true;

		try {
			notificationRecieved = true;
			if (xtvConflictType == ConflictType.TUNER_IMMEDIATE) {
				TestLog
						.info(" [NSR_005a_LTCCreationAndCheckEventNames][conflictNotification] ConflictType.TUNER_IMMEDIATE notification Recieved");
				if (conflictReason == ConflictReason.LIVE_CHANNEL_CHANGE) {
					TestLog
							.info(" [NSR_005a_LTCCreationAndCheckEventNames][conflictNotification] ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved");
					/* Check the conflict affected event names are matching */
					conflictSession = ResourceConflictManager.getInstance()
							.openConflictSession(conflictIdentifier);

					/* Get the conflicting event list */
					conflictEventList = (XTVEventList) ResourceConflictManager
							.getInstance().getConflictEventList(
									conflictIdentifier, conflictSession,
									QueryType.MONITORING_AFFECTING_SET);
					TestLog
							.info(" [NSR_005a_LTCCreationAndCheckEventNames][conflictNotification()] Got conflcit xtv Event List size "
									+ conflictEventList.size());
					for (i = 0; i < conflictEventList.size(); i++) {
						xtvEventLoc = (XTVEventLocator) conflictEventList
								.getEventLocatorAt(i);
						if (xtvEventLoc != null) {
							/* Check if Live locator */
							TestLog.info("xtvEventLoc.getXTVEventId() ---->"
									+ xtvEventLoc.getXTVEventId());

							if (xtvEventLoc.getXTVEventId() != ResourceConflictManager.LIVE_LOCATOR_ID) {
								/* Affecting Event, check with event name */
								eventAffected = (XTVEvent) XTVManager
										.getInstance().getXTVEvent(xtvEventLoc);
								TestLog
										.info(" [NSR_005a_LTCCreationAndCheckEventNames][conflictNotification()] Event Name "
												+ eventAffected.getEventName());
								TestLog
										.info("event 1 "
												+ event1.getEventName());
								TestLog
										.info("event 2 "
												+ event2.getEventName());
								TestLog
										.info("event 3 "
												+ event3.getEventName());
								TestLog
										.info("event 4 "
												+ event4.getEventName());

								if (0 == event1.getEventName().compareTo(
										eventAffected.getEventName())) {
									TestLog
											.info(" [NSR_005a_LTCCreationAndCheckEventNames][conflictNotification()] Found Event1 ");
									foundEvent1 = true;
								} else if (0 == event2
										.getEventName()
										.compareTo(eventAffected.getEventName())) {
									TestLog
											.info(" [NSR_005a_LTCCreationAndCheckEventNames][conflictNotification()] Found Event2 ");
									foundEvent2 = true;
								} else if (0 == event3
										.getEventName()
										.compareTo(eventAffected.getEventName())) {
									TestLog
											.info(" [NSR_005a_LTCCreationAndCheckEventNames][conflictNotification()] Found Event2 ");
									foundEvent3 = true;
								} else if (0 == event4
										.getEventName()
										.compareTo(eventAffected.getEventName())) {
									TestLog
											.info(" [NSR_005a_LTCCreationAndCheckEventNames][conflictNotification()] Found Event2 ");
									foundEvent4 = true;
								} else {
									/* Nothing To do */

								}

							} else {
								TestLog.info("It is love locatoer sunil ");
								/* Live Locator, check Service Name */
								Service service = SIManager
										.getInstance()
										.getService(
												((ServiceLocator) ResourceConflictManager
														.getInstance()
														.getConflictLiveLocator()));
								if (0 == service.getServiceName().compareTo(
										service5.getServiceName())) {
									TestLog
											.info(" [NSR_005a_LTCCreationAndCheckEventNames][conflictNotification()] Found LTC Service ");
									foundLTCService = true;
								}
							}
						}
					}
					/* Check if all events are found */
					TestLog.info("foundEvent1 " + foundEvent1 + " foundEvent2 "
							+ foundEvent2 + " foundEvent3 " + foundEvent3
							+ " foundEvent4 " + foundEvent4
							+ " foundLTCService " + foundLTCService);
					if (foundEvent1 && foundEvent2 && foundLTCService
							&& foundEvent3 && foundEvent4) {
						TestLog
								.info(" [NSR_005a_LTCCreationAndCheckEventNames][conflictNotification()] All names found, PASS");
						checkAllEventNames = true;
					} else {
						TestLog
								.info(" [NSR_005a_LTCCreationAndCheckEventNames][conflictNotification()] All names not found, foundEvent1 "
										+ foundEvent1
										+ "foundEvent2 "
										+ foundEvent2
										+ "foundLTCService "
										+ foundLTCService);
					}
					/* Close Open Session */
					ResourceConflictManager.getInstance().closeConflictSession(
							conflictIdentifier, conflictSession);

				} else {
					if (conflictReason == ConflictReason.RECORD_STARTING
							&& recordHelper.isBoundaryCondition()) {
						TestLog
								.info("[NSR_005a_LTCCreationAndCheckEventNames] [conflictNotification]"
										+ " Test case is executed in boundry condition Hence change in conflict reason");
						isConflictReasonRecStarting = true;
					} else {
						TestLog
								.info(" [NSR_005a_LTCCreationAndCheckEventNames][conflictNotification] not ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, reason "
										+ conflictReason);
					}
				}
			} else {
				TestLog
						.info(" [NSR_005a_LTCCreationAndCheckEventNames][conflictNotification] Not ConflictType.TUNER_IMMEDIATE notification Recieved,  type received is "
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
		} catch (InvalidServiceException e) {
			TestLog
					.info(" [conflictNotification()] Exception Caught:InvalidServiceException "
							+ e.getMessageId());
		} catch (BookingException e) {
			TestLog
					.info("[conflictNotification()] Exception Caught:BookingException "
							+ e.getMessageId());
		} catch (Exception e) {
			TestLog.info("[conflictNotification()] Exception Exception ");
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
				.info(" [NSR_005a_LTCCreationAndCheckEventNames][xtvEventNotification] Received notification type "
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
				.info(" [NSR_005a_LTCCreationAndCheckEventNames][recordNotification] Received notification type "
						+ type);
	}

}
