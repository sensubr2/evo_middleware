/* ***************************************************************************
 *  Created on Feb 9, 2009
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  conflict management
 *  File Name           :  ConflictManagementTestCase5.java
 *  Author              :  prithvir
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ConflictManagment_DVRLite;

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
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ConflictListener;
import com.nds.epg.xtvsi.rcm.ConflictReason;
import com.nds.epg.xtvsi.rcm.ConflictType;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

/* TestCase Description - Live Tuner Conflict, Cancel Resolve & Confirm Resolve */

/* This testcase would cancel resolve of LTC and check if tune channel did not happen 
 and both the recordings are continuing */

public class ConflictManagementTestCase5 extends TestCase implements
		RecordListener, XTVEventListener, ConflictListener {

	ServiceList serList = null;
	private Service service1 = null;
	private Service service2 = null;
	private Service serviceLTC = null;
	int indexOfService = 0;
	int indexOfService1 = 0;
	int indexOfService2 = 0;
	int indexOfService3 = 0;
	boolean notificationRecieved = false;
	boolean isConflictResolvedWithoutServChange = false;
	boolean isConflictReasonRecStarting = false;
	RecordHelper recordHelper = null;
	ServiceSelector serviceSelector = null;
	Event event1 = null;
	Event event2 = null;
	boolean ignoreSupriousNotifications = false;
	Stream stream = null;
	String firstServiceName = null;
	private boolean isDVRLite;
	boolean isFirstEventEndTimeLessthan20Seconds = false;
	boolean isSecondEventEndTimeLessthan20Seconds = false;
	int loopCount = 0;
	public boolean init(String id, TestCaseParam param) {

		TestLog.debug(" Inside init ConflictManagementTestCase5... ");
		isDVRLite = true;
		TestLog.info(" Settting for DVRLite profile  : isDVRLite " + isDVRLite);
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
						TestLog.debug(" [ConflictManagementTestCase5][init()] "
								+ "Service1 name = "
								+ service1.getServiceName()
								+ "indexOfService1 = " + indexOfService1);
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
							TestLog.debug(" [ConflictManagementTestCase5][init()] "
									+ "Service2 name = "
									+ service2.getServiceName()
									+ "indexOfService2 = " + indexOfService2);
							indexOfService++;
							break;
						} else {
							indexOfService++;
						}
					}
				
				/* Get the third service */
				while (indexOfService < serList.size()) {
					serviceLTC = (Service) serList.elementAt(indexOfService);
					if (serviceLTC != null) {
						/* copy the index of service3 */
						indexOfService3 = indexOfService;
						TestLog.debug(" [ConflictManagementTestCase5][init()] "
								+ "Service LTC name = "
								+ serviceLTC.getServiceName()
								+ "indexOfService3 = " + indexOfService3);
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
			TestLog.debug("[init()] InvalidLocatorException" + e.getMessageId());
		} catch (StreamException e) {
			TestLog.debug("[init()] StreamException" + e.getMessageId());
		} catch (IllegalArgumentException e) {
			TestLog.debug("[init()] IllegalArgumentException" + e.getMessage());
		} catch (ServiceNotFoundException e) {
			TestLog.debug("[init()] ServiceNotFoundException "
					+ e.getMessageId());
		} catch (InvalidServiceException e) {
			TestLog.debug("[init()] InvalidServiceException "
					+ e.getMessageId());
		} catch (InvalidParameterException e) {
			TestLog.debug("[init()] InvalidParameterException "
					+ e.getMessageId());
		} catch (BookingException e) {
			TestLog.debug("[init()] BookingException " + e.getMessageId());
		}
		return true;
	}

	public void execute() {
		try {

			TestLog.debug(" [ConflictManagementTestCase5][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter
					.setEventFilterMaxEvent(EventListHelper.EVENT_FILTER_MAX_EVENT_SIZE);
			
			do {

				if (loopCount >= 1) {
					TestLog.debug(" [ConflictManagementTestCase1][execute()] Conflicted events having timing issue." + "booking event1 and event2 again for recording");
				}

				DVBEventList eventList = (DVBEventList) service1.getServiceEventList(eventFilter);
				if ((eventList != null) && (eventList.size() > 0)) {
					TestLog.debug(" [ConflictManagementTestCase1][execute()] Size of Event List is = " + eventList.size());
					event1 = recordHelper.getCurrentEvent(eventList);
					/*
					 * used for conflict validation whether both the event1 and
					 * event2 fall in less than/more than 20 second category
					 */
					isFirstEventEndTimeLessthan20Seconds = RecordHelper.isEventEndTimeLessThan20Seconds;

				} else {
					TestLog.debug(" [ConflictManagementTestCase1][execute()] Size of Event List for service1 is not greater than zero. Testcase Fail" + " eventList.size()= " + eventList.size());
					setResult(FAIL);
				}
				if (!isDVRLite) {
					eventList = (DVBEventList) service2.getServiceEventList(eventFilter);
					if ((eventList != null) && (eventList.size() > 0)) {
						TestLog.debug(" [ConflictManagementTestCase1][execute()] Size of Event List2 is = " + eventList.size());
						event2 = recordHelper.getCurrentEvent(eventList);
						/*
						 * used for conflict validation whether both the event1
						 * and event2 fall in less than/more than 20 second
						 * category
						 */
						isSecondEventEndTimeLessthan20Seconds = RecordHelper.isEventEndTimeLessThan20Seconds;
					} else {
						TestLog.debug(" [ConflictManagementTestCase1][execute()] Size of Event List for service2 is not greater than zero. Testcase Fail" + " eventList.size()= " + eventList.size());
						setResult(FAIL);
					}
				}
				loopCount++;
			} while (((isFirstEventEndTimeLessthan20Seconds == true) && (isSecondEventEndTimeLessthan20Seconds == false))
					|| ((isFirstEventEndTimeLessthan20Seconds == false) && (isSecondEventEndTimeLessthan20Seconds == true)) && (loopCount <= 1));/*

			/* Book for recording 2 current events */
			recordHelper.addXTVBooking(event1, BookingType.SCHEDULER_RECORD);
			if (!isDVRLite)
				recordHelper
						.addXTVBooking(event2, BookingType.SCHEDULER_RECORD);
			stall(EventListHelper.WAIT_FOR_RECORDINGS);

			TestLog.debug(" [ConflictManagementTestCase5][execute()] Tuning to Service = "
					+ serviceLTC.getServiceName());

			/* Changing service should cause LTC */
			serviceSelector.tuneToChannelByIndex(indexOfService3);

		} catch (InvalidParameterException e) {
			TestLog.debug(" [ConflictManagementTestCase5][execute()] Exception Caught:InvalidParameterException "
					+ e.getMessageId());
		} catch (NoSuchElementException e) {
			TestLog.debug(" [ConflictManagementTestCase5][execute()] Exception Caught:NoSuchElementException "
					+ e.getMessage());
		} catch (InvalidEventFilterException e) {
			TestLog.debug(" [ConflictManagementTestCase5][execute()] Exception Caught:InvalidEventFilterException "
					+ e.getMessageId());
		} catch (BookingException e) {
			TestLog.debug(" [ConflictManagementTestCase5][execute()] Exception Caught: BookingException"
					+ e.getMessageId());
		} catch (InvalidServiceException e) {
			TestLog.debug(" [ConflictManagementTestCase5][execute()] Exception Caught: InvalidServiceException"
					+ e.getMessageId());
		} catch (ConflictException e) {
			TestLog.debug(" [ConflictManagementTestCase5][execute()] Exception Caught: ConflictException"
					+ e.getMessageId());
		} catch (IllegalArgumentException e) {
			TestLog.debug(" [ConflictManagementTestCase5][execute()] Exception Caught: IllegalArgumentException"
					+ e.getMessage());
		} catch (ServiceNotFoundException e) {
			TestLog.debug(" [ConflictManagementTestCase5][execute()] Exception Caught: ServiceNotFoundException"
					+ e.getMessageId());
		} catch (InvalidLocatorException e) {
			TestLog.debug(" [ConflictManagementTestCase5][execute()] Exception Caught: InvalidLocatorException"
					+ e.getMessageId());
		} catch (StreamException e) {
			TestLog.debug(" [ConflictManagementTestCase5][execute()] Exception Caught: StreamException"
					+ e.getMessageId());
		} catch (Exception e) {
			TestLog.debug(" [ConflictManagementTestCase5][execute()] Exception Caught"
					+ e.getMessage());
			if (e.getMessage() == "Tuner is not available") {
				/* wait for notification */
				stall(EventListHelper.WAIT_FOR_TASKS_TO_COMPLETE);
			}
		}
	}

	public void unInit() {
		TestLog.debug(" Inside uninit ConflictManagementTestCase5... ");

		try {
			if ((notificationRecieved == true)
					&& ((isConflictResolvedWithoutServChange == true) || (isConflictReasonRecStarting == true))) {
				TestLog.debug(" [ConflictManagementTestCase5][unInit()] LTC notification recieved and conflict is resolved without service change. Testcase PASS");
				setResult(PASS);
			} else {
				TestLog.debug(" [ConflictManagementTestCase5][unInit()] LTC notification not recieved or conflict resolved with service change"
						+ "Testcase FAIL"
						+ "notificationRecieved"
						+ notificationRecieved
						+ "isConflictResolvedWithoutServChange"
						+ isConflictResolvedWithoutServChange
						+ "isConflictReasonRecStarting"
						+ isConflictReasonRecStarting);
				setResult(FAIL);
			}
			recordHelper.deRegisterRCMListener(this);
			recordHelper.deRegisterRecordListener(this, this);
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog.debug(" [ConflictManagementTestCase5][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog.debug(" [ConflictManagementTestCase5][unInit()] Exception Caught:BookingException ");
		}
		recordHelper = null;
		serviceSelector = null;
		serList = null;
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
				TestLog.debug(" [ConflictManagementTestCase5][conflictNotification] ConflictType.TUNER_IMMEDIATE notification Recieved");
				if (conflictReason == ConflictReason.LIVE_CHANNEL_CHANGE) {
					TestLog.debug(" [ConflictManagementTestCase5][conflictNotification] ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved");

					/* Cancel Resolution */
					ResourceConflictManager.getInstance()
							.releaseConflictIdentifier(conflictIdentifier);
					stream = StreamManager.getInstance().getStream();
					if (stream != null) {
						if (0 == service1.getServiceName().compareTo(
								stream.getService().getServiceName())) {
							TestLog.debug(" [ConflictManagementTestCase5][conflictNotification] Service Not tuned, LTC cancel successful, now check xtvlist for recordings");
							if (checkIfEventsAreRecording()) {
								TestLog.debug(" [ConflictManagementTestCase5][conflictNotification] Recordings are not disturbed, PASS");
								isConflictResolvedWithoutServChange = true;
								stall(0);
							} else {
								TestLog.debug(" [ConflictManagementTestCase5][conflictNotification] Recordings are disturbed, FAIL");
							}
						} else {
							TestLog.debug(" [ConflictManagementTestCase5][conflictNotification]FAILED LTC cancelled, but tune has happened to service "
									+ stream.getService().getServiceName());
						}
					} else {
						TestLog.debug(" [ConflictManagementTestCase5][conflictNotification] stream is null ");
					}
				} else {
					if (conflictReason == ConflictReason.RECORD_STARTING
							&& recordHelper.isBoundaryCondition()) {
						TestLog.debug("[ConflictManagementTestCase5] [conflictNotification]"
								+ " Test case is executed in boundry condition Hence change in conflict reason");
						isConflictReasonRecStarting = true;
					} else {
						{
							TestLog.debug(" [ConflictManagementTestCase5][conflictNotification] not ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, reason "
									+ conflictReason);
						}
					}
				}
			} else {
				TestLog.debug(" [ConflictManagementTestCase5][conflictNotification] Not ConflictType.TUNER_IMMEDIATE notification Recieved,  type received is "
						+ xtvConflictType);
			}

		} catch (ConflictException e) {
			TestLog.debug("[conflictNotification()] ConflictException"
					+ e.getMessageId());
		} catch (InvalidServiceException e) {
			TestLog.debug("[conflictNotification()] InvalidServiceException"
					+ e.getMessageId());
		} catch (StreamException e) {
			TestLog.debug("[conflictNotification()] StreamException"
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

		TestLog.debug(" [ConflictManagementTestCase5][xtvEventNotification] Received notification type "
				+ type);

		/* Need not consider this callback in this testcase scenario */
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		/*
		 * This notification happens when an watching (tuned service) event is
		 * booked for recording
		 */
		TestLog.debug(" [ConflictManagementTestCase5][recordNotification] Received notification type "
				+ type);
	}

	/* Check if the 2 recordings happenning are not cancelled */
	public boolean checkIfEventsAreRecording() {
		XTVEvent xtvEvent = null;
		XTVEventList xtvEventList = null;
		boolean foundEvent1 = false, foundEvent2 = false;

		try {

			/* get all xtv event list to check if event are recording */
			xtvEventList = recordHelper
					.getXTVEventListForType(XTVFilterType.RECORD);

			TestLog.debug(" [ConflictManagementTestCase5][checkIfEventsAreRecording()] Got xtv Event List size "
					+ xtvEventList.size());

			for (int i = 0; i < xtvEventList.size(); i++) {
				xtvEvent = (XTVEvent) xtvEventList.elementAt(i);
				if (0 == event1.getEventName().compareTo(xtvEvent.getName())) {
					TestLog.debug(" [ConflictManagementTestCase5][checkIfEventsAreRecording()] Found Event1 in list, check if recording ");
					if ((RecordStatus.RECORDING == xtvEvent
							.getEventRecordStatus())
							|| (RecordStatus.SCHEDULED_TO_RECORD == xtvEvent
									.getEventRecordStatus())
							|| (RecordStatus.PARTIAL_RECORDING == xtvEvent
									.getEventRecordStatus())) {
						TestLog.debug(" [ConflictManagementTestCase5][checkIfEventsAreRecording()] Event is recording ");
						foundEvent1 = true;
					} else {
						TestLog.debug(" [ConflictManagementTestCase5][checkIfEventsAreRecording()] Event Not recording status "
								+ xtvEvent.getEventRecordStatus());
						foundEvent1 = false;
					}
				} else if (0 == event2.getEventName().compareTo(
						xtvEvent.getName())) {
					TestLog.debug(" [ConflictManagementTestCase5][checkIfEventsAreRecording()] Found Event2 in list, check if recording ");
					if ((RecordStatus.RECORDING == xtvEvent
							.getEventRecordStatus())
							|| (RecordStatus.SCHEDULED_TO_RECORD == xtvEvent
									.getEventRecordStatus())
							|| (RecordStatus.PARTIAL_RECORDING == xtvEvent
									.getEventRecordStatus())) {
						TestLog.debug(" [ConflictManagementTestCase5][checkIfEventsAreRecording()] Event is recording ");
						foundEvent2 = true;
					} else {
						TestLog.debug(" [ConflictManagementTestCase5][checkIfEventsAreRecording()] Event Not recording status "
								+ xtvEvent.getEventRecordStatus());
						foundEvent2 = false;
					}
				}
			}
		} catch (InvalidParameterException e) {
			TestLog.debug("[conflictNotification()] InvalidLocatorException"
					+ e.getMessageId());
			return false;
		} catch (BookingException e) {
			TestLog.debug("[conflictNotification()] BookingException "
					+ e.getMessageId());
			return false;
		}

		// If Checking for DVR Lite profile.
		foundEvent2 = isDVRLite?true:foundEvent2;
		if (foundEvent1 && foundEvent2) {
			return true;
		} else {
			return false;
		}
	}
}
