/*****************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            : MHC_DROID        
 *  Task/Module Name   		: com.nds.droid.app.testcases.MrdvrBrowseContent    	  
 * 	File Name  				: MrdvrBrowseContentSuite.java             
 * 	Author  				: sunilh                 
 *   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.MrdvrBrowseContent;

import com.nds.core.dlna.DLNADevice;
import com.nds.core.dlna.DLNADeviceHandler;
import com.nds.core.dlna.DLNADeviceList;
import com.nds.core.dlna.DLNADeviceUpdateEvent;
import com.nds.core.dlna.DLNADeviceUpdateListener;
import com.nds.core.dlna.DLNAException;
import com.nds.core.dlna.DLNAManager;
import com.nds.core.dlna.DeviceDiscoveryStatus;
import com.nds.core.dlna.DeviceDiscoveryStatusListener;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

public class MrdvrBrowseContentSuite extends Suite implements
		DLNADeviceUpdateListener, TimerListener, DeviceDiscoveryStatusListener {

	private DLNAManager dlnaManager;
	private DLNADeviceHandler dlnaDeviceHandler;
	public static DLNADeviceList dlnaDeviceList;
	private DLNADevice dLNADevice;
	private boolean deviceGot;
	public static DLNADevice dlnaDeviceToBrowse;
	TimerManager timerManager = TimerManager.getInstace();

	/**
	 * discovery device type
	 * */
	public static int discoverDeviceType = DLNADeviceHandler.DISCOVERY_DEVICE_TYPE_DMS;

	/**
	 * discovery device filter type
	 * */
	public static int discoverFilterType = DLNADeviceHandler.DISCOVERY_DEVICE_FILTER_MRDVR;
	/**
	 * 
	 * duration for device discovery
	 * */
	private static int WATING_TIME_FOR_DEVICE_DISCOVERY = 2 * 60 * 1000;

	/**
	 * duration for browse response
	 * */
	public static int WAITING_DURATION_FOR_BROWSE_RESPONE = 2 * 60 * 1000;

	/**
	 * clear waiting time
	 * */
	public static int CLEAR_WAITING_TIME = 0;

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.droid.framework.testapp.Suite#init(com.nds.droid.framework.testapp
	 * .TestCaseParam)
	 */
	public void init(TestCaseParam param) {

		TestLog.info("Suite:MrdvrBrowseContentSuite  method:init() started");

		TestLog.debug("Stall for 5 mins");

		try {
			dlnaManager = DLNAManager.getInstance();
			dlnaDeviceHandler = dlnaManager
					.getDLNADeviceHandler(discoverDeviceType);
			dlnaDeviceHandler
					.setDeviceDiscoveryFilter(DLNADeviceHandler.DISCOVERY_DEVICE_FILTER_MRDVR);
			dlnaDeviceHandler.addDeviceUpdateListener(this);
			// dlnaDeviceHandler.addDeviceDiscoveryStatusListener(this);
			dlnaDeviceHandler.startDeviceDiscovery();
			stall(WATING_TIME_FOR_DEVICE_DISCOVERY);
			TestLog
					.info("Suite:MrdvrBrowseContentSuite  method:init() device discover started");
		} catch (DLNAException e) {
			TestLog
					.info("DLNAException thrwon while starting device discovery "
							+ e.getExceptionId());
		}
		TestLog.info("Suite:MrdvrBrowseContentSuite  method:init() ended");
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.Suite#unInit()
	 */
	public void unInit() {

		TestLog.info("Suite:MrdvrBrowseContentSuite  method:unInit() started");

		// dlnaDeviceHandler.removeDeviceDiscoveryStatusListener(this);

		try {
			dlnaDeviceHandler.stopDeviceDiscovery();
		} catch (DLNAException e) {
			TestLog.info("DLNAException while stoping device discovery");
		}
		dlnaDeviceHandler = null;
		dlnaDeviceList = null;
		dlnaDeviceToBrowse = null;
		dlnaManager = null;

		TestLog.info("Suite:MrdvrBrowseContentSuite  method:unInit() ended");
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.core.dlna.DLNADeviceUpdateListener#deviceUpdateReceived(com.nds
	 * .core.dlna.DLNADeviceUpdateEvent)
	 */

	public void deviceUpdateReceived(DLNADeviceUpdateEvent deviceUpdateEvent) {

		TestLog
				.info(" Test case :MrdvrBrowseContentSuite: deviceUpdateReceived and status:"
						+ deviceUpdateEvent.getId());
		if (deviceUpdateEvent.getId() == DLNADeviceUpdateEvent.COMPATIBLE_DEVICE_ADDED) {
			TestLog
					.debug("Test case :MrdvrBrowseContentSuite: got notification as COMPATIBLE_DEVICE_ADDED:");
			dLNADevice = (DLNADevice) deviceUpdateEvent.getDevice();
			String deviceType = dLNADevice.getDeviceType();
			TestLog.info("Devcie type " + deviceType);
			String friendlyName = dLNADevice.getFriendlyName();
			int deviceId = dLNADevice.getDeviceID();
			TestLog.info(" Device ID " + deviceId + " Friendly name  "
					+ friendlyName);

			if (!deviceGot) {
				dlnaDeviceToBrowse = dLNADevice;
				deviceGot = true;
				TestLog.info("Device found");
				dlnaDeviceHandler.removeDeviceUpdateListener(this);
				TestLog.info("removed update listner ");
				stall(CLEAR_WAITING_TIME);
			} else {
				TestLog.info("Device not found");

			}

		}

	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.app.helper.TimerListener#waitTimeComplete()
	 */

	public void waitTimeComplete() {

		TestLog
				.info("Suite:MrdvrBrowseContentSuite  method:waitTimeComplete device discover started");

	}

	public void deviceDiscoveryStatusReceived(
			DeviceDiscoveryStatus deviceDiscoveryStatus) {

		TestLog
				.info("Suite:MrdvrBrowseContentSuite  method:deviceDiscoveryStatusReceived device discover started "
						+ deviceDiscoveryStatus.getDiscoveryStatus());
		TestLog
				.info("Suite:MrdvrBrowseContentSuite  method:deviceDiscoveryStatusReceived device discover error code "
						+ deviceDiscoveryStatus.getErrorCode());

		if (deviceDiscoveryStatus.getDiscoveryStatus() == DeviceDiscoveryStatus.DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED) {

			try {
				dlnaDeviceList = dlnaDeviceHandler.getDeviceList();
			} catch (DLNAException e) {
				TestLog.info("DLNAException while getting device dlist   "
						+ e.getExceptionId());
				e.printStackTrace();
			}
			TestLog
					.info("DLNA Device list is :suite  "
							+ dlnaDeviceList.size());
			stall(CLEAR_WAITING_TIME);

			if (dlnaDeviceList.size() > 0) {
				MrdvrBrowseContentSuite.dlnaDeviceToBrowse = (DLNADevice) dlnaDeviceList
						.get(0);
			}

		}

	}

}
