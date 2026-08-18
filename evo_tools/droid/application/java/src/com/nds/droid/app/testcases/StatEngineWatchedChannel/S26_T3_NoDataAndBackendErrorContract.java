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
 *  File Name               :  S26_T3_NoDataAndBackendErrorContract.java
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
 * Contract validation test case:
 * validates no-data/backend-error-safe Java contract behavior using only
 * source-backed MostViewedUserData APIs.
 */
public class S26_T3_NoDataAndBackendErrorContract extends TestCase {

	private static final String TEST_NAME = "S26_T3_NoDataAndBackendErrorContract";
	private static final int DEFAULT_REQUEST_SIZE = 5;
	private static final int DEFAULT_STABILITY_LOOPS = 20;

	private MostViewedUserData mostViewedUserData;
	private int requestSize = DEFAULT_REQUEST_SIZE;
	private int stabilityLoops = DEFAULT_STABILITY_LOOPS;
	// Keep false for automated runs because NVRAM may contain data from earlier
	// tests; clearing it could change expected data for other feature tests.
	private boolean requireNullOrEmpty = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		mostViewedUserData = MostViewedUserData.getInstance();
		requestSize = readIntParam(param, "REQUEST_SIZE", DEFAULT_REQUEST_SIZE);
		stabilityLoops = readIntParam(param, "STABILITY_LOOPS", DEFAULT_STABILITY_LOOPS);
		requireNullOrEmpty = readBooleanParam(param, "REQUIRE_NULL_OR_EMPTY", false);

		if (requestSize <= 0) {
			requestSize = DEFAULT_REQUEST_SIZE;
		}
		if (stabilityLoops <= 0) {
			stabilityLoops = DEFAULT_STABILITY_LOOPS;
		}

		if (mostViewedUserData == null) {
			TestLog.debug(TEST_NAME + " init failed: MostViewedUserData instance is null");
			return false;
		}

		return true;
	}

	public void execute() {
		boolean status = true;

		status = validateContractForType(MostViewedUserData.CHANNEL_LIST_TYPE_MOST_WATCHED)
				&& status;
		status = validateContractForType(MostViewedUserData.CHANNEL_LIST_TYPE_RECENT_WATCHED)
				&& status;

		status = validateRepeatedCallsStability() && status;

		setResult(status ? PASS : FAIL);
	}

	public void unInit() {
		mostViewedUserData = null;
	}

	private boolean validateContractForType(int requestType) {
		int[] result;

		try {
			result = mostViewedUserData.getChannels(requestType, requestSize);
		} catch (Exception e) {
			TestLog.debug(TEST_NAME + " failed: request type=" + requestType
					+ " threw exception=" + e.getMessage());
			return false;
		}

		if (requireNullOrEmpty) {
			if (result != null) {
				if (result.length == 0) {
					TestLog.debug(TEST_NAME + " type=" + requestType
							+ " returned empty array in null-or-empty required mode (accepted)");
					return true;
				}

				TestLog.debug(TEST_NAME + " type=" + requestType
						+ " returned non-empty array in null-or-empty required mode");
				return false;
			}

			TestLog.debug(TEST_NAME + " type=" + requestType
					+ " returned null in null-or-empty required mode (accepted)");
			return true;
		}

		if (result == null) {
			TestLog.debug(TEST_NAME + " type=" + requestType
					+ " returned null (allowed contract)");
			return true;
		}

		if (result.length > requestSize) {
			TestLog.debug(TEST_NAME + " type=" + requestType + " invalid length="
					+ result.length + " requestSize=" + requestSize);
			return false;
		}

		for (int i = 0; i < result.length; i++) {
			if (result[i] <= 0) {
				TestLog.debug(TEST_NAME + " type=" + requestType + " invalid/partial element="
						+ result[i] + " at index=" + i);
				return false;
			}
		}

		return true;
	}

	private boolean validateRepeatedCallsStability() {
		for (int i = 0; i < stabilityLoops; i++) {
			if (!validateContractForType(MostViewedUserData.CHANNEL_LIST_TYPE_MOST_WATCHED)) {
				TestLog.debug(TEST_NAME + " stability failed for most-watched at iteration=" + i);
				return false;
			}

			if (!validateContractForType(MostViewedUserData.CHANNEL_LIST_TYPE_RECENT_WATCHED)) {
				TestLog.debug(TEST_NAME + " stability failed for recent-watched at iteration=" + i);
				return false;
			}
		}

		TestLog.debug(TEST_NAME + " stability check passed iterations=" + stabilityLoops);
		return true;
	}

	private int readIntParam(TestCaseParam param, String key, int fallback) {
		try {
			return ParameterExtractor.getIntParamValue(param, key);
		} catch (Exception e) {
			return fallback;
		}
	}

	private boolean readBooleanParam(TestCaseParam param, String key, boolean fallback) {
		try {
			String raw = ParameterExtractor.getStringParamValue(param, key);
			return parseTrue(raw, fallback);
		} catch (Exception e) {
			return fallback;
		}
	}

	private boolean parseTrue(String raw, boolean fallback) {
		if (raw == null) {
			return fallback;
		}

		String value = raw.trim();
		if (value.length() != 4) {
			return false;
		}

		char c0 = value.charAt(0);
		char c1 = value.charAt(1);
		char c2 = value.charAt(2);
		char c3 = value.charAt(3);

		return ((c0 == 't') || (c0 == 'T'))
				&& ((c1 == 'r') || (c1 == 'R'))
				&& ((c2 == 'u') || (c2 == 'U'))
				&& ((c3 == 'e') || (c3 == 'E'));
	}
}