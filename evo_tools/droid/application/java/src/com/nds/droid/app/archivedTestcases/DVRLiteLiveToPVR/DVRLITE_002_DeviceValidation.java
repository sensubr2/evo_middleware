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
 *  File Name           :  DVRLITE_002_DeviceValidation.java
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
import com.nds.core.pluggable.device.DeviceValidationListener;
import com.nds.core.pluggable.device.DeviceValidationReport;
import com.nds.core.pluggable.device.StorageDevice;
import com.nds.core.pluggable.device.StorageDeviceValidationErrorCode;
import com.nds.core.pluggable.device.StorageDeviceValidationErrorCodeImpl;
import com.nds.core.pluggable.device.StorageDeviceValidator;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.geniesupport.GenieSupport;

/*TC Description - User initiates the storage device validation */
public class DVRLITE_002_DeviceValidation extends TestCase implements
		DeviceConnectionListener, DeviceValidationListener{

	private String TC = "DVRLITE_002_DeviceValidation, ";
	
	private StorageDevice storageDevice = null;

	private DeviceFilter filter = new DeviceFilter();

	private GenieSupport deviceController = GenieSupport.getInstance();

	private boolean testCasePassed = false;

	private int deviceId = 0;

	public boolean init(String Id, TestCaseParam param) {
		boolean status = true;

		filter.setBusType(BusType.USB);
		filter.setDeviceType(DeviceType.MASS_STORAGE);
		DeviceList deviceList = null;
		try {
			deviceList = DeviceManager.getInstance().getDeviceList(filter);
		} catch (ObjectNotCreatedException e) {
			TestLog
					.debug(TC + " [init()] Exception ObjectNotCreatedException thrown by addConnectionListener()");
			e.printStackTrace();
			status = false;
		}
		TestLog.debug("TC + Device List size is" + deviceList.size());

		if (deviceList.size() != 0) {
			storageDevice = (StorageDevice) deviceList.get(DVRLITESuite.INDEX);

			DeviceManager.getInstance().addConnectionListener(this);

			deviceId = storageDevice.getHandle();
			deviceController.setUsbStatus(deviceId, false);

			deviceController.setUsbStatus(deviceId, true);

		} else {
			TestLog.debug(TC + " MASS_STORAGE device is not connected ");
			status = false;
		}
		return status;
	}

	public void execute() {
		try {
			StorageDeviceValidator validator = new StorageDeviceValidator(
					storageDevice);
			validator.initiateValidation();
			/*
			 * Wait for Device Validation to happen.
			 */
			stall(10000);
		} catch (IllegalArgumentException e) {
			TestLog
					.debug(TC + " [unInit()] Exception IllegalArgumentException thrown by StorageDeviceValidator()");
			e.printStackTrace();
			testCasePassed = false;
		} catch (DeviceException e) {
			TestLog
					.debug(TC + " [unInit()] Exception DeviceException thrown by initiateValidation()");
			e.printStackTrace();
			testCasePassed = false;
		}
	}

	public void unInit() {

		try {
			TestLog.debug(" Deregistering the device connection listener ");
			DeviceManager.getInstance().removeConnectionListener(this);

			TestLog
					.debug(TC + " Deregistering the device validation listener ");
			DeviceManager.getInstance().removeDeviceValidationListener(this);
		} catch (IllegalArgumentException e) {
			TestLog
					.debug(TC + " [unInit()] Exception IllegalArgumentException thrown by removeValidationListener()");
			e.printStackTrace();
			testCasePassed = false;
		}
		if (testCasePassed == true) {
			TestLog.debug(TC + " DVRLITE_002_DeviceValidation : PASSED ");
			setResult(PASS);
		} else {
			TestLog.debug(TC + " DVRLITE_002_DeviceValidation : FAILED ");
			setResult(FAIL);
		}
	}

	public void deviceStatusChanged(Device device, int deviceStatus) {
		TestLog.debug(" deviceStatusChanged notification recieved ");

		switch (deviceStatus) {
		case DeviceStatus.DEVICE_ATTACHED:

			if (device.getType() == DeviceType.MASS_STORAGE) {
				TestLog
						.debug(TC + " Device Mass Storage deviceStatusChanged DEVICE_ATTACHED");

				TestLog
						.debug(TC + " Registering the device validation listener ");
				DeviceManager.getInstance().addDeviceValidationListener(this);

			}
			break;

		case DeviceStatus.DEVICE_DETACHED:

			if (device.getType() == DeviceType.MASS_STORAGE) {
				TestLog
						.debug(TC + " Device Mass Storage deviceStatusChanged DEVICE_DETACHED");
			}
			break;
		}
	}

	public void notifyDeviceValidation(DeviceValidationReport report) {
		TestLog.debug(TC + " Got storage device validation notification ");
		int[] code = null;
		StorageDeviceValidationErrorCodeImpl errCode = (StorageDeviceValidationErrorCodeImpl)report.getErrorCode();
		
		code = errCode.getErrorCode();
		if ((report.getStatus() == DeviceValidationReport.VALIDATION_PASSED) || (code[0] == StorageDeviceValidationErrorCode.NOT_IN_XTVFS_FORMAT)){
			TestLog.debug(TC + " Storage device validation status is "
					+ report.getStatus());
			testCasePassed = true;
		}
		else{
			TestLog.debug(TC + " Storage device validation status is "
					+ report.getStatus()
					+ "which is wrong");
			testCasePassed = false;
		}
		
	}
}
