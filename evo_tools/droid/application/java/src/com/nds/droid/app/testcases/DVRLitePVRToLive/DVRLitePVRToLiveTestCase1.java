/* ***************************************************************************
 *  Created on Feb 9, 2009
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
 *  Task/Module Name    :  DVRLitePVRToLive
 *  File Name           :  DVRLitePVRToLiveTestCase1.java
 *  Author              :  Anoop Samar
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.DVRLitePVRToLive;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.DeviceException;
import com.nds.core.pluggable.device.DeviceFilter;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.core.pluggable.device.DeviceMode;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.core.pluggable.device.StorageDevice;
import com.nds.core.pluggable.device.StorageDeviceStatus;
import com.nds.core.pluggable.device.StorageDeviceStatusListener;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/*TC Description - User removes the Mass Storage device (USB) by safe removal option */
public class DVRLitePVRToLiveTestCase1 extends TestCase {

	private TestCaseParam tcp = null;

	private DeviceList deviceList = null;

	private StorageDevice storageDevice = null;

	private DeviceFilter filter = new DeviceFilter();

	private DeviceManager devManager = DeviceManager.getInstance();

	private StorageDeviceStatusListenerImpl statusListener = new StorageDeviceStatusListenerImpl();

	private boolean testCasePassed = true;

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
				ret = false;
			}
		} else {
			TestLog.debug(" MASS_STORAGE device is not connected ");
			ret = false;
		}
		return ret;
	}

	public void execute() {

		try {
			storageDevice.setMode(DeviceMode.XTV, false);
			stall(30000);
		} catch (IllegalArgumentException e) {
			TestLog
					.debug(" [init()] Exception InvalidParameterException thrown by setMode()");
			e.printStackTrace();
			testCasePassed = false;
		} catch (DeviceException e) {			
			TestLog
					.debug(" [init()] Exception DeviceException thrown by setMode()");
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
			if (devStatus == StorageDeviceStatus.STORAGE_DEVICE_DEACTIVATED) {
				testCasePassed = true;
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
			TestLog.debug(" DVRLitePVRToLiveTestCase1 : PASSED ");
			setResult(PASS);
		} else {
			TestLog.debug(" DVRLitePVRToLiveTestCase1 : FAILED ");
			setResult(FAIL);
		}
	}

}