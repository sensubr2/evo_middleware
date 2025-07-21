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
 *  File Name           :  DVRLITE_007_NonXTVMode.java
 *  Author              :  Vikash Shah
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.DVRLiteLiveToPVR;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.DeviceException;
import com.nds.core.pluggable.device.DeviceFilter;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.core.pluggable.device.DeviceMode;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.core.pluggable.device.StorageDevice;
import com.nds.core.pluggable.device.StorageDeviceStatusListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/*TC Description - User doesn't set the storage device mode as XTV */
public class DVRLITE_007_NonXTVMode extends TestCase implements StorageDeviceStatusListener{

	private String TC = "DVRLITE_007_NonXTVMode, ";
	
	private StorageDevice storageDevice = null;

	private DeviceFilter filter = new DeviceFilter();

	private boolean testCasePassed = true;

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
			try {
				TestLog
						.debug(TC + " Registering the storage device status listener ");
				storageDevice.addStatusListener(this);
			} catch (IllegalArgumentException e) {
				TestLog
						.debug(TC + " [init()] Exception IllegalArgumentException thrown by addStatusListener()");
				e.printStackTrace();
				testCasePassed = false;
				ret = false;
			}
		} else {
			TestLog.debug(TC + " MASS_STORAGE device is not connected ");
			testCasePassed = false;
			ret = false;
		}
		return ret;
	}

	public void execute() {
		try {
			storageDevice.setMode(DeviceMode.NONE, true);
			/*
			 * Wait for Device Mode to change.
			 */
			stall(10000);
		} catch (IllegalArgumentException e) {
			TestLog
					.debug(TC + " [init()] Exception IllegalArgumentException thrown by setMode()");
			e.printStackTrace();
			testCasePassed = false;
		} catch (DeviceException e) {
			TestLog
					.debug(TC + " [init()] Exception DeviceException thrown by setMode()");
			e.printStackTrace();
			testCasePassed = true;
		}
	}

	public void unInit() {

		try {
			TestLog.debug(TC + " Deregistering the storage device status listener ");
			storageDevice.removeStatusListener(this);
		} catch (IllegalArgumentException e) {
			TestLog
					.debug(TC + " [unInit()] Exception IllegalArgumentException thrown by removeStatusListener()");
			e.printStackTrace();
			testCasePassed = false;
		}
		if (testCasePassed == true) {
			TestLog.debug(TC + " DVRLITE_007_NonXTVMode : PASSED ");
			setResult(PASS);
		} else {
			TestLog.debug(TC + " DVRLITE_007_NonXTVMode : FAILED ");
			setResult(FAIL);
		}
	}

	public void storageDeviceStatusChanged(StorageDevice storageDevice,
			int storageDeviceStatus) {
		TestLog.debug(TC + " Got storage device status notification ");
		testCasePassed = false;
		
	}
}
