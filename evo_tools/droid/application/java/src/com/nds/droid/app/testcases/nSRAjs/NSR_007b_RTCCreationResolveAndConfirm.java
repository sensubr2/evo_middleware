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
 *  File Name               :   NSR_007b_RTCCreationResolveAndConfirm.java
 *  Author                  :   Sunil H
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.nSRAjs;

import java.util.NoSuchElementException;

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
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordStatus;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ConflictInfo;
import com.nds.epg.xtvsi.rcm.ConflictListener;
import com.nds.epg.xtvsi.rcm.ConflictListenerEx;
import com.nds.epg.xtvsi.rcm.ConflictReason;
import com.nds.epg.xtvsi.rcm.ConflictType;
import com.nds.epg.xtvsi.rcm.QueryType;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

/**
 * 
 * <strong>TestCase title: Recording Time Conflict, Resolve & Confirm Resolve
 * </strong><br>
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

public class NSR_007b_RTCCreationResolveAndConfirm extends TestCase implements
		RecordListener, XTVEventListener, ConflictListener, ConflictListenerEx {

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service1 = null;
	private Service service2 = null;
	private Service service3 = null;
	private Service service4 = null;
	private Service service5 = null;
	int indexOfService = 0;
	boolean notificationRecieved = false;
	RecordHelper recordHelper = null;
	ServiceSelector serviceSelector = null;
	Event event1 = null;
	Event event2 = null;
	boolean ignoreSupriousNotifications = false;
	Stream stream = null;
	String firstServiceName = null;
	boolean resolved = false;
	Event eventAffected = null;
	boolean foundEvent1 = false, foundEvent2 = false;
	private Event event3;
	private Event event4;
	private boolean foundEvent4;
	private boolean foundEvent3;
	private boolean resultStatus;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.info(" Inside init NSR_007b_RTCCreationResolveAndConfirm... ");
		TuneToService();
		return true;
	}

	public void execute() {
		TestLog
				.info(" [NSR_007b_RTCCreationResolveAndConfirm][execute()] called ");
		BookForRecording();
		if (notificationRecieved && (foundEvent1 == false)
				&& (foundEvent2 == false)) {
			stall(10000); // Wait for the recording to stop
		}
	}

	public void unInit() {
		TestLog
				.info(" Inside uninit NSR_007b_RTCCreationResolveAndConfirm... ");

		try {
			if (!notificationRecieved) {
				TestLog
						.info(" NSR_007b_RTCCreationResolveAndConfirm No RTC notification Recieved");
				resultStatus = false;
			}
			ResourceConflictManager.getInstance()
					.registerConflictEventListenerEx(
							CONFLICT_NOTIFICATION_TYPE_RESOLVED, this);
			recordHelper.deRegisterRCMListener(this);
			recordHelper.deRegisterRecordListener(this, this);
			recordHelper.deleteAllRecords();

			if (resultStatus) {
				TestLog.info("NSR_007b_RTCCreationResolveAndConfirm PASS ");
				setResult(PASS);
			} else {
				TestLog.info(" NSR_007b_RTCCreationResolveAndConfirm FAIL");
				setResult(FAIL);
			}

		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][unInit()] Exception Caught:BookingException ");
		}
	}

	private void TuneToService() {

		try {
			recordHelper = new RecordHelper();
			recordHelper.registerRecordListener(this, this);
			recordHelper.registerRCMListener(this);
			recordHelper.deleteAllRecords();
			serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();

			service1 = (Service) serList.elementAt(0);
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][TuneToService()] Service name = "
							+ service1.getServiceName());

			service2 = (Service) serList.elementAt(1);
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][TuneToService()] Service name = "
							+ service2.getServiceName());

			service3 = (Service) serList.elementAt(2);
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][TuneToService()] service3 name = "
							+ service3.getServiceName());
			service4 = (Service) serList.elementAt(3);
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][TuneToService()] service4 name = "
							+ service4.getServiceName());

			service5 = (Service) serList.elementAt(4);
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][TuneToService()] service5 name = "
							+ service5.getServiceName());

			/* Tune to a service1 */
			StreamManager.getInstance()
					.tune(service1.getServiceLocator(), true);
			TestLog.info("Tune to service " + service1.getServiceName());

			stream = StreamManager.getInstance().getStream();
			firstServiceName = stream.getService().getServiceName();
			TestLog.info("Tune firstServiceName " + firstServiceName);
			stall(nSRAjsSuite.WAIT_FOR_TWO_MIN);

		} catch (InvalidLocatorException e) {
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][TuneToService()] InvalidLocatorException");
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][TuneToService()] StreamException "
							+ e.getMessageId());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog
					.info("  [NSR_007b_RTCCreationResolveAndConfirm][TuneToService()] IllegalArgumentException");
		} catch (InvalidServiceException e) {
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][TuneToService()] Exception Caught:InvalidServiceException ");
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][TuneToService()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][TuneToService()] Exception Caught:BookingException ");
		}
	}

	private void BookForRecording() {
		int waittime = 0, i = 0;
		try {
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterMaxEvent(3);
			DVBEventList eventList = (DVBEventList) service2
					.getServiceEventList(eventFilter);
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][init()] Size of Event List is = "
							+ eventList.size());
			event1 = recordHelper.getCurrentEvent(eventList);

			eventList = (DVBEventList) service3
					.getServiceEventList(eventFilter);
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][init()] Size of Event List2 is = "
							+ eventList.size());
			event2 = recordHelper.getCurrentEvent(eventList);

			eventList = (DVBEventList) service4
					.getServiceEventList(eventFilter);
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][init()] Size of Event List2 is = "
							+ eventList.size());
			event3 = recordHelper.getCurrentEvent(eventList);

			eventList = (DVBEventList) service5
					.getServiceEventList(eventFilter);
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][init()] Size of Event List2 is = "
							+ eventList.size());
			event4 = recordHelper.getCurrentEvent(eventList);

			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][init()] Event name1 = "
							+ event1.getEventName());
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][init()] Event name2 = "
							+ event2.getEventName());
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][init()] Event name3 = "
							+ event3.getEventName());
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][init()] Event name4 = "
							+ event4.getEventName());

			/* Book for recording 4 current events to cause RTC */
			recordHelper.addXTVBooking(event1, BookingType.SCHEDULER_RECORD);
			recordHelper.addXTVBooking(event2, BookingType.SCHEDULER_RECORD);
			recordHelper.addXTVBooking(event3, BookingType.SCHEDULER_RECORD);
			recordHelper.addXTVBooking(event4, BookingType.SCHEDULER_RECORD);

			/* Max wait time for notification 10 seconds */
			stall(nSRAjsSuite.WAIT_FOR_ONE_MIN);

		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][init()] Exception Caught:InvalidParameterException ");
			resultStatus = false;
		} catch (NoSuchElementException e) {
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][init()] Exception Caught:NoSuchElementException ");
			resultStatus = false;
		} catch (InvalidEventFilterException e) {
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][init()] Exception Caught:InvalidEventFilterException ");
			resultStatus = false;
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][init()] Exception Caught: BookingException"
							+ e.getMessageId());
			resultStatus = false;
		} catch (Exception e) {
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][init()] Exception Caught:"
							+ e.getMessage());
			resultStatus = false;
		}
	}

	public boolean conflictNotification(int xtvConflictType,
			int conflictIdentifier, int conflictReason) {
		int conflictSession = 0;
		XTVEventLocator xtvEventLoc = null;
		XTVEventList conflictEventList = null;
		int i = 0;
		boolean foundFirst = false, foundEvent = false;

		if (ignoreSupriousNotifications) {
			return true;
		}

		ignoreSupriousNotifications = true;

		try {
			notificationRecieved = true;
			if (xtvConflictType == ConflictType.TUNER_IMMEDIATE) {
				TestLog
						.info(" [NSR_007b_RTCCreationResolveAndConfirm][conflictNotification] ConflictType.TUNER_IMMEDIATE notification Recieved");
				if (conflictReason == ConflictReason.RECORD_STARTING) {
					TestLog
							.info(" [NSR_007b_RTCCreationResolveAndConfirm][conflictNotification] ConflictReason.RECORD_STARTING notification Recieved");

					/* Resolution */
					/* Cancel the first event and check resolution */
					conflictSession = ResourceConflictManager.getInstance()
							.openConflictSession(conflictIdentifier);

					/* Get the conflicting event list */
					conflictEventList = (XTVEventList) ResourceConflictManager
							.getInstance().getConflictEventList(
									conflictIdentifier, conflictSession,
									QueryType.MONITORING_AFFECTING_SET);
					TestLog
							.info(" [NSR_007b_RTCCreationResolveAndConfirm][conflictNotification()] Got conflcit xtv Event List size "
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
										.info(" [NSR_007b_RTCCreationResolveAndConfirm][conflictNotification()] Resolve by cancelling Event Name "
												+ eventAffected.getEventName());

								ResourceConflictManager.getInstance()
										.cancelEventInResolution(
												conflictIdentifier,
												conflictSession,
												(EventLocator) xtvEventLoc);
								TestLog
										.info(" [NSR_007b_RTCCreationResolveAndConfirm][conflictNotification()] Checking resolve, Success, Now commit");
								if (ResourceConflictManager.getInstance()
										.commitResolution(conflictIdentifier,
												conflictSession, true)) {
									TestLog
											.info(" [NSR_007b_RTCCreationResolveAndConfirm][conflictNotification()] Committed and Resolved Success");
									resolved = true;
								} else {
									TestLog
											.info(" [NSR_007b_RTCCreationResolveAndConfirm][conflictNotification()] Committed Resolved Failed");
								}
								break;
							}
						}
					}
				} else {
					TestLog
							.info(" [NSR_007b_RTCCreationResolveAndConfirm][conflictNotification]ConflictReason.RECORD_STARTING notification not Recieved, reason "
									+ conflictReason);
					resultStatus = false;
				}
			} else {
				TestLog
						.info(" [NSR_007b_RTCCreationResolveAndConfirm][conflictNotification]ConflictType.TUNER_IMMEDIATE notification not Recieved,  type received is "
								+ xtvConflictType);
				resultStatus = false;
			}

			ResourceConflictManager.getInstance().releaseConflictIdentifier(
					conflictIdentifier);
		} catch (ConflictException e) {
			TestLog.info("ConflictException");
			resultStatus = false;
		} catch (InvalidLocatorException e) {
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][conflictNotification()] Exception Caught:InvalidLocatorException ");
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][conflictNotification()] Exception Caught:InvalidServiceException ");
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][conflictNotification()] Exception Caught:InvalidParameterException ");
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
				.info(" [NSR_007b_RTCCreationResolveAndConfirm][xtvEventNotification] Received notification type "
						+ type);

		/* Need not consider this callback in this testcase scenario */
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		TestLog
				.info(" [NSR_007b_RTCCreationResolveAndConfirm][recordNotification()] Received notification type "
						+ type);
		try {
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][recordNotification()] called ");
			if (resolved) {
				if (0 == service1.getServiceName().compareTo(firstServiceName)) {
					TestLog
							.info(" [NSR_007b_RTCCreationResolveAndConfirm][recordNotification()] Service did not Tune successful, now check xtvlist for event recording stopped");
					if (checkIfEventIsStoppedRecording(eventAffected)) {
						TestLog
								.info(" [NSR_007b_RTCCreationResolveAndConfirm][recordNotification()] Recording is stopped, PASS");
						resultStatus = true;
					} else {
						TestLog
								.info(" [NSR_007b_RTCCreationResolveAndConfirm][recordNotification()] Recording not stopped, FAIL");
						resultStatus = false;
					}
				} else {
					TestLog
							.info(" [NSR_007b_RTCCreationResolveAndConfirm][recordNotification()]FAILED RTC cancelled, but tune has happened to service "
									+ firstServiceName);
					resultStatus = false;
				}
			} else {
				TestLog
						.info(" [NSR_007b_RTCCreationResolveAndConfirm][recordNotification()] Resolve failed, cannot continue");
				resultStatus = false;
			}
		} catch (InvalidServiceException e) {
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][recordNotification()] Exception Caught:InvalidServiceException ");
		} catch (Exception e) {
			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][recordNotification()] Exception Caught ");
		}
	}

	/* Check if the 4 recordings happenning are not cancelled */
	public boolean checkIfEventIsStoppedRecording(Event cancelledEvent) {
		XTVEvent xtvEvent = null;
		XTVEventList xtvEventList = null;

		try {

			/* get all xtv event list to check if event are recording */
			xtvEventList = recordHelper
					.getXTVEventListForType(XTVFilterType.RECORD);

			TestLog
					.info(" [NSR_007b_RTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Got xtv Event List size "
							+ xtvEventList.size());

			for (int i = 0; i < xtvEventList.size(); i++) {
				xtvEvent = (XTVEvent) xtvEventList.elementAt(i);
				TestLog.info("NSR_007b_RTCCreationResolveAndConfirm xtvEvent "
						+ xtvEvent.getName());
				if (0 == cancelledEvent.getEventName().compareTo(
						xtvEvent.getName())) {
					TestLog
							.info(" [NSR_007b_RTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Found cancelled event in list, check if recording stopped ");
					if ((RecordStatus.RECORDING != xtvEvent
							.getEventRecordStatus())
							&& (RecordStatus.SCHEDULED_TO_RECORD != xtvEvent
									.getEventRecordStatus())
							&& (RecordStatus.PARTIAL_RECORDING != xtvEvent
									.getEventRecordStatus())) {

						TestLog
								.info(" [NSR_007b_RTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Event is not recording "
										+ cancelledEvent.getEventName());
						foundEvent1 = true;
					} else {
						TestLog
								.info(" [NSR_007b_RTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Event recording status "
										+ xtvEvent.getEventRecordStatus());
						foundEvent1 = false;
					}
				} else if (0 == event2.getEventName().compareTo(
						xtvEvent.getName())) {
					TestLog
							.info(" [NSR_007b_RTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Found Event2 in list, check if recording ");
					if ((RecordStatus.RECORDING == xtvEvent
							.getEventRecordStatus())
							|| (RecordStatus.SCHEDULED_TO_RECORD == xtvEvent
									.getEventRecordStatus())
							|| (RecordStatus.PARTIAL_RECORDING == xtvEvent
									.getEventRecordStatus())) {
						TestLog
								.info(" [NSR_007b_RTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Event is recording ");
						foundEvent2 = true;
					} else {
						TestLog
								.info(" [NSR_007b_RTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Event Not recording status "
										+ xtvEvent.getEventRecordStatus());
						foundEvent2 = false;
					}
				} else if (0 == event3.getEventName().compareTo(
						xtvEvent.getName())) {
					TestLog
							.info(" [NSR_007b_RTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Found Event2 in list, check if recording ");
					if ((RecordStatus.RECORDING == xtvEvent
							.getEventRecordStatus())
							|| (RecordStatus.SCHEDULED_TO_RECORD == xtvEvent
									.getEventRecordStatus())
							|| (RecordStatus.PARTIAL_RECORDING == xtvEvent
									.getEventRecordStatus())) {
						TestLog
								.info(" [NSR_007b_RTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Event is recording ");
						foundEvent3 = true;
					} else {
						TestLog
								.info(" [NSR_007b_RTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Event Not recording status "
										+ xtvEvent.getEventRecordStatus());
						foundEvent3 = false;
					}
				} else if (0 == event4.getEventName().compareTo(
						xtvEvent.getName())) {
					TestLog
							.info(" [NSR_007b_RTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Found Event2 in list, check if recording ");
					if ((RecordStatus.RECORDING == xtvEvent
							.getEventRecordStatus())
							|| (RecordStatus.SCHEDULED_TO_RECORD == xtvEvent
									.getEventRecordStatus())
							|| (RecordStatus.PARTIAL_RECORDING == xtvEvent
									.getEventRecordStatus())) {
						TestLog
								.info(" [NSR_007b_RTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Event is recording ");
						foundEvent4 = true;
					} else {
						TestLog
								.info(" [NSR_007b_RTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Event Not recording status "
										+ xtvEvent.getEventRecordStatus());
						foundEvent4 = false;
					}
				}
			}
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException");
			return false;
		} catch (BookingException e) {
			TestLog.info("BookingException");
			return false;
		}

		if (foundEvent1 && foundEvent2 && foundEvent3 && foundEvent4) {
			return true;
		} else {
			return false;
		}
	}

	/* Testing Conflictresolved notification */
	public void conflictNotificationEx(ConflictInfo conflictInfo) {
		TestLog.info("Reason " + conflictInfo.getConflictReason() + "Type"
				+ conflictInfo.getConflictType() + "Notification Type"
				+ conflictInfo.getNotificationType());
	}
}
