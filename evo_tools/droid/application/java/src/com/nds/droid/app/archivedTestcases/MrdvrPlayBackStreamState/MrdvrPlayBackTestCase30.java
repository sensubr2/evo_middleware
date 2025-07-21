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

/* Mrdvr PB to PB before MDM response
 * BEFORE MDM RESPONSE) */
public class MrdvrPlayBackTestCase30 extends TestCase {

	private StreamManager streamManager;
	private Listener listener;
	private boolean playBackOneStreamStarted;
	private boolean status;
	private boolean isTestSuccess;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("MrdvrPlayBackTestCase30 : init() : start");

		streamManager = StreamManager.getInstance();
		listener = new Listener();

		try {
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, listener);

			TestLog.info("MrdvrPlayBackTestCase30 registered STREAM_STATE_LISTENER ");

			playbackEvent(MrdvrPlayBackStreamStateSuite.xtvFirstEventLocator);
			playbackEvent(MrdvrPlayBackStreamStateSuite.localXtvEventLocator1);
			stall(40 * 1000);
			status = true;
			TestLog.info("MrdvrPlayBackTestCase30 First Plyabck  Triggered");

		} catch (FeatureNotSupportedException e) {
			TestLog.info("FeatureNotSupportedException while tuning to service "
					+ e.getExceptionId());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException while tuning to service ");
			e.printStackTrace();
		}

		TestLog.info("MrdvrPlayBackTestCase30 : init() : end");
		return status;
	}

	public void execute() {

		TestLog.info("MrdvrPlayBackTestCase30 : execute() : start");

		TestLog.info("MrdvrPlayBackTestCase30 : execute() :  isTestSuccess "
				+ isTestSuccess);
		if (isTestSuccess) {
			TestLog.info("MrdvrPlayBackTestCase30 : execute() : test case pass");
			setResult(PASS);
		} else {
			TestLog.info("MrdvrPlayBackTestCase30 : execute() : test case fail");
			setResult(FAIL);
		}

		TestLog.info("MrdvrPlayBackTestCase30 : execute() : end");
	}

	public void unInit() {
		TestLog.info("MrdvrPlayBackTestCase30 : unInit() : start");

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

		TestLog.info("MrdvrPlayBackTestCase30 : unInit() : end");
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
		TestLog.info("MrdvrPlayBackTestCase30 start ");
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
		TestLog.info("MrdvrPlayBackTestCase30 ends");
	}

	public class Listener implements StreamStateListener {

		public void streamStateChanged(int streamType, int newState) {
			TestLog.info("Inside streamStateChanged streamType: " +streamType +" newState: "+newState);
			if ((newState == StreamStateListener.STREAM_STARTED)
					&& !playBackOneStreamStarted
					&& StreamType.PLAYBACK == streamType) {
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
		}
	}
}
