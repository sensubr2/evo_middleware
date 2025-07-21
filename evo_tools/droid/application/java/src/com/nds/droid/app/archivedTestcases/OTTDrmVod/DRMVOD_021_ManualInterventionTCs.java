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
 *  File Name               :   DRMVOD_021_ManualInterventionTCs.java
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
import com.nds.epg.stream.StreamSpeedListener;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.stream.StreamUpdateEvent;
import com.nds.epg.stream.StreamUpdateListener;
import com.nds.epg.stream.StreamPositionOrigin;
import com.nds.epg.stream.StreamPositionListener;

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
 *
 *
 *
 *
 *
 *
 */

public class DRMVOD_021_ManualInterventionTCs extends TestCase implements StreamUpdateListener, StreamStateListener, StreamSpeedListener, StreamPositionListener 
{
    private String          className = "DRMVOD_021_ManualInterventionTCs: ";
    private PlaybackConfig  playBackConfig;
    private boolean         streamStarted;
    private boolean         resultStatus;

    public boolean init(String sequenceId, TestCaseParam param)
    {
        TestLog.info(className + "Inside Init()");

        TestLog.info(className + "OfferId : " + OTTDrmVodSuite.drmfreeOfferID1);
        TestLog.info(className + "Locator : " + OTTDrmVodSuite.drmfreeLocator1);

        playBackConfig = PlaybackConfig.getPlaybackConfig();
        playBackConfig.setOfferId(OTTDrmVodSuite.drmfreeOfferID1);
		playBackConfig.setContentEncryptionScheme(2);

        try 
        {
            StreamManager.getInstance().registerListener(StreamListener.STREAM_UPDATE_LISTENER, this);
			TestLog.info(className + "Registered STREAM_UPDATE_LISTENER");
			
			StreamManager.getInstance().registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.info(className + "Registered STREAM_STATE_LISTENER");
			
			StreamManager.getInstance().registerListener(StreamListener.STREAM_SPEED_LISTENER, this);
			TestLog.info(className + "Registered STREAM_SPEED_LISTENER");

			StreamManager.getInstance().registerListener(StreamListener.STREAM_POSITION_LISTENER, this);
			TestLog.info(className + "Registered STREAM_POSITION_LISTENER");

            TestLog.info(className + "Playback API called");
            StreamManager.getInstance().playback(OTTDrmVodSuite.drmfreeLocator1, playBackConfig);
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
        
        return true;
    }

    public void execute()
    {
        TestLog.info(className + "Inside execute()");
        if (streamStarted)
        {
            try
            {
                StreamManager.getInstance().getStream().stop();
                TestLog.info(className + "stream stopped");
            } 
            catch (StreamException e)
            {
                TestLog.info(className + "!!!!! StreamException:" +e.getMessageId());
            }
            stall(OTTDrmVodSuite.STALL_30_SECS);
        }
    }

    public void unInit()
    {
        TestLog.info(className + "Inside uninit");

        try
        {
            StreamManager.getInstance().deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			StreamManager.getInstance().deRegisterListener(StreamListener.STREAM_UPDATE_LISTENER, this);
			StreamManager.getInstance().deRegisterListener(StreamListener.STREAM_SPEED_LISTENER, this);
			StreamManager.getInstance().deRegisterListener(StreamListener.STREAM_POSITION_LISTENER, this);
        } 
        catch (InvalidParameterException e)
        {
            TestLog.info(className + "!!!!! InvalidParameterException:" +e.getMessage()+ " :" +e.getMessageId());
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
    }

	public void streamStateChanged(int streamType, int newState)
    {
        TestLog.info(className + "***** streamStateChanged notification recieved *****");
        TestLog.info(className + "StreamType:" +streamType);

        if ((newState == StreamStateListener.STREAM_STARTED) && (streamType == StreamType.PLAYBACK))
        {
            streamStarted = true;
            TestLog.info(className + "newState = STREAM_STARTED");
            stall(OTTDrmVodSuite.STALL_30_SECS);
        }

        if (newState == StreamStateListener.STREAM_STOPPED)
        {
            TestLog.info(className + "newState = STREAM_STOPPED");
        }

		if (newState == StreamStateListener.STREAM_START_FAILED)
        {
            TestLog.info(className + "newState = STREAM_START_FAILED");
        }

		if (newState == StreamStateListener.STREAM_PAUSED)
        {
            TestLog.info(className + "newState = STREAM_PAUSED");
        }
    }

	public void streamPositionChanged(int positionOrigin, int positionOffset) 
	{
		TestLog.info(className + "***** streamPositionChanged notification recieved *****");
		TestLog.info(className + "positionOffset:" + positionOffset);

		if (positionOrigin == StreamPositionOrigin.CURRENT)
		{
			TestLog.info(className + "positionOrigin = StreamPositionOrigin.CURRENT");
		}

		if (positionOrigin == StreamPositionOrigin.BEGINING)
		{
			TestLog.info(className + "positionOrigin = StreamPositionOrigin.BEGINING");		
		}

		if (positionOrigin == StreamPositionOrigin.END)
		{
			TestLog.info(className + "positionOrigin = StreamPositionOrigin.END");		
		}

		if (positionOrigin == StreamPositionOrigin.REACHED_NEW_EVENT)
		{
			TestLog.info(className + "positionOrigin = StreamPositionOrigin.REACHED_NEW_EVENT");		
		}

		if (positionOrigin == StreamPositionOrigin.SERVER_BUFFER_DEPTH_EXPIRED)
		{
			TestLog.info(className + "positionOrigin = StreamPositionOrigin.SERVER_BUFFER_DEPTH_EXPIRED");		
		}
	}

	public void streamUpdated(StreamUpdateEvent streamUpdateEvent)
	{
		TestLog.info(className + "***** streamUpdated notification recieved *****, StreamType:" +streamUpdateEvent.getStreamType());

		if (streamUpdateEvent.getReasonCode() == StreamUpdateEvent.REASON_CODE_PLAYBACK_BUFFER_UNDERFLOW)
		{
			TestLog.info(className + "**REASON_CODE_PLAYBACK_BUFFER_UNDERFLOW**, streamUpdated:" + streamUpdateEvent.getReasonCode());
		}
 
		if (streamUpdateEvent.getReasonCode() == StreamUpdateEvent.REASON_CODE_PLAYBACK_BUFFER_UNDERFLOW_RECOVERED) 
		{
			TestLog.info(className + "**REASON_CODE_PLAYBACK_BUFFER_UNDERFLOW_RECOVERED** streamUpdated:" + streamUpdateEvent.getReasonCode());
		}

		if (streamUpdateEvent.getReasonCode() == StreamUpdateEvent.REASON_CODE_HTTP_REQUEST_TIMED_OUT) 
		{
			TestLog.info(className + "**REASON_CODE_HTTP_REQUEST_TIMED_OUT** streamUpdated:" + streamUpdateEvent.getReasonCode());
		}
	}

	public void streamSpeedChanged(int streamType, int newSpeed)
	{
		TestLog.info(className + "***** streamSpeedChanged notification recieved *****");
		TestLog.info(className + "StreamType:" + streamType + " and newSpeed:" + newSpeed);
	}
}
