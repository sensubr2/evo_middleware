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
 *  File Name               :   TestCase13.java
 *  Author                  :   SINDHU RAJ G
 *
 *****************************************************************************
 */

import com.nds.core.dlna.DLNADeviceHandler;
import com.nds.core.dlna.DLNADeviceUpdateEvent;
import com.nds.core.dlna.DLNADeviceUpdateListener;
import com.nds.core.dlna.DLNAException;
import com.nds.core.dlna.DLNAManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/*Testcase to get DLNADeviceUpdateListener notification once the device is added/removed*/

public class TestCase13 extends TestCase implements DLNADeviceUpdateListener {

	private DLNAManager dlnaManager = null;

	private DLNADeviceHandler dlnaDeviceHandler = null;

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
			TestLog.debug("Register DLNADeviceUpdateListener:");
			dlnaDeviceHandler.addDeviceUpdateListener(this);
			dlnaDeviceHandler.startDeviceDiscovery();
			TestLog.debug("started DeviceDiscovery:");
			TestLog.debug("wait for 10 seconds");
			stall(10000);

		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException:" + e.getMessage());
			setResult(FAIL);
		} catch (DLNAException e) {
			TestLog.debug("DLNAException:" + e.getExceptionId());
			setResult(FAIL);
		}
	}

	public void deviceUpdateReceived(DLNADeviceUpdateEvent deviceUpdateEvent) {

		TestLog.debug("got DLNADeviceUpdateListener notification:");
		if (deviceUpdateEvent.getId() == DLNADeviceUpdateEvent.COMPATIBLE_DEVICE_ADDED) {
			TestLog
					.debug("COMPATIBLE_DEVICE_ADDED into the List, so Testcase passed:");
			setResult(PASS);
		} else if (deviceUpdateEvent.getId() == DLNADeviceUpdateEvent.DEVICE_REMOVED) {
			TestLog.debug("DEVICE_REMOVED from the list, so Testcase passed:");
			setResult(PASS);
		} else if (deviceUpdateEvent.getId() == DLNADeviceUpdateEvent.DEVICE_UPDATED) {
			TestLog.debug("DEVICE_UPDATED in the list,So Testcase Passed:");
			setResult(PASS);
		} else {
			TestLog.debug("got Unknown callback ,so Testcase Failed:");
			setResult(FAIL);
		}
	}

	public void unInit() {

		TestLog.debug("inside unInit");

		try {
			dlnaDeviceHandler.stopDeviceDiscovery();
			TestLog.debug("stopped DeviceDiscovery:");
		} catch (DLNAException e) {
			TestLog.debug("DLNAException:" + e.getExceptionId());
		}

		TestLog.debug("deRegister DLNADeviceUpdateListener:");
		dlnaDeviceHandler.removeDeviceUpdateListener(this);

		dlnaManager = null;

		dlnaDeviceHandler = null;

	}

}
