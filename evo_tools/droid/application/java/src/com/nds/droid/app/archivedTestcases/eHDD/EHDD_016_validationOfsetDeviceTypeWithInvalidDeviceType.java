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
 *  File Name               :   EHDD_016_validationOfsetDeviceTypeWithInvalidDeviceType.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.eHDD;

import com.nds.core.pluggable.device.DeviceFilter;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * <Strong><h1>prerequisites :: Connect the HDD when it prompts on Screen</h1>
 * </strong> <Strong><h1>validation Of setDeviceType() by passing Invalid device type </h1></Strong>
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
 * <li>set filter to UNKNOWN using API
 * filter.setDeviceType(eHDDSuite.DEVICE_TYPE_UNKNOWN)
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
 * 1)validation Of setDeviceType() by passing Invalid device type 
 */
public class EHDD_016_validationOfsetDeviceTypeWithInvalidDeviceType extends
		TestCase {
	private DeviceFilter filter = null;
	private boolean resultStatus;
	DeviceManager deviceManager = null;
	private  DeviceList deviceList = null;


	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("EHDD_016_validationOfsetDeviceTypeWithInvalidDeviceType init() start");

		deviceManager = DeviceManager.getInstance();

		// creating DeviceFilter object using new operator.
		filter = new DeviceFilter();
		filter.setDeviceType(eHDDSuite.DEVICE_TYPE_UNKNOWN);
		return true;
	}

	public void execute() {
		TestLog
				.info("EHDD_016_validationOfsetDeviceTypeWithInvalidDeviceType execute() start");

		try {
			deviceList = deviceManager.getDeviceList(filter);
			TestLog.info("TestLog.info deviceList Size ::"+deviceList.size());
			resultStatus = false;
		} catch (Exception e) {
			TestLog.info("Exception in setDeviceType() : " + e.getMessage());
			resultStatus = true;
		}
		
	}

	public void unInit() {
		TestLog
				.info("EHDD_016_validationOfsetDeviceTypeWithInvalidDeviceType unInit() start");

		filter = null;
		deviceManager = null;

		if (resultStatus) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

}
