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
 *  File Name               :   WifiControlPoint_015_getWifiTimeOutValuesWithValidTimeOutType.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.WifiControlPoint;

import com.nds.core.wifi.WifiManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* This Test Case provide to validation of getWifiTimeOutValues() */
public class WifiControlPoint_015_getWifiTimeOutValuesWithValidTimeOutType
		extends TestCase {

	private WifiManager wifiMgr;
	private int connection_Timeout = 0;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("WifiControlPoint_015_getWifiTimeOutValuesWithValidTimeOutType : init() start");

		/* getting WifiManager instance from WifiControlPointSuite */
		wifiMgr = WifiControlPointSuite.wifiManager;

		return true;
	}

	public void execute() {
		TestLog
				.info("WifiControlPoint_015_getWifiTimeOutValuesWithValidTimeOutType : execute() start");

		try {
			/* getting connection_Timeout using getWifiTimeOutValues()API */
			connection_Timeout = wifiMgr
					.getWifiTimeOutValues(WifiManager.WIFI_TIMEOUT_AP_CONNECTION);

		} catch (IllegalArgumentException e1) {
			TestLog
					.info("IllegalArgumentException in getWifiTimeOutValues()-->"
							+ e1.getMessage());
			setResult(FAIL);
		}
		if (connection_Timeout > 0) {
			TestLog
					.info("WifiControlPoint_015_getWifiTimeOutValuesWithValidTimeOutType : execute() connection_Timeout is "
							+ connection_Timeout);
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	public void unInit() {
		TestLog
				.info("WifiControlPoint_015_getWifiTimeOutValuesWithValidTimeOutType : unInit() start");

		wifiMgr = null;
	}
}
