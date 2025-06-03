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
 *  File Name               :   ABR_VOD_TestCase1_playbackstop.java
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
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.videoguard.ContentEncryptionScheme;

/**
 * 
 * 
 * @author asimarunavas
 * 
 * <br>
 *         <Strong>This <code>ABRVOD_001_playbackstop</code> test case to test
 *         the play and stop a VOD content </Strong> <br>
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
 *         <li>If the Stream State is playback then stop the VOD playback</li>
 *         <li><b>Check the notification for stop in streamStateChanged callback
 *         </b></li>
 *         </ol>
 *         </p>
 */

public class ABRVOD_001_playbackstop extends TestCase implements StreamStateListener {

	private String className = "ABRVOD_001_playbackstop: ";
	private PlaybackConfig playBackConfig;
	private boolean streamStarted;
	private boolean resultStatus;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info(className + "Inside Init()");

		TestLog.info(className + "OfferId : " + OTTDrmVodSuite.nonDrmOfferID1);
		TestLog.info(className + "Locator : " + OTTDrmVodSuite.nonDrmLocator1);

		playBackConfig = PlaybackConfig.getPlaybackConfig();
		playBackConfig.setOfferId(OTTDrmVodSuite.nonDrmOfferID1);
		playBackConfig.setContentEncryptionScheme(ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_NONE);

		try {

			StreamManager.getInstance().registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.info(className + "Registered STREAM_STATE_LISTENER");

			TestLog.info(className + "playback API called");
			StreamManager.getInstance().playback(OTTDrmVodSuite.nonDrmLocator1, playBackConfig);
			stall(OTTDrmVodSuite.STALL_30_SECS);
		} catch (InvalidParameterException e) {
			TestLog.info(className + "InvalidParameterException" + e.getMessageId());
		} catch (StreamException e) {
			TestLog.info(className + "StreamException" + e.getMessageId());
		}
		return true;
	}

	public void execute() {
		if (streamStarted) {

			try {
				StreamManager.getInstance().getStream().stop();
				TestLog.info(className + "set speed zero");
			} catch (StreamException e) {
				TestLog.info(className + "StreamException" + e.getMessageId());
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

		if ((newState == StreamStateListener.STREAM_STOPPED)) {
			resultStatus = true;
			TestLog.info(className + "STREAM_STOPPED");
		}

	}

	public void unInit() {
		TestLog.info(className + "Inside uninit");

		try {
			StreamManager.getInstance().deRegisterListener(STREAM_STATE_LISTENER, this);

		} catch (InvalidParameterException e) {
			TestLog.info(className + "InvalidParameterException" + e.getMessage() + e.getMessageId());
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

}
