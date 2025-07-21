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
 *  File Name           :  USBPlugginTestCase7.java
 *  Author              :  Anoop Samar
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
import com.nds.core.pluggable.device.StorageDeviceStatus;
import com.nds.core.pluggable.device.StorageDeviceStatusListener;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.droid.SelfEventPoster;
import com.nds.epg.droid.SelfPostDVRLiteEvents;

/*TC Description - User formats the storage device and some error occurs in formating process */
public class USBPlugginTestCase7 extends TestCase {

	private TestCaseParam tcp = null;

	private StorageDevice storageDevice = null;

	private StorageDeviceStatusListenerImpl statusListener = new StorageDeviceStatusListenerImpl();

	private SelfEventPoster selfPostEvent = new SelfEventPoster();

	private DeviceFilter filter = new DeviceFilter();

	private boolean testCasePassed = false;

	public boolean init(String Id, TestCaseParam param) {
		tcp = param;
		boolean ret = true;

		filter.setBusType(BusType.USB);
		filter.setDeviceType(DeviceType.MASS_STORAGE);
		DeviceList deviceList = null;
		try {
			deviceList = DeviceManager.getInstance().getDeviceList(filter);
		} catch (ObjectNotCreatedException e) {
			TestLog
					.debug(" [init()] Exception IllegalArgumentException thrown by addConnectionListener()");
			e.printStackTrace();
			ret = false;
		}
		TestLog.debug("Device List size is" + deviceList.size());

		if (deviceList.size() != 0) {
			storageDevice = (StorageDevice) deviceList.get(ParameterExtractor
					.getIntParamValue(tcp, "INDEX"));
			try {
				TestLog
						.debug(" Registering the storage device status listener ");
				storageDevice.addStatusListener(statusListener);
			} catch (IllegalArgumentException e) {
				TestLog
						.debug(" [init()] Exception IllegalArgumentException thrown by addStatusListener()");
				e.printStackTrace();
				ret = false;
			}
		} else {
			TestLog.debug(" MASS_STORAGE device is not connected ");
			ret = false;
		}
		return ret;
	}

	public void execute() {

		TestLog.debug(" Posting the FORMAT_ERROR_OCCURED event ");
		selfPostEvent
				.post(SelfPostDVRLiteEvents.SELF_POST_DVR_LITE_EVENT_FORMAT_ERROR_OCCURED);
		TestLog.debug(" FORMAT_ERROR_OCCURED event posted ");

		stall(30000);
	}

	private class StorageDeviceStatusListenerImpl implements
			StorageDeviceStatusListener {
		public void storageDeviceStatusChanged(StorageDevice storageDev,
				int devStatus) {

			storageDevice = storageDev;
			TestLog.debug(" Got storage device status notification ");
			TestLog.debug(" Storage device status is " + devStatus);
			if (devStatus == StorageDeviceStatus.STORAGE_DEVICE_FORMAT_FAIL) {
				testCasePassed = true;
			} else {
				testCasePassed = false;
			}
		}
	}

	public void unInit() {

		try {
			TestLog.debug(" Deregistering the storage device status listener ");
			storageDevice.removeStatusListener(statusListener);
		} catch (IllegalArgumentException e) {
			TestLog
					.debug(" [unInit()] Exception IllegalArgumentException thrown by removeStatusListener()");
			e.printStackTrace();
			testCasePassed = false;
		}
		if (testCasePassed == true) {
			TestLog.debug(" USBPlugginTestCase7 : PASSED ");
			setResult(PASS);
		} else {
			TestLog.debug(" USBPlugginTestCase7 : FAILED ");
			setResult(FAIL);
		}
	}
}
