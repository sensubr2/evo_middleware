package com.nds.droid.app.testcases.PPM_DVRLite;

import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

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
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.epg.system.PVRException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemState;
import com.nds.epg.system.SystemStateChangeListener;

/**
 * <strong>nPVR Suite </strong>
 * */
public class PPM_DVRLiteSuite extends Suite implements SystemStateChangeListener,
		StorageDeviceValidationListener, StorageDeviceStatusListener {

	ServiceSelector serviceSelector = null;
	private DeviceList deviceList;
	private Device device;
	private StorageDevice storageDevice;
	private DeviceFilter filter = null;
	public static final int WAIT_TIME_FOR_VALIDATION = 1 * 60 * 1000;

	public void init(TestCaseParam param) {
		TestLog.info(" PPMSuite DVRLITE  INIT");
		stall(PPMContantFields.WAIT_FOR_EVENT_LIST_ACQUIRE);
		setupExternal();
	}

	void setupExternal() {

		TestLog.info("StreamState : inside setupExternal()");
		System.out.println("StreamState : inside setupExternal()");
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

			TestLog.info("deviceList size is " + deviceList.size());
			System.out.println("deviceList size is " + deviceList.size());
			TestLog.info(" System State : "
					+ SystemManager.getInstance().getSystemState());
			System.out.println(" System State : "
					+ SystemManager.getInstance().getSystemState());
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in registerSystemStateChangeListener()"
					+ e.getMessage());
		} catch (ObjectNotCreatedException e) {

			TestLog.info("setupExternal ObjectNotFoundException thrown "
					+ e.getMessage());
		}

		device = (Device) deviceList.get(0);

		TestLog.info(" Device Name : " + device.getName() + " Type :"
				+ device.getType());

		System.out.println(" Device Name : " + device.getName() + " Type :"
				+ device.getType() + " Bus information "
				+ device.getBusInformation().getType());

		if ((device.getBusInformation().getType() == BusType.USB)
				&& (device.getType() == DeviceType.MASS_STORAGE)) {

			storageDevice = (StorageDevice) device;

			/*
			 * Register to listen storage device validation notification using
			 * addValidationListener()API
			 */
			try {
				storageDevice.addValidationListener(this);

				// DeviceManager.getInstance().addDeviceValidationListener(this);
			} catch (IllegalArgumentException e) {
				TestLog.info("IllegalArgumentException in addValidationListener()"
						+ e.getMessage());
			}

			/*
			 * Register to listen storage device status notification using
			 * addStatusListener() API
			 */
			try {
				storageDevice.addStatusListener(this);
				stall(WAIT_TIME_FOR_VALIDATION);
			} catch (IllegalArgumentException e) {
				TestLog.info("IllegalArgumentException in addStatusListener()"
						+ e.getMessage());
			}

			StorageDeviceValidator deviceValidator = new StorageDeviceValidator(
					storageDevice);

			/*
			 * initiate the device validation process uding initiateValidation()
			 * API
			 */
			try {
				TestLog.info("StreamState Suite : Initaiting Device Validation");
				System.out
						.println("StreamState Suite : Initaiting Device Validation");
				deviceValidator.initiateValidation();
				stall(WAIT_TIME_FOR_VALIDATION);
			} catch (DeviceException e) {
				TestLog.info("DeviceException in initiateValidation()"
						+ e.getExceptionID());
			}
		}
	}

	public void notifySystemStateChanged(int state) {

		TestLog.info("BookingSuite  notifySystemStateChange");
		if (state == SystemState.PVR_MODE) {
			TestLog.info("StreamState notifySystemStateChanged() state is PVR_MODE");
		} else {
			TestLog.info("StreamState notifySystemStateChanged() state is not PVR_MODE");
		}

	}

	public void storageDeviceStatusChanged(StorageDevice storageDevice,
			int storageDeviceStatus) {
		TestLog.info("BookingSuite storageDeviceStatusChanged() : device status is "
				+ storageDeviceStatus);
		System.out
				.println("BookingSuite storageDeviceStatusChanged() : device status is "

						+ storageDeviceStatus);

		switch (storageDeviceStatus) {

		case StorageDeviceStatus.STORAGE_DEVICE_ACTIVATED:

			TestLog.info("Storage device is Activated");
			break;

		case StorageDeviceStatus.STORAGE_DEVICE_MOUNTING_SUCCESS:

			TestLog.info("Storage device is Mounted Successfully");
			break;
		case StorageDeviceStatus.STORAGE_DEVICE_FORMAT_SUCCESS:

			TestLog.info("Storage device is Formatted Successfully");
			break;

		default:
			TestLog.info(" Storage device processing");
			break;
		}

	}

	public void notifyValidationReport(StorageDevice storageDevice,
			StorageDeviceValidationReport storageDeviceValidationReport) {
		TestLog.info("PPMSuite  notifyValidationReport");
		try {
			/*
			 * setting device mode as XTV in storageDevice object using
			 * setMode() API
			 */

			try {
				TestLog.info("PPMSuite  enablePVRMode");
				SystemManager.getInstance().enablePVRMode();
				TestLog.info("PPMSuite  enablePVRMode DONE");
			} catch (PVRException e) {
				TestLog.info("PPMSuite  PVRException" + e.getExceptionID());
			}
			
			storageDevice.setMode(DeviceMode.XTV, true);
			// stall(WAIT_TIME_FOR_DELETE_ALL_EXITING_RECORD);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in setMode()"
					+ e.getMessage());
		} catch (DeviceException e) {
			TestLog.info("DeviceException in setMode()" + e.getExceptionID());
		}
	}

	public void unInit() {

		TestLog.info("Suite UNINIT");

	}

}
