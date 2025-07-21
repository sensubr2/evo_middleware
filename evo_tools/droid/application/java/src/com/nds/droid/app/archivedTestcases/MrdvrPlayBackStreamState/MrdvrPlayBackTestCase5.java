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
import com.nds.epg.stream.StreamPositionListener;
import com.nds.epg.stream.StreamPositionOrigin;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

/* Jump  to specified position */
public class MrdvrPlayBackTestCase5  extends TestCase
		implements StreamStateListener , StreamPositionListener {

	private StreamManager streamManager;
	private boolean streamStarted;
	private boolean status;
	private boolean isStreamPostionChangedNotificationRecieved;
	private boolean forwardjumpSucess;


	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog
				.info("Mrdvr_008_PlayBackMrdvrJumpToSpecifiedPostion : block :init() started");
		streamManager = StreamManager.getInstance();

		if (MrdvrPlayBackStreamStateSuite.xtvSecondEventLocator != null) {
			try {
				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				TestLog.info("Listenr regitered");
				streamManager.playback(MrdvrPlayBackStreamStateSuite.xtvSecondEventLocator,
						0);

				stall(15 * 1000);
				status = true;
			} catch (InvalidParameterException e) {
				TestLog
						.info("Mrdvr_008_PlayBackMrdvrJumpToSpecifiedPostion InvalidParameterException while play back ");
				e.printStackTrace();
			} catch (StreamException e) {
				TestLog
						.info("Mrdvr_008_PlayBackMrdvrJumpToSpecifiedPostion StreamException while play back "
								+ e.getMessageId());
				e.printStackTrace();
			}
		} else {
			TestLog
					.info("Mrdvr_008_PlayBackMrdvrJumpToSpecifiedPostion : block :init() no result from GSA");

		}
		TestLog
				.info("Mrdvr_008_PlayBackMrdvrJumpToSpecifiedPostion : block :init() end");
		return status;
	}

	public void execute() {
		TestLog
				.info("Mrdvr_008_PlayBackMrdvrJumpToSpecifiedPostion : block :Execute() start");

		TestLog
				.info("Mrdvr_008_PlayBackMrdvrJumpToSpecifiedPostion : block :Execute() streamStarted "
						+ streamStarted
						+ " isStreamEndNotificationRecieved "
						+ isStreamPostionChangedNotificationRecieved);

		if (isStreamPostionChangedNotificationRecieved) {
			TestLog
					.info("Mrdvr_008_PlayBackMrdvrJumpToSpecifiedPostion : block :Execute() Test case pass");
			setResult(PASS);
		} else {
			TestLog
					.info("Mrdvr_008_PlayBackMrdvrJumpToSpecifiedPostion : block :Execute() Test case fail");
			setResult(FAIL);
		}

		try {
			streamManager.getStream().stop();
			stall(5*1000);
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.info("stram state listner de registred");

			StreamManager.getInstance().deRegisterListener(
					StreamListener.STREAM_POSITION_LISTENER, this);

			TestLog.info("stram position listner de registred");
		} catch (InvalidParameterException e) {
			TestLog
					.info("InvalidParameterException while de-registering listner");
		} catch (StreamException e) {
				TestLog.info("StreamException : while stopping playback STREAM_STARTED callBack : ");
		} 

		TestLog
				.info("Mrdvr_008_PlayBackMrdvrJumpToSpecifiedPostion : block :Excute() end");
	}

	public void unInit() {

		streamManager = null;

	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.info("Callback for streamstateChanged");
		TestLog.info("StreamType : " + streamType + "and NewState : "
				+ newState);

		if ((newState == StreamStateListener.STREAM_STARTED) && !streamStarted
				&& StreamType.PLAYBACK == streamType) {

			streamStarted = true;
			try {
				StreamManager.getInstance().registerListener(
						StreamListener.STREAM_POSITION_LISTENER, this);
				streamManager.getStream().setPosition(StreamPositionOrigin.BEGINING, 2*1000);
				stall(20 * 1000);
				TestLog.info("STREAM_STARTED callBack : TestCase  Pass ");

			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException while set speed  ");
				e.printStackTrace();
			} catch (StreamException e) {
				TestLog.info("StreamException  : while set speed  "
						+ e.getMessageId());
				e.printStackTrace();
			}

		}else {
			TestLog.info("No STREAM_STARTED callBack : TestCase Fail");
			
		}

	}
	
	public void streamPositionChanged(int positionOrigin, int positionOffset) {
		TestLog.info("Inside Stream position changed");
		TestLog.info("position origin : " + positionOrigin
				+ " and position offset : " + positionOffset);

		if (positionOrigin == StreamPositionOrigin.CURRENT
				&& forwardjumpSucess == false) {
			forwardjumpSucess = true;
			try {
				streamManager.getStream().setPosition(StreamPositionOrigin.END,
						-2 * 1000);
				TestLog.info("STREAM_STARTED callBack : jump reverse  ");
				stall(20 * 1000);
			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException while set speed  ");
				e.printStackTrace();
			} catch (StreamException e) {
				TestLog.info("StreamException  : while set speed  "
						+ e.getMessageId());
				e.printStackTrace();
			}

		} else if (positionOrigin == StreamPositionOrigin.CURRENT
				&& forwardjumpSucess == true) {
			isStreamPostionChangedNotificationRecieved = true;
		} else {
			TestLog.info("Stream position is : " + positionOrigin);
		}

	}


	

	
	

}
