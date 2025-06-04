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
import com.nds.epg.stream.StreamPositionListener;
import com.nds.epg.stream.StreamPositionOrigin;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

public class LVP_006_PlaybackTwoTimes extends TestCase implements
		TimerListener, MetadataRequestListener, StreamStateListener,
		StreamPositionListener {

	private StreamManager streamManager = null;
	private Stream stream = null;
	private MetadataRequest metadataRequest = null;
	private MetadataResponseEvent metadataResponse = null;
	private TimerManager timerManager = null;

	private int streamPosition = -1;

	private boolean isStreamStarted = false;
	private boolean status = false;
	private boolean isFirstTimePlayBack = false;
	private boolean isFirstTimePlayBackStopped = false;
	private boolean isTestCasePass = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[LVP_006_PlaybackTwoTimes][init()] Inside init()");

		streamManager = StreamManager.getInstance();

		if (LastViewedPositionSuite.xtvFirstEventLocator != null) {
			try {

				timerManager = new TimerManager();

				timerManager.registerTimerListener(this);

				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				TestLog
						.info("[LVP_006_PlaybackTwoTimes][init()] Listenr regitered");

				streamManager.playback(
						LastViewedPositionSuite.xtvFirstEventLocator, 0);

				stall(LastViewedPositionSuite.STALL_STREAM_PLAYBACK);
				status = true;
			} catch (InvalidParameterException e) {
				TestLog
						.info("[LVP_006_PlaybackTwoTimes][init()]InvalidParameterException while play back ");
			} catch (StreamException e) {
				TestLog
						.info("[LVP_006_PlaybackTwoTimes][init()] StreamException while play back "
								+ e.getMessageId());
			}
		} else {
			TestLog
					.info("[LVP_006_PlaybackTwoTimes][init()] no result from GSA");

		}
		TestLog.info("[LVP_006_PlaybackTwoTimes][init()] Exit from init()");
		return status;
	}

	public void execute() {
		TestLog.info("[LVP_006_PlaybackTwoTimes][execute()] Inside execute()");

		if (isFirstTimePlayBack && isFirstTimePlayBackStopped) {
			metadataRequest = LastViewedPositionSuite
					.startMDMQueryForLastViewPosition(LastViewedPositionSuite.xtvSecondEventLocator,this);
			
		}
		
		
		if (isStreamStarted) {
			try {
				streamManager.getStream().stop();
			} catch (StreamException e) {
				TestLog
						.info("[LVP_006_PlaybackTwoTimes][excute()] StreamException : "
								+ e.getMessageId() + " : " + e.getMessage());
			}
			isTestCasePass = false ;
		}

		

		stall(LastViewedPositionSuite.STALL_MDMQuery);

		TestLog
				.info("[LVP_006_PlaybackTwoTimes][execute()] Exit from execute()");
	}

	public void unInit() {

		TestLog.info("[LVP_006_PlaybackTwoTimes][unInit()] Inside unInit()");

		LastViewedPositionSuite.destroyMDMSession(metadataRequest,
				metadataResponse);
		
		if (isTestCasePass) {

			setResult(PASS);

		} else {

			setResult(FAIL);

		}
		
		try {
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			streamManager.deRegisterListener(
					StreamListener.STREAM_POSITION_LISTENER, this);

			if (timerManager != null) {
				timerManager.deRegisterTimerListener(this);
			}

			System.gc();

		} catch (InvalidParameterException e) {
			TestLog
					.info("[LVP_006_PlaybackTwoTimes][unInit()] InvalidParameterException : "
							+ e.getMessageId() + " : " + e.getMessage());
		}

		streamManager = null;
		stream = null;
		metadataRequest = null;
		metadataResponse = null;
		timerManager = null;

		TestLog.info("[LVP_006_PlaybackTwoTimes][unInit()] Exit from unInit()");

	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog
				.info("[LVP_006_PlaybackTwoTimes][streamStateChanged()] Inside streamStateChanged()");

		TestLog
				.info("[LVP_006_PlaybackTwoTimes][streamStateChanged()] StreamType : "
						+ streamType + "and NewState : " + newState);

		if (StreamType.PLAYBACK == streamType) {

			if (newState == StreamStateListener.STREAM_STARTED) {

				isStreamStarted = true;

				if (!isFirstTimePlayBack) {
					isFirstTimePlayBack = true;

					try {

						streamManager.registerListener(
								StreamListener.STREAM_POSITION_LISTENER, this);

						stream = streamManager.getStream();

						stream.setPosition(StreamPositionOrigin.END, 0);

						TestLog
								.info("[LVP_006_PlaybackTwoTimes][streamStateChanged()] Stream end time : "
										+ stream.getEndOffset());

						stall(LastViewedPositionSuite.STALL_WAIT_END_POSITION);

					} catch (InvalidParameterException e) {
						TestLog
								.info("[LVP_006_PlaybackTwoTimes][streamStateChanged()] InvalidParameterException : "
										+ e.getMessageId()
										+ " : "
										+ e.getMessage());
					} catch (StreamException e) {
						TestLog
								.info("[LVP_006_PlaybackTwoTimes][streamStateChanged()] StreamException : "
										+ e.getMessageId()
										+ " : "
										+ e.getMessage());
					}

				} else {
					TestLog
							.info("[LVP_006_PlaybackTwoTimes][streamStateChanged()] For playback started");
					timerManager
							.setWaitTime(LastViewedPositionSuite.TIMER_WAIT_TIME);
					stall(LastViewedPositionSuite.STALL_STREAM_PLAYBACK);
				}

			} else if (newState == StreamStateListener.STREAM_STOPPED) {

				isStreamStarted = false;

				if (!isFirstTimePlayBackStopped) {
					isFirstTimePlayBackStopped = true;

					if (LastViewedPositionSuite.xtvSecondEventLocator != null) {
						try {
							TestLog
									.info("[LVP_006_PlaybackTwoTimes][streamPositionChanged()] Second playback started");
							streamManager
									.playback(
											LastViewedPositionSuite.xtvSecondEventLocator,
											0);
						} catch (InvalidParameterException e) {
							TestLog
									.info("[LVP_006_PlaybackTwoTimes][streamPositionChanged()] InvalidParameterException : "
											+ e.getMessageId()
											+ " : "
											+ e.getMessage());
						} catch (StreamException e) {
							TestLog
									.info("[LVP_006_PlaybackTwoTimes][streamPositionChanged()] StreamException : "
											+ e.getMessageId()
											+ " : "
											+ e.getMessage());
						}

						stall(LastViewedPositionSuite.STALL_STREAM_PLAYBACK);
					}

				} 

			}

		} else {
			TestLog
					.info("[LVP_006_PlaybackTwoTimes][streamStateChanged()] PlayBack failed");
		}

		TestLog
				.info("[LVP_006_PlaybackTwoTimes][streamStateChanged()] Exit from streamStateChanged()");

	}

	public void notifyMetadataResponse(MetadataResponseEvent statusEvent) {
		TestLog
				.info("[LVP_006_PlaybackTwoTimes][notifyMetadataResponse()] Inside notifyMetadataResponse()");

		TestLog
				.info("[LVP_006_PlaybackTwoTimes][notifyMetadataResponse()] statusEvent: "
						+ statusEvent);
		metadataResponse = statusEvent;

		if (LastViewedPositionSuite
				.compareLVP(metadataResponse, streamPosition)) {
			isTestCasePass = true;
		} else {
			isTestCasePass = false;
		}

		stall(LastViewedPositionSuite.STALL_CLEAR);
		
		TestLog
				.info("[LVP_006_PlaybackTwoTimes][notifyMetadataResponse()] Exit from notifyMetadataResponse()");
	}

	public void streamPositionChanged(int positionOrigin, int positionOffset) {
		TestLog
				.info("[LVP_006_PlaybackTwoTimes][streamPositionChanged()] Inside streamPositionChanged()");

		TestLog
				.info("[LVP_006_PlaybackTwoTimes][streamPositionChanged()]position origin : "
						+ positionOrigin
						+ " and position offset : "
						+ positionOffset);

		if (positionOrigin == StreamPositionOrigin.END) {

			try {
				stream = streamManager.getStream();
				stream.stop();
				stall(LastViewedPositionSuite.STALL_STREAM_STOP);

			} catch (StreamException e) {
				TestLog
						.info("[LVP_001_PlaybackStop][execute()] StreamException : "
								+ e.getMessageId() + " : " + e.getMessage());
			}

		} else {
			TestLog
					.info("[LVP_006_PlaybackTwoTimes][streamPositionChanged()]Stream position is : "
							+ positionOrigin);
		}

		TestLog
				.info("[LVP_006_PlaybackTwoTimes][streamPositionChanged()] Exit from streamPositionChanged()");
	}

	public void waitTimeComplete() {

		TestLog
				.info("[LVP_006_PlaybackTwoTimes][waitTimeComplete()] Inside streamPositionChanged()");

		try {
			stream = streamManager.getStream();
			streamPosition = stream.getPosition();
			stream.stop();
			stall(LastViewedPositionSuite.STALL_STREAM_STOP);

		} catch (StreamException e) {
			TestLog
					.info("[LVP_006_PlaybackTwoTimes][waitTimeComplete()] StreamException : "
							+ e.getMessageId() + " : " + e.getMessage());
		}

		TestLog
				.info("[LVP_006_PlaybackTwoTimes][waitTimeComplete()] Exit from waitTimeComplete()");

	}

}
