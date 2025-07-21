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
 *  File Name               :   WifiControlPoint_030_connectWithInvalidWifiConnectInfoInstance.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.WifiControlPoint;

import com.nds.core.wifi.WifiConnectionInfo;
import com.nds.core.wifi.WifiException;
import com.nds.core.wifi.WifiManager;
import com.nds.core.wifi.WifiPersistentInfo;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* This Test Case provide to validation of connect()
 * for encryption type WIFI_ENCRYPTION_NONE
 *  by passing Invalid wifiConnectInfo instance as null
 */
public class WifiControlPoint_030_connectWithInvalidWifiConnectInfoInstance
		extends TestCase {

	private WifiManager wifiMgr;
	private WifiConnectionInfo wifiConnectInfo = null;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("WifiControlPoint_030_connectWithInvalidWifiConnectInfoInstance : init() start");

		/* getting WifiManager instance from WifiControlPointSuite */
		wifiMgr = WifiControlPointSuite.wifiManager;

		return true;
	}

	public void execute() {
		TestLog
				.info("WifiControlPoint_030_connectWithInvalidWifiConnectInfoInstance : execute() start");

		/* getting connection_Timeout using getWifiTimeOutValues()API */
		int connection_Timeout = wifiMgr
				.getWifiTimeOutValues(WifiManager.WIFI_TIMEOUT_AP_CONNECTION);
		try {
			/*
			 * calling connect()API by passing invalid wifiConnectInfo as null
			 * ,it will throw NullPointerException
			 */
			wifiMgr.connect(connection_Timeout,
					WifiPersistentInfo.WIFI_CONNECTION_TYPE_NETWORK,
					wifiConnectInfo);
			setResult(FAIL);
		} catch (NullPointerException e) {
			TestLog.info("NullPointerException in connect()-->"
					+ e.getMessage());
			setResult(PASS);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in connect()-->"
					+ e.getMessage());
			setResult(FAIL);
		} catch (WifiException e) {
			TestLog.info("WifiException in connect()-->" + e.getExceptionID());
			setResult(FAIL);
		}

	}

	public void unInit() {
		TestLog
				.info("WifiControlPoint_030_connectWithInvalidWifiConnectInfoInstance : unInit() start");

		wifiMgr = null;

	}

}
