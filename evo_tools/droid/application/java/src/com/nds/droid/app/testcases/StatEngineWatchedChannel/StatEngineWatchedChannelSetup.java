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
 *  File Name               :  StatEngineWatchedChannelSetup.java
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.StatEngineWatchedChannel;

import com.nds.droid.app.helper.CFGDataHelper;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;

/**
 * L3 helper: prepares deterministic watched-channel data with a short,
 * explicit precondition flow shared by T1 and T2.
 */
public class StatEngineWatchedChannelSetup {

	private static final String TAG = "StatEngineWatchedChannelSetup";

	private static final int DEFAULT_TUNE_SETTLE_MS = 1000;
	private static final int DEFAULT_WAIT_BETWEEN_TUNES_MINUTES = 6;
	private static final int MILLIS_PER_MINUTE = 60000;

	private final CFGDataHelper cfgDataHelper = new CFGDataHelper();
	private final ServiceSelector serviceSelector = new ServiceSelector();

	private int tuneSettleMs = DEFAULT_TUNE_SETTLE_MS;
	private int primarySeedChannel = 0;
	private int secondarySeedChannel = 0;
	private int waitBetweenTunesMinutes = DEFAULT_WAIT_BETWEEN_TUNES_MINUTES;

	private boolean configured = false;
	private boolean seeded = false;

	/**
	 * Configure deterministic watched-channel precondition plan without tuning.
	 */
	public boolean configureSeedPlan(TestCaseParam param) {
		readPlanParams(param);

		boolean status = validatePlan();

		configured = status;
		seeded = false;
		TestLog.debug(TAG + " configureSeedPlan status=" + status);
		if (status) {
			TestLog.debug(TAG + " configured primarySeedChannel=" + primarySeedChannel
					+ " secondarySeedChannel=" + secondarySeedChannel
					+ " waitBetweenTunesMinutes=" + waitBetweenTunesMinutes
					+ " tuneSettleMs=" + tuneSettleMs);
		}
		return status;
	}

	/**
	 * Trigger one-time deterministic tuning sequence for T1/T2 validation:
	 * tune ACT_TS_HD_CLR_SERVICE, wait 6 minutes, tune ACT_TS_SD_CLR_SERVICE.
	 */
	public boolean ensureDeterministicSeedData() {
		if (seeded) {
			return true;
		}

		if (!configured) {
			TestLog.debug(TAG + " ensureDeterministicSeedData failed: plan not configured");
			return false;
		}

		if (!tuneAndSettle(primarySeedChannel, tuneSettleMs)) {
			TestLog.debug(TAG + " ensureDeterministicSeedData failed: cannot tune primary channel="
					+ primarySeedChannel);
			return false;
		}

		TestLog.debug(TAG + " waiting between tunes minutes=" + waitBetweenTunesMinutes);
		long waitMillisLong = (long) waitBetweenTunesMinutes * MILLIS_PER_MINUTE;
		if (waitMillisLong > Integer.MAX_VALUE) { waitMillisLong = Integer.MAX_VALUE; }
		if (!safeSleep((int) waitMillisLong)) {
			TestLog.debug(TAG + " ensureDeterministicSeedData failed: seed interval interrupted");
			return false;
		}
		if (!tuneAndSettle(secondarySeedChannel, tuneSettleMs)) {
			TestLog.debug(TAG + " ensureDeterministicSeedData failed: cannot tune secondary channel="
					+ secondarySeedChannel);
			return false;
		}

		seeded = true;
		TestLog.debug(TAG + " ensureDeterministicSeedData status=true sequence="
				+ primarySeedChannel + "->wait(" + waitBetweenTunesMinutes + "m)->"
				+ secondarySeedChannel);
		return true;
	}

	/**
	 * Cleanup/reset hook for suite unInit.
	 */
	public void resetEnvironment() {
		try {
			serviceSelector.unInit();
		} catch (Exception e) {
			TestLog.debug(TAG + " resetEnvironment unInit failed: " + e.getMessage());
		}

		configured = false;
		seeded = false;
	}

