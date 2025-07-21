package com.nds.droid.app.testcases.MrdvrPlayBackStreamState;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.XTVEventLocator;

/* Mrdvr PB to Mrdvr PB before MDM response
 * BEFORE MDM RESPONSE) */
public class MrdvrPlayBackTestCase28 extends TestCase {

	private StreamManager streamManager;
	private Listener listener;
	private boolean playBackOneStreamStarted;
	private boolean status;
	private boolean isTestSuccess;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("MrdvrPlayBackTestCase28 : init() : start");

		streamManager = StreamManager.getInstance();
		listener = new Listener();

		try {
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, listener);

			TestLog.info("MrdvrPlayBackTestCase28 registered STREAM_STATE_LISTENER ");

			playbackEvent(MrdvrPlayBackStreamStateSuite.xtvFirstEventLocator);
			playbackEvent(MrdvrPlayBackStreamStateSuite.xtvSecondEventLocator);
			stall(40 * 1000);
			status = true;
			TestLog.info("MrdvrPlayBackTestCase28 First Plyabck  Triggered");

		} catch (FeatureNotSupportedException e) {
			TestLog.info("FeatureNotSupportedException while tuning to service "
					+ e.getExceptionId());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException while tuning to service ");
			e.printStackTrace();
		}

		TestLog.info("MrdvrPlayBackTestCase28 : init() : end");
		return status;
	}

	public void execute() {

		TestLog.info("MrdvrPlayBackTestCase28 : execute() : start");

		TestLog.info("MrdvrPlayBackTestCase28 : execute() :  isTestSuccess "
				+ isTestSuccess);
		if (isTestSuccess) {
			TestLog.info("MrdvrPlayBackTestCase28 : execute() : test case pass");
			setResult(PASS);
		} else {
			TestLog.info("MrdvrPlayBackTestCase28 : execute() : test case fail");
			setResult(FAIL);
		}

		TestLog.info("MrdvrPlayBackTestCase28 : execute() : end");
	}

	public void unInit() {
		TestLog.info("MrdvrPlayBackTestCase28 : unInit() : start");

		try {
			streamManager.getStream().stop();
			stall(5 * 1000);
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, listener);
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException : unInit() : while de regisrting listener ");
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.info("StreamException while set speed " + e.getMessageId());
			e.printStackTrace();
		}

		TestLog.info("MrdvrPlayBackTestCase28 : unInit() : end");
	}

	private void playbackEvent(XTVEventLocator xtvEventLocator) {
		TestLog.info("playbackEvent start ");
		try {
			// start play back recorded event
			streamManager.playback(xtvEventLocator, 0);
			TestLog.info("Playback  DONE");
			stall(MrdvrPlayBackStreamStateSuite.STALL_TIME_FOR_PLAYBACK);
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException while play back  : "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.info("StreamException while play back  : "
					+ e.getMessageId());
			e.printStackTrace();
		}
		TestLog.info("playbackEvent ends");
	}

	public class Listener implements StreamStateListener {

		public void streamStateChanged(int streamType, int newState) {
			TestLog.info("Inside streamStateChanged streamType: " + streamType
					+ " newState: " + newState);
			if ((newState == StreamStateListener.STREAM_STARTED)
					&& (!playBackOneStreamStarted)
					&& (StreamType.PLAYBACK == streamType)) {
				playBackOneStreamStarted = true;
				isTestSuccess = true;
				TestLog.info("STREAM_STARTED callBack : First Play  Pass ");
				stall(10 * 1000);
			} else if ((newState == StreamStateListener.STREAM_STARTED && StreamType.PLAYBACK == streamType)
					|| (newState == STREAM_STARTED && streamType == StreamType.LIVE)) {
				isTestSuccess = false;
				TestLog.info("STREAM_STARTED callBack : Unknown play/live notification error ");
				stall(0);
			} else {
				TestLog.info("Non STREAM_STARTED callBack");
			}
			TestLog.info("streamStateChanged exit");
		}
	}
}
