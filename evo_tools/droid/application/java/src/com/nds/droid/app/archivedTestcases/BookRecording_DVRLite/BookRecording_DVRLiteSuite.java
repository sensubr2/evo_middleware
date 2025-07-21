/* ***************************************************************************
 *  Created on Feb 9, 2009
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
 *  Task/Module Name    :  Recording
 *  File Name           :  BookRecordingSuite.java
 *  Author              :  prithvir
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.BookRecording_DVRLite;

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
import com.nds.droid.app.helper.TimerListener;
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
import com.nds.epg.xtvsi.RecordListener;

public class BookRecording_DVRLiteSuite extends Suite implements
		SystemStateChangeListener, StorageDeviceValidationListener,
		StorageDeviceStatusListener {
	public static int pseudoNumberService1 = 0;
	public static int pseudoNumberService2 = 0;
	public static int pseudoNumberService3 = 0;
	private DeviceList deviceList;
	private Device device;
	private StorageDevice storageDevice;
	private DeviceFilter filter = null;
	public static final int WAIT_TIME_FOR_VALIDATION = 10 * 60 * 1000;
	ServiceList serList = null;
	private Service service = null;
	int indexOfService = 0;

	public void init(TestCaseParam param) {
		try {
			/*
			 * Get the pseudo channel number or logical channel number from
			 * suite param
			 */
			pseudoNumberService1 = ParameterExtractor.getIntParamValue(param,
					"Service1");
			pseudoNumberService2 = ParameterExtractor.getIntParamValue(param,
					"Service2");
			pseudoNumberService3 = ParameterExtractor.getIntParamValue(param,
					"Service3");

			TestLog.debug("[BookRecordingSuite][init()] pseudoNumberService1 = "
					+ pseudoNumberService1);
			TestLog.debug("[BookRecordingSuite][init()] pseudoNumberService2 = "
					+ pseudoNumberService2);
			TestLog.debug("[BookRecordingSuite][init()] pseudoNumberService3 = "
					+ pseudoNumberService3);

		} catch (IllegalArgumentException e) {
			TestLog.debug("[BookRecordingSuite][init()] Exception Caught:IllegalArgumentException "
					+ e.getMessage());
		}

		/* tune to a service to ensure EIT is acquired */

		ServiceSelector serviceSelector = new ServiceSelector();
		serList = serviceSelector.getServiceList();
		try {
			serviceSelector.tuneToChannel(pseudoNumberService1);

			indexOfService = serList
					.findService(BookRecording_DVRLiteSuite.pseudoNumberService1);
			service = (Service) serList.elementAt(indexOfService);
			TestLog.debug(" [BookRecordingSuite][init()] Service name = "
					+ service.getServiceName());
		} catch (IllegalArgumentException e) {
			TestLog.debug(" [BookRecordingSuite][init()] Exception Caught:IllegalArgumentException"
					+ e.getMessage());
		} catch (ServiceNotFoundException e) {
			TestLog.debug(" [BookRecordingSuite][init()] Exception Caught:ServiceNotFoundException"
					+ e.getMessage());
		} catch (InvalidLocatorException e) {
			TestLog.debug(" [BookRecordingSuite][init()] Exception Caught:InvalidLocatorException"
					+ e.getMessage());
		} catch (StreamException e) {
			TestLog.debug(" [BookRecordingSuite][init()] Exception Caught:StreamException"
					+ e.getMessage());
		} catch (InvalidServiceException e) {
			TestLog.debug(" [BookRecordingSuite][init()] Exception Caught:InvalidServiceException"
					+ e.getMessage());
		}

		// TODO Auto-generated method stub
		stall(120000);
		setupExternal();

	}

	public void unInit() {
		// TODO Auto-generated method stub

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

		TestLog.info("BookRecording  notifySystemStateChange");
		if (state == SystemState.PVR_MODE) {
			TestLog.info("StreamState notifySystemStateChanged() state is PVR_MODE");
		} else {
			TestLog.info("StreamState notifySystemStateChanged() state is not PVR_MODE");
		}

	}

	public void storageDeviceStatusChanged(StorageDevice storageDevice,
			int storageDeviceStatus) {
		TestLog.info("BookRecording storageDeviceStatusChanged() : device status is "
				+ storageDeviceStatus);
		System.out
				.println("BookRecording storageDeviceStatusChanged() : device status is "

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
