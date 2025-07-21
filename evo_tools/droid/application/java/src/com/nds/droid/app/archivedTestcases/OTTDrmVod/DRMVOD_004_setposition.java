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
 *  File Name               :   DRMVOD_TestCase4_setposition.java
 *  Author                  :   Manjunath B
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
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.stream.StreamUpdateEvent;
import com.nds.epg.stream.StreamUpdateListener;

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
public class DRMVOD_004_setposition extends TestCase implements StreamUpdateListener, StreamStateListener 
{
	private String className = "DRMVOD_004_setposition: ";
	private boolean resultStatus;
	private PlaybackConfig playBackConfig;

	public boolean init(String sequenceId, TestCaseParam param) 
	{
		boolean status = false;
		
		TestLog.info(className + "Inside init()");

		TestLog.info(className + "OfferId : " + OTTDrmVodSuite.drmfreeOfferID1);
		TestLog.info(className + "Locator : " + OTTDrmVodSuite.drmfreeLocator1);
		
		try 
		{
			playBackConfig = PlaybackConfig.getPlaybackConfig();
			playBackConfig.setOfferId(OTTDrmVodSuite.drmfreeOfferID1);
			playBackConfig.setContentEncryptionScheme(2);
			playBackConfig.setPosition(PlaybackConfig.PLAYBACK_OFFSET_START);
		
			StreamManager.getInstance().registerListener(StreamListener.STREAM_UPDATE_LISTENER, this);
			TestLog.info(className + "Registered STREAM_UPDATE_LISTENER");
			StreamManager.getInstance().registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.info(className + "Registered STREAM_STATE_LISTENER");

			TestLog.info(className + "Playback started");
			StreamManager.getInstance().playback(OTTDrmVodSuite.drmfreeLocator1, playBackConfig);

			status = true;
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

		return status;
	}

	public void execute()
	{
		TestLog.info(className + "Inside execute()");

		if (resultStatus)
        {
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
            stall(OTTDrmVodSuite.STALL_30_SECS);
        }
	}

	public void unInit()
	{
		TestLog.info(className + "Inside Uninit()");

		try 
		{
			StreamManager.getInstance().deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			StreamManager.getInstance().deRegisterListener(StreamListener.STREAM_UPDATE_LISTENER, this);
		}
		catch (InvalidParameterException e) 
		{
			TestLog.info(className + "!!!!! InvalidParameterException:" +e.getMessage()+ " MessageId:" +e.getMessageId());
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
		TestLog.info(className + "StreamType:" +streamType+ " and NewState:" + newState);

		if ((newState == StreamStateListener.STREAM_STARTED) && (streamType == StreamType.PLAYBACK))
		{
			resultStatus = true;
			TestLog.info(className + className + "STREAM_STARTED");
		}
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
