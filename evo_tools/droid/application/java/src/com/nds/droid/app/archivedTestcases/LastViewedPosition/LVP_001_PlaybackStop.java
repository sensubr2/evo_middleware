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
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

public class LVP_001_PlaybackStop extends TestCase implements TimerListener,
		StreamStateListener, MetadataRequestListener {

	private StreamManager streamManager;
	private Stream stream = null;
	private MetadataRequest metadataRequest = null;
	private MetadataResponseEvent metadataResponse = null;
	private TimerManager timerManager = null;

	private int streamPosition = -1;
	

	private boolean isStreamStarted;
	private boolean status;
	private boolean isTestCasePass;
	private boolean isStreamStopeed;
	private boolean isStreamStoped;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[LVP_001_PlaybackStop][init()] Inside init()");

		streamManager = StreamManager.getInstance();

		if (LastViewedPositionSuite.xtvFirstEventLocator != null) {
			try {

				timerManager = new TimerManager();

				timerManager.registerTimerListener(this);

				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				TestLog
						.info("[LVP_001_PlaybackStop][init()] Listenr regitered");

				streamManager.playback(
						LastViewedPositionSuite.xtvFirstEventLocator, 0);

				stall(LastViewedPositionSuite.STALL_STREAM_PLAYBACK);
				status = true;
			} catch (InvalidParameterException e) {
				TestLog
						.info("[LVP_001_PlaybackStop][init()]InvalidParameterException while play back ");
			} catch (StreamException e) {
				TestLog
						.info("[LVP_001_PlaybackStop][init()] StreamException while play back "
								+ e.getMessageId());
			}
		} else {
			TestLog.info("[LVP_001_PlaybackStop][init()] no result from GSA");

		}
		TestLog.info("[LVP_001_PlaybackStop][init()] Exit from init()");
		return status;
	}

	public void execute() {
		TestLog.info("[LVP_001_PlaybackStop][execute()] Inside execute()");

		if (isStreamStoped) {
			metadataRequest = LastViewedPositionSuite
					.startMDMQueryForLastViewPosition(LastViewedPositionSuite.xtvFirstEventLocator,this);

			stall(LastViewedPositionSuite.STALL_MDMQuery);
		}

		if (isStreamStarted) {
			try {
				streamManager.getStream().stop();
			} catch (StreamException e) {
				TestLog
						.info("[LVP_001_PlaybackStop][execute()]  StreamException "
								+ e.getMessageId());
			}
			setResult(FAIL);
		}

		TestLog.info("[LVP_001_PlaybackStop][execute()] Exit from execute()");
	}

	public void unInit() {

		

		if (isTestCasePass) {

			setResult(PASS);

		} else {

			setResult(FAIL);

		}

		TestLog.info("[LVP_001_PlaybackStop][unInit()] Inside unInit()");

		try {
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);

			if (timerManager != null) {
				timerManager.deRegisterTimerListener(this);
			}

			System.gc();

		} catch (InvalidParameterException e) {
			TestLog
					.info("[LVP_001_PlaybackStop][unInit()] InvalidParameterException : "
							+ e.getMessageId() + " : " + e.getMessage());
		}
		
		streamManager = null;
		stream = null;
		metadataRequest = null;
		metadataResponse = null;
		timerManager = null;

		TestLog.info("[LVP_001_PlaybackStop][unInit()] Exit from unInit()");

	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog
				.info("[LVP_001_PlaybackStop][streamStateChanged()] Inside streamStateChanged()");

		TestLog
				.info("[LVP_001_PlaybackStop][streamStateChanged()] StreamType : "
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
					.info("[LVP_001_PlaybackStop][streamStateChanged()] PlayBack failed");
		}

		TestLog
				.info("[LVP_001_PlaybackStop][streamStateChanged()] Exit from streamStateChanged()");

	}

	public void notifyMetadataResponse(MetadataResponseEvent statusEvent) {
		TestLog
				.info("[LVP_001_PlaybackStop][notifyMetadataResponse()] Inside notifyMetadataResponse()");

		TestLog
				.info("[LVP_001_PlaybackStop][notifyMetadataResponse()] statusEvent: "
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
				.info("[LVP_001_PlaybackStop][notifyMetadataResponse()] Exit from notifyMetadataResponse()");
	}

	public void waitTimeComplete() {

		try {
			stream = streamManager.getStream();
			streamPosition = stream.getPosition();
			stream.stop();
			stall(LastViewedPositionSuite.STALL_STREAM_STOP);

		} catch (StreamException e) {
			TestLog
					.info("[LVP_001_PlaybackStop][waitTimeComplete()] StreamException : "
							+ e.getMessageId() + " : " + e.getMessage());
		}

	}

}