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
 *  File Name               :   NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress.java
 *  Author                  :   Sunil
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.nSRAjs;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.TestCaseEx;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ConflictInfo;
import com.nds.epg.xtvsi.rcm.ConflictListenerEx;
import com.nds.epg.xtvsi.rcm.ConflictReason;
import com.nds.epg.xtvsi.rcm.ConflictType;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

/**
 * 
 * <strong>TestCase title: Service Tuning After Reboot During Max Recording is
 * in Progress </strong><br>
 * 
 * <p>
 * <h5>Test Case steps</h5>
 * <ol>
 * <li>Get the N no of services from service list except Default Service</li>
 * <li>Get an N number of current event from N number of Services.</li>
 * <li>Tune to other than default service.</li>
 * <li>Put N number of event to record using API xtvMgr.addEventBooking(event,
 * options) and wait for record started notification in
 * recordNotification(EventLocator eventLocator, int type, int reason) call back
 * method</li>
 * <li>After getting Max no of record start notification , reboot the box</li>
 * <li>Criteria to pass the test cases :</li>
 * </ol>
 * </p>
 * <p>
 * <h5>Note</h5>
 * <ol>
 * <li>Before recording an event canceling and deleting all XTV event from
 * catalog or planner .</li>
 * <li>In unInit() of test cases canceling and deleting all XTV event from
 * catalog or planner</li>
 * </ol>
 * 
 * </p>
 * */
