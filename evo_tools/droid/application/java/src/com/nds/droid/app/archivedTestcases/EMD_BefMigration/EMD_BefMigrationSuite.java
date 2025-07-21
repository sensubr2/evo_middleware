/**
 * **************************************************************************
 * <p/>
 * Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 * <p/>
 * P R O P R I E T A R Y        C O N F I D E N T I A L
 * <p/>
 * The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 * whose prior written permission its contents must not be published,adapted
 * or reproduced in any form or disclosed or issued to any third party.
 * ****************************************************************************
 * <p/>
 * Project Name   		:	 MetadataServices
 * Task/Module Name 	:	 PDL
 * File Name			:	 Bef_MigrationSuite.java
 * Author				:	 Ajayk
 * Date					:	 Aug 27, 2015
 * ***************************************************************************
 */
package com.nds.droid.app.testcases.EMD_BefMigration;

import java.io.IOException;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.epg.system.AutoStandbyControlImpl;
import com.nds.core.epg.system.pmm.PassiveStandbyControlImpl;
import com.nds.core.ip.IPDiagnostics;
import com.nds.core.ip.IPException;
import com.nds.core.ip.IPManager;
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
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.system.AutoStandbyControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemState;
import com.nds.epg.system.SystemStateChangeListener;
import com.nds.epg.system.pmm.PassiveStandbyControl;

/**
 * Steps:-
 * Disable Active and passive stand by mode.
 * Read parameter from file
 * Check PVR mode setup
 * Check IP connection
 * 
 */

