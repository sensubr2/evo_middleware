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
 *  File Name           :  ConflictManagementTestCase4.java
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

/* TestCase Description - Live Tuner Conflict, Cancel Second Event & Resolve */

public class ConflictManagementTestCase4 extends TestCase implements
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
	boolean isConflictResolved = false;
	boolean isConflictReasonRecStarting = false;
	RecordHelper recordHelper = null;
	ServiceSelector serviceSelector = null;
	Event event1 = null;
	Event event2 = null;
	boolean ignoreSupriousNotifications = false;
	private boolean isDVRLite;
	boolean isFirstEventEndTimeLessthan20Seconds = false;
	boolean isSecondEventEndTimeLessthan20Seconds = false;
	int loopCount = 0;
	public boolean init(String id, TestCaseParam param) {

		TestLog.debug(" Inside init ConflictManagementTestCase4... ");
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
						TestLog.debug(" [ConflictManagementTestCase3][init()] "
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
						TestLog.debug(" [ConflictManagementTestCase4][init()] "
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
						TestLog.debug(" [ConflictManagementTestCase4][init()] "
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
			return false;
		} catch (StreamException e) {
			TestLog.debug("[init()] StreamException" + e.getMessageId());
			return false;
		} catch (IllegalArgumentException e) {
			TestLog.debug("[init()] IllegalArgumentException" + e.getMessage());
			return false;
		} catch (ServiceNotFoundException e) {
			TestLog.debug("[init()] ServiceNotFoundException "
					+ e.getMessageId());
			return false;
		} catch (InvalidServiceException e) {
			TestLog.debug("[init()] InvalidServiceException "
					+ e.getMessageId());
			return false;
		} catch (InvalidParameterException e) {
			TestLog.debug("[init()] InvalidParameterException "
					+ e.getMessageId());
			return false;
		} catch (BookingException e) {
			TestLog.debug("[init()] BookingException " + e.getMessageId());
			return false;
		}
		return true;
	}

	public void execute() {

		try {

			TestLog.debug(" [ConflictManagementTestCase4][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter
					.setEventFilterMaxEvent(EventListHelper.EVENT_FILTER_MAX_EVENT_SIZE);
			Event event1 = null, event2 = null;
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

			/* Changing service should cause LTC */
			serviceSelector.tuneToChannelByIndex(indexOfService3);

		} catch (InvalidParameterException e) {
			TestLog.debug(" [ConflictManagementTestCase4][execute()] Exception Caught:InvalidParameterException "
					+ e.getMessageId());
		} catch (NoSuchElementException e) {
			TestLog.debug(" [ConflictManagementTestCase4][execute()] Exception Caught:NoSuchElementException "
					+ e.getMessage());
		} catch (InvalidEventFilterException e) {
			TestLog.debug(" [ConflictManagementTestCase4][execute()] Exception Caught:InvalidEventFilterException "
					+ e.getMessageId());
		} catch (BookingException e) {
			TestLog.debug(" [ConflictManagementTestCase4][execute()] Exception Caught: BookingException"
					+ e.getMessageId());
		} catch (InvalidServiceException e) {
			TestLog.debug(" [ConflictManagementTestCase4][execute()] Exception Caught: InvalidServiceException"
					+ e.getMessageId());
		} catch (ConflictException e) {
			TestLog.debug(" [ConflictManagementTestCase4][execute()] Exception Caught: ConflictException"
					+ e.getMessageId());
		} catch (IllegalArgumentException e) {
			TestLog.debug(" [ConflictManagementTestCase4][execute()] Exception Caught: IllegalArgumentException"
					+ e.getMessage());
		} catch (ServiceNotFoundException e) {
			TestLog.debug(" [ConflictManagementTestCase4][execute()] Exception Caught: ServiceNotFoundException"
					+ e.getMessageId());
		} catch (InvalidLocatorException e) {
			TestLog.debug(" [ConflictManagementTestCase4][execute()] Exception Caught: InvalidLocatorException"
					+ e.getMessageId());
		} catch (StreamException e) {
			TestLog.debug(" [ConflictManagementTestCase4][execute()] Exception Caught: StreamException"
					+ e.getMessageId());
		} catch (Exception e) {
			TestLog.debug(" [ConflictManagementTestCase4][execute()] Exception Caught"
					+ e.getMessage());
			if (e.getMessage() == "Tuner is not available") {
				/* wait for notification */
				stall(EventListHelper.WAIT_FOR_TASKS_TO_COMPLETE);
			}
		}
	}

	public void unInit() {
		TestLog.debug(" Inside uninit ConflictManagementTestCase4... ");

		try {
			if ((notificationRecieved == true)
					&& ((isConflictResolved == true) || (isConflictReasonRecStarting == true))) {
				TestLog.debug(" [ConflictManagementTestCase1][unInit()] LTC notification recieved and conflict is resolved. Testcase PASS");
				setResult(PASS);
			} else {
				TestLog.debug(" [ConflictManagementTestCase1][unInit()] LTC notification not recieved or conflict not resolved."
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
			TestLog.debug(" [ConflictManagementTestCase4][unInit()] Exception Caught:InvalidParameterException ");
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog.debug(" [ConflictManagementTestCase4][unInit()] Exception Caught:BookingException ");
			setResult(FAIL);
		}
		recordHelper = null;
		serviceSelector = null;
		serList = null;
	}

	public boolean conflictNotification(int xtvConflictType,
			int conflictIdentifier, int conflictReason) {
		int conflictSession = 0;
		XTVEventLocator xtvEventLoc = null;
		Event eventAffected = null;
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
				TestLog.debug(" [ConflictManagementTestCase4][conflictNotification] ConflictType.TUNER_IMMEDIATE notification Recieved");
				if (conflictReason == ConflictReason.LIVE_CHANNEL_CHANGE) {
					TestLog.debug(" [ConflictManagementTestCase4][conflictNotification] ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved");
					/* Cancel the first event and check resolution */
					conflictSession = ResourceConflictManager.getInstance()
							.openConflictSession(conflictIdentifier);

					/* Get the conflicting event list */
					conflictEventList = (XTVEventList) ResourceConflictManager
							.getInstance().getConflictEventList(
									conflictIdentifier, conflictSession,
									QueryType.MONITORING_AFFECTING_SET);
					TestLog.debug(" [ConflictManagementTestCase4][conflictNotification()] Got conflcit xtv Event List size "
							+ conflictEventList.size());
					for (i = 0; i < conflictEventList.size(); i++) {
						xtvEventLoc = (XTVEventLocator) conflictEventList
								.getEventLocatorAt(i);
						TestLog.info("[ConflictManagementTestCase4][conflictNotification()]  xtvEventLoc got"+ xtvEventLoc);
						if (xtvEventLoc != null) {
							/* Check if Affecting Event */
							TestLog.info(" [ConflictManagementTestCase4][conflictNotification()]  xtvEventLoc ID -> "+xtvEventLoc.getXTVEventId());
							if (xtvEventLoc.getXTVEventId() != ResourceConflictManager.LIVE_LOCATOR_ID || isDVRLite) {
								/* Ignore first event */
								if (!foundFirst) {
									foundFirst = true;
									continue;
								}
								foundEvent = true;

								TestLog.info(" [ConflictManagementTestCase4][conflictNotification()] foundFirst->"+ foundFirst+"  FoundEvent "+foundEvent);
								/* Second Affecting Event, Use for resolving */
								eventAffected = (XTVEvent) XTVManager
										.getInstance().getXTVEvent(xtvEventLoc);
								TestLog.debug(" [ConflictManagementTestCase4][conflictNotification()] Resolve by cancelling Event Name "
										+ eventAffected.getEventName());
								ResourceConflictManager.getInstance()
										.cancelEventInResolution(
												conflictIdentifier,
												conflictSession,
												(EventLocator) xtvEventLoc);
								TestLog.debug(" [ConflictManagementTestCase4][conflictNotification()] Checking resolve, Success, Now commit");
								if ((ResourceConflictManager.getInstance()
										.commitResolution(conflictIdentifier,
												conflictSession, true))) {
									TestLog.debug(" [ConflictManagementTestCase4][conflictNotification()] Committed and Resolved Success, PASS");
									isConflictResolved = true;
									stall(0);
									break;
								} else {
									TestLog.debug(" [ConflictManagementTestCase4][conflictNotification()] Committed Resolved Failed");
								}
							}
						}
					}

					if (!foundEvent) {
						TestLog.debug(" [ConflictManagementTestCase4][conflictNotification()] Did not get the required event for test, FAIL");
					}

					/* Close Open Session */
					ResourceConflictManager.getInstance().closeConflictSession(
							conflictIdentifier, conflictSession);

				} else {
					if (conflictReason == ConflictReason.RECORD_STARTING
							&& recordHelper.isBoundaryCondition()) {
						TestLog.debug("[ConflictManagementTestCase4] [conflictNotification]"
								+ " Test case is executed in boundry condition Hence change in conflict reason");
						isConflictReasonRecStarting = true;
					} else {
						TestLog.debug(" [ConflictManagementTestCase4][conflictNotification] not ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, reason "
								+ conflictReason);
					}
				}
			} else {
				TestLog.debug(" [ConflictManagementTestCase4][conflictNotification] Not ConflictType.TUNER_IMMEDIATE notification Recieved,  type received is "
						+ xtvConflictType);
			}

			/* Release ConflictIdentifier */
			ResourceConflictManager.getInstance().releaseConflictIdentifier(
					conflictIdentifier);

		} catch (ConflictException e) {
			TestLog.debug("[conflictNotification()] ConflictException"
					+ e.getMessageId());
		} catch (InvalidLocatorException e) {
			TestLog.debug("[conflictNotification()] InvalidLocatorException"
					+ e.getMessageId());
		} catch (BookingException e) {
			TestLog.debug("[conflictNotification()] BookingException "
					+ e.getMessageId());
		} catch (InvalidParameterException e) {
			TestLog.debug("[conflictNotification()] InvalidParameterException "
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

		TestLog.debug(" [ConflictManagementTestCase4][xtvEventNotification] Received notification type "
				+ type);

		/* Need not consider this callback in this testcase scenario */
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		/*
		 * This notification happens when an watching (tuned service) event is
		 * booked for recording
		 */
		TestLog.debug(" [ConflictManagementTestCase4][recordNotification] Received notification type "
				+ type);
	}

}
