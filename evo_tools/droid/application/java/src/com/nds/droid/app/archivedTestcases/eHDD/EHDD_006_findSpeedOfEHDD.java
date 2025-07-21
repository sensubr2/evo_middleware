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
 *  File Name               :   EHDD_006_findSpeedOfEHDD.java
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
import com.nds.core.pluggable.device.USBBusSpeed;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * </strong> <Strong><h1>Test Suite to check extended hard disk speed</h1></Strong>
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
 * get BusInforamtion using API (USBBusInformation) device.getBusInformation()
 * 
  *</ol>
 *</p>
 */




/*
 * Test Case Description:
 * [Steps]-
 * 1)check extended hard disk speed  
 */
public class EHDD_006_findSpeedOfEHDD extends TestCase{

	private DeviceList deviceList = null;
	private Device device = null;
	private USBBusInformation USBBusInformationObj = null;
	private boolean resultStatus;
	private String className = "EHDD_006_findSpeedOfEHDD";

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

					USBBusInformationObj = (USBBusInformation) device
							.getBusInformation();

					// get bus speed using getBusSpeed() API
					long speed = USBBusInformationObj.getBusSpeed();

					// compare Bus speed is HIGH or not
					if (speed == USBBusSpeed.HIGH) {

						resultStatus = true;
					} else {

						resultStatus = false;
					}

					TestLog
							.info(className+" execute() : Device speed is "
									+ speed);
				} else {
					TestLog
							.info(className+" execute() : Device is not either USB or MASS_STORAGE");
					resultStatus = false;
				}

			}
		}
		return true;
	}

	public void execute() {
		TestLog.info(className+" execute() start");
		
			
	}

	public void unInit() {
		TestLog.info(className + " unInit() start");
		device = null;
		USBBusInformationObj = null;

		if (resultStatus) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}
	

}
