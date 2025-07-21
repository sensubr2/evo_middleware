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
 *  File Name               :   WifiControlPoint_027_getWifiTimeOutValuesWithInvalidTimeOutType.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.WifiControlPoint;

import com.nds.core.wifi.WifiManager;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* This Test Case provide to validation of getWifiTimeOutValues()by passing invalid value */
public class WifiControlPoint_027_getWifiTimeOutValuesWithInvalidTimeOutType
		extends TestCase {

	private WifiManager wifiMgr;
	private TestCaseParam testCaseParam;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("WifiControlPoint_027_getWifiTimeOutValuesWithInvalidTimeOutType : init() start");

		testCaseParam = param;

		/* getting WifiManager instance from WifiControlPointSuite */
		wifiMgr = WifiControlPointSuite.wifiManager;

		return true;
	}

	public void execute() {
		TestLog
				.info("WifiControlPoint_027_getWifiTimeOutValuesWithInvalidTimeOutType : execute() start");

		/* getting Wifi_TimeOut value is -1 from xml file */
		int Wifi_TimeOut = ParameterExtractor.getIntParamValue(testCaseParam,
				"WIFI_TIMEOUT");
		try {
			/*
			 * calling getWifiTimeOutValues()API by passing invalid value,it
			 * will throw IllegalArgumentException
			 */
			wifiMgr.getWifiTimeOutValues(Wifi_TimeOut);
			setResult(FAIL);
		} catch (IllegalArgumentException e1) {
			TestLog
					.info("IllegalArgumentException in getWifiTimeOutValues()-->"
							+ e1.getMessage());
			setResult(PASS);
		}

	}

	public void unInit() {
		TestLog
				.info("WifiControlPoint_027_getWifiTimeOutValuesWithInvalidTimeOutType : unInit() start");

		testCaseParam = null;
		wifiMgr = null;

	}

}
