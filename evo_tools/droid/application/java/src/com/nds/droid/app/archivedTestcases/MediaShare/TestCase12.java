package com.nds.droid.app.testcases.MediaShare;

/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   MediaShare
 *  File Name               :   TestCase12.java
 *  Author                  :   SINDHU RAJ G
 *
 *****************************************************************************
 */

import com.nds.core.dlna.DLNADeviceHandler;
import com.nds.core.dlna.DLNAManager;
import com.nds.core.dlna.DeviceDiscoveryStatus;
import com.nds.core.dlna.DeviceDiscoveryStatusListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* Testcase to get deviceDiscoveryStatusReceived notification without starting DeviceDiscovery */

public class TestCase12 extends TestCase implements
		DeviceDiscoveryStatusListener {

	private DLNAManager dlnaManager = null;

	private DLNADeviceHandler dlnaDeviceHandler = null;

	private boolean status = true;

	public boolean init(String arg0, TestCaseParam arg1) {

		TestLog.debug("Inside init");

		dlnaManager = DLNAManager.getInstance();

		return true;
	}

	public void execute() {

		TestLog.debug("inside Execute");

		try {
			dlnaDeviceHandler = dlnaManager
					.getDLNADeviceHandler(MediaShareSuite.discoverDeviceType);
			dlnaDeviceHandler.setDeviceDiscoveryFilter(MediaShareSuite.deviceFilter);
			TestLog.debug("Register DeviceDiscoveryStatusListener:");
			dlnaDeviceHandler.addDeviceDiscoveryStatusListener(this);

			TestLog.debug("wait for 5 seconds");
			stall(5000);

		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException:" + e.getMessage());
			status = false;

		}
	}

	public void deviceDiscoveryStatusReceived(
			DeviceDiscoveryStatus deviceDiscoveryStatus) {

		TestLog.debug("deviceDiscoveryStatusReceived and status:"
				+ deviceDiscoveryStatus.getDiscoveryStatus());

		if (deviceDiscoveryStatus.getDiscoveryStatus() == DeviceDiscoveryStatus.DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED) {
			TestLog
					.debug("got notification as DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED:");

			TestLog.debug("got UnEpected notification So TestCase Failed:");
			status = false;
		}
	}

	public void unInit() {

		TestLog.debug("inside unInit");

		if (status == false) {
			TestLog.debug("TestCase Failed:");
			setResult(FAIL);
		} else {
			TestLog.debug("TestCase Passed:");
			setResult(PASS);
		}

		TestLog.debug("deRegister DeviceDiscoveryStatusListener:");
		dlnaDeviceHandler.removeDeviceDiscoveryStatusListener(this);

		dlnaManager = null;

		dlnaDeviceHandler = null;

	}

}
