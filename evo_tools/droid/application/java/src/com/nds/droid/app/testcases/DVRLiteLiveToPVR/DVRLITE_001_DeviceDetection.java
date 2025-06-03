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
 *  File Name           :  DVRLITE_001_DeviceDetection.java
 *  Author              :  Vikash Shah
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.DVRLiteLiveToPVR;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.Device;
import com.nds.core.pluggable.device.DeviceConnectionListener;
import com.nds.core.pluggable.device.DeviceFilter;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.core.pluggable.device.DeviceStatus;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/*TC Description - User connects a Mass Storage device (USB)*/
public class DVRLITE_001_DeviceDetection extends TestCase implements DeviceConnectionListener{

	private String TC = "DVRLITE_001_DeviceDetection, ";
	
	private Device device = null;

	private DeviceList deviceList = null;

	private DeviceFilter filter = new DeviceFilter();

	private DeviceManager devManager = DeviceManager.getInstance();

	private boolean testCasePassed = false;

	public boolean init(String Id, TestCaseParam param) {
		boolean ret = true;

		filter.setBusType(BusType.USB);
		filter.setDeviceType(DeviceType.MASS_STORAGE);

		try {
			deviceList = devManager.getDeviceList(filter);
		} catch (ObjectNotCreatedException e) {
			TestLog
					.debug(TC + " [init()] Exception ObjectNotCreatedException thrown by addConnectionListener()");
			e.printStackTrace();
			ret = false;
		}
		TestLog.debug(TC + " Device list size is " + deviceList.size());

		if (deviceList.size() == 0) {
			showMessage(" Please connect the device ");
			try {
				TestLog.debug(TC + " Registering the device connection listener ");
				devManager.addConnectionListener(this);				
			} catch (IllegalArgumentException e) {
				TestLog
						.debug(TC + " [init()] Exception IllegalArgumentException thrown by addConnectionListener()");
				e.printStackTrace();
				ret = false;
			}

		} else {
			showMessage(" Device is already connected ");
			device = (Device) deviceList.get(DVRLITESuite.INDEX);
			if ((device.getBusInformation().getType() == BusType.USB)
					&& (device.getType() == DeviceType.MASS_STORAGE)) {
				testCasePassed = true;
				ret = false;
			}
		}
		System.out.println("ret" +ret);
		return ret;
	}

	public void execute() {
		System.out.println("Inside Execute");
		/*
		 * Wait for Device Attach Notification.
		 */
		stall(30000);

	}

		public void deviceStatusChanged(Device dev, int devStatus) {
			device = dev;
			if (devStatus == DeviceStatus.DEVICE_ATTACHED) {
				TestLog.debug(TC + " Got device attach notification ");
				if (device.getBusInformation().getType() == BusType.USB) {
					TestLog.debug(TC + " Device bus type is USB ");
					if (device.getType() == DeviceType.MASS_STORAGE) {
						TestLog.debug(TC + " Device type is MASS_STORAGE ");
						testCasePassed = true;
					}
				}
			}
		}

	public void unInit() {

		try {
			TestLog.debug(TC + " Deregistering the device connection listener ");
			devManager.removeConnectionListener(this);
		} catch (IllegalArgumentException e) {
			TestLog
					.debug(TC + " [unInit()] Exception IllegalArgumentException thrown by removeConnectionListener()");
			e.printStackTrace();
			testCasePassed = false;
		}
		if (testCasePassed == true) {
			TestLog.debug(TC + " DVRLITE_001_DeviceDetection : PASSED ");
			setResult(PASS);
		} else {
			TestLog.debug(TC + " DVRLITE_001_DeviceDetection : FAILED ");
			setResult(FAIL);
		}
	}
}
