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
 *  File Name           :  DVRLITE_008_SafeRemoval.java
 *  Author              :  Vikash Shah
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
import com.nds.core.pluggable.device.StorageDeviceMode;
import com.nds.core.pluggable.device.StorageDeviceStatus;
import com.nds.core.pluggable.device.StorageDeviceStatusListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/*TC Description - User does safe removal of the storage device */
public class DVRLITE_008_SafeRemoval extends TestCase implements StorageDeviceStatusListener{
	
	private String TC = "DVRLITE_008_SafeRemoval, ";
	
	private StorageDevice storageDevice = null;
	
	private DeviceFilter filter = new DeviceFilter();
	
	private boolean testCasePassed = false;
	
	public boolean init(String Id, TestCaseParam param) {
		boolean ret = true;
		
		filter.setBusType(BusType.USB);
		filter.setDeviceType(DeviceType.MASS_STORAGE);
		DeviceList deviceList = null;
		try {
			deviceList = DeviceManager.getInstance().getDeviceList(filter);
		} catch (ObjectNotCreatedException e) {
			TestLog
				.debug(TC + " ObjectNotCreatedException thrown by addConnectionListener()");
			e.printStackTrace();
			ret = false;
		}
		TestLog.debug(TC + "Device List size is" + deviceList.size());
		if (deviceList.size() != 0) {
			storageDevice = (StorageDevice) deviceList.get(DVRLITESuite.INDEX);
			try {
				storageDevice.addStatusListener(this);
				storageDevice.setMode(StorageDeviceMode.PVR, false);
			}catch (IllegalArgumentException e) {
				TestLog
					.debug(TC + " [init()] Exception IllegalArgumentException thrown by setMode()");
				e.printStackTrace();
				testCasePassed = false;
			}catch (DeviceException e) {
				TestLog
					.debug(TC + " [init()] Exception DeviceException thrown by setMode()");
				e.printStackTrace();
				testCasePassed = false;
			}
		}else {
			TestLog.debug(TC + " MASS_STORAGE device is not connected ");
			ret = false;
		}
		
		return ret;
	}
	
	public void execute() {
		System.out.println("Inside Execute");
		/*
		 * Wait for Safe Removal to happen, confirmed by Storage Device status notification.
		 */
		stall(30000);
	}
	
	public void unInit() {
		
		if (storageDevice != null){
			try {
				TestLog.debug(TC + " Deregistering the storage device status listener ");
				storageDevice.removeStatusListener(this);
			}catch (IllegalArgumentException e) {
				TestLog
					.debug(TC + " [unInit()] Exception IllegalArgumentException thrown by removeStatusListener()");
				e.printStackTrace();
				testCasePassed = false;
			}
		}else{
			TestLog.debug(TC + " storage device object is null. No storage device connected");
		}
		if (testCasePassed == true) {
			TestLog.debug(TC + " DVRLITE_008_SafeRemoval : PASSED ");
			setResult(PASS);
		} else {
			TestLog.debug(TC + " DVRLITE_008_SafeRemoval : FAILED ");
			setResult(FAIL);
		}
	}
	
	public void storageDeviceStatusChanged(StorageDevice storageDev,
			int devStatus) {

		storageDevice = storageDev;
		TestLog.debug(TC + " Got storage device status notification ");
		TestLog.debug(TC + " Storage device status is " + devStatus);

		if ((devStatus == StorageDeviceStatus.STORAGE_DEVICE_DEACTIVATED)) {
			testCasePassed = true;
		} else {
			testCasePassed = false;
		}
		
	}
	
}