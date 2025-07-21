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
 *  File Name               :   DRMVOD_003_checkPauseStatus.java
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

public class DRMVOD_003_checkPauseStatus extends TestCase implements StreamStateListener 
{
    private String          className = "DRMVOD_003_checkPauseStatus: ";
    private PlaybackConfig  playBackConfig;
    private boolean         streamStarted;
    private boolean         streamStopped;
	private boolean         streamPaused;

    public boolean init(String sequenceId, TestCaseParam param)
    {
        TestLog.info(className + "Inside Init()");

        TestLog.info(className + "OfferId : " + OTTDrmVodSuite.drmfreeOfferID1);
        TestLog.info(className + "Locator : " + OTTDrmVodSuite.drmfreeLocator1);

        playBackConfig = PlaybackConfig.getPlaybackConfig();
        playBackConfig.setOfferId(OTTDrmVodSuite.drmfreeOfferID1);
		playBackConfig.setContentEncryptionScheme(2);
		playBackConfig.setSpeed(OTTDrmVodSuite.STREAM_SPEED_PAUSE);

        try 
        {
            StreamManager.getInstance().registerListener(StreamListener.STREAM_STATE_LISTENER, this);
            TestLog.info(className + "Registered STREAM_STATE_LISTENER");
			
            TestLog.info(className + "playback API called");
            StreamManager.getInstance().playback(OTTDrmVodSuite.drmfreeLocator1, playBackConfig);
            stall(OTTDrmVodSuite.STALL_30_SECS);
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
		
        if (streamStarted || streamPaused)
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
        } 
        catch (InvalidParameterException e)
        {
            TestLog.info(className + "!!!!! InvalidParameterException:" +e.getMessage()+ " MessageId:" +e.getMessageId());
        }

        if (streamStarted && streamStopped)
        {
            TestLog.info(className + "<<<<< TESTCASE PASSED >>>>>");
            setResult(PASS);
        }
        else
        {
            TestLog.info(className + "<<<<< TESTCASE FAILED >>>>>");
			TestLog.info(className + "streamPaused:" +streamPaused+ " streamStopped:" +streamStopped);
            setResult(FAIL);
        }
        
        playBackConfig = null;
    }

	public void streamStateChanged(int streamType, int newState)
    {
        TestLog.info(className + "***** streamStateChanged notification recieved *****");

		TestLog.info(className + "StreamType:" +streamType+ " and NewState:" +newState);

        if ((newState == StreamStateListener.STREAM_STARTED) && (streamType == StreamType.PLAYBACK))
        {
            streamStarted = true;
            TestLog.info(className + "STREAM_STARTED");
            stall(OTTDrmVodSuite.STALL_30_SECS);
        }

        if ((newState == StreamStateListener.STREAM_STOPPED) && (streamType == StreamType.PLAYBACK))
        {
            streamStopped = true;
            TestLog.info(className + "STREAM_STOPPED");
        }

		if ((newState == StreamStateListener.STREAM_PAUSED) && (streamType == StreamType.PLAYBACK))
        {
            streamPaused = true;
            TestLog.info(className + "STREAM_PAUSED");
        }
    }
}
