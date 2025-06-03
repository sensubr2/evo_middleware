/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   MHC Droid
 *  Task/Module Name        :   com.nds.droid.app.testcases.eHDD
 *  File Name               :   EHDD_008_setModeExpansionToEHDD.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.eHDD;

import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.Device;
import com.nds.core.pluggable.device.DeviceException;
import com.nds.core.pluggable.device.DeviceFilter;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.core.pluggable.device.DeviceValidationListener;
import com.nds.core.pluggable.device.DeviceValidationReport;
import com.nds.core.pluggable.device.StorageDevice;
import com.nds.core.pluggable.device.StorageDeviceMode;
import com.nds.core.pluggable.device.StorageDeviceValidationErrorCode;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.SystemManager;


/**
 * </strong> <Strong><h1>set expansion bit in external hard disk after successfully and validation of extended hard disk</h1></Strong>
 * 
 * <strong>Steps:</strong>
 * <p>
 * <ol>
 * <li><h1>Check TRUE value for the API eHDDSuite.getVal() from SUITE</h1>
 * get deviceList from API eHDDSuite.getDeviceList()
 * <li> get Device object from the device list using API deviceList.get(0) </li>
 * systemManager = SystemManager.getInstance()</li>
 * <li> Check BUS Information and BUS type are USB and MASS_STORAGE using API </li>
 * device.getBusInformation().getType() and device.getType()
 * <li>create storageDevice instance </li>
 * get size of Extended Hard Disk using getCapacity() API
 * <li>minimum size of HDD must be greater than 300gb</li>
 * <li>register device validator listener using API <br>
 * DeviceManager.getInstance().addDeviceValidationListener(this) wait for notification</li>
 * <Strong><li>Check call back in  notifyDeviceValidation</li></Strong>
 * if validation is failed then get validation error
 * get storageDeviceValidationErrorCode object using getErrorCode() API
 * <li>device is type cast into StorageDevice </li><br>
 * set Expansion to device to start data transfer using setMode() API
 *</ol>
 *</p>
 */


/*
 * Test Case Description:
 * [Steps]-
 * 1)set expansion bit in external hard disk after successfully 
 * validation of extended hard disk
 */
