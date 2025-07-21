package com.nds.droid.app.testcases.MrdvrPlayBackStreamState;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

/* RB PB To MrdvrPlayBack */
public class MrdvrPlayBackTestCase10 extends TestCase {

	private StreamManager streamManager;
	private Listener listener;
	private boolean playBackStreamStarted;
	private boolean liveSucess;
	private boolean isTestSuccess;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("MrdvrPlayBackTestCase10 : init() : start");

		streamManager = StreamManager.getInstance();
		listener = new Listener();

		try {
			streamManager = StreamManager.getInstance();
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, listener);

			TestLog.info(" registered STREAM_STATE_LISTENER ");

			streamManager.tune(MrdvrPlayBackStreamStateSuite.serviceLocator1, true);
			stall(5 * 1000);
			status = true;
			TestLog.info(" tune to service ");

		} catch (FeatureNotSupportedException e) {
			TestLog.info("FeatureNotSupportedException while tuning to service "
					+ e.getExceptionId());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException while tuning to service ");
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

		TestLog.info("MrdvrPlayBackTestCase10 : init() : end");
		return status;
	}

	public void execute() {

		TestLog.info("MrdvrPlayBackTestCase10 : execute() : start");

		TestLog.info("MrdvrPlayBackTestCase10 : execute() :  streamStarted "
				+ playBackStreamStarted + "  liveSucess " + liveSucess);
		if (isTestSuccess) {
			TestLog.info("MrdvrPlayBackTestCase10 : execute() : test case pass");
			setResult(PASS);
		} else {
			TestLog.info("MrdvrPlayBackTestCase10 : execute() : test case fail");
			setResult(FAIL);
		}

		TestLog.info("MrdvrPlayBackTestCase10 : execute() : end");
	}

	public void unInit() {
		TestLog.info("MrdvrPlayBackTestCase10 : unInit() : start");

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

		streamManager = null;
		TestLog.info("MrdvrPlayBackTestCase10 : unInit() : end");

	}

	public class Listener implements StreamStateListener {
		public void streamStateChanged(int streamType, int newState) {
			TestLog.info("Inside streamStateChanged streamType: " +streamType +" newState: "+newState);
			if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
				TestLog.info("MrdvrPlayBackTestCase10 : Live started");

				liveSucess = true;
				try {
					streamManager.getStream().setSpeed(0);
					TestLog.info("Paused current stream");
					stall(5000);
				} catch (InvalidParameterException e) {
					TestLog.info("InvalidParameterException : " + e.getMessage());
				} catch (StreamException e) {
					TestLog.info("StreamException : " + e.getMessageId());
				}
			} else if ((streamType == StreamType.RB_PLAYBACK)
					&& (newState == StreamStateListener.STREAM_STARTED)) {
				TestLog.info("STREAM_STARTED callBack : RB started");
				if (MrdvrPlayBackStreamStateSuite.xtvFirstEventLocator != null) {
					try {
						streamManager.playback(
								MrdvrPlayBackStreamStateSuite.xtvFirstEventLocator, 0);
						TestLog.info("Play back started ");
						stall(15 * 1000);
					} catch (InvalidParameterException e) {
						TestLog.info("MrdvrPlayBackTestCase10 InvalidParameterException while play back ");
						e.printStackTrace();
					} catch (StreamException e) {
						TestLog.info("MrdvrPlayBackTestCase10 StreamException while play back "
								+ e.getMessageId());
						e.printStackTrace();
					}
				} else {
					TestLog.info("MrdvrPlayBackTestCase10 : block :streamStateChanged() no result from GSA");
				}
			} else if ((newState == StreamStateListener.STREAM_STARTED)
					&& !playBackStreamStarted
					&& StreamType.PLAYBACK == streamType) {
				playBackStreamStarted = true;
				try {
					if (streamManager.getStream().getCurrentEvent()
							.equal(MrdvrPlayBackStreamStateSuite.xtvFirstEventLocator)) {
						isTestSuccess = true;
					}
					TestLog.info("MrdvrPlayBackTestCase10 : playBackStreamStarted" + playBackStreamStarted);
				} catch (InvalidLocatorException e) {
					TestLog.info("STREAM_STARTED callBack : InvalidLocatorException ");
					e.printStackTrace();
				} catch (StreamException e) {
					TestLog.info("STREAM_STARTED callBack : StreamException ");
					e.printStackTrace();
				}
				TestLog.info("STREAM_STARTED callBack : isTestSuccess " + isTestSuccess);
				stall(1000);
			} else if ((newState == StreamStateListener.STREAM_STARTED)
					&& (StreamType.LIVE == streamType || StreamType.PLAYBACK == streamType)){
				isTestSuccess = false;
				TestLog.info("No STREAM_STARTED callBack : unknown notification for live / play");
			} else {
				TestLog.info("No STREAM_STARTED callBack");
			}
		}
	}
}
