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
 *  File Name               :   EHDD_007_checkSizeOfEHDD.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.eHDD;

import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.Device;
import com.nds.core.pluggable.device.DeviceException;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.core.pluggable.device.StorageDevice;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;


/**
 * </strong> <Strong><h1>Test Suite to check size of extended hard disk only</h1></Strong>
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
 * <li>create storageDevice instance </li>
 * get size of Extended Hard Disk using getCapacity() API
 * <li>minimum size of HDD must be greater than 300gb</li>
  *</ol>
 *</p>
 */

/*
 * Test Case Description:
 * [Steps]-
 * 1)check size of extended hard disk only  
 */
public class EHDD_007_checkSizeOfEHDD extends TestCase {

	private DeviceList deviceList = null;
	private Device device = null;
	private StorageDevice storageDevice = null;
	private boolean resultStatus;
	private String className = "EHDD_007_checkSizeOfEHDD";

	public boolean init(String sequenceId, TestCaseParam param) {
		
	
		TestLog.info(className+" Init() Start");
		
		if(eHDDSuite.getVal())
		{
			deviceList = eHDDSuite.getDeviceList();
			if ((deviceList != null) && (deviceList.size() >= 0)) {
				// getting device using get() API
				device = (Device) deviceList.get(0);

				if ((device.getBusInformation().getType() == BusType.USB)
						&& (device.getType() == DeviceType.MASS_STORAGE)) {
					storageDevice = (StorageDevice) device;

					try {
						int deviceStatusVal = storageDevice.getStatus();
						TestLog
								.info(className+" execute() : Device Status is "
										+ deviceStatusVal);
					} catch (DeviceException e) {
						TestLog.info("DeviceException in getStatus() : "
								+ e.getExceptionID());
						resultStatus = false;
					}

					// get size of Extended Hard Disk using getCapacity() API
					long sizeEHDD = storageDevice.getCapacity();

					if (sizeEHDD >= eHDDSuite.HDD_MIN_SIZE) {
						resultStatus = true;
					} else {
						resultStatus = false;
					}

					TestLog
							.info(className+" Init() : Device Size is "
									+ sizeEHDD);
				} else {
					TestLog
							.info(className+" Init() : Device is not either USB or MASS_STORAGE");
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
		TestLog.info(className+" unInit() start");
		device = null;
		

		if (resultStatus) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

	
}
