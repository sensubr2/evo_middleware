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
 *  File Name               :   WifiControlPoint_001_StartScanAndGetNotiftn.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.WifiControlPoint;

import com.nds.core.wifi.WifiException;
import com.nds.core.wifi.WifiManager;
import com.nds.core.wifi.WifiStatusEvent;
import com.nds.core.wifi.WifiStatusListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* This Test case provide to searching access point 
 * from wifi network using startScane()API and get Scan notification
 */
public class WifiControlPoint_001_StartScanAndGetNotiftn extends TestCase
		implements WifiStatusListener {

	private WifiManager wifiMgr;
	private boolean isReturn;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("WifiControlPoint_001_StartScanAndGetNotiftn : init() start");
		try {
			/* getting WifiManager instance from WifiControlPointSuite */
			wifiMgr = WifiControlPointSuite.wifiManager;

			if (wifiMgr != null) {
				/* registering using addWifiStatusListener()API */
				wifiMgr.addWifiStatusListener(this);
				isReturn = true;
			}
		} catch (NullPointerException e) {
			TestLog.info("NullPointerException in addWifiStatusListener()-->" + e.getMessage());
			setResult(FAIL);
		}

		return isReturn;
	}

	public void execute() {
		TestLog
				.info("WifiControlPoint_001_StartScanAndGetNotiftn : execute() start");

		/* getting scanTime using getWifiTimeOutValues()API */
		int scanTime = wifiMgr
				.getWifiTimeOutValues(WifiManager.WIFI_TIMEOUT_AP_SCAN);
		try {

			/*
			 * calling startScan()API for scanning access point from wifi
			 * network
			 */
			wifiMgr.startScan(scanTime);

			/*
			 * waiting for some second to get scan status notification using
			 * stall()
			 */
			stall(scanTime + 5000);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in startScan()-->" + e.getMessage());
			setResult(FAIL);
		} catch (WifiException e) {
			TestLog.info("WifiException in startScan()-->" + e.getExceptionID());
			setResult(FAIL);
		}

	}

	public void notifyScanStatus(WifiStatusEvent event) {
		TestLog
				.info("WifiControlPoint_001_StartScanAndGetNotiftn : notifyScanStatus() : Scan Status is "
						+ event.getStatus());
		if (event.getStatus() == WifiStatusEvent.WIFI_SCAN_STATUS_COMPLETED) {
			TestLog
					.info("WifiControlPoint_001_StartScanAndGetNotiftn : notifyScanStatus() : Wifi Scan Status has passed.");
			setResult(PASS);

		} else {
			TestLog
					.info("WifiControlPoint_001_StartScanAndGetNotiftn : notifyScanStatus() : Wifi Scan Status has failed.");
			setResult(FAIL);
			
		}

	}

	public void unInit() {
		TestLog
				.info("WifiControlPoint_001_StartScanAndGetNotiftn : unInit() start");

		try {
			/* deregistering using removeWifiStatusListener()API */
			wifiMgr.removeWifiStatusListener(this);
		} catch (NullPointerException e) {
			TestLog.info("NullPointerException in removeWifiStatusListener()-->" + e.getMessage());
			setResult(FAIL);
		}

		wifiMgr = null;
		stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
	}

	public void notifyWpsRegistrationStatus(WifiStatusEvent event) {

		/* This is unimplemented method of WifiStatusListener */

	}

	public void notifyConnectionStatus(WifiStatusEvent event) {

		/* This is unimplemented method of WifiStatusListener */

	}
}
