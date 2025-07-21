package com.nds.droid.app.testcases.playBack;

import java.util.NoSuchElementException;
import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.MessageDetails;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.stream.PlaybackConfig;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamSpeedListener;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

/* Currently recording event, playback, rewind and pause */

public class PlayBackTestCase10 extends TestCase implements
		StreamStateListener, StreamSpeedListener {

	private RecordHelper recordHelper;
	private XTVEvent xtvEvent;
	private PlaybackConfig playBackConfig;
	private TestCaseParam tcp;
	private boolean streamStarted = false;
	private boolean rewind = false;
	private boolean recordStarted = false;
	private EventListHelper eventListHelper = new EventListHelper();
	private boolean isPauseNotificationRecieved;
	private boolean isRecordOperationSucess;
	private int waitForOperationCompleted;
	private int speedToBeSet;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init");
		recordHelper = new RecordHelper();
		tcp = param;
		try {
			TestLog.debug("Deleted all recordings");
			recordHelper.deleteAllRecords();			
			DVBEventList currentEventList = EventListHelper.generateEventList();
			if (currentEventList != null && currentEventList.size() == 0) {
				waitForOperationCompleted = eventListHelper
						.tuneToChannelWithRecording(true);
				isRecordOperationSucess = true;
				stall(waitForOperationCompleted);
			} else {
				Event eventToBeRecorded = recordHelper.getCurrentEvent(currentEventList);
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
			setResult(FAIL);
		} catch (InvalidParameterException e) {
			TestLog.debug("Exception Caught:InvalidParameterException "
					+ e.getMessageId());
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog.debug("Exception Caught:BookingException "
					+ e.getMessageId());
			setResult(FAIL);
		} catch (NoSuchElementException e) {
			TestLog.debug("Exception Caught:NoSuchElementException "
					+ e.getMessage());
			setResult(FAIL);
		} catch (InvalidEventFilterException e) {
			TestLog.debug("Exception Caught:InvalidEventFilterException "
					+ e.getMessageId());
			setResult(FAIL);
		} catch (Exception e) {
			TestLog.debug("Exception Caught:" + e.getMessage());
			setResult(FAIL);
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

			playBackConfig = PlaybackConfig.getPlaybackConfig();

			playBackConfig.setPosition(PlaybackConfig.PLAYBACK_OFFSET_END);

			try {

				StreamManager.getInstance().registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				TestLog.debug("Registered STREAM_STATE_LISTENER");
				StreamManager.getInstance().playback(
						(XTVEventLocator) xtvEvent.getEventLocator(),
						playBackConfig);
				stall(EventListHelper.WAIT_FOR_CHANGE);

			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException" + e.getMessageId());
				e.printStackTrace();
				setResult(FAIL);
			} catch (StreamException e) {
				TestLog.debug("StreamException" + e.getMessageId());
				e.printStackTrace();
				setResult(FAIL);
			} catch (Exception e) {
				TestLog.debug("Geneal Exception" + e.getMessage());
				setResult(FAIL);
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

	public void streamStateChanged(int streamType, int newState) {

		TestLog.debug("Callback for streamstateChanged");
		TestLog.debug("StreamType : " + streamType + "and NewState : "
				+ newState);

		if ((newState == StreamStateListener.STREAM_STARTED) && !streamStarted
				&& StreamType.PLAYBACK == streamType) {
			try {
				streamStarted = true;
				StreamManager.getInstance().registerListener(
						StreamListener.STREAM_SPEED_LISTENER, this);
				TestLog.debug("Rewinding the event");
				speedToBeSet = ParameterExtractor
						.getIntParamValue(tcp, "speed");
				StreamManager.getInstance().getStream().setSpeed(speedToBeSet);
				stall(EventListHelper.WAIT_FOR_CHANGE);
				try {
					StreamManager.getInstance().deRegisterListener(
							StreamListener.STREAM_STATE_LISTENER, this);
				} catch (InvalidParameterException e) {
					TestLog.debug("InvalidParameterException in uninit "
							+ e.getMessageId());
					setResult(FAIL);
				}
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException " + e.getMessageId());
				setResult(FAIL);
			} catch (StreamException e) {
				TestLog.debug("StreamException " + e.getMessageId());
				setResult(FAIL);
			}
		}

		else {
			TestLog.debug("No STREAM_STARTED callBack : TestCase Failed");
			setResult(FAIL);
		}

	}

	public void streamSpeedChanged(int streamType, int newSpeed) {

		TestLog.debug("StreamSpeedChanged : streamtype : " + streamType
				+ "and new speed : " + newSpeed);
		if ((newSpeed == ParameterExtractor.getIntParamValue(tcp, "speed"))
				&& streamStarted && !rewind
				&& StreamType.PLAYBACK == streamType) {
			TestLog.debug("Xtv Event has been rewinded");
			rewind = true;
			try {
				StreamManager.getInstance().getStream().setSpeed(0);
				stall(EventListHelper.WAIT_FOR_CHANGE);
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException in uninit "
						+ e.getMessageId());
				setResult(FAIL);
			} catch (StreamException e) {
				TestLog.debug("StreamException in uninit " + e.getMessageId());
				setResult(FAIL);
			}
		}

		if ((newSpeed == 0) && rewind) {
			TestLog.debug("Event paused");
			isPauseNotificationRecieved = true;
			waitForOperationCompleted = eventListHelper.performSuceesfulTune();
			stall(waitForOperationCompleted);
			try {
				StreamManager.getInstance().deRegisterListener(
						StreamListener.STREAM_SPEED_LISTENER, this);
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException in uninit "
						+ e.getMessageId());
				setResult(FAIL);
			}
		} else {
			TestLog.debug("Event not paused : Testcase failed");
			setResult(FAIL);
		}
	}

	public void unInit() {

		TestLog.debug("Inside uninit");
		if (eventListHelper.isTuneSucess() && isPauseNotificationRecieved) {
			setResult(PASS);
		} else {
			setResult(FAIL);
			TestLog
					.debug("ERROR: Failed to recieve the required notification STREAM CHANGED"
							+ isPauseNotificationRecieved
							+ " TUNE"
							+ eventListHelper.isTuneSucess());
			try {
				StreamManager.getInstance().deRegisterListener(
						STREAM_STATE_LISTENER, this);
				StreamManager.getInstance().deRegisterListener(
						STREAM_SPEED_LISTENER, this);
			} catch (InvalidParameterException e) {
				TestLog.info("Err: InvalidParameterException" + e.getMessage()
						+ e.getMessageId());
				setResult(FAIL);
			}
		}
		recordHelper = null;
		xtvEvent = null;
		playBackConfig = null;
		tcp = null;
		eventListHelper = null;
	}

}
