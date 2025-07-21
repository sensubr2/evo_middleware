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
 *  File Name               :   ABRVOD_TestCase9_multistart.java
 *  Author                  :   Asim Arunava Sahoo
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTTDrmVod;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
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
import com.nds.epg.videoguard.ContentEncryptionScheme;

/**
 * 
 * 
 * @author asimarunavas
 * 
 * <br>
 *         <Strong>This <code>ABRVOD_009_playtwodifferentVODcontent</code> test
 *         case to Play two VOD content in One Test Case </Strong> <br>
 *         <strong>Steps:</strong>
 *         <p>
 *         <ol>
 *         <li>Get OfferID and Locator from SUITE</li>
 *         <li>create PlaybackConfig instance using
 *         PlaybackConfig.getPlaybackConfig()</li>
 *         <li>Set the offerId in PlaybackConfig instance using API
 *         playBackConfig.setOfferId(offerId);</li>
 *         <li>Register STREAM_STATE_LISTENER, STREAM_UPDATE_LISTENER,
 *         STREAM_SPEED_LISTENER listeners</li>
 *         <li>Play the VOD content using API
 *         StreamManager.getInstance().playback(locator, playBackConfig)</li>
 *         <li><b>Check the notification in streamStateChanged callback </b></li>
 *         <li>If the Stream State is playback then pause the VOD playback</li>
 *         <li><b>Check the notification for pause in streamSpeedChanged
 *         callback </b></li>
 *         <li>Play the VOD file again in streamSpeedChanged notification</li>
 *         </ol>
 *         </p>
 */
public class ABRVOD_009_playtwodifferentVODcontent extends TestCase implements StreamUpdateListener, StreamStateListener, StreamSpeedListener {

	private String className = "ABRVOD_009_playtwodifferentVODcontent: ";
	private boolean streamStarted;
	private boolean resultStatus;
	private PlaybackConfig playBackConfig;
	private boolean multiPlay;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(className + "OfferId : " + OTTDrmVodSuite.nonDrmOfferID1);
		TestLog.info(className + "Locator : " + OTTDrmVodSuite.nonDrmLocator1);

		playBackConfig = PlaybackConfig.getPlaybackConfig();
		playBackConfig.setOfferId(OTTDrmVodSuite.nonDrmOfferID1);
		playBackConfig.setContentEncryptionScheme(ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_NONE);
		
		try {

			StreamManager.getInstance().registerListener(StreamListener.STREAM_UPDATE_LISTENER, this);
			TestLog.info(className + "Registered STREAM_UPDATE_LISTENER");
			StreamManager.getInstance().registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.info(className + "Registered STREAM_STATE_LISTENER");
			StreamManager.getInstance().registerListener(StreamListener.STREAM_SPEED_LISTENER, this);
			TestLog.info(className + "Registered STREAM_SPEED_LISTENER");
			StreamManager.getInstance().playback(OTTDrmVodSuite.nonDrmLocator1, playBackConfig);

		} catch (InvalidParameterException e) {
			TestLog.info(className + "InvalidParameterException" + e.getMessageId());
		} catch (StreamException e) {
			TestLog.info(className + "StreamException" + e.getMessageId());
		} catch (Exception e) {
			TestLog.info(className + "General Exception" + e.getMessage());
		}
		stall(OTTDrmVodSuite.STALL_30_SECS);

		return true;
	}

	public void execute() {
		TestLog.info(className + "Inside execute");
		if (streamStarted) {
			try {
				TestLog.info(className + className + "set speed zero");
				StreamManager.getInstance().getStream().setSpeed(0);
			} catch (StreamException e) {
				TestLog.info(className + className + "StreamException" + e.getMessageId());
			} catch (InvalidParameterException e) {
				TestLog.info(className + className + "InvalidParameterException" + e.getMessageId());
			}
			stall(OTTDrmVodSuite.STALL_30_SECS);
		}

	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.info(className + "Callback for streamstateChanged");
		TestLog.info(className + "StreamType : " + streamType + "and NewState : " + newState);

		if ((newState == StreamStateListener.STREAM_STARTED) && streamType == StreamType.PLAYBACK) {

			streamStarted = true;
			TestLog.info(className + "STREAM_STARTED");
			stall(OTTDrmVodSuite.STALL_30_SECS);
		}
		if ((newState == StreamStateListener.STREAM_STARTED) && streamType == StreamType.PLAYBACK && multiPlay) {

			resultStatus = true;
			TestLog.info(className + "STREAM_STARTED Second Time");
			stall(OTTDrmVodSuite.STALL_30_SECS);
		}

	}

	public void unInit() {

		try {
			StreamManager.getInstance().deRegisterListener(STREAM_STATE_LISTENER, this);
			StreamManager.getInstance().deRegisterListener(STREAM_UPDATE_LISTENER, this);
			StreamManager.getInstance().deRegisterListener(STREAM_SPEED_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.info(className + className + "InvalidParameterException" + e.getMessage() + e.getMessageId());
		}
		if (resultStatus) {
			TestLog.info(className + "TESTCASE PASSED");
			setResult(PASS);
		} else {
			TestLog.info(className + "TESTCASE FAILED");
			setResult(FAIL);
		}
		playBackConfig = null;
	}

	public void streamUpdated(StreamUpdateEvent streamUpdateEvent) {
		TestLog.info(className + "streamUpdateEvent.getStreamType()::" + streamUpdateEvent.getStreamType());
		if (streamUpdateEvent.getReasonCode() == StreamUpdateEvent.REASON_CODE_PLAYBACK_BUFFER_UNDERFLOW) {
			TestLog.info(className + "streamUpdated" + streamUpdateEvent.getReasonCode());
		} else if (streamUpdateEvent.getReasonCode() == StreamUpdateEvent.REASON_CODE_PLAYBACK_BUFFER_UNDERFLOW_RECOVERED) {
			TestLog.info(className + "streamUpdated" + streamUpdateEvent.getReasonCode());
		}

	}

	public void streamSpeedChanged(int streamType, int newSpeed) {

		TestLog.info(className + "Callback for streamSpeedChanged");
		TestLog.info(className + "StreamType : " + streamType + "and newSpeed : " + newSpeed);
		if (streamType == StreamType.PLAYBACK && newSpeed == 0) {
			try {
				TestLog.info(className + "Playing  inside streamSpeedChanged");

				TestLog.info(className + "OfferId : " + OTTDrmVodSuite.nonDrmOfferID2);
				TestLog.info(className + "Locator : " + OTTDrmVodSuite.nonDrmLocator2);

				playBackConfig.setOfferId(OTTDrmVodSuite.nonDrmOfferID2);
				playBackConfig.setContentEncryptionScheme(ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_NONE);
				StreamManager.getInstance().playback(OTTDrmVodSuite.nonDrmLocator2, playBackConfig);
				
				multiPlay = true;
				stall(OTTDrmVodSuite.STALL_60_SECS);
			} catch (InvalidParameterException e) {
				TestLog.info(className + "InvalidParameterException" + e.getMessageId());
			} catch (StreamException e) {
				TestLog.info(className + "StreamException" + e.getMessageId());
			}
		}
	}

}
