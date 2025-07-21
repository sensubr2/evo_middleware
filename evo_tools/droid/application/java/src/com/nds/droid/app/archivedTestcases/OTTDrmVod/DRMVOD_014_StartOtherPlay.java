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
 *  File Name               :   DRMVOD_014_StartOtherPlay.java
 *  Author                  :   Manjunath B
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTTDrmVod;

import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.stream.PlaybackConfig;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;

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

public class DRMVOD_014_StartOtherPlay extends TestCase implements StreamStateListener, TimerListener
{
	private String 			className = "DRMVOD_014_StartOtherPlay: ";
	private boolean 		streamStarted;
	private boolean 		streamStopped;
	private boolean 		resultStatus;	
	private PlaybackConfig 	playBackConfig;
	private TimerManager  	timerManager;

	private static final int START_FIRST_PLAY  = 1;
	private static final int STOP_FIRST_PLAY   = 2;
	private static final int START_SECOND_PLAY = 3;
	private static final int STOP_PLAY  	   = 4;
	private int nextStatus = START_FIRST_PLAY;
	
	public boolean init(String sequenceId, TestCaseParam param) 
	{
		boolean status = false;

		TestLog.info(className + "Inside init()");
		TestLog.info(className + "OfferId : " + OTTDrmVodSuite.drmfreeOfferID1);
		TestLog.info(className + "Locator : " + OTTDrmVodSuite.drmfreeLocator1);
		TestLog.info(className + "OfferId : " + OTTDrmVodSuite.drmfreeOfferID2);
		TestLog.info(className + "Locator : " + OTTDrmVodSuite.drmfreeLocator2);

		try 
		{
			timerManager = new TimerManager();
			timerManager.registerTimerListener(this);
			TestLog.info(className + "Registered TimerManager");
			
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
		catch (Exception e)
		{
			TestLog.info(className + "!!!!! General Exception:" + e.getMessage());
		}

		return status;
	}

	public void waitTimeComplete() 
	{
		switch(nextStatus)
		{
			case START_FIRST_PLAY:
				try 
				{
					playBackConfig = PlaybackConfig.getPlaybackConfig();
					playBackConfig.setOfferId(OTTDrmVodSuite.drmfreeOfferID1);
					playBackConfig.setContentEncryptionScheme(2);
			
					TestLog.info(className + "Starting VOD Playback");
					StreamManager.getInstance().playback(OTTDrmVodSuite.drmfreeLocator1, playBackConfig);
					
					nextStatus = STOP_FIRST_PLAY;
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

			case STOP_FIRST_PLAY:
				if(streamStarted)
				{
					try
			        {
			            StreamManager.getInstance().getStream().stop();
			            TestLog.info(className + "stream stopped");
						
						nextStatus = START_SECOND_PLAY;
						stall(OTTDrmVodSuite.STALL_60_SECS);
			        } 
			        catch (StreamException e)
			        {
			            TestLog.info(className + "!!!!! StreamException:" +e.getMessageId());
			        }
				}
				timerManager.setWaitTime(OTTDrmVodSuite.STALL_30_SECS);
			break;

			case START_SECOND_PLAY:
				if(streamStopped)
				{
					try 
					{ 
						streamStopped = false;
						streamStarted = false;
						playBackConfig = null;

						playBackConfig = PlaybackConfig.getPlaybackConfig();
						playBackConfig.setOfferId(OTTDrmVodSuite.drmfreeOfferID2);
						playBackConfig.setSpeed(100);
						playBackConfig.setContentEncryptionScheme(2);
						
						TestLog.info(className + "Starting second VOD Playback");
						StreamManager.getInstance().playback(OTTDrmVodSuite.drmfreeLocator2, playBackConfig);
						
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
				if(streamStarted)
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
        	TestLog.info(className + "stream stopped");
            StreamManager.getInstance().getStream().stop();
			
			stall(OTTDrmVodSuite.STALL_30_SECS);
        } 
        catch (StreamException e)
        {
            TestLog.info(className + "!!!!! StreamException:" +e.getMessageId());
			resultStatus= false;
        }
	}

	public void unInit() 
	{
		try 
		{
			StreamManager.getInstance().deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			timerManager.deRegisterTimerListener(this);
		} 
		catch (InvalidParameterException e)
		{
			TestLog.info(className + "!!!!! InvalidParameterException:" + e.getMessage() + " MessageId:"+ e.getMessageId());
			resultStatus = false;
		}
		
		if (resultStatus && streamStopped)
		{
            TestLog.info(className + "<<<<< TESTCASE PASSED >>>>>");
            setResult(PASS);
        }
        else
        {
            TestLog.info(className + "<<<<< TESTCASE FAILED >>>>>");
			TestLog.info(className + "resultStatus:" +resultStatus+ " streamStopped:" +streamStopped);
            setResult(FAIL);
        }
		
		playBackConfig = null;
		timerManager   = null;
	}


	public void streamStateChanged(int streamType, int newState) 
	{
		TestLog.info(className + "***** streamStateChanged notification recieved *****");
		TestLog.info(className + "StreamType:" + streamType + " and NewState:" + newState);

		if ((newState == StreamStateListener.STREAM_STARTED) && streamType == StreamType.PLAYBACK) 
		{
			TestLog.info(className + "STREAM_STARTED");
			streamStarted = true;
		}

		if ((newState == StreamStateListener.STREAM_STOPPED) && streamType == StreamType.PLAYBACK) 
		{
			TestLog.info(className + "STREAM_STOPPED");
			streamStopped = true;
		}
	}
}
