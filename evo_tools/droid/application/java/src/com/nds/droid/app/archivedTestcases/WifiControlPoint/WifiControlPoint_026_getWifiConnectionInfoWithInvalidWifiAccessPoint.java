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
 *  File Name               :   WifiControlPoint_026_getWifiConnectionInfoWithInvalidWifiAccessPoint.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.WifiControlPoint;

import com.nds.core.wifi.WifiManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* This Test Case provide to validation of getWifiConnectionInfo() by passing null value */
public class WifiControlPoint_026_getWifiConnectionInfoWithInvalidWifiAccessPoint
		extends TestCase {

	private WifiManager wifiMgr;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("WifiControlPoint_026_getWifiConnectionInfoWithInvalidWifiAccessPoint : init() start");

		wifiMgr = WifiControlPointSuite.wifiManager;

		return true;
	}

	public void execute() {
		TestLog
				.info("WifiControlPoint_026_getWifiConnectionInfoWithInvalidWifiAccessPoint : execute() start");

		try {
			/*
			 * calling getWifiConnectionInfo()API by passing null value,it will
			 * throw NullPointerException
			 */
			wifiMgr.getWifiConnectionInfo(null);
			setResult(FAIL);
		} catch (NullPointerException e) {
			TestLog.info("NullPointerException in getWifiConnectionInfo()-->"
					+ e.getMessage());
			setResult(PASS);
		}

	}

	public void unInit() {
		TestLog
				.info("WifiControlPoint_026_getWifiConnectionInfoWithInvalidWifiAccessPoint : unInit() start");

		wifiMgr = null;

	}

}
