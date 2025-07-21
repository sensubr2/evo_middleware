/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   MHC Droid
 *  Task/Module Name        :   com.nds.droid.app.testcases.OTTDrmVod
 *  File Name               :   DRMVOD_TestCase8_jumpnegvalue.java
 *  Author                  :   Mnajunath B
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTTDrmVod;

import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.stream.PlaybackConfig;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamPositionListener;
import com.nds.epg.stream.StreamPositionOrigin;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.stream.StreamUpdateEvent;
import com.nds.epg.stream.StreamUpdateListener;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.helper.ParameterExtractor;

/**
 * 
 *
 *
 *
 *
 *
 *
 *
 *
 *
 */
public class DRMVOD_013_jumpoutofbounds extends TestCase implements StreamUpdateListener, StreamStateListener, StreamPositionListener, TimerListener
{
	private String 			className = "DRMVOD_013_jumpoutofbounds: ";
	private PlaybackConfig 	playBackConfig;
	private boolean 		resultStatus;
	private boolean 		streamStarted;
	private boolean 		positionStatus;
	private int             duration;
	private int 			positionOrigin;
	private int 			positionOffset;
	private TimerManager    timerManager;
	private TestCaseParam   testCaseParam;
	
	private static final int START_PLAY    = 1;
	private static final int SET_POSITION  = 2;
	private static final int STOP_PLAY     = 3;
	private int nextStatus = START_PLAY;

	public boolean init(String sequenceId, TestCaseParam param)
	{
		boolean status = false;
		this.testCaseParam = param;
		
		TestLog.info(className + "Inside init()");
		TestLog.info(className + "OfferId : " + OTTDrmVodSuite.drmfreeOfferID1);
		TestLog.info(className + "Locator : " + OTTDrmVodSuite.drmfreeLocator1);
		
		try
		{
			positionOrigin = ParameterExtractor.getIntParamValue(testCaseParam, "POSITION_ORIGIN");
			positionOffset = ParameterExtractor.getIntParamValue(testCaseParam, "POSITION_OFFSET");
			TestLog.info(className + "POSITION_ORIGIN:" +positionOrigin+ " POSITION_OFFSET:" +positionOffset);
			
			playBackConfig = PlaybackConfig.getPlaybackConfig();
			playBackConfig.setOfferId(OTTDrmVodSuite.drmfreeOfferID1);
			playBackConfig.setContentEncryptionScheme(2);

			timerManager = new TimerManager();
			timerManager.registerTimerListener(this);
			TestLog.info(className + "Registered TimerManager");
		
			StreamManager.getInstance().registerListener(StreamListener.STREAM_UPDATE_LISTENER, this);
			TestLog.info(className + "Registered STREAM_UPDATE_LISTENER");
			
			StreamManager.getInstance().registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.info(className + "Registered STREAM_STATE_LISTENER");

			stall(OTTDrmVodSuite.STALL_30_SECS);
			timerManager.setWaitTime(OTTDrmVodSuite.STALL_2_SECS);
			status = true;
		}
		catch (InvalidParameterException e)
		{
			TestLog.info(className + "!!!!! InvalidParameterException:" + e.getMessageId());
		}
		catch (IllegalArgumentException e)
		{
			TestLog.info(className + "!!!!! IllegalArgumentException");
		}
		
		return status;
	}

	public void waitTimeComplete()
	{
		switch(nextStatus)
		{
			case START_PLAY:
				try
				{
					TestLog.info(className + "Starting VOD Playback");
					StreamManager.getInstance().playback(OTTDrmVodSuite.drmfreeLocator1, playBackConfig);

					nextStatus = SET_POSITION;
					stall(OTTDrmVodSuite.STALL_60_SECS);
				}
				catch (InvalidParameterException e)
				{
					TestLog.info(className + "!!!!! InvalidParameterException:" + e.getMessageId());
				} 
				catch (StreamException e)
				{
					TestLog.info(className + "!!!!! StreamException:" + e.getMessageId());
				}
				
				/* let continue to play for 1 min */
				timerManager.setWaitTime(OTTDrmVodSuite.STALL_30_SECS);
			break;

			case SET_POSITION:
				if(streamStarted)
				{
					try
					{
						duration = OTTDrmVodSuite.contentDuration;
						TestLog.info(className + "Get Stream Duration : " +duration);
						//duration = StreamManager.getInstance().getStream().getDuration();
						positionOffset = positionOffset + duration;
			
						TestLog.info(className + "Registered STREAM_POSITION_LISTENER");
						StreamManager.getInstance().registerListener(StreamListener.STREAM_POSITION_LISTENER, this);

						TestLog.info(className + "setPosition beyond duration, " + positionOffset);
						StreamManager.getInstance().getStream().setPosition(positionOrigin, positionOffset);
						TestLog.info(className + "Jumping Done");

						nextStatus = STOP_PLAY;
						stall(OTTDrmVodSuite.STALL_60_SECS);
					} 
					catch (InvalidParameterException e) 
					{
						TestLog.info(className + "!!!!! InvalidParameterException:" + e.getMessageId());
					} 
					catch (StreamException e)
					{
						TestLog.info(className + "!!!!! StreamException:" + e.getMessageId());
					}
				}
				timerManager.setWaitTime(OTTDrmVodSuite.STALL_30_SECS);
			break;

			case STOP_PLAY:
				if(positionStatus)
				{
					resultStatus = true;
					stall(0);
				}
			break;
		}
	}

