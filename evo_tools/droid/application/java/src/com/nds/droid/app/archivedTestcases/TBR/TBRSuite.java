package com.nds.droid.app.testcases.TBR;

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
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemState;
import com.nds.epg.system.SystemStateChangeListener;

public class TBRSuite extends Suite implements SystemStateChangeListener,
		StorageDeviceValidationListener, StorageDeviceStatusListener {

	public static int pseudoNumberService1 = 0;
	public static int pseudoNumberService2 = 0;
	public static int pseudoNumberService3 = 0;

	ServiceList serList = null;
	private Service service = null;
	int indexOfService = 0;
	private DeviceList deviceList;
	private Device device;
	private StorageDevice storageDevice;
	private DeviceFilter filter = null;
	public static final int WAIT_TIME_FOR_VALIDATION = 1 * 60 * 1000;

	public void init(TestCaseParam param) {

		TestLog.info("TBRSuite Init()");

		try {
			/*
			 * Get the pseudo channel number or logical channel number from
			 * suite param
			 */
			TestLog.info("Reading Input Parameters from XML");
			pseudoNumberService1 = ParameterExtractor.getIntParamValue(param,
					"Service1");
			pseudoNumberService2 = ParameterExtractor.getIntParamValue(param,
					"Service2");
			pseudoNumberService3 = ParameterExtractor.getIntParamValue(param,
					"Service3");

			TestLog.info("[TBSuite][init()] pseudoNumberService1 = "
					+ pseudoNumberService1);
			TestLog.info("[TBSuite][init()] pseudoNumberService2 = "
					+ pseudoNumberService2);
			TestLog.info("[TBSuite][init()] pseudoNumberService3 = "
					+ pseudoNumberService3);

			TestLog.debug("Inside suite init method");

			TestLog.info("Inside TBRsuite init method: input Value ->"
					+ pseudoNumberService1);

		} catch (IllegalArgumentException e) {
			System.out
					.println("[TBSuite][init()] Exception Caught:IllegalArgumentException "
							+ e.getMessage());
		}

		/* tune to a service to ensure EIT is acquired */

		ServiceSelector serviceSelector = new ServiceSelector();
		serList = serviceSelector.getServiceList();
		try {
			serviceSelector.tuneToChannel(pseudoNumberService1);

			indexOfService = serList.findService(TBRSuite.pseudoNumberService1);
			service = (Service) serList.elementAt(indexOfService);
			TestLog.info(" [TBSuite][init()] Service name = "
					+ service.getServiceName());
		} catch (IllegalArgumentException e) {
			System.out
					.println(" [TBSuite][init()] Exception Caught:IllegalArgumentException"
							+ e.getMessage());
		} catch (ServiceNotFoundException e) {
			System.out
					.println(" [TBSuite][init()] Exception Caught:ServiceNotFoundException"
							+ e.getMessage());
		} catch (InvalidLocatorException e) {
			System.out
					.println(" [TBSuite][init()] Exception Caught:InvalidLocatorException"
							+ e.getMessage());
		} catch (StreamException e) {
			System.out
					.println(" [TBSuite][init()] Exception Caught:StreamException"
							+ e.getMessage());
		} catch (InvalidServiceException e) {
			System.out
					.println(" [TBSuite][init()] Exception Caught:InvalidServiceException"
							+ e.getMessage());
		}

		TestLog.info("End of TBRSuite init()");
		System.out.println(" Stalling for 2 min. in TBR SUITE");
		stall(120000);
		// TBR FEATUE IS NOT SUPPORTED IN DVRLITE.
//		setupExternal();
		System.out.println(" Endof TBRSUITE init()");
	}

	public void unInit() {

		TestLog.info("Inside Uninit of TBRSuite()");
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

		TestLog.info("StreamStateSuite  notifySystemStateChange");
		if (state == SystemState.PVR_MODE) {
			TestLog.info("StreamState notifySystemStateChanged() state is PVR_MODE");
		} else {
			TestLog.info("StreamState notifySystemStateChanged() state is not PVR_MODE");
		}

	}

	public void storageDeviceStatusChanged(StorageDevice storageDevice,
			int storageDeviceStatus) {
		TestLog.info("StreamStateSuite storageDeviceStatusChanged() : device status is "
				+ storageDeviceStatus);
		System.out
				.println("StreamStateSuite storageDeviceStatusChanged() : device status is "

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
		try {
			/*
			 * setting device mode as XTV in storageDevice object using
			 * setMode() API
			 */
			storageDevice.setMode(DeviceMode.XTV, true);
			// stall(WAIT_TIME_FOR_DELETE_ALL_EXITING_RECORD);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in setMode()"
					+ e.getMessage());
		} catch (DeviceException e) {
			TestLog.info("DeviceException in setMode()" + e.getExceptionID());
		}
	}
}
