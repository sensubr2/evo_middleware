/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   com.nds.droid.app.testcases.reviewBuffer
 *  File Name               :   PlaybackTestcase41.java
 *  Author                  :   Alok R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.playBack;

import java.util.NoSuchElementException;

import com.nds.core.epg.xtvsi.XTVManagerImpl;
import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.MessageDetails;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamPositionOrigin;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

/* Record an event, stop recording, do not view it completely, check whether fully viewed */

public class PlayBackTestCase41 extends TestCase implements RecordListener,
		StreamStateListener {

	private RecordHelper recordHelper;
	private XTVEvent xtvEvent;
	private boolean recordStarted = false;
	private boolean recordStopped;
	private boolean playBackStarted;
	private int waitForOperationCompleted;
	private EventListHelper eventListHelper = new EventListHelper();
	private boolean isRecordOperationSucess;
	private DVBEvent eventToBeRecorded;
	private boolean isFullViewedNotificationRecieved;

	public boolean init(String sequenceId, TestCaseParam param) {

		try {
			recordHelper = new RecordHelper();
			TestLog.debug("Deleted all recordings");
			recordHelper.deleteAllRecords();
			DVBEventList currentEventList = EventListHelper.generateEventList();
			/* if Event list size is empty,Tune to 101 service and wait for event information */
			if (currentEventList != null && currentEventList.size() == 0) {
				waitForOperationCompleted = eventListHelper
						.tuneToChannelWithRecording(true);
				isRecordOperationSucess = true;
				stall(waitForOperationCompleted);
			} else {
				eventToBeRecorded = (DVBEvent) currentEventList.elementAt(0);
				waitForOperationCompleted = eventListHelper
						.addEventForRecordings(eventToBeRecorded);
				xtvEvent = eventListHelper.getCurrentRecordedEvent();
				if (null != xtvEvent) {
					TestLog.debug("XTV Event for booked program ");
					isRecordOperationSucess = true;
					stall(waitForOperationCompleted);
				} else {
					TestLog.debug("Failed to book event");
				}
			}

		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException");
		} catch (InvalidParameterException e) {
			TestLog.debug("Exception Caught:InvalidParameterException "
					+ e.getMessageId());
		} catch (BookingException e) {
			TestLog.debug("Exception Caught:BookingException "
					+ e.getMessageId());
		} catch (NoSuchElementException e) {
			TestLog.debug("Exception Caught:NoSuchElementException "
					+ e.getMessage());
			
		} catch (InvalidEventFilterException e) {
			TestLog.debug("Exception Caught:InvalidEventFilterException "
					+ e.getMessageId());
			
		} catch (Exception e) {
			TestLog.debug("Exception Caught:" + e.getMessage());
			
		}

		return isRecordOperationSucess;

	}

	public void execute() {

		TestLog.debug("Inside execute");

		recordStarted = eventListHelper.isRecordStarted();
		if (recordStarted) {

			if (xtvEvent == null) {
				xtvEvent = eventListHelper.getCurrentRecordedEvent();
			}

			try {
				recordHelper.registerRecordListener(this, null);
				recordHelper.cancelXTVEvent(xtvEvent,
						CancelOption.USER_RECORD_SUSPEND);
				/* 15 seconds delay */
				stall(EventListHelper.WAIT_FOR_CHANGE);
			} catch (InvalidParameterException e) {
				TestLog.info("Err: InvalidParameterException" + e.getMessage()
						+ e.getMessageId());
				
			}
		} else {
			TestLog.debug("Record not started");
			if (eventListHelper.isError()) {
				MessageDetails messageDetails = eventListHelper
						.getErrorDetails();
				TestLog.debug("Message ID" + messageDetails.getId()
						+ "Message " + messageDetails.getMessage());
			} else {
				TestLog.debug("No error details found");
			}
		}

	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		TestLog.debug("Got record notification : " + type);

		if ((type == RecordNotificationType.RECORD_STOPED) && recordStarted
				&& !recordStopped) {
			TestLog.debug("RECORD_STOPED");
			recordStopped = true;
			XTVEventLocator xtvEventLocator = recordHelper
					.getRecordedEventLocator();
			stall(EventListHelper.WAIT_FOR_NOTIFICATION_60_SECONDS);
			TestLog.debug("Got recorded eventlocator : " + xtvEventLocator);
			if (xtvEventLocator != null) {
				try {
					XTVEvent event = (XTVEvent) XTVManagerImpl.getInstance()
							.getXTVEvent(xtvEventLocator);

					StreamManager.getInstance().registerListener(
							StreamListener.STREAM_STATE_LISTENER, this);
					try {
						StreamManager.getInstance().playback(
								(XTVEventLocator) event.getEventLocator(),
								StreamPositionOrigin.BEGINING);
						playBackStarted = true;
						/* 15 seconds delay */
						stall(EventListHelper.WAIT_FOR_CHANGE);
					} catch (StreamException e) {
						TestLog.debug("StreamException : " + e.getMessageId());
						
					}
				} catch (InvalidParameterException e) {
					TestLog.debug("InvalidParameterException : "
							+ e.getMessageId());
					
				} catch (InvalidLocatorException e) {
					TestLog.debug("InvalidLocatorException : "
							+ e.getMessageId());
					
				} catch (BookingException e) {
					TestLog.debug("BookingException : " + e.getMessageId());
					
				}

			}

		}

	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.debug("Stream state changed");

		if (StreamType.PLAYBACK == streamType && newState == STREAM_STARTED) {
			TestLog.debug("XTVEvent playback started");

			try {
				Event event = StreamManager.getInstance().getStream()
						.getCurrentDecoderEvent();

				TestLog.info("[PlayBackTestCase41] [streamStateChanged] "
						+ ((XTVEvent) event).isFullyViewed());

				if (((XTVEvent) event).isFullyViewed() == false) {
					isFullViewedNotificationRecieved = true;
					waitForOperationCompleted = eventListHelper
							.performSuceesfulTune();
					stall(waitForOperationCompleted);
					StreamManager.getInstance().deRegisterListener(
							StreamListener.STREAM_STATE_LISTENER, this);
				} else {
					TestLog
							.debug("XTVEvent not fully viewed : Testcase passed");
					
				}
			} catch (StreamException e) {
				TestLog.debug("StreamException : " + e.getMessageId());
				
			} catch (InvalidParameterException e) {
				TestLog.info("Err: InvalidParameterException" + e.getMessage()
						+ e.getMessageId());
				

			}

		}

	}

	public void unInit() {
		TestLog.debug("Inside uninit");

		if (isFullViewedNotificationRecieved && eventListHelper.isTuneSucess()) {
			setResult(PASS);
		} else {
			setResult(FAIL);
			TestLog
					.debug("ERROR: Failed to recieve the required notification STREAM CHANGED"
							+ isFullViewedNotificationRecieved
							+ "Tune status "
							+ eventListHelper.isTuneSucess());

			if (!recordStopped) {
				try {
					eventListHelper.clearRecordings();
					recordHelper.deRegisterRecordListener(this, null);
				} catch (InvalidParameterException e) {
					TestLog.info("Err: InvalidParameterException"
							+ e.getMessage() + e.getMessageId());
					

				}
			}
		}

		try {
			eventListHelper.clearRecordings();
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException in uninit "
					+ e.getMessageId());
		} catch (BookingException e) {
			TestLog.debug("BookingException in uninit " + e.getMessageId());
		}

		recordHelper = null;
		xtvEvent = null;

	}

}
