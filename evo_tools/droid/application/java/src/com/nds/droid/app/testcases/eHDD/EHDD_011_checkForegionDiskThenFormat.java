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
 *  File Name               :   EHDD_011_checkForegionDiskThenFormat.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.eHDD;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.Device;
import com.nds.core.pluggable.device.DeviceConnectionListener;
import com.nds.core.pluggable.device.DeviceException;
import com.nds.core.pluggable.device.DeviceFilter;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.core.pluggable.device.DeviceValidationListener;
import com.nds.core.pluggable.device.DeviceValidationReport;
import com.nds.core.pluggable.device.StorageDevice;
import com.nds.core.pluggable.device.StorageDeviceFormator;
import com.nds.core.pluggable.device.StorageDeviceMode;
import com.nds.core.pluggable.device.StorageDeviceStatus;
import com.nds.core.pluggable.device.StorageDeviceStatusListener;
import com.nds.core.pluggable.device.StorageDeviceValidationErrorCode;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.PVRException;
import com.nds.epg.system.SystemManager;


/**
 * </strong> <Strong><h1>check extended hard disk format if NOT_IN_XTVFS_FORMAT then format</h1></Strong>
 * 
 * <strong>Steps:</strong>
 * <p>
 * <ol>
 * <li>create systemManager instance <br>
 * systemManager = SystemManager.getInstance()</li>
 * 
 * <li>Enable PVRMODE using API systemManager.enablePVRMode()</li>
 * 
 * <li>create deviceManager instance <br>
 * deviceManager = DeviceManager.getInstance()</li>
 * 
 * <li>create filter instance <br>
 * filter = new DeviceFilter()</li>
 * 
 * <li>set filter to usb2.0 and mass storage using API
 * filter.setBusType(BusType.USB);
 * filter.setDeviceType(DeviceType.MASS_STORAGE)</li>
 * 
 * <li>register connection listener using API <br>
 * deviceManager.addConnectionListener(this) wait for notification</li>
 * 
 * <Strong><li>Getting deviceList in call back in deviceStatusChanged using API
 * deviceManager.getDeviceList(filter)</li></Strong>
 * 
 * <li>Getting Device from deviceList using API device = (Device)
 * deviceList.get(0)</li>
 *
 * <li>register device validator listener using API <br>
 * deviceManager.addDeviceValidationListener(this) wait for notification</li>
 * <Strong><li>Check call back in  notifyDeviceValidation</li></Strong>
 * if validation is failed then get validation error
 * get storageDeviceValidationErrorCode object using getErrorCode() API
 * <li> if error code is StorageDeviceValidationErrorCode.NOT_IN_XTVFS_FORMAT</li>
 * create StorageDeviceFormator object using new operator
 * StorageDeviceFormator storageDeviceFormator = new StorageDeviceFormator(storageDevice)<br>
 * 
 * <li> start the device format using API storageDeviceFormator.start(false)
 * 
 * <li>register storageDevice StatusListenerr using API </li><br>
 * storageDevice.addStatusListener(this)
 * <Strong><li>check call back success status using API StorageDeviceStatus.STORAGE_DEVICE_FORMAT_SUCCESS </li></Strong>
 *</ol>
 *</p>
 */

/*
 * Test Case Description:
 * [Steps]-
 * 1)check what is extended hard disk format 
 * 2)if format is NOT_IN_XTVFS_FORMAT then start format
 */
