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
 *  File Name               :   NSR_007_RecordConflictCreation.java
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
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ConflictListener;
import com.nds.epg.xtvsi.rcm.ConflictReason;
import com.nds.epg.xtvsi.rcm.ConflictType;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

/**
 * 
 * <strong>TestCase title: Recording Time Conflict creation </strong><br>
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
 * 
 * <li>Criteria to pass the test cases :if we get conflict reason is
 * ConflictReason.RECORD_STARTING pass the test case</li>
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
public class NSR_007_RecordConflictCreation extends TestCase implements
		RecordListener, XTVEventListener, ConflictListener, StreamStateListener {

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service1 = null;
	private Service service2 = null;
	private Service service3 = null;
	private StreamManager streamManager = null;
	int indexOfService = 0;
	int indexOfService1 = 0;
	int indexOfService2 = 0;
	int indexOfService3 = 0;
	boolean notificationRecieved = false;
	boolean isConflictReasonRecStarting = false;
	RecordHelper recordHelper = null;
	ServiceSelector serviceSelector = null;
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
	private boolean resultStatus;

	public boolean init(String id, TestCaseParam param) {

		TestLog.info(" Inside init NSR_007_RecordConflictCreation... ");

		try {
			recordHelper = new RecordHelper();
			streamManager = StreamManager.getInstance();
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
								.info(" [NSR_007_RecordConflictCreation][init()] "
										+ "Service1 name = "
										+ service1.getServiceName()
										+ "  indexOfService1 = "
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
								.info(" [NSR_007_RecordConflictCreation][init()] "
										+ "Service2 name = "
										+ service2.getServiceName()
										+ "  indexOfService2 = "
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
								.info(" [NSR_007_RecordConflictCreation][init()] "
										+ "service3 name = "
										+ service3.getServiceName()
										+ "  indexOfService3 = "
										+ indexOfService3);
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
						/* copy the index of service3 */
						indexOfService4 = indexOfService;
						TestLog
								.info(" [NSR_007_RecordConflictCreation][init()] "
										+ "service4  = "
										+ service4.getServiceName()
										+ "  indexOfService4 = "
										+ indexOfService3);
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
								.info(" [NSR_007_RecordConflictCreation][init()] "
										+ "service5 LTC name =  "
										+ service5.getServiceName()
										+ " indexOfService5 = " 
										+ indexOfService3);
						break;
					} else {
						indexOfService++;
					}
				}
			}

			/* Tune to a service1 */

			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			streamManager.tune(service1.getServiceLocator(), true);
			TestLog.info("Tuned to service: Service name  " + service1.getServiceName());
			stall(nSRAjsSuite.WAIT_FOR_ONE_MIN);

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
					.info(" [NSR_007_RecordConflictCreation][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter
					.setEventFilterMaxEvent(EventListHelper.EVENT_FILTER_MAX_EVENT_SIZE);

			Event event1 = null, event2 = null, event3 = null, event4 = null;
			do {

				if (loopCount >= 1) {
					TestLog
							.info(" [NSR_007_RecordConflictCreation][execute()] Conflicted events having timing issue."
									+ "booking event1 and event2 again for recording");
				}

				DVBEventList eventList = (DVBEventList) service2
						.getServiceEventList(eventFilter);
				if ((eventList != null) && (eventList.size() > 0)) {
					TestLog
							.info(" [NSR_007_RecordConflictCreation][execute()] Size of Event List is = "
									+ eventList.size());
					event1 = recordHelper.getCurrentEvent(eventList);
					/*
					 * used for conflict validation whether both the event1 and
					 * event2 fall in less than/more than 20 second category
					 */
					isFirstEventEndTimeLessthan20Seconds = RecordHelper.isEventEndTimeLessThan20Seconds;

				} else {
					TestLog
							.info(" [NSR_007_RecordConflictCreation][execute()] Size of Event List for service1 is not greater than zero. Testcase Fail"
									+ " eventList.size()= " + eventList.size());
					setResult(FAIL);
				}

				eventList = (DVBEventList) service3
						.getServiceEventList(eventFilter);
				if ((eventList != null) && (eventList.size() > 0)) {
					TestLog
							.info(" [NSR_007_RecordConflictCreation][execute()] Size of Event List2 is = "
									+ eventList.size());
					event2 = recordHelper.getCurrentEvent(eventList);
					/*
					 * used for conflict validation whether both the event1 and
					 * event2 fall in less than/more than 20 second category
					 */
					isSecondEventEndTimeLessthan20Seconds = RecordHelper.isEventEndTimeLessThan20Seconds;
				}
				eventList = (DVBEventList) service4
						.getServiceEventList(eventFilter);
				if ((eventList != null) && (eventList.size() > 0)) {
					TestLog
							.info(" [NSR_007_RecordConflictCreation][execute()] Size of Event List3 is = "
									+ eventList.size());
					event3 = recordHelper.getCurrentEvent(eventList);
					/*
					 * used for conflict validation whether both the event1 and
					 * event2 fall in less than/more than 20 second category
					 */
					isThirdEventEndTimeLessthan20Seconds = RecordHelper.isEventEndTimeLessThan20Seconds;
				}
				eventList = (DVBEventList) service5
						.getServiceEventList(eventFilter);
				if ((eventList != null) && (eventList.size() > 0)) {
					TestLog
							.info(" [NSR_007_RecordConflictCreation][execute()] Size of Event List4 is = "
									+ eventList.size());
					event4 = recordHelper.getCurrentEvent(eventList);
					/*
					 * used for conflict validation whether both the event1 and
					 * event2 fall in less than/more than 20 second category
					 */
					isFourthEventEndTimeLessthan20Seconds = RecordHelper.isEventEndTimeLessThan20Seconds;
				} else {
					TestLog
							.info(" [NSR_007_RecordConflictCreation][execute()] Size of Event List for service2 is not greater than zero. Testcase Fail"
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
					&& (loopCount <= 1));

			/* Book for recording 3 current events */
			recordHelper.addXTVBooking(event1, BookingType.SCHEDULER_RECORD);
			recordHelper.addXTVBooking(event2, BookingType.SCHEDULER_RECORD);
			recordHelper.addXTVBooking(event3, BookingType.SCHEDULER_RECORD);

			/* booking this recording will cause LTC */
			recordHelper.addXTVBooking(event4, BookingType.SCHEDULER_RECORD);

			stall(nSRAjsSuite.WAIT_FOR_FOUR_MIN);

		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_007_RecordConflictCreation][execute()] Exception Caught:InvalidParameterException "
							+ e.getMessageId());
		} catch (NoSuchElementException e) {
			TestLog
					.info(" [NSR_007_RecordConflictCreation][execute()] Exception Caught:NoSuchElementException "
							+ e.getMessage());
		} catch (InvalidEventFilterException e) {
			TestLog
					.info(" [NSR_007_RecordConflictCreation][execute()] Exception Caught:InvalidEventFilterException "
							+ e.getMessageId());
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_007_RecordConflictCreation][execute()] Exception Caught: BookingException"
							+ e.getMessageId());
		} catch (InvalidServiceException e) {
			TestLog
					.info(" [NSR_007_RecordConflictCreation][execute()] Exception Caught: InvalidServiceException"
							+ e.getMessageId());
		} catch (ConflictException e) {
			TestLog
					.info(" [NSR_007_RecordConflictCreation][execute()] Exception Caught: ConflictException"
							+ e.getMessageId());
		} catch (IllegalArgumentException e) {
			TestLog
					.info(" [NSR_007_RecordConflictCreation][execute()] Exception Caught: IllegalArgumentException"
							+ e.getMessage());
		} catch (Exception e) {
			TestLog
					.info(" [NSR_007_RecordConflictCreation][execute()] Exception Caught"
							+ e.getMessage());

		}
	}

	public void unInit() {
		TestLog.info(" Inside uninit NSR_007_RecordConflictCreation... ");

		try {
			recordHelper.deRegisterRCMListener(this);
			recordHelper.deRegisterRecordListener(this, this);
			recordHelper.deleteAllRecords();
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			if ((notificationRecieved == true)
					&& (isConflictReasonRecStarting == true)) {
				TestLog
						.info(" [NSR_007_RecordConflictCreation][unInit()] LTC notification recieved and with conflict reason record starting. Testcase PASS");
				resultStatus = true;
			} else {
				TestLog
						.info(" [NSR_007_RecordConflictCreation][unInit()] LTC notification not recieved or conflict reason is not record starting"
								+ "Testcase FAIL"
								+ "notificationRecieved"
								+ notificationRecieved
								+ "isConflictReasonRecStarting"
								+ isConflictReasonRecStarting);
				resultStatus = false;
			}

			if (resultStatus) {
				TestLog
						.info(" [NSR_007_RecordConflictCreation][unInit()] LTC notification recieved and with conflict reason record starting. Testcase PASS");
				setResult(PASS);
			} else {
				TestLog
						.info(" [NSR_007_RecordConflictCreation][unInit()] LTC notification not recieved and with conflict reason record starting. Testcase FAIL");

				setResult(FAIL);
			}

		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_007_RecordConflictCreation][unInit()] Exception Caught:InvalidParameterException "
							+ e.getMessageId());
			resultStatus = false;
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_007_RecordConflictCreation][unInit()] Exception Caught:BookingException "
							+ e.getMessageId());
			resultStatus = false;
		}
		recordHelper = null;
		serviceSelector = null;
		serList = null;
		return;
	}

	public boolean conflictNotification(int xtvConflictType,
			int conflictIdentifier, int conflictReason) {

		if (ignoreSupriousNotifications) {
			return true;
		}

		ignoreSupriousNotifications = true;

		try {

			notificationRecieved = true;
			if (xtvConflictType == ConflictType.TUNER_IMMEDIATE) {
				TestLog
						.info(" [NSR_007_RecordConflictCreation][conflictNotification] ConflictType.TUNER_IMMEDIATE notification Recieved");
				if (conflictReason == ConflictReason.RECORD_STARTING) {
					TestLog
							.info(" [NSR_007_RecordConflictCreation][conflictNotification] ConflictReason.RECORD_STARTING notification Recieved, PASS");
					isConflictReasonRecStarting = true;
					stall(nSRAjsSuite.WAIT_CLEAR_TIME);
				} else {
					TestLog
							.info(" [NSR_007_RecordConflictCreation][conflictNotification] not ConflictReason.RECORD_STARTING notification Recieved, reason "
									+ conflictReason);
				}
			} else {
				TestLog
						.info(" [NSR_007_RecordConflictCreation][conflictNotification] Not ConflictType.TUNER_IMMEDIATE notification Recieved,  type received is "
								+ xtvConflictType);
			}

			/* Release ConflictIdentifier */
			ResourceConflictManager.getInstance().releaseConflictIdentifier(
					conflictIdentifier);
		} catch (ConflictException e) {
			TestLog
					.info("[NSR_007_RecordConflictCreation][conflictNotification] ConflictException"
							+ e.getMessageId());
			resultStatus = false;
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
				.info(" [NSR_007_RecordConflictCreation][xtvEventNotification] Received notification type "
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
				.info(" [NSR_007_RecordConflictCreation][recordNotification] Received notification type "
						+ type);
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog
				.info("NSR_007_RecordConflictCreation : streamStateChanged() streamType is "
						+ streamType + " and newState is " + newState);

		if (streamType == StreamType.LIVE
				&& newState == StreamStateListener.STREAM_STARTED) {
			TestLog
					.info("NSR_007_RecordConflictCreation : streamStateChanged() inside STREAM_STARTED and LIVE ");

		}

	}

}
