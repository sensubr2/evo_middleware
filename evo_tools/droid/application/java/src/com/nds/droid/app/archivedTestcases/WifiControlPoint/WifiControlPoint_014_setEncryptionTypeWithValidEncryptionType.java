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
 *  File Name               :   WifiControlPoint_014_setEncryptionTypeWithValidEncryptionType.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.WifiControlPoint;

import com.nds.core.util.OperationNotSupportedException;
import com.nds.core.wifi.WifiAccessPoint;
import com.nds.core.wifi.WifiAccessPointInfo;
import com.nds.core.wifi.WifiAccessPointList;
import com.nds.core.wifi.WifiConnectionInfo;
import com.nds.core.wifi.WifiException;
import com.nds.core.wifi.WifiManager;
import com.nds.core.wifi.WifiStatusEvent;
import com.nds.core.wifi.WifiStatusListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* This Test Case provide to validation of setEncryptionType() */
public class WifiControlPoint_014_setEncryptionTypeWithValidEncryptionType
		extends TestCase implements WifiStatusListener {

	private WifiManager wifiMgr;
	private WifiConnectionInfo wifiConnectInfo = null;
	private WifiAccessPointInfo apInfoObj = null;
	private WifiAccessPoint w_ap = null;
	private WifiAccessPointList list = null;
	private boolean isReturn;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("WifiControlPoint_014_setEncryptionTypeWithValidEncryptionType : init() start");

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
				.info("WifiControlPoint_014_setEncryptionTypeWithValidEncryptionType : execute() start");

		/* getting scanTime using getWifiTimeOutValues()API */
		int scanTime = wifiMgr
				.getWifiTimeOutValues(WifiManager.WIFI_TIMEOUT_AP_SCAN);
		try {
			wifiMgr.startScan(scanTime);
			stall(scanTime + 5000);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in startScan()-->"
					+ e.getMessage());
			setResult(FAIL);
		} catch (WifiException e) {
			TestLog
					.info("WifiException in startScan()-->"
							+ e.getExceptionID());
			setResult(FAIL);
		}

	}

	public void notifyScanStatus(WifiStatusEvent event) {
		TestLog
				.info("WifiControlPoint_014_setEncryptionTypeWithValidEncryptionType : notifyScanStatus() : Scan Status is "
						+ event.getStatus());
		if (event.getStatus() == WifiStatusEvent.WIFI_SCAN_STATUS_COMPLETED) {
			TestLog
					.info("WifiControlPoint_014_setEncryptionTypeWithValidEncryptionType : notifyScanStatus() : Wifi Scan Status has passed.");
			connectToAccessPoint();

		} else {
			TestLog
					.info("WifiControlPoint_014_setEncryptionTypeWithValidEncryptionType : notifyScanStatus() : Wifi Scan Status has failed.");
			setResult(FAIL);
			stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
		}

	}

	public void connectToAccessPoint() {
		TestLog
				.info("WifiControlPoint_014_setEncryptionTypeWithValidEncryptionType : connectToAccessPoint() start");

		int index = -1;
		int elementIndex = -1;
		try {
			/* getting access point list using getScanResults()API */
			list = wifiMgr.getScanResults();
		} catch (WifiException e) {
			TestLog.info("WifiException in getScanResults()-->"
					+ e.getExceptionID());
		}

		if (list != null) {
			TestLog
					.info("WifiControlPoint_014_setEncryptionTypeWithValidEncryptionType : connectToAccessPoint() : Size of List is "
							+ list.size());
			for (index = 0; index < list.size(); index++) {
				if (((WifiAccessPoint) list.elementAt(index)).getName() == "NDS_MW_WIFI_CI_KATRINA") {
					elementIndex = index;
					TestLog
							.info("WifiControlPoint_014_setEncryptionTypeWithValidEncryptionType : connectToAccessPoint() : elementIndex is "
									+ elementIndex);
					break;
				}
			}
		}

		if (elementIndex >= 0) {
			/* getting WifiAccessPoint using elementAt()API */
			w_ap = (WifiAccessPoint) (list.elementAt(elementIndex));

			try {

				/* getting WifiAccessPointInfo using getWifiAccessPointInfo()API */
				apInfoObj = w_ap.getWifiAccessPointInfo();
			} catch (WifiException e1) {
				TestLog.info("WifiException in getWifiAccessPointInfo()-->"
						+ e1.getExceptionID());
				setResult(FAIL);
			}
			try {

				/* getting wifiConnectInfo using getWifiConnectionInfo()API */
				wifiConnectInfo = wifiMgr.getWifiConnectionInfo(w_ap);
			} catch (NullPointerException e) {
				TestLog
						.info("NullPointerException in getWifiConnectionInfo()-->"
								+ e.getMessage());
			}

			/*
			 * getting wifi_encryption using getSupportedEncryptionInfo()API at
			 * position 0.
			 */
			int wifi_encryption = apInfoObj.getSupportedEncryptionInfo()[0]
					.getSupportedEncryption();
			try {

				/*
				 * setting EncryptionType as WIFI_ENCRYPTION_NONE into
				 * wifiConnectInfo instance using setEncryptionType()API
				 */
				wifiConnectInfo.setEncryptionType(wifi_encryption);
			} catch (IllegalArgumentException e) {
				TestLog
						.info("IllegalArgumentException in setEncryptionType()-->"
								+ e.getMessage());
			} catch (OperationNotSupportedException e) {
				TestLog
						.info("OperationNotSupportedException in setEncryptionType()-->"
								+ e.getExceptionID());
			}

			if (wifiConnectInfo.getEncryptionType() == wifi_encryption) {
				setResult(PASS);
				stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
			} else {
				setResult(FAIL);
				stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
			}
		} else {
			TestLog
					.info("WifiControlPoint_014_setEncryptionTypeWithValidEncryptionType : connectToAccessPoint() : Given SSID is not there.");
			setResult(FAIL);
			stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
		}
	}

	public void unInit() {
		TestLog
				.info("WifiControlPoint_014_setEncryptionTypeWithValidEncryptionType : unInit() start");
		try {

			/* deregistering using removeWifiStatusListener()API */
			wifiMgr.removeWifiStatusListener(this);
		} catch (NullPointerException e) {
			TestLog
					.info("NullPointerException in removeWifiStatusListener()-->"
							+ e.getMessage());
			setResult(FAIL);
		}

		wifiConnectInfo = null;
		list = null;
		apInfoObj = null;
		w_ap = null;
		wifiMgr = null;

	}

	public void notifyWpsRegistrationStatus(WifiStatusEvent event) {

		/* This is unimplemented method of WifiStatusListener */

	}

	public void notifyConnectionStatus(WifiStatusEvent event) {

		/* This is unimplemented method of WifiStatusListener */

	}

}
