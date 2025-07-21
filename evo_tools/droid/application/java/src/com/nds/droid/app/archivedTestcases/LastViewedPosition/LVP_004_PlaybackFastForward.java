package com.nds.droid.app.testcases.LastViewedPosition;

import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamSpeedListener;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

public class LVP_004_PlaybackFastForward extends TestCase implements
		TimerListener, MetadataRequestListener, StreamStateListener,
		StreamSpeedListener {

	private StreamManager streamManager;
	private Stream stream = null;
	private MetadataRequest metadataRequest = null;
	private MetadataResponseEvent metadataResponse = null;
	private TimerManager timerManager = null;

	private int streamPosition = -1;
	private int fastForwardSpeed = 2000;

	private boolean isStreamStarted = false;
	private boolean isStreamFastForward = false;
	private boolean status = false;
	private boolean isTestCasePass;
	private boolean isStreamStoped;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[LVP_004_PlaybackFastForward][init()] Inside init()");

		streamManager = StreamManager.getInstance();

		if (LastViewedPositionSuite.xtvFirstEventLocator != null) {
			try {

				timerManager = new TimerManager();

				timerManager.registerTimerListener(this);

				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				TestLog
						.info("[LVP_004_PlaybackFastForward][init()] Listenr regitered");

				streamManager.playback(
						LastViewedPositionSuite.xtvFirstEventLocator, 0);

				stall(LastViewedPositionSuite.STALL_STREAM_PLAYBACK);
				status = true;
			} catch (InvalidParameterException e) {
				TestLog
						.info("[LVP_004_PlaybackFastForward][init()]InvalidParameterException while play back ");
			} catch (StreamException e) {
				TestLog
						.info("[LVP_004_PlaybackFastForward][init()] StreamException while play back "
								+ e.getMessageId());
			}
		} else {
			TestLog
					.info("[LVP_004_PlaybackFastForward][init()] no result from GSA");

		}
		TestLog.info("[LVP_004_PlaybackFastForward][init()] Exit from init()");
		return status;
	}

	public void execute() {
		TestLog
				.info("[LVP_004_PlaybackFastForward][execute()] Inside execute()");

		if (isStreamStoped) {

			metadataRequest = LastViewedPositionSuite
					.startMDMQueryForLastViewPosition(LastViewedPositionSuite.xtvFirstEventLocator,this);

		}

		if (isStreamStarted) {
			try {
				streamManager.getStream().stop();
			} catch (StreamException e) {
				TestLog
						.info("[LVP_004_PlaybackFastForward][excute()] StreamException : "
								+ e.getMessageId() + " : " + e.getMessage());
			}
			setResult(FAIL);
		}
		stall(LastViewedPositionSuite.STALL_MDMQuery);

		TestLog
				.info("[LVP_004_PlaybackFastForward][execute()] Exit from execute()");
	}

	public void unInit() {

		TestLog.info("[LVP_004_PlaybackFastForward][unInit()] Inside unInit()");

		if (isTestCasePass) {

			setResult(PASS);

		} else {

			setResult(FAIL);

		}
		LastViewedPositionSuite.destroyMDMSession(metadataRequest,
				metadataResponse);

		try {
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			streamManager.deRegisterListener(
					StreamListener.STREAM_SPEED_LISTENER, this);

			if (timerManager != null) {
				timerManager.deRegisterTimerListener(this);
			}

			System.gc();

		} catch (InvalidParameterException e) {
			TestLog
					.info("[LVP_004_PlaybackFastForward][unInit()] InvalidParameterException : "
							+ e.getMessageId() + " : " + e.getMessage());
		}

		streamManager = null;
		stream = null;
		metadataRequest = null;
		metadataResponse = null;
		timerManager = null;

		TestLog
				.info("[LVP_004_PlaybackFastForward][unInit()] Exit from unInit()");

	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog
				.info("[LVP_004_PlaybackFastForward][streamStateChanged()] Inside streamStateChanged()");

		TestLog
				.info("[LVP_004_PlaybackFastForward][streamStateChanged()] StreamType : "
						+ streamType + "and NewState : " + newState);

		if (StreamType.PLAYBACK == streamType) {

			if (newState == StreamStateListener.STREAM_STARTED) {
				isStreamStarted = true;

				timerManager
						.setWaitTime(LastViewedPositionSuite.TIMER_WAIT_TIME);
				stall(LastViewedPositionSuite.STALL_STREAM_PLAYBACK);

			} else if (newState == StreamStateListener.STREAM_STOPPED) {

				isStreamStarted = false;
				isStreamStoped = true;

			}

		} else {
			TestLog
					.info("[LVP_004_PlaybackFastForward][streamStateChanged()] PlayBack failed");
		}

		TestLog
				.info("[LVP_004_PlaybackFastForward][streamStateChanged()] Exit from streamStateChanged()");

	}

	public void notifyMetadataResponse(MetadataResponseEvent statusEvent) {
		TestLog
				.info("[LVP_004_PlaybackFastForward][notifyMetadataResponse()] Inside notifyMetadataResponse()");

		TestLog
				.info("[LVP_004_PlaybackFastForward][notifyMetadataResponse()] statusEvent: "
						+ statusEvent);
		metadataResponse = statusEvent;

		if (LastViewedPositionSuite
				.compareLVP(metadataResponse, streamPosition)) {
			isTestCasePass = true;
		} else {
			isTestCasePass = false;
		}

		stall(LastViewedPositionSuite.STALL_CLEAR);
		LastViewedPositionSuite.destroyMDMSession(metadataRequest,
				metadataResponse);
		
		TestLog
				.info("[LVP_004_PlaybackFastForward][notifyMetadataResponse()] Exit from notifyMetadataResponse()");
	}

	public void streamSpeedChanged(int streamType, int newSpeed) {
		TestLog
				.info("[LVP_004_PlaybackFastForward][streamSpeedChanged()] Inside streamSpeedChanged()");
		TestLog
				.info("[LVP_004_PlaybackFastForward][streamSpeedChanged()] Stream Type "
						+ streamType + "Current speed set " + newSpeed);

		if (streamType == StreamType.PLAYBACK && newSpeed == fastForwardSpeed) {
			isStreamFastForward = true;

			try {

				streamPosition = stream.getPosition();
				stream.stop();
				stall(LastViewedPositionSuite.STALL_STREAM_STOP);

			} catch (StreamException e) {
				TestLog
						.info("[LVP_004_PlaybackFastForward][execute()] StreamException : "
								+ e.getMessageId() + " : " + e.getMessage());
			}

		} else {
			TestLog
					.info("[LVP_004_PlaybackFastForward][streamSpeedChanged()] The speed set and speed retirved does not match");
		}
		TestLog
				.info("[LVP_004_PlaybackFastForward][streamSpeedChanged()] Exit from streamSpeedChanged()");
	}

	public void waitTimeComplete() {

		try {

			streamManager.registerListener(
					StreamListener.STREAM_SPEED_LISTENER, this);

			stream = streamManager.getStream();
			stream.setSpeed(fastForwardSpeed);

		} catch (StreamException e) {
			TestLog
					.info("[LVP_004_PlaybackFastForward][streamStateChanged()] StreamException : "
							+ e.getMessageId() + " : " + e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog
					.info("[LVP_004_PlaybackFastForward][streamStateChanged()] InvalidParameterException : "
							+ e.getMessageId() + " : " + e.getMessage());
		}

	}

}