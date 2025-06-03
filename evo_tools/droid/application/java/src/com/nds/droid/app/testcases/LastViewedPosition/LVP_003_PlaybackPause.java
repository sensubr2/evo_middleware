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

public class LVP_003_PlaybackPause extends TestCase implements TimerListener,
		MetadataRequestListener, StreamStateListener, StreamSpeedListener {

	private StreamManager streamManager = null;
	private Stream stream = null;
	private MetadataRequest metadataRequest = null;
	private MetadataResponseEvent metadataResponse = null;
	private TimerManager timerManager = null;

	private int streamPosition = -1;

	private boolean isStreamStarted = false;
	private boolean isStreamPaused = false;
	private boolean status = false;

	private boolean isTestCasePass = false;
	private boolean isStreamStoped;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[LVP_003_PlaybackPause][init()] Inside init()");

		streamManager = StreamManager.getInstance();

		if (LastViewedPositionSuite.xtvFirstEventLocator != null) {
			try {

				timerManager = new TimerManager();

				timerManager.registerTimerListener(this);

				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				TestLog
						.info("[LVP_003_PlaybackPause][init()] Listenr regitered");

				streamManager.playback(
						LastViewedPositionSuite.xtvFirstEventLocator, 0);

				stall(LastViewedPositionSuite.STALL_STREAM_PLAYBACK);
				status = true;
			} catch (InvalidParameterException e) {
				TestLog
						.info("[LVP_003_PlaybackPause][init()]InvalidParameterException while play back ");
			} catch (StreamException e) {
				TestLog
						.info("[LVP_003_PlaybackPause][init()] StreamException while play back "
								+ e.getMessageId());
			}
		} else {
			TestLog.info("[LVP_003_PlaybackPause][init()] no result from GSA");

		}
		TestLog.info("[LVP_003_PlaybackPause][init()] Exit from init()");
		return status;
	}

	public void execute() {
		TestLog.info("[LVP_003_PlaybackPause][execute()] Inside execute()");

		if (isStreamStoped) {

			metadataRequest = LastViewedPositionSuite
					.startMDMQueryForLastViewPosition(LastViewedPositionSuite.xtvFirstEventLocator,this);

		}
		if (isStreamStarted) {
			try {
				streamManager.getStream().stop();
			} catch (StreamException e) {
				TestLog
						.info("[LVP_003_PlaybackPause][execute()] StreamException : "
								+ e.getMessageId() + " : " + e.getMessage());
			}
			setResult(FAIL);
		}

		stall(LastViewedPositionSuite.STALL_MDMQuery);

		TestLog.info("[LVP_003_PlaybackPause][execute()] Exit from execute()");
	}

	public void unInit() {

		TestLog.info("[LVP_003_PlaybackPause][unInit()] Inside unInit()");

		if (isTestCasePass) {

			setResult(PASS);

		} else {

			setResult(FAIL);

		}
		

		stall(LastViewedPositionSuite.STALL_MDMSESSIONDESTROY);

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
					.info("[LVP_003_PlaybackPause][unInit()] InvalidParameterException : "
							+ e.getMessageId() + " : " + e.getMessage());
		}

		streamManager = null;
		stream = null;
		metadataRequest = null;
		metadataResponse = null;
		timerManager = null;

		TestLog.info("[LVP_003_PlaybackPause][unInit()] Exit from unInit()");

	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog
				.info("[LVP_003_PlaybackPause][streamStateChanged()] Inside streamStateChanged()");

		TestLog
				.info("[LVP_003_PlaybackPause][streamStateChanged()] StreamType : "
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
					.info("[LVP_003_PlaybackPause][streamStateChanged()] PlayBack failed");
		}

		TestLog
				.info("[LVP_003_PlaybackPause][streamStateChanged()] Exit from streamStateChanged()");

	}

	public void notifyMetadataResponse(MetadataResponseEvent statusEvent) {
		TestLog
				.info("[LVP_003_PlaybackPause][notifyMetadataResponse()] Inside notifyMetadataResponse()");

		TestLog
				.info("[LVP_003_PlaybackPause][notifyMetadataResponse()] statusEvent: "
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
				.info("[LVP_003_PlaybackPause][notifyMetadataResponse()] Exit from notifyMetadataResponse()");
	}

	public void streamSpeedChanged(int streamType, int newSpeed) {

		TestLog
				.info("[LVP_003_PlaybackPause][streamSpeedChanged()] Inside streamSpeedChanged()");

		TestLog
				.info("[LVP_003_PlaybackPause][streamSpeedChanged()] Stream Type : "
						+ streamType + " New Speed : " + newSpeed);
		if ((streamType == StreamType.PLAYBACK) && (newSpeed == 0)) {
			isStreamPaused = true;
			try {

				streamPosition = stream.getPosition();
				stream.stop();
				stall(LastViewedPositionSuite.STALL_STREAM_STOP);

			} catch (StreamException e) {
				TestLog
						.info("[LVP_003_PlaybackPause][execute()] StreamException : "
								+ e.getMessageId() + " : " + e.getMessage());
			}
		}

		TestLog
				.info("[LVP_003_PlaybackPause][streamSpeedChanged()] Exit from streamSpeedChanged()");

	}

	public void waitTimeComplete() {

		try {
			streamManager.registerListener(
					StreamListener.STREAM_SPEED_LISTENER, this);
			stream = streamManager.getStream();
			stream.setSpeed(0);

			stall(LastViewedPositionSuite.STALL_WAIT_PAUSE);
		} catch (StreamException e) {
			TestLog
					.info("[LVP_003_PlaybackPause][waitTimeComplete()] StreamException : "
							+ e.getMessageId() + " : " + e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog
					.info("[LVP_003_PlaybackPause][waitTimeComplete()] InvalidParameterException : "
							+ e.getMessageId() + " : " + e.getMessage());
		}

	}

}