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
 *  Task/Module Name        :   com.nds.droid.app.testcases.WifiControlPoint
 *  File Name               :   WifiControlPoint_023_setPowerModeWithInvalidPowerMode.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.WifiControlPoint;

import com.nds.core.wifi.WifiException;
import com.nds.core.wifi.WifiManager;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* This Test Case provide to validation of setPowerMode() by passing Invalid parameter */
public class WifiControlPoint_023_setPowerModeWithInvalidPowerMode extends
		TestCase {

	private WifiManager wifiMgr;
	private TestCaseParam testCaseParam;
	private int power_mode = 0;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("WifiControlPoint_023_setPowerModeWithInvalidPowerMode : init() start");

		testCaseParam = param;
		/* getting WifiManager instance from WifiControlPointSuite */
		wifiMgr = WifiControlPointSuite.wifiManager;

		return true;
	}

	public void execute() {
		TestLog
				.info("WifiControlPoint_023_setPowerModeWithInvalidPowerMode : execute() start");

		/* getting power mode value is -1 from xml file */
		power_mode = ParameterExtractor.getIntParamValue(testCaseParam,
				"POWER_MODE");
		try {
			/*
			 * setting invalid power mode into wifiManager instance then it will
			 * throw Exception
			 */
			wifiMgr.setPowerMode(power_mode);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in setPowerMode()-->"
					+ e.getMessage());
			setResult(PASS);
		} catch (WifiException e) {
			TestLog.info("WifiException in setPowerMode()-->"
					+ e.getExceptionID());
			setResult(FAIL);
		}

	}

	public void unInit() {
		TestLog
				.info("WifiControlPoint_023_setPowerModeWithInvalidPowerMode : unInit() start");

		wifiMgr = null;
		testCaseParam = null;

	}

}
