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
 *  File Name               :   DRMVOD_012_getDrmDiagnostics.java
 *  Author                  :   Manjunath B
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTTDrmVod;

import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.diagnostics.ABRStreamingDiagnostics;
import com.nds.epg.diagnostics.DRMDiagnostics;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.DiagnosticsManager;
import com.nds.epg.stream.PlaybackConfig;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.videoguard.SACStatus;
import com.nds.epg.videoguard.VideoGuardException;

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
 */
public class DRMVOD_012_getDrmDiagnostics extends TestCase implements StreamStateListener 
{
	private String 		   			className 	= "DRMVOD_012_getDrmDiagnostics: ";
	private boolean 	   			streamStarted;
	private boolean 	   			resultStatus;
	private PlaybackConfig 			playBackConfig;
	private ABRStreamingDiagnostics abrStreamingDiagnostics;
	private DRMDiagnostics 			drmDiagnostics;
	private int                     sacStatus;
	private String					sacText;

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
		
			StreamManager.getInstance().registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.info(className + "Registered STREAM_STATE_LISTENER");
			
			StreamManager.getInstance().playback(OTTDrmVodSuite.drmfreeLocator1, playBackConfig);
			status = true;
		} 
		catch (InvalidParameterException e)
		{
			TestLog.info(className + "!!!!! InvalidParameterException:" + e.getMessageId());
		} 
		catch (StreamException e)
		{
			TestLog.info(className + "!!!!! StreamException:" + e.getMessageId());
		}
		stall(OTTDrmVodSuite.STALL_60_SECS);

		return status;
	}

	public void execute()
	{
		TestLog.info(className + "Inside execute()");
		if (streamStarted)
		{
			try 
			{
				abrStreamingDiagnostics = DiagnosticsManager.getInstance().getABRStreamingDiagnostics();
				
				TestLog.info(className + "Bit Rate execute in KBPS-->" + String.valueOf(abrStreamingDiagnostics.getCurrentStreamingRate()));
				TestLog.info(className + "Bit Rate getCurrentDecodedChunkBitRate-->" + String.valueOf(abrStreamingDiagnostics.getCurrentDecodedChunkBitRate()));
				TestLog.info(className + "Bit Rate getCurrentDecodedChunkNumber-->" + String.valueOf(abrStreamingDiagnostics.getCurrentDecodedChunkNumber()));
				TestLog.info(className + "Bit Rate getCurrentDecodedChunkSize-->" + String.valueOf(abrStreamingDiagnostics.getCurrentDecodedChunkSize()));
				TestLog.info(className + "Bit Rate getCurrentDownloadingChunkBitRate-->" + String.valueOf(abrStreamingDiagnostics.getCurrentDownloadingChunkBitRate()));
				TestLog.info(className + "Bit Rate getLastDownloadedChunkNumber-->" + String.valueOf(abrStreamingDiagnostics.getLastDownloadedChunkNumber()));
				TestLog.info(className + "Bit Rate getLastDownloadedChunkSize-->" + String.valueOf(abrStreamingDiagnostics.getLastDownloadedChunkSize()));
				TestLog.info(className + "getNumberOfAvailableBitRate-->" + String.valueOf(abrStreamingDiagnostics.getNumberOfAvailableBitRate()));

				drmDiagnostics = DiagnosticsManager.getInstance().getDRMDiagnostics();
				sacStatus = drmDiagnostics.getSACStatus().getStatus();
				sacText = drmDiagnostics.getSACStatus().getText();

				TestLog.info(className + "sacStatus:" +sacStatus+ "sacText:" +sacText);

				switch (sacStatus)
				{
					case SACStatus.SAC_STATUS_SUCCESS:
						TestLog.info(className + "<<< SAC_STATUS_SUCCESS >>>");
						resultStatus = true;
					break;
					
					case SACStatus.SAC_STATUS_COMMUNICATION_ERROR:
						TestLog.info("SAC_STATUS_COMMUNICATION_ERROR");
					break;
					
					case SACStatus.SAC_STATUS_DEVICE_LIMIT_EXCEEDED:
						TestLog.info("SAC_STATUS_DEVICE_LIMIT_EXCEEDED");
					break;
					
					case SACStatus.SAC_STATUS_DEVICE_PROBLEM_ERROR:
						TestLog.info("SAC_STATUS_DEVICE_PROBLEM_ERROR");
					break;
					
					case SACStatus.SAC_STATUS_INVALID_CREDENTIALS_ERROR:
						TestLog.info("SAC_STATUS_INVALID_CREDENTIALS_ERROR");
					break;
					
					case SACStatus.SAC_STATUS_NETWORK_ERROR:
						TestLog.info("SAC_STATUS_NETWORK_ERROR");
					break;
					
					case SACStatus.SAC_STATUS_SERVER_ERROR:
						TestLog.info("SAC_STATUS_COMMUNICATION_ERROR");
					break;
					
					case SACStatus.SAC_STATUS_UNKNOWN_ERROR:
						TestLog.info("SAC_STATUS_UNKNOWN_ERROR");
					break;
					
					case SACStatus.SAC_STATUS_USER_CREDENTIALS_ERROR:
						TestLog.info("SAC_STATUS_USER_CREDENTIALS_ERROR");
					break;
				}
			}
			catch (DiagnosticsException e)
			{
				TestLog.info(className + "!!!!! DiagnosticsException:" + e.getMessageId());
			}
			catch (VideoGuardException e)
			{
				TestLog.info(className + "!!!!! VideoGuardException:" + e.getExceptionId());
			}

			try
            {
            	TestLog.info(className + "STREAM Stopped");
                StreamManager.getInstance().getStream().stop();
            } 
            catch (StreamException e)
            {
                TestLog.info(className + "!!!!! StreamException:" +e.getMessageId());
				resultStatus = false;
            }
			
			stall(OTTDrmVodSuite.STALL_30_SECS);
		}
		else
			TestLog.info(className + "!!!!! Stream is not yet started");
	}

	public void unInit()
	{
		try
		{
			StreamManager.getInstance().deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
		} 
		catch (InvalidParameterException e)
		{
			TestLog.info(className + "!!!!! InvalidParameterException:" + e.getMessage() +" MessageId:"+ e.getMessageId());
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
		abrStreamingDiagnostics = null;
		drmDiagnostics = null;
	}
	
	public void streamStateChanged(int streamType, int newState)
	{
		TestLog.info(className + "***** streamStateChanged notification recieved *****");
		TestLog.info(className + "StreamType:" + streamType + " and NewState:" + newState);

		if ((newState == StreamStateListener.STREAM_STARTED) && streamType == StreamType.PLAYBACK)
		{
			streamStarted = true;
			TestLog.info(className + "STREAM_STARTED");
			stall(OTTDrmVodSuite.STALL_30_SECS);
		}
	}
}
