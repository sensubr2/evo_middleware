/* ***************************************************************************
 *  Created on Feb 9, 2009
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  Settings
 *  File Name           :  SettingsSuite.java
 *  Author              :  anoops
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Settings;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
//[FEATURE_XTV_TWO_STEP_INIT_START]//
import com.nds.epg.system.PVRException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemState;
import com.nds.droid.app.helper.TwoStepPVRInitHelper;
//[FEATURE_XTV_TWO_STEP_INIT_END]//

public class SettingsSuite extends Suite {

	private static final String SUITE_NAME = "SettingsSuite";

	public void init(TestCaseParam param) {

		TestLog.debug(SUITE_NAME + " inside suite init:");
//[FEATURE_XTV_TWO_STEP_INIT_START]//
		try {
			int systemState = SystemManager.getInstance().getSystemState();
			TestLog.debug("[" + SUITE_NAME + "][init()] systemState = " + systemState);
			if (systemState != SystemState.PVR_MODE)
			{
				TestLog.debug("[" + SUITE_NAME + "][init()] Calling enableTwoStepPVRInit()");
				TwoStepPVRInitHelper.enableTwoStepPVRInit();
				stall(180000);
			}
		}
		catch (PVRException e) {
			TestLog.info("SUITE->PVRException ::" + e.getExceptionID());
		}
//[FEATURE_XTV_TWO_STEP_INIT_END]//
	}

	public void unInit() {
		TestLog.debug(SUITE_NAME + " inside suite uninit:");

	}

}
