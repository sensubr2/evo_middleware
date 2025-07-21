/* ***************************************************************************
 *  Created on Aug 9, 2009
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  DVRLiteLiveToPVR
 *  File Name           :  USBPlugginTestCase2.java
 *  Author              :  Anoop Samar
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.DVRLiteLiveToPVR;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.Device;
import com.nds.core.pluggable.device.DeviceConnectionListener;
import com.nds.core.pluggable.device.DeviceFilter;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.core.pluggable.device.DeviceStatus;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/*TC Description - User connects a Mass Storage device (USB)*/
public class USBPlugginTestCase2 extends TestCase {

	private TestCaseParam tcp = null;

	private Device device = null;

	private DeviceList deviceList = null;

	private DeviceConnectionListenerImpl connectionListener = new DeviceConnectionListenerImpl();

	private DeviceFilter filter = new DeviceFilter();

	private DeviceManager devManager = DeviceManager.getInstance();

	private boolean testCasePassed = false;

	public boolean init(String Id, TestCaseParam param) {
		tcp = param;
		boolean ret = true;

		filter.setBusType(BusType.USB);
		filter.setDeviceType(DeviceType.MASS_STORAGE);

		try {
			deviceList = devManager.getDeviceList(filter);
		} catch (ObjectNotCreatedException e) {
			TestLog
					.debug(" [init()] Exception IllegalArgumentException thrown by addConnectionListener()");
			e.printStackTrace();
			ret = false;
		}
		TestLog.debug(" Device list size is " + deviceList.size());

		if (deviceList.size() == 0) {
			showMessage(" Please connect the device ");
			try {
				TestLog.debug(" Registering the device connection listener ");
				devManager.addConnectionListener(connectionListener);				
			} catch (IllegalArgumentException e) {
				TestLog
						.debug(" [init()] Exception IllegalArgumentException thrown by addConnectionListener()");
				e.printStackTrace();
				ret = false;
			}

		} else {
			showMessage(" Device is already connected ");
			device = (Device) deviceList.get(ParameterExtractor
					.getIntParamValue(tcp, "INDEX"));
			if ((device.getBusInformation().getType() == BusType.USB)
					&& (device.getType() == DeviceType.MASS_STORAGE)) {
				testCasePassed = true;
				ret = false;
			}
		}
		System.out.println("ret" +ret);
		return ret;
	}

	public void execute() {
		System.out.println("Inside Execute");
		stall(30000);

	}

	private class DeviceConnectionListenerImpl implements
			DeviceConnectionListener {
		public void deviceStatusChanged(Device dev, int devStatus) {
			device = dev;
			if (devStatus == DeviceStatus.DEVICE_ATTACHED) {
				TestLog.debug(" Got device attach notification ");
				if (device.getBusInformation().getType() == BusType.USB) {
					TestLog.debug(" Device bus type is USB ");
					if (device.getType() == DeviceType.MASS_STORAGE) {
						TestLog.debug(" Device type is MASS_STORAGE ");
						testCasePassed = true;
					}
				}
			}
		}
	}

	public void unInit() {

		try {
			TestLog.debug(" Deregistering the device connection listener ");
			devManager.removeConnectionListener(connectionListener);
		} catch (IllegalArgumentException e) {
			TestLog
					.debug(" [unInit()] Exception IllegalArgumentException thrown by removeConnectionListener()");
			e.printStackTrace();
			testCasePassed = false;
		}
		if (testCasePassed == true) {
			TestLog.debug(" USBPlugginTestCase2 : PASSED ");
			setResult(PASS);
		} else {
			TestLog.debug(" USBPlugginTestCase2 : FAILED ");
			setResult(FAIL);
		}
	}
}