	public boolean isInitialized() {
		return configured;
	}

	public int getTuneSettleMs() {
		return tuneSettleMs;
	}

	public int getPrimarySeedChannel() {
		return primarySeedChannel;
	}

	public int getSecondarySeedChannel() {
		return secondarySeedChannel;
	}

	public int getWaitBetweenTunesMinutes() {
		return waitBetweenTunesMinutes;
	}

	private void readPlanParams(TestCaseParam param) {
		try {
			tuneSettleMs = ParameterExtractor.getIntParamValue(param, "TUNE_SETTLE_MS");
		} catch (Exception ignore) {
			tuneSettleMs = DEFAULT_TUNE_SETTLE_MS;
		}

		primarySeedChannel = readIntParam(param, "PRIMARY_SEED_CHANNEL",
				cfgDataHelper.getActTS_HD_CLR_Service());
		secondarySeedChannel = readIntParam(param, "SECONDARY_SEED_CHANNEL",
				cfgDataHelper.getActTS_SD_CLR_Service());
		waitBetweenTunesMinutes = readIntParam(param, "WAIT_BETWEEN_TUNES_MINUTES",
				DEFAULT_WAIT_BETWEEN_TUNES_MINUTES);

		if (tuneSettleMs <= 0) {
			tuneSettleMs = DEFAULT_TUNE_SETTLE_MS;
		}

		if (waitBetweenTunesMinutes <= 0) {
			waitBetweenTunesMinutes = DEFAULT_WAIT_BETWEEN_TUNES_MINUTES;
		}
	}

	private boolean validatePlan() {
		if (primarySeedChannel <= 0 || secondarySeedChannel <= 0) {
			TestLog.debug(TAG + " validatePlan failed: non-positive channel value");
			return false;
		}
		if (primarySeedChannel == secondarySeedChannel) {
			TestLog.debug(TAG + " validatePlan failed: primary and secondary channel must differ");
			return false;
		}
		return true;
	}

	private boolean tuneAndSettle(int channelNumber, int waitMs) {
		TestLog.debug(TAG + " tuneToChannel start channel=" + channelNumber + " waitMs=" + waitMs);
		try {
			if (serviceSelector.getServiceList() == null) {
				TestLog.debug(TAG + " tuneToChannel failed: service list is null");
				return false;
			}
			if (!serviceSelector.tuneToChannel(channelNumber)) {
				TestLog.debug(TAG + " tuneToChannel returned false for " + channelNumber);
				return false;
			}
			if (!safeSleep(waitMs)) {
				TestLog.debug(TAG + " tuneToChannel interrupted during settle channel=" + channelNumber);
				return false;
			}
			TestLog.debug(TAG + " tuneToChannel success channel=" + channelNumber);
			return true;
		} catch (ServiceNotFoundException e) {
			TestLog.debug(TAG + " ServiceNotFoundException channel=" + channelNumber + " err=" + e.getMessage());
			return false;
		} catch (InvalidLocatorException e) {
			TestLog.debug(TAG + " InvalidLocatorException channel=" + channelNumber + " err=" + e.getMessage());
			return false;
		} catch (StreamException e) {
			TestLog.debug(TAG + " StreamException channel=" + channelNumber + " err=" + e.getMessage());
			return false;
		} catch (IllegalArgumentException e) {
			TestLog.debug(TAG + " IllegalArgumentException channel=" + channelNumber + " err=" + e.getMessage());
			return false;
		} catch (NullPointerException e) {
			TestLog.debug(TAG + " NullPointerException channel=" + channelNumber + " err=" + e.getMessage());
			return false;
		}
	}

	private int readIntParam(TestCaseParam param, String key, int fallbackValue) {
		try {
			return ParameterExtractor.getIntParamValue(param, key);
		} catch (Exception e) {
			return fallbackValue;
		}
	}

	private boolean safeSleep(int waitMs) {
		try {
			Thread.sleep(waitMs);
			return true;
		} catch (InterruptedException e) {
			TestLog.debug(TAG + " safeSleep interrupted");
			return false;
		}
	}

}

