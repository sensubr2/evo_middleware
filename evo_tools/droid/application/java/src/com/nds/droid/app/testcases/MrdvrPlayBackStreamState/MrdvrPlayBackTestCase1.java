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
	Author  				: AJITH JOSEPH             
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
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

/* Normal play back */
public class MrdvrPlayBackTestCase1 extends TestCase
		implements StreamStateListener {

	private StreamManager streamManager;
	private boolean streamStarted;
	private boolean status;


	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("Mrdvr_001_PlayBackContentFromMrdvrServer : block :init() started");
		streamManager = StreamManager.getInstance();

		if (MrdvrPlayBackStreamStateSuite.xtvFirstEventLocator != null) {
			try {
				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				TestLog.info("Listenr regitered");
				System.out.println("AVJ not commented");
				streamManager.playback(MrdvrPlayBackStreamStateSuite.xtvFirstEventLocator,
						0);

				stall(15 * 1000);
				status = true;
			} catch (InvalidParameterException e) {
				TestLog
						.info("Mrdvr_001_PlayBackContentFromMrdvrServer InvalidParameterException while play back ");
				e.printStackTrace();
			} catch (StreamException e) {
				TestLog
						.info("Mrdvr_001_PlayBackContentFromMrdvrServer StreamException while play back "
								+ e.getMessageId());
				e.printStackTrace();
			}
		} else {
			TestLog
					.info("Mrdvr_001_PlayBackContentFromMrdvrServer : block :init() no result from GSA");

		}
		TestLog
				.info("Mrdvr_001_PlayBackContentFromMrdvrServer : block :init() end");
		return status;
	}

	public void execute() {
		TestLog
				.info("Mrdvr_001_PlayBackContentFromMrdvrServer : block :Execute() start");
		if (streamStarted) {
			TestLog
					.info("Mrdvr_001_PlayBackContentFromMrdvrServer : block :Execute() Test case pass");
			setResult(PASS);
		} else {
			TestLog
					.info("Mrdvr_001_PlayBackContentFromMrdvrServer : block :Execute() Test case fail");
			setResult(FAIL);
		}

		

		TestLog
				.info("Mrdvr_001_PlayBackContentFromMrdvrServer : block :Excute() end");
	}

	public void unInit() {

		TestLog.info("Callback for stoping");

		try {
			streamManager.getStream().stop();
			stall(5*1000);
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
		} catch (StreamException e) {
				TestLog.info("StreamException : while stopping playback STREAM_STARTED callBack : ");
		} catch (InvalidParameterException e) {
			TestLog
					.info("InvalidParameterException : unInit() : while de regisrting listener ");
			e.printStackTrace();
		}

		try {
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog
					.info("InvalidParameterException while de-registering listner");
		}

	  streamManager=null;
	  
	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.info("Callback for streamstateChanged");
		TestLog.info("StreamType : " + streamType + "and NewState : "
				+ newState);

		if ((newState == StreamStateListener.STREAM_STARTED) && !streamStarted
				&& StreamType.PLAYBACK == streamType) {

			streamStarted = true;
			TestLog.info("STREAM_STARTED callBack : TestCase  Pass ");
			
			stall(25000);

			
		}else {
			TestLog.info("No STREAM_STARTED callBack : TestCase Fail");
			
		}

		if ((newState == StreamStateListener.STREAM_STOPPED) && streamStarted) {
			TestLog.info("STREAM_STOPED callBack");
		}

	}

}
