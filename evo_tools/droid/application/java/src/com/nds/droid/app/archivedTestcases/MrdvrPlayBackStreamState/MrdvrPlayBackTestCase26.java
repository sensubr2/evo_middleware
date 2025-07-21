package com.nds.droid.app.testcases.MrdvrPlayBackStreamState;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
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

/* In between Live to MRDVR PB transition do playback
 * STREAM STARTING(when stop notification is received by APP) */
public class MrdvrPlayBackTestCase26 extends TestCase implements TimerListener{

	private StreamManager streamManager;
	private Listener listener;
	private boolean playBackOneStreamStarted;
	private boolean liveStarted;
	private boolean liveStoped;
	private boolean status;
	private boolean isTestSuccess;
	private TimerManager timerManager;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("MrdvrPlayBackTestCase26 : init() : start");

		streamManager = StreamManager.getInstance();
		listener = new Listener();
		timerManager = new TimerManager();
		try {
			timerManager.registerTimerListener(this);
		} catch (InvalidParameterException e1) {
			TestLog.info("MrdvrPlayBackTestCase13 timer register failed ");
			e1.printStackTrace();
		}
		try {
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, listener);

			TestLog.info("MrdvrPlayBackTestCase26 registered STREAM_STATE_LISTENER ");

			tune(MrdvrPlayBackStreamStateSuite.serviceLocator1);
			stall(40 * 1000);
			status = true;
			TestLog.info("MrdvrPlayBackTestCase26 First Plyabck  Triggered");

		} catch (FeatureNotSupportedException e) {
			TestLog.info("FeatureNotSupportedException while tuning to service "
					+ e.getExceptionId());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException while tuning to service ");
			e.printStackTrace();
		}

		TestLog.info("MrdvrPlayBackTestCase26 : init() : end");
		return status;
	}

	public void execute() {

		TestLog.info("MrdvrPlayBackTestCase26 : execute() : start");

		TestLog.info("MrdvrPlayBackTestCase26 : execute() :  isTestSuccess "
				+ isTestSuccess);
		if (isTestSuccess) {
			TestLog.info("MrdvrPlayBackTestCase26 : execute() : test case pass");
			setResult(PASS);
		} else {
			TestLog.info("MrdvrPlayBackTestCase26 : execute() : test case fail");
			setResult(FAIL);
		}

		TestLog.info("MrdvrPlayBackTestCase26 : execute() : end");
	}

	public void unInit() {
		TestLog.info("MrdvrPlayBackTestCase26 : unInit() : start");
		timerManager.deRegisterTimerListener(this);
		timerManager = null;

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

		TestLog.info("MrdvrPlayBackTestCase26 : unInit() : end");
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

	public void waitTimeComplete() {
		TestLog.info("waitTimeComplete ");
		playbackEvent(MrdvrPlayBackStreamStateSuite.xtvFirstEventLocator);
	}
	public class Listener implements StreamStateListener {

		public void streamStateChanged(int streamType, int newState) {
			TestLog.info("Inside streamStateChanged streamType: " + streamType
					+ " newState: " + newState);
			if ((newState == StreamStateListener.STREAM_STARTED)
					&& !liveStarted
					&& StreamType.LIVE == streamType) {
				liveStarted = true;
				timerManager.setWaitTime(15000);
				TestLog.info("STREAM_STARTED callBack : First Live  Pass ");
				stall(20 * 1000);
			} else if ((newState == StreamStateListener.STREAM_STOPPED)
					&& !playBackOneStreamStarted && liveStarted
					&& !liveStoped && StreamType.LIVE == streamType) {
				TestLog.info("STREAM_STARTED callBack : live stoped");
				liveStoped = true;
				playbackEvent(MrdvrPlayBackStreamStateSuite.localXtvEventLocator1);
				TestLog.info("STREAM_STARTED callBack : First live  stop");
			} else if ((newState == StreamStateListener.STREAM_STARTED)
					&& !playBackOneStreamStarted && liveStarted
					&& liveStoped && StreamType.PLAYBACK == streamType) {
				TestLog.info("STREAM_STARTED callBack :1st  Play success");
				playBackOneStreamStarted = true;
				try {
					if (streamManager.getStream().getCurrentEvent()
							.equal(MrdvrPlayBackStreamStateSuite.localXtvEventLocator1)) {
						isTestSuccess = true;
					}
				} catch (InvalidLocatorException e) {
					TestLog.info("STREAM_STARTED callBack : InvalidLocatorException ");
					e.printStackTrace();
				} catch (StreamException e) {
					TestLog.info("STREAM_STARTED callBack : StreamException ");
					e.printStackTrace();
				} catch (Exception e) {
					TestLog.info("STREAM_STARTED callBack : Exception ");
					e.printStackTrace();
				}
				TestLog.info("STREAM_STARTED callBack : 1st Play Pass " + isTestSuccess);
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
