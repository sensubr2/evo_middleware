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
 *  File Name               :   WifiControlPoint_039_initiateWpsRegistrationWithInvalidWifiWpsRegisterInfoInstance.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.WifiControlPoint;

import com.nds.core.wifi.WifiException;
import com.nds.core.wifi.WifiManager;
import com.nds.core.wifi.WifiWpsRegisterInfo;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* This Test Case provide to validation of initiateWpsRegistration() 
 * by passing Invalid wifiWpsRegisterInfo instance as null
 */
public class WifiControlPoint_039_initiateWpsRegistrationWithInvalidWifiWpsRegisterInfoInstance
		extends TestCase {

	private WifiManager wifiMgr;
	private WifiWpsRegisterInfo wifiWpsRegisterInfo = null;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("WifiControlPoint_039_initiateWpsRegistrationWithInvalidWifiWpsRegisterInfoInstance : init() start");

		wifiMgr = WifiControlPointSuite.wifiManager;

		return true;
	}

	public void execute() {
		TestLog
				.info("WifiControlPoint_039_initiateWpsRegistrationWithInvalidWifiWpsRegisterInfoInstance : execute() start");

		/* getting registration_Timeout using getWifiTimeOutValues()API */
		int registration_Timeout = wifiMgr
				.getWifiTimeOutValues(WifiManager.WIFI_TIMEOUT_WPS_REGISTRATION);
		try {
			/*
			 * calling initiateWpsRegistration()API by passing Invalid
			 * wifiWpsRegisterInfo as null , it will throw NullPointerException
			 */
			wifiMgr.initiateWpsRegistration(registration_Timeout,
					wifiWpsRegisterInfo);
			setResult(FAIL);
		} catch (NullPointerException e) {
			TestLog.info("NullPointerException in initiateWpsRegistration()-->"
					+ e.getMessage());
			setResult(PASS);
		} catch (IllegalArgumentException e) {
			TestLog
					.info("IllegalArgumentException in initiateWpsRegistration()-->"
							+ e.getMessage());
			setResult(FAIL);
		} catch (WifiException e) {
			TestLog.info("WifiException in initiateWpsRegistration()-->"
					+ e.getExceptionID());
			setResult(FAIL);
		}
	}

	public void unInit() {
		TestLog
				.info("WifiControlPoint_039_initiateWpsRegistrationWithInvalidWifiWpsRegisterInfoInstance : unInit() start");

		wifiMgr = null;

	}

}
