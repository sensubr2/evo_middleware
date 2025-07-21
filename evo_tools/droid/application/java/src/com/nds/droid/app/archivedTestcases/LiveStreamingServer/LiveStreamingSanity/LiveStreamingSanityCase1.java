/*
 * *****************************************************************************
 *  Created on Jan 29, 2015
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
 *  File Name           :  LiveStreamingSanityCase1.java
 *  Author              :  Kunal Kishor
 ******************************************************************************/

package com.nds.droid.app.testcases.LiveStreamingServer.LiveStreamingSanity;

import java.util.NoSuchElementException;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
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

/*TestCase Description - Book a current event of tuned service for booking type RECORD 
 * and do the playback once the record is started 
 * 
 * Note : This TestCase always fails for zapper because Engine is not checking for event expiration 
 * 
 * Steps done for below test case
 * Init Part 
 * 1. Tune to a service 
 * Stream notification callback
 * 2. Wait for stream started notification 
 * 3. On stream started , book the event for record 
 * Execute
 * 4. Start the playback and wait for stream started notification 
 * unit
 * 5. If playback started notification comes , then test case passed
 * */

public class LiveStreamingSanityCase1 extends TestCase implements
		RecordListener, StreamStateListener, TimerListener {

	private Service dvbservice = null;
	private boolean playbackStarted = false;
	private StreamManager streamManager = null;
	private XTVEventLocator xtvEventloc = null;
	private EPGServiceList dvbEpgServiceList = null;
	private ServiceListHelper serviceListHelper = null;
	private RecordHelper recordHelper = null;
	private Event event = null;
	private String testCaseName = null;
	private int pseudoNumberService = 1;
	private TimerManager timerManager = null;
	private static final int tenSecEventStartBuffer = 10 * 1000;
	private static final int fifteenSecForWaitTimeComplete = 15 * 1000;

	public boolean init(String id, TestCaseParam param) {
		testCaseName = "LiveStreamingSanityCase1";
		TestLog.debug("Inside [BookRecordingTestCase11][Init()]");

		try {
			int index = 0;
			recordHelper = new RecordHelper();
			serviceListHelper = new ServiceListHelper();
			dvbEpgServiceList = serviceListHelper
					.getServiceListWithAllServices();
			if ((dvbEpgServiceList != null) && (dvbEpgServiceList.size() > 0)) {
				TestLog.debug("[" + testCaseName
						+ "]dvbEpgServiceList size is : "
						+ dvbEpgServiceList.size());
				index = dvbEpgServiceList.findService(pseudoNumberService);
				TestLog.info("[" + testCaseName
						+ "][execute()] index value is : " + index);
				dvbservice = (DVBService) dvbEpgServiceList.get(index);
				TestLog.debug("[" + testCaseName
						+ "][execute()] service name : "
						+ dvbservice.getServiceName());
				streamManager = StreamManager.getInstance();
				streamManager.tune(dvbservice.getServiceLocator());
				stall(LiveStreamingServerSuite.WAIT_FOR_STREAM_CHANGE);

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
			TestLog.debug("[" + testCaseName
					+ "][init()] Exception Caught:InvalidServiceException"
					+ e.getMessage());
		}
		return true;
	}

	public void execute() {
		TestLog.debug("Inside [BookRecordingTestCase11][execute()]");

		try {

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
					+ "][execute()] Size of Event List is = "
					+ eventList.size());

			if (eventList != null && eventList.size() > 0) {
				event = (Event) recordHelper.getCurrentEvent(eventList);
				if (null != event) {
					TestLog.debug("[" + testCaseName
							+ "][execute()] Event name = "
							+ event.getEventName());
				}
				recordHelper.registerRecordListener(this, null);
				recordHelper.deleteAllRecords();
				recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
				stall(LiveStreamingServerSuite.WAIT_FOR_NOTIFICATION_60_SECONDS);
			} else {
				TestLog.debug("["
						+ testCaseName
						+ "][execute()] Event list not puplated for the service ");

			}
		} catch (InvalidParameterException e) {
			TestLog.debug("[" + testCaseName
					+ "][execute()] Exception Caught:InvalidParameterException"
					+ e.getMessage());
		} catch (NoSuchElementException e) {
			TestLog.debug("[" + testCaseName
					+ "][execute()] Exception Caught:NoSuchElementException"
					+ e.getMessage());
		} catch (InvalidEventFilterException e) {
			TestLog.debug("["
					+ testCaseName
					+ "][execute()] Exception Caught:InvalidEventFilterException"
					+ e.getMessage());
		} catch (BookingException e) {
			TestLog.debug("[" + testCaseName
					+ "][execute()] Exception Caught: BookingException"
					+ e.getMessage());
		} catch (Exception e) {
			TestLog.debug("[" + testCaseName + "][execute()] Exception Caught:"
					+ e.getMessage());
		}
	}

	private void startPlayback() {
		TestLog.info(" Inside [BookRecordingTestCase11][startPlayback()] ");
		xtvEventloc = recordHelper.getRecordedEventLocator();
		try {
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.info("[BookRecordingTestCase11][startPlayback()] registering the streamStateListener");
			streamManager.playback(xtvEventloc,
					PlaybackConfig.PLAYBACK_OFFSET_START);

			stall(LiveStreamingServerSuite.WAIT_FOR_STREAM_CHANGE);
		} catch (InvalidParameterException e) {
			TestLog.debug("[" + testCaseName
					+ "][startPlayback()] InvalidParameterException"
					+ e.getMessageId());
			e.printStackTrace();
			setResult(FAIL);
		} catch (StreamException e) {
			TestLog.debug("[" + testCaseName
					+ "][startPlayback()] StreamException" + e.getMessageId());
			e.printStackTrace();
			setResult(FAIL);
		} catch (Exception e) {
			TestLog.debug("[" + testCaseName
					+ "][startPlayback()] Geneal Exception" + e.getMessage());
			setResult(FAIL);
		}

	}

	public void streamStateChanged(final int streamType, final int newState) {

		TestLog.debug("[" + testCaseName
				+ "][streamStateChanged()] Callback for streamstateChanged");
		TestLog.debug("StreamType : " + streamType + "and NewState : "
				+ newState);
		if (newState == StreamStateListener.STREAM_STARTED
				&& streamType == StreamType.PLAYBACK) {
			TestLog.debug("["
					+ testCaseName
					+ "][streamStateChanged() Stream state notification recieved for playback");
			try {
				Stream stream = streamManager.getStream();
				playbackStarted = true;

				/*
				 * stop the current decoding stream
				 */
				stream.stop();
				stall(0);
			} catch (Exception e) {
				e.printStackTrace();
			}

		} else {
			TestLog.debug("[" + testCaseName
					+ "][streamStateChanged() Ignore otification");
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
			TestLog.debug("[" + testCaseName
					+ "][recordNotification] In side record started ");
			if(LiveStreamingServerSuite.getEventStartWaitTime(event) >= 0) {
				timerManager = TimerManager.getInstace();
				try {
					timerManager
						.registerTimerListener(this);
				} catch (InvalidParameterException e) {
					TestLog.debug("[" + testCaseName
							+ "][startPlayback()] InvalidParameterException" + e.getMessageId());
				}
				TestLog.info("TimerListener is registered");
				//starting timer for event to start.
				stall(LiveStreamingServerSuite.getEventStartWaitTime(event) + fifteenSecForWaitTimeComplete);
	    		timerManager
	    			.setWaitTime(LiveStreamingServerSuite.getEventStartWaitTime(event) + tenSecEventStartBuffer);
			} else {
				startPlayback();
			}
			break;
		default:
			TestLog.debug("[" + testCaseName
					+ "][recordNotification] Ignored notification");
			break;

		}
	}

	public void unInit() {
		TestLog.debug(" Inside uninit BookRecordingTestCase11. ");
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
		if(timerManager != null)
			timerManager.deRegisterTimerListener(this);
		/* Set result PASS or FAIL */
		if (playbackStarted) {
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
		streamManager = null;
		dvbservice = null;
		recordHelper = null;
		event = null;
		timerManager = null;
	}
	
	public void waitTimeComplete() {
		TestLog.debug(" Inside waitTimeComplete() "+testCaseName);
		startPlayback();
		TestLog.debug(" Leaving waitTimeComplete() "+testCaseName);
	}
}
