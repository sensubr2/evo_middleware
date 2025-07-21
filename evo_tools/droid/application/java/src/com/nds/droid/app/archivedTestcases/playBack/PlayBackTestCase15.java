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
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.stream.PlaybackConfig;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamPositionListener;
import com.nds.epg.stream.StreamPositionOrigin;
import com.nds.epg.stream.StreamSpeedListener;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

/* Record an event, stop recording, play event, check for stream position end */

public class PlayBackTestCase15 extends TestCase implements RecordListener,
		StreamStateListener, StreamPositionListener, StreamSpeedListener {

	private RecordHelper recordHelper;
	private XTVEvent xtvEvent;
	private TestCaseParam tcp;
	private boolean streamStarted = false;
	private boolean recordStarted = false;
	private boolean recordStopped = false;
	private int waitForOperationCompleted;
	private EventListHelper eventListHelper = new EventListHelper();
	private boolean isRequiredPositionReached;
	private boolean isSpeedMatch;
	private int speedToBeSet;

	public boolean init(String sequenceId, TestCaseParam param) {
		tcp = param;
		boolean isRecordOperationSucess = false;
		TestLog.debug("Inside init");
		recordHelper = new RecordHelper();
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
			try {
				recordHelper.registerRecordListener(this, null);
				recordHelper.cancelXTVEvent(xtvEvent,
						CancelOption.USER_RECORD_SUSPEND);
			} catch (InvalidParameterException e) {
				TestLog.info("Err: InvalidParameterException" + e.getMessage()
						+ e.getMessageId());
				setResult(FAIL);
			}
			stall(EventListHelper.WAIT_FOR_CHANGE);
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

			try {
				StreamManager.getInstance().registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				TestLog.debug("Registered STREAM_STATE_LISTENER");
				PlaybackConfig playBackConfig = PlaybackConfig
						.getPlaybackConfig();
				playBackConfig
						.setPosition(PlaybackConfig.PLAYBACK_OFFSET_START);
				TestLog.debug("SetPosition PLAYBACK_OFFSET_START");
				XTVEventLocator xtvEventLocator = recordHelper
						.getRecordedEventLocator();
				TestLog.debug("Got recorded eventlocator : " + xtvEventLocator);
				if (xtvEventLocator != null) {
					StreamManager.getInstance().playback(xtvEventLocator,
							playBackConfig);
					TestLog.debug("Playback called");
					stall(EventListHelper.WAIT_FOR_CHANGE);
				}
				recordHelper.deRegisterRecordListener(this, null);
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException" + e.getMessageId());
				setResult(FAIL);
			} catch (StreamException e) {
				TestLog.debug("StreamException" + e.getMessageId());
				setResult(FAIL);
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
				StreamManager.getInstance().registerListener(
						StreamListener.STREAM_POSITION_LISTENER, this);
				TestLog.debug("Registered STREAM_POSITION_LISTENER");
				streamStarted = true;
				speedToBeSet = ParameterExtractor
						.getIntParamValue(tcp, "speed");
				StreamManager.getInstance().registerListener(
						StreamListener.STREAM_SPEED_LISTENER, this);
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
		} else {
			TestLog.debug("No STREAM_STARTED callBack : TestCase Failed");
			setResult(FAIL);
		}

	}

	public void streamPositionChanged(int positionOrigin, int positionOffset) {
		TestLog.debug("Inside Stream position changed");
		TestLog.debug("position origin : " + positionOrigin
				+ " and position offset : " + positionOffset);

		if (positionOrigin == StreamPositionOrigin.END) {
			TestLog.debug("Stream positon END : Testcase passed");
			isRequiredPositionReached = true;
			if (isSpeedMatch && !eventListHelper.isTuneSucess()) {
				waitForOperationCompleted = eventListHelper
						.performSuceesfulTune();
				stall(waitForOperationCompleted);
			}
			try {
				StreamManager.getInstance().deRegisterListener(
						StreamListener.STREAM_POSITION_LISTENER, this);
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException in uninit "
						+ e.getMessageId());
				setResult(FAIL);
			}

		} else {
			TestLog.debug("Stream position is : " + positionOrigin);
			setResult(FAIL);
		}
	}

	public void streamSpeedChanged(int streamType, int newSpeed) {
		TestLog.debug("Stream Type " + streamType + "Current speed set "
				+ newSpeed);

		if (streamType == StreamType.PLAYBACK && newSpeed == speedToBeSet) {
			isSpeedMatch = true;
			if (isRequiredPositionReached && !eventListHelper.isTuneSucess()) {
				waitForOperationCompleted = eventListHelper
						.performSuceesfulTune();
			}
			try {
				StreamManager.getInstance().deRegisterListener(
						STREAM_SPEED_LISTENER, this);
			} catch (InvalidParameterException e) {
				TestLog.info("Err: InvalidParameterException" + e.getMessage()
						+ e.getMessageId());
				setResult(FAIL);
			}
		} else {
			TestLog.debug("The speed set and speed retirved does not match");
		}
	}

	public void unInit() {
		TestLog.debug("Inside uninit");

		if (eventListHelper.isTuneSucess() && isSpeedMatch
				&& isRequiredPositionReached) {
			setResult(PASS);
		} else {
			setResult(FAIL);
			TestLog
					.debug("ERROR: Failed to recieve the required notification STREAM CHANGED"
							+ isRequiredPositionReached
							+ " TUNE"
							+ eventListHelper.isTuneSucess());
			try {
				StreamManager.getInstance().deRegisterListener(
						STREAM_STATE_LISTENER, this);
				StreamManager.getInstance().deRegisterListener(
						STREAM_SPEED_LISTENER, this);
				StreamManager.getInstance().deRegisterListener(
						STREAM_POSITION_LISTENER, this);
				if (!recordStopped) {
					recordHelper.deRegisterRecordListener(this, null);
				}
			} catch (InvalidParameterException e) {
				TestLog.info("Err: InvalidParameterException" + e.getMessage()
						+ e.getMessageId());
				setResult(FAIL);
			}
		}
		recordHelper = null;
		xtvEvent = null;
		tcp = null;
		eventListHelper = null;
	}

}
