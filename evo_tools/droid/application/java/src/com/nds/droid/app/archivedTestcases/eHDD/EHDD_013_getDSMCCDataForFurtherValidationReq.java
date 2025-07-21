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
 *  File Name               :   EHDD_013_getDSMCCDataForFurtherValidationReq.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.eHDD;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.Device;
import com.nds.core.pluggable.device.DeviceConnectionListener;
import com.nds.core.pluggable.device.DeviceFilter;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.core.pluggable.device.DeviceValidationListener;
import com.nds.core.pluggable.device.DeviceValidationReport;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.system.PVRException;
import com.nds.epg.system.SystemManager;


/**

* </strong> <Strong><h1>If validation status return FURTHER_VALIDATION_REQUIRED then get the DSMCC data for validation </h1></Strong>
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
* <li>register connection listener using API <br>
* deviceManager.addConnectionListener(this) wait for notification</li>
* 
 <Strong><li>Getting deviceList in call back in deviceStatusChanged using API
* deviceManager.getDeviceList(filter)</li></Strong>
* 
* <li>Getting Device from deviceList using API device = (Device)
* deviceList.get(0)</li> 
*  <li>register device validator listener using API <br>
 * deviceManager.addDeviceValidationListener(this) wait for notification</li>
 * <Strong><li>if DeviceValidationReport is FURTHER_VALIDATION_REQUIRED in call back  notifyDeviceValidation
 * </li></Strong>
 * <li> create  the locator of the service of the linkage type and table type specified</li>
 * tunes to the given locator and check DeviceValidationReport status.
 * </ol>
 * </p>
*/
 
 
 
/*
 * Test Case Description:
 * [Steps]-
 * 1)If validation status return FURTHER_VALIDATION_REQUIRED then  
 * 2)get the DSMCC data for validation 
 */
public class EHDD_013_getDSMCCDataForFurtherValidationReq extends TestCase
		implements DeviceValidationListener, DeviceConnectionListener {

	private DeviceFilter filter = null;
	private DeviceList deviceList = null;
	private Device device = null;
	private boolean resultStatus;
	private SystemManager systemManager = null;
	private DeviceManager deviceManager = null;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("EHDD_013_getDSMCCDataForFurtherValidationReq init() start");
		systemManager = SystemManager.getInstance();
		try {
			systemManager.enablePVRMode();
		} catch (PVRException e) {
			// TODO Auto-generated catch block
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
		TestLog
				.info("EHDD_013_getDSMCCDataForFurtherValidationReq execute() start");

		try {
			// register for connection using addConnectionListener()API
			deviceManager.addConnectionListener(this);
			showMessage("Please Attach Extended Hard Disk TC 13... Waiting  20 Sec");
			stall(eHDDSuite.STALL_TIME);
			
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException in addConnectionListener() "
					+ e.getMessage());
		}

	}
	
	public void deviceStatusChanged(Device device, int deviceStatus) {

		try {
			// getting device list using getDeviceList() API
			deviceList = deviceManager.getDeviceList(filter);
		} catch (ObjectNotCreatedException e) {
			TestLog.info("ObjectNotCreatedException in getDeviceList() : "
					+ e.getExceptionID());
		}

		TestLog
				.info("EHDD_013_getDSMCCDataForFurtherValidationReq execute() : Device list size is "
						+ deviceList.size());

		if ((deviceList != null) && (deviceList.size() >= 0)) {

			// getting device using get() API
			device = (Device) deviceList.get(0);

			if ((device.getBusInformation().getType() == BusType.USB)
					&& (device.getType() == DeviceType.MASS_STORAGE)) {

				try {
					// register to listen device validation notification
					deviceManager.addDeviceValidationListener(
							this);
				} catch (NullPointerException e) {
					TestLog
							.info("NullPointerException in addDeviceValidationListener() : "
									+ e.getMessage());
				}
			}
		}
	}


	// device validation notification
	public void notifyDeviceValidation(DeviceValidationReport report) {
		TestLog
				.info("EHDD_013_getDSMCCDataForFurtherValidationReq notifyDeviceValidation() report : "
						+ report);

		if (report.getStatus() == DeviceValidationReport.VALIDATION_STARTED) {
			TestLog
					.info("EHDD_013_getDSMCCDataForFurtherValidationReq notifyDeviceValidation() : VALIDATION_STARTED");

		} else if (report.getStatus() == DeviceValidationReport.FURTHER_VALIDATION_REQUIRED) {
			TestLog
					.info("EHDD_013_getDSMCCDataForFurtherValidationReq notifyDeviceValidation() : FURTHER_VALIDATION_REQUIRED");
			Locator locator = null;
			try {
				/*
				 * gives the locator of the service of the linkage type and
				 * table type specified
				 */
				locator = SIManager.getInstance().getLinkageService(
						SIManager.TABLE_TYPE_NIT, 0xAA);
			} catch (ServiceNotFoundException e) {
				TestLog
						.info("ServiceNotFoundException in getLinkageService() : "
								+ e.getMessage());
			} catch (InvalidParameterException e) {
				TestLog
						.info("InvalidParameterException in getLinkageService() : "
								+ e.getMessage());
			}

			try {
				// tunes the given locator
				StreamManager.getInstance().tune(locator);
				stall(eHDDSuite.STALL_TIME_MIN);
			} catch (InvalidLocatorException e) {
				TestLog.info("InvalidLocatorException in tune() : "
						+ e.getMessage());
			} catch (StreamException e) {
				TestLog.info("StreamException in tune() : " + e.getMessage());
			}
		} else if (report.getStatus() == DeviceValidationReport.VALIDATION_FAILED) {
			TestLog
					.info("EHDD_013_getDSMCCDataForFurtherValidationReq notifyDeviceValidation() : VALIDATION_FAILED");
			resultStatus = true;
			stall(0);
		} else if (report.getStatus() == DeviceValidationReport.VALIDATION_NOT_STARTED) {
			TestLog
					.info("EHDD_013_getDSMCCDataForFurtherValidationReq notifyDeviceValidation() : VALIDATION_NOT_STARTED");
			resultStatus = false;
		} else if (report.getStatus() == DeviceValidationReport.VALIDATION_PASSED) {
			TestLog
					.info("EHDD_013_getDSMCCDataForFurtherValidationReq notifyDeviceValidation() : VALIDATION_PASSED");
			resultStatus = true;
			stall(0);
		}

	}

	public void unInit() {
		TestLog
				.info("EHDD_013_getDSMCCDataForFurtherValidationReq unInit() start");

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

		if (resultStatus) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

	
}
