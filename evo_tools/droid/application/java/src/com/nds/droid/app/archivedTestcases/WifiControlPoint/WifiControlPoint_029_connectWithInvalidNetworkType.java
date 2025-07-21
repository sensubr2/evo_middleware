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
 *  File Name               :   WifiControlPoint_029_connectWithInvalidNetworkType.java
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
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* This Test Case provide to validation of connect()
 * for encryption type WIFI_ENCRYPTION_NONE
 *  by passing Invalid network_Type
 */
public class WifiControlPoint_029_connectWithInvalidNetworkType extends
		TestCase implements WifiStatusListener {

	private WifiManager wifiMgr;
	private TestCaseParam tcp;
	private WifiConnectionInfo wifiConnectInfo = null;
	private WifiAccessPointInfo apInfoObj = null;
	private WifiAccessPoint w_ap = null;
	private WifiAccessPointList list = null;
	private boolean isReturn;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("WifiControlPoint_029_connectWithInvalidNetworkType : init() start");

		tcp = param;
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
				.info("WifiControlPoint_029_connectWithInvalidNetworkType : execute() start");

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
				.info("WifiControlPoint_029_connectWithInvalidNetworkType : notifyScanStatus() : Scan Status is "
						+ event.getStatus());

		if (event.getStatus() == WifiStatusEvent.WIFI_SCAN_STATUS_COMPLETED) {
			TestLog
					.info("WifiControlPoint_029_connectWithInvalidNetworkType : notifyScanStatus() : Wifi Scan Status has passed.");
			connectToAccessPoint();

		} else {
			TestLog
					.info("WifiControlPoint_029_connectWithInvalidNetworkType : notifyScanStatus() : Wifi Scan Status has failed.");
			setResult(FAIL);
			stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
		}

	}

	public void connectToAccessPoint() {
		TestLog
				.info("WifiControlPoint_029_connectWithInvalidNetworkType : connectToAccessPoint() start");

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
					.info("WifiControlPoint_029_connectWithInvalidNetworkType : connectToAccessPoint() : Size of List is "
							+ list.size());
			for (index = 0; index < list.size(); index++) {
				if (((WifiAccessPoint) list.elementAt(index)).getName() == "NDS_MW_WIFI_CI_KATRINA") {
					elementIndex = index;
					TestLog
							.info("WifiControlPoint_029_connectWithInvalidNetworkType : connectToAccessPoint() : elementIndex is "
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
			}

			/*
			 * getting wifi_encryption using getSupportedEncryptionInfo()API at
			 * position 0.
			 */
			int wifi_encryption = apInfoObj.getSupportedEncryptionInfo()[0]
					.getSupportedEncryption();
			if (wifi_encryption == WifiConnectionInfo.WIFI_ENCRYPTION_NONE) {
				TestLog
						.info("WifiControlPoint_029_connectWithInvalidNetworkType : connectToAccessPoint() : wifi_encryption is NONE.");
				doConnectWithoutEncryption(w_ap);

			} else {
				setResult(FAIL);
				TestLog
						.info("WifiControlPoint_029_connectWithInvalidNetworkType : connectToAccessPoint() : wifi_encryption is not WIFI_ENCRYPTION_NONE.");
				stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
			}
		} else {
			TestLog
					.info("WifiControlPoint_029_connectWithInvalidNetworkType : connectToAccessPoint() : Given SSID is not there.");
			setResult(FAIL);
			stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
		}
	}

	public void doConnectWithoutEncryption(WifiAccessPoint w_ap) {
		TestLog
				.info("WifiControlPoint_029_connectWithInvalidNetworkType : doConnectWithoutEncryption() : start");

		try {
			/* getting wifiConnectInfo using getWifiConnectionInfo()API */
			wifiConnectInfo = wifiMgr.getWifiConnectionInfo(w_ap);
		} catch (NullPointerException e) {
			TestLog.info("NullPointerException in getWifiConnectionInfo()-->"
					+ e.getMessage());
		}
		try {
			/*
			 * setting EncryptionType as WIFI_ENCRYPTION_NONE into
			 * wifiConnectInfo instance using setEncryptionType()API
			 */
			wifiConnectInfo
					.setEncryptionType(WifiConnectionInfo.WIFI_ENCRYPTION_NONE);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in setEncryptionType()-->"
					+ e.getMessage());
		} catch (OperationNotSupportedException e) {
			TestLog
					.info("OperationNotSupportedException in setEncryptionType()-->"
							+ e.getExceptionID());
		}

		/* getting network_Type value is -1 from xml file */
		int network_Type = ParameterExtractor.getIntParamValue(tcp,
				"NETWORK_TYPE");

		/* getting connection_Timeout using getWifiTimeOutValues()API */
		int connection_Timeout = wifiMgr
				.getWifiTimeOutValues(WifiManager.WIFI_TIMEOUT_AP_CONNECTION);
		try {
			/*
			 * calling connect()API by passing invalid network_Type,it will
			 * throw IllegalArgumentException
			 */
			wifiMgr.connect(connection_Timeout, network_Type, wifiConnectInfo);
			setResult(FAIL);
		} catch (NullPointerException e) {
			TestLog.info("NullPointerException in connect()-->"
					+ e.getMessage());
			setResult(FAIL);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in connect()-->"
					+ e.getMessage());
			setResult(PASS);
			stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
		} catch (WifiException e) {
			TestLog.info("WifiException in connect()-->" + e.getExceptionID());
			setResult(FAIL);
		}
	}

	public void unInit() {
		TestLog
				.info("WifiControlPoint_029_connectWithInvalidNetworkType : unInit() start");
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
		tcp = null;
	}

	public void notifyConnectionStatus(WifiStatusEvent event) {

		/* This is unimplemented method of WifiStatusListener */

	}

	public void notifyWpsRegistrationStatus(WifiStatusEvent event) {

		/* This is unimplemented method of WifiStatusListener */

	}

}
