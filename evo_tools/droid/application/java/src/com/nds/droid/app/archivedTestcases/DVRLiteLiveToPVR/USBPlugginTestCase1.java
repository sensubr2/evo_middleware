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
 *  File Name           :  USBPlugginTestCase1.java
 *  Author              :  Anoop Samar
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.DVRLiteLiveToPVR;

import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.Device;
import com.nds.core.pluggable.device.DeviceConnectionListener;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.core.pluggable.device.DeviceStatus;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/*TC Description - User connects a Non-Mass Storage device*/
public class USBPlugginTestCase1 extends TestCase {

	private Device device = null;

	private DeviceConnectionListenerImpl connectionListener = new DeviceConnectionListenerImpl();

	private DeviceManager devManager = DeviceManager.getInstance();

	boolean testCasePassed = false;

	public boolean init(String Id, TestCaseParam param) {
			
		boolean ret = true;
		
		try {
			TestLog.debug(" Registering the device connection listener ");
			devManager.addConnectionListener(connectionListener);
		} catch (IllegalArgumentException e) {
			TestLog
					.debug(" [init()] Exception IllegalArgumentException thrown by addConnectionListener()");
			e.printStackTrace();
			testCasePassed = false;
			ret = false;
		}		
		showMessage(" Please connect the a Non Mass Storgae device ");
		return ret;
	} 

	public void execute() {
		stall(90000);
	}

	private class DeviceConnectionListenerImpl implements
			DeviceConnectionListener {
		public void deviceStatusChanged(Device dev, int devStatus) {
			device = dev;
			if (devStatus == DeviceStatus.DEVICE_ATTACHED) {
				TestLog.debug(" Got device attach notification ");
				if (device.getBusInformation().getType() == BusType.USB) {
					TestLog.debug(" Device bus type is USB ");
					if (device.getType() != DeviceType.MASS_STORAGE) {
						TestLog.debug(" Device type is Non MASS_STORAGE device");
						testCasePassed = true;
					}
				}
			}
		}
	}

	public void unInit() {

		try {
			TestLog.debug(" Deregistering the device connection listener ");
			devManager.removeConnectionListener(connectionListener);
		} catch (IllegalArgumentException e) {
			TestLog
					.debug(" [unInit()] Exception IllegalArgumentException thrown by removeConnectionListener()");
			e.printStackTrace();
			testCasePassed = false;
		}
		if (testCasePassed == true) {
			TestLog.debug(" USBPlugginTestCase1 : PASSED ");
			setResult(PASS);
		} else {
			TestLog.debug(" USBPlugginTestCase1 : FAILED ");
			setResult(FAIL);
		}
	}
}
