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
 *  File Name               :   OTTDRM_012_HybridOnPauseStartNewPlay.java
 *  Author                  :   Manjunath B
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTTDrmServices;

import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.stream.PlaybackConfig;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamSpeedListener;
import com.nds.epg.stream.StreamType;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.epg.playercontext.PlayerContext;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextEvent;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.PlayerContextManager;
import com.nds.epg.playercontext.PlayerContextStatusListener;
import com.nds.epg.playercontext.StreamStateEvent;
import com.nds.epg.playercontext.ViewingStatusEvent;
import com.nds.epg.playercontext.TuneStatusEvent;
import com.nds.epg.playercontext.ComponentStatusEvent;
import com.nds.epg.playercontext.CADRMStatusEvent;
import com.nds.epg.videoguard.VideoGuardException;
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

public class OTTDRM_032_HybridOnPauseStartNewPlay extends TestCase implements StreamStateListener, PlayerContextStatusListener, StreamSpeedListener, TimerListener
{
	private String 			className = "OTTDRM_032_HybridOnPauseStartNewPlay: ";
	private boolean 		streamStarted;
	private boolean 		streamStopped;
	private boolean 		pauseStatus;
	private boolean 		resultStatus;	
	private PlaybackConfig 	playBackConfig;
	private TimerManager  	timerManager;
	private PlayerContext 		playerContext;
	private ServiceSelector 	serviceSelector = new ServiceSelector();

	private static final int START_FIRST_PLAY  = 1;
	private static final int PAUSE_PLAY		   = 2;
	private static final int START_SECOND_PLAY = 3;
	private static final int STOP_PLAY  	   = 4;
	private int nextStatus = START_FIRST_PLAY;
	
	public boolean init(String sequenceId, TestCaseParam param) 
	{
		boolean status = false;

		TestLog.info(className + "Inside init()");
		try 
		{
			timerManager = new TimerManager();
			timerManager.registerTimerListener(this);
			TestLog.info(className + "Registered TimerManager");
			
			StreamManager.getInstance().registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.info(className + "Registered STREAM_STATE_LISTENER");

			playerContext = PlayerContextManager.getInstance().getContext(0);
			playerContext.addListener(this);
			status = true;

			stall(OTTDrmServicesSuite.STALL_30_SECS);
			timerManager.setWaitTime(10 * 1000);
			
			status = true;
		} 
		catch (InvalidParameterException e)
		{
			TestLog.info(className + "!!!!! InvalidParameterException:" + e.getMessageId());
		} 
		catch (PlayerContextException e)
		{
			TestLog.info(className + "init() !!!!!PlayerContextException:" + e.getMessageId());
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
					TestLog.info(className + "Start service");
					serviceSelector.tuneToChannelByIndex(OTTDrmServicesSuite.SRVC_INDX_OTT_DRM);
					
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
						StreamManager.getInstance().registerListener(StreamListener.STREAM_SPEED_LISTENER, this);
						TestLog.info(className + "Registered STREAM_SPEED_LISTENER");
			
						TestLog.info(className + "Set stream to PAUSE state");
						StreamManager.getInstance().getStream().setSpeed(OTTDrmServicesSuite.STREAM_SPEED_PAUSE);

						stall(OTTDrmServicesSuite.STALL_60_SECS);
						nextStatus = START_SECOND_PLAY;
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

			case START_SECOND_PLAY:
				if(pauseStatus)
				{
					try 
					{ 
						streamStarted = false;
						playBackConfig = null;
						
						TestLog.info(className + "Starting second Service");
						serviceSelector.tuneToChannelByIndex(OTTDrmServicesSuite.SRVC_INDX_CA_SCRAMBLED);
						
						nextStatus = STOP_PLAY;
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
				}
				timerManager.setWaitTime(OTTDrmServicesSuite.STALL_30_SECS);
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

			playerContext.removeListener(this);
			
			stall(OTTDrmServicesSuite.STALL_30_SECS);
        } 
        catch (StreamException e)
        {
            TestLog.info(className + "!!!!! StreamException:" +e.getMessageId());
			resultStatus= false;
        }
	}

	public void unInit() 
	{
		TestLog.info(className + "Inside unInit()");
		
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

		if ((newState == StreamStateListener.STREAM_STARTED) && streamType == StreamType.LIVE) 
		{
			TestLog.info(className + "STREAM_STARTED");
			//streamStarted = true;
		}

		if ((newState == StreamStateListener.STREAM_STOPPED) && streamType == StreamType.LIVE) 
		{
			TestLog.info(className + "STREAM_STOPPED");
			//streamStopped = true;
		}
	}

	public void streamSpeedChanged(int streamType, int newSpeed) 
	{
		TestLog.info(className + "***** streamSpeedChanged notification recieved *****");
		TestLog.info(className + "StreamType:" + streamType + " and newSpeed:" + newSpeed);

		if (streamType == StreamType.LIVE && newSpeed == OTTDrmServicesSuite.STREAM_SPEED_PAUSE) 
		{
			TestLog.info(className + "Stream speed is PAUSED");
			pauseStatus = true;
		}
	}

	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) 
	{
		TestLog.info("***** INSIDE receivePlayerContextUpdate *****");
		
		int type = playerContextEvent.getType();
		TestLog.info("playerContextEvent type:" +type);

		if(type == PlayerContextEventType.EVENT_TYPE_STREAM_STATE)
		{
			validateStreamStateEvent(playerContextEvent);
		}

		if(type == PlayerContextEventType.EVENT_TYPE_VIEWING_STATUS)
		{
			validateDrmStatusEvent(playerContextEvent);
		}

		if(type == PlayerContextEventType.EVENT_TYPE_TUNE_STATUS)
		{
			validateTuneStatus(playerContextEvent);
		}

		if(type == PlayerContextEventType.EVENT_TYPE_COMPONENT_STATUS)
		{
			validateComponentStatus(playerContextEvent);
		}
	}

