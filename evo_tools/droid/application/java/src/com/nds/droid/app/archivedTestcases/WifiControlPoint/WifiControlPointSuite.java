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
 *  Task/Module Name        :   com.nds.droid.app.testcases.WifiControlPoint
 *  File Name               :   WifiControlPointSuite.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.WifiControlPoint;

import com.nds.core.pluggable.device.Device;
import com.nds.core.pluggable.device.DeviceConnectionListener;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.core.pluggable.device.DeviceStatus;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.core.pluggable.device.WifiDevice;
import com.nds.core.wifi.WifiAccessPointList;
import com.nds.core.wifi.WifiAccessPoint;
import com.nds.core.wifi.WifiException;
import com.nds.core.wifi.WifiManager;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* 1. getting DeviceManager instance 
 * 2. getting WifiManager instance 
 * 3. registered listener for deciveManager 
 * 4. get notification of device attachment and device Type is WIFI 
 * 5. configure the device in WifiManager instance 
 */

public class WifiControlPointSuite extends Suite implements
		DeviceConnectionListener {

	public static DeviceManager deviceManager;
	public static WifiManager wifiManager;
	public static WifiDevice wifiDevice;
	private final int DEVICE_NOTIFICATION_WAIT_TIME_IN_SEC = 15000;
	public static final int CLEAR_WAIT_TIME_IN_SEC = 0;
	public static final int WAIT_TIME_SHOW_MESSAGE = 1000;
	public static final int EXTRA_SCAN_TIME = 1000;
	

	public void init(TestCaseParam param) {
		TestLog.info("WifiControlPointSuite : init() start");

		/* getting DeviceManager instance using getInstance()API */
		deviceManager = DeviceManager.getInstance();

		/* getting WifiManager instance using getInstance()API */
		wifiManager = WifiManager.getInstance();
		try {

			/* registering deviceManager using addConnectionListener()API */
			deviceManager.addConnectionListener(this);

			/*
			 * waiting for some second to get device status notification using
			 * stall()
			 */
			stall(DEVICE_NOTIFICATION_WAIT_TIME_IN_SEC);
		} catch (IllegalArgumentException e) {
			TestLog
					.info("IllegalArgumentException in addConnectionListener()-->"
							+ e.getMessage());
		}

	}

	public void deviceStatusChanged(Device device, int deviceStatus) {
		TestLog
				.info("WifiControlPointSuite : deviceStatusChanged deviceStatus is:"
						+ deviceStatus
						+ " and device type is:"
						+ device.getType());
		if ((deviceStatus == DeviceStatus.DEVICE_ATTACHED)
				&& (device.getType() == DeviceType.WIFI)) {

			TestLog.info("Device Status is ATTACHED and Device Type is WIFI ");

			/* Type-Casting from Device instance into WifiDevice instance */
			wifiDevice = (WifiDevice) device;

			/*
			 * Configuring device in wifiManager instance using
			 * configureDevice()API
			 */
			try {

				wifiManager.configureDevice(wifiDevice,
						WifiDevice.WIFI_OPERATING_MODE_MANAGED, null);

				TestLog
						.info("WifiControlPointSuite : deviceStatusChanged : Wifi Device has configured");

			} catch (IllegalArgumentException e) {
				TestLog.info("IllegalArgumentException in configureDevice()-->"
						+ e.getMessage());

			} catch (WifiException e) {
				TestLog.info("WifiException in configureDevice()-->"
						+ e.getExceptionID());

			} catch (NullPointerException e) {
				TestLog.info("NullPointerException in configureDevice()-->"
						+ e.getMessage());

			}

		} else {
			TestLog
					.debug("WifiControlPointSuite : deviceStatusChanged : Either device is not attached nor it's not type of WIFI");

		}
		stall(CLEAR_WAIT_TIME_IN_SEC);
	}

	public static  void printAllScannedWifiSsid(WifiAccessPointList list){
		if(list != null){
			for (int index = 0; index < list.size(); index++) {
				TestLog.info("WifiControlPoints are : "+index + " : "+ ((WifiAccessPoint) list.elementAt(index)).getName());
			}
		}
	}
	
	public void unInit() {
		TestLog.info("WifiControlPointSuite : uninit() start");

		/* deregistering deviceManager using removeConnectionListener()API */
		deviceManager.removeConnectionListener(this);

		wifiManager = null;
		deviceManager = null;
		wifiDevice = null;
	}

}
