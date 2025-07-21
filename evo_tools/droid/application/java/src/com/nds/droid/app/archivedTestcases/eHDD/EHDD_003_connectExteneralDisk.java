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
 *  File Name               :   EHDD_003_connectExteneralDisk.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.eHDD;

import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.Device;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * </strong> <Strong><h1>Test Suite to check STB is in PVR mode or not</h1></Strong>
 * 
 * <strong>Steps:</strong>
 * <p>
 * <ol>
 * <li><h1>Check TRUE value for the API eHDDSuite.getVal() from SUITE</h1>
 * get deviceList from API eHDDSuite.getDeviceList()
 * <li> get Device object from the device list using API deviceList.get(0) </li>
 *
 * <li> Check BUS Information and BUS type are USB and MASS_STORAGE using API </li>
 * device.getBusInformation().getType() and device.getType()
  *</ol>
 *</p>
 */




/*
 * Test Case Description:
 * [Steps]-
 * 1)Attached extended hard disk 
 * 2)check it connected or not
 Note:- This requires manual intervention
 */
public class EHDD_003_connectExteneralDisk extends TestCase {

	private DeviceList deviceList = null;
	private Device device = null;
	private boolean resultStatus;
	private String className = "EHDD_003_connectExteneralDisk";

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(className + " Init() Start");

		if (eHDDSuite.getVal()) {
			deviceList = eHDDSuite.getDeviceList();
			if ((deviceList != null) && (deviceList.size() >= 0)) {
				// getting device using get() API
				device = (Device) deviceList.get(0);
				if ((device.getBusInformation().getType() == BusType.USB)
						&& (device.getType() == DeviceType.MASS_STORAGE)) {

					TestLog.info(className
							+ " init(): Device Attached Success ");
					resultStatus = true;

				}
			}
		}
		return true;
	}

	public void execute() {

		TestLog.info("Inside execute");

	}

	public void unInit() {
		TestLog.info(className + " unInit() start");
		device = null;

		if (resultStatus) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

}
