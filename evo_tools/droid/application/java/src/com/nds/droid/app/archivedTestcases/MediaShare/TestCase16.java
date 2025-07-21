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
 *  File Name               :   TestCase16.java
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
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/*Testcase to get DLKNAdevice from deviceList() with valid  index */

public class TestCase16 extends TestCase implements
		DeviceDiscoveryStatusListener {

	private boolean status = false;

	private DLNAManager dlnaManager = null;

	private DLNADeviceHandler dlnaDeviceHandler = null;

	private DLNADeviceList dlnaDeviceList = null;

	private DLNADevice dlnaDevice = null;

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
			TestLog.debug("Register DLNADeviceUpdateListener :");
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

	public void deviceDiscoveryStatusReceived(DeviceDiscoveryStatus deviceDiscoveryStatus) 
	{
		TestLog.debug("deviceDiscoveryStatusReceived and status:" +deviceDiscoveryStatus.getDiscoveryStatus());

		if (deviceDiscoveryStatus.getDiscoveryStatus() == DeviceDiscoveryStatus.DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED) 
		{
			TestLog.debug("got notification as DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED:");

			try 
			{
				dlnaDeviceList = dlnaDeviceHandler.getDeviceList();

				if (dlnaDeviceList.size() > 0) 
				{
					TestLog.debug("trying to get DLNADevice with valid index");
					dlnaDevice = (DLNADevice) dlnaDeviceList.get(dlnaDeviceList.size() - 1);
					TestLog.debug("did not throw Exception So Testcase Passed:");
					status = true;
				} 

				if(status)
				{
					setResult(PASS);
				}
				else
				{
					TestLog.debug("DeviceList size is less than Zero");
					setResult(FAIL);
				}
			}
			catch(DLNAException e) 
			{
				TestLog.debug("while getting dlnaDeviceList got DLNAException:" +e.getExceptionId());
				setResult(FAIL);
			}
			catch(IndexOutOfBoundsException e)
			{
				TestLog.debug("got IndexOutOfBoundsException so Testcase Failed:");
				setResult(FAIL);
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

		TestLog.debug("deRegister DLNADeviceUpdateListener:");
		dlnaDeviceHandler.removeDeviceDiscoveryStatusListener(this);

		dlnaManager = null;

		dlnaDeviceHandler = null;

		dlnaDeviceList = null;

		dlnaDevice = null;

	}

}
