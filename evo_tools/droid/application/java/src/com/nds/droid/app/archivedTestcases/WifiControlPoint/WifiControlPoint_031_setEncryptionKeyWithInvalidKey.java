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
 *  File Name               :   WifiControlPoint_031_setEncryptionKeyWithInvalidKey.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.WifiControlPoint;

import com.nds.core.util.OperationNotSupportedException;
import com.nds.core.wifi.WifiAccessPoint;
import com.nds.core.wifi.WifiAccessPointList;
import com.nds.core.wifi.WifiConnectionInfo;
import com.nds.core.wifi.WifiException;
import com.nds.core.wifi.WifiManager;
import com.nds.core.wifi.WifiStatusEvent;
import com.nds.core.wifi.WifiStatusListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* This Test Case provide to validation of setEncryptionKey() by passing Invalid key */
public class WifiControlPoint_031_setEncryptionKeyWithInvalidKey extends
		TestCase implements WifiStatusListener {

	private WifiManager wifiMgr;
	private WifiAccessPoint w_ap = null;
	private WifiAccessPointList list = null;
	private WifiConnectionInfo wifiConnectInfo = null;
	private boolean isReturn;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("WifiControlPoint_031_setEncryptionKeyWithInvalidKey : init() start");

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
				.info("WifiControlPoint_031_setEncryptionKeyWithInvalidKey : execute() start");

		try {
			/* getting scanTime using getWifiTimeOutValues()API */
			int scanTime = wifiMgr
					.getWifiTimeOutValues(WifiManager.WIFI_TIMEOUT_AP_SCAN);

			/* scanning all access point using startScan()API */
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
				.info("WifiControlPoint_031_setEncryptionKeyWithInvalidKey : notifyScanStatus() : Scan Status is "
						+ event.getStatus());

		if (event.getStatus() == WifiStatusEvent.WIFI_SCAN_STATUS_COMPLETED) {
			TestLog
					.info("WifiControlPoint_031_setEncryptionKeyWithInvalidKey : notifyScanStatus() : Wifi Scan Status has passed.");
			connectToAccessPoint();

		} else {
			TestLog
					.info("WifiControlPoint_031_setEncryptionKeyWithInvalidKey : notifyScanStatus() : Wifi Scan Status has failed.");
			setResult(FAIL);
			stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
		}

	}

	public void connectToAccessPoint() {
		TestLog
				.info("WifiControlPoint_031_setEncryptionKeyWithInvalidKey : connectToAccessPoint() start");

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
					.info("WifiControlPoint_031_setEncryptionKeyWithInvalidKey : connectToAccessPoint() : Size of List is "
							+ list.size());

			for (index = 0; index < list.size(); index++) {
				if (((WifiAccessPoint) list.elementAt(index)).getName() == "NDS_MW_WIFI_CI_RAMYA") {
					elementIndex = index;
					TestLog
							.info("WifiControlPoint_031_setEncryptionKeyWithInvalidKey : connectToAccessPoint() : elementIndex is "
									+ elementIndex);
					break;
				}
			}
		}

		if (elementIndex >= 0) {

			/* getting WifiAccessPoint using elementAt()API */
			w_ap = (WifiAccessPoint) (list.elementAt(elementIndex));

			try {
				/*
				 * getting wifiConnectInfo instance using
				 * getWifiConnectionInfo()API
				 */
				wifiConnectInfo = wifiMgr.getWifiConnectionInfo(w_ap);
			} catch (NullPointerException e) {
				TestLog
						.info("NullPointerException in getWifiConnectionInfo()-->"
								+ e.getMessage());
			}
			try {
				/*
				 * setting Invalid key as null in wifiConnectInfo instance using
				 * setEncryptionKey()API,it will throw NullPointerException
				 */
				wifiConnectInfo.setEncryptionKey(null);
				setResult(FAIL);
			} catch (NullPointerException e) {
				TestLog.info("NullPointerException in setEncryptionKey()-->"
						+ e.getMessage());
				setResult(PASS);
				stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
			} catch (OperationNotSupportedException e) {
				TestLog
						.info("OperationNotSupportedException in setEncryptionKey()-->"
								+ e.getExceptionID());
				setResult(FAIL);
			}
		} else {
			TestLog
					.info("WifiControlPoint_031_setEncryptionKeyWithInvalidKey : connectToAccessPoint() : Given SSID is not there.");
			setResult(FAIL);
			stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
		}
	}

	public void unInit() {
		TestLog
				.info("WifiControlPoint_031_setEncryptionKeyWithInvalidKey : unInit() start");
		try {
			/* deregistering using removeWifiStatusListener()API */
			wifiMgr.removeWifiStatusListener(this);
		} catch (NullPointerException e) {
			TestLog
					.info("NullPointerException in removeWifiStatusListener()-->"
							+ e.getMessage());
			setResult(FAIL);
		}

		list = null;
		w_ap = null;
		wifiConnectInfo = null;
		wifiMgr = null;

	}

	public void notifyConnectionStatus(WifiStatusEvent event) {

		/* This is unimplemented method of WifiStatusListener */

	}

	public void notifyWpsRegistrationStatus(WifiStatusEvent event) {

		/* This is unimplemented method of WifiStatusListener */

	}

}
