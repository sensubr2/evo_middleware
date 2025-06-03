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
 *  File Name               :   WifiControlPoint_038_initiateWpsRegistrationWithInvalidWPSRegistTime.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.WifiControlPoint;

import com.nds.core.pluggable.device.WifiDevice;
import com.nds.core.wifi.WifiException;
import com.nds.core.wifi.WifiManager;
import com.nds.core.wifi.WifiStatusEvent;
import com.nds.core.wifi.WifiStatusListener;
import com.nds.core.wifi.WifiWpsRegisterInfo;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* This Test Case provide to validation of initiateWpsRegistration() by passing Invalid registration_Timeout */
public class WifiControlPoint_038_initiateWpsRegistrationWithInvalidWPSRegistTime
		extends TestCase implements WifiStatusListener {

	private WifiManager wifiMgr = null;
	private WifiWpsRegisterInfo wifiWpsRegisterInfo = null;
	private TestCaseParam tcp;
	private boolean isReturn;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("WifiControlPoint_038_initiateWpsRegistrationWithInvalidWPSRegistTime : init() start");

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
				.info("WifiControlPoint_038_initiateWpsRegistrationWithInvalidWPSRegistTime : execute() start");

		/*
		 * getting wifiWpsRegisterInfo instance using
		 * getWifiWPSRegisterInfo()API
		 */
		wifiWpsRegisterInfo = wifiMgr.getWifiWPSRegisterInfo();

		/* getting device UUID from WifiControlPointSuite.wifiDevice */
		String device_UUID = "SOMEBLAH";
		try {
			/*
			 * setting device UUID into wifiWpsRegisterInfo instance using
			 * setDeviceUUID()API
			 */
			wifiWpsRegisterInfo.setDeviceUUID(device_UUID);
		} catch (NullPointerException e) {
			TestLog.info("NullPointerException in setDeviceUUID()-->"
					+ e.getMessage());
			setResult(FAIL);
		}
		try {
			/*
			 * setting configMethod as WIFI_WPS_CONFIG_PUSH_BUTTON in
			 * wifiWpsRegisterInfo instance using setConfigMethod()API
			 */
			wifiWpsRegisterInfo
					.setConfigMethod(WifiDevice.WIFI_WPS_CONFIG_PUSH_BUTTON);

			/*
			 * setting devicePasswordType as WIFI_WPS_PIN_TYPE_PUSH_BUTTON in
			 * wifiWpsRegisterInfo instance using setDevicePasswordType()API
			 */
			wifiWpsRegisterInfo
					.setDevicePasswordType(WifiWpsRegisterInfo.WIFI_WPS_PIN_TYPE_PUSH_BUTTON);
		} catch (IllegalArgumentException e) {
			TestLog
					.info("IllegalArgumentException in setDevicePasswordType()-->"
							+ e.getMessage());
			setResult(FAIL);
		}

		/*
		 * setting devicePassword as null in wifiWpsRegisterInfo instance using
		 * setDevicePassword()API
		 */
		wifiWpsRegisterInfo.setDevicePassword(null);

		/* getting registration_Timeout value is -1 from xml file */
		int registration_Timeout = ParameterExtractor.getIntParamValue(tcp,
				"WPS_REGISTRATION_TIMEOUT");
		try {
			/*
			 * calling initiateWpsRegistration()API by passing Invalid
			 * registration_Timeout,it will throw IllegalArgumentException
			 */
			wifiMgr.initiateWpsRegistration(registration_Timeout,
					wifiWpsRegisterInfo);
			setResult(FAIL);
		} catch (NullPointerException e) {
			TestLog.info("NullPointerException in initiateWpsRegistration()-->"
					+ e.getMessage());
			setResult(FAIL);
		} catch (IllegalArgumentException e) {
			TestLog
					.info("IllegalArgumentException in initiateWpsRegistration()-->"
							+ e.getMessage());
			setResult(PASS);
		} catch (WifiException e) {
			TestLog.info("WifiException in initiateWpsRegistration()-->"
					+ e.getExceptionID());
			setResult(FAIL);
		}

	}

	public void unInit() {
		TestLog
				.info("WifiControlPoint_038_initiateWpsRegistrationWithInvalidWPSRegistTime : unInit() start");

		try {
			/* deregistering using removeWifiStatusListener()API */
			wifiMgr.removeWifiStatusListener(this);
		} catch (NullPointerException e) {
			TestLog
					.info("NullPointerException in removeWifiStatusListener()-->"
							+ e.getMessage());
			setResult(FAIL);
		}
		wifiWpsRegisterInfo = null;
		tcp = null;
		wifiMgr = null;

	}

	public void notifyConnectionStatus(WifiStatusEvent event) {

		/* This is unimplemented method of WifiStatusListener */

	}

	public void notifyScanStatus(WifiStatusEvent event) {

		/* This is unimplemented method of WifiStatusListener */

	}

	public void notifyWpsRegistrationStatus(WifiStatusEvent event) {

		/* This is unimplemented method of WifiStatusListener */

	}

}
