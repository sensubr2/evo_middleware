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
 *  File Name               :   OTTDRM_041_CheckPriority.java
 *  Author                  :   Manjunath B
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTTDrmServices;

import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.DVBString;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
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
import com.nds.epg.videoguard.VideoGuardMessage;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;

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

public class OTTDRM_041_CheckPriority extends TestCase implements PlayerContextStatusListener, TimerListener
{
	private String 			className = "OTTDRM_041_CheckPriority: ";
	private boolean 		streamStarted = true;
	private boolean 		streamStopped;
	private boolean 		resultStatus;
	private boolean 		isSecondTune;
	private TimerManager  	timerManager;
	private PlayerContext 		playerContext;
	ServiceList serviceList;
	private ServiceSelector 	serviceSelector = new ServiceSelector();

	private static final int START_FIRST_PLAY  = 1;
	private static final int START_SECOND_PLAY = 2;
	private static final int STOP_PLAY  	   = 3;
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

			playerContext = PlayerContextManager.getInstance().getContext(0);
			playerContext.addListener(this);


			try 
			{
				serviceList = serviceSelector.createServiceList(DVBServiceFilter.SVC_TYPE_ALL_MASK);
			}
			catch (FeatureNotSupportedException e)
			{
				TestLog.info("In TC  FeatureNotSupportedException");
			} 
			catch (InvalidParameterException e)
			{
				TestLog.info("In TC  InvalidParameterException");
			} 
			catch (InvalidServiceFilterException e)
			{
				TestLog.info("In TC  InvalidServiceFilterException");
			}

			TestLog.info("SUITE->serviceList size is : " + serviceList.size());
			
			if (serviceList.size() > 0)
			{
				DVBString dVBString = null;
				Service service = null;
				
				for (int i = 0; i < serviceList.size(); i++)
				{
					try
					{
						service = (Service) serviceList.elementAt(i);
						dVBString = service.getName();
						String channelName = dVBString.getString();
						TestLog.info("Channel Name at index " + i + " =========================>" + channelName);
					}
					catch (InvalidServiceException e)
					{
						TestLog.info("In TC   in PRINT IllegalArgumentException" + e.getMessage());
					}
				}
			}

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
			TestLog.info(className + "!!!!!PlayerContextException:" + e.getMessageId());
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
				tuneToService(2);

				nextStatus = START_SECOND_PLAY;

				stall(60 * 1000);
				timerManager.setWaitTime(OTTDrmServicesSuite.STALL_30_SECS);
			break;

			case START_SECOND_PLAY:
				tuneToService(OTTDrmServicesSuite.UNAUTHORISED_SERVICE);

				nextStatus = STOP_PLAY;

				stall(60 * 1000);
				timerManager.setWaitTime(OTTDrmServicesSuite.STALL_30_SECS);
			break;

			case STOP_PLAY:
				stall(0);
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
		
		timerManager.deRegisterTimerListener(this);
		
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
		
		timerManager   = null;
	}

	private void tuneToService(int chNum)
	{
		try 
		{ 
			TestLog.info(className + "tuneToService -> chNum:" +chNum);
			serviceSelector.tuneToChannelByIndex(OTTDrmServicesSuite.CA_SERVICE);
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

		try
		{
			VideoGuardMessage msg = playerContext.getHighestPriorityVideoguardMessage();
			TestLog.info("@@@@@@@@@@@@@@ getHighestPriorityVideoguardMessage:" +msg.getNumber());
		}
		catch(PlayerContextException e)
		{
			TestLog.info(className + "@@@@@@@@@@@@@@ getHighestPriorityVideoguardMessage !!!!! PlayerContextException:" +e.getMessageId());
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
			TestLog.info(className + "STREAM_STARTED");
			streamStarted = true;
		}

		if( (streamStateVal == StreamStateEvent.STREAM_STATE_STOPPED) &&
			(streamTypeVal  == StreamStateEvent.STREAM_TYPE_LIVE) )
		{
			TestLog.info(className + "STREAM_STOPPED");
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