public class NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress extends
		TestCaseEx implements RecordListener, XTVEventListener,
		ConflictListenerEx, StreamStateListener, TimerListener {

	private Service service;
	private RecordHelper recordHelper = null;
	private ServiceSelector serviceSelector = null;
	public boolean ignoreSupriousNotifications = false;
	private StreamManager streamManager = null;
	private ResourceConflictManager resourceConflictManager = null;

	private DVBEventList eventList = null;
	private EPGServiceList epgServiceList = null;
	private boolean resultStatus;
	private int noOfTuners;
	private Event event;
	private Event[] events;
	private TimerManager timerManager;
	private int noOfRecord;
	private int noOfRecoreded;

	private boolean rebooted;

	public boolean init(String id, TestCaseParam param) {
		TestLog
				.info("NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress : init() start ");
		noOfTuners = nSRAjsSuite.noOfTuners;
		recordHelper = new RecordHelper();
		resourceConflictManager = ResourceConflictManager.getInstance();
		serviceSelector = new ServiceSelector();
		streamManager = StreamManager.getInstance();
		timerManager = TimerManager.getInstace();

		try {
			timerManager.registerTimerListener(this);
		} catch (InvalidParameterException e1) {
			TestLog
					.info("NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress :InvalidParameterException  init() ");
		}
		events = new Event[noOfTuners];

		try {
			/*
			 * To register record notifications using registerRecordListener()
			 * API
			 */
			recordHelper.registerRecordListener(this, this);

			/*
			 * To register conflict Tuner Management using
			 * registerConflictEventListenerEx() API
			 */
			resourceConflictManager.registerConflictEventListenerEx(
					ResourceConflictManager.MASK_ALL, this);

			// registering stream state changed using registerListener() API
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);

			// getting ServiceList from nSRSuite
			epgServiceList = nSRAjsSuite.getEpgServiceList();

			for (int index = 0; index < noOfTuners; index++) {
				// Get services from index 1
				service = (Service) epgServiceList.get(index + 1);
				streamManager.tune(service.getServiceLocator());
				DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
						.getDVBEventFilter();
				/*
				 * setting start time as current time in DVBEventFilter object
				 * using setEventFilterStartTime() API
				 */
				eventFilter
						.setEventFilterStartTime(EPGTime.getUTCCurrentTime());

				eventList = (DVBEventList) service
						.getServiceEventList(eventFilter);
				TestLog
						.info("NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress : siTableAquired() Size of Event List of service1 is = "
								+ eventList.size());
				if ((eventList != null) && (eventList.size() > 0)) {
					/*
					 * getting current event1 from eventList using
					 * getCurrentEvent() API
					 */
					event = recordHelper.getCurrentEvent(eventList);
					events[index] = event;
				}

			}
			for (int i = 0; i < events.length; i++) {
				Event ev = events[i];
				TestLog.info(" event name " + ev.getEventName());
			}
			timerManager.setWaitTime(nSRAjsSuite.WAIT_FOR_20_SEC);
			stall(noOfTuners * nSRAjsSuite.WAIT_FOR_ONE_MIN);

		} catch (InvalidServiceException e) {
			TestLog.info("IllegalArgumentException in getServiceName() "
					+ e.getMessageId());
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in getServiceName() ");
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress][init()] Exception Caught:InvalidParameterException ");
		} catch (InvalidEventFilterException e) {
			TestLog
					.info(" [NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress][init()] Exception Caught:InvalidEventFilterException ");
		} catch (InvalidLocatorException e) {
			TestLog
					.info(" [NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress][init()] Exception Caught:InvalidLocatorException ");
		} catch (StreamException e) {
			TestLog
					.info(" [NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress][init()] Exception Caught:StreamException "
							+ e.getMessageId());
		}
		return true;
	}

	public void execute() {
		TestLog
				.info("NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress : execute() start ");
		XTVManager xtvMgr = XTVManager.getInstance();
		XTVEventFilter xEventFilter = (XTVEventFilter) XTVEventFilter
				.getXTVEventFilter();
		xEventFilter.setXTVFilterType(XTVFilterType.RECORD);
		XTVEventList xEventList;
		try {
			xEventList = (XTVEventList) xtvMgr.getXTVEventList(xEventFilter,
					XTVSortType.EVENT_START_TIME);
			TestLog
					.debug("[NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress][deleteAllRecords()] xEventList Size before delete =  "
							+ xEventList.size());
			for (int i = 0; i < xEventList.size(); i++) {
				XTVEvent xtvEvent = (XTVEvent) xEventList.elementAt(i);
				recordHelper.cancelXTVEvent(xtvEvent,
						CancelOption.USER_RECORD_SUSPEND);

			}

		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress][init()] Exception Caught:InvalidEventFilterException ");
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress][init()] Exception BookingException "
							+ e.getMessageId());
		}
	}

	// get stream notification
	public void streamStateChanged(int streamType, int newState) {
		TestLog
				.info("NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress : streamStateChanged() streamType is "
						+ streamType + " and newState is " + newState);

		if (streamType == StreamType.LIVE
				&& newState == StreamStateListener.STREAM_STARTED) {
			TestLog
					.info("NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress : streamStateChanged() inside STREAM_STARTED and LIVE");

		}

	}

	// get record notification
	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		TestLog
				.info("NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress : recordNotification Received notification EventLocator : "
						+ eventLocator
						+ " type : "
						+ type
						+ " reason : "
						+ reason);

		if (type == RecordNotificationType.RECORD_STARTED) {
			TestLog
					.info("NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress : recordNotification() recording has Started noOfRecoreded "
							+ noOfRecoreded);

			noOfRecoreded++;
			if (noOfRecoreded == noOfTuners) {

				resultStatus = true;
				if (rebooted == false) {
					/* Reboot the box */
					setReboot();
				}

			}

		} else {
			TestLog
					.info("NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress : recordNotification Record Start has failed.....");
		}
	}

	// get conflict Notification
	public void conflictNotificationEx(ConflictInfo conflictInfo) {
		TestLog
				.info("NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress : conflictNotification() conflictInfo : "
						+ conflictInfo);

		if (conflictInfo.getConflictType() == ConflictType.TUNER_IMMEDIATE) {
			TestLog
					.info("NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress : conflictNotification() ConflictType.TUNER_IMMEDIATE notification Recieved");
			if (conflictInfo.getConflictReason() == ConflictReason.LIVE_CHANNEL_CHANGE) {
				TestLog
						.info("NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress : conflictNotification() ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, PASS");
				resultStatus = true;

			} else {
				if (conflictInfo.getConflictReason() == ConflictReason.RECORD_STARTING
						&& recordHelper.isBoundaryCondition()) {
					TestLog
							.info("NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress : conflictNotification() "
									+ " Test case is executed in boundry condition Hence change in conflict reason");
					resultStatus = true;
					if (rebooted == false) {
						/* Reboot the box */
						setReboot();
					}
					stall(nSRAjsSuite.WAIT_CLEAR_TIME);
				} else {
					TestLog
							.info("NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress : conflictNotification() not ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, reason "
									+ conflictInfo.getConflictReason());
					resultStatus = false;
				}
			}
		} else {
			TestLog
					.info("NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress : conflictNotification() Not ConflictType.TUNER_IMMEDIATE notification Recieved,  type received is "
							+ conflictInfo.getConflictType());
			resultStatus = false;

		}

	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {

		/*
		 * When i call registerRecordListener() to registeration record then it
		 * takes XTVEventListener instance as a parameter and this
		 * XTVEventListener interface has unimplemented xtvEventNotification()
		 * api. But i am not using this api in this scenario. So i am overriding
		 * this api only.
		 */

	}

	public void unInit() {
		TestLog
				.info("NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress : unInit() start ");

		try {
			/*
			 * deRegister Conflict Event Listener using
			 * deRegisterConflictEventListenerEx() API
			 */
			ResourceConflictManager
					.getInstance()
					.deRegisterConflictEventListenerEx(
							ResourceConflictManager.TUNER_IMMEDIATE_MASK
									| ResourceConflictManager.DISK_IMMEDIATE_MASK,
							this);

			// deregister recording using deRegisterRecordListener() API
			recordHelper.deRegisterRecordListener(this, this);

			// stop all start recording using deleteAllRecords() API
			recordHelper.deleteAllRecords();

			// deregistering stream state changed using deRegisterListener() API
			streamManager.deRegisterListener(STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog
					.info(" [NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.info(" [NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress][unInit()] Exception Caught:BookingException ");
		}

		if (resultStatus) {
			TestLog
					.info("NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress : unInit() it satisfies all requirement");

			setResult(PASS);
		} else {
			TestLog
					.info("NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress : unInit() it does not satisfie all requirement");

			setResult(FAIL);
		}

		recordHelper = null;

		serviceSelector = null;

		streamManager = null;
	}

	public void waitTimeComplete() {

		if (noOfRecord < noOfTuners) {
			try {
				// To do record event1 using addXTVBooking() API
				recordHelper.addXTVBooking(events[noOfRecord],
						BookingType.SCHEDULER_RECORD);
				timerManager.setWaitTime(30 * 1000);
				noOfRecord++;
			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException" + e.getMessage()
						+ e.getMessageId());
				resultStatus = false;
			} catch (BookingException e) {
				TestLog.info("BookingException" + e.getMessage()
						+ e.getMessageId());
				resultStatus = false;

			} catch (ConflictException e) {
				TestLog.info("ConflictException" + e.getMessage()
						+ e.getMessageId());
				resultStatus = false;

			}

		} else {
			TestLog.info(noOfRecord + "  record is intiated ");
			stall(0);

		}

	}

	public void resume(String sequenceId, TestCaseParam param) {
		TestLog
				.info("NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress resume start  ");
		rebooted = true;
		recordHelper = new RecordHelper();
		serviceSelector = new ServiceSelector();

		int channelNumber = serviceSelector.getCurrentChannelNumber();
		TestLog.info("Channel Number " + channelNumber);
		try {
			recordHelper.registerRecordListener(this, this);
		} catch (InvalidParameterException e) {
			TestLog
					.info(" NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress resume InvalidParameterException");
		}
		try {

			Stream stream = StreamManager.getInstance().getStream();
			TestLog.info(" Current servioce  " + stream.getService());
			TestLog.info(" Current servioce  Nmae "
					+ stream.getService().getServiceName());
			XTVManager xtvMgr = XTVManager.getInstance();
			XTVEventFilter xEventFilter = (XTVEventFilter) XTVEventFilter
					.getXTVEventFilter();
			xEventFilter.setXTVFilterType(XTVFilterType.RECORD);
			XTVEventList xEventList = (XTVEventList) xtvMgr.getXTVEventList(
					xEventFilter, XTVSortType.EVENT_START_TIME);
			TestLog
					.info("[RecordHelper][resume()] xEventList Size before delete =  "
							+ xEventList.size());

			for (int i = 0; i < xEventList.size() - 1; i++) {
				XTVEvent xtvEvent = (XTVEvent) xEventList.elementAt(i);
				TestLog.info("xtv event name " + xtvEvent.getName());
				TestLog.info("xtv event to be record status  "
						+ xtvEvent.getEventRecordStatus());
				TestLog.info("xtv event to be record status  "
						+ xtvEvent.getEventDuration());
				TestLog.info("xtv event to be record status  "
						+ xtvEvent.getEventStartTime());
				TestLog.info("Current time  " + EPGTime.getUTCCurrentTime());

			}

		} catch (BookingException e) {
			TestLog.info("BookingException : resume() start "
					+ e.getMessageId());

		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException : resume() start ");
		} catch (StreamException e) {
			TestLog
					.info("StreamException : resume() start "
							+ e.getMessageId());
		} catch (InvalidServiceException e) {
			TestLog.info("InvalidServiceException : resume() start "
					+ e.getMessageId());
		}
		// check the behaviour after reboot
		TestLog
				.info(" NSR_024_ServiceTuningAfterRebootDuringMaxcRecInProgress resume end ");
	}

}
