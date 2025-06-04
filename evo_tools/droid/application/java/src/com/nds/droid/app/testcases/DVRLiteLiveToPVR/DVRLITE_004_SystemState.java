/* ***************************************************************************
 *  Created on Aug 9, 2009
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  DVRLiteLiveToPVR
 *  File Name           :  DVRLITE_004_SystemState.java
 *  Author              :  Vikash Shah
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.DVRLiteLiveToPVR;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.DeviceFilter;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemState;

/*TC Description - Get current system state */
public class DVRLITE_004_SystemState extends TestCase {

	private String TC = "DVRLITE_004_SystemState, ";
	
	private DeviceFilter filter = new DeviceFilter();

	private boolean testCasePassed = false;

	public boolean init(String Id, TestCaseParam param) {
		boolean ret = true;
		
		filter.setBusType(BusType.USB);
		filter.setDeviceType(DeviceType.MASS_STORAGE);
		DeviceList deviceList = null;
		try {
			deviceList = DeviceManager.getInstance().getDeviceList(filter);
		} catch (ObjectNotCreatedException e) {
			TestLog
					.debug(TC + " [init()] Exception ObjectNotCreatedException thrown by addConnectionListener()");
			e.printStackTrace();
			ret = false;
		}
		TestLog.debug(TC + "Device List size is" + deviceList.size());

		if (deviceList.size() == 0) {

			TestLog.debug(TC + " MASS_STORAGE device is not connected ");
			ret = false;
		}
		return ret;
	}

	public void execute() {
		int systemState = SystemState.NONE;

		systemState = SystemManager.getInstance().getSystemState();
		TestLog.debug(TC + " Current system state is " + systemState);

		if (systemState == SystemState.PVR_MODE) {
			testCasePassed = true;
		}
	}

	public void unInit() {

		if (testCasePassed == true) {
			TestLog.debug(TC + " DVRLITE_004_SystemState : PASSED ");
			setResult(PASS);
		} else {
			TestLog.debug(TC + " DVRLITE_004_SystemState : FAILED ");
			setResult(FAIL);
		}
	}
}
