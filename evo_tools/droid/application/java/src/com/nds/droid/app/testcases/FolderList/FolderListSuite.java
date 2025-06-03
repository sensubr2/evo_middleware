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
 *  Task/Module Name        :   com.nds.droid.app.testcases.FolderList
 *  File Name               :   FolderListPart1Suite.java
 *  Author                  :   Gururaj Kheni
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.FolderList;

import java.util.NoSuchElementException;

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
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.content.management.ContentCollectionException;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemState;
import com.nds.epg.system.SystemStateChangeListener;
import com.nds.epg.xtvsi.BookingException;

/* TestCase Description -
 * [Steps]-
 * 1. This Suite provides PVR Mode to Embratel Zapper (Dogan zapper) target using external disk,
 * 2. Suite also deletes all the folders present TODO
 */
public class FolderListSuite extends Suite implements
		SystemStateChangeListener, StorageDeviceValidationListener,
		StorageDeviceStatusListener {

	private StorageDevice storageDevice = null;
	private DeviceFilter filter = null;
	private DeviceList deviceList = null;
	private Device device = null;
	public final int WAIT_TIME_FOR_2_MINS = 2 * 60 * 1000;
	public final int WAIT_TIME_FOR_VALIDATION = 600000;

	public void init(TestCaseParam param) {
		TestLog.info("FolderListPart1Suite init() : start");

		/* Stall for 10 mins */
		stall(10 * 60 * 1000);

		// creating DeviceFilter object using new operator.
		filter = new DeviceFilter();

		/*
		 * setting Bus Type as ESATA and Device Type as MASS_STORAGE in filter
		 * object.
		 */
		filter.setBusType(BusType.USB);
		filter.setDeviceType(DeviceType.MASS_STORAGE);

		try {
			/*
			 * registering for System State Change using
			 * registerSystemStateChangeListener() API
			 */
			SystemManager.getInstance().registerSystemStateChangeListener(this);
		} catch (IllegalArgumentException e) {
			printErrorMessage(e);
		}
		// getting device list using getDeviceList()API
		try {
			deviceList = DeviceManager.getInstance().getDeviceList(filter);
		} catch (ObjectNotCreatedException e) {
			printErrorMessage(e);
		}
		TestLog.info("FolderListPart1Suite init() : Device list size is "
				+ deviceList.size());

		TestLog.info("FolderListPart1Suite init() : System State : "
				+ SystemManager.getInstance().getSystemState());

		// getting device using get() API
		device = (Device) deviceList.get(0);

		if ((device.getBusInformation().getType() == BusType.USB)
				&& (device.getType() == DeviceType.MASS_STORAGE)) {

			storageDevice = (StorageDevice) device;

			/*
			 * Register to listen storage device validation notification using
			 * addValidationListener()API
			 */
			try {
				storageDevice.addValidationListener(this);
			} catch (IllegalArgumentException e) {
				printErrorMessage(e);
			}

			/*
			 * Register to listen storage device status notification using
			 * addStatusListener() API
			 */
			try {
				storageDevice.addStatusListener(this);
				stall(WAIT_TIME_FOR_VALIDATION);
			} catch (IllegalArgumentException e) {
				printErrorMessage(e);
			}

			StorageDeviceValidator deviceValidator = new StorageDeviceValidator(
					storageDevice);

			/*
			 * initiate the device validation process using initiateValidation()
			 * API
			 */
			try {
				deviceValidator.initiateValidation();
				stall(WAIT_TIME_FOR_VALIDATION);
			} catch (DeviceException e) {
				printErrorMessage(e);
			}
		}

	}

	public void notifySystemStateChanged(int state) {
		TestLog.info("FolderListPart1Suite notifySystemStateChanged() state "
				+ state);

		if (state == SystemState.PVR_MODE) {
			TestLog
					.info("FolderListPart1Suite notifySystemStateChanged() state is PVR_MODE");
			stall(0);
			// TODO code for deleting all existing folders

		} else {
			TestLog
					.info("FolderListPart1Suite notifySystemStateChanged() state is not PVR_MODE");

		}
	}

	public void notifyValidationReport(StorageDevice storageDevice,
			StorageDeviceValidationReport storageDeviceValidationReport) {
		TestLog
				.info("FolderListPart1Suite notifyValidationReport() storageDevice "
						+ storageDevice
						+ " storageDeviceValidationReport "
						+ storageDeviceValidationReport);

		try {
			/*
			 * setting device mode as XTV in storageDevice object using
			 * setMode() API
			 */
			storageDevice.setMode(DeviceMode.XTV, true);
			stall(WAIT_TIME_FOR_2_MINS);

		} catch (IllegalArgumentException e) {
			printErrorMessage(e);
		} catch (DeviceException e) {
			printErrorMessage(e);
		}

	}

	public void storageDeviceStatusChanged(StorageDevice storageDevice,
			int storageDeviceStatus) {
		TestLog
				.info("FolderListPart1Suite storageDeviceStatusChanged() : device status is "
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
		TestLog.info("FolderListPart1Suite unInit() : start");

		/*
		 * deregister to listen storage device status notification using
		 * addStatusListener() API
		 */
		try {
			storageDevice.removeStatusListener(this);
		} catch (IllegalArgumentException e) {
			printErrorMessage(e);
		}
		try {
			/*
			 * deregistering for System State Change using
			 * deregisterSystemStateChangeListener() API
			 */
			SystemManager.getInstance().deregisterSystemStateChangeListener(
					this);
		} catch (IllegalArgumentException e) {
			printErrorMessage(e);
		}
		storageDevice = null;
		filter = null;
		deviceList = null;
		device = null;
	}

	public static void printErrorMessage(Exception e) {

		TestLog.info("printErrorMessage : start ");

		if (e instanceof ContentCollectionException) {

			ContentCollectionException contentCollectionException = (ContentCollectionException) e;
			TestLog.info(" ContentCollectionException Exception ID "
					+ contentCollectionException.getExceptionID());

		} else if (e instanceof StreamException) {

			StreamException streamException = (StreamException) e;
			TestLog.info(" StreamException Exception ID "
					+ streamException.getMessageId());

		} else if (e instanceof BookingException) {

			BookingException bookingException = (BookingException) e;
			TestLog.info(" BookingException Exception ID "
					+ bookingException.getMessageId());

		} else if (e instanceof IllegalArgumentException) {

			IllegalArgumentException illegalArgumentException = (IllegalArgumentException) e;
			TestLog.info(" illegalArgumentException Exception ID "
					+ illegalArgumentException.getMessage());

		} else if (e instanceof NoSuchElementException) {

			NoSuchElementException noSuchElementException = (NoSuchElementException) e;
			TestLog.info(" noSuchElementException Exception ID "
					+ noSuchElementException.getMessage());

		} else if (e instanceof UnsupportedOperationException) {

			UnsupportedOperationException unsupportedOperationException = (UnsupportedOperationException) e;
			TestLog.info(" UnsupportedOperationException Exception ID "
					+ unsupportedOperationException.getMessage());

		} else if (e instanceof ServiceNotFoundException) {

			ServiceNotFoundException serviceNotFoundException = (ServiceNotFoundException) e;
			TestLog.info(" ServiceNotFoundException Exception ID "
					+ serviceNotFoundException.getMessageId());

		} else if (e instanceof InvalidEventFilterException) {

			InvalidEventFilterException invalidEventFilterException = (InvalidEventFilterException) e;
			TestLog.info(" InvalidEventFilterException Exception ID "
					+ invalidEventFilterException.getMessageId());

		} else if (e instanceof InvalidServiceException) {

			InvalidServiceException invalidServiceException = (InvalidServiceException) e;
			TestLog.info(" InvalidServiceException Exception ID "
					+ invalidServiceException.getMessageId());

		} else if (e instanceof InvalidLocatorException) {

			InvalidLocatorException invalidLocatorException = (InvalidLocatorException) e;
			TestLog.info(" InvalidLocatorException Exception ID "
					+ invalidLocatorException.getMessageId());

		} else if (e instanceof InvalidParameterException) {

			InvalidParameterException invalidParameterException = (InvalidParameterException) e;
			TestLog.info(" InvalidParameterException Exception ID "
					+ invalidParameterException.getMessageId());

		} else if (e instanceof ObjectNotCreatedException) {

			ObjectNotCreatedException objectNotCreatedException = (ObjectNotCreatedException) e;
			TestLog.info(" ObjectNotCreatedException Exception ID "
					+ objectNotCreatedException.getExceptionID());

		} else if (e instanceof DeviceException) {

			DeviceException deviceException = (DeviceException) e;
			TestLog.info(" ObjectNotCreatedException Exception ID "
					+ deviceException.getExceptionID());

		} else if (e instanceof Exception) {
			TestLog.info("Genral Exception  ");
		}

		TestLog.info("printErrorMessage : end ");

	}

}