public class EHDD_011_checkForegionDiskThenFormat extends TestCase implements
		DeviceValidationListener, StorageDeviceStatusListener, DeviceConnectionListener {

	private DeviceFilter filter = null;
	private DeviceList deviceList = null;
	private Device device = null;
	private StorageDeviceValidationErrorCode storageDeviceValidationErrorCode = null;
	private StorageDevice storageDevice = null;
	private boolean resultStatus;
	private DeviceManager deviceManager = null;
	private SystemManager systemManager = null;
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("EHDD_011_checkForegionDiskThenFormat init() start");
		systemManager = SystemManager.getInstance();
		try {
			systemManager.enablePVRMode();
		} catch (PVRException e) {
			e.printStackTrace();
		}
		deviceManager = DeviceManager.getInstance();
		// creating DeviceFilter object using new operator.
		filter = new DeviceFilter();

		/*
		 * setting Bus Type as USB and Device Type as MASS_STORAGE in filter
		 * object.
		 */
		filter.setBusType(BusType.USB);
		filter.setDeviceType(DeviceType.MASS_STORAGE);

		return true;
	}

	public void execute() {
		TestLog.info("EHDD_011_checkForegionDiskThenFormat execute() start");

		deviceManager.addConnectionListener(this);
		showMessage("Please Reattach Extended Hard Disk TC5... Waiting for 20 Sec");
		stall(eHDDSuite.STALL_TIME);

	}
	public void deviceStatusChanged(Device device, int deviceStatus) {
		try {
			// getting device list using getDeviceList()API
			deviceList = DeviceManager.getInstance().getDeviceList(filter);
		} catch (ObjectNotCreatedException e) {
			TestLog.info("ObjectNotCreatedException in getDeviceList() : "
					+ e.getExceptionID());
		}

		TestLog
				.info("EHDD_011_checkForegionDiskThenFormat execute() : Device list size is "
						+ deviceList.size());

		if ((deviceList != null) && (deviceList.size() >= 0)) {

			// getting device using get() API
			device = (Device) deviceList.get(0);

			if ((device.getBusInformation().getType() == BusType.USB)
					&& (device.getType() == DeviceType.MASS_STORAGE)) {

				try {
					// register to listen device validation notification
					DeviceManager.getInstance().addDeviceValidationListener(
							this);
				} catch (NullPointerException e) {
					TestLog
							.info("NullPointerException in addDeviceValidationListener() : "
									+ e.getMessage());
				}
				DeviceManager.getInstance().addDeviceValidationListener(this);
				stall(eHDDSuite.STALL_TIME);
			}
		}		
	}

	// get device validation notification
	public void notifyDeviceValidation(DeviceValidationReport report) {
		TestLog
				.info("EHDD_011_checkForegionDiskThenFormat notifyDeviceValidation() report : "
						+ report.getErrorCode());

		// get Device object using getDevice() API
		device = report.getDevice();

		storageDevice = (StorageDevice) device;

		if (report.getStatus() == DeviceValidationReport.VALIDATION_STARTED) {
			TestLog
					.info("EHDD_011_checkForegionDiskThenFormat notifyDeviceValidation() : VALIDATION_STARTED");
			StorageDeviceFormator storageDeviceFormator = new StorageDeviceFormator(
					storageDevice);
			try {

				storageDevice
						.setMode(StorageDeviceMode.EXPANSION, true);
			} catch (IllegalArgumentException e) {
				TestLog.info("IllegalArgumentException in setMode() : "
						+ e.getMessage());
			} catch (DeviceException e) {
				TestLog.info("DeviceException in setMode() : "
						+ e.getMessage());
			}

			try {
				// To start the device format
				storageDeviceFormator.start(false);

			} catch (DeviceException e) {
				TestLog.info("DeviceException in start() : "
						+ e.getMessage());
			}

			// register to listen storage device status notification
			storageDevice.addStatusListener(this);
		} else if (report.getStatus() == DeviceValidationReport.VALIDATION_FAILED) {
			TestLog
					.info("EHDD_011_checkForegionDiskThenFormat notifyDeviceValidation() : VALIDATION_FAILED");

			resultStatus = false;
		} else if (report.getStatus() == DeviceValidationReport.VALIDATION_NOT_STARTED) {
			TestLog
					.info("EHDD_011_checkForegionDiskThenFormat notifyDeviceValidation() : VALIDATION_NOT_STARTED");

			resultStatus = false;
		} else if (report.getStatus() == DeviceValidationReport.VALIDATION_PASSED) {
			TestLog
					.info("EHDD_011_checkForegionDiskThenFormat notifyDeviceValidation() : VALIDATION_PASSED");

			// storageDeviceValidationErrorCode obj using getErrorCode() API
			storageDeviceValidationErrorCode = (StorageDeviceValidationErrorCode) report
					.getErrorCode();

			// get device validation errors using getErrorCode() API
			int[] errorCode = storageDeviceValidationErrorCode.getErrorCode();

			for (int i = 0; i < errorCode.length; i++) {

				switch (errorCode[i]) {

				case StorageDeviceValidationErrorCode.NOT_IN_XTVFS_FORMAT:
					TestLog
							.info("EHDD_011_checkForegionDiskThenFormat errorCode : NOT_IN_XTVFS_FORMAT");

					// create StorageDeviceFormator object using new operator
					StorageDeviceFormator storageDeviceFormator = new StorageDeviceFormator(
							storageDevice);

					try {

						storageDevice
								.setMode(StorageDeviceMode.EXPANSION, true);
					} catch (IllegalArgumentException e) {
						TestLog.info("IllegalArgumentException in setMode() : "
								+ e.getMessage());
					} catch (DeviceException e) {
						TestLog.info("DeviceException in setMode() : "
								+ e.getMessage());
					}

					try {
						// To start the device format
						storageDeviceFormator.start(false);

					} catch (DeviceException e) {
						TestLog.info("DeviceException in start() : "
								+ e.getMessage());
					}
					break;
				case StorageDeviceValidationErrorCode.XTV_BIT_IS_NOT_SET:
					TestLog
							.info("EHDD_011_checkForegionDiskThenFormat errorCode : XTV_BIT_IS_NOT_SET");
					resultStatus = false;
					break;
				case StorageDeviceValidationErrorCode.DISK_EXPANSION_ENTITLEMENT_BIT_NOT_SET:
					TestLog
							.info("EHDD_011_checkForegionDiskThenFormat errorCode : DISK_EXPANSION_ENTITLEMENT_BIT_NOT_SET");
					resultStatus = false;
					break;
				case StorageDeviceValidationErrorCode.INVALID_SIZE:
					TestLog
							.info("EHDD_011_checkForegionDiskThenFormat errorCode : INVALID_SIZE");
					resultStatus = false;
					break;
				case StorageDeviceValidationErrorCode.INVALID_BUS_SPEED:
					TestLog
							.info("EHDD_011_checkForegionDiskThenFormat errorCode : INVALID_BUS_SPEED");
					resultStatus = false;
					break;
				
				}
			}
		}

	}

	// get storage device status change notification
	public void storageDeviceStatusChanged(StorageDevice storageDevice,
			int storageDeviceStatus) {
		TestLog
				.info("EHDD_011_checkForegionDiskThenFormat storageDeviceStatusChanged() : storageDeviceStatus : "
						+ storageDeviceStatus);
			if(storageDeviceStatus == StorageDeviceStatus.STORAGE_DEVICE_FORMAT_SUCCESS)
			{
				resultStatus = true;
			}

	}

	public void unInit() {
		TestLog.info("EHDD_011_checkForegionDiskThenFormat unInit() start");

		try {
			// de-register for connection using removeConnectionListener()API
			deviceManager.removeConnectionListener(this);
		} catch (IllegalArgumentException e) {
			TestLog
					.info("IllegalArgumentException in removeConnectionListener() "
							+ e.getMessage());
		}
		
		try {
			// de-register the listener for device validation notification
			DeviceManager.getInstance().removeDeviceValidationListener(this);
		} catch (NullPointerException e) {
			TestLog
					.info("NullPointerException in addDeviceValidationListener() : "
							+ e.getMessage());
		}

		filter = null;
		deviceList = null;
		device = null;
		storageDeviceValidationErrorCode = null;
		systemManager = null;

		if (resultStatus) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

	

}
