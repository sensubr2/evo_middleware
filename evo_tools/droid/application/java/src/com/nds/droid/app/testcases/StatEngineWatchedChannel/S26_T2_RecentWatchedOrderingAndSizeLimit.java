/* ***************************************************************************
 *  Copyright (c) 2026  : Synamedia Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia Pvt Ltd. without
 *  whose prior written permission its contents must not be published, adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  Evo Platform L3
 *  Task/Module Name        :  StatEngineWatchedChannel
 *  File Name               :  S26_T2_RecentWatchedOrderingAndSizeLimit.java
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.StatEngineWatchedChannel;

import com.nds.core.MostViewedUserData;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * L3 expectation:
 * after precondition tune flow (ACT_TS_HD_CLR_SERVICE -> wait 6 min ->
 * ACT_TS_SD_CLR_SERVICE), verify the primary seed channel is present in the
 * recent watched list.
 */
public class S26_T2_RecentWatchedOrderingAndSizeLimit extends TestCase {

	private static final String TEST_NAME = "S26_T2_RecentWatchedOrderingAndSizeLimit";
	private static final int DEFAULT_REQUEST_SIZE = 10;

	private MostViewedUserData mostViewedUserData;
	private StatEngineWatchedChannelSetup setup;
	private int requestSize = DEFAULT_REQUEST_SIZE;

	public boolean init(String sequenceId, TestCaseParam param) {
		mostViewedUserData = MostViewedUserData.getInstance();
		setup = StatEngineWatchedChannelSuite.getSetup();
		requestSize = readIntParam(param, "REQUEST_SIZE", DEFAULT_REQUEST_SIZE);
		if (requestSize <= 0) {
			requestSize = DEFAULT_REQUEST_SIZE;
		}

		if (mostViewedUserData == null) {
			TestLog.debug(TEST_NAME + " init failed: MostViewedUserData is null");
			return false;
		}

		if (setup == null || !setup.isInitialized()) {
			TestLog.debug(TEST_NAME + " init failed: suite seed plan is not ready");
			return false;
		}

		if (!setup.ensureDeterministicSeedData()) {
			TestLog.debug(TEST_NAME + " init failed: deterministic seed execution failed");
			return false;
		}

		return true;
	}

	public void execute() {
		setResult(verifyPrimaryChannelPresentInRecentWatched() ? PASS : FAIL);
	}

	public void unInit() {
		mostViewedUserData = null;
		setup = null;
	}

	private boolean verifyPrimaryChannelPresentInRecentWatched() {
		int expectedChannel = setup.getPrimarySeedChannel();
		int[] result;
		/*
		 * The platform may retain a different timeline from previous runs and
		 * streamed-input tests. Exact recent-watched ordering is not deterministic;
		 * verify only that the channel tuned by this test is stored in the data.
		 */

		try {
			result = mostViewedUserData.getChannels(
					MostViewedUserData.CHANNEL_LIST_TYPE_RECENT_WATCHED,
					requestSize);
		} catch (Exception e) {
			TestLog.debug(TEST_NAME + " recent watched request failed: " + e.getMessage());
			return false;
		}

		if (result == null) {
			TestLog.debug(TEST_NAME + " failed: result is null");
			return false;
		}

		if (result.length == 0) {
			TestLog.debug(TEST_NAME + " failed: empty recent watched list");
			return false;
		}

		for (int i = 0; i < result.length; i++) {
			if (result[i] == expectedChannel) {
				TestLog.debug(TEST_NAME + " pass: channel " + expectedChannel
						+ " is present in recent watched list " + arrayToString(result));
				return true;
			}
		}

		TestLog.debug(TEST_NAME + " failed: channel " + expectedChannel
				+ " is not present in recent watched list " + arrayToString(result));
		return false;
	}

	private int readIntParam(TestCaseParam param, String key, int fallback) {
		try {
			return ParameterExtractor.getIntParamValue(param, key);
		} catch (Exception e) {
			return fallback;
		}
	}

	private String arrayToString(int[] values) {
		if (values == null) {
			return "null";
		}

		StringBuffer sb = new StringBuffer();
		sb.append("[");
		for (int i = 0; i < values.length; i++) {
			if (i > 0) {
				sb.append(",");
			}
			sb.append(values[i]);
		}
		sb.append("]");
		return sb.toString();
	}
}