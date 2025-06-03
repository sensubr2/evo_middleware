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
 *  File Name               :   ABRVOD_TestCase13_printallbitrate.java
 *  Author                  :   Asim Arunava Sahoo
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTTDrmVod;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.diagnostics.ABRStreamingDiagnostics;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.DiagnosticsManager;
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
 *         <Strong>This <code>ABRVOD_013_printallbitrate</code> test case to
 *         test streamUpdated notification on ABR</Strong> <br>
 *         <strong>Steps:</strong>
 *         <p>
 *         <ol>
 *         <li>Get OfferID and Locator from SUITE</li>
 *         <li>create PlaybackConfig instance using
 *         PlaybackConfig.getPlaybackConfig()</li>
 *         <li>Set the offerId in PlaybackConfig instance using API
 *         playBackConfig.setOfferId(offerId);</li>
 *         <li>Register STREAM_STATE_LISTENER, STREAM_UPDATE_LISTENER, listeners
 *         </li>
 *         <li>Play the VOD content using API
 *         StreamManager.getInstance().playback(locator, playBackConfig)</li>
 *         <li><b>Check the Stream Started notification in streamStateChanged
 *         callback </b></li>
 *         <li>If the Stream State is playback</li>
 *         <li><b>create aBRStreamingDiagnostics instance using
 *         DiagnosticsManager.getInstance().getABRStreamingDiagnostics() and
 *         print all the available bit rates</b></li>
 *         </ol>
 *         </p>
 */
public class ABRVOD_012_printallbitrate extends TestCase implements StreamStateListener {

	private String className = "ABRVOD_012_printallbitrate: ";
	private boolean streamStarted;
	private boolean resultStatus;
	private PlaybackConfig playBackConfig;

	private ABRStreamingDiagnostics aBRStreamingDiagnostics;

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
			TestLog.info(className + "InvalidParameterException" + e.getMessageId());
		} catch (StreamException e) {
			TestLog.info(className + "StreamException" + e.getMessageId());
		}
		stall(OTTDrmVodSuite.STALL_30_SECS);

		return true;
	}

	public void execute() {
		TestLog.info(className + "Inside execute");
		if (streamStarted) {
			try {
				aBRStreamingDiagnostics = DiagnosticsManager.getInstance().getABRStreamingDiagnostics();
				showMessage("Bit Rate execute in KBPS-->" + String.valueOf(aBRStreamingDiagnostics.getCurrentStreamingRate()));
				TestLog.info(className + "Bit Rate execute in KBPS-->" + String.valueOf(aBRStreamingDiagnostics.getCurrentStreamingRate()));
				TestLog.info(className + "Bit Rate getCurrentDecodedChunkBitRate-->" + String.valueOf(aBRStreamingDiagnostics.getCurrentDecodedChunkBitRate()));
				TestLog.info(className + "Bit Rate getCurrentDecodedChunkNumber-->" + String.valueOf(aBRStreamingDiagnostics.getCurrentDecodedChunkNumber()));
				TestLog.info(className + "Bit Rate getCurrentDecodedChunkSize-->" + String.valueOf(aBRStreamingDiagnostics.getCurrentDecodedChunkSize()));
				TestLog.info(className + "Bit Rate getCurrentDownloadingChunkBitRate-->" + String.valueOf(aBRStreamingDiagnostics.getCurrentDownloadingChunkBitRate()));
				TestLog.info(className + "Bit Rate getLastDownloadedChunkNumber-->" + String.valueOf(aBRStreamingDiagnostics.getLastDownloadedChunkNumber()));
				TestLog.info(className + "Bit Rate getLastDownloadedChunkSize-->" + String.valueOf(aBRStreamingDiagnostics.getLastDownloadedChunkSize()));
				TestLog.info(className + " getNumberOfAvailableBitRate-->" + String.valueOf(aBRStreamingDiagnostics.getNumberOfAvailableBitRate()));
				resultStatus = true;

			} catch (DiagnosticsException e) {
				TestLog.info(className + "DiagnosticsException " + e.getMessageId());
			}

			stall(OTTDrmVodSuite.STALL_60_SECS);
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

	}

	public void unInit() {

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
