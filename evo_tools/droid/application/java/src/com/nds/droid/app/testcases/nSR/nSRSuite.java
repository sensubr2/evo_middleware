/* ***************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   MHC Droid
 *  Task/Module Name        :   com.nds.droid.app.testcases.nSR
 *  File Name               :   nSRSuite.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.nSR;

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
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.EnhancedServiceFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemState;
import com.nds.epg.system.SystemStateChangeListener;
import com.nds.epg.xtvsi.BookingException;

/* TestCase Description -
 * [Steps]-
 * 1. This Suite provides PVR Mode to SBB 7356 HD-PVR using external disk,
 * 2. returns All Service List(Satellite and OtherNetwork) */
public class nSRSuite extends Suite implements SystemStateChangeListener,
		StorageDeviceValidationListener, StorageDeviceStatusListener {

	private StorageDevice storageDevice = null;
	private DeviceFilter filter = null;
	private DeviceList deviceList = null;
	private Device device = null;
	private RecordHelper recordHelper = null;
	public static EPGServiceList epgSerList = null;
	public static final int PVR_ENABLE_DISABLE_TIME = 10000;
	public static final int WAIT_CLEAR_TIME = 0;
	public static final int MAX_SR_FOR_SATELLITE = 2;
	public static final int MAX_SR_FOR_TERRESTRIAL = 1;
	public static final int NO_TUNER_FOR_SATELLITE = 2;
	public static final int NO_TUNER_FOR_TERRESTRIAL = 1;
	public static final int WAIT_TIME_FOR_TUNE = 14000;
	public static final int WAIT_TIME_FOR_RECORD = 40000;
	public static final int WAIT_TIME_FOR_CONFLICT = 10000;
	public static final int WAIT_TIME_FOR_DELETE_ALL_EXITING_RECORD = 30000;
	public static final int WAIT_TIME_FOR_VALIDATION = 60000;
	public static final int WAIT_TIME_FOR_ALL_PVR_STOP = 2000;

	public void init(TestCaseParam param) {
		TestLog.info("nSRSuite init() : start");

		recordHelper = new RecordHelper();

		// creating DeviceFilter object using new operator.
		filter = new DeviceFilter();
		/*
		 * setting Bus Type as ESATA and Device Type as MASS_STORAGE in filter
		 * object.
		 */
		filter.setBusType(BusType.ESATA);
		filter.setDeviceType(DeviceType.MASS_STORAGE);

		try {
			/*
			 * registering for System State Change using
			 * registerSystemStateChangeListener() API
			 */
			SystemManager.getInstance().registerSystemStateChangeListener(this);
		} catch (IllegalArgumentException e) {
			TestLog
					.info("IllegalArgumentException in registerSystemStateChangeListener()"
							+ e.getMessage());
		}
		// getting device list using getDeviceList()API
		try {
			deviceList = DeviceManager.getInstance().getDeviceList(filter);
		} catch (ObjectNotCreatedException e) {
			TestLog.info(" nSRSuite init() : ObjectNotCreatedException : "
					+ e.getExceptionID());
		}
		TestLog.info("nSRSuite init() : Device list size is "
				+ deviceList.size());

		TestLog.info("nSRSuite init() : System State : "
				+ SystemManager.getInstance().getSystemState());

		// getting device using get() API
		device = (Device) deviceList.get(0);

		if ((device.getBusInformation().getType() == BusType.ESATA)
				&& (device.getType() == DeviceType.MASS_STORAGE)) {

			storageDevice = (StorageDevice) device;

			/*
			 * Register to listen storage device validation notification using
			 * addValidationListener()API
			 */
			try {
				storageDevice.addValidationListener(this);
			} catch (IllegalArgumentException e) {
				TestLog
						.info("IllegalArgumentException in addValidationListener()"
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
				deviceValidator.initiateValidation();
				stall(WAIT_TIME_FOR_VALIDATION);
			} catch (DeviceException e) {
				TestLog.info("DeviceException in initiateValidation()"
						+ e.getExceptionID());
			}
		}

		try {
			/*
			 * if any record is going on then it will stop All records using
			 * deleteAllRecords() API
			 */
			recordHelper.deleteAllRecords();
			stall(WAIT_TIME_FOR_DELETE_ALL_EXITING_RECORD);
		} catch (InvalidParameterException e) {
			TestLog
					.info("NSR_001_CheckForTunerAvailability init() InvalidParameterException "
							+ e.getMessageId());
		} catch (BookingException e) {
			TestLog
					.info("NSR_001_CheckForTunerAvailability init() BookingException "
							+ e.getMessageId());
		}
	}

	// returning All Services as BROADCASTER_NETWORK and OTHER_NETWORK
	public static EPGServiceList getEpgServiceList() {
		TestLog.info("nSRSuite : getEpgServiceList() start");

		try {
			// creating ServiceListFactory object using getInstance()API
			ServiceListFactory factory = ServiceListFactory.getInstance();

			/*
			 * creating CompositeServiceFilter object using
			 * getCompositeServiceFilter()API
			 */
			CompositeServiceFilter compSerfit = CompositeServiceFilter
					.getCompositeServiceFilter();

			/*
			 * creating EPGServiceListFilter object for all BAT services using
			 * getEPGServiceListFilter()API
			 */
			EPGServiceListFilter epgSerfitForBAT = (EPGServiceListFilter) EPGServiceListFilter
					.getEPGServiceListFilter();

			/*
			 * setting TypeMask,NetworkType,ListType in EPGServiceListFilter
			 * object
			 */
			epgSerfitForBAT
					.setDVBServiceTypeMask(EnhancedServiceFilter.SVC_TYPE_ALL_MASK);
			epgSerfitForBAT
					.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK);
			epgSerfitForBAT.setListType(EPGServiceListFilter.LIST_TYPE_AUTO);

			/*
			 * creating EPGServiceListFilter object for OtherNetwork services
			 * using getEPGServiceListFilter()API
			 */
			EPGServiceListFilter epgSerfitForOtherNetwork = (EPGServiceListFilter) EPGServiceListFilter
					.getEPGServiceListFilter();

			/*
			 * setting TypeMask,NetworkType,ListType in EPGServiceListFilter
			 * object
			 */
			epgSerfitForOtherNetwork
					.setDVBServiceTypeMask(EnhancedServiceFilter.SVC_TYPE_ALL_MASK);
			epgSerfitForOtherNetwork
					.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_OTHER_NETWORK);
			epgSerfitForOtherNetwork
					.setListType(EPGServiceListFilter.LIST_TYPE_AUTO);
			epgSerfitForOtherNetwork
					.setOtherNetworkServiceListSource(EPGServiceListFilter.OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED);

			compSerfit.add(epgSerfitForBAT);
			compSerfit.add(epgSerfitForOtherNetwork);

			// getting EpgServiceList using getEPGServiceList() API
			epgSerList = factory.getEPGServiceList(compSerfit);

		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in getCurrentEvent() : "
					+ e.getMessageId());
		} catch (ObjectNotCreatedException e) {
			TestLog.info("ObjectNotCreatedException in getCurrentEvent() : "
					+ e.getMessage());
		}

		TestLog.info("nSRSuite : getEpgServiceList() end");

		return epgSerList;
	}

	public void notifySystemStateChanged(int state) {
		TestLog.info(" nSRSute notifySystemStateChanged() state " + state);

		if (state == SystemState.PVR_MODE) {
			TestLog
					.info("nSRSute notifySystemStateChanged() state is PVR_MODE");
		} else {
			TestLog
					.info("nSRSute notifySystemStateChanged() state is not PVR_MODE");
		}
	}

	public void notifyValidationReport(StorageDevice storageDevice,
			StorageDeviceValidationReport storageDeviceValidationReport) {
		TestLog.info("nSRSute notifyValidationReport() storageDevice "
				+ storageDevice + " storageDeviceValidationReport "
				+ storageDeviceValidationReport);

		try {
			/*
			 * setting device mode as XTV in storageDevice object using
			 * setMode() API
			 */
			storageDevice.setMode(DeviceMode.XTV, true);
			stall(WAIT_TIME_FOR_DELETE_ALL_EXITING_RECORD);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in setMode()"
					+ e.getMessage());
		} catch (DeviceException e) {
			TestLog.info("DeviceException in setMode()" + e.getExceptionID());
		}

	}

	public void storageDeviceStatusChanged(StorageDevice storageDevice,
			int storageDeviceStatus) {
		TestLog
				.info("nSRSuite storageDeviceStatusChanged() : device status is "
						+ storageDeviceStatus);

		if ((storageDeviceStatus == StorageDeviceStatus.STORAGE_DEVICE_MOUNTING_FAIL)
				|| (storageDeviceStatus == StorageDeviceStatus.STORAGE_DEVICE_ACTIVATED)) {
			TestLog
					.info(" Storage device status is STORAGE_DEVICE_MOUNTING_FAIL ");
		} else if ((storageDeviceStatus == StorageDeviceStatus.STORAGE_DEVICE_FORMAT_SUCCESS)
				|| (storageDeviceStatus == StorageDeviceStatus.STORAGE_DEVICE_ACTIVATED)) {
			TestLog
					.info(" Storage device status is STORAGE_DEVICE_FORMAT_SUCCESS ");
		} else {
			TestLog.info(" Storage device status is other ");
		}

	}

	public void unInit() {
		TestLog.info("nSRSuite unInit() : start");

		/*
		 * deregister to listen storage device status notification using
		 * addStatusListener() API
		 */
		try {
			storageDevice.removeStatusListener(this);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in addStatusListener()"
					+ e.getMessage());
		}
		try {
			/*
			 * deregistering for System State Change using
			 * deregisterSystemStateChangeListener() API
			 */
			SystemManager.getInstance().deregisterSystemStateChangeListener(
					this);
		} catch (IllegalArgumentException e) {
			TestLog
					.info("IllegalArgumentException in registerSystemStateChangeListener()"
							+ e.getMessage());
		}
		storageDevice = null;
		filter = null;
		deviceList = null;
		device = null;
	}

}
