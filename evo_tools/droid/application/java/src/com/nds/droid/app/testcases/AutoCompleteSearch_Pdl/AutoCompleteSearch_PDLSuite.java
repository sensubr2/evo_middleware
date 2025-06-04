package com.nds.droid.app.testcases.AutoCompleteSearch_PDL;

import java.io.IOException;

import com.nds.core.ObjectNotCreatedException;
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
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.DroidConfig;

import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemState;
import com.nds.epg.system.SystemStateChangeListener;

public class AutoCompleteSearch_PDLSuite extends Suite implements TimerListener, SystemStateChangeListener, StorageDeviceStatusListener, StorageDeviceValidationListener {

	private String SN = "AutoCompleteSearchSuite_PDL, ";

	static final int WAIT_TIME_0_SEC = 0;
	static final int WAIT_TIME_3_SEC = 3000;
	static final int WAIT_TIME_6_SEC = 6000;
	static final int WAIT_TIME_10_SEC = 10000;
	static final int WAIT_TIME_20_SEC = 20000;
	static final int WAIT_TIME_60_SEC = 60000;
	static final int WAIT_TIME_90_SEC = 90000;
	static final int PAGE_SIZE = 5;
	static final int MAX_RESULTS = 10;

	public static String regionID;
	public static int catalogueID;
	public static long caSystemID;
	public static String swVersion;
	public static String currency;
	public static String searchString = null;

	public static boolean pvrModeReady = false;
	private int ipStatus = -1;
	public static boolean pdlliteSetupReady = false;

	public void init(TestCaseParam param) {
		TestLog.info(SN + "init start");

		/* read project specific cfg params from droid.cfg file */
		// readDroidCfgParam();

		/* check PVR_MODE setup */
		setupExternalPvr();

		/* check IP status */
		ipStatus = getIPConnectionStatus();
		TestLog.info(SN + "init ipStatus: " + ipStatus);

		if (ipStatus == IPDiagnostics.IP_STATUS_SUCCESS) {
			TestLog.info(SN + "init IP_STATUS_SUCCESS");
		} else {
			TimerManager timerManager = new TimerManager();
			try {
				timerManager.registerTimerListener(this);
				TestLog.info(SN + "init before setWaitTime getUTCCurrentTime:" + EPGTime.getUTCCurrentTime());

				timerManager.setWaitTime(WAIT_TIME_20_SEC);
				TestLog.info(SN + "init after  setWaitTime getUTCCurrentTime:" + EPGTime.getUTCCurrentTime());

			} catch (InvalidParameterException e) {
				TestLog.info(SN + "init InvalidParameterException for registerTimerListener");
				e.printStackTrace();
			}
		}

		stall(WAIT_TIME_20_SEC);
		TestLog.info(SN + "init end");
	}

	public void unInit() {
		TestLog.info(SN + "unInit start");

		TestLog.info(SN + "unInit end");
	}

	/*public void readDroidCfgParam() {
		DroidConfig droidCfg = new DroidConfig();

		TestLog.info(SN + "readDroidCfgParam start");

		try {
			droidCfg.openDroidCfgFile();

			regionID = droidCfg.getString("PDLLite_PDL", "REGION_ID");
			catalogueID = droidCfg.getInteger("PDLLite_PDL", "CATALOGUE_ID");
			caSystemID = (long) droidCfg.getInteger("PDLLite_PDL", "CA_SYSTEM_ID");
			swVersion = droidCfg.getString("PDLLite_PDL", "SW_VERSION");
			currency = droidCfg.getString("PDLLite_PDL", "CURRENCY");
			searchString = droidCfg.getString("PDLLite_PDL", "SEARCH_STRING");

			TestLog.debug(SN + "init regionID: " + regionID);
			TestLog.debug(SN + "init catalogueID: " + catalogueID);
			TestLog.debug(SN + "init caSystemID: " + caSystemID);
			TestLog.debug(SN + "init swVersion: " + swVersion);
			TestLog.debug(SN + "init currency: " + currency);
			if (searchString != null) {
				TestLog.debug(SN + "init searchString: " + searchString);
			} else {
				TestLog.debug(SN + "init searchString is not configured, its null");
			}

			droidCfg.closeFile();
		} catch (IOException e) {
			TestLog.info(SN + "readDroidCfgParam IOException while openDroidCfgFile or closeFile call " + e.getMessage());
			e.printStackTrace();
		} catch (InvalidParameterException e1) {
			TestLog.info(SN + "readDroidCfgParam InvalidParameterException while openDroidCfgFile or closeFile call " + e1.getMessage());
			e1.printStackTrace();
		}

		TestLog.info(SN + "readDroidCfgParam end");
	}*/

	public int getIPConnectionStatus() {
		int ipConnStatus = -1;

		TestLog.info(SN + "getIPConnectionStatus start");

		IPManager ipManager = IPManager.getInstance();
		IPDiagnostics ipDiagnostic;
		try {
			ipDiagnostic = ipManager.getIPDiagnostics();
			ipConnStatus = ipDiagnostic.getIPConnectionStatus();
		} catch (IPException e) {
			TestLog.info(SN + "getIPConnectionStatus, getIPDiagnostics/getIPConnectionStatus IPException e.getMessage: " + e.getMessage() + "!!!!");
			e.printStackTrace();
		}

		TestLog.info(SN + "getIPConnectionStatus" + " ipConnStatus:" + ipConnStatus);
		TestLog.info(SN + "getIPConnectionStatus end");

		return ipConnStatus;
	}

