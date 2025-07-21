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
 * 	File Name  				: Mrdvr_002_PlayBackWithTrickModes.java             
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

/* Trick Mode */
public class MrdvrPlayBackTestCase2 extends TestCase implements
		StreamStateListener , StreamSpeedListener{

	private StreamManager streamManager;
	private boolean playBackStreamStarted;
	private boolean status;
	private boolean isSpeedMatch;
	private int speedToBeSet;
	

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("Mrdvr_002_PlayBackWithTrickModes : block :init() started");
		streamManager = StreamManager.getInstance();
		speedToBeSet=2000;
		if (MrdvrPlayBackStreamStateSuite.xtvSecondEventLocator != null) {
			try {
				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				TestLog.info("Listenr regitered");
				streamManager.playback(
						MrdvrPlayBackStreamStateSuite.xtvSecondEventLocator, 0);
				stall(20 * 1000);

				status = true;
			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException while play back ");
				e.printStackTrace();
			} catch (StreamException e) {
				TestLog.info("StreamException while play back "
						+ e.getMessageId());
				e.printStackTrace();
			}
		} else {
			status = false;
			TestLog.info("Mrdvr_000_PlayBackWithTrickModes : block :init() no second event from GSA");
		}
		TestLog.info("Mrdvr_000_PlayBackWithTrickModes : block :init() end");
		return status;
	}

	public void execute() {
		TestLog
				.info("Mrdvr_000_PlayBackWithTrickModes : block :Execute() start ");

		TestLog
				.info("Mrdvr_000_PlayBackWithTrickModes : block :Execute()  playBackStreamStarted "
						+ playBackStreamStarted);

		TestLog
				.info("Mrdvr_000_PlayBackWithTrickModes : block :Execute()  isSpeedMatch "
						+ isSpeedMatch);

		if (isSpeedMatch) {
			TestLog
					.info("Mrdvr_000_PlayBackWithTrickModes : block :Execute() Test case pass");
			setResult(PASS);
		} else {
			TestLog
					.info("Mrdvr_000_PlayBackWithTrickModes : block :Execute() Test case fail");
			setResult(FAIL);
		}

		TestLog.info("Mrdvr_000_PlayBackWithTrickModes : block :Excute() end");
	}

	public void unInit() {

		TestLog
				.info("Mrdvr_000_PlayBackWithTrickModes : block :unInit() start");
		try {
			streamManager.getStream().stop();
			stall(5*1000);
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			TestLog
					.info("Mrdvr_000_PlayBackWithTrickModes : block :unInit() deregistered STREAM_STATE_LISTENER");
			streamManager.deRegisterListener(StreamListener.STREAM_SPEED_LISTENER, this);
			TestLog
					.info("Mrdvr_000_PlayBackWithTrickModes : block :unInit() deregistered STREAM_SPEED_LISTENER");
		} catch (InvalidParameterException e) {
			TestLog
					.info("InvalidParameterException while de-registering listner");
		} catch (StreamException e) {
			TestLog.
				info("StreamException : while stopping playback STREAM_STARTED callBack : ");
		} 

		streamManager = null;
		TestLog.info("Mrdvr_000_PlayBackWithTrickModes : block :unInit() end");
	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.info("Callback for streamstateChanged");
		TestLog.info("StreamType : " + streamType + " and NewState : "
				+ newState);

		if ((newState == StreamStateListener.STREAM_STARTED) && !playBackStreamStarted
				&& StreamType.PLAYBACK == streamType) {
				TestLog.info("Play back success");
				playBackStreamStarted = true;
		
		        try {
					TestLog.info("Registering for speed notification");
					streamManager.registerListener(StreamListener.STREAM_SPEED_LISTENER, this);
					streamManager.getStream().setSpeed(speedToBeSet);
					stall(7 * 1000);
				} catch (InvalidParameterException e) {
					TestLog.info("InvalidParameterException while set Speed ");
					e.printStackTrace();
				} catch (StreamException e) {
					TestLog.info("StreamException while set speed "
							+ e.getMessageId());
					e.printStackTrace();
				}
		} else {
			TestLog
					.info("No STREAM_STARTED callBack : TestCase Failed :Mrdvr_000_PlayBackWithTrickModes");

		}

	}

	
	public void streamSpeedChanged(int streamType, int newSpeed) {
		TestLog.info("Stream Type " + streamType + "Current speed set "
				+ newSpeed);
		if (streamType == StreamType.PLAYBACK && newSpeed == speedToBeSet) {
			isSpeedMatch = true;
		} else {
			TestLog.info("The speed set and speed retirved does not match");
		}
		stall(3 * 1000);
	}

}
