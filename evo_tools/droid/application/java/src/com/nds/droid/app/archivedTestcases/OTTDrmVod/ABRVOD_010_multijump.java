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
 *  File Name               :   ABRVOD_TestCase10_multijump.java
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
import com.nds.epg.videoguard.ContentEncryptionScheme;

/**
 * 
 * 
 * @author asimarunavas
 * 
 * <br>
 *         <Strong>This <code>ABRVOD_010_multijump</code> test case to test the
 *         multiple jump functionality on VOD content </Strong> <br>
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
 *         <li>If the Stream State is playback then jump the Stream to negative
 *         60 sec from END using API
 *         StreamManager.getInstance().getStream().setPosition(
 *         StreamPositionOrigin.BEGINING, -60 * 1000);</li>
 *         <li><b>Check the notification in streamPositionChanged callback and
 *         now jump to 2min from START</b></li>
 *         </ol>
 *         </p>
 */
public class ABRVOD_010_multijump extends TestCase implements StreamStateListener, StreamPositionListener {

	private String className = "ABRVOD_010_multijump: ";
	private boolean resultStatus;
	private PlaybackConfig playBackConfig;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info(className + "OfferId : " + OTTDrmVodSuite.nonDrmOfferID1);
		TestLog.info(className + "Locator : " + OTTDrmVodSuite.nonDrmLocator1);

		playBackConfig = PlaybackConfig.getPlaybackConfig();
		playBackConfig.setOfferId(OTTDrmVodSuite.nonDrmOfferID1);
		playBackConfig.setContentEncryptionScheme(ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_NONE);

		try {

			StreamManager.getInstance().registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.info(className + "Registered STREAM_STATE_LISTENER");

			StreamManager.getInstance().playback(OTTDrmVodSuite.nonDrmLocator1, playBackConfig);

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
		try {

			TestLog.info(className + "Jumping Done");

			StreamManager.getInstance().getStream().setPosition(StreamPositionOrigin.BEGINING, (OTTDrmVodSuite.JUMP_2MIN));
			TestLog.info(className + "Jumping Done");
		} catch (InvalidParameterException e) {
			TestLog.info(className + "execute InvalidParameterException" + e.getMessageId());
		} catch (StreamException e) {
			TestLog.info(className + "execute StreamException" + e.getMessageId());
		}
		stall(OTTDrmVodSuite.STALL_30_SECS);
	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.info(className + "Callback for streamstateChanged");
		TestLog.info(className + "StreamType : " + streamType + "and NewState : " + newState);

		if ((newState == StreamStateListener.STREAM_STARTED) && streamType == StreamType.PLAYBACK) {

			TestLog.info(className + "STREAM_STARTED");

			try {
				StreamManager.getInstance().registerListener(StreamListener.STREAM_POSITION_LISTENER, this);
				StreamManager.getInstance().deRegisterListener(STREAM_STATE_LISTENER, this);
			} catch (InvalidParameterException e) {
				TestLog.info(className + "InvalidParameterException" + e.getMessage() + e.getMessageId());
			}
			
			stall(OTTDrmVodSuite.STALL_30_SECS);
		}

	}

	public void unInit() {
		TestLog.info(className + "Inside Uninit()");

		try {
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

	

	public void streamPositionChanged(int positionOrigin, int positionOffset) {
		TestLog.info("Inside StreamPositionChanged");
		TestLog.info("position origin : " + positionOrigin + " and position offset : " + positionOffset);

		if (positionOffset == ( (OTTDrmVodSuite.JUMP_2MIN))) {
			TestLog.info("Inside StreamPositionChanged inside multijump");
			try {

				StreamManager.getInstance().getStream().setPosition(StreamPositionOrigin.END, -(OTTDrmVodSuite.JUMP_2MIN));
				TestLog.info(className + "Jumping Done");
				resultStatus = true;
			} catch (InvalidParameterException e) {
				TestLog.info(className + "execute InvalidParameterException" + e.getMessageId());
			} catch (StreamException e) {
				TestLog.info(className + "execute StreamException" + e.getMessageId());
			}
			stall(OTTDrmVodSuite.STALL_60_SECS);
		}

	}
}
