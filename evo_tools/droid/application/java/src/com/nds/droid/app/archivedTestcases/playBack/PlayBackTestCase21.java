package com.nds.droid.app.testcases.playBack;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.stream.PlaybackConfig;

/* Set playbackconfig offset with invalid values  */

public class PlayBackTestCase21 extends TestCase {

	private TestCaseParam tcp;
	private PlaybackConfig playBackConfig;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init");

		tcp = param;

		return true;

	}

	public void execute() {

		TestLog.debug("Inside execute");

		playBackConfig = PlaybackConfig.getPlaybackConfig();

		try {
			playBackConfig.setOffset(ParameterExtractor.getIntParamValue(tcp,
					"offset"));
			TestLog.debug("No InvalidParameterException : TestCase FAILED");
			setResult(FAIL);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException : " + e.getMessageId()
					+ " : TestCase Passed");
			setResult(PASS);

		}

	}

	public void unInit() {
		TestLog.debug("Inside uninit");

		playBackConfig = null;
		tcp = null;

	}
}
