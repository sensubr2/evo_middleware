/* ***************************************************************************
 *  Copyright (c) 2014  : CISCO Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  ChannelLogo/Droid
 *  Task/Module Name    :  ChannelLogo
 *  File Name           :  ChannelLogoSuite.java
 *  Author              :  Ajayk
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ChannelLogo;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.Device;
import com.nds.core.pluggable.device.DeviceException;
import com.nds.core.pluggable.device.DeviceFilter;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.core.pluggable.device.DeviceMode;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.core.pluggable.device.StorageDevice;
import com.nds.core.pluggable.device.StorageDeviceStatus;
import com.nds.core.pluggable.device.StorageDeviceStatusListener;
import com.nds.core.pluggable.device.StorageDeviceValidationListener;
import com.nds.core.pluggable.device.StorageDeviceValidationReport;
import com.nds.core.pluggable.device.StorageDeviceValidator;
import com.nds.droid.app.helper.Constants;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemState;
import com.nds.epg.system.SystemStateChangeListener;

public class ChannelLogoSuite extends Suite implements
		SystemStateChangeListener, StorageDeviceValidationListener,
		StorageDeviceStatusListener {

	private static final String SN = "ChannelLogoSuite ";
	public void init(TestCaseParam param) {

		TestLog.info(SN + " [init] Start");
		setupExternalPvr();
		TestLog.info(SN + " [init] Exit");
		stall(Constants.WAIT_TIME_120_SEC);

	}

	private void setupExternalPvr() {

		DeviceFilter filter = null;
		DeviceList deviceList = null;
		Device device;
		StorageDevice storageDevice;

		TestLog.info(SN + "setupExternalPvr start");

		filter = new DeviceFilter();
		filter.setBusType(BusType.USB);
		filter.setDeviceType(DeviceType.MASS_STORAGE);

		try {
			/*
			 * registering for System State Change using
			 * registerSystemStateChangeListener() API
			 */
			SystemManager.getInstance().registerSystemStateChangeListener(this);
			deviceList = DeviceManager.getInstance().getDeviceList(filter);
			TestLog.info(SN + "deviceList.size: " + deviceList.size());
			TestLog.info(SN + "getSystemState: "
					+ SystemManager.getInstance().getSystemState());

		} catch (IllegalArgumentException e) {
			TestLog.info(SN
					+ "IllegalArgumentException in registerSystemStateChangeListener() "
					+ e.getMessage());
		} catch (ObjectNotCreatedException e) {
			TestLog.info(SN + "ObjectNotCreatedException in getDeviceList() "
					+ e.getMessage());
		}

		if (deviceList.size() != 0) {
			device = (Device) deviceList.get(0);

			TestLog.info(SN + "Device Name: " + device.getName()
					+ ", Device Type:" + device.getType());

			if ((device.getBusInformation().getType() == BusType.USB)
					&& (device.getType() == DeviceType.MASS_STORAGE)) {

				storageDevice = (StorageDevice) device;

				/*
				 * Register to listen storage device validation notification
				 * using addValidationListener()API and addStatusListener API
				 */
				try {
					storageDevice.addValidationListener(this);
					storageDevice.addStatusListener(this);
				} catch (IllegalArgumentException e) {
					TestLog.info(SN
							+ "IllegalArgumentException in addValidationListener()"
							+ e.getMessage());
				}

				StorageDeviceValidator deviceValidator = new StorageDeviceValidator(
						storageDevice);

				/*
				 * initiate the device validation process using
				 * initiateValidation() API
				 */
				try {
					TestLog.info(SN
							+ "StreamState Suite : Initaiting Device Validation");
					deviceValidator.initiateValidation();

				} catch (DeviceException e) {
					TestLog.info(SN + "DeviceException in initiateValidation()"
							+ e.getExceptionID());
				}
			}
		} else {
			TestLog.info(SN + "deviceList.size() is zero");
		}

		TestLog.info(SN + "setupExternalPvr end");

	}

	public void unInit() {

		TestLog.info(SN + " [unInit] Done");
	}

	
	public void notifyValidationReport(StorageDevice storageDevice,
			StorageDeviceValidationReport storageDeviceValidationReport) {
		TestLog.info(SN + "notifyValidationReport start");
		
		try {
			/*
			 * setting device mode as XTV in storageDevice object using
			 * setMode() API
			 */
			TestLog.info(SN + "notifyValidationReport setMode called to set device mode as PVR");
			storageDevice.setMode(DeviceMode.XTV, true);
			
		} catch (IllegalArgumentException e) {
			TestLog.info(SN + "IllegalArgumentException in setMode() "
					+ e.getMessage());
		} catch (DeviceException e) {
			TestLog.info(SN + "DeviceException in setMode() " + e.getExceptionID());
		}
		
		TestLog.info(SN + "notifyValidationReport end");
	}

	
	public void notifySystemStateChanged(int state) {
		TestLog.info(SN + "notifySystemStateChange start");
		
		if (state == SystemState.PVR_MODE) {
			TestLog.info(SN + "notifySystemStateChanged state is PVR_MODE and PVR_MODE ready");				
		} else {
			TestLog.info(SN + "notifySystemStateChanged state is not PVR_MODE");
			//stall(PDLLiteConstantFields.WAIT_TIME_60_SEC);
		}
		
		TestLog.info(SN + "notifySystemStateChange end");		
	}

	
	public void storageDeviceStatusChanged(StorageDevice storageDevice,
			int storageDeviceStatus) {

		TestLog.info(SN + "storageDeviceStatusChanged start");
		TestLog.info(SN + "storageDeviceStatusChanged : storageDeviceStatus: "
				+ storageDeviceStatus);

		switch (storageDeviceStatus) {

		case StorageDeviceStatus.STORAGE_DEVICE_ACTIVATED:
			TestLog.info(SN + "STORAGE_DEVICE_ACTIVATED");
			break;

		case StorageDeviceStatus.STORAGE_DEVICE_MOUNTING_SUCCESS:
			TestLog.info(SN + "STORAGE_DEVICE_MOUNTING_SUCCESS");
			break;

		case StorageDeviceStatus.STORAGE_DEVICE_FORMAT_SUCCESS:
			TestLog.info(SN + "STORAGE_DEVICE_FORMAT_SUCCESS");
			break;

		default:
			TestLog.info(SN + "storageDeviceStatusChanged default case");
			break;
		}

		TestLog.info(SN + "storageDeviceStatusChanged end");
	}
}