	public void validateStreamStateEvent(PlayerContextEvent playerContextEvent)
	{
		int streamStateVal = ((StreamStateEvent)playerContextEvent).getState();
		TestLog.info(className +"[validateStreamStateEvent] streamStateVal:" + streamStateVal);
	
		int streamTypeVal = ((StreamStateEvent)playerContextEvent).getStreamType();
		TestLog.info(className +"[validateStreamStateEvent] streamTypeVal:" + streamTypeVal);

		if( (streamStateVal == StreamStateEvent.STREAM_STATE_STARTED) &&
			(streamTypeVal  == StreamStateEvent.STREAM_TYPE_LIVE) )
		{
			TestLog.info(className + "[validateStreamStateEvent] STREAM STARTED");
			streamStarted = true;
		}
		if( (streamStateVal == StreamStateEvent.STREAM_STATE_STOPPED) &&
			(streamTypeVal  == StreamStateEvent.STREAM_TYPE_LIVE) )
		{
			TestLog.info(className + "[validateStreamStateEvent] STREAM STOPPED");
			streamStopped = true;
		}
	}

	public void validateDrmStatusEvent(PlayerContextEvent playerContextEvent)
	{
		int CAMsg = ((CADRMStatusEvent) playerContextEvent).getMessage().getNumber();
		TestLog.info(className + "[validateDrmStatusEvent] CAMsg:" + CAMsg);

		int contentProtectionCode = ((CADRMStatusEvent) playerContextEvent).getContentProtectionScheme();
		TestLog.info(className +"[validateDrmStatusEvent] contentProtectionCode:" + contentProtectionCode);

		try
		{
			TestLog.info(className + "[receivePlayerContextUpdate] CAMsgText:" + ((CADRMStatusEvent) playerContextEvent).getMessage().getText());
		}
		catch(VideoGuardException e)
		{
			TestLog.info(className + "[receivePlayerContextUpdate] !!!!!VideoGuardException:" +e.getExceptionId());
		}
		catch(Exception e)
		{
			TestLog.info(className + "[receivePlayerContextUpdate] !!!!!Exception:");
		}
	}

	public void validateTuneStatus(PlayerContextEvent playerContextEvent)
	{
		TestLog.info(className +"[validateTuneStatus] TuneStatusEvent:" +((TuneStatusEvent) playerContextEvent).getStatus());
	}

	public void validateComponentStatus(PlayerContextEvent playerContextEvent)
	{
		TestLog.info(className +"[validateComponentStatus] getComponentType:"   +((ComponentStatusEvent) playerContextEvent).getComponentType());
		TestLog.info(className +"[validateComponentStatus] getComponentStatus:" +((ComponentStatusEvent) playerContextEvent).getComponentStatus());
	}
}
