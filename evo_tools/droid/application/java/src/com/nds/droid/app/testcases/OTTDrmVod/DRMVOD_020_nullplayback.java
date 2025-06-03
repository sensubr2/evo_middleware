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
 *  File Name               :   DRMVOD_020_nullplayback.java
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
import com.nds.epg.stream.StreamManager;

/**
 * 
 * 
 *
 *
 *
 *
 *
 *
 */
public class DRMVOD_020_nullplayback extends TestCase
{
	private String 			className = "DRMVOD_020_nullplayback: ";
	private boolean 		resultStatus;
	private PlaybackConfig 	playBackConfig;

	public boolean init(String sequenceId, TestCaseParam param) 
	{
		TestLog.info(className + "Inside init()");
		TestLog.info(className + "offerID:" + OTTDrmVodSuite.drmfreeOfferID1);
		TestLog.info(className + "locator:" + OTTDrmVodSuite.drmfreeLocator1);
		
		playBackConfig = PlaybackConfig.getPlaybackConfig();
		playBackConfig.setOfferId(OTTDrmVodSuite.drmfreeOfferID1);
		playBackConfig.setContentEncryptionScheme(2);

		try 
		{
			TestLog.info(className + "Startesd palyback for NULL Locator");
			StreamManager.getInstance().playback(null, playBackConfig);
			TestLog.info(className + "!!!!!! Not recieved InvalidParameterException");
		} 
		catch (InvalidParameterException e)
		{
			TestLog.info(className + "InvalidParameterException, expected behaviour, MessageId:"+e.getMessageId());
			resultStatus = true;
		}
		catch (StreamException e)
		{
			TestLog.info(className + "!!!!! StreamException:" + e.getMessageId());
		}
		
		return resultStatus;
	}

	public void execute() 
	{
		TestLog.info(className + "Inside execute()");
		resultStatus = false;

		try 
		{
			TestLog.info(className + "Started palyback for NULL Playback Config");
			StreamManager.getInstance().playback(OTTDrmVodSuite.drmfreeLocator1, null);
			TestLog.info(className + "!!!!!! Not recieved InvalidParameterException");
		} 
		catch (InvalidParameterException e)
		{
			TestLog.info(className + "InvalidParameterException, expected behaviour, MessageId:"+e.getMessageId());
			resultStatus = true;
		}
		catch (StreamException e)
		{
			TestLog.info(className + "!!!!! StreamException:" + e.getMessageId());
		}
	}

	public void unInit()
	{
		TestLog.info(className + "Inside Uninit()");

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
}

