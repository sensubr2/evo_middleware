/*****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name           			: NDS  Core Engine DROID
 *  Task/Module Name   				: XTVPlayback
 *  File Name               		: XTVPlaybackTestcase1 
 *  Author                  		: heerawanthik
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.XTVPlayback;

import java.util.NoSuchElementException;

import com.nds.core.epg.xtvsi.XTVManagerImpl;
import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.MessageDetails;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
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
import com.nds.epg.si.service.ServiceNotFoundException;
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

/* Record an event, stop recording, change channel and view the recorded event, 
 * check whether viewed
 * 
 *  STEPS
 *  Start an event recording
 *  Stop the recording 
 *  Change the channel and view the recorded event
 *  
 *  */

public class XTVPlaybackTestcase1 extends TestCase implements RecordListener,
		StreamStateListener {

	private RecordHelper recordHelper;
	private XTVEvent xtvEvent;
	private boolean recordStarted = false;
	private boolean recordStopped;
	private int waitForOperationCompleted;
	private EventListHelper eventListHelper = new EventListHelper();
	private boolean isRecordOperationSucess;
	private DVBEvent eventToBeRecorded;
	private boolean isViewedStatusRecieved;
	ServiceSelector serviceSelector = new ServiceSelector();
	TestCaseParam tcp = null;

	public boolean init(String sequenceId, TestCaseParam param) {

		try {
			// Start a recording
			recordHelper = new RecordHelper();
			TestLog.info("Deleted all recordings");
			recordHelper.deleteAllRecords();
			DVBEventList currentEventList = EventListHelper.generateEventList();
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
					TestLog.info("XTV Event for booked program ");
					isRecordOperationSucess = true;
					stall(waitForOperationCompleted);
				} else {
					TestLog.info("Failed to book event");
				}
			}
		} catch (IllegalArgumentException e) {
			TestLog.info("[XTVPlaybackTestcase1][init]IllegalArgumentException" + e.getMessage());
			isRecordOperationSucess=false;
		} catch (InvalidParameterException e) {
			TestLog.info("[XTVPlaybackTestcase1][init]Exception Caught:InvalidParameterException "
					+ e.getMessageId());
			isRecordOperationSucess=false;
		} catch (BookingException e) {
			TestLog.info("[XTVPlaybackTestcase1][init]Exception Caught:BookingException "
					+ e.getMessageId());
			isRecordOperationSucess=false;
		} catch (NoSuchElementException e) {
			TestLog.info("[XTVPlaybackTestcase1][init]Exception Caught:NoSuchElementException "
					+ e.getMessage());
			isRecordOperationSucess=false;
			setResult(FAIL);
		} catch (InvalidEventFilterException e) {
			TestLog.info("[XTVPlaybackTestcase1][init]Exception Caught:InvalidEventFilterException "
					+ e.getMessageId());
			isRecordOperationSucess=false;
			setResult(FAIL);
		} catch (Exception e) {
			TestLog.info("[XTVPlaybackTestcase1][init]Exception Caught:"
					+ e.getMessage());
			isRecordOperationSucess=false;
			setResult(FAIL);
		}

		return isRecordOperationSucess;

	}

	public void execute() {

		TestLog.info("Inside execute");
		recordStarted = eventListHelper.isRecordStarted();
		if (recordStarted) {

			if (xtvEvent == null) {
				xtvEvent = eventListHelper.getCurrentRecordedEvent();
			}

			try {
				recordHelper.registerRecordListener(this, null);
				recordHelper.cancelXTVEvent(xtvEvent,
						CancelOption.USER_RECORD_SUSPEND); // Stop the recording
				stall(EventListHelper.WAIT_FOR_CHANGE);
				/* tune to another channel */
				serviceSelector.tuneToChannel(ParameterExtractor
						.getIntParamValue(tcp, "Service2"));
			} catch (InvalidParameterException e) {
				TestLog.info("[XTVPlaybackTestcase1][execute]Err: InvalidParameterException"
						+ e.getMessage() + e.getMessageId());
				setResult(FAIL);
			} catch (StreamException e) {
				TestLog.info("[XTVPlaybackTestcase1][execute]Err: StreamException"
						+ e.getMessage() + e.getMessageId());
			} catch (InvalidLocatorException e) {
				TestLog.info("[XTVPlaybackTestcase1][execute]Err: InvalidLocatorException"
						+ e.getMessage() + e.getMessageId());
			} catch (ServiceNotFoundException e) {
				TestLog.info("[XTVPlaybackTestcase1][execute]Err: ServiceNotFoundException"
						+ e.getMessage() + e.getMessageId());
			}
		} else {
			TestLog.info("Record not started");
			if (eventListHelper.isError()) {
				MessageDetails messageDetails = eventListHelper
						.getErrorDetails();
				TestLog.info("Message ID" + messageDetails.getId() + "Message "
						+ messageDetails.getMessage());
			} else {
				TestLog.info("No error details found");
			}
		}

	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		TestLog.info("Got record notification : " + type);

		if ((type == RecordNotificationType.RECORD_STOPED) && recordStarted
				&& !recordStopped) {
			TestLog.info("RECORD_STOPED");
			recordStopped = true;

			XTVEventLocator xtvEventLocator = recordHelper
					.getRecordedEventLocator();
			TestLog.info("Got recorded eventlocator : " + xtvEventLocator);
			if (xtvEventLocator != null) {
				try {
					XTVEvent event = (XTVEvent) XTVManagerImpl.getInstance()
							.getXTVEvent(xtvEventLocator);

					StreamManager.getInstance().registerListener(
							StreamListener.STREAM_STATE_LISTENER, this);
					try {
						StreamManager.getInstance().playback(
								(XTVEventLocator) event.getEventLocator(), // Play the recorded event
								StreamPositionOrigin.BEGINING);
						stall(EventListHelper.WAIT_FOR_CHANGE);
					} catch (StreamException e) {
						TestLog.info("StreamException : " + e.getMessageId());
						setResult(FAIL);
					}
					recordHelper.deRegisterRecordListener(this, null);
				} catch (InvalidParameterException e) {
					TestLog.info("[XTVPlaybackTestcase1][recordNotification]InvalidParameterException : "
							+ e.getMessageId());
					setResult(FAIL);
				} catch (InvalidLocatorException e) {
					TestLog.info("[XTVPlaybackTestcase1][recordNotification]InvalidLocatorException : "
							+ e.getMessageId());
					setResult(FAIL);
				} catch (BookingException e) {
					TestLog.info("[XTVPlaybackTestcase1][recordNotification]BookingException : "
							+ e.getMessageId());
					setResult(FAIL);
				}

			}

		}

	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("Stream state changed");

		if (StreamType.PLAYBACK == streamType && newState == STREAM_STARTED) {

			TestLog.info("XTVEvent playback started");

			try {
				Event event = StreamManager.getInstance().getStream()
						.getCurrentDecoderEvent();

				if (((XTVEvent) event).getEventViewedStatus() == true) {
					isViewedStatusRecieved = true;
					waitForOperationCompleted = eventListHelper
							.performSuceesfulTune();
					stall(waitForOperationCompleted);
				} else {
					TestLog.info("XTVEvent viewed status is false");
					setResult(FAIL);
					stall(0);
				}
				StreamManager.getInstance().deRegisterListener(
						StreamListener.STREAM_STATE_LISTENER, this);
			} catch (BookingException e) {
				TestLog.info("[XTVPlaybackTestcase1][streamStateChanged]BookingException : "
						+ e.getMessageId());
				setResult(FAIL);

			} catch (StreamException e) {
				TestLog.info("[XTVPlaybackTestcase1][streamStateChanged]StreamException : "
						+ e.getMessageId());
				setResult(FAIL);
			} catch (InvalidParameterException e) {
				TestLog.info("[XTVPlaybackTestcase1][streamStateChanged]Err: InvalidParameterException"
						+ e.getMessage() + e.getMessageId());
				setResult(FAIL);

			}

		}

	}

	public void unInit() {
		TestLog.info("Inside uninit");

		if (isViewedStatusRecieved && eventListHelper.isTuneSucess()) {
			setResult(PASS);
		} else {
			TestLog.info("ERROR: Failed to recieve the required notification STREAM CHANGED"
					+ isViewedStatusRecieved
					+ "Tune status "
					+ eventListHelper.isTuneSucess());

			if (!recordStopped) {
				try {
					eventListHelper.clearRecordings();
					recordHelper.deRegisterRecordListener(this, null);
				} catch (InvalidParameterException e) {
					TestLog.info("[XTVPlaybackTestcase1][unInit]Err: InvalidParameterException"
							+ e.getMessage() + e.getMessageId());
					setResult(FAIL);

				}
			}
		}

		try {
			eventListHelper.clearRecordings();
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog.info("[XTVPlaybackTestcase1][unInit]InvalidParameterException in uninit "
					+ e.getMessageId());
		} catch (BookingException e) {
			TestLog.info("[XTVPlaybackTestcase1][unInit]BookingException in uninit "
					+ e.getMessageId());
		}

		recordHelper = null;
		xtvEvent = null;

	}
}
