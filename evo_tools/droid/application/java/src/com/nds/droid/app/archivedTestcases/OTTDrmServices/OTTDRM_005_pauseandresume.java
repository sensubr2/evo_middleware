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
 *  Task/Module Name        :   com.nds.droid.app.testcases.DRMVOD
 *  File Name               :   DRMVOD_TestCase2_pauseandresume.java
 *  Author                  :   Manjunath B
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTTDrmServices;

import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.diagnostics.ABRStreamingDiagnostics;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.DiagnosticsManager;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.epg.stream.PlaybackConfig;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamSpeedListener;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.stream.StreamUpdateEvent;
import com.nds.epg.stream.StreamUpdateListener;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.appbase.InvalidLocatorException;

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

public class OTTDRM_005_pauseandresume extends TestCase implements StreamStateListener, StreamSpeedListener, TimerListener
{
	private String className = "OTTDRM_005_pauseandresume: ";
	private ServiceSelector 	serviceSelector = null;
	private boolean streamStarted;
	private boolean pauseStatus;
	private boolean resumeStatus;
	private boolean resultStatus;
	private PlaybackConfig playBackConfig;
	private TimerManager  timerManager;
	private ABRStreamingDiagnostics drmStreamingDiagnostics;

	private static final int START_PLAY  = 1;
	private static final int PAUSE_PLAY  = 2;
	private static final int RESUME_PLAY = 3;
	private static final int STOP_PLAY   = 4;
	private int nextStatus = START_PLAY;
	
	public boolean init(String sequenceId, TestCaseParam param) 
	{
		boolean status = false;

		TestLog.info(className + "Inside init()");
		
		try 
		{
			serviceSelector = new ServiceSelector();
			
			timerManager = new TimerManager();
			timerManager.registerTimerListener(this);
			TestLog.info(className + "Registered TimerManager");
			
			StreamManager.getInstance().registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.info(className + "Registered STREAM_STATE_LISTENER");
			
			StreamManager.getInstance().registerListener(StreamListener.STREAM_SPEED_LISTENER, this);
			TestLog.info(className + "Registered STREAM_SPEED_LISTENER");

			stall(OTTDrmServicesSuite.STALL_30_SECS);
			timerManager.setWaitTime(10 * 1000);
			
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
			case START_PLAY:
				try 
				{ 
					TestLog.info(className + "serviceSelector tuneToChannel");
					serviceSelector.tuneToChannelByIndex(OTTDrmServicesSuite.DRM_SERVICE1);
					
					nextStatus = PAUSE_PLAY;
					stall(OTTDrmServicesSuite.STALL_2_MINS);
				}
				catch (IllegalArgumentException e)
				{
					TestLog.info("IllegalArgumentException:" + e.getMessage());
				} 
				catch (ServiceNotFoundException e)
				{
					TestLog.info("IllegalArgumentException:" + e.getMessage());
				}
				catch (InvalidLocatorException e)
				{
					TestLog.info("InvalidLocatorException:" + e.getMessage());
				}
				catch (StreamException e)
				{
					TestLog.info("StreamException:" + e.getMessage());
				}
				
				/* let continue to play for 1 min */
				timerManager.setWaitTime(OTTDrmServicesSuite.STALL_30_SECS);
			break;

			case PAUSE_PLAY:
				if(streamStarted)
				{
					try 
					{
						TestLog.info(className + "Set stream to PAUSE state");
						StreamManager.getInstance().getStream().setSpeed(OTTDrmServicesSuite.STREAM_SPEED_PAUSE);

						stall(OTTDrmServicesSuite.STALL_60_SECS);
						nextStatus = RESUME_PLAY;
					} 
					catch (StreamException e) 
					{
						TestLog.info(className + "!!!!! StreamException:" + e.getMessageId());
					} 
					catch (InvalidParameterException e) 
					{
						TestLog.info(className + "!!!!! InvalidParameterException:" + e.getMessageId());
					}
				}
				timerManager.setWaitTime(OTTDrmServicesSuite.STALL_30_SECS);
			break;

			case RESUME_PLAY:
				if(pauseStatus)
				{
					try
					{
						TestLog.info(className + "set stream to NORMAL state");
						StreamManager.getInstance().getStream().setSpeed(OTTDrmServicesSuite.STREAM_SPEED_NORMAL);

						stall(OTTDrmServicesSuite.STALL_60_SECS);
						nextStatus = STOP_PLAY;
					} 
					catch (StreamException e)
					{
						TestLog.info(className + "!!!!! StreamException:" + e.getMessageId());
					} 
					catch (InvalidParameterException e)
					{
						TestLog.info(className + "!!!!! InvalidParameterException:" + e.getMessageId());
					}
				}
				timerManager.setWaitTime(OTTDrmServicesSuite.STALL_30_SECS);
			break;

			case STOP_PLAY:
				if(resumeStatus) resultStatus = true;
			break;
		}
	}

