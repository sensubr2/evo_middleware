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
 *  File Name           :  USBPlugginTestCase5.java
 *  Author              :  Anoop Samar
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.DVRLiteLiveToPVR;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.DeviceException;
import com.nds.core.pluggable.device.DeviceFilter;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.core.pluggable.device.StorageDevice;
import com.nds.core.pluggable.device.StorageDeviceFormator;
import com.nds.core.pluggable.device.StorageDeviceStatus;
import com.nds.core.pluggable.device.StorageDeviceStatusListener;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/*TC Description - User doesn't want to format the storage device */
public class USBPlugginTestCase5 extends TestCase {

	private TestCaseParam tcp = null;

	private StorageDevice storageDevice = null;

	private StorageDeviceStatusListenerImpl statusListener = new StorageDeviceStatusListenerImpl();

	private DeviceFilter filter = new DeviceFilter();

	private boolean testCasePassed = true;

	public boolean init(String Id, TestCaseParam param) {
		tcp = param;
		boolean ret = true;

		filter.setBusType(BusType.USB);
		filter.setDeviceType(DeviceType.MASS_STORAGE);
		DeviceList deviceList = null;
		try {
			deviceList = DeviceManager.getInstance().getDeviceList(filter);
		} catch (ObjectNotCreatedException e) {
			TestLog
					.debug(" [init()] Exception IllegalArgumentException thrown by addConnectionListener()");
			e.printStackTrace();
			testCasePassed = false;
			ret = false;
		}
		TestLog.debug("Device List size is" + deviceList.size());

		if (deviceList.size() != 0) {
			storageDevice = (StorageDevice) deviceList.get(ParameterExtractor
					.getIntParamValue(tcp, "INDEX"));
			try {
				TestLog
						.debug(" Registering the storage device status listener ");
				storageDevice.addStatusListener(statusListener);
			} catch (IllegalArgumentException e) {
				TestLog
						.debug(" [init()] Exception IllegalArgumentException thrown by addStatusListener()");
				e.printStackTrace();
				testCasePassed = false;
				ret = false;
			}
		} else {
			TestLog.debug(" MASS_STORAGE device is not connected ");
			testCasePassed = false;
			ret = false;
		}
		return ret;
	}

	public void execute() {
		boolean rebootRequired = false;
		
		try {
			StorageDeviceFormator formator = new StorageDeviceFormator(
					storageDevice);
			formator.cancel(rebootRequired);
			stall(10000);
		} catch (IllegalArgumentException e) {
			TestLog
					.debug(" [execute()] Exception IllegalArgumentException thrown by StorageDeviceFormator()");
			e.printStackTrace();
			testCasePassed = false;			
		} catch (DeviceException e) {
			TestLog
					.debug(" [execute()] Exception DeviceException thrown by cancel()");
			e.printStackTrace();
			testCasePassed = false;				
		}		
	}

	private class StorageDeviceStatusListenerImpl implements
			StorageDeviceStatusListener {
		public void storageDeviceStatusChanged(StorageDevice storageDev,
				int devStatus) {

			storageDevice = storageDev;
			TestLog.debug(" Got storage device status notification ");
			TestLog.debug(" Storage device status is " + devStatus);
			if (devStatus == StorageDeviceStatus.STORAGE_DEVICE_FORMAT_START) {
				testCasePassed = false;
			} 
		}
	}

	public void unInit() {
		try {
			TestLog.debug(" Deregistering the storage device status listener ");
			storageDevice.removeStatusListener(statusListener);
		} catch (IllegalArgumentException e) {
			TestLog
					.debug(" [unInit()] Exception IllegalArgumentException thrown by removeStatusListener()");
			e.printStackTrace();
			testCasePassed = false;
		}
		if (testCasePassed == true) {
			TestLog.debug(" USBPlugginTestCase5 : PASSED ");
			setResult(PASS);
		} else {
			TestLog.debug(" USBPlugginTestCase5 : FAILED ");
			setResult(FAIL);
		}
	}
}
