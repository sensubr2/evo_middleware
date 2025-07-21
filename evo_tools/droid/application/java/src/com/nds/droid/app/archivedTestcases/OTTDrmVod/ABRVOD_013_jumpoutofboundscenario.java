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
 *  File Name               :   ABRVOD_TestCase7_jumpposvalue.java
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
import com.nds.epg.stream.StreamPositionListener;
import com.nds.epg.stream.StreamPositionOrigin;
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
 *         <Strong>This <code>ABRVOD_011_jumpoutofboundscenario</code> test case
 *         to test the negative jump scenario on VOD content</Strong> <br>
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
 *         <li><b>Check the Stream Started notification in streamStateChanged
 *         callback </b></li>
 *         <li>If the Stream State is playback then jump the Stream to 2min from
 *         END using API StreamManager.getInstance().getStream().setPosition(
 *         StreamPositionOrigin.END, 2 * 60 * 1000);</li>
 *         <li><b>Check the notification for pause in streamPositionChanged
 *         callback </b></li>
 *         </ol>
 *         </p>
 */
public class ABRVOD_013_jumpoutofboundscenario extends TestCase implements StreamUpdateListener, StreamStateListener, StreamPositionListener {

	private String className = "ABRVOD_013_jumpoutofboundscenario: ";
	private boolean resultStatus;
	private PlaybackConfig playBackConfig;

	private boolean streamStarted;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info(className + "OfferId : " + OTTDrmVodSuite.nonDrmOfferID2);
		TestLog.info(className + "Locator : " + OTTDrmVodSuite.nonDrmLocator2);

		playBackConfig = PlaybackConfig.getPlaybackConfig();
		playBackConfig.setOfferId(OTTDrmVodSuite.nonDrmOfferID2);
		playBackConfig.setContentEncryptionScheme(ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_NONE);
		
		try {

			StreamManager.getInstance().registerListener(StreamListener.STREAM_UPDATE_LISTENER, this);
			TestLog.info(className + "Registered STREAM_UPDATE_LISTENER");
			StreamManager.getInstance().registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.info(className + "Registered STREAM_STATE_LISTENER");

			StreamManager.getInstance().playback(OTTDrmVodSuite.nonDrmLocator2, playBackConfig);

		} catch (InvalidParameterException e) {
			TestLog.info(className + "init():: InvalidParameterException" + e.getMessageId());
		} catch (StreamException e) {
			TestLog.info(className + "init():: StreamException" + e.getMessageId());
		}
		stall(OTTDrmVodSuite.STALL_30_SECS);

		return true;
	}

	public void execute() {
		TestLog.info(className + "Inside execute");
		if (streamStarted) {
			TestLog.info(className + "Jumping 30 sec from END ");
			try {

				StreamManager.getInstance().getStream().setPosition(StreamPositionOrigin.END, 30000);

				TestLog.info(className + "Jumping Done");
			} catch (InvalidParameterException e) {
				TestLog.info(className + "execute InvalidParameterException" + e.getMessageId());
			} catch (StreamException e) {
				TestLog.info(className + "execute StreamException" + e.getMessageId());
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
			TestLog.info(className + "Registered STREAM_POSITION_LISTENER");
			try {
				StreamManager.getInstance().registerListener(StreamListener.STREAM_POSITION_LISTENER, this);
			} catch (InvalidParameterException e) {
				TestLog.info(className + "init():: InvalidParameterException" + e.getMessageId());
			}

		}
		stall(OTTDrmVodSuite.STALL_30_SECS);
	}

	public void unInit() {
		TestLog.info(className + "Inside Uninit()");

		try {
			StreamManager.getInstance().deRegisterListener(STREAM_STATE_LISTENER, this);
			StreamManager.getInstance().deRegisterListener(STREAM_UPDATE_LISTENER, this);
			StreamManager.getInstance().deRegisterListener(STREAM_POSITION_LISTENER, this);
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

	public void streamUpdated(StreamUpdateEvent streamUpdateEvent) {
		TestLog.info(className + "streamUpdateEvent.getStreamType()::" + streamUpdateEvent.getStreamType());
		if (streamUpdateEvent.getReasonCode() == StreamUpdateEvent.REASON_CODE_PLAYBACK_BUFFER_UNDERFLOW) {
			TestLog.info(className + "streamUpdated" + streamUpdateEvent.getReasonCode());
		} else if (streamUpdateEvent.getReasonCode() == StreamUpdateEvent.REASON_CODE_PLAYBACK_BUFFER_UNDERFLOW_RECOVERED) {
			TestLog.info(className + "streamUpdated" + streamUpdateEvent.getReasonCode());
		}

	}

	public void streamPositionChanged(int positionOrigin, int positionOffset) {
		TestLog.info("Inside StreamPositionChanged");
		TestLog.info("position origin : " + positionOrigin + " and position offset : " + positionOffset);
		stall(OTTDrmVodSuite.STALL_60_SECS);
		resultStatus = true;

	}
}