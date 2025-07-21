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
 *  File Name               :   WifiControlPoint_042_startScanWithPowerModeOFF.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.WifiControlPoint;

import com.nds.core.wifi.WifiException;
import com.nds.core.wifi.WifiManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* This Test case provide to validation of startScan() with power mode OFF */
public class WifiControlPoint_042_startScanWithPowerModeOFF extends TestCase {

	private WifiManager wifiMgr;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("WifiControlPoint_042_startScanWithPowerModeOFF : init() start");

		/* getting WifiManager instance from WifiControlPointSuite */
		wifiMgr = WifiControlPointSuite.wifiManager;

		return true;
	}

	public void execute() {
		TestLog
				.info("WifiControlPoint_042_startScanWithPowerModeOFF : execute() start");

		try {
			if (wifiMgr.getPowerMode() == WifiManager.WIFI_POWER_MODE_ON) {

				/* setting power mode OFF using setPowerMode()API */
				wifiMgr.setPowerMode(WifiManager.WIFI_POWER_MODE_OFF);
			}
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in setPowerMode()-->"
					+ e.getMessage());
			setResult(FAIL);

		} catch (WifiException e) {
			TestLog.info("WifiException in setPowerMode()-->"
					+ e.getExceptionID());
			setResult(FAIL);

		}

		try {
			/* getting scanTime using getWifiTimeOutValues()API */
			int scanTime = wifiMgr
					.getWifiTimeOutValues(WifiManager.WIFI_TIMEOUT_AP_SCAN);

			if (wifiMgr.getPowerMode() == WifiManager.WIFI_POWER_MODE_OFF) {
				/*
				 * calling startScan()API with power mode OFF , it will throw
				 * WifiException
				 */
				wifiMgr.startScan(scanTime);
				setResult(FAIL);
			} else {
			TestLog
				    .info("WifiControlPoint_042_startScanWithPowerModeOFF : execute() it is not able to power mode OFF ");
				setResult(FAIL);
			}
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in startScan()-->"
					+ e.getMessage());
			setResult(FAIL);
		} catch (WifiException e) {
			TestLog
					.info("WifiException in startScan()-->"
							+ e.getExceptionID());
			setResult(PASS);
		}

	}

	public void unInit() {
		TestLog
				.info("WifiControlPoint_042_startScanWithPowerModeOFF : unInit() start");

		wifiMgr = null;

	}

}
