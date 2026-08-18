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
 *  File Name               :  StatEngineWatchedChannelSuite.java
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.StatEngineWatchedChannel;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

public class StatEngineWatchedChannelSuite extends Suite {

	private static final String TAG = "StatEngineWatchedChannelSuite";

	private static StatEngineWatchedChannelSetup setup;

	public void init(TestCaseParam param) {
		setup = new StatEngineWatchedChannelSetup();
		boolean status = setup.configureSeedPlan(param);

		TestLog.debug(TAG + " seed-plan configured=" + status);
		if (!status) {
			setResult(FAIL);
		}
	}

	public void unInit() {
		if (setup != null) {
			setup.resetEnvironment();
		}
		TestLog.debug(TAG + " cleanup complete");
	}

	public static StatEngineWatchedChannelSetup getSetup() {
		return setup;
	}
}

