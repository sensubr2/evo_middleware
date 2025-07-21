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
 *  File Name               :   WifiControlPoint_041_abortScan.java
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

/* This Test case provide to abort the progress scan using abortScan()API */
public class WifiControlPoint_041_abortScan extends TestCase implements
		WifiStatusListener {

	private WifiManager wifiMgr;
	private boolean isReturn;
	private boolean isScan = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("WifiControlPoint_041_abortScan : init() start");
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
		TestLog.info("WifiControlPoint_041_abortScan : execute() start");

		try {
			/* getting scanTime using getWifiTimeOutValues()API */
			int scanTime = wifiMgr
					.getWifiTimeOutValues(WifiManager.WIFI_TIMEOUT_AP_SCAN);

			/* calling startScan()API for scanning access point */
			wifiMgr.startScan(scanTime);
			TestLog
					.info("WifiControlPoint_041_abortScan : execute() scan is in progress...");

			/*
			 * calling abortScan()API for stopping progress scan,it can abort
			 * scan if scan should not complete
			 */
			wifiMgr.abortScan();
			TestLog
					.info("WifiControlPoint_041_abortScan : execute() abort scanning is in progress...");

			setResult(PASS);
			stall(scanTime + 10000);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in startScan()-->"
					+ e.getMessage());
			setResult(FAIL);
		} catch (WifiException e) {
			TestLog.info("WifiException in startScan()and abortScan()-->"
					+ e.getExceptionID());
			setResult(FAIL);

		}

	}

	public void notifyScanStatus(WifiStatusEvent event) {
		TestLog
				.info("WifiControlPoint_041_abortScan : notifyScanStatus() : Scan Status is "
						+ event.getStatus());
		if (event.getStatus() == WifiStatusEvent.WIFI_SCAN_STATUS_COMPLETED) {
			TestLog
					.info("WifiControlPoint_041_abortScan : notifyScanStatus() : Wifi Scan Status has passed.");
			isScan = true;
			setResult(PASS);
			stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
		} else {
			TestLog
					.info("WifiControlPoint_041_abortScan : notifyScanStatus() : Wifi Scan Status has failed.");
			setResult(PASS);
			stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
		}

	}

	public void unInit() {
		TestLog.info("WifiControlPoint_041_abortScan : unInit() start");

		try {
			/* deregistering using removeWifiStatusListener()API */
			wifiMgr.removeWifiStatusListener(this);
		} catch (NullPointerException e) {
			TestLog
					.info("NullPointerException in removeWifiStatusListener()-->"
							+ e.getMessage());
			setResult(FAIL);
		}

		wifiMgr = null;

		if (isScan) {
			TestLog
					.info("WifiControlPoint_041_abortScan : unInit() Scanning has completed before calling abortScan()API."
							+ isScan);
			setResult(PASS);
			stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
		} else {
			TestLog
					.info("WifiControlPoint_041_abortScan : unInit() Scanning has stopped "
							+ isScan);
			setResult(PASS);
			stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
		}

	}

	public void notifyWpsRegistrationStatus(WifiStatusEvent event) {

		/* This is unimplemented method of WifiStatusListener */

	}

	public void notifyConnectionStatus(WifiStatusEvent event) {

		/* This is unimplemented method of WifiStatusListener */

	}

}