public class EHDD_008_setModeExpansionToEHDD extends TestCase implements
		DeviceValidationListener {

	private DeviceList deviceList = null;
	private Device device = null;
	private StorageDevice storageDevice = null;
	private StorageDeviceValidationErrorCode storageDeviceValidationErrorCode = null;
	private boolean resultStatus;
	private String className = "EHDD_008_setModeExpansionToEHDD";

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(className + " Init() Start");

		if (eHDDSuite.getVal()) {
			deviceList = eHDDSuite.getDeviceList();
			if ((deviceList != null) && (deviceList.size() >= 0)) {
				// getting device using get() API
				device = (Device) deviceList.get(0);

				if ((device.getBusInformation().getType() == BusType.USB)
						&& (device.getType() == DeviceType.MASS_STORAGE)) {

					try {
						/*
						 * If device Bus Type is USB and device type is
						 * MASS_STORAGE then registered the device for
						 * validation using addDeviceValidationListener() API
						 */
						DeviceManager.getInstance()
								.addDeviceValidationListener(this);
						stall(30*1000);
					} catch (NullPointerException e) {
						TestLog
								.info("NullPointerException in addDeviceValidationListener() : "
										+ e.getMessage());
					}

				}
			}
		}
		return true;
	}

	public void execute() {
	}

	

	// get device validation notification
	public void notifyDeviceValidation(DeviceValidationReport report) {
		TestLog
				.info("EHDD_004_validationOfExternalDisk notifyDeviceValidation() : report : "
						+ report);

		if (report.getStatus() == DeviceValidationReport.VALIDATION_STARTED) {
			TestLog
					.info("EHDD_004_validationOfExternalDisk notifyDeviceValidation() : VALIDATION_STARTED");

		} else if (report.getStatus() == DeviceValidationReport.VALIDATION_FAILED) {
			TestLog
					.info("EHDD_004_validationOfExternalDisk notifyDeviceValidation() : VALIDATION_FAILED");

			// if validation is failed then get validation error

			device = report.getDevice();

			/*
			 * get storageDeviceValidationErrorCode object using getErrorCode()
			 * API
			 */
			storageDeviceValidationErrorCode = (StorageDeviceValidationErrorCode) report
					.getErrorCode();

			if ((device.getBusInformation().getType() == BusType.USB)
					&& (device.getType() == DeviceType.MASS_STORAGE)) {

				int[] errorCode = storageDeviceValidationErrorCode
						.getErrorCode();

				for (int i = 0; i < errorCode.length; i++) {

					switch (errorCode[i]) {

					case StorageDeviceValidationErrorCode.NOT_IN_XTVFS_FORMAT:
						TestLog
								.info("EHDD_004_validationOfExternalDisk errorCode : NOT_IN_XTVFS_FORMAT");
						break;
					case StorageDeviceValidationErrorCode.XTV_BIT_IS_NOT_SET:
						TestLog
								.info("EHDD_004_validationOfExternalDisk errorCode : XTV_BIT_IS_NOT_SET");
						resultStatus = false;
						break;
					case StorageDeviceValidationErrorCode.DISK_EXPANSION_ENTITLEMENT_BIT_NOT_SET:
						TestLog
								.info("EHDD_004_validationOfExternalDisk errorCode : DISK_EXPANSION_ENTITLEMENT_BIT_NOT_SET");
						resultStatus = false;
						break;
					case StorageDeviceValidationErrorCode.INVALID_SIZE:
						TestLog
								.info("EHDD_004_validationOfExternalDisk errorCode : INVALID_SIZE");
						resultStatus = false;
						break;
					case StorageDeviceValidationErrorCode.INVALID_BUS_SPEED:
						TestLog
								.info("EHDD_004_validationOfExternalDisk errorCode : INVALID_BUS_SPEED");
						resultStatus = false;
						break;
					}
				}

			}

		} else if (report.getStatus() == DeviceValidationReport.VALIDATION_NOT_STARTED) {
			TestLog
					.info("EHDD_004_validationOfExternalDisk notifyDeviceValidation() : VALIDATION_NOT_STARTED");
			resultStatus = false;
		} else if (report.getStatus() == DeviceValidationReport.VALIDATION_PASSED) {
			TestLog
					.info("EHDD_004_validationOfExternalDisk notifyDeviceValidation() : VALIDATION_PASSED");
			device = report.getDevice();
			
			// device is type cast into StorageDevice
			storageDevice = (StorageDevice) device;
			
			try {
				/*
				 * set Expansion to device to start data transfer using
				 * setMode() API
				 */
				storageDevice.setMode(StorageDeviceMode.EXPANSION, true);
				stall(eHDDSuite.STALL_TIME_MIN);
				resultStatus = true;
			} catch (IllegalArgumentException e) {
				TestLog.info("IllegalArgumentException in setMode() : "
						+ e.getMessage());
				resultStatus = false;
			} catch (DeviceException e) {
				TestLog
						.info("DeviceException in setMode() : "
								+ e.getMessage());
				TestLog
				.info("DeviceException in setMode() : "
						+ e.getExceptionID());
				resultStatus = false;
			}
			
		}

	}



	public void unInit() {
		TestLog.info("EHDD_008_setModeExpansionToEHDD unInit() start");

		try {
			// De-Register the listener for device validation notification
			DeviceManager.getInstance().removeDeviceValidationListener(this);
		} catch (NullPointerException e) {
			TestLog
					.info("NullPointerException in addDeviceValidationListener() : "
							+ e.getMessage());
		}
		
		deviceList = null;
		device = null;
		storageDeviceValidationErrorCode = null;

		if (resultStatus) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

}
