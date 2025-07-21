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
 *  File Name               :   EHDD_014_disconnectExternalDeviceInSafeMode.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.eHDD;

import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.Device;
import com.nds.core.pluggable.device.DeviceException;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.core.pluggable.device.StorageDevice;
import com.nds.core.pluggable.device.StorageDeviceMode;
import com.nds.core.pluggable.device.StorageDeviceStatusListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * </strong> <Strong><h1>disconnect extended hard disk from STB in safe mode</h1></Strong>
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
 * 
 * remove expansion set device from STB in safe mode
 *</ol>
 *</p>
 */





/*
 * Test Case Description:
 * [Steps]-
 * 1)disconnect extended hard disk from STB in safe mode
 */
public class EHDD_014_disconnectExternalDeviceInSafeMode extends TestCase
		implements StorageDeviceStatusListener {

	private DeviceList deviceList = null;
	private Device device = null;
	private StorageDevice storageDevice = null;
	private boolean resultStatus;
	private String className = "EHDD_014_disconnectExternalDeviceInSafeMode";

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info(className + " Init() Start");

		if (eHDDSuite.getVal()) {
			deviceList = eHDDSuite.getDeviceList();
			if ((deviceList != null) && (deviceList.size() >= 0)) {
				// getting device using get() API
				device = (Device) deviceList.get(0);

				storageDevice = (StorageDevice) device;

				if ((device.getBusInformation().getType() == BusType.USB)
						&& (device.getType() == DeviceType.MASS_STORAGE)) {

					try {
						storageDevice.addStatusListener(this);

						// remove expansion set device from STB in safe mode
						storageDevice.setMode(StorageDeviceMode.EXPANSION,
								false);
						stall(5000);
					} catch (IllegalArgumentException e) {
						TestLog.info("IllegalArgumentException  in setMode() "
								+ e.getMessage());
					} catch (DeviceException e) {
						TestLog.info("DeviceException  in setMode() "
								+ e.getExceptionID());
						TestLog
								.info(className
										+ " Init() : Operation not supported by the Device");
						resultStatus = false;
					}

				}

			}
		}
		return true;

	}

	public void execute() {
		TestLog.info(className + " execute() start");

	}

	public void storageDeviceStatusChanged(StorageDevice storageDevice,
			int storageDeviceStatus) {
		TestLog.info(className + " storageDeviceStatusChanged ::");
		TestLog.info(className + " storageDeviceStatus Value :: "
				+ storageDeviceStatus);
	}

	public void unInit() {
		TestLog.info(className + " unInit() start");
		device = null;

		if (resultStatus) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

}
