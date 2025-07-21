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
 *  File Name               :   ABRVOD_TestCase5_nullplaybackconfig.java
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
import com.nds.epg.stream.StreamManager;
import com.nds.epg.videoguard.ContentEncryptionScheme;

/**
 * 
 * 
 * @author asimarunavas
 * 
 * <br>
 *         <Strong>This <code>ABRVOD_005_nullplaybackconfig</code> test case to
 *         test the playback API by passing null offerid </Strong> <br>
 *         <strong>Steps:</strong>
 *         <p>
 *         <ol>
 *         <li>Get OfferID and Locator from SUITE</li>
 *         <li>create PlaybackConfig instance using
 *         PlaybackConfig.getPlaybackConfig()</li>
 *         <li>Set the offerId in PlaybackConfig instance using API
 *         playBackConfig.setOfferId(offerId);</li>
 *         <li>Play the VOD content using API
 *         StreamManager.getInstance().playback(locator, playBackConfig)</li>
 *         <li><b>Catch the InvalidParameterException </b></li>
 *         </ol>
 *         </p>
 */

public class ABRVOD_005_nullplaybackconfig extends TestCase {

	private String className = "ABRVOD_005_nullplaybackconfig: ";
	private boolean resultStatus;
	private PlaybackConfig playBackConfig;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info(className + "Locator : " + OTTDrmVodSuite.nonDrmLocator1);

		try {

			StreamManager.getInstance().playback(OTTDrmVodSuite.nonDrmLocator1, null);

		} catch (InvalidParameterException e) {
			TestLog.info(className + " init()::InvalidParameterException" + e.getMessageId());
			resultStatus = true;
		} catch (StreamException e) {
			TestLog.info(className + "init():: StreamException" + e.getMessageId());
		}
		stall(OTTDrmVodSuite.STALL_30_SECS);

		return true;
	}

	public void execute() {
		TestLog.info(className + "Inside execute");

	}

	public void unInit() {
		TestLog.info(className + "Inside Uninit()");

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