	public void execute() 
	{
		TestLog.info(className + "Inside execute()");

		try
        {
        	TestLog.info(className + "STREAM Stopped");
            StreamManager.getInstance().getStream().stop();
        } 
        catch (StreamException e)
        {
            TestLog.info(className + "streamPositionChanged: !!!!! StreamException:" +e.getMessageId());
			resultStatus = false;
        }
        stall(OTTDrmVodSuite.STALL_30_SECS);
	}

	public void unInit() 
	{
		TestLog.info(className + "Inside Uninit()");

		try 
		{
			StreamManager.getInstance().deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			StreamManager.getInstance().deRegisterListener(StreamListener.STREAM_UPDATE_LISTENER, this);
			StreamManager.getInstance().deRegisterListener(StreamListener.STREAM_POSITION_LISTENER, this);
			timerManager.deRegisterTimerListener(this);
		} 
		catch (InvalidParameterException e)
		{
			TestLog.info(className + "!!!!! InvalidParameterException:" + e.getMessage()+ " MessageId:" + e.getMessageId());
			resultStatus = false;
		}
		
		if (resultStatus)
		{
            TestLog.info(className + "<<<<< TESTCASE PASSED >>>>>");
            setResult(PASS);
        }
        else
        {
            TestLog.info(className + "<<<<< TESTCASE FAILED >>>>>");
            setResult(FAIL);
        }
		
		playBackConfig = null;
		playBackConfig = null;
		timerManager = null;
		testCaseParam = null;
	}

	public void streamStateChanged(int streamType, int newState) 
	{

		TestLog.info(className + "***** streamStateChanged notification recieved *****");
		TestLog.info(className + "StreamType : " + streamType + " and NewState : " + newState);

		if ((newState == StreamStateListener.STREAM_STARTED) && (streamType == StreamType.PLAYBACK))
		{
			streamStarted = true;
			TestLog.info(className + "STREAM_STARTED");
			stall(OTTDrmVodSuite.STALL_30_SECS);
		}
	}

	public void streamPositionChanged(int positionOrigin, int positionOffset) 
	{
		TestLog.info(className + "***** streamPositionChanged notification recieved *****");
		TestLog.info("streamPositionChanged: positionOrigin:" + positionOrigin+ " and positionOffset:" + positionOffset);

		if ((positionOrigin == StreamPositionOrigin.END) && (0 == positionOffset))
		{
			TestLog.debug("streamPositionChanged: Stream EOF reached");
			positionStatus = true;
		}
		positionStatus = true;
	}

	public void streamUpdated(StreamUpdateEvent streamUpdateEvent)
	{
		TestLog.info(className + "***** streamUpdated notification recieved *****, StreamType:" +streamUpdateEvent.getStreamType());

		if (streamUpdateEvent.getReasonCode() == StreamUpdateEvent.REASON_CODE_PLAYBACK_BUFFER_UNDERFLOW)
		{
			TestLog.info(className + "**PLAYBACK BUFFER UNDERFLOW**, streamUpdated:" + streamUpdateEvent.getReasonCode());
		}
		else 
		if (streamUpdateEvent.getReasonCode() == StreamUpdateEvent.REASON_CODE_PLAYBACK_BUFFER_UNDERFLOW_RECOVERED) 
		{
			TestLog.info(className + "**PLAYBACK UNDERFLOW RECOVERED** streamUpdated:" + streamUpdateEvent.getReasonCode());
		}
	}
}
