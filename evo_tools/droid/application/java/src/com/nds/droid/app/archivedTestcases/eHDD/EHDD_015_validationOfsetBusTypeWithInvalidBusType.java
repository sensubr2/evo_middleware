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
 *  File Name               :   EHDD_015_validationOfsetBusTypeWithInvalidBusType.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.eHDD;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.Device;
import com.nds.core.pluggable.device.DeviceFilter;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
/**
 * <Strong><h1>prerequisites :: Connect the HDD when it prompts on Screen</h1>
 * </strong> <Strong><h1>Test Suite to get the device list using filter for
 * USB2.0 and Mass Storage</h1></Strong>
 * 
 * <strong>Steps:</strong>
 * <p>
 * <ol>
 * <li>create systemManager instance <br>
 * systemManager = SystemManager.getInstance()</li>
 *  
 * <li>create deviceManager instance <br>
 * deviceManager = DeviceManager.getInstance()</li>
 * 
 * <li>create filter instance <br>
 * filter = new DeviceFilter()</li>
 * 
 * <li>set filter to SATA using API
 * filter.setBusType(BusType.SATA);
 * 
 * <Strong><li>Getting deviceList in call back in deviceStatusChanged using API
 * deviceManager.getDeviceList(filter)</li></Strong>
 * 
 * <li>Getting Device from deviceList using API device = (Device)
 * deviceList.get(0)</li>
 * 
 * 
 * <br>
 * 
 *</ol>
 *</p>
 * 
 */
/*
 * Test Case Description:
 * [Steps]-
 * 1)validation Of setBusType() by passing Invalid BusType 
 */
public class EHDD_015_validationOfsetBusTypeWithInvalidBusType extends TestCase {
	private DeviceFilter filter = null;
	private boolean resultStatus;
	private String className = "EHDD_015_validationOfsetBusTypeWithInvalidBusType";
	DeviceManager deviceManager = null;
	private DeviceList deviceList = null;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info(className +" init() start");
		deviceManager = DeviceManager.getInstance();

		// creating DeviceFilter object using new operator.
		filter = new DeviceFilter();
		filter.setBusType(BusType.SATA);

		return true;
	}

	public void execute() {
		TestLog.info(className + " execute() start");

		try {
			deviceManager.getDeviceList(filter);
			deviceList = deviceManager.getDeviceList(filter);
			TestLog.info(className + " execute() : Device list size is "
					+ deviceList.size());
			resultStatus = false;
		} catch (ObjectNotCreatedException e) {
			TestLog.info(className
					+ "ObjectNotCreatedException in getDeviceList() : "
					+ e.getMessage());
			resultStatus = false;
		} catch (Exception e) {
			TestLog.info(className + "Exception in getDeviceList() : "
					+ e.getMessage());
			resultStatus = true;
		}
	}

	public void unInit() {
		TestLog.info(className + " unInit() start");

		filter = null;

		if (resultStatus) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

}
