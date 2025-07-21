/*
 *****************************************************************************
 *  Created on Jan 29, 2014
 *  Copyright (c) 2014  : Cisco Video Technology Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  recording
 *  File Name           :  LiveStreamingSanityCase2.java
 *  Author              :  Kunal Kishor
 *
 ******************************************************************************/

package com.nds.droid.app.testcases.LiveStreamingServer.LiveStreamingSanity;

import java.util.NoSuchElementException;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.app.testcases.LiveStreamingServer.LiveStreamingServerSuite;
import com.nds.droid.framework.testapp.TestCase;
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
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.stream.PlaybackConfig;
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * TestCase Description - Book a future event of tuned service for booking type
 * RECORD and do the playback once the record is started
 * 
 * Note : This TestCase always fails for zapper because Engine is not checking
 * for event expiration
 * 
 * Steps done for below test case Init Part 1. Tune to a service Stream
 * notification callback 2. Wait for stream started notification 3. On stream
 * started , book the event for record Execute 4. Start the playback and wait
 * for stream started notification unit 5. If playback started notification
 * comes , then test case passed
 * */

public class LiveStreamingSanityCase2 extends TestCase implements
		RecordListener, StreamStateListener {
	
	private boolean initStatus = false;
	private Service dvbservice = null;
	private boolean playbackStarted = false;
	private boolean recordedStarted = false;
	private String testCaseName = null;
	private StreamManager streamManager = null;
	private XTVEventLocator xtvEventloc = null;
	private EPGServiceList dvbEpgServiceList = null;
	private ServiceListHelper serviceListHelper = null;
	private RecordHelper recordHelper = null;
	private Event currentEvent = null;
	private int pseudoNumberService = 1;

	public boolean init(String id, TestCaseParam param) {
		testCaseName = "LiveStreamingSanityCase2";
		TestLog.debug("Inside [BookRecordingTestCase12][Init()]");

		try {
			int index = 0;
			recordHelper = new RecordHelper();
			serviceListHelper = new ServiceListHelper();
			dvbEpgServiceList = serviceListHelper
					.getServiceListWithAllServices();
			if ((dvbEpgServiceList != null) && (dvbEpgServiceList.size() > 0)) {
				TestLog.debug("dvbEpgServiceList size is : "
						+ dvbEpgServiceList.size());
				index = dvbEpgServiceList.findService(pseudoNumberService);
				TestLog.info("[" + testCaseName + "][Init()] index value is : "
						+ index);
				dvbservice = (DVBService) dvbEpgServiceList.get(index);
				TestLog.debug("service name : " + dvbservice.getServiceName());
				streamManager = StreamManager.getInstance();
				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				streamManager.tune(dvbservice.getServiceLocator());
				TestLog.info("[" + testCaseName
						+ "][Init()] registering the streamStateListener");
				stall(LiveStreamingServerSuite.WAIT_FOR_STREAM_CHANGE);
				initStatus = true;

			}
		} catch (IllegalArgumentException e) {
			TestLog.debug("[" + testCaseName
					+ "][init()] Exception Caught:IllegalArgumentException"
					+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.debug("[" + testCaseName
					+ "][init()] Exception Caught:ServiceNotFoundException"
					+ e.getMessage());
		} catch (InvalidLocatorException e) {
			TestLog.debug("[" + testCaseName
					+ "][init()] Exception Caught:InvalidLocatorException"
					+ e.getMessage());
		} catch (StreamException e) {
			TestLog.debug("[" + testCaseName
					+ "][init()] Exception Caught:StreamException"
					+ e.getMessage());
		} catch (InvalidServiceException e) {
			TestLog.debug("[" + testCaseName
					+ "][init()] Exception Caught:InvalidServiceException"
					+ e.getMessage());
		} catch (ObjectNotCreatedException e) {
			TestLog.debug(" [BookRecordingSuite][init()] Exception Caught:InvalidServiceException"
					+ e.getMessage());
		}
		return initStatus;
	}

	public void execute() {
		TestLog.debug("Inside [" + testCaseName + "][execute()]");
		xtvEventloc = recordHelper.getRecordedEventLocator();
		try {

			streamManager.playback(xtvEventloc,
					PlaybackConfig.PLAYBACK_OFFSET_START);

			stall(LiveStreamingServerSuite.WAIT_FOR_STREAM_CHANGE);
		} catch (InvalidParameterException e) {
			TestLog.debug("[" + testCaseName
					+ "][execute()] InvalidParameterException"
					+ e.getMessageId());
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.debug("[" + testCaseName + "][execute()] StreamException"
					+ e.getMessageId());
			e.printStackTrace();
		} catch (Exception e) {
			TestLog.debug("[" + testCaseName + "][execute()] Geneal Exception"
					+ e.getMessage());
		}

	}

	private void bookFutureEvent() {
		try {

			TestLog.debug(" inside [BookRecordingTestCase12][bookFutureEvent()] ");
			/* set the event filter */
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			/* get the event list of the selected service */
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter
					.setEventFilterMaxEvent(LiveStreamingServerSuite.EVENT_FILTER_MAX_EVENT_SIZE);

			/* get the current event from the event list */
			DVBEventList eventList = (DVBEventList) dvbservice
					.getServiceEventList(eventFilter);
			TestLog.debug("[" + testCaseName
					+ "][bookFutureEvent()] Size of Event List is = "
					+ eventList.size());

			if (eventList != null
					&& eventList.size() > LiveStreamingServerSuite.FUTURE_EVENT_LIST_SIZE) {
				{
					currentEvent = (Event) eventList
							.elementAt(LiveStreamingServerSuite.FUTURE_EVENT_POSITION);
					if (null != currentEvent) {

						TestLog.debug("[" + testCaseName
								+ "][bookFutureEvent()] Event name = "
								+ currentEvent.getEventName());

						TestLog.debug("["
								+ testCaseName
								+ "][bookFutureEvent()]  "
								+ EPGTime
										.convertUTCTimeToLocalTime(currentEvent
												.getEventStartTime())
								+ "start time" + +EPGTime.getLocalCurrentTime());

						TestLog.debug("["
								+ testCaseName
								+ "][bookFutureEvent()]  Event start time  - cureent local time ="
								+ (EPGTime
										.convertUTCTimeToLocalTime(currentEvent
												.getEventStartTime()) - EPGTime
										.getLocalCurrentTime()));

						if ((EPGTime.convertUTCTimeToLocalTime(currentEvent
								.getEventStartTime()) - EPGTime
								.getLocalCurrentTime()) > 20) {
							/*
							 * future event start time should be greater than 20
							 * seconds
							 */

							recordHelper.registerRecordListener(this, null);
							recordHelper.deleteAllRecords();
							recordHelper.addXTVBooking(currentEvent,
									BookingType.SCHEDULER_RECORD);
							stall(getWaitTime(currentEvent)
									+ LiveStreamingServerSuite.WAIT_FOR_NOTIFICATION_60_SECONDS);
						}
					}
				}

			} else {
				TestLog.debug("["
						+ testCaseName
						+ "][bookFutureEvent()] Event list not puplated for the service ");

			}
		} catch (InvalidParameterException e) {
			TestLog.debug("["
					+ testCaseName
					+ "][bookFutureEvent()] Exception Caught:InvalidParameterException"
					+ e.getMessage());
		} catch (NoSuchElementException e) {
			TestLog.debug("["
					+ testCaseName
					+ "][bookFutureEvent()] Exception Caught:NoSuchElementException"
					+ e.getMessage());
		} catch (InvalidEventFilterException e) {
			TestLog.debug("["
					+ testCaseName
					+ "][bookFutureEvent()] Exception Caught:InvalidEventFilterException"
					+ e.getMessage());
		} catch (BookingException e) {
			TestLog.debug("[" + testCaseName
					+ "][bookFutureEvent()] Exception Caught: BookingException"
					+ e.getMessage());
		} catch (Exception e) {
			TestLog.debug("[" + testCaseName
					+ "][bookFutureEvent()] Exception Caught:" + e.getMessage());
		}
	}

	public void streamStateChanged(final int streamType, final int newState) {

		TestLog.debug("[" + testCaseName
				+ "][bookFutureEvent()] Callback for streamstateChanged");
		TestLog.debug("[" + testCaseName + "][bookFutureEvent()] StreamType : "
				+ streamType + "and NewState : " + newState);
		try {
			Stream stream = streamManager.getStream();
			if (newState == StreamStateListener.STREAM_STARTED
					&& streamType == StreamType.PLAYBACK) {
				TestLog.debug("["
						+ testCaseName
						+ "][bookFutureEvent()] Stream state notification recieved for playback");
				playbackStarted = true;
				/* Stop the current decoding stream */
				stream.stop();
				stall(0);

			} else if (newState == StreamStateListener.STREAM_STARTED
					&& streamType == StreamType.LIVE) {
				TestLog.debug("["
						+ testCaseName
						+ "][bookFutureEvent()] StreamType.LIVE : vrify Live notification has come current service");
				if (dvbservice.equals(stream.getService())) {
					bookFutureEvent();
				}

			} else {
				TestLog.debug("[" + testCaseName
						+ "][bookFutureEvent()] Ignore notification");
			}
		} catch (Exception e) {
			e.printStackTrace();
		}
	}

	public void recordNotification(final EventLocator eventLocator,
			final int type, final int reason) {

		/*
		 * This notification happens when a current event is booked for
		 * recording
		 */
		TestLog.debug("[" + testCaseName
				+ "][recordNotification] Received notification type " + type);
		switch (type) {
		case RecordNotificationType.RECORD_STARTED:
			/* check if same booked event is getting recorded or not */
			TestLog.debug(" [BookRecordingTestCase12][recordNotification]In side record started ");
			recordedStarted = true;
			stall(getWaitTime(currentEvent)
					+ LiveStreamingServerSuite.WAIT_FOR_NOTIFICATION_60_SECONDS);
			break;
		default:
			TestLog.debug("[" + testCaseName
					+ "][recordNotification] Ignored notification");
			break;

		}
	}

	public int getWaitTime(Event EventToBeBooked) {
		int eventStartTime = EPGTime.convertUTCTimeToLocalTime(EventToBeBooked
				.getEventStartTime());
		int waitDuration = (eventStartTime - EPGTime.getLocalCurrentTime()) * 1000;
		TestLog.debug("[" + testCaseName + "][getWaitTime()] waitDuration :"
				+ waitDuration);
		return waitDuration;
	}

	public void unInit() {
		TestLog.debug("[" + testCaseName + "][unInit].. playbackStarted : "
				+ playbackStarted);
		TestLog.debug("[" + testCaseName + "][unInit]. recordedStarted :"
				+ recordedStarted);
		/* Set result PASS or FAIL */
		if (playbackStarted && recordedStarted) {
			TestLog.debug("["
					+ testCaseName
					+ "][unInit()] record Notification Recieved and record started. Testcase PASS ");
			setResult(PASS);
		} else {
			TestLog.debug("["
					+ testCaseName
					+ "][unInit()] record Notification not Recieved or record not started. Testcase FAIL ");
			setResult(FAIL);
		}
		try {
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			recordHelper.deRegisterRecordListener(this, null);
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog.debug("[" + testCaseName
					+ "][unInit()] Exception Caught:InvalidParameterException "
					+ e.getMessage());
		} catch (BookingException e) {
			TestLog.debug("[" + testCaseName
					+ "][unInit()] Exception Caught:InvalidParameterException "
					+ e.getMessage());
		}

		streamManager = null;
		dvbservice = null;
		recordHelper = null;
		currentEvent = null;
	}
}
