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
 *  File Name               :   DRMVOD_019_NavigateBwDrmVODAndIPServices.java
 *  Author                  :   Manjunath B
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTTDrmVod;

import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.stream.PlaybackConfig;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.core.FeatureNotSupportedException;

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

public class DRMVOD_019_NavigateBwDrmVODAndIPServices extends TestCase implements StreamStateListener, TimerListener
{
	private String 			className = "DRMVOD_019_NavigateBwDrmVODAndIPServices: ";
	private boolean 		vodStreamStarted = false;
	private boolean 		liveStreamStarted = true;
	private boolean 		streamStopped;
	private boolean 		resultStatus;
	private boolean 		isSecondTune;
	private PlaybackConfig 	playBackConfig;
	private TimerManager  	timerManager;
	private ServiceSelector serviceSelector;

	private static final int START_DRMVOD_PLAY  	= 1;
	private static final int START_IPSERVICE_PLAY   = 2;
	private static final int STOP_PLAY  	   		= 3;
	private int nextStatus = START_DRMVOD_PLAY;
	
	public boolean init(String sequenceId, TestCaseParam param) 
	{
		boolean status = false;

		try 
		{
			TestLog.info(className + "Inside init()");
			TestLog.info(className + "drmOfferID1 : " + OTTDrmVodSuite.drmfreeOfferID1);
			TestLog.info(className + "drmLocator1 : " + OTTDrmVodSuite.drmfreeLocator1);

			serviceSelector = new ServiceSelector();

			timerManager = new TimerManager();
			timerManager.registerTimerListener(this);
			TestLog.info(className + "Registered TimerManager");
			
			StreamManager.getInstance().registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.info(className + "Registered STREAM_STATE_LISTENER");

			status = createServiceList();

			stall(OTTDrmVodSuite.STALL_30_SECS);
			timerManager.setWaitTime(OTTDrmVodSuite.STALL_2_SECS);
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
			case START_DRMVOD_PLAY:
				if(liveStreamStarted)
				{
					try 
					{
						liveStreamStarted = false;
						playBackConfig = null;
						
						playBackConfig = PlaybackConfig.getPlaybackConfig();
						playBackConfig.setOfferId(OTTDrmVodSuite.drmfreeOfferID1);
						playBackConfig.setContentEncryptionScheme(2);
				
						TestLog.info(className + "Starting VOD Playback");
						StreamManager.getInstance().playback(OTTDrmVodSuite.drmfreeLocator1, playBackConfig);

						if(isSecondTune)
						{
							nextStatus = STOP_PLAY;
						}
						else
						{
							nextStatus = START_IPSERVICE_PLAY;
						}
						stall(OTTDrmVodSuite.STALL_2_MINS);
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
				/* let continue to play for 1 min */
				timerManager.setWaitTime(OTTDrmVodSuite.STALL_30_SECS);
			break;

			case START_IPSERVICE_PLAY:
				if(vodStreamStarted)
				{
					try 
					{ 
						vodStreamStarted = false;
						TestLog.info(className + "Starting IP service Playback:");
						serviceSelector.tuneToChannelByIndex(OTTDrmVodSuite.SRVC_INDX_OTT_DRM);
						
						nextStatus = START_DRMVOD_PLAY;
						isSecondTune = true;
						stall(OTTDrmVodSuite.STALL_2_MINS);
					}
					catch (InvalidLocatorException e) 
					{
						TestLog.info(className + "!!!!! InvalidParameterException:" + e.getMessageId());
					}
					catch (ServiceNotFoundException e)
					{
						TestLog.info(className + "!!!!! StreamException:" + e.getMessageId());
					}
					catch (IllegalArgumentException e) 
					{
						TestLog.info(className + "!!!!! IllegalArgumentException:");
					}
					catch (StreamException e)
					{
						TestLog.info(className + "!!!!! StreamException:" + e.getMessageId());
					}
				}
				timerManager.setWaitTime(OTTDrmVodSuite.STALL_30_SECS);
			break;

			case STOP_PLAY:
				if(vodStreamStarted)
				{
					resultStatus= true;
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
		serviceSelector = null;
	}


	public void streamStateChanged(int streamType, int newState) 
	{
		TestLog.info(className + "***** streamStateChanged notification recieved *****");
		TestLog.info(className + "StreamType:" + streamType + " and NewState:" + newState);

		if ((newState == StreamStateListener.STREAM_STARTED) && streamType == StreamType.PLAYBACK) 
		{
			TestLog.info(className + "VOD STREAM_STARTED");
			vodStreamStarted = true;
		}

		if ((newState == StreamStateListener.STREAM_STARTED) && streamType == StreamType.LIVE) 
		{
			TestLog.info(className + "LIVE STREAM_STARTED");
			liveStreamStarted = true;
		}

		if ((newState == StreamStateListener.STREAM_STOPPED) && streamType == StreamType.PLAYBACK) 
		{
			TestLog.info(className + "STREAM_STOPPED");
			streamStopped = true;
		}
	}

	private boolean createServiceList()
	{
		boolean 	status 		= false;
		ServiceList serviceList = null;
		
		try
		{
			DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
			serviceFilter.setDVBServiceTypeMask(DVBServiceFilter.SVC_TYPE_ALL_MASK);
		
			serviceList = SIManager.getInstance().getServiceList(serviceFilter);

			if (serviceList.size() > 0)
			{
				status = true;
				TestLog.info(className + "serviceList.size():" +serviceList.size());
			}
			else
				TestLog.info(className + "!!!!! serviceList:" +serviceList.size());
		}
		catch (FeatureNotSupportedException e) 
		{
			TestLog.info(className + "!!!!! FeatureNotSupportedException");
		}
		catch (InvalidParameterException e)
		{
			TestLog.info(className + "!!!!! InvalidParameterException");
		} 
		catch (InvalidServiceFilterException e) 
		{
			TestLog.info(className + "!!!!! InvalidServiceFilterException");
		}

		return status;
	}
}
