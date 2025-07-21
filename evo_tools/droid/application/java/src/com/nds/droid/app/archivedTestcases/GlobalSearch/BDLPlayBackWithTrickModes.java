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
 * 	File Name  				: BDLPlayBackWithTrickModes.java             
 * 	Author  				: GurPreet B & Raghavendra V R  
 * Description				: BDl event is Recorded in HDD, Initiate the Playback validate trickmodes.   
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

public class BDLPlayBackWithTrickModes extends TestCase implements
		StreamStateListener , StreamSpeedListener{

	private StreamManager streamManager;
	private boolean playBackStreamStarted;
	private boolean status;
	private boolean isSpeedMatch;
	private int speedToTwoX;
	private int speedToFourX;
	private int speedToEightX;
	private int speedToSixteenX;
	private int speedToThirtyX;
	

	public boolean init(String sequenceId, TestCaseParam param) {
		droidWait();

		TestLog
				.info("BDLPlayBackWithTrickModes : block :init() started");
		streamManager = StreamManager.getInstance();
		speedToTwoX=2000;
		speedToFourX=4000;
		speedToEightX=8000;
		speedToSixteenX=16000;
		speedToThirtyX=30000;
		
	
		if (BDLBookingRecording.xtvSecondEventLocator != null) {
			try {
	
				
				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				TestLog.info("Listenr regitered");
				streamManager.playback(
						BDLBookingRecording.xtvSecondEventLocator, 0);
				stall(20 * 1000);
				System.out.println("Raghu BDLPlayBackWithTrickModes.init()::3");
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
			TestLog.info("BDLPlayBackWithTrickModes : block :init() no second event from GSA");
		}
		TestLog.info("BDLPlayBackWithTrickModes : block :init() end");
		return status;
	}

	public void droidWait()
	{
		stall(15000);
	}
	public void execute() {
	
			TestLog
				.info("BDLPlayBackWithTrickModes : block :Execute() start ");

		TestLog
				.info("BDLPlayBackWithTrickModes : block :Execute()  playBackStreamStarted "
						+ playBackStreamStarted);

		TestLog
				.info("BDLPlayBackWithTrickModes : block :Execute()  isSpeedMatch "
						+ isSpeedMatch);

		if (isSpeedMatch) {
	
			TestLog
					.info("BDLPlayBackWithTrickModes : block :Execute() Test case pass");
			setResult(PASS);
		} else {
			TestLog
					.info("BDLPlayBackWithTrickModes : block :Execute() Test case fail");
			setResult(FAIL);
		}

		TestLog.info("BDLPlayBackWithTrickModes : block :Excute() end");
	}

	public void unInit() {

		TestLog
				.info("BDLPlayBackWithTrickModes : block :unInit() start");
		try {
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
	
			TestLog
					.info("BDLPlayBackWithTrickModes : block :unInit() deregistered STREAM_STATE_LISTENER");
			StreamManager.getInstance().deRegisterListener(
					STREAM_SPEED_LISTENER, this);
			TestLog
					.info("BDLPlayBackWithTrickModes : block :unInit() deregistered STREAM_SPEED_LISTENER");
		} catch (InvalidParameterException e) {
			TestLog
					.info("InvalidParameterException while de-registering listner");
		}

		streamManager = null;
		TestLog.info("BDLPlayBackWithTrickModes : block :unInit() end");
	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.debug("Callback for streamstateChanged");
		TestLog.debug("StreamType : " + streamType + " and NewState : "
				+ newState);
				if ((newState == StreamStateListener.STREAM_STARTED) && !playBackStreamStarted
				&& StreamType.PLAYBACK == streamType) {
	
				TestLog.info("Play back success");
				playBackStreamStarted = true;
		
		        try {
		        	//StreamManager.getInstance().registerListener(
		        			//StreamListener.STREAM_POSITION_LISTENER, this);
		        			StreamManager.getInstance().registerListener(StreamListener.STREAM_SPEED_LISTENER, this);
	
					//streamManager.registerListener(StreamListener.STREAM_MONITOR_LISTENER, this);
					streamManager.getStream().setSpeed(speedToTwoX);
					stall(4000*10);// Wait for the trickmode functionality
	
					streamManager.getStream().setSpeed(speedToFourX);
					stall(4000*10);// Wait for the trickmode functionality
	
					streamManager.getStream().setSpeed(speedToEightX);
					stall(4000*10);// Wait for the trickmode functionality
	
					streamManager.getStream().setSpeed(speedToSixteenX);
					stall(4000*10);// Wait for the trickmode functionality
	
					streamManager.getStream().setSpeed(speedToThirtyX);
					stall(4000*10);// Wait for the trickmode functionality
	
					
					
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
					.debug("No STREAM_STARTED callBack : TestCase Failed :BDLPlayBackWithTrickModes");

		}

	}

	
	public void streamSpeedChanged(int streamType, int newSpeed) {
		TestLog.debug("Stream Type " + streamType + "Current speed set "
				+ newSpeed);
		if (streamType == StreamType.PLAYBACK && newSpeed == speedToTwoX) {
	
			isSpeedMatch = true;
			
		} 
		
		else if (streamType == StreamType.PLAYBACK && newSpeed == speedToFourX) {
			isSpeedMatch = true;
	
			}
		else if(streamType == StreamType.PLAYBACK && newSpeed == speedToEightX){
			isSpeedMatch = true;
	
			
		}
		else if(streamType == StreamType.PLAYBACK && newSpeed == speedToSixteenX){
			isSpeedMatch = true;
	
			
		}
		else if(streamType == StreamType.PLAYBACK && newSpeed == speedToThirtyX){
			isSpeedMatch = true;
	
			
		}
		
		else {
			TestLog.debug("The speed set and speed retirved does not match");
		}
	}

}
