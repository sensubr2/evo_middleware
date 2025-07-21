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
 *  File Name               :   TestCase7.java
 *  Author                  :   SINDHU RAJ G
 *
 *****************************************************************************
 */

import com.nds.core.dlna.DLNADevice;
import com.nds.core.dlna.DLNADeviceHandler;
import com.nds.core.dlna.DLNADeviceList;
import com.nds.core.dlna.DLNAException;
import com.nds.core.dlna.DLNAManager;
import com.nds.core.dlna.DeviceDiscoveryStatus;
import com.nds.core.dlna.DeviceDiscoveryStatusListener;
import com.nds.core.util.OperationNotSupportedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/*TestCase to get DLNA deviceList and try to add(unsupported method) DLNADevice into particular index in the list */

public class TestCase7 extends TestCase implements
		DeviceDiscoveryStatusListener {

	private DLNAManager dlnaManager = null;

	private DLNADeviceHandler dlnaDeviceHandler = null;

	private DLNADeviceList dlnaDeviceList = null;

	private DLNADevice dlnaDevice = null;

	private int index = -1;

	public boolean init(String arg0, TestCaseParam arg1) {

		TestLog.debug("Inside init");

		dlnaManager = DLNAManager.getInstance();

		return true;
	}

	public void execute() {

		TestLog.debug("inside Execute");

		try {
			dlnaDeviceHandler = dlnaManager.getDLNADeviceHandler(MediaShareSuite.discoverDeviceType);
			dlnaDeviceHandler.setDeviceDiscoveryFilter(MediaShareSuite.deviceFilter);
			
			TestLog.debug("Register DeviceDiscoveryStatusListener:");
			dlnaDeviceHandler.addDeviceDiscoveryStatusListener(this);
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

	public void deviceDiscoveryStatusReceived(
			DeviceDiscoveryStatus deviceDiscoveryStatus) {

		TestLog.debug("deviceDiscoveryStatusReceived and status:"
				+ deviceDiscoveryStatus.getDiscoveryStatus());

		if (deviceDiscoveryStatus.getDiscoveryStatus() == DeviceDiscoveryStatus.DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED) {
			TestLog
					.debug("got notification as DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED:");

			try {
				dlnaDeviceList = dlnaDeviceHandler.getDeviceList();
				if (dlnaDeviceList.size() >= 0) {
					dlnaDeviceList.add(index, dlnaDevice);
					TestLog.debug("did not throw Exception So TestCase Failed");
					setResult(FAIL);
				} else {
					TestLog.debug("DeviceList size is less than Zero");
					setResult(FAIL);
				}

			} catch (DLNAException e) {
				TestLog.debug("while getting dlnaDeviceList got DLNAException:"
						+ e.getExceptionId());
				setResult(FAIL);
			} catch (OperationNotSupportedException e) {
				TestLog
						.debug("got OperationNotSupportedException So Testcase passed");
				setResult(PASS);
			}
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

		TestLog.debug("deRegister DeviceDiscoveryStatusListener:");
		dlnaDeviceHandler.removeDeviceDiscoveryStatusListener(this);

		dlnaManager = null;

		dlnaDeviceHandler = null;

		dlnaDeviceList = null;

		dlnaDevice = null;

	}

}
