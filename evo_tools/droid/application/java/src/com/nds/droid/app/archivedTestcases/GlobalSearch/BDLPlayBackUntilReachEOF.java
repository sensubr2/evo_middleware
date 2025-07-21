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
 *  Task/Module Name   		: com.nds.droid.app.testcases.GlobalSearch   	  
 * 	File Name  				: BDLPlayBackUntilReachEOF.java             
 * 	Author  				: Raghavendra & Gurpreet             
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
import com.nds.epg.stream.Stream;

public class BDLPlayBackUntilReachEOF extends TestCase
		implements StreamStateListener , StreamPositionListener {

	private StreamManager streamManager;
	private boolean streamStarted;
	private boolean status;
	private Stream stream;
	private boolean isStreamEndNotificationRecieved;


	public boolean init(String sequenceId, TestCaseParam param) {
		droidWait();
		
			TestLog
				.info("BDLPlayBackUntilReachEOF : block :init() started");
		streamManager = StreamManager.getInstance();

		if (BDLBookingRecording.xtvSecondEventLocator != null) {
			try {
				
				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				TestLog.info("Listenr regitered");
				streamManager.playback(BDLBookingRecording.xtvSecondEventLocator,
						0);

				stall(20 * 1000);
				status = true;
			} catch (InvalidParameterException e) {
				TestLog
						.info("BDLPlayBackUntilReachEOF InvalidParameterException while play back ");
				e.printStackTrace();
			} catch (StreamException e) {
				TestLog
						.info("BDLPlayBackUntilReachEOF StreamException while play back "
								+ e.getMessageId());
				e.printStackTrace();
			}
		} else {
			TestLog
					.info("BDLPlayBackUntilReachEOF : block :init() no result from GSA");

		}
		TestLog
				.info("BDLPlayBackUntilReachEOF : block :init() end");
		return status;
	}
	public void droidWait()
	{
		stall(15000);
		
	}

	public void execute() {
		TestLog
				.info("BDLPlayBackUntilReachEOF : block :Execute() start");

		TestLog
				.info("BDLPlayBackUntilReachEOF : block :Execute() streamStarted "
						+ streamStarted
						+ " isStreamEndNotificationRecieved "
						+ isStreamEndNotificationRecieved);

		if (isStreamEndNotificationRecieved) {
			
			TestLog
					.info("BDLPlayBackUntilReachEOF : block :Execute() Test case pass");
			setResult(PASS);
		} else {
			TestLog
					.info("BDLPlayBackUntilReachEOF : block :Execute() Test case fail");
			setResult(FAIL);
		}

		TestLog
				.info("BDLPlayBackUntilReachEOF : block :Excute() end");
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
				//streamManager.getStream().setSpeed(3000);
				stream = streamManager.getStream();
				stream.setPosition(StreamPositionOrigin.END, 0);
				stall(3 * 60000);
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
	
		  if (positionOrigin == StreamPositionOrigin.END) {
			isStreamEndNotificationRecieved = true;
			stall(0);
			TestLog.debug("Stream positon BEGINING : Testcase passed");
			
		} else {
			
			TestLog.debug("Stream position is : " + positionOrigin);
			
		}

	}

}
