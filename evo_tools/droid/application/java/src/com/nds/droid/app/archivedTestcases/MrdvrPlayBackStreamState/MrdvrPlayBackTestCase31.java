package com.nds.droid.app.testcases.MrdvrPlayBackStreamState;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.xtvsi.XTVEventLocator;

/* after normal PB start, do MRDVR PB and then immediately go 
 * in and comeout of standbyn and then trigger MRDVR PB */
public class MrdvrPlayBackTestCase31 extends TestCase {

	private StreamManager streamManager;
	private Stream currentStream;
	private Listener listener;
	private boolean playBackOneStreamStarted;
	private boolean status;
	private boolean isTestSuccess;
	private boolean playBackTwoStreamStarted;
	private boolean isStandby;
	SystemManager systemManager = null;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("MrdvrPlayBackTestCase31 : init() : start");
		systemManager = SystemManager.getInstance();
		streamManager = StreamManager.getInstance();
		listener = new Listener();

		try {
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, listener);
			TestLog.info("MrdvrPlayBackTestCase31 registered STREAM_STATE_LISTENER ");
			isStandby = false;
			playbackEvent(MrdvrPlayBackStreamStateSuite.localXtvEventLocator1);
			stall(40 * 1000);
			status = true;
			TestLog.info("MrdvrPlayBackTestCase31 First Plyabck  Triggered");

		} catch (FeatureNotSupportedException e) {
			TestLog.info("FeatureNotSupportedException while tuning to service "
					+ e.getExceptionId());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException while tuning to service ");
			e.printStackTrace();
		}

		TestLog.info("MrdvrPlayBackTestCase31 : init() : end");
		return status;
	}

	public void execute() {

		TestLog.info("MrdvrPlayBackTestCase31 : execute() : start");

		TestLog.info("MrdvrPlayBackTestCase31 : execute() :  isTestSuccess "
				+ isTestSuccess);
		if (isTestSuccess) {
			TestLog.info("MrdvrPlayBackTestCase31 : execute() : test case pass");
			setResult(PASS);
		} else {
			TestLog.info("MrdvrPlayBackTestCase31 : execute() : test case fail");
			setResult(FAIL);
		}

		TestLog.info("MrdvrPlayBackTestCase31 : execute() : end");
	}

	public void unInit() {
		TestLog.info("MrdvrPlayBackTestCase31 : unInit() : start");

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

		TestLog.info("MrdvrPlayBackTestCase31 : unInit() : end");
	}

	private void playbackEvent(XTVEventLocator xtvEventLocator) {
		TestLog.info("MrdvrPlayBackTestCase31 start ");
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
		TestLog.info("MrdvrPlayBackTestCase31 ends");
	}

	public class Listener implements StreamStateListener {

		public void streamStateChanged(int streamType, int newState) {
			TestLog.info("Inside streamStateChanged streamType: " + streamType
					+ " newState: " + newState);
			if (!isStandby) {
				if ((newState == StreamStateListener.STREAM_STARTED)
						&& !playBackOneStreamStarted
						&& StreamType.PLAYBACK == streamType) {
					playBackOneStreamStarted = true;
					playbackEvent(MrdvrPlayBackStreamStateSuite.xtvFirstEventLocator);
					try {
						if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
							TestLog.info("Now STB in Normal Mode");
							try {
								currentStream = streamManager.getStream();
								currentStream.stop();
							} catch (StreamException e) {
								TestLog.info("MrdvrPlayBackTestCase31 StreamException while stoppin "
										+ e.getMessageId());
								e.printStackTrace();
							}

							systemManager
									.setSTBOperatingMode(SystemManager.OPERATING_MODE_STANDBY);
							TestLog.info("set STB in StandBy Mode");
							if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY) {
								isStandby = true;
								TestLog.info("Now STB in StandBy Mode");
								systemManager
										.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
								TestLog.info("set STB in normal Mode");
								if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
									isStandby = false;
									TestLog.info("Now STB come back from StandBy mode to Normal Mode");

									playbackEvent(MrdvrPlayBackStreamStateSuite.xtvSecondEventLocator);
									TestLog.info("MRDVR PB triggered");
									stall(30000);
								} else {
									TestLog.info("Failed to set the STB mode to normal");
									setResult(FAIL);
								}
							} else {
								TestLog.info("STB is not in Standby mode");
								setResult(FAIL);
							}
						} else {
							TestLog.info("STB is not in normal mode");
							setResult(FAIL);
						}
					} catch (PersistentStoreException e) {
						TestLog.info("MrdvrPlayBackTestCase31 PersistentStoreException "
								+ e.getExceptionID());
						e.printStackTrace();
					} catch (InvalidParameterException e) {
						// TODO Auto-generated catch block
						e.printStackTrace();
					}

					TestLog.info("STREAM_STARTED callBack : First Play  Pass ");
					stall(10 * 1000);
				} else if ((newState == StreamStateListener.STREAM_STARTED)
						&& playBackOneStreamStarted
						&& !playBackTwoStreamStarted
						&& StreamType.PLAYBACK == streamType) {
					playBackTwoStreamStarted = true;
					isTestSuccess = true;
					TestLog.info("STREAM_STARTED callBack : First Play  Pass ");
					stall(10 * 1000);
				} else if ((newState == StreamStateListener.STREAM_STARTED && StreamType.PLAYBACK == streamType)
						|| (newState == StreamStateListener.STREAM_STARTED && streamType == StreamType.LIVE)) {
					isTestSuccess = false;
					TestLog.info("STREAM_STARTED callBack : Unknown play/live notification error ");
					stall(0);
				} else {
					TestLog.info("Non STREAM_STARTED callBack");
				}
			} else {
				if ((newState == StreamStateListener.STREAM_STARTED && StreamType.PLAYBACK == streamType)
						|| (newState == StreamStateListener.STREAM_STARTED && streamType == StreamType.LIVE)) {
					isTestSuccess = false;
					TestLog.info("STREAM_STARTED callBack : Unknown play/live notification in standby: error ");
					stall(0);
				} else {
					TestLog.info("Non STREAM_STARTED callBack in stand by");
				}
			}
		}
	}
}
