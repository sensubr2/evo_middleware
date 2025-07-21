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
 *  File Name               :   EHDD_004_validationOfExternalDisk.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.eHDD;

import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.Device;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.core.pluggable.device.DeviceValidationListener;
import com.nds.core.pluggable.device.DeviceValidationReport;
import com.nds.core.pluggable.device.StorageDeviceValidationErrorCode;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * </strong> <Strong><h1>Test Suite to  check validation of extended hard disk</h1></Strong>
 * 
 * <strong>Steps:</strong>
 * <p>
 * <ol>
 * <li><h1>Check TRUE value for the API eHDDSuite.getVal() from SUITE</h1>
 * get deviceList from API eHDDSuite.getDeviceList()
 * <li> get Device object from the device list using API deviceList.get(0) </li>
 * systemManager = SystemManager.getInstance()</li>
 * <li>  If device Bus Type is USB and device type is MASS_STORAGE
 * then registered the device for validation using
 * addDeviceValidationListener() API </li>
 * device.getBusInformation().getType() and device.getType()
 * 
 * <li>register device validator listener using API <br>
 * DeviceManager.getInstance().addDeviceValidationListener(this) wait for notification</li>
 *<Strong><li>Check call back in  notifyDeviceValidation</li></Strong>
 * if validation is failed then get validation error
 * 
  *</ol>
 *</p>
 */

/*
 * Test Case Description:
 * [Steps]-
 * 1)check extended hard disk in device list 
 * 2)validation of extended hard disk
 */
public class EHDD_004_validationOfExternalDisk extends TestCase implements
		 DeviceValidationListener {

	private DeviceList deviceList = null;
	private Device device = null;
	private StorageDeviceValidationErrorCode storageDeviceValidationErrorCode = null;
	private boolean resultStatus;
	private String className="EHDD_004_validationOfExternalDisk";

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
						 * If device Bus Type is USB and device type is MASS_STORAGE
						 * then registered the device for validation using
						 * addDeviceValidationListener() API
						 */
						DeviceManager.getInstance().addDeviceValidationListener(this);
						stall(eHDDSuite.STALL_TIME);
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
		TestLog.info(className + " execute() Start");

	}
	
	

	// get Device Validation notification
	public void notifyDeviceValidation(DeviceValidationReport report) {
		TestLog
				.info(className+ " notifyDeviceValidation() : report Status: "
						+ report.getStatus());

		if (report.getStatus() == DeviceValidationReport.VALIDATION_STARTED) {
			TestLog
					.info(className+" notifyDeviceValidation() : VALIDATION_STARTED");

		} else if (report.getStatus() == DeviceValidationReport.VALIDATION_FAILED) {
			stall(eHDDSuite.STALL_ZERO);
			TestLog
					.info(className+" notifyDeviceValidation() : VALIDATION_FAILED");
			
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
					TestLog.info(className+"notifyDeviceValidation(): errorCode"+errorCode[i]);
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
			resultStatus = true;
			stall(eHDDSuite.STALL_ZERO);
		}

	}

	public void unInit() {
		TestLog.info("EHDD_004_validationOfExternalDisk unInit() start");
		
		
		try {
			/*
			 * de-registered the device for validation using
			 * removeDeviceValidationListener() API
			 */
			DeviceManager.getInstance().removeDeviceValidationListener(this);
		} catch (NullPointerException e) {
			TestLog
					.info("NullPointerException in removeDeviceValidationListener() : "
							+ e.getMessage());
		}
		

		
		device = null;
		storageDeviceValidationErrorCode = null;
		

		if (resultStatus) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

	
}
