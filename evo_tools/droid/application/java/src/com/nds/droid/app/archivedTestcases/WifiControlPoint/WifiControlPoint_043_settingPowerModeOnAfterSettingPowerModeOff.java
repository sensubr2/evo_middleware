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
 *  File Name               :   WifiControlPoint_043_settingPowerModeOnAfterSettingPowerModeOff.java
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

/* This Test case provide to setting PowerMode ON using setPowerMode()API */
public class WifiControlPoint_043_settingPowerModeOnAfterSettingPowerModeOff
		extends TestCase {

	private WifiManager wifiMgr;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("WifiControlPoint_043_settingPowerModeOnAfterSettingPowerModeOff : init() start");

		/* getting WifiManager instance from WifiControlPointSuite */
		wifiMgr = WifiControlPointSuite.wifiManager;

		return true;
	}

	public void execute() {
		TestLog
				.info("WifiControlPoint_043_settingPowerModeOnAfterSettingPowerModeOff : execute() start");

		try {
			/* checking power mode status */
			if (wifiMgr.getPowerMode() == WifiManager.WIFI_POWER_MODE_OFF) {

				/* setting PowerMode ON using setPowerMode()API */
				wifiMgr.setPowerMode(WifiManager.WIFI_POWER_MODE_ON);
				TestLog
						.info("WifiControlPoint_043_settingPowerModeOnAfterSettingPowerModeOff : execute() power mode has changed from OFF to ON , Status is "
								+ wifiMgr.getPowerMode());

			}

			if (wifiMgr.getPowerMode() == WifiManager.WIFI_POWER_MODE_ON) {
				TestLog
						.info("WifiControlPoint_043_settingPowerModeOnAfterSettingPowerModeOff : execute() power mode status is "
								+ wifiMgr.getPowerMode());
				setResult(PASS);
			} else {
				TestLog
						.info("WifiControlPoint_043_settingPowerModeOnAfterSettingPowerModeOff : execute() power mode status is "
								+ wifiMgr.getPowerMode());
				setResult(FAIL);
			}
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in setPowerMode()-->"
					+ e.getMessage());
			setResult(FAIL);

		} catch (WifiException e) {
			TestLog
					.info("WifiException in setPowerMode() and getPowerMode()-->"
							+ e.getExceptionID());
			setResult(FAIL);

		}

	}

	public void unInit() {
		TestLog
				.info("WifiControlPoint_043_settingPowerModeOnAfterSettingPowerModeOff : unInit() start");

		wifiMgr = null;

	}

}
