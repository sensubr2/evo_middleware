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
 *  File Name               :   WifiControlPoint_020_setDevicePasswordTypeWithValidPasswrdType.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.WifiControlPoint;

import com.nds.core.wifi.WifiManager;
import com.nds.core.wifi.WifiStatusEvent;
import com.nds.core.wifi.WifiStatusListener;
import com.nds.core.wifi.WifiWpsRegisterInfo;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* This Test Case provide to validation of setDevicePasswordType() */
public class WifiControlPoint_020_setDevicePasswordTypeWithValidPasswrdType
		extends TestCase implements WifiStatusListener {

	private WifiManager wifiMgr;
	private WifiWpsRegisterInfo wifiWpsRegisterInfo = null;
	private boolean isReturn;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("WifiControlPoint_020_setDevicePasswordTypeWithValidPasswrdType : init() start");

		try {
			/* getting WifiManager instance from WifiControlPointSuite */
			wifiMgr = WifiControlPointSuite.wifiManager;

			if (wifiMgr != null) {
				/* registering using addWifiStatusListener()API */
				wifiMgr.addWifiStatusListener(this);
				isReturn = true;
			}
		} catch (NullPointerException e) {
			TestLog.info("NullPointerException in addWifiStatusListener()-->"
					+ e.getMessage());
			setResult(FAIL);
		}

		return isReturn;
	}

	public void execute() {
		TestLog
				.info("WifiControlPoint_020_setDevicePasswordTypeWithValidPasswrdType : execute() start");

		/*
		 * getting wifiWpsRegisterInfo instance using
		 * getWifiWPSRegisterInfo()API
		 */
		wifiWpsRegisterInfo = wifiMgr.getWifiWPSRegisterInfo();

		try {
			/*
			 * setting device password type as WIFI_WPS_PIN_TYPE_PUSH_BUTTON
			 * into wifiWpsRegisterInfo instance using
			 * setDevicePasswordType()API
			 */
			wifiWpsRegisterInfo
					.setDevicePasswordType(WifiWpsRegisterInfo.WIFI_WPS_PIN_TYPE_PUSH_BUTTON);
		} catch (IllegalArgumentException e) {
			TestLog
					.info("IllegalArgumentException in setDevicePasswordType()-->"
							+ e.getMessage());
			setResult(FAIL);
		}

		if (wifiWpsRegisterInfo.getDevicePasswordType() == WifiWpsRegisterInfo.WIFI_WPS_PIN_TYPE_PUSH_BUTTON) {
			TestLog
					.info("WifiControlPoint_020_setDevicePasswordTypeWithValidPasswrdType : execute() it is returning same device passwordtype");
			setResult(PASS);
		} else {
			TestLog
					.info("WifiControlPoint_020_setDevicePasswordTypeWithValidPasswrdType : execute() it is not returning same device passwordtype");
			setResult(FAIL);
		}

	}

	public void unInit() {
		TestLog
				.info("WifiControlPoint_020_setDevicePasswordTypeWithValidPasswrdType : unInit() start");

		try {
			/* deregistering using removeWifiStatusListener()API */
			wifiMgr.removeWifiStatusListener(this);
		} catch (NullPointerException e) {
			TestLog
					.info("NullPointerException in removeWifiStatusListener()-->"
							+ e.getMessage());
			setResult(FAIL);
		}

		wifiWpsRegisterInfo = null;
		wifiMgr = null;

	}

	public void notifyConnectionStatus(WifiStatusEvent event) {

		/* This is unimplemented method of WifiStatusListener */

	}

	public void notifyScanStatus(WifiStatusEvent event) {

		/* This is unimplemented method of WifiStatusListener */

	}

	public void notifyWpsRegistrationStatus(WifiStatusEvent event) {

		/* This is unimplemented method of WifiStatusListener */

	}

}