	public void execute() 
	{
		TestLog.info(className + "Inside execute()");

		try
        {
            StreamManager.getInstance().getStream().stop();
            TestLog.info(className + "stream stopped");
        } 
        catch (StreamException e)
        {
            TestLog.info(className + "!!!!! StreamException:" +e.getMessageId());
			resultStatus = false;
        }
        stall(OTTDrmServicesSuite.STALL_30_SECS);
	}

	public void unInit() 
	{
		try 
		{
			StreamManager.getInstance().deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			StreamManager.getInstance().deRegisterListener(StreamListener.STREAM_SPEED_LISTENER, this);

			timerManager.deRegisterTimerListener(this);
		} 
		catch (InvalidParameterException e)
		{
			TestLog.info(className + "!!!!! InvalidParameterException:" + e.getMessage() + e.getMessageId());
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

		timerManager = null;
		playBackConfig = null;
		drmStreamingDiagnostics = null;
	}


	public void streamStateChanged(int streamType, int newState) 
	{
		TestLog.info(className + "***** streamStateChanged notification recieved *****");
		TestLog.info(className + "StreamType:" + streamType + " and NewState:" + newState);

		if ((newState == StreamStateListener.STREAM_STARTED) && streamType == StreamType.LIVE) 
		{
			TestLog.info(className + "STREAM_STARTED");
			streamStarted = true;
		}
	}

	public void streamSpeedChanged(int streamType, int newSpeed) 
	{
		int getSpeed = 0;
		TestLog.info(className + "***** streamSpeedChanged notification recieved *****");
		TestLog.info(className + "StreamType:" + streamType + " and newSpeed:" + newSpeed);

		try
		{
            getSpeed = StreamManager.getInstance().getStream().getPosition();
            TestLog.info(className + "streamPositionChanged: getPosition:" +getSpeed);
        } 
        catch (StreamException e)
        {
            TestLog.info(className + "!!!!! StreamException:" +e.getMessageId());
        }

		if (streamType == StreamType.LIVE && newSpeed == OTTDrmServicesSuite.STREAM_SPEED_PAUSE) 
		{
			TestLog.info(className + "Stream speed is PAUSED");
			pauseStatus = true;

			try 
			{
				drmStreamingDiagnostics = DiagnosticsManager.getInstance().getABRStreamingDiagnostics();
				TestLog.info(className + "Bit Rate streamSpeedChanged inside in KBPS:" + String.valueOf(drmStreamingDiagnostics.getCurrentStreamingRate()));
			} 
			catch (DiagnosticsException e)
			{
				TestLog.info(className + "!!!!! DiagnosticsException:" + e.getMessageId());
			}
		}
		else
		if (streamType == StreamType.LIVE && newSpeed == OTTDrmServicesSuite.STREAM_SPEED_NORMAL)
		{
			resumeStatus = true;
			TestLog.info(className + "Stream speed is NORMAL");
		}
	}
}
