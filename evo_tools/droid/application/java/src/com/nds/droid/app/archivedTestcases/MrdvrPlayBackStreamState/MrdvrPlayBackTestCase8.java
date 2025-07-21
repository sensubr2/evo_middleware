package com.nds.droid.app.testcases.MrdvrPlayBackStreamState;

/*****************************************************************************

 *  Copyright (c) 2009  : NDS Ltd.

 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            : MHC_DROID        
 *  Task/Module Name   		: com.nds.droid.app.testcases.MrdvrPlayBack   	  
 * 	         
 * 	Author  				: AJITH JOSEPH                 
 *   
 *****************************************************************************
 */
import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.XTVEventLocator;

/* Normal To MRDVR to Normal Play back */
public class MrdvrPlayBackTestCase8 extends TestCase implements
		StreamStateListener {

	private StreamManager streamManager;
	private boolean streamStarted;
	private boolean status;
	private boolean firstPlayBackStarted;
	private boolean secondPlaybackStarted;
	private boolean thirdPlaybackStarted;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("MrdvrPlayBackTestCase8 : block :init() started");

		if (MrdvrPlayBackStreamStateSuite.localXtvEventLocator1 != null) {
			streamManager = StreamManager.getInstance();
			try {
				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				TestLog.info("Listenr regitered");

				playbackEvent(MrdvrPlayBackStreamStateSuite.localXtvEventLocator1);
				TestLog.info("MrdvrPlayBackTestCase8 : started first play");
				status = true;
				stall(20 * 1000);
			} catch (FeatureNotSupportedException e) {
				TestLog.info("FeatureNotSupportedException : "
						+ e.getExceptionId());
				e.printStackTrace();
			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException");
				e.printStackTrace();
			}
		}

		TestLog.info("MrdvrPlayBackTestCase8 : block :init() end");
		return status;
	}

	public void execute() {
		TestLog.info("MrdvrPlayBackTestCase8 : block :Execute() start");
		if (thirdPlaybackStarted) {
			TestLog.info("MrdvrPlayBackTestCase8 : block :Execute() Test case pass");
			setResult(PASS);
		} else {
			TestLog.info("MrdvrPlayBackTestCase8 : block :Execute() Test case fail");
			setResult(FAIL);
		}

		try {
			TestLog.info("stoping stream");
			streamManager.getStream().stop();
			stall(5*1000);
			stall(MrdvrPlayBackStreamStateSuite.STALL_TIME_FOR_STOP_STREAM);
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
		} catch (StreamException e) {
			TestLog.info("StreamException : while stopping playback STREAM_STARTED callBack : ");
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException : unInit() : while de registring listener ");
			e.printStackTrace();
		}
		TestLog.info("MrdvrPlayBackTestCase8 : block :Excute() end");
	}

	public void unInit() {
		streamManager = null;
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("Callback for streamstateChanged");
		TestLog.info("StreamType : " + streamType + "and NewState : "
				+ newState);

		if ((newState == StreamStateListener.STREAM_STARTED) && !firstPlayBackStarted
				&& StreamType.PLAYBACK == streamType) {

			TestLog.info("STREAM_STARTED callBack : first playback sucess ");
			firstPlayBackStarted = true;
			if (MrdvrPlayBackStreamStateSuite.xtvFirstEventLocator != null) {
				try {
					playbackEvent(MrdvrPlayBackStreamStateSuite.xtvFirstEventLocator);
					stall(20 * 1000);
				} catch (FeatureNotSupportedException e) {
					TestLog.info("FeatureNotSupportedException : "
							+ e.getExceptionId());
					e.printStackTrace();
				}
			}
		} else if ((newState == StreamStateListener.STREAM_STARTED)
				&& firstPlayBackStarted && !secondPlaybackStarted && StreamType.PLAYBACK == streamType) {
			TestLog.info("STREAM_STARTED callBack : second playback sucess ");
			secondPlaybackStarted = true;
			try {
				playbackEvent(MrdvrPlayBackStreamStateSuite.localXtvEventLocator2);
				stall(20 * 1000);
			} catch (FeatureNotSupportedException e) {
				TestLog.info("FeatureNotSupportedException : "
						+ e.getExceptionId());
				e.printStackTrace();
			}
		} else if ((newState == StreamStateListener.STREAM_STARTED)
				&& firstPlayBackStarted && !thirdPlaybackStarted 
				&& secondPlaybackStarted && StreamType.PLAYBACK == streamType) {
			TestLog.info("STREAM_STARTED callBack : third playback sucess ");
			thirdPlaybackStarted = true;
		}

		if ((newState == StreamStateListener.STREAM_STOPPED) && streamStarted) {
			TestLog.info("STREAM_STOPED callBack");
		}
	}

	private void playbackEvent(XTVEventLocator xtvEventLocator) {
		TestLog.info("MrdvrPlayBackTestCase8 start ");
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
		TestLog.info("MrdvrPlayBackTestCase8 ends");
	}
}
