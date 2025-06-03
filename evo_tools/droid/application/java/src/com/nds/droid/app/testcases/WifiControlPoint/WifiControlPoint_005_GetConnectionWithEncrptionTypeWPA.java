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
 *  File Name               :   WifiControlPoint_005_GetConnectionWithEncrptionTypeWPA.java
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

/* This Test case provide to get connection notification for security type as Encryption Type WIFI_ENCRYPTION_WPA */
public class WifiControlPoint_005_GetConnectionWithEncrptionTypeWPA extends
		TestCase implements WifiStatusListener {

	private WifiManager wifiMgr;
	private WifiAccessPointInfo apInfoObj = null;
	private WifiAccessPoint w_ap = null;
	private WifiAccessPointList list = null;
	WifiConnectionInfo wifiConnectInfo = null;
	private boolean isReturn;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("WifiControlPoint_005_GetConnectionWithEncrptionTypeWPA : init() start");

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
				.info("WifiControlPoint_005_GetConnectionWithEncrptionTypeWPA : execute() start");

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
				.info("WifiControlPoint_005_GetConnectionWithEncrptionTypeWPA : notifyScanStatus() : Scan Status is "
						+ event.getStatus());

		if (event.getStatus() == WifiStatusEvent.WIFI_SCAN_STATUS_COMPLETED) {
			TestLog
					.info("WifiControlPoint_005_GetConnectionWithEncrptionTypeWPA : notifyScanStatus() : Wifi Scan Status has passed.");
			connectToAccessPoint();
		} else {
			TestLog
					.info("WifiControlPoint_005_GetConnectionWithEncrptionTypeWPA : notifyScanStatus() : Wifi Scan Status has failed.");
			setResult(FAIL);
			stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
		}
	}

	public void connectToAccessPoint() {
		TestLog
				.info("WifiControlPoint_005_GetConnectionWithEncrptionTypeWPA : connectToAccessPoint() start");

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
					.info("WifiControlPoint_005_GetConnectionWithEncrptionTypeWPA : connectToAccessPoint() : Size of List is "
							+ list.size());
			WifiControlPointSuite.printAllScannedWifiSsid(list);
			for (index = 0; index < list.size(); index++) {
				/*TestLog.info("WifiControlPoints are : "+index + " : "+ ((WifiAccessPoint) list.elementAt(index)).getName()); */
				if (((WifiAccessPoint) list.elementAt(index)).getName() == "NDS_MW_WIFI_CI_DEEPIKA") {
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
				TestLog.info("WifiException in getWifiAccessPointInfo()-->"
						+ e1.getExceptionID());
			}

			/*
			 * getting wifi_encryption using getSupportedEncryptionInfo()API at
			 * position 1.
			 */
			int wifi_encryption = apInfoObj.getSupportedEncryptionInfo()[0]
					.getSupportedEncryption();
			TestLog
					.info("WifiControlPoint_005_GetConnectionWithEncrptionTypeWPA : connectToAccessPoint() : wifi_encryption is "
							+ wifi_encryption);
			if (wifi_encryption == WifiConnectionInfo.WIFI_ENCRYPTION_WPA) {
				TestLog
						.info("WifiControlPoint_005_GetConnectionWithEncrptionTypeWPA : connectToAccessPoint() : wifi_encryption is WPA.");
				doConnectWithEncryptionWPA(w_ap);

			} else {
				setResult(FAIL);
				TestLog
						.info("WifiControlPoint_005_GetConnectionWithEncrptionTypeWPA : connectToAccessPoint() : wifi_encryption is not WPA.");
				stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
			}
		} else {
			TestLog
					.info("WifiControlPoint_005_GetConnectionWithEncrptionTypeWPA : connectToAccessPoint() : Given SSID is not there.");
			setResult(FAIL);
			stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
		}
	}

	private void doConnectWithEncryptionWPA(WifiAccessPoint w_ap) {
		TestLog
				.info("WifiControlPoint_005_GetConnectionWithEncrptionTypeWPA : doConnectWithEncryptionWPA() start");

		String key = new String("ENGINEWIFI");
		try {
			/* getting wifiConnectInfo using getWifiConnectionInfo()API */
			wifiConnectInfo = wifiMgr.getWifiConnectionInfo(w_ap);
		} catch (NullPointerException e) {
			TestLog.info("NullPointerException in getWifiConnectionInfo()-->"
					+ e.getMessage());
		}
		try {
			/*
			 * setting EncryptionType as WIFI_ENCRYPTION_WPA into
			 * wifiConnectInfo instance using setEncryptionType()API
			 */
			wifiConnectInfo
					.setEncryptionType(WifiConnectionInfo.WIFI_ENCRYPTION_WPA);

			/*
			 * setting EncryptionKey as String "ENGINEWIFI" into wifiConnectInfo
			 * instance using setEncryptionKey()API
			 */
			wifiConnectInfo.setEncryptionKey(key.getBytes());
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

		/* getting connection_Timeout using getWifiTimeOutValues()API */
		int connection_Timeout = wifiMgr
				.getWifiTimeOutValues(WifiManager.WIFI_TIMEOUT_AP_CONNECTION);

		try {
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
				.info("WifiControlPoint_005_GetConnectionWithEncrptionTypeWPA : notifyConnectionStatus() : Connection Status is "
						+ event.getStatus());

		boolean disconnect = false;
		if (event.getStatus() == WifiStatusEvent.WIFI_CONNECTION_STATUS_ESTABLISHED) {
			TestLog
					.info("WifiControlPoint_005_GetConnectionWithEncrptionTypeWPA : notifyConnectionStatus() : Connection of WIFI_ENCRYPTION_WPA Type has established");
			setResult(PASS);
			disconnect = true;
		} else if (event.getStatus() == WifiStatusEvent.WIFI_CONNECTION_STATUS_DROPPED) {
			TestLog
					.info("WifiControlPoint_005_GetConnectionWithEncrptionTypeWPA : notifyConnectionStatus() : WIFI Connection Status has dropped.");
			disconnect = false;
		} else if (event.getStatus() == WifiStatusEvent.WIFI_CONNECTION_STATUS_TIME_OUT) {
			TestLog
					.info("WifiControlPoint_005_GetConnectionWithEncrptionTypeWPA : notifyConnectionStatus() : WIFI Connection Status is timeout.");
			disconnect = false;
		} else {
			TestLog
					.info("WifiControlPoint_005_GetConnectionWithEncrptionTypeWPA : notifyConnectionStatus() : Connection has failed");
			setResult(FAIL);
		}
		if (disconnect == true) {
			doDisconnect();
		}
	}

	public void doDisconnect() {
		TestLog
				.info("WifiControlPoint_005_GetConnectionWithEncrptionTypeWPA : doDisconnect() start");

		try {
			/* calling disconnect()API to disconnect the established connection. */
			wifiMgr.disconnect();
			TestLog
					.info("WifiControlPoint_005_GetConnectionWithEncrptionTypeWPA : doDisconnect() : Connection has disconnect Successfully.");

		} catch (WifiException e) {
			TestLog
					.info("WifiControlPoint_005_GetConnectionWithEncrptionTypeWPA : doDisconnect() : Disconnect has failed."
							+ e.getExceptionID());
			setResult(FAIL);
		}
		

	}

	public void unInit() {
		TestLog
				.info("WifiControlPoint_005_GetConnectionWithEncrptionTypeWPA : unInit() start");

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

	public void notifyWpsRegistrationStatus(WifiStatusEvent event) {

		/* This is unimplemented method of WifiStatusListener */

	}

}
