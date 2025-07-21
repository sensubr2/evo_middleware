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
 *  File Name           :  DVRLITE_005_DeviceCapacity.java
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
import com.nds.core.pluggable.device.StorageDevice;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.ClientProfile;

/*TC Description - Get storage device capacity */
public class DVRLITE_005_DeviceCapacity extends TestCase {

	private String TC = "DVRLITE_005_DeviceCapacity, ";
	
	private StorageDevice storageDevice = null;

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

		if (deviceList.size() != 0) {
			storageDevice = (StorageDevice) deviceList.get(DVRLITESuite.INDEX);

		} else {
			TestLog.debug(TC + " MASS_STORAGE device is not connected ");
			ret = false;
		}
		return ret;
	}

	public void execute() {
		long deviceCapacity = storageDevice.getCapacity();
		long configuredCapacity = ClientProfile.getInstance()
				.getClientMinStorageDeviceCapacity();
		TestLog.debug(TC + "Device capacity is = " + deviceCapacity);
		TestLog.debug(TC + "Device configured capacity is = " + configuredCapacity);

		if (deviceCapacity < configuredCapacity) {
			TestLog.debug(TC + "Device apacity is NOT OK ");
			testCasePassed = false;
		} else {
			testCasePassed = true;
		}
	}

	public void unInit() {

		if (testCasePassed == true) {
			TestLog.debug(TC + " DVRLITE_005_DeviceCapacity : PASSED ");
			setResult(PASS);
		} else {
			TestLog.debug(TC + " DVRLITE_005_DeviceCapacity : FAILED ");
			setResult(FAIL);
		}
	}
}
