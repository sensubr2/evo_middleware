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
 *  File Name               :   NSR_005c_LTCCreationResolveAndConfirm.java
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
import com.nds.epg.xtvsi.rcm.ConflictListener;
import com.nds.epg.xtvsi.rcm.ConflictReason;
import com.nds.epg.xtvsi.rcm.ConflictType;
import com.nds.epg.xtvsi.rcm.QueryType;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

/**
 * 
 * <strong>TestCase title : Create Live Tuner Conflict, Cancel conflict by
 * stopping any one on going record & Confirm Resolve </strong><br>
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
 * <li>Get the conflict event name and cancel the conflict</li>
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
 * 
 * </p>
 * 
 * 
 * */

public class NSR_005c_LTCCreationResolveAndConfirm extends TestCase implements
		RecordListener, XTVEventListener, ConflictListener {

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service1 = null;
	private Service service2 = null;
	private Service serviceLTC = null;
	int indexOfService = 0;
	boolean notificationRecieved = false;
	RecordHelper recordHelper = null;
	ServiceSelector serviceSelector = null;
	Event event1 = null;
	Event event2 = null;
	boolean ignoreSupriousNotifications = false;
	Stream stream = null;
	String firstServiceName = null;
	private Service service3;
	private Service service4;
	private Event event3;
	private Event event4;
	private boolean resultStatus;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.info(" Inside init NSR_005c_LTCCreationResolveAndConfirm... ");

		try {
			/* stream = StreamManager.getInstance().getStream(); *//* NMJ */
			recordHelper = new RecordHelper();
			recordHelper.registerRecordListener(this, this);
			recordHelper.registerRCMListener(this);
			recordHelper.deleteAllRecords();
			serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();

			service1 = (Service) serList.elementAt(0);
			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][init()] Service name = "
							+ service1.getServiceName());
			service2 = (Service) serList.elementAt(1);
			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][init()] Service name = "
							+ service2.getServiceName());

			service3 = (Service) serList.elementAt(2);
			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][init()] Service name = "
							+ service2.getServiceName());

			service4 = (Service) serList.elementAt(3);
			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][init()] Service name = "
							+ service2.getServiceName());

			serviceLTC = (Service) serList.elementAt(4);
			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][init()] serviceLTC name = "
							+ serviceLTC.getServiceName());

			/* Tune to a service1 */
			StreamManager.getInstance().tune(service1.getServiceLocator());
			stream = StreamManager.getInstance().getStream();
			/*
			 * This should be called after tuning to a channel... So moved here
			 */
			firstServiceName = stream.getService().getServiceName();
			stall(nSRAjsSuite.WAIT_FOR_TWO_MIN);

		} catch (InvalidLocatorException e) {
			TestLog.info("InvalidLocatorException");
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.info("StreamException while tuning in init() "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException init() ");
		} catch (InvalidServiceException e) {
			TestLog
					.info(" [BookRecordingTestCase6][init()] Exception Caught:InvalidServiceException ");
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [BookRecordingTestCase6][init()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.info(" [BookRecordingTestCase6][init()] Exception Caught:BookingException "
							+ e.getMessageId());
		}
		return true;
	}

	public void execute() {
		try {

			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterMaxEvent(3);
			DVBEventList eventList = (DVBEventList) service1
					.getServiceEventList(eventFilter);
			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][execute()] Size of Event List is = "
							+ eventList.size());

			event1 = recordHelper.getCurrentEvent(eventList);
			eventList = (DVBEventList) service2
					.getServiceEventList(eventFilter);
			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][execute()] Size of Event List2 is = "
							+ eventList.size());

			event2 = recordHelper.getCurrentEvent(eventList);
			eventList = (DVBEventList) service3
					.getServiceEventList(eventFilter);
			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][execute()] Size of Event List3 is = "
							+ eventList.size());

			event3 = recordHelper.getCurrentEvent(eventList);
			eventList = (DVBEventList) service4
					.getServiceEventList(eventFilter);
			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][execute()] Size of Event List4 is = "
							+ eventList.size());

			event4 = recordHelper.getCurrentEvent(eventList);

			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][execute()] Event name = "
							+ event1.getEventName());
			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][execute()] Event name2 = "
							+ event2.getEventName());
			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][execute()] Event name3 = "
							+ event3.getEventName());
			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][execute()] Event name4 = "
							+ event4.getEventName());

			/* Book for recording 4 current events */
			recordHelper.addXTVBooking(event1, BookingType.SCHEDULER_RECORD);
			recordHelper.addXTVBooking(event2, BookingType.SCHEDULER_RECORD);
			recordHelper.addXTVBooking(event3, BookingType.SCHEDULER_RECORD);
			recordHelper.addXTVBooking(event4, BookingType.SCHEDULER_RECORD);

			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][execute()] Tuning to Service = "
							+ serviceLTC.getServiceName());
			/* Changing service should cause LTC */

			StreamManager.getInstance().tune(serviceLTC.getServiceLocator());
			stall(nSRAjsSuite.WAIT_FOR_FOUR_MIN);

		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][execute()] Exception Caught:InvalidParameterException ");
			resultStatus = false;
		} catch (NoSuchElementException e) {
			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][execute()] Exception Caught:NoSuchElementException ");
			resultStatus = false;
		} catch (InvalidEventFilterException e) {
			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][execute()] Exception Caught:InvalidEventFilterException ");
			resultStatus = false;
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][execute()] Exception Caught: BookingException");
			resultStatus = false;

		} catch (StreamException e) {
			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][execute()] StreamException Caught:"
							+ e.getMessageId());

			if (e.getMessageId() == StreamException.TUNER_NOT_AVAILABLE) {
				TestLog
						.info(" [NSR_005c_LTCCreationResolveAndConfirm][execute()] StreamException : TUNER_NOT_AVAILABLE [Expected behavior]");
				stall(nSRAjsSuite.WAIT_FOR_FOUR_MIN);
			}

		} catch (Exception e) {
			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][execute()] Exception Caught:"
							+ e.getMessage());
			resultStatus = false;
		}
	}

	public void unInit() {
		TestLog
				.info(" Inside uninit NSR_005c_LTCCreationResolveAndConfirm... ");

		try {
			recordHelper.deRegisterRCMListener(this);
			recordHelper.deRegisterRecordListener(this, this);
			recordHelper.deleteAllRecords();
			if (!notificationRecieved) {
				TestLog
						.info(" [NSR_005c_LTCCreationResolveAndConfirm][recordNotification] No LTC notification Recieved");
				resultStatus = false;
			}

			if (resultStatus) {
				TestLog
						.info(" [NSR_005c_LTCCreationResolveAndConfirm][unInit] Test case PASS ");
				setResult(PASS);
			} else {
				TestLog
						.info(" [NSR_005c_LTCCreationResolveAndConfirm][unInit] Test case FAIL ");
				setResult(FAIL);
			}

		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][unInit()] Exception Caught:BookingException ");
		}
	}

	public boolean conflictNotification(int xtvConflictType,
			int conflictIdentifier, int conflictReason) {
		int conflictSession = 0;
		XTVEventLocator xtvEventLoc = null;
		Event eventAffected = null;
		XTVEventList conflictEventList = null;
		int i = 0;
		boolean resolved = false;

		if (ignoreSupriousNotifications) {
			return true;
		}

		ignoreSupriousNotifications = true;

		try {
			notificationRecieved = true;
			if (xtvConflictType == ConflictType.TUNER_IMMEDIATE) {
				TestLog
						.info(" [NSR_005c_LTCCreationResolveAndConfirm][conflictNotification] ConflictType.TUNER_IMMEDIATE notification Recieved");
				if (conflictReason == ConflictReason.LIVE_CHANNEL_CHANGE) {
					TestLog
							.info(" [NSR_005c_LTCCreationResolveAndConfirm][conflictNotification] ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved");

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
							.info(" [NSR_005c_LTCCreationResolveAndConfirm][conflictNotification()] Got conflcit xtv Event List size "
									+ conflictEventList.size());
					for (i = 0; i < conflictEventList.size(); i++) {
						xtvEventLoc = (XTVEventLocator) conflictEventList
								.getEventLocatorAt(i);
						TestLog
								.info(" [NSR_005c_LTCCreationResolveAndConfirm][conflictNotification()]  xtvEventLoc "
										+ xtvEventLoc);
						if (xtvEventLoc != null) {
							/* Check if Affecting Event */
							if (xtvEventLoc.getXTVEventId() != ResourceConflictManager.LIVE_LOCATOR_ID) {
								/* First Affecting Event, Use for resolving */
								eventAffected = (XTVEvent) XTVManager
										.getInstance().getXTVEvent(xtvEventLoc);
								TestLog
										.info(" [NSR_005c_LTCCreationResolveAndConfirm][conflictNotification()] Resolve by cancelling Event Name "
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
											.info(" [NSR_005c_LTCCreationResolveAndConfirm][conflictNotification()] Committed and Resolved Success");
									resolved = true;
									StreamManager.getInstance().tune(
											serviceLTC.getServiceLocator());
									TestLog.info(" Tuned to LTC seervice  ");
									stall(nSRAjsSuite.WAIT_FOR_ONE_MIN);
								} else {
									TestLog
											.info(" [NSR_005c_LTCCreationResolveAndConfirm][conflictNotification()] Committed Resolved Failed");
								}
								break;
							} else {
								TestLog
										.info(" [NSR_005c_LTCCreationResolveAndConfirm][conflictNotification()] It is live locator id ");
							}

						}
					}

					if (resolved) {
						TestLog
								.info(" [NSR_005c_LTCCreationResolveAndConfirm][conflictNotification] Service Tunedsuccessful, now check xtvlist for event recording stopped");
						if (checkIfEventIsStoppedRecording(eventAffected)) {
							TestLog
									.info(" [NSR_005c_LTCCreationResolveAndConfirm][conflictNotification] Recording is stopped, PASS");
							resultStatus = true;
						} else {
							TestLog
									.info(" [NSR_005c_LTCCreationResolveAndConfirm][conflictNotification] Recording not stopped, FAIL");
							resultStatus = false;
						}

					} else {
						TestLog
								.info(" [NSR_005c_LTCCreationResolveAndConfirm][conflictNotification()] Resolve failed, cannot continue");
						resultStatus = false;
					}

				} else {
					if (conflictReason == ConflictReason.RECORD_STARTING
							&& recordHelper.isBoundaryCondition()) {
						TestLog
								.info("[NSR_005c_LTCCreationResolveAndConfirm] [conflictNotification]"
										+ " Test case is executed in boundry condition Hence change in conflict reason");
						resultStatus = true;
					} else {
						TestLog
								.info(" [NSR_005c_LTCCreationResolveAndConfirm][conflictNotification] not ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, reason "
										+ conflictReason);
						resultStatus = false;
					}
				}
			} else {
				TestLog
						.info(" [NSR_005c_LTCCreationResolveAndConfirm][conflictNotification] Not ConflictType.TUNER_IMMEDIATE notification Recieved,  type received is "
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
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][conflictNotification()] Exception Caught:InvalidLocatorException ");
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][conflictNotification()] Exception Caught:InvalidServiceException ");
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][conflictNotification()] Exception Caught:InvalidParameterException ");
		} catch (StreamException e) {
			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][conflictNotification()] Exception Caught:StreamException "
							+ e.getMessageId());
		} catch (IllegalArgumentException e) {
			TestLog
					.info("NSR_005c_LTCCreationResolveAndConfirm Err: IllegalArgumentException"
							+ e.getMessage());
		} catch (Exception e) {
			TestLog.info("NSR_005c_LTCCreationResolveAndConfirm Err:Exception"
					+ e.getMessage());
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
				.info(" [NSR_005c_LTCCreationResolveAndConfirm][xtvEventNotification] Received notification type "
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
				.info(" [NSR_005c_LTCCreationResolveAndConfirm][recordNotification] Received notification type "
						+ type);
	}

	/* Check if the 4 recordings happenning are not cancelled */
	public boolean checkIfEventIsStoppedRecording(Event cancelledEvent) {
		XTVEvent xtvEvent = null;
		XTVEventList xtvEventList = null;
		boolean foundEvent1 = false, foundEvent2 = false, foundEvent4 = false, foundEvent3 = false;

		try {

			/* get all xtv event list to check if event are recording */
			xtvEventList = recordHelper
					.getXTVEventListForType(XTVFilterType.RECORD);

			TestLog
					.info(" [NSR_005c_LTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Got xtv Event List size "
							+ xtvEventList.size());

			for (int i = 0; i < xtvEventList.size(); i++) {
				xtvEvent = (XTVEvent) xtvEventList.elementAt(i);
				TestLog
						.info(" [NSR_005c_LTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Event name "
								+ i + " is : " + xtvEvent.getEventName());
				if (0 == cancelledEvent.getEventName().compareTo(
						xtvEvent.getEventName())) {
					TestLog
							.info(" [NSR_005c_LTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Found cancelled event in list, check if recording stopped ");
					if ((RecordStatus.RECORDING != xtvEvent
							.getEventRecordStatus())
							&& (RecordStatus.SCHEDULED_TO_RECORD != xtvEvent
									.getEventRecordStatus())) {
						TestLog
								.info(" [NSR_005c_LTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Event is not recording ");
						foundEvent1 = true;
					} else {
						TestLog
								.info(" [NSR_005c_LTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Event recording status "
										+ xtvEvent.getEventRecordStatus());
						foundEvent1 = false;
					}
				} else if (0 == event2.getEventName().compareTo(
						xtvEvent.getEventName())) {
					TestLog
							.info(" [NSR_005c_LTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Found Event2 in list, check if recording ");
					if ((RecordStatus.RECORDING == xtvEvent
							.getEventRecordStatus())
							|| (RecordStatus.SCHEDULED_TO_RECORD == xtvEvent
									.getEventRecordStatus())) {
						TestLog
								.info(" [NSR_005c_LTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Event is recording ");
						foundEvent2 = true;
					} else {
						TestLog
								.info(" [NSR_005c_LTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Event Not recording status "
										+ xtvEvent.getEventRecordStatus());
						foundEvent2 = false;
					}
				} else if (0 == event1.getEventName().compareTo(
						xtvEvent.getEventName())) {
					TestLog
							.info(" [NSR_005c_LTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Found Event1 in list, check if recording ");
					if ((RecordStatus.RECORDING == xtvEvent
							.getEventRecordStatus())
							|| (RecordStatus.SCHEDULED_TO_RECORD == xtvEvent
									.getEventRecordStatus())
							|| (RecordStatus.PARTIAL_RECORDING == xtvEvent
									.getEventRecordStatus())) {
						TestLog
								.info(" [NSR_005c_LTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Event is recording ");
						foundEvent2 = true;
					} else {
						TestLog
								.info(" [NSR_005c_LTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Event Not recording status "
										+ xtvEvent.getEventRecordStatus());
						foundEvent2 = false;
					}
				} else if (0 == event3.getEventName().compareTo(
						xtvEvent.getEventName())) {
					TestLog
							.info(" [NSR_005c_LTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Found Event1 in list, check if recording ");
					if ((RecordStatus.RECORDING == xtvEvent
							.getEventRecordStatus())
							|| (RecordStatus.SCHEDULED_TO_RECORD == xtvEvent
									.getEventRecordStatus())
							|| (RecordStatus.PARTIAL_RECORDING == xtvEvent
									.getEventRecordStatus())) {
						TestLog
								.info(" [NSR_005c_LTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Event is recording ");
						foundEvent3 = true;
					} else {
						TestLog
								.info(" [NSR_005c_LTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Event Not recording status "
										+ xtvEvent.getEventRecordStatus());
						foundEvent3 = false;
					}
				} else if (0 == event4.getEventName().compareTo(
						xtvEvent.getEventName())) {
					TestLog
							.info(" [NSR_005c_LTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Found Event1 in list, check if recording ");
					if ((RecordStatus.RECORDING == xtvEvent
							.getEventRecordStatus())
							|| (RecordStatus.SCHEDULED_TO_RECORD == xtvEvent
									.getEventRecordStatus())
							|| (RecordStatus.PARTIAL_RECORDING == xtvEvent
									.getEventRecordStatus())) {
						TestLog
								.info(" [NSR_005c_LTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Event is recording ");
						foundEvent4 = true;
					} else {
						TestLog
								.info(" [NSR_005c_LTCCreationResolveAndConfirm][checkIfEventsAreRecording()] Event Not recording status "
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
		TestLog.info("foundEvent1" + foundEvent1 + "foundEvent2" + foundEvent2
				+ "foundEvent3" + foundEvent3 + "foundEvent4" + foundEvent4);
		if (foundEvent1 && foundEvent2 && foundEvent3 && foundEvent4) {
			return true;
		} else {
			return false;
		}
	}
}
