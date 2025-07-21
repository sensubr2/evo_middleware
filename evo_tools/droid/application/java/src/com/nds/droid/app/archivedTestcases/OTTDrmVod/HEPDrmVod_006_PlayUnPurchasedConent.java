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
 *  File Name               :   HEPDrmVod_006_PlayUnPurchasedConent.java
 *  Author                  :   Manjunath B
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTTDrmVod;

import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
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

public class HEPDrmVod_006_PlayUnPurchasedConent extends TestCase implements
		StreamStateListener, TimerListener {
	private String className = "HEPDrmVod_006_PlayUnPurchasedConent: ";
	private boolean streamStarted = false;
	private PlaybackConfig playBackConfig = null;
	private TimerManager timerManager = null;

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;

		TestLog.info(className + "Inside Init()");
		TestLog
				.info(className + "OfferId   : "
						+ OTTDrmVodSuite.drmHepOfferID3);
		TestLog
				.info(className + "Locator   : "
						+ OTTDrmVodSuite.drmHepLocator3);
		TestLog.info(className + "boxChipId : " + OTTDrmVodSuite.boxChipId);

		try {
			timerManager = new TimerManager();
			timerManager.registerTimerListener(this);
			TestLog.info(className + "Registered registerTimerListener");

			StreamManager.getInstance().registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.info(className + "Registered STREAM_STATE_LISTENER");

			stall(10 * 1000);
			timerManager.setWaitTime(5 * 1000);
			status = true;
		} catch (InvalidParameterException e) {
			TestLog.info(className + "!!!!! InvalidParameterException:"
					+ e.getMessageId());
		}

		return status;
	}

	public void waitTimeComplete() {
		playBackConfig = PlaybackConfig.getPlaybackConfig();
		playBackConfig.setOfferId(OTTDrmVodSuite.drmHepOfferID3);
		playBackConfig.setSpeed(100);
		playBackConfig
				.setContentEncryptionScheme(ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_VG_DRM);

		try {
			TestLog.info(className + "playback API called");
			StreamManager.getInstance().playback(OTTDrmVodSuite.drmHepLocator3,
					playBackConfig);
			stall(30 * 1000);
		} catch (InvalidParameterException e) {
			TestLog.info(className + "!!!!! InvalidParameterException:"
					+ e.getMessageId());
		} catch (StreamException e) {
			TestLog.info(className + "!!!!! StreamException:"
					+ e.getMessageId());
		}
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.info(className
				+ "***** streamStateChanged notification recieved *****");
		TestLog.info(className + "StreamType:" + streamType + " and NewState:"
				+ newState);

		if ((newState == StreamStateListener.STREAM_STARTED)
				&& (streamType == StreamType.PLAYBACK)) {
			streamStarted = true;
			TestLog.info(className + "STREAM_STARTED");
			TestLog.info(className + "Stream is palying for 30 secs ........");
			stall(OTTDrmVodSuite.STALL_30_SECS);
		}

		if (newState == StreamStateListener.STREAM_STOPPED) {
			TestLog.info(className + "STREAM_STOPPED");
		}
	}

	public void execute() {
		TestLog.info(className + "Inside execute()");
		if (streamStarted) {
			try {
				StreamManager.getInstance().getStream().stop();
				TestLog.info(className + "stream stop API Called");
			} catch (StreamException e) {
				TestLog.info(className + "!!!!! StreamException:"
						+ e.getMessageId());
			}
			stall(OTTDrmVodSuite.STALL_30_SECS);
		}
	}

	public void unInit() {
		TestLog.info(className + "Inside uninit");

		try {
			StreamManager.getInstance().deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			timerManager.deRegisterTimerListener(this);
		} catch (InvalidParameterException e) {
			TestLog.info(className + "!!!!! InvalidParameterException:"
					+ e.getMessage() + " :" + e.getMessageId());
		}

		playBackConfig = null;
		timerManager = null;

		if (!streamStarted) {
			TestLog.info(className + "<<<<< TESTCASE PASSED >>>>>");
			setResult(PASS);
		} else {
			TestLog.info(className
					+ "<<<<< TESTCASE FAILED >>>>> streamStarted:"
					+ streamStarted);
			setResult(FAIL);
		}
	}
}
