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
 *  File Name               :   EHDD_012_getAllInfoOfEHDDAndPrint.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.eHDD;

import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.Device;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.core.pluggable.device.USBBusInformation;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;


/**
 * </strong> <Strong><h1>Test Suite to get all USB Information of External Disk and print like product Id,etc</h1></Strong>
 * 
 * <strong>Steps:</strong>
 * <p>
 * <ol>
 * <li><h1>Check TRUE value for the API eHDDSuite.getVal() from SUITE</h1>
 * get deviceList from API eHDDSuite.getDeviceList()
 * <li> get Device object from the device list using API deviceList.get(0) </li>
 * systemManager = SystemManager.getInstance()</li>
 * <li> Check BUS Information and BUS type are USB and MASS_STORAGE using API </li>
 * device.getBusInformation().getType() and device.getType()
 * <li>create USBBusInformation instance </li>
 * get all the info in uSBBusInformationObj object
 * 
  *</ol>
 *</p>
 */

/*
 * Test Case Description:
 * [Steps]-
 * 1)get all USB Information of External Disk and print like product Id,etc 
 * 
 */
public class EHDD_012_getAllInfoOfEHDDAndPrint extends TestCase {

	private DeviceList deviceList = null;
	private Device device = null;
	private USBBusInformation uSBBusInformationObj = null;
	private boolean resultStatus;
	private String className = "EHDD_012_getAllInfoOfEHDDAndPrint";

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info(className + " Init() Start");

		if (eHDDSuite.getVal()) {
			deviceList = eHDDSuite.getDeviceList();
			if ((deviceList != null) && (deviceList.size() > 0)) {
				
				device = (Device) deviceList.get(0);
				if ((device.getBusInformation().getType() == BusType.USB)
						&& (device.getType() == DeviceType.MASS_STORAGE)) {

				uSBBusInformationObj = (USBBusInformation) device
						.getBusInformation();
				

				String deviceName = uSBBusInformationObj.getDeviceName();
				TestLog
						.info("EHDD_012_getAllInfoOfEHDDAndPrint execute() : Device Name is "
								+ deviceName);

				String productName = uSBBusInformationObj.getProductName();
				TestLog
						.info("EHDD_012_getAllInfoOfEHDDAndPrint execute() : Product Name is "
								+ productName);

				String vendorName = uSBBusInformationObj.getVendorName();
				TestLog
						.info("EHDD_012_getAllInfoOfEHDDAndPrint execute() : Vendor Name is "
								+ vendorName);

				String serialNumber = uSBBusInformationObj.getSerialNumber();
				TestLog
						.info("EHDD_012_getAllInfoOfEHDDAndPrint execute() : Serial Number is "
								+ serialNumber);

				int vendorId = uSBBusInformationObj.getVendorId();
				TestLog
						.info("EHDD_012_getAllInfoOfEHDDAndPrint execute() : Vendor Id is "
								+ vendorId);

				int productId = uSBBusInformationObj.getProductId();
				TestLog
						.info("EHDD_012_getAllInfoOfEHDDAndPrint execute() : Product Id is "
								+ productId);

				int deviceClass = uSBBusInformationObj.getDeviceClass();
				TestLog
						.info("EHDD_012_getAllInfoOfEHDDAndPrint execute() : Device Class is "
								+ deviceClass);

				int subClass = uSBBusInformationObj.getSubClass();
				TestLog
						.info("EHDD_012_getAllInfoOfEHDDAndPrint execute() : Sub Class is "
								+ subClass);

				int deviceProtocol = uSBBusInformationObj.getProtocol();
				TestLog
						.info("EHDD_012_getAllInfoOfEHDDAndPrint execute() : Device Protocol is "
								+ deviceProtocol);

				int busSpeed = uSBBusInformationObj.getBusSpeed();
				TestLog
						.info("EHDD_012_getAllInfoOfEHDDAndPrint execute() : Bus Speed is "
								+ busSpeed);

				resultStatus = false;

			}

		}
		}
		return true;
	}

	public void execute() {
		TestLog.info(className + " execute() start");

	}

	public void unInit() {
		TestLog.info(className + " unInit() start");

		device = null;
		uSBBusInformationObj = null;

		if (resultStatus) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

}


