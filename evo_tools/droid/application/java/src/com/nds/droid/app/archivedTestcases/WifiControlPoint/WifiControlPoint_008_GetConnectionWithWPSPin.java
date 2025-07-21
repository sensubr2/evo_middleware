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
 *  File Name               :   WifiControlPoint_008_GetConnectionWithWPSPin.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.WifiControlPoint;

import com.nds.core.pluggable.device.WifiDevice;
import com.nds.core.wifi.WifiAccessPoint;
import com.nds.core.wifi.WifiAccessPointInfo;
import com.nds.core.wifi.WifiAccessPointList;
import com.nds.core.wifi.WifiException;
import com.nds.core.wifi.WifiManager;
import com.nds.core.wifi.WifiPersistentInfo;
import com.nds.core.wifi.WifiStatusEvent;
import com.nds.core.wifi.WifiStatusListener;
import com.nds.core.wifi.WifiWpsConnectionInfoImpl;
import com.nds.core.wifi.WifiWpsRegisterInfo;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* This test case can not run in CI because manually i have to put auto generated password from application on router */
/* This Test case provide to get connection notification for WPS(WIFI_CONNECTION_TYPE_WPS_PIN_BASED) */
public class WifiControlPoint_008_GetConnectionWithWPSPin extends TestCase
		implements WifiStatusListener {

	private WifiManager wifiMgr;
	private WifiWpsConnectionInfoImpl wifiConnectInfo = null;
	private WifiWpsRegisterInfo wifiWpsRegisterInfo = null;
	private WifiDevice wifiDevce;
	private WifiAccessPointInfo apInfoObj = null;
	private WifiAccessPoint w_ap = null;
	private WifiAccessPointList list = null;
	private boolean isReturn;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("WifiControlPoint_008_GetConnectionWithWPSPin : init() start");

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
				.info("WifiControlPoint_008_GetConnectionWithWPSPin : execute() start");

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
				.info("WifiControlPoint_008_GetConnectionWithWPSPin : notifyScanStatus() : Scan Status is "
						+ event.getStatus());

		if (event.getStatus() == WifiStatusEvent.WIFI_SCAN_STATUS_COMPLETED) {
			TestLog
					.info("WifiControlPoint_008_GetConnectionWithWPSPin : notifyScanStatus() : Wifi Scan Status has passed.");
			connectToAccessPoint();
		} else {
			TestLog
					.info("WifiControlPoint_008_GetConnectionWithWPSPin : notifyScanStatus() : Wifi Scan Status has failed.");
			setResult(FAIL);
			stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
		}
	}

	public void connectToAccessPoint() {
		TestLog
				.info("WifiControlPoint_008_GetConnectionWithWPSPin : connectToAccessPoint() start");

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
					.info("WifiControlPoint_008_GetConnectionWithWPSPin : connectToAccessPoint() : Size of List is "
							+ list.size());
			for (index = 0; index < list.size(); index++) {
				if (((WifiAccessPoint) list.elementAt(index)).getName() == "WIFIWPSENGINE") {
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

			if (apInfoObj.hasWpsInfo()) {
				TestLog
						.info("WifiControlPoint_008_GetConnectionWithWPSPin : connectToAccessPoint() : wifi_encryption is WPS");
				doWPSRegistration();
			} else {
				TestLog
						.info("WifiControlPoint_008_GetConnectionWithWPSPin : connectToAccessPoint() : wifi_encryption is not WPS.");
				setResult(FAIL);
				stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
			}
		} else {
			TestLog
					.info("WifiControlPoint_008_GetConnectionWithWPSPin : connectToAccessPoint() : Given SSID is not there.");
			setResult(FAIL);
			stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);
		}
	}

	private void doWPSRegistration() {
		TestLog
				.info("WifiControlPoint_008_GetConnectionWithWPSPin : doWPSRegistration() start");

		byte[] byteArray = new byte[WifiWpsRegisterInfo.WIFI_WPS_MAX_DEVICE_PWD_LENGTH];
		String str = null;

		/*
		 * getting wifiWpsRegisterInfo instance using
		 * getWifiWPSRegisterInfo()API
		 */
		wifiWpsRegisterInfo = wifiMgr.getWifiWPSRegisterInfo();
		wifiDevce = WifiControlPointSuite.wifiDevice;
		if (wifiDevce != null) {
			try {
				/*
				 * setting DeviceUUID in wifiWpsRegisterInfo instance using
				 * setDeviceUUID()API
				 */
				wifiWpsRegisterInfo.setDeviceUUID(wifiDevce.getUUID());
			} catch (NullPointerException e) {
				TestLog.info("NullPointerException in setDeviceUUID()-->"
						+ e.getMessage());
				setResult(FAIL);
			}
		}
		try {
			byteArray = wifiMgr.generateWpsDevicePassword();
		} catch (WifiException e) {
			TestLog.info("WifiException in generateWpsDevicePassword()-->"
					+ e.getExceptionID());

		}

		if (byteArray != null) {
			StringBuffer string = new StringBuffer();
			for (int i = 0; i < byteArray.length; ++i) {
				string.append((char) byteArray[i]);
			}
			str = string.toString();
		}

		System.out.println("Wps Device password is " + str);

		try {
			/*
			 * setting ConfigMethod in wifiWpsRegisterInfo instance using
			 * setConfigMethod()API
			 */
			wifiWpsRegisterInfo
					.setConfigMethod(WifiDevice.WIFI_WPS_CONFIG_LABEL
							| WifiDevice.WIFI_WPS_CONFIG_DISPLAY
							| WifiDevice.WIFI_WPS_CONFIG_KEYPAD);

			/*
			 * setting DevicePasswordType as WIFI_WPS_PIN_TYPE_PUSH_BUTTON in
			 * wifiWpsRegisterInfo instance using setDevicePasswordType()API
			 */
			wifiWpsRegisterInfo
					.setDevicePasswordType(WifiWpsRegisterInfo.WIFI_WPS_PIN_TYPE_DEFAULT);
		} catch (IllegalArgumentException e) {
			TestLog
					.info("IllegalArgumentException in setDevicePasswordType()-->"
							+ e.getMessage());
		}
		wifiWpsRegisterInfo.setDevicePassword(byteArray);

		/* getting registration_Timeout using getWifiTimeOutValues()API */
		int registration_Timeout = wifiMgr
				.getWifiTimeOutValues(WifiManager.WIFI_TIMEOUT_WPS_REGISTRATION);

		/*
		 * Printing Message for viewer to enter auto generate password from
		 * application on Router
		 */
		showMessage("Enter the Device pin:---- ");
		stall(WifiControlPointSuite.WAIT_TIME_SHOW_MESSAGE);
		try {
			/* do WPS registration using initiateWpsRegistration()API */
			wifiMgr.initiateWpsRegistration(registration_Timeout,
					wifiWpsRegisterInfo);

		} catch (NullPointerException e) {
			TestLog.info("NullPointerException in initiateWpsRegistration()-->"
					+ e.getMessage());
			setResult(FAIL);
		} catch (IllegalArgumentException e) {
			TestLog
					.info("IllegalArgumentException in initiateWpsRegistration()-->"
							+ e.getMessage());
			setResult(FAIL);
		} catch (WifiException e) {
			TestLog.info("WifiException in initiateWpsRegistration()-->"
					+ e.getExceptionID());
			setResult(FAIL);
		}
		stall(registration_Timeout + 2000);

	}

	public void notifyWpsRegistrationStatus(WifiStatusEvent event) {
		TestLog
				.info("WifiControlPoint_008_GetConnectionWithWPSPin : notifyWpsRegistrationStatus() : Registration Status is "
						+ event.getStatus());

		if (event.getStatus() == WifiStatusEvent.WIFI_WPS_REGISTRATION_STATUS_SUCCESS) {
			TestLog
					.info("WifiControlPoint_008_GetConnectionWithWPSPin : notifyWpsRegistrationStatus() : Registration has successfully");
			doWPSPinConnection();
		} else if (event.getStatus() == WifiStatusEvent.WIFI_WPS_REGISTRATION_STATUS_FAILED) {
			TestLog
					.info("WifiControlPoint_008_GetConnectionWithWPSPin : notifyWpsRegistrationStatus() : Registration has failed");
			setResult(FAIL);
		} else if (event.getStatus() == WifiStatusEvent.WIFI_WPS_STATUS_MULTIPLE_PBC_SESSIONS_DETECTED) {
			TestLog
					.info("WifiControlPoint_008_GetConnectionWithWPSPin : notifyWpsRegistrationStatus() : PBC session detected");
			setResult(FAIL);
		} else if (event.getStatus() == WifiStatusEvent.WIFI_WPS_INVALID_PIN) {
			TestLog
					.info("WifiControlPoint_008_GetConnectionWithWPSPin : notifyWpsRegistrationStatus() : Invalid PIN");
			setResult(FAIL);
		} else if (event.getStatus() == WifiStatusEvent.WIFI_WPS_STATUS_REGISTRATION_TIME_OUT) {
			TestLog
					.info("WifiControlPoint_008_GetConnectionWithWPSPin : notifyWpsRegistrationStatus() : Registration time out");
			setResult(FAIL);
		} else {
			TestLog
					.info("WifiControlPoint_008_GetConnectionWithWPSPin : notifyWpsRegistrationStatus() : Unknow status");
			setResult(FAIL);
		}
	}

	public void doWPSPinConnection() {
		TestLog
				.info("WifiControlPoint_008_GetConnectionWithWPSPin : doWPSPinConnection() : start");

		try {
			/*
			 * getting wifiConnectInfo instance using
			 * getWpsAccessPointConnectionInfo()API
			 */
			wifiConnectInfo = (WifiWpsConnectionInfoImpl) wifiMgr
					.getWpsAccessPointConnectionInfo();
		} catch (WifiException e) {
			TestLog
					.info("WifiException in getWpsAccessPointConnectionInfo()-->"
							+ e.getExceptionID());
		}

		/* getting connection_Timeout using getWifiTimeOutValues()API */
		int connection_Timeout = wifiMgr
				.getWifiTimeOutValues(WifiManager.WIFI_TIMEOUT_AP_CONNECTION);
		try {
			wifiMgr.connect(connection_Timeout,
					WifiPersistentInfo.WIFI_CONNECTION_TYPE_WPS_PIN_BASED,
					wifiConnectInfo);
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
		stall(connection_Timeout + 2000);

	}

	public void notifyConnectionStatus(WifiStatusEvent event) {
		TestLog
				.info("WifiControlPoint_008_GetConnectionWithWPSPin : notifyConnectionStatus() : Connection Status is "
						+ event.getStatus());

		boolean disconnect = false;
		if (event.getStatus() == WifiStatusEvent.WIFI_CONNECTION_STATUS_ESTABLISHED) {
			TestLog
					.info("WifiControlPoint_008_GetConnectionWithWPSPin : notifyConnectionStatus() : Connection of WPS_PIN Type has established");
			setResult(PASS);
			disconnect = true;
		} else if (event.getStatus() == WifiStatusEvent.WIFI_CONNECTION_STATUS_DROPPED) {
			TestLog
					.info("WifiControlPoint_008_GetConnectionWithWPSPin : notifyConnectionStatus() : WIFI Connection Status has dropped.");
			disconnect = false;
		} else if (event.getStatus() == WifiStatusEvent.WIFI_CONNECTION_STATUS_TIME_OUT) {
			TestLog
					.info("WifiControlPoint_008_GetConnectionWithWPSPin : notifyConnectionStatus() : WIFI Connection Status is timeout.");
			disconnect = false;
		} else {
			TestLog
					.info("WifiControlPoint_008_GetConnectionWithWPSPin : notifyConnectionStatus() : Connection has failed");
			setResult(FAIL);
		}
		if (disconnect == true) {
			doDisconnect();
		}
	}

	public void doDisconnect() {
		TestLog
				.info("WifiControlPoint_008_GetConnectionWithWPSPin : doDisconnect() start");

		try {
			/* calling disconnect()API to disconnect the established connection. */
			wifiMgr.disconnect();
			TestLog
					.info("WifiControlPoint_008_GetConnectionWithWPSPin : doDisconnect() : Connection has disconnect Successfully.");

		} catch (WifiException e) {
			TestLog
					.info("WifiControlPoint_008_GetConnectionWithWPSPin : doDisconnect() : Disconnect has failed."
							+ e.getExceptionID());
			setResult(FAIL);
		}
		stall(WifiControlPointSuite.CLEAR_WAIT_TIME_IN_SEC);

	}

	public void unInit() {
		TestLog
				.info("WifiControlPoint_008_GetConnectionWithWPSPin : unInit() start");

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
		apInfoObj = null;
		w_ap = null;
		list = null;
		wifiWpsRegisterInfo = null;
		wifiMgr = null;
		wifiDevce = null;

	}

}
