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
 *  File Name               :   EHDD_009_connectOfEHDDInStandbyMode.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.eHDD;

import com.nds.core.pluggable.device.Device;
import com.nds.core.pluggable.device.DeviceConnectionListener;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.core.pluggable.device.DeviceStatus;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.PVRException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * </strong> <Strong><h1>connect extended hard disk with STB in standby mode</h1></Strong>
 * 
 * <strong>Steps:</strong>
 * <p>
 * <ol>
 * 
 * <li>create systemManager instance <br>
 * systemManager = SystemManager.getInstance()</li>
 * 
 * <li>Enable PVRMODE using API systemManager.enablePVRMode()</li>
 * 
 * <li>create deviceManager instance <br>
 * deviceManager = DeviceManager.getInstance()</li>
 * 
 * <li>if system is in normal mode then changing system operating mode into
 * standby</li>
 * 
 * <li>register connection listener using API <br>
 * deviceManager.addConnectionListener(this) wait for notification</li>
 * <Strong>
 * <li>Check device status in Call back</li></Strong>
 *</ol>
 *</p>
 */


/*
 * Test Case Description:
 * [Steps]-
 * 1)connect extended hard disk with STB in standby mode 
 * 2)get notification with Attached
 * Note: This is manual intervention
 */
public class EHDD_009_connectOfEHDDInStandbyMode extends TestCase implements
		DeviceConnectionListener {

	private DeviceManager deviceManager = null;
	private SystemManager systemManager = null;
	private boolean resultStatus;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("EHDD_009_connectOfEHDDInStandbyMode init() start");
		systemManager = SystemManager.getInstance();
		try {
			systemManager.enablePVRMode();
		} catch (PVRException e) {
			e.printStackTrace();
		}
		// get DeviceManager instance using getInstance() API
		deviceManager = DeviceManager.getInstance();

		// get SystemManager instance using getInstance() API

		return true;
	}

	public void execute() {
		TestLog.info("EHDD_009_connectOfEHDDInStandbyMode execute() start");

		try {
			// checking system is in normal mode or not
			if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
				TestLog
						.info("EHDD_009_connectOfEHDDInStandbyMode execute() Now STB in Normal Mode");

				// changing system operating mode into standby
				systemManager
						.setSTBOperatingMode(SystemManager.OPERATING_MODE_STANDBY);

				// checking system is in standby mode or not
				if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY) {
					TestLog
							.info("EHDD_009_connectOfEHDDInStandbyMode execute() Now STB in StandBy Mode");

					// show manual instruction to user
					showMessage("Please Attached Extended Hard Disk...");

					try {
						// Register to listen for device Connection
						deviceManager.addConnectionListener(this);
						TestLog.info("Please Attach Extended Hard Disk... in  TC9 waiting 10 sec");
						System.out.println("Please Attach Extended Hard Disk... in  TC9 waiting 10 sec");
						stall(eHDDSuite.STALL_TIME);
					} catch (IllegalArgumentException e) {
						TestLog
								.info("IllegalArgumentException in addConnectionListener() "
										+ e.getMessage());
					}

				} else {
					TestLog
							.info("EHDD_009_connectOfEHDDInStandbyMode execute() STB is not in Standby mode");
					resultStatus = false;
				}
			} else {
				TestLog
						.info("EHDD_009_connectOfEHDDInStandbyMode execute() STB is not in normal mode");
				
				resultStatus = false;
			}

		} catch (PersistentStoreException e) {
			TestLog.info("PersistentStoreException in setSTBOperatingMode() : "
					+ e.getExceptionID());
			resultStatus = false;
		} catch (InvalidParameterException e) {
			TestLog
					.info("InvalidParameterException in setSTBOperatingMode() : "
							+ e.getMessage());
			resultStatus = false;

		} catch (IllegalArgumentException e) {
			TestLog
					.info("IllegalArgumentException in addConnectionListener() : "
							+ e.getMessage());
			resultStatus = false;
		}
	}

	// get device status change notification
	public void deviceStatusChanged(Device device, int deviceStatus) {
		TestLog
				.info("EHDD_009_connectOfEHDDInStandbyMode deviceStatusChanged() Device Type : "
						+ device.getType() + " deviceStatus : " + deviceStatus);

		if ((deviceStatus == DeviceStatus.DEVICE_ATTACHED)
				&& (device.getType() == DeviceType.MASS_STORAGE)) {

			TestLog
					.info("EHDD_009_connectOfEHDDInStandbyMode deviceStatusChanged() DEVICE_ATTACHED");

			try {
				// checking system is in standby mode or not
				if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY) {
					TestLog
							.info("EHDD_009_connectOfEHDDInStandbyMode deviceStatusChanged() Now STB in StandBy Mode");

					// changing system operating mode into normal mode
					systemManager
							.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);

					// checking system is in normal mode or not
					if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {

						TestLog
								.info("EHDD_009_connectOfEHDDInStandbyMode deviceStatusChanged() Now STB in Normal Mode");

						resultStatus = true;
						stall(0);
					} else {
						TestLog
								.info("EHDD_009_connectOfEHDDInStandbyMode execute() STB is not in Normal mode");
						resultStatus = false;
					}
				} else {
					TestLog
							.info("EHDD_009_connectOfEHDDInStandbyMode execute() STB is not in StandBy mode");
					resultStatus = false;
				}

			} catch (PersistentStoreException e) {
				TestLog
						.info("PersistentStoreException in setSTBOperatingMode() : "
								+ e.getExceptionID());
				resultStatus = false;
			} catch (InvalidParameterException e) {
				TestLog
						.info("InvalidParameterException in setSTBOperatingMode() : "
								+ e.getMessage());
				resultStatus = false;

			} catch (IllegalArgumentException e) {
				TestLog
						.info("IllegalArgumentException in addConnectionListener() : "
								+ e.getMessage());
				resultStatus = false;
			}

		} else if ((deviceStatus == DeviceStatus.DEVICE_DETACHED)
				&& (device.getType() == DeviceType.MASS_STORAGE)) {
			TestLog
					.info("EHDD_009_connectOfEHDDInStandbyMode deviceStatusChanged() DEVICE_DETACHED");
			stall(eHDDSuite.STALL_ZERO);
		} else {
			resultStatus = false;
			stall(eHDDSuite.STALL_ZERO);
		}

	}

	public void unInit() {
		TestLog.info("EHDD_009_connectOfEHDDInStandbyMode unInit() start");

		try {
			systemManager
			.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
		} catch (InvalidParameterException e1) {
			e1.printStackTrace();
		} catch (PersistentStoreException e1) {
			e1.printStackTrace();
		}
		try {
			deviceManager.removeConnectionListener(this);
		} catch (IllegalArgumentException e) {
			TestLog
					.info("IllegalArgumentException in removeConnectionListener() "
							+ e.getMessage());
		}

		deviceManager = null;
		systemManager = null;

		if (resultStatus) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

}
