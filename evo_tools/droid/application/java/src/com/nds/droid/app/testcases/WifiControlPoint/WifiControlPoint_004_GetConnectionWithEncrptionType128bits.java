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
 *  File Name               :   WifiControlPoint_004_GetConnectionWithEncrptionType128bits.java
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
import com.nds.core.wifi.WifiPersistentInfo;
import com.nds.core.wifi.WifiStatusEvent;
import com.nds.core.wifi.WifiStatusListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* I can run any one of WEP64 or WEP128 bits , So i am disabling this testcase in xml file */
/* This Test case provides connection notification for security type as Encryption Type WIFI_ENCRYPTION_WEP128 */
public class WifiControlPoint_004_GetConnectionWithEncrptionType128bits extends
		TestCase implements WifiStatusListener {

	private WifiManager wifiMgr;
	private WifiAccessPointInfo apInfoObj = null;
	private WifiAccessPoint w_ap = null;
	private WifiAccessPointList list = null;
	private WifiConnectionInfo wifiConnectInfo = null;
	private boolean isReturn;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("WifiControlPoint_004_GetConnectionWithEncrptionType128bits : init() start");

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
				.info("WifiControlPoint_004_GetConnectionWithEncrptionType128bits : execute() start");

		/* getting scanTime using getWifiTimeOutValues()API */
		int scanTime = wifiMgr
				.getWifiTimeOutValues(WifiManager.WIFI_TIMEOUT_AP_SCAN);
		try {
			/*
			 * calling startScan()API for scanning access point from wifi
			 * network
			 */
			wifiMgr.startScan(scanTime + WifiControlPointSuite.EXTRA_SCAN_TIME);

			/*
			 * waiting for some second to get scan status notification using
			 * stall()
			 */
			stall(scanTime + WifiControlPointSuite.EXTRA_SCAN_TIME);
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
				.info("WifiControlPoint_004_GetConnectionWithEncrptionType128bits : notifyScanStatus() : Scan Status is "
						+ event.getStatus());

		if (event.getStatus() == WifiStatusEvent.WIFI_SCAN_STATUS_COMPLETED) {
			TestLog
					.info("WifiControlPoint_004_GetConnectionWithEncrptionType128bits : notifyScanStatus() : Wifi Scan Status has passed.");
			connectToAccessPoint();
		} else {
			TestLog
					.info("WifiControlPoint_004_GetConnectionWithEncrptionType128bits : notifyScanStatus() : Wifi Scan Status has failed.");
			setResult(FAIL);
			stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
		}
	}

	public void connectToAccessPoint() {
		TestLog
				.info("WifiControlPoint_004_GetConnectionWithEncrptionType128bits : connectToAccessPoint() start");

		int index = -1;
		int elementIndex = -1;
		try {
			/* getting access point list using getScanResults()API */
			list = wifiMgr.getScanResults();
		} catch (WifiException e) {
			TestLog.info("WifiException-->" + e.getExceptionID());
		}
		if (list != null) {
			TestLog
					.info("WifiControlPoint_004_GetConnectionWithEncrptionType128bits : connectToAccessPoint() : Size of List is "
							+ list.size());
			WifiControlPointSuite.printAllScannedWifiSsid(list);
			for (index = 0; index < list.size(); index++) {
				if (((WifiAccessPoint) list.elementAt(index)).getName() == "NDS_MW_WIFI_CI_PRIYANKA") {
					elementIndex = index;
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
				TestLog.info("WifiException-->" + e1.getExceptionID());
			}

			/*
			 * getting wifi_encryption using getSupportedEncryptionInfo()API at
			 * position 1.
			 */
			int wifi_encryption = apInfoObj.getSupportedEncryptionInfo()[1]
					.getSupportedEncryption();
			TestLog
					.info("WifiControlPoint_004_GetConnectionWithEncrptionType128bits : connectToAccessPoint : wifi_encryption is "
							+ wifi_encryption);
			if (wifi_encryption == WifiConnectionInfo.WIFI_ENCRYPTION_WEP128) {
				TestLog
						.info("WifiControlPoint_004_GetConnectionWithEncrptionType128bits : connectToAccessPoint() : wifi_encryption is 128 bits.");
				doConnectWithEncryptionWEP128(w_ap);

			} else {
				setResult(FAIL);
				TestLog
						.info("WifiControlPoint_004_GetConnectionWithEncrptionType128bits : connectToAccessPoint() : wifi_encryption is not 128 bits.");
				stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
			}
		} else {
			TestLog
					.info("WifiControlPoint_004_GetConnectionWithEncrptionType128bits : connectToAccessPoint() : Given SSID is not there.");
			setResult(FAIL);
			stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
		}
	}

	private void doConnectWithEncryptionWEP128(WifiAccessPoint w_ap) {
		TestLog
				.info("WifiControlPoint_004_GetConnectionWithEncrptionType128bits : doConnectWithEncryptionWEP128() start");

		try {
			/* getting wifiConnectInfo using getWifiConnectionInfo()API */
			wifiConnectInfo = wifiMgr.getWifiConnectionInfo(w_ap);
		} catch (NullPointerException e) {
			TestLog.info("NullPointerException in getWifiConnectionInfo()-->"
					+ e.getMessage());
		}
		try {
			/*
			 * setting EncryptionType as WIFI_ENCRYPTION_WEP128 into
			 * wifiConnectInfo instance using setEncryptionType()API
			 */
			wifiConnectInfo
					.setEncryptionType(WifiConnectionInfo.WIFI_ENCRYPTION_WEP128);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in setEncryptionType()-->"
					+ e.getMessage());
		} catch (OperationNotSupportedException e) {
			TestLog
					.info("OperationNotSupportedException in setEncryptionType()-->"
							+ e.getExceptionID());
		}
		try {
			/*
			 * setting EncryptionKey as String "33304446374634364541000000" into
			 * wifiConnectInfo instance using setEncryptionKey()API
			 */
			wifiConnectInfo
					.setEncryptionKey(hexStringToByteArray("33304446374634364541000000"));
		} catch (NullPointerException e) {
			TestLog.info("NullPointerException in setEncryptionKey()-->"
					+ e.getMessage());
			setResult(FAIL);
		} catch (OperationNotSupportedException e) {
			TestLog
					.info("OperationNotSupportedException in setEncryptionKey()-->"
							+ e.getExceptionID());
			setResult(FAIL);
		}
		try {
			/*
			 * setting EncryptionAlg as WIFI_WEP_AUTH_ALG_SHARED_KEY into
			 * wifiConnectInfo instance using setEncryptionAlg()API
			 */
			wifiConnectInfo
					.setEncryptionAlg(WifiConnectionInfo.WIFI_WEP_AUTH_ALG_SHARED_KEY);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in setEncryptionAlg()-->"
					+ e.getMessage());
			setResult(FAIL);
		} catch (OperationNotSupportedException e) {
			TestLog
					.info("OperationNotSupportedException in setEncryptionAlg()-->"
							+ e.getExceptionID());
			setResult(FAIL);
		}

		try {
			/* getting connection_Timeout using getWifiTimeOutValues()API */
			int connection_Timeout = wifiMgr
					.getWifiTimeOutValues(WifiManager.WIFI_TIMEOUT_AP_CONNECTION);

			/* calling connect()API to get connection establishment notification */
			wifiMgr.connect(connection_Timeout,
					WifiPersistentInfo.WIFI_CONNECTION_TYPE_NETWORK,
					wifiConnectInfo);
			stall(connection_Timeout + 2000);
		} catch (NullPointerException e) {
			TestLog.info("NullPointerException in connect()-->"
					+ e.getMessage());
			setResult(FAIL);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in connect()-->"
					+ e.getMessage());
			setResult(FAIL);
		} catch (WifiException e) {
			TestLog.info("WifiException in connect()-->" + e.getExceptionID());
			setResult(FAIL);
		}
	}

	public void notifyConnectionStatus(WifiStatusEvent event) {
		TestLog
				.info("WifiControlPoint_004_GetConnectionWithEncrptionType128bits : notifyConnectionStatus() : Connection Status is "
						+ event.getStatus());

		boolean disconnect = false;
		if (event.getStatus() == WifiStatusEvent.WIFI_CONNECTION_STATUS_ESTABLISHED) {
			TestLog
					.info("WifiControlPoint_004_GetConnectionWithEncrptionType128bits : notifyConnectionStatus() : Connection of WIFI_ENCRYPTION_WEP128 Type has established");
			setResult(PASS);
			disconnect = true;
		} else if (event.getStatus() == WifiStatusEvent.WIFI_CONNECTION_STATUS_DROPPED) {
			TestLog
					.info("WifiControlPoint_004_GetConnectionWithEncrptionType128bits : notifyConnectionStatus() : WIFI Connection Status has dropped.");
			disconnect = false;
		} else if (event.getStatus() == WifiStatusEvent.WIFI_CONNECTION_STATUS_TIME_OUT) {
			TestLog
					.info("WifiControlPoint_004_GetConnectionWithEncrptionType128bits : notifyConnectionStatus() : WIFI Connection Status is timeout.");
			disconnect = false;
		} else {
			TestLog
					.info("WifiControlPoint_004_GetConnectionWithEncrptionType128bits : notifyConnectionStatus() : Connection has failed");
			setResult(FAIL);
		}
		if (disconnect == true) {
			doDisconnect();
		}
	}

	public void doDisconnect() {
		TestLog
				.info("WifiControlPoint_004_GetConnectionWithEncrptionType128bits : doDisconnect() start");

		try {
			/* calling disconnect()API to disconnect the established connection. */
			wifiMgr.disconnect();
			TestLog
					.info("WifiControlPoint_004_GetConnectionWithEncrptionType128bits : doDisconnect() : Connection has disconnect Successfully.");

		} catch (WifiException e) {
			TestLog
					.info("WifiControlPoint_004_GetConnectionWithEncrptionType128bits : doDisconnect() : Disconnect has failed."
							+ e.getExceptionID());
			setResult(FAIL);
		}
		

	}

	public void unInit() {
		TestLog
				.info("WifiControlPoint_004_GetConnectionWithEncrptionType128bits : unInit() start");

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
		apInfoObj = null;
		w_ap = null;
		wifiConnectInfo = null;
		wifiMgr = null;

		stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);

	}

	public static byte[] hexStringToByteArray(String s) {
		int len = s.length();
		byte[] data = new byte[len / 2];
		for (int i = 0; i < len; i += 2) {
			data[i / 2] = (byte) ((Character.digit(s.charAt(i), 16) << 4) + Character
					.digit(s.charAt(i + 1), 16));
		}
		return data;
	}

	public void notifyWpsRegistrationStatus(WifiStatusEvent event) {

		/* This is unimplemented method of WifiStatusListener */

	}

}
