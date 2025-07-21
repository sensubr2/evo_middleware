package com.nds.droid.app.testcases.LastViewedPosition;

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

public class LVP_002_PlaybackCompletely extends TestCase implements
		StreamStateListener, MetadataRequestListener, StreamPositionListener {

	private StreamManager streamManager = null;
	private Stream stream = null;
	private MetadataRequest metadataRequest = null;
	private MetadataResponseEvent metadataResponse = null;

	private int streamPosition = -1;

	private boolean isStreamStarted;
	private boolean status;
	private boolean isTestCasePass;
	private boolean isStreamStopped;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[LVP_002_PlaybackCompletely][init()] Inside init()");

		streamManager = StreamManager.getInstance();

		if (LastViewedPositionSuite.xtvFirstEventLocator != null) {
			try {
				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				TestLog
						.info("[LVP_002_PlaybackCompletely][init()] Listenr regitered");

				streamManager.playback(
						LastViewedPositionSuite.xtvFirstEventLocator, 0);

				stall(LastViewedPositionSuite.STALL_STREAM_PLAYBACK);
				status = true;
			} catch (InvalidParameterException e) {
				TestLog
						.info("[LVP_002_PlaybackCompletely][init()]InvalidParameterException while play back ");
			} catch (StreamException e) {
				TestLog
						.info("[LVP_002_PlaybackCompletely][init()] StreamException while play back "
								+ e.getMessageId());
			}
		} else {
			TestLog
					.info("[LVP_002_PlaybackCompletely][init()] no result from GSA");

		}
		TestLog.info("[LVP_002_PlaybackCompletely][init()] Exit from init()");
		return status;
	}

	public void execute() {
		TestLog
				.info("[LVP_002_PlaybackCompletely][execute()] Inside execute()");

		if (isStreamStopped) {
			metadataRequest = LastViewedPositionSuite
					.startMDMQueryForLastViewPosition(LastViewedPositionSuite.xtvFirstEventLocator,this);

		}

		if (isStreamStarted) {
			try {
				streamManager.getStream().stop();
			} catch (StreamException e) {
				TestLog
						.info("[LVP_002_PlaybackCompletely][execute()] StreamException : "
								+ e.getMessageId() + " : " + e.getMessage());
				e.printStackTrace();
			}
			setResult(FAIL);
		}

		stall(LastViewedPositionSuite.STALL_MDMQuery);

		TestLog
				.info("[LVP_002_PlaybackCompletely][execute()] Exit from execute()");
	}

	public void unInit() {

		TestLog.info("[LVP_002_PlaybackCompletely][unInit()] Inside unInit()");
		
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

			System.gc();

		} catch (InvalidParameterException e) {
			TestLog
					.info("[LVP_002_PlaybackCompletely][unInit()] InvalidParameterException : "
							+ e.getMessageId() + " : " + e.getMessage());
		}

		streamManager = null;
		stream = null;
		metadataRequest = null;
		metadataResponse = null;
		

		TestLog
				.info("[LVP_002_PlaybackCompletely][unInit()] Exit from unInit()");

	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog
				.info("[LVP_002_PlaybackCompletely][streamStateChanged()] Inside streamStateChanged()");

		TestLog
				.info("[LVP_002_PlaybackCompletely][streamStateChanged()] StreamType : "
						+ streamType + "and NewState : " + newState);

		if (StreamType.PLAYBACK == streamType) {

			if (newState == StreamStateListener.STREAM_STARTED) {
				isStreamStarted = true;

				try {
					streamManager.registerListener(
							StreamListener.STREAM_POSITION_LISTENER, this);

					stream = streamManager.getStream();

					stream.setPosition(StreamPositionOrigin.END, 0);

					TestLog
							.info("[LVP_002_PlaybackCompletely][execute()] Stream end time : "
									+ stream.getEndOffset());

					stall(LastViewedPositionSuite.STALL_WAIT_END_POSITION);

				} catch (InvalidParameterException e) {
					TestLog
							.info("[LVP_002_PlaybackCompletely][execute()] InvalidParameterException : "
									+ e.getMessageId() + " : " + e.getMessage());
				} catch (StreamException e) {
					TestLog
							.info("[LVP_002_PlaybackCompletely][execute()] StreamException : "
									+ e.getMessageId() + " : " + e.getMessage());
				}

			} else if (newState == StreamStateListener.STREAM_STOPPED) {

				isStreamStarted = false;
				isStreamStopped = true;

			}

		} else {
			TestLog
					.info("[LVP_002_PlaybackCompletely][streamStateChanged()] PlayBack failed");
		}

		TestLog
				.info("[LVP_002_PlaybackCompletely][streamStateChanged()] Exit from streamStateChanged()");

	}

	public void notifyMetadataResponse(MetadataResponseEvent statusEvent) {
		TestLog
				.info("[LVP_002_PlaybackCompletely][notifyMetadataResponse()] Inside notifyMetadataResponse()");

		TestLog
				.info("[LVP_002_PlaybackCompletely][notifyMetadataResponse()] statusEvent: "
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
				.info("[LVP_002_PlaybackCompletely][notifyMetadataResponse()] Exit from notifyMetadataResponse()");
	}

	public void streamPositionChanged(int positionOrigin, int positionOffset) {
		TestLog
				.info("[LVP_002_PlaybackCompletely][streamPositionChanged()] Inside streamPositionChanged()");

		TestLog
				.info("[LVP_002_PlaybackCompletely][streamPositionChanged()] position origin : "
						+ positionOrigin
						+ " and position offset : "
						+ positionOffset);

		if (positionOrigin == StreamPositionOrigin.END) {
			try {
				streamPosition = stream.getPosition();
				stream.stop();
				stall(LastViewedPositionSuite.STALL_STREAM_STOP);
			} catch (StreamException e) {

			}

		} else {
			TestLog.info("Stream position is : " + positionOrigin);
		}

		TestLog
				.info("[LVP_002_PlaybackCompletely][streamPositionChanged()] Exit from streamPositionChanged()");
	}

}