public class EMD_BefMigrationSuite extends Suite implements
		SystemStateChangeListener, StorageDeviceValidationListener,
		StorageDeviceStatusListener, TimerListener {

	private String SN = "Bef_MigrationSuite, ";

	private AutoStandbyControl autoStandby;
	private PassiveStandbyControl passiveStandby;

	private boolean pvrModeReady;
	private int ipStatus;

	public static String pdl_FilePath;
	public static String regionID;
	public static int catalogueID;
	public static int classificationID;
	public static String currency;
	public static long caSystemID;
	public static boolean pdlliteSetupReady = false;
	public static String searchString = "dummy";
	public static String assetName = "dummy";
	public static int serviceNumWith5minEvtDuration = 0;

	public void init(TestCaseParam param) {
		TestLog.info(SN + "init, start");

		/*
		 * disable both auto and passive standby, as box is going to passive
		 * standby mode in CI setup if no operation done for long time(2 to 3
		 * hrs). This is pre-requisite before running any suite.
		 */
		disableAutoAndPassiveStandby();

		/* read project specific cfg params from droid.cfg file */
		readDroidCfgParam();

		/* check PVR_MODE setup */
		//setupExternalPvr();

		/* check IP status */
/*		ipStatus = getIPConnectionStatus();
		TestLog.info(SN + "init, ipStatus: " + ipStatus);

		if (ipStatus == IPDiagnostics.IP_STATUS_SUCCESS) {
			TestLog.info(SN + "init, IP_STATUS_SUCCESS");
		} else {
			TimerManager timerManager = new TimerManager();
			try {
				timerManager.registerTimerListener(this);
				TestLog.info(SN
						+ "init, before setWaitTime getUTCCurrentTime = "
						+ EPGTime.getUTCCurrentTime());

				timerManager.setWaitTime(Constants.WAIT_TIME_30_SEC);
				TestLog.info(SN
						+ "init, after  setWaitTime getUTCCurrentTime = "
						+ EPGTime.getUTCCurrentTime());

			} catch (InvalidParameterException e) {
				TestLog.info(SN
						+ "init, InvalidParameterException for registerTimerListener");
				e.printStackTrace();
			}
		}
*/
		// wait time 30 sec for setting standby modes to NVRAM and service list
		// population
		stall(Constants.WAIT_TIME_30_SEC + 30000);

		TestLog.info(SN + "init, end");
	}

	public void unInit() {
		TestLog.info(SN + "unInit, start");

		autoStandby = null;
		passiveStandby = null;

		TestLog.info(SN + "unInit, end");
	}

	private void disableAutoAndPassiveStandby() {
		TestLog.info(SN + "disableAutoAndPassiveStandby, start");

		autoStandby = new AutoStandbyControlImpl();
		passiveStandby = new PassiveStandbyControlImpl();

		TestLog.info(SN
				+ "disableAutoAndPassiveStandby, before auto standby mode = "
				+ autoStandby.getAutoStandbyMode());
		TestLog.info(SN
				+ "disableAutoAndPassiveStandby, before passive standby, isPassiveStandbyEnabled = "
				+ passiveStandby.isPassiveStandbyEnabled());

		// Disabling Auto and passive standby feature, as droid image going to
		// passive standby
		TestLog.info(SN
				+ "disableAutoAndPassiveStandby, Disabling auto standby");
		autoStandby.setAutoStandbyMode(AutoStandbyControl.MODE_DISABLE);

		TestLog.info(SN
				+ "disableAutoAndPassiveStandby, Disabling passive standby");
		passiveStandby.disablePassiveStandby();

		TestLog.info(SN + "disableAutoAndPassiveStandby, auto standby mode = "
				+ autoStandby.getAutoStandbyMode());
		TestLog.info(SN
				+ "disableAutoAndPassiveStandby, passive standby, isPassiveStandbyEnabled = "
				+ passiveStandby.isPassiveStandbyEnabled());

		TestLog.info(SN + "disableAutoAndPassiveStandby, end");
	}


	private void readDroidCfgParam() {
		DroidConfig droidCfg = new DroidConfig();

		TestLog.info(SN + "readDroidCfgParam, start");

		try {
			droidCfg.openDroidCfgFile();

			regionID = droidCfg.getString("COMMON", "REGION_ID");
			catalogueID = droidCfg.getInteger("COMMON", "CATALOGUE_ID");
			classificationID = droidCfg.getInteger("COMMON",
					"CLASSIFICATION_ID");
			currency = droidCfg.getString("COMMON", "CURRENCY");
			caSystemID = (long) droidCfg.getInteger("COMMON", "CA_SYSTEM_ID");
			searchString = droidCfg.getString("COMMON", "SEARCH_STRING");
			assetName = droidCfg.getString("COMMON", "ASSET_NAME");
			pdl_FilePath = droidCfg.getString("COMMON", "PDL_MD_FILEPATH");
			serviceNumWith5minEvtDuration = droidCfg.getInteger("COMMON", "5MIN_EVT_DURATION_SERVICE_NUM");	

			TestLog.info(SN + "readDroidCfgParam, regionID = " + regionID);
			TestLog.info(SN + "readDroidCfgParam, catalogueID = " + catalogueID);
			TestLog.info(SN + "readDroidCfgParam, classificationID = "
					+ classificationID);
			TestLog.info(SN + "readDroidCfgParam, currency = " + currency);
			TestLog.info(SN + "readDroidCfgParam, caSystemID = " + caSystemID);
			TestLog.info(SN + "readDroidCfgParam, searchString = "
					+ searchString);
			TestLog.info(SN + "readDroidCfgParam, assetName = " + assetName);
			TestLog.info(SN + "readDroidCfgParam, filePath = " + pdl_FilePath);
			TestLog.info(SN + "readDroidCfgParam, serviceNumWith5minEvtDuration = " + serviceNumWith5minEvtDuration);

			droidCfg.closeFile();
		} catch (IOException e) {
			TestLog.info(SN
					+ "readDroidCfgParam, IOException while openDroidCfgFile or closeFile call "
					+ e.getMessage());
			e.printStackTrace();
		} catch (InvalidParameterException e1) {
			TestLog.info(SN
					+ "readDroidCfgParam, InvalidParameterException while openDroidCfgFile or closeFile call "
					+ e1.getMessage());
			e1.printStackTrace();
		}

		TestLog.info(SN + "readDroidCfgParam, end");
	}

	private void setupExternalPvr() {
		DeviceFilter filter = null;
		DeviceList deviceList = null;
		Device device;
		StorageDevice storageDevice;

		TestLog.info(SN + "setupExternalPvr, start");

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

			TestLog.info(SN + "setupExternalPvr, deviceList.size = "
					+ deviceList.size());

			TestLog.info(SN + "setupExternalPvr, getSystemState = "
					+ SystemManager.getInstance().getSystemState());

		} catch (IllegalArgumentException e) {
			TestLog.info(SN
					+ "setupExternalPvr, IllegalArgumentException in registerSystemStateChangeListener() "
					+ e.getMessage());
		} catch (ObjectNotCreatedException e) {
			TestLog.info(SN
					+ "setupExternalPvr, ObjectNotCreatedException in getDeviceList() "
					+ e.getMessage());
		}

		if (deviceList.size() != 0) {
			device = (Device) deviceList.get(0);

			TestLog.info(SN + "setupExternalPvr, Device Name = "
					+ device.getName() + ", Device Type = " + device.getType());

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
							+ "setupExternalPvr, IllegalArgumentException in addValidationListener()"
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
							+ "setupExternalPvr, StreamState Suite : Initaiting Device Validation");

					deviceValidator.initiateValidation();

				} catch (DeviceException e) {
					TestLog.info(SN
							+ "setupExternalPvr, DeviceException in initiateValidation()"
							+ e.getExceptionID());
				}
			}
		} else {
			TestLog.info(SN + "setupExternalPvr, deviceList.size() is zero");
		}

		TestLog.info(SN + "setupExternalPvr, end");
	}

	public void notifySystemStateChanged(int state) {
		TestLog.info(SN + "notifySystemStateChange, start");

		if (state == SystemState.PVR_MODE) {
			TestLog.info(SN + "notifySystemStateChanged, state is PVR_MODE");
			pvrModeReady = true;

			if ((ipStatus == IPDiagnostics.IP_STATUS_SUCCESS)
					&& (pvrModeReady == true)) {
				TestLog.info(SN
						+ "notifySystemStateChanged, Got IP and PVR_MODE ready");
				pdlliteSetupReady = true;
				TestLog.info(SN
						+ "notifySystemStateChanged, PDLLite Setup Ready, pdlliteSetupReady = "
						+ pdlliteSetupReady);
			}

		} else {
			TestLog.info(SN + "notifySystemStateChanged, state is not PVR_MODE");
			stall(Constants.WAIT_TIME_60_SEC);
		}

		TestLog.info(SN + "notifySystemStateChange, end");
	}

	public void notifyValidationReport(StorageDevice storageDevice,
			StorageDeviceValidationReport storageDeviceValidationReport) {
		TestLog.info(SN + "notifyValidationReport, start");

		try {
			/*
			 * setting device mode as XTV in storageDevice object using
			 * setMode() API
			 */
			storageDevice.setMode(DeviceMode.XTV, true);

		} catch (IllegalArgumentException e) {
			TestLog.info(SN
					+ "notifyValidationReport, IllegalArgumentException in setMode() "
					+ e.getMessage());
		} catch (DeviceException e) {
			TestLog.info(SN
					+ "notifyValidationReport, DeviceException in setMode() "
					+ e.getExceptionID());
		}

		TestLog.info(SN + "notifyValidationReport, end");
	}

	public void storageDeviceStatusChanged(StorageDevice storageDevice,
			int storageDeviceStatus) {

		TestLog.info(SN
				+ "storageDeviceStatusChanged, start, storageDeviceStatus = "
				+ storageDeviceStatus);

		switch (storageDeviceStatus) {
		case StorageDeviceStatus.STORAGE_DEVICE_ACTIVATED:
			TestLog.info(SN
					+ "storageDeviceStatusChanged, STORAGE_DEVICE_ACTIVATED");
			break;

		case StorageDeviceStatus.STORAGE_DEVICE_MOUNTING_SUCCESS:
			TestLog.info(SN
					+ "storageDeviceStatusChanged, STORAGE_DEVICE_MOUNTING_SUCCESS");
			break;

		case StorageDeviceStatus.STORAGE_DEVICE_FORMAT_SUCCESS:
			TestLog.info(SN
					+ "storageDeviceStatusChanged, STORAGE_DEVICE_FORMAT_SUCCESS");
			break;

		default:
			TestLog.info(SN + "storageDeviceStatusChanged, default case");
			break;
		}

		TestLog.info(SN + "storageDeviceStatusChanged, end");
	}

	private int getIPConnectionStatus() {
		int ipConnStatus = -1;

		TestLog.info(SN + "getIPConnectionStatus, start");

		IPManager ipManager = IPManager.getInstance();
		IPDiagnostics ipDiagnostic;
		try {
			ipDiagnostic = ipManager.getIPDiagnostics();
			ipConnStatus = ipDiagnostic.getIPConnectionStatus();
		} catch (IPException e) {
			TestLog.info(SN
					+ "getIPConnectionStatus, getIPDiagnostics/getIPConnectionStatus IPException e.getMessage = "
					+ e.getMessage() + "!!!!");
			e.printStackTrace();
		}

		TestLog.info(SN + "getIPConnectionStatus, ipConnStatus = "
				+ ipConnStatus);
		TestLog.info(SN + "getIPConnectionStatus, end");

		return ipConnStatus;
	}

	public void waitTimeComplete() {
		TestLog.info(SN + "waitTimeComplete, start getUTCCurrentTime = "
				+ EPGTime.getUTCCurrentTime());

		ipStatus = getIPConnectionStatus();
		TestLog.info(SN + "waitTimeComplete, ipStatus = " + ipStatus
				+ ", pvrModeReady = " + pvrModeReady);

		if ((ipStatus == IPDiagnostics.IP_STATUS_SUCCESS)
				&& (pvrModeReady == true)) {
			TestLog.info(SN + "waitTimeComplete, Got IP and PVR_MODE ready");
			pdlliteSetupReady = true;
			TestLog.info(SN
					+ "waitTimeComplete, PDLLite Setup Ready, pdlliteSetupReady = "
					+ pdlliteSetupReady);
		} else {
			TestLog.info(SN
					+ "waitTimeComplete, either IP not yet acquired OR PVR_MODE not yet ready, wait for some more time");
			stall(Constants.WAIT_TIME_10_SEC);
		}

		TestLog.info(SN + "waitTimeComplete, end");
	}

}
