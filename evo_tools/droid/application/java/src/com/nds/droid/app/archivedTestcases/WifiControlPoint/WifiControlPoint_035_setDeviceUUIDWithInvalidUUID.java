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
 *  File Name               :   WifiControlPoint_035_setDeviceUUIDWithInvalidUUID.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.WifiControlPoint;

import com.nds.core.wifi.WifiManager;
import com.nds.core.wifi.WifiWpsRegisterInfo;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* This Test Case provide to validation of setDeviceUUID() by passing Invalid deviceUUID as null */
public class WifiControlPoint_035_setDeviceUUIDWithInvalidUUID extends TestCase {

	private WifiManager wifiMgr;
	private WifiWpsRegisterInfo wifiWpsRegisterInfo = null;
	private String deviceUUID = null;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("WifiControlPoint_035_setDeviceUUIDWithInvalidUUID : init() start");

		/* getting WifiManager instance from WifiControlPointSuite */
		wifiMgr = WifiControlPointSuite.wifiManager;

		return true;
	}

	public void execute() {
		TestLog
				.info("WifiControlPoint_035_setDeviceUUIDWithInvalidUUID : execute() start");

		/*
		 * getting wifiWpsRegisterInfo instance using
		 * getWifiWPSRegisterInfo()API
		 */
		wifiWpsRegisterInfo = wifiMgr.getWifiWPSRegisterInfo();
		try {
			/*
			 * calling setDeviceUUID()API by passing Invalid deviceUUID as
			 * null,it will throw NullPointerException
			 */
			wifiWpsRegisterInfo.setDeviceUUID(deviceUUID);
			setResult(FAIL);
		} catch (NullPointerException e) {
			TestLog.info("NullPointerException in setDeviceUUID()-->"
					+ e.getMessage());
			setResult(PASS);
		}
	}

	public void unInit() {
		TestLog
				.info("WifiControlPoint_035_setDeviceUUIDWithInvalidUUID : unInit() start");

		wifiWpsRegisterInfo = null;
		wifiMgr = null;

	}

}
