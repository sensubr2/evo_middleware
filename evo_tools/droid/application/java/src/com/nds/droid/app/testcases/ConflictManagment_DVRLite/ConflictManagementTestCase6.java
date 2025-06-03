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
 *  File Name           :  ConflictManagementTestCase6.java
 *  Author              :  prithvir
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ConflictManagment_DVRLite;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.ParameterExtractor;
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
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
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

/* TestCase Description - Live Tuner Conflict, Resolve & Confirm Resolve */

/* This testcase would resolve LTC and check if tune channel happened 
 and the event cancelled recording as stopped */

public class ConflictManagementTestCase6 extends TestCase implements
		RecordListener, XTVEventListener, ConflictListener, StreamStateListener {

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
	private boolean isDVRLite;
	private boolean resolved;
	private Event eventAffected;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.debug(" Inside init ConflictManagementTestCase6... ");
		isDVRLite = true;
		TestLog.info(" Settting for DVRLite profile  : isDVRLite " + isDVRLite);
		try {
			/* stream = StreamManager.getInstance().getStream(); *//* NMJ */
			recordHelper = new RecordHelper();
			recordHelper.registerRecordListener(this, this);
			recordHelper.registerRCMListener(this);
			recordHelper.deleteAllRecords();
			serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			service1 = (Service) serList.elementAt(indexOfService);
			TestLog.debug(" [ConflictManagementTestCase6][init()] Service name = "
					+ service1.getServiceName());
			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service2"));
			service2 = (Service) serList.elementAt(indexOfService);
			TestLog.debug(" [ConflictManagementTestCase6][init()] Service name = "
					+ service2.getServiceName());
			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service3"));
			serviceLTC = (Service) serList.elementAt(indexOfService);
			TestLog.debug(" [ConflictManagementTestCase6][init()] serviceLTC name = "
					+ serviceLTC.getServiceName());
			StreamManager.getInstance().registerListener(
					StreamStateListener.STREAM_STATE_LISTENER, this);
			/* Tune to a service1 */
			serviceSelector.tuneToChannel(ParameterExtractor.getIntParamValue(
					tcp, "Service1"));
			stream = StreamManager.getInstance().getStream(); /*
															 * This should be
															 * called after
															 * tuning to a
															 * channel... So
															 * moved here
															 */
			firstServiceName = stream.getService().getServiceName();
			stall(14000);/* NMJ */

		} catch (InvalidLocatorException e) {
			TestLog.debug("InvalidLocatorException");
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.debug("StreamException");
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException");
		} catch (ServiceNotFoundException e) {
			TestLog.debug(" [BookRecordingTestCase6][init()] Exception Caught:ServiceNotFoundException ");
		} catch (InvalidServiceException e) {
			TestLog.debug(" [BookRecordingTestCase6][init()] Exception Caught:InvalidServiceException ");
		} catch (InvalidParameterException e) {
			TestLog.debug(" [BookRecordingTestCase6][init()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog.debug(" [BookRecordingTestCase6][init()] Exception Caught:BookingException ");
		}
		return true;
	}

	public void execute() {
		try {

			TestLog.debug(" [ConflictManagementTestCase6][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterMaxEvent(3);
			DVBEventList eventList = (DVBEventList) service1
					.getServiceEventList(eventFilter);
			TestLog.debug(" [ConflictManagementTestCase6][execute()] Size of Event List is = "
					+ eventList.size());

			event1 = recordHelper.getCurrentEvent(eventList);
			eventList = (DVBEventList) service2
					.getServiceEventList(eventFilter);
			TestLog.debug(" [ConflictManagementTestCase6][execute()] Size of Event List2 is = "
					+ eventList.size());

			event2 = recordHelper.getCurrentEvent(eventList);

			TestLog.debug(" [ConflictManagementTestCase6][execute()] Event name = "
					+ event1.getEventName());
			TestLog.debug(" [ConflictManagementTestCase6][execute()] Event name2 = "
					+ event2.getEventName());

			/* Book for recording 2 current events */
			recordHelper.addXTVBooking(event1, BookingType.SCHEDULER_RECORD);
			if (!isDVRLite)
				recordHelper
						.addXTVBooking(event2, BookingType.SCHEDULER_RECORD);
			stall(40000);/* NMJ */
			TestLog.debug(" [ConflictManagementTestCase6][execute()] Tuning to Service = "
					+ serviceLTC.getServiceName());

			/* Changing service should cause LTC */
			serviceSelector.tuneToChannel(ParameterExtractor.getIntParamValue(
					tcp, "Service3"));

		} catch (InvalidParameterException e) {
			TestLog.debug(" [ConflictManagementTestCase6][execute()] Exception Caught:InvalidParameterException ");
			setResult(FAIL);
		} catch (NoSuchElementException e) {
			TestLog.debug(" [ConflictManagementTestCase6][execute()] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		} catch (InvalidEventFilterException e) {
			TestLog.debug(" [ConflictManagementTestCase6][execute()] Exception Caught:InvalidEventFilterException ");
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog.debug(" [ConflictManagementTestCase6][execute()] Exception Caught: BookingException");
			setResult(FAIL);

		} catch (Exception e) {
			TestLog.debug(" [ConflictManagementTestCase6][execute()] Exception Caught:"
					+ e.getMessage());
			setResult(FAIL);
		}
	}

	public void unInit() {
		TestLog.debug(" Inside uninit ConflictManagementTestCase6... ");

		try {
			if (!notificationRecieved) {
				TestLog.debug(" [ConflictManagementTestCase6][recordNotification] No LTC notification Recieved");
				setResult(FAIL);
			}
			recordHelper.deRegisterRCMListener(this);
			recordHelper.deRegisterRecordListener(this, this);
			recordHelper.deleteAllRecords();
			StreamManager.getInstance().deRegisterListener(STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.debug(" [ConflictManagementTestCase6][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog.debug(" [ConflictManagementTestCase6][unInit()] Exception Caught:BookingException ");
		}
		return;
	}

	public boolean conflictNotification(int xtvConflictType,
			int conflictIdentifier, int conflictReason) {
		int conflictSession = 0;
		XTVEventLocator xtvEventLoc = null;
		eventAffected = null;
		XTVEventList conflictEventList = null;
		int i = 0;
		resolved = false;

		if (ignoreSupriousNotifications) {
			return true;
		}

		ignoreSupriousNotifications = true;

		try {
			notificationRecieved = true;
			if (xtvConflictType == ConflictType.TUNER_IMMEDIATE) {
				TestLog.debug(" [ConflictManagementTestCase6][conflictNotification] ConflictType.TUNER_IMMEDIATE notification Recieved");
				if (conflictReason == ConflictReason.LIVE_CHANNEL_CHANGE) {
					TestLog.debug(" [ConflictManagementTestCase6][conflictNotification] ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved");

					/* Resolution */
					/* Cancel the first event and check resolution */
					conflictSession = ResourceConflictManager.getInstance()
							.openConflictSession(conflictIdentifier);

					/* Get the conflicting event list */
					conflictEventList = (XTVEventList) ResourceConflictManager
							.getInstance().getConflictEventList(
									conflictIdentifier, conflictSession,
									QueryType.MONITORING_AFFECTING_SET);
					TestLog.debug(" [ConflictManagementTestCase6][conflictNotification()] Got conflcit xtv Event List size "
							+ conflictEventList.size());
					for (i = 0; i < conflictEventList.size(); i++) {
						xtvEventLoc = (XTVEventLocator) conflictEventList
								.getEventLocatorAt(i);
						if (xtvEventLoc != null) {
							/* Check if Affecting Event */
							if (xtvEventLoc.getXTVEventId() != ResourceConflictManager.LIVE_LOCATOR_ID) {
								/* First Affecting Event, Use for resolving */
								eventAffected = (XTVEvent) XTVManager
										.getInstance().getXTVEvent(xtvEventLoc);
								TestLog.debug(" [ConflictManagementTestCase6][conflictNotification()] Resolve by cancelling Event Name "
										+ eventAffected.getEventName());
								ResourceConflictManager.getInstance()
										.cancelEventInResolution(
												conflictIdentifier,
												conflictSession,
												(EventLocator) xtvEventLoc);
								if (ResourceConflictManager.getInstance()
										.commitResolution(conflictIdentifier,
												conflictSession, true)) {
									TestLog.debug(" [ConflictManagementTestCase6][conflictNotification()] Committed and Resolved Success");
									resolved = true;
									new ServiceSelector()
											.tuneToChannel(ParameterExtractor
													.getIntParamValue(tcp,
															"Service3"));
									stall(1000);
								} else {
									TestLog.debug(" [ConflictManagementTestCase6][conflictNotification()] Committed Resolved Failed");
								}
								break;
							}

						}
					}

				} else {
					if (conflictReason == ConflictReason.RECORD_STARTING
							&& recordHelper.isBoundaryCondition()) {
						TestLog.debug("[ConflictManagementTestCase6] [conflictNotification]"
								+ " Test case is executed in boundry condition Hence change in conflict reason");
						setResult(PASS);
					} else {
						TestLog.debug(" [ConflictManagementTestCase6][conflictNotification] not ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, reason "
								+ conflictReason);
						setResult(FAIL);
					}
				}
			} else {
				TestLog.debug(" [ConflictManagementTestCase6][conflictNotification] Not ConflictType.TUNER_IMMEDIATE notification Recieved,  type received is "
						+ xtvConflictType);
				setResult(FAIL);
			}

			ResourceConflictManager.getInstance().releaseConflictIdentifier(
					conflictIdentifier);
		} catch (ConflictException e) {
			TestLog.debug("ConflictException");
			setResult(FAIL);
		} catch (InvalidLocatorException e) {
			TestLog.debug(" [BookRecordingTestCase6][conflictNotification()] Exception Caught:InvalidLocatorException ");
			// } catch (InvalidServiceException e) {
			// TestLog.debug(" [BookRecordingTestCase6][conflictNotification()] Exception Caught:BookingException ");
		} catch (BookingException e) {
			TestLog.debug(" [BookRecordingTestCase6][conflictNotification()] Exception Caught:InvalidServiceException ");
		} catch (InvalidParameterException e) {
			TestLog.debug(" [BookRecordingTestCase6][conflictNotification()] Exception Caught:InvalidParameterException ");
		} catch (StreamException e) {
			TestLog.debug(" [BookRecordingTestCase6][conflictNotification()] Exception Caught:StreamException "
					+ e.getMessageId());
		} catch (IllegalArgumentException e) {
			TestLog.info("Err: IllegalArgumentException" + e.getMessage());
			setResult(FAIL);

		} catch (ServiceNotFoundException e) {
			TestLog.info("Err: ServiceNotFoundException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);
		}
		return true;
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {

		/*
		 * This notification happens when an event is booked for recording other
		 * than tuned channel
		 */

		TestLog.debug(" [ConflictManagementTestCase6][xtvEventNotification] Received notification type "
				+ type);

		/* Need not consider this callback in this testcase scenario */
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		/*
		 * This notification happens when an watching (tuned service) event is
		 * booked for recording
		 */
		TestLog.debug(" [ConflictManagementTestCase6][recordNotification] Received notification type "
				+ type);
	}

	/* Check if the 2 recordings happenning are not cancelled */
	public boolean checkIfEventIsStoppedRecording(Event cancelledEvent) {
		XTVEvent xtvEvent = null;
		XTVEventList xtvEventList = null;
		boolean foundEvent1 = false, foundEvent2 = false;

		try {

			/* get all xtv event list to check if event are recording */
			xtvEventList = recordHelper
					.getXTVEventListForType(XTVFilterType.RECORD);

			TestLog.debug(" [ConflictManagementTestCase6][checkIfEventsAreRecording()] Got xtv Event List size "
					+ xtvEventList.size());

			for (int i = 0; i < xtvEventList.size(); i++) {
				xtvEvent = (XTVEvent) xtvEventList.elementAt(i);
				TestLog.debug(" [ConflictManagementTestCase6][checkIfEventsAreRecording()] Event name "
						+ i + " is : " + xtvEvent.getEventName());
				if (0 == cancelledEvent.getEventName().compareTo(
						xtvEvent.getEventName())) {
					TestLog.debug(" [ConflictManagementTestCase6][checkIfEventsAreRecording()] Found cancelled event in list, check if recording stopped ");
					if ((RecordStatus.RECORDING != xtvEvent
							.getEventRecordStatus())
							&& (RecordStatus.SCHEDULED_TO_RECORD != xtvEvent
									.getEventRecordStatus())) {
						TestLog.debug(" [ConflictManagementTestCase6][checkIfEventsAreRecording()] Event is not recording ");
						foundEvent1 = true;
					} else {
						TestLog.debug(" [ConflictManagementTestCase6][checkIfEventsAreRecording()] Event recording status "
								+ xtvEvent.getEventRecordStatus());
						foundEvent1 = false;
					}
				} else if (0 == event2.getEventName().compareTo(
						xtvEvent.getEventName())) {
					TestLog.debug(" [ConflictManagementTestCase6][checkIfEventsAreRecording()] Found Event2 in list, check if recording ");
					if ((RecordStatus.RECORDING == xtvEvent
							.getEventRecordStatus())
							|| (RecordStatus.SCHEDULED_TO_RECORD == xtvEvent
									.getEventRecordStatus())) {
						TestLog.debug(" [ConflictManagementTestCase6][checkIfEventsAreRecording()] Event is recording ");
						foundEvent2 = true;
					} else {
						TestLog.debug(" [ConflictManagementTestCase6][checkIfEventsAreRecording()] Event Not recording status "
								+ xtvEvent.getEventRecordStatus());
						foundEvent2 = false;
					}
				} else if (0 == event1.getEventName().compareTo(
						xtvEvent.getEventName())) {
					TestLog.debug(" [ConflictManagementTestCase6][checkIfEventsAreRecording()] Found Event1 in list, check if recording ");
					if ((RecordStatus.RECORDING == xtvEvent
							.getEventRecordStatus())
							|| (RecordStatus.SCHEDULED_TO_RECORD == xtvEvent
									.getEventRecordStatus())
							|| (RecordStatus.PARTIAL_RECORDING == xtvEvent
									.getEventRecordStatus())) {
						TestLog.debug(" [ConflictManagementTestCase6][checkIfEventsAreRecording()] Event is recording ");
						foundEvent2 = true;
					} else {
						TestLog.debug(" [ConflictManagementTestCase6][checkIfEventsAreRecording()] Event Not recording status "
								+ xtvEvent.getEventRecordStatus());
						foundEvent2 = false;
					}
				}
			}
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException");
			return false;
		} catch (BookingException e) {
			TestLog.debug("BookingException");
			return false;
		}

		foundEvent2 = isDVRLite?true:foundEvent2;
		if (foundEvent1 && foundEvent2) {
			return true;
		} else {
			return false;
		}
	}


	public void streamStateChanged(int streamType, int newState) {

		if (resolved) {
			
			try {
				stream = StreamManager.getInstance().getStream();
				if (0 == serviceLTC.getServiceName().compareTo(
						stream.getService().getServiceName())) {
					/*
					 * if ( 0 ==
					 * service1.getServiceName().compareTo(firstServiceName )){
					 */
					TestLog.debug(" [ConflictManagementTestCase6][StreamStateChanged] Service Tunedsuccessful, now check xtvlist for event recording stopped");
					if (checkIfEventIsStoppedRecording(eventAffected)) {
						TestLog.debug(" [ConflictManagementTestCase6][StreamStateChanged] Recording is stopped, PASS");
						setResult(PASS);
					} else {
						TestLog.debug(" [ConflictManagementTestCase6][StreamStateChanged] Recording not stopped, FAIL");
						setResult(FAIL);
					}
				} else {
					TestLog.debug(" [ConflictManagementTestCase6][StreamStateChanged]FAILED LTC cancelled, but tune has happened to service "
							+ stream.getService().getServiceName());
					setResult(FAIL);
				}
			} catch (InvalidServiceException e) {
				TestLog.info("ConflictManagementTestCase6 :StreamStateChanged Exception thrown InvalidServiceExcepiton");
				e.printStackTrace();
			} catch (StreamException e) {
				TestLog.info("ConflictManagementTestCase6 :StreamStateChanged Exception thrown StreamException"); 
				e.printStackTrace();
			}
		} else {
			TestLog.debug(" [ConflictManagementTestCase6][StreamStateChanged()] Resolve failed, cannot continue");
			// setResult(FAIL);
		}
	}
}
