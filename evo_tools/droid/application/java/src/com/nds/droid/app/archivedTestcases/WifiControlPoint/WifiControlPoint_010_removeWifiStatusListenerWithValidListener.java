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
 *  File Name               :   WifiControlPoint_010_removeWifiStatusListenerWithValidListener.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.WifiControlPoint;

import com.nds.core.wifi.WifiManager;
import com.nds.core.wifi.WifiStatusEvent;
import com.nds.core.wifi.WifiStatusListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* This Test case provide to validation of removeWifiStatusListener() with valid parameter */
public class WifiControlPoint_010_removeWifiStatusListenerWithValidListener
		extends TestCase implements WifiStatusListener {

	private WifiManager wifiMgr;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("WifiControlPoint_010_removeWifiStatusListenerWithValidListener : init() start");

		/* getting WifiManager instance from WifiControlPointSuite */
		wifiMgr = WifiControlPointSuite.wifiManager;

		return true;
	}

	public void execute() {
		TestLog
				.info("WifiControlPoint_010_removeWifiStatusListenerWithValidListener : execute() start");

		try {
			if (wifiMgr != null) {
				/* registering using addWifiStatusListener()API */
				wifiMgr.addWifiStatusListener(this);
			}
		} catch (NullPointerException e) {
			TestLog.info("NullPointerException in addWifiStatusListener()-->"
					+ e.getMessage());
			setResult(FAIL);
		}
		try {
			/* deregistering using removeWifiStatusListener()API */
			wifiMgr.removeWifiStatusListener(this);
			status = true;
		} catch (NullPointerException e) {
			setResult(FAIL);
			TestLog
					.info("NullPointerException in removeWifiStatusListener()-->"
							+ e.getMessage());
		}
	}

	public void unInit() {
		TestLog
				.info("WifiControlPoint_010_removeWifiStatusListenerWithValidListener : unInit() start");

		wifiMgr = null;
		if (status) {
			TestLog
					.info("WifiControlPoint_010_removeWifiStatusListenerWithValidListener : unInit() status is pass.");
			setResult(PASS);
		} else {
			TestLog
					.info("WifiControlPoint_010_removeWifiStatusListenerWithValidListener : unInit() status is fail.");
			setResult(FAIL);
		}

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