	public void setupExternalPvr() {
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

			TestLog.info(SN + "getSystemState: " + SystemManager.getInstance().getSystemState());

		} catch (IllegalArgumentException e) {
			TestLog.info(SN + "IllegalArgumentException in registerSystemStateChangeListener() " + e.getMessage());
		} catch (ObjectNotCreatedException e) {
			TestLog.info(SN + "ObjectNotCreatedException in getDeviceList() " + e.getMessage());
		}

		device = (Device) deviceList.get(0);

		TestLog.info(SN + "Device Name: " + device.getName() + ", Device Type:" + device.getType());

		if ((device.getBusInformation().getType() == BusType.USB) && (device.getType() == DeviceType.MASS_STORAGE)) {

			storageDevice = (StorageDevice) device;

			/*
			 * Register to listen storage device validation notification using
			 * addValidationListener()API
			 */
			try {
				storageDevice.addValidationListener(this);

				// DeviceManager.getInstance().addDeviceValidationListener(this);
			} catch (IllegalArgumentException e) {
				TestLog.info(SN + "IllegalArgumentException in addValidationListener()" + e.getMessage());
			}

			/*
			 * Register to listen storage device status notification using
			 * addStatusListener() API
			 */
			try {
				storageDevice.addStatusListener(this);

			} catch (IllegalArgumentException e) {
				TestLog.info(SN + "IllegalArgumentException in addStatusListener() " + e.getMessage());
			}

			StorageDeviceValidator deviceValidator = new StorageDeviceValidator(storageDevice);

			/*
			 * initiate the device validation process using initiateValidation()
			 * API
			 */
			try {
				TestLog.info(SN + "StreamState Suite : Initaiting Device Validation");

				deviceValidator.initiateValidation();

			} catch (DeviceException e) {
				TestLog.info(SN + "DeviceException in initiateValidation()" + e.getExceptionID());
			}
		}

		TestLog.info(SN + "setupExternalPvr end");
	}

	public void notifySystemStateChanged(int state) {
		TestLog.info(SN + "notifySystemStateChange start");

		if (state == SystemState.PVR_MODE) {
			TestLog.info(SN + "notifySystemStateChanged state is PVR_MODE");
			pvrModeReady = true;

			if ((ipStatus == IPDiagnostics.IP_STATUS_SUCCESS) && (pvrModeReady == true)) {
				TestLog.info(SN + "notifySystemStateChanged, Got IP and PVR_MODE ready");
				pdlliteSetupReady = true;
				TestLog.info(SN + "notifySystemStateChanged, PDLLite Setup Ready, pdlliteSetupReady: " + pdlliteSetupReady);
			}

		} else {
			TestLog.info(SN + "notifySystemStateChanged state is not PVR_MODE");
			stall(WAIT_TIME_60_SEC);
		}

		TestLog.info(SN + "notifySystemStateChange end");
	}

	public void storageDeviceStatusChanged(StorageDevice storageDevice, int storageDeviceStatus) {

		TestLog.info(SN + "storageDeviceStatusChanged start");
		TestLog.info(SN + "storageDeviceStatusChanged : storageDeviceStatus: " + storageDeviceStatus);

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

	public void notifyValidationReport(StorageDevice storageDevice, StorageDeviceValidationReport storageDeviceValidationReport) {
		TestLog.info(SN + "notifyValidationReport start");

		try {
			/*
			 * setting device mode as XTV in storageDevice object using
			 * setMode() API
			 */
			storageDevice.setMode(DeviceMode.XTV, true);

		} catch (IllegalArgumentException e) {
			TestLog.info(SN + "IllegalArgumentException in setMode() " + e.getMessage());
		} catch (DeviceException e) {
			TestLog.info(SN + "DeviceException in setMode() " + e.getExceptionID());
		}

		TestLog.info(SN + "notifyValidationReport end");
	}

	public void waitTimeComplete() {

		TestLog.info(SN + "waitTimeComplete start getUTCCurrentTime:" + EPGTime.getUTCCurrentTime());

		ipStatus = getIPConnectionStatus();
		TestLog.info(SN + "waitTimeComplete ipStatus: " + ipStatus + ", pvrModeReady: " + pvrModeReady);

		if ((ipStatus == IPDiagnostics.IP_STATUS_SUCCESS) && (pvrModeReady == true)) {
			TestLog.info(SN + "waitTimeComplete, Got IP and PVR_MODE ready");
			pdlliteSetupReady = true;
			TestLog.info(SN + "waitTimeComplete, PDLLite Setup Ready, pdlliteSetupReady: " + pdlliteSetupReady);
		} else {
			TestLog.info(SN + "waitTimeComplete, either IP not yet acquired OR PVR_MODE not yet ready, wait for some more time");
			stall(20*1000);
		}

		TestLog.info(SN + "waitTimeComplete end");
	}

}
