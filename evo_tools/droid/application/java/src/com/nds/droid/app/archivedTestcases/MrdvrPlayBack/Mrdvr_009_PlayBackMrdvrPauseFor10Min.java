package com.nds.droid.app.testcases.MrdvrPlayBack;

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
 * 	File Name  				: Mrdvr_009_PlayBackMrdvrPauseFor10Min.java             
 * 	Author  				: SunilH                 
 *   
 *****************************************************************************
 */
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamSpeedListener;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

public class Mrdvr_009_PlayBackMrdvrPauseFor10Min extends TestCase implements
		StreamStateListener, StreamSpeedListener {

	private StreamManager streamManager;
	private boolean streamStarted;
	private boolean status;
	private boolean pauseCalled;
	private boolean testCasePass;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("Mrdvr_009_PlayBackMrdvrPauseFor10Min : block :init() started");
		streamManager = StreamManager.getInstance();

		if (MrdvrPlayBackSuite.xtvFirstEventLocator != null) {
			try {
				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				TestLog.info("Listenr regitered");
				streamManager.playback(MrdvrPlayBackSuite.xtvFirstEventLocator,
						0);

				stall(15 * 1000);
				status = true;
			} catch (InvalidParameterException e) {
				TestLog
						.info("Mrdvr_009_PlayBackMrdvrPauseFor10Min InvalidParameterException while play back ");
				e.printStackTrace();
			} catch (StreamException e) {
				TestLog
						.info("Mrdvr_009_PlayBackMrdvrPauseFor10Min StreamException while play back "
								+ e.getMessageId());
				e.printStackTrace();
			}
		} else {
			TestLog
					.info("Mrdvr_009_PlayBackMrdvrPauseFor10Min : block :init() no result from GSA");

		}
		TestLog
				.info("Mrdvr_009_PlayBackMrdvrPauseFor10Min : block :init() end");
		return status;
	}

	public void execute() {
		TestLog
				.info("Mrdvr_009_PlayBackMrdvrPauseFor10Min : block :Execute() start");
		if (testCasePass) {
			TestLog
					.info("Mrdvr_009_PlayBackMrdvrPauseFor10Min : block :Execute() Test case pass");
			setResult(PASS);
		} else {
			TestLog
					.info("Mrdvr_009_PlayBackMrdvrPauseFor10Min : block :Execute() Test case fail");
			setResult(FAIL);
		}

		TestLog
				.info("Mrdvr_009_PlayBackMrdvrPauseFor10Min : block :Excute() end");
	}

	public void unInit() {

		try {
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog
					.info("InvalidParameterException while de-registering listner");
		}

		streamManager = null;

	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.debug("Callback for streamstateChanged");
		TestLog.debug("StreamType : " + streamType + "and NewState : "
				+ newState);

		if ((newState == StreamStateListener.STREAM_STARTED) && !streamStarted
				&& StreamType.PLAYBACK == streamType) {

			streamStarted = true;
			try {
				StreamManager.getInstance().registerListener(
						StreamListener.STREAM_SPEED_LISTENER, this);
				streamManager.getStream().setSpeed(0);
				stall(60 * 1000);
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException while set speed  ");
				e.printStackTrace();
			} catch (StreamException e) {
				TestLog.debug("StreamException  : while set speed  "
						+ e.getMessageId());
				e.printStackTrace();
			}

		} else {
			TestLog.debug("No STREAM_STARTED callBack : TestCase Fail");

		}

		if ((newState == StreamStateListener.STREAM_STOPPED)
				&& pauseCalled == true) {

			testCasePass = true;
			stall(0);
			TestLog.info("Test case pass");

		}

	}

	public void streamSpeedChanged(int streamType, int newSpeed) {
		TestLog.debug("StreamType : " + streamType + "and newSpeed : "
				+ newSpeed);

		if (streamType == StreamType.PLAYBACK && newSpeed == 0) {

			TestLog.info("wait for 10 min : Play back should stop");
			stall(10 * 60 * 1000);
			pauseCalled = true;
		}

	}

}
