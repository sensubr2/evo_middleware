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
 *  File Name               :   EHDD_017_validationOfgetDeviceListWithInvalidDeviceFilter.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.eHDD;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.DeviceFilter;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.core.pluggable.device.DeviceType;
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
 * filter.setBusType(BusType.USB)
 * <li>set filter to UNKNOWN using API
 * filter.setDeviceType(DeviceType.CDC)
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
 * 1)validation Of getDeviceList() by passing Invalid DeviceFilter object as null 
 */
public class EHDD_017_validationOfgetDeviceListWithInvalidDeviceFilter extends
		TestCase {
	private DeviceFilter filter = null;
	private DeviceManager deviceManager = null;
	private boolean resultStatus;
	private String className = "EHDD_012_getAllInfoOfEHDDAndPrint";
	private DeviceList deviceList = null;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info(className+ " init() start");

		// get DeviceManager instance using getInstance() API
		
		deviceManager = DeviceManager.getInstance();
		
		filter = new DeviceFilter();
		filter.setBusType(BusType.USB);
		filter.setDeviceType(DeviceType.CDC);

		return true;
	}

	public void execute() {
		TestLog
				.info(className+ " execute() start");
		resultStatus = true;
		try {
			
			TestLog.info(className+ "getBusType::"+filter.getBusType());
			deviceList.destroy();
			deviceList = deviceManager.getDeviceList(filter);
			TestLog
			.info(className+" execute() : Device list size is "
					+ deviceList.size());
			resultStatus = false;
		} catch (ObjectNotCreatedException e) {
			TestLog.info(className+ "ObjectNotCreatedException in getDeviceList() : "
					+ e.getMessage());
		} catch (Exception e) {
			TestLog.info(className+ "Exception in getDeviceList() : " + e.getMessage());
		}
	}

	public void unInit() {
		TestLog
				.info(className+ " unInit() start");

		filter = null;
		deviceManager = null;

		if (resultStatus) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

}
