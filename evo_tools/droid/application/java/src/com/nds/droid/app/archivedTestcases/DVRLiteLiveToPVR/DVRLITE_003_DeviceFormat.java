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
 *  File Name           :  DVRLITE_003_DeviceFormat.java
 *  Author              :  Vikash Shah
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.DVRLiteLiveToPVR;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.Device;
import com.nds.core.pluggable.device.DeviceConnectionListener;
import com.nds.core.pluggable.device.DeviceException;
import com.nds.core.pluggable.device.DeviceFilter;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.core.pluggable.device.DeviceStatus;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.core.pluggable.device.StorageDevice;
import com.nds.core.pluggable.device.StorageDeviceFormator;
import com.nds.core.pluggable.device.StorageDeviceMode;
import com.nds.core.pluggable.device.StorageDeviceStatus;
import com.nds.core.pluggable.device.StorageDeviceStatusListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.geniesupport.GenieSupport;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemState;
import com.nds.epg.system.SystemStateChangeListener;

/*TC Description - User sets the storage device mode as XTV, formats the device and then wait for change the system state to PVR.*/
public class DVRLITE_003_DeviceFormat extends TestCase implements DeviceConnectionListener,SystemStateChangeListener,StorageDeviceStatusListener{

	private String TC = "DVRLITE_003_DeviceFormat, ";
	
	private StorageDevice storageDevice = null;

	private DeviceList deviceList = null;

	private DeviceFilter filter = new DeviceFilter();
	
	private GenieSupport deviceController = GenieSupport.getInstance();

	private boolean testCasePassed = false;

	private DVRLITE_003_DeviceFormat myTestCase = this;
	
	private int deviceId = 0;

	public boolean init(String Id, TestCaseParam param) {
		boolean status = true;

		try {

			filter.setBusType(BusType.USB);
			filter.setDeviceType(DeviceType.MASS_STORAGE);
			deviceList = DeviceManager.getInstance().getDeviceList(filter);
			TestLog.debug(TC + "Device List size is" + deviceList.size());

			if (deviceList.size() != 0) {
				storageDevice = (StorageDevice) deviceList
						.get(DVRLITESuite.INDEX);

			DeviceManager.getInstance().addConnectionListener(this);

			deviceId = storageDevice.getHandle();
			deviceController.setUsbStatus(deviceId, false);
					
			deviceController.setUsbStatus(deviceId, true);

			}

		} catch (ObjectNotCreatedException e) {
			TestLog
					.debug(TC + " ObjectNotCreatedException thrown by addConnectionListener()");
			e.printStackTrace();
			status = false;
		} catch (IllegalArgumentException e) {
			TestLog
					.debug(TC + " [init()] Exception IllegalArgumentException thrown by addStatusListener()");
			e.printStackTrace();
			status = false;
		}		
		return status;
	}

	public void execute() {
		try {
			storageDevice.setMode(StorageDeviceMode.PVR, true);
			/*
			 * Wait for System State to change to PVR mode.
			 */
			stall(30000);
		} catch (IllegalArgumentException e) {
			TestLog
					.debug(TC + " [init()] Exception IllegalArgumentException thrown by setMode()");
			e.printStackTrace();
			testCasePassed = false;
		} catch (DeviceException e) {
			TestLog
					.debug(TC + " [init()] Exception DeviceException thrown by setMode()");
			e.printStackTrace();
			testCasePassed = false;
		}

	}

	public void unInit() {

		try {
			TestLog.debug(TC + " Deregistering the device connection listener ");
			DeviceManager.getInstance().removeConnectionListener(this);
			TestLog.debug(TC + " Deregistering the storage device status listener ");
			storageDevice.removeStatusListener(this);
			TestLog.debug(TC + " Deregistering the system state change listener ");
			SystemManager.getInstance().deregisterSystemStateChangeListener(this);
		} catch (IllegalArgumentException e) {
			TestLog
					.debug(TC + " [unInit()] Exception IllegalArgumentException thrown by removeStatusListener()");
			e.printStackTrace();
			testCasePassed = false;
		}
		if (testCasePassed == true) {
			TestLog.debug(TC + " DVRLITE_003_DeviceFormat : PASSED ");
			setResult(PASS);
		} else {
			TestLog.debug(TC + " DVRLITE_003_DeviceFormat : FAILED ");
			setResult(FAIL);
		}
	}

	public void deviceStatusChanged(Device device, int deviceStatus) {
		
		TestLog.debug(TC + " deviceStatusChanged notification recieved ");
		
		switch (deviceStatus) {
		case DeviceStatus.DEVICE_ATTACHED:
			
			if (device.getType() == DeviceType.MASS_STORAGE){
				TestLog.debug(TC + " Device Mass Storage deviceStatusChanged DEVICE_ATTACHED");
				
				TestLog
				.debug(TC + " Registering the storage device status listener ");
				storageDevice = (StorageDevice)device;
				storageDevice.addStatusListener(this);
				
				TestLog.debug(TC + " Registering the system state change listener ");
				SystemManager.getInstance().registerSystemStateChangeListener(this);
			}
			break;
			
		case DeviceStatus.DEVICE_DETACHED:
			
			if (device.getType() == DeviceType.MASS_STORAGE ) {
				TestLog.debug(TC + " Device Mass Storage deviceStatusChanged DEVICE_DETACHED");
			}
			break;
		}
		
	}

	public void notifySystemStateChanged(int systemState) {

		TestLog.debug(TC + " Got system status change notification ");
		TestLog.debug(TC + " Current system status is" + systemState);
		if (systemState == SystemState.PVR_MODE) {
			testCasePassed = true;
		}
		
	}

	public void storageDeviceStatusChanged(StorageDevice storageDev,
			int devStatus) {
		boolean rebootRequired = false;

		storageDevice = storageDev;
		TestLog.debug(TC + " Got storage device status notification ");
		TestLog.debug(TC + " Storage device status is " + devStatus);

		if ((devStatus == StorageDeviceStatus.STORAGE_DEVICE_MOUNTING_FAIL)) {
			try {
				StorageDeviceFormator formator = new StorageDeviceFormator(
						storageDevice);
				formator.start(rebootRequired);
				/*
				 * Wait for Format to happen.
				 */
				myTestCase.stall(30000);
			} catch (IllegalArgumentException e) {
				TestLog
						.debug(TC + " [init()] Exception IllegalArgumentException thrown by formator()");
				e.printStackTrace();
				testCasePassed = false;
			} catch (DeviceException e) {
				TestLog
						.debug(TC + " [init()] Exception DeviceException thrown by formator()");
				e.printStackTrace();
				testCasePassed = false;
			}
		} else if ((devStatus == StorageDeviceStatus.STORAGE_DEVICE_FORMAT_SUCCESS)
				|| (devStatus == StorageDeviceStatus.STORAGE_DEVICE_ACTIVATED)) {
			/*
			 * Wait for Device to be activated as it is asynchronous.
			 */
			myTestCase.stall(30000);
		} else {
			testCasePassed = false;
		}
		
	}
}
