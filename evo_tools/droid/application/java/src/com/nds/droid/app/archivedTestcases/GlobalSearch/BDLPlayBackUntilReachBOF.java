package com.nds.droid.app.testcases.GlobalSearch;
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
 * 	File Name  				: BDLPlayBackUntilReachBOF.java             
 * 	Author  				: Raghu            
 *  Description				: BDL event is recorded in HDD
 *  						: Play back the Recorded event
 *  						: Verify upon Reaching the begining of the file if everything is ok 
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
import com.nds.epg.stream.Stream;

public class BDLPlayBackUntilReachBOF extends TestCase
		implements StreamStateListener , StreamPositionListener {

	private StreamManager streamManager;
	private boolean streamStarted;
	private boolean status;
	private Stream stream;
	private boolean isStreamBeginingNotificationRecieved;


	public boolean init(String sequenceId, TestCaseParam param) {
		droidWait();
		
		TestLog
				.info("BDLPlayBackUntilReachBOF : block :init() started");
		streamManager = StreamManager.getInstance();

		if (BDLBookingRecording.xtvFirstEventLocator != null) {
			try {
		
				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				TestLog.info("Listenr regitered");
		
				streamManager.playback(BDLBookingRecording.xtvFirstEventLocator,
						0);

				stall(15 * 1000);// After playback has started , Wait for 15 Seconds
				status = true;
		
			} catch (InvalidParameterException e) {
				TestLog
						.info("BDLPlayBackUntilReachBOF InvalidParameterException while play back ");
				e.printStackTrace();
			} catch (StreamException e) {
				TestLog
						.info("BDLPlayBackUntilReachBOF StreamException while play back "
								+ e.getMessageId());
				e.printStackTrace();
			}
		} else {
			TestLog
					.info("BDLPlayBackUntilReachBOF : block :init() no result from GSA");

		}
		TestLog
				.info("BDLPlayBackUntilReachBOF : block :init() end");
		return status;
	}

	public void droidWait()
	{
		stall(15000);
		
	}
	public void execute() {
		TestLog
				.info("BDLPlayBackUntilReachBOF : block :Execute() start");

		TestLog
				.info("BDLPlayBackUntilReachBOF : block :Execute() streamStarted "
						+ streamStarted
						+ " isStreamEndNotificationRecieved "
						+ isStreamBeginingNotificationRecieved);

		if (isStreamBeginingNotificationRecieved) {
			TestLog
					.info("BDLPlayBackUntilReachBOF : block :Execute() Test case pass");
			setResult(PASS);
		} else {
			TestLog
					.info("BDLPlayBackUntilReachBOF : block :Execute() Test case fail");
			setResult(FAIL);
		}

		TestLog
				.info("BDLPlayBackUntilReachBOF : block :Excute() end");
	}

	public void unInit() {

		try {
		
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.info("stram state listner de registred");

			StreamManager.getInstance().deRegisterListener(
					StreamListener.STREAM_POSITION_LISTENER, this);

			TestLog.info("stram position listner de registred");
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
						StreamListener.STREAM_POSITION_LISTENER, this);
				stream = streamManager.getStream();
				//stream.setPosition(StreamPositionOrigin.BEGINING,0);
				streamManager.getStream().setSpeed(-3000);
				stall(30 * 1500);//Wait for the Trickmode to happen to reach begining of the File
		
				TestLog.debug("STREAM_STARTED callBack : TestCase  Pass ");

			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException while set speed  ");
				e.printStackTrace();
			} catch (StreamException e) {
				TestLog.debug("StreamException  : while set speed  "
						+ e.getMessageId());
				e.printStackTrace();
			}

		}else {
			TestLog.debug("No STREAM_STARTED callBack : TestCase Fail");
			
		}

	}

	
	public void streamPositionChanged(int positionOrigin, int positionOffset) {
		
		TestLog.debug("Inside Stream position changed");
		TestLog.debug("position origin : " + positionOrigin
				+ " and position offset : " + positionOffset);

		if (positionOrigin == StreamPositionOrigin.BEGINING) {
			isStreamBeginingNotificationRecieved = true;
			stall(0);
			TestLog.debug("Stream positon BEGINING : Testcase passed");
			
		} else {
			TestLog.debug("Stream position is : " + positionOrigin);
			
		}

	}

}
