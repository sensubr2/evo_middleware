package com.nds.droid.app.testcases.MrdvrPlayBackStreamState;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.helper.ServiceSelector;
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

/* In between PB to MRDVR PB transition to Live
 * STREAM STARTING(when stop notification is received by APP) */
public class MrdvrPlayBackTestCase27 extends TestCase {

	private StreamManager streamManager;
	private Listener listener;
	private boolean playBackOneStreamStarted;
	private boolean liveStarted;
	private boolean playBackOneStoped;
	private boolean status;
	private boolean isTestSuccess;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("MrdvrPlayBackTestCase27 : init() : start");

		streamManager = StreamManager.getInstance();
		listener = new Listener();

		try {
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, listener);

			TestLog.info("MrdvrPlayBackTestCase27 registered STREAM_STATE_LISTENER ");

			playbackEvent(MrdvrPlayBackStreamStateSuite.localXtvEventLocator1);
			stall(40 * 1000);
			status = true;
			TestLog.info("MrdvrPlayBackTestCase27 First Plyabck  Triggered");

		} catch (FeatureNotSupportedException e) {
			TestLog.info("FeatureNotSupportedException while tuning to service "
					+ e.getExceptionId());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException while tuning to service ");
			e.printStackTrace();
		}

		TestLog.info("MrdvrPlayBackTestCase27 : init() : end");
		return status;
	}

	public void execute() {

		TestLog.info("MrdvrPlayBackTestCase27 : execute() : start");

		TestLog.info("MrdvrPlayBackTestCase27 : execute() :  isTestSuccess "
				+ isTestSuccess);
		if (isTestSuccess) {
			TestLog.info("MrdvrPlayBackTestCase27 : execute() : test case pass");
			setResult(PASS);
		} else {
			TestLog.info("MrdvrPlayBackTestCase27 : execute() : test case fail");
			setResult(FAIL);
		}

		TestLog.info("MrdvrPlayBackTestCase27 : execute() : end");
	}

	public void unInit() {
		TestLog.info("MrdvrPlayBackTestCase27 : unInit() : start");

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

		TestLog.info("MrdvrPlayBackTestCase27 : unInit() : end");
	}

	public void tune(ServiceLocator serviceLocator) {
		try {

			TestLog.info(" tune ");
			streamManager.tune(serviceLocator, true);
			stall(5 * 1000);
			TestLog.info(" tuned to service ");
		} catch (FeatureNotSupportedException e) {
			TestLog.info("FeatureNotSupportedException while tuning to service "
					+ e.getExceptionId());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.info("InvalidLocatorException while tuning to service "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.info("StreamException while tuning to service "
					+ e.getMessageId());
			e.printStackTrace();
		}
	}

	private void playbackEvent(XTVEventLocator xtvEventLocator) {
		TestLog.info("MrdvrPlayBackTestCase27 start ");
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
		TestLog.info("MrdvrPlayBackTestCase27 ends");
	}

	public class Listener implements StreamStateListener {

		public void streamStateChanged(int streamType, int newState) {
			TestLog.info("Inside streamStateChanged streamType: " + streamType
					+ " newState: " + newState);
			if ((newState == StreamStateListener.STREAM_STARTED)
					&& !playBackOneStreamStarted
					&& StreamType.PLAYBACK == streamType) {
				TestLog.info("STREAM_STARTED callBack : Play success");
				playBackOneStreamStarted = true;
				playbackEvent(MrdvrPlayBackStreamStateSuite.xtvFirstEventLocator);
				TestLog.info("STREAM_STARTED callBack : First Play  Pass ");
				stall(10 * 1000);
			} else if ((newState == StreamStateListener.STREAM_STOPPED)
					&& playBackOneStreamStarted && !liveStarted
					&& !playBackOneStoped && StreamType.PLAYBACK == streamType) {
				playBackOneStoped = true;
				tune(MrdvrPlayBackStreamStateSuite.serviceLocator1);
				TestLog.info("STREAM_STARTED callBack : First Play  stop");
			} else if ((newState == StreamStateListener.STREAM_STARTED)
					&& playBackOneStreamStarted && !liveStarted
					&& playBackOneStoped && StreamType.LIVE == streamType) {
				TestLog.info("STREAM_STARTED callBack : 2nd Play success");
				liveStarted = true;
				isTestSuccess = true;
				TestLog.info("STREAM_STARTED callBack : Second Play Pass ");
				stall(10 * 1000);
			} else if ((newState == StreamStateListener.STREAM_STARTED && StreamType.PLAYBACK == streamType)
					|| (newState == STREAM_STARTED && streamType == StreamType.LIVE)) {
				isTestSuccess = false;
				TestLog.info("STREAM_STARTED callBack : Unknown play/live notification error ");
				stall(0);
			} else {
				TestLog.info("Non STREAM_STARTED callBack");
			}
		}
	}
}
