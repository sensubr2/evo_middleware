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
 *  File Name               :  S26_T0_StatEngineChannelListIntegrationHarness.java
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
 * Integration harness test:
 * validates Java API reachability to native/backend path for watched-channel
 * lists, without asserting full ranking/contract behavior.
 */
public class S26_T0_StatEngineChannelListIntegrationHarness extends TestCase {

	private static final String TEST_NAME = "S26_T0_StatEngineChannelListIntegrationHarness";
	private static final int DEFAULT_REQUEST_SIZE = 3;
	private static final int DEFAULT_UNSUPPORTED_TYPE = 9999;

	private MostViewedUserData mostViewedUserData;
	private int requestSize = DEFAULT_REQUEST_SIZE;
	private int unsupportedType = DEFAULT_UNSUPPORTED_TYPE;

	public boolean init(String sequenceId, TestCaseParam param) {
		mostViewedUserData = MostViewedUserData.getInstance();
		requestSize = readRequestSize(param);
		unsupportedType = readUnsupportedType(param);

		if (mostViewedUserData == null) {
			TestLog.debug(TEST_NAME + " init failed: MostViewedUserData instance is null");
			return false;
		}

		return true;
	}

	public void execute() {
		boolean status = true;

		status = invokeAndCheck(MostViewedUserData.CHANNEL_LIST_TYPE_MOST_WATCHED, requestSize)
				&& status;
		status = invokeAndCheck(MostViewedUserData.CHANNEL_LIST_TYPE_RECENT_WATCHED, requestSize)
				&& status;

		status = verifyInvalidSizeThrows(MostViewedUserData.CHANNEL_LIST_TYPE_MOST_WATCHED, 0)
				&& status;
		status = verifyInvalidSizeThrows(MostViewedUserData.CHANNEL_LIST_TYPE_MOST_WATCHED, -1)
				&& status;
		status = verifyInvalidSizeThrows(MostViewedUserData.CHANNEL_LIST_TYPE_RECENT_WATCHED, 0)
				&& status;
		status = verifyInvalidSizeThrows(MostViewedUserData.CHANNEL_LIST_TYPE_RECENT_WATCHED, -1)
				&& status;

		status = verifyUnsupportedTypeThrows(unsupportedType, requestSize) && status;

		// Guard assertion: Java rejects invalid requests via IllegalArgumentException
		// and valid requests remain callable afterward.
		status = verifyInvalidRequestBoundaryGuard() && status;

		setResult(status ? PASS : FAIL);
	}

	public void unInit() {
		mostViewedUserData = null;
	}

	private boolean invokeAndCheck(int requestType, int requestSize) {
		try {
			int[] result = mostViewedUserData.getChannels(requestType, requestSize);

			// Commit 3 connectivity guard only: allow null (documented no-data path).
			if (result == null) {
				TestLog.debug(TEST_NAME + " type=" + requestType
						+ " returned null (allowed for no-data/backend response)");
				return true;
			}

			if (result.length > requestSize) {
				TestLog.debug(TEST_NAME + " type=" + requestType + " invalid length="
						+ result.length + " requestSize=" + requestSize);
				return false;
			}

			for (int i = 0; i < result.length; i++) {
				if (result[i] <= 0) {
					TestLog.debug(TEST_NAME + " type=" + requestType + " invalid LCN="
							+ result[i] + " at index=" + i);
					return false;
				}
			}

			TestLog.debug(TEST_NAME + " type=" + requestType + " returned entries="
					+ result.length);
			return true;
		} catch (IllegalArgumentException e) {
			TestLog.debug(TEST_NAME + " unexpected IllegalArgumentException: " + e.getMessage());
			return false;
		} catch (Exception e) {
			TestLog.debug(TEST_NAME + " unexpected exception: " + e.getMessage());
			return false;
		}
	}

	private boolean verifyInvalidSizeThrows(int requestType, int invalidSize) {
		try {
			mostViewedUserData.getChannels(requestType, invalidSize);
			TestLog.debug(TEST_NAME + " invalid-size check failed: type=" + requestType
					+ " size=" + invalidSize + " did not throw");
			return false;
		} catch (IllegalArgumentException e) {
			TestLog.debug(TEST_NAME + " invalid-size check passed: type=" + requestType
					+ " size=" + invalidSize);
			return true;
		} catch (Exception e) {
			TestLog.debug(TEST_NAME + " invalid-size wrong exception: " + e.getMessage());
			return false;
		}
	}

	private boolean verifyUnsupportedTypeThrows(int invalidType, int validSize) {
		int effectiveSize = validSize > 0 ? validSize : DEFAULT_REQUEST_SIZE;
		try {
			mostViewedUserData.getChannels(invalidType, effectiveSize);
			TestLog.debug(TEST_NAME + " invalid-type check failed: type=" + invalidType
					+ " size=" + effectiveSize + " did not throw");
			return false;
		} catch (IllegalArgumentException e) {
			TestLog.debug(TEST_NAME + " invalid-type check passed: type=" + invalidType);
			return true;
		} catch (Exception e) {
			TestLog.debug(TEST_NAME + " invalid-type wrong exception: " + e.getMessage());
			return false;
		}
	}

	private boolean verifyInvalidRequestBoundaryGuard() {
		try {
			int[] postInvalid = mostViewedUserData.getChannels(
					MostViewedUserData.CHANNEL_LIST_TYPE_MOST_WATCHED,
					requestSize);
			if (postInvalid != null && postInvalid.length > requestSize) {
				TestLog.debug(TEST_NAME + " boundary guard failed: post-invalid valid call length="
						+ postInvalid.length + " requestSize=" + requestSize);
				return false;
			}

			TestLog.debug(TEST_NAME + " boundary guard passed: invalid inputs rejected and valid API path intact");
			return true;
		} catch (Exception e) {
			TestLog.debug(TEST_NAME + " boundary guard failed: post-invalid valid call threw "
					+ e.getMessage());
			return false;
		}
	}

	private int readRequestSize(TestCaseParam param) {
		try {
			int value = ParameterExtractor.getIntParamValue(param, "REQUEST_SIZE");
			return (value > 0) ? value : DEFAULT_REQUEST_SIZE;
		} catch (Exception e) {
			return DEFAULT_REQUEST_SIZE;
		}
	}

	private int readUnsupportedType(TestCaseParam param) {
		try {
			return ParameterExtractor.getIntParamValue(param, "UNSUPPORTED_TYPE");
		} catch (Exception e) {
			return DEFAULT_UNSUPPORTED_TYPE;
		}
	}

}