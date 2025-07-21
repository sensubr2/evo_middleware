package com.nds.droid.app.testcases.MRDVRDeviceDiscovery;
/** ***************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   MHC_DROID        
 *  Task/Module Name   		:   com.nds.droid.app.testcases.MRDVRDeviceDiscovery  
 *  File Name               :   Mrdvr_001_DeviceDiscoveryForMrdvrDevices.java
 *  Author                  :   SUNIL S H
 *
 *****************************************************************************
 */


import com.nds.core.dlna.DLNADevice;
import com.nds.core.dlna.DLNADeviceHandler;
import com.nds.core.dlna.DLNADeviceList;
import com.nds.core.dlna.DLNADeviceUpdateEvent;
import com.nds.core.dlna.DLNADeviceUpdateListener;
import com.nds.core.dlna.DLNAException;
import com.nds.core.dlna.DLNAManager;
import com.nds.core.dlna.DeviceDiscoveryStatus;
import com.nds.core.dlna.DeviceDiscoveryStatusListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;



/**********************************************************************************************************
 * 1) get  dlnaDeviceHandler of type DLNADeviceHandler.DISCOVERY_DEVICE_TYPE_DMS.                         *
 * 2) register DeviceDiscoveryStatusListener  listner .                                                   *             
 * 3) start device discovery , wait for notification                                                      *
 * 4) check for   DeviceDiscoveryStatus.DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED                       *
 *          status in call back method deviceDiscoveryStatusReceived().                                   *
 * 5) get the device list if DeviceDiscoveryStatus is                                                     *
 *               DeviceDiscoveryStatus.DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED .                      *                                      
 * 6) check weather all devices type are Mrdvr.                                                           *                                                                 
 * 7) pass test cases if all devices are Mrdvr                                                            *                                          
 * ********************************************************************************************************/
public class Mrdvr_010_DeviceDiscoveryTwoTimesWithoutStopingFirst extends TestCase implements
DLNADeviceUpdateListener, DeviceDiscoveryStatusListener {

	private boolean deviceDiscoveyTriggered;
	private DLNAManager dlnaManger;
	private DLNADeviceHandler dlnaDeviceHandler;
	private DLNADeviceList dlnaDeviceList;
	private boolean deviceDiscoverySucess;
	private DLNADevice dLNADevice;
	private boolean deviceGot;
	private boolean exceptionRaised;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("Test case :Mrdvr_001_DeviceDiscoveryForMrdvrDevices  block :init() started ");
		
		dlnaManger = DLNAManager.getInstance();
		dlnaDeviceHandler = dlnaManger
				.getDLNADeviceHandler(MRDVRDeviceDiscoverySuite.discoverDeviceType);

		dlnaDeviceHandler
				.setDeviceDiscoveryFilter(MRDVRDeviceDiscoverySuite.discoverFilterTypeMrdvr);
		//dlnaDeviceHandler.addDeviceUpdateListener(this);
	 	dlnaDeviceHandler.addDeviceDiscoveryStatusListener(this);
		try {
			dlnaDeviceHandler.startDeviceDiscovery();
			TestLog.info("First Device Discovery is started");
		
			deviceDiscoveyTriggered = true;
			TestLog.info("wait for 6*60*1000 milisecond seconds");
			stall(MRDVRDeviceDiscoverySuite.WAITING_TIME_DEVICE_DISCOVERY);
		} catch (DLNAException e) {
			TestLog.info("DLNAException : while staring scan "
					+ e.getExceptionId());
			exceptionRaised=true;
		}

		TestLog
				.info("Test case :Mrdvr_001_DeviceDiscoveryForMrdvrDevices  block :init() ended ");

		return !exceptionRaised;
	}

	public void execute() {
		TestLog
				.info("Test case :Mrdvr_001_DeviceDiscoveryForMrdvrDevices  block :execute() started ");

		if (deviceDiscoverySucess) {
				TestLog.info("Test case pass");
				setResult(PASS);
			} else {
				TestLog.info("Test case fail");
				setResult(FAIL);
			}
			
		
		TestLog
				.info("Test case :Mrdvr_001_DeviceDiscoveryForMrdvrDevices  block :execute() ended ");
	}

	public void unInit() {
		TestLog
				.info("Test case :Mrdvr_001_DeviceDiscoveryForMrdvrDevices  block :unInit() started ");

		
		if (!exceptionRaised && (deviceDiscoveyTriggered ||(deviceDiscoverySucess && deviceGot))) {

			try {
				dlnaDeviceHandler.stopDeviceDiscovery();
				TestLog.info("UnInit :while stoping discovery ");
			} catch (DLNAException e) {
				TestLog.info("DLNAException : while stoping discovery "
						+ e.getExceptionId());
			}

		}
		dlnaDeviceHandler.removeDeviceDiscoveryStatusListener(this);
		//dlnaDeviceHandler.removeDeviceUpdateListener(this);

		dlnaManger = null;
		dlnaDeviceHandler = null;
		dlnaDeviceList = null;
		dLNADevice = null;

		TestLog
				.info("Test case :Mrdvr_001_DeviceDiscoveryForMrdvrDevices  block :unInit() ended ");
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.core.dlna.DLNADeviceUpdateListener#deviceUpdateReceived(com.nds
	 * .core.dlna.DLNADeviceUpdateEvent)
	 */
	public void deviceUpdateReceived(DLNADeviceUpdateEvent deviceUpdateEvent) {
		
		TestLog.info(" Test case :Mrdvr_001_DeviceDiscoveryForMrdvrDevices: deviceUpdateReceived and status:"
				+ deviceUpdateEvent.getId());
		if (deviceUpdateEvent.getId() == DLNADeviceUpdateEvent.COMPATIBLE_DEVICE_ADDED) {
			TestLog
					.debug("Test case :Mrdvr_001_DeviceDiscoveryForMrdvrDevices: got notification as COMPATIBLE_DEVICE_ADDED:");
		
			
			if (!deviceDiscoverySucess) {
				try {
					dlnaDeviceHandler.startDeviceDiscovery();
					deviceDiscoverySucess = true;
					stall(60*1000);
					TestLog.info("Second Device Discovery is started");
				} catch (DLNAException e) {
					TestLog
							.info("DLNAException : while staring Second Device Discovery "
									+ e.getExceptionId());
					e.printStackTrace();
				}
			}else
			{
				TestLog.info("device ");

			}			
			if(deviceGot == false){
			
			dLNADevice = (DLNADevice) deviceUpdateEvent.getDevice();

			String deviceType = dLNADevice.getDeviceType();

			TestLog.info("Devcie type " + deviceType);
			String friendlyName = dLNADevice.getFriendlyName();
			int deviceId = dLNADevice.getDeviceID();

			TestLog.info(" Device ID " + deviceId + " Friendly name  "
					+ friendlyName);

			TestLog.info("Device Control Url "+dLNADevice.getControlURL());
			TestLog.info("Device UDN "+dLNADevice.getUDN());
			// dLNADevice.getDeviceType();

			deviceGot = true;
			stall(0);
			}
			
		}
	
	}

	public void deviceDiscoveryStatusReceived(
			DeviceDiscoveryStatus deviceDiscoveryStatus) {

		TestLog.info(" Test case :Mrdvr_001_DeviceDiscoveryForMrdvrDevices: deviceDiscoveryStatusReceived and status:"
				+ deviceDiscoveryStatus.getDiscoveryStatus());

		if (deviceDiscoveryStatus.getDiscoveryStatus() == DeviceDiscoveryStatus.DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED) {
			TestLog
					.debug("Test case :Mrdvr_001_DeviceDiscoveryForMrdvrDevices: got notification as DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED:");
			if (!deviceDiscoverySucess) {
				try {
					dlnaDeviceHandler.startDeviceDiscovery();
					deviceDiscoverySucess = true;
					stall(60*1000);
					TestLog.info("Second Device Discovery is started");
				} catch (DLNAException e) {
					TestLog
							.info("DLNAException : while staring Second Device Discovery "
									+ e.getExceptionId());
					e.printStackTrace();
				}
			}else
			{
				TestLog.info("device ");

			}
			
				try {
					dlnaDeviceList = dlnaDeviceHandler.getDeviceList();
				} catch (DLNAException e) {
					TestLog.info("DLNAException while getting device dlist   " +e.getExceptionId() );
					e.printStackTrace();
				}
				TestLog.info("DLNA Device list is  " + dlnaDeviceList.size());
				if (dlnaDeviceList != null && dlnaDeviceList.size() > 0) {

					for (int i = 0; i < dlnaDeviceList.size(); i++) {
						dLNADevice = (DLNADevice) dlnaDeviceList.get(i);

						String deviceType=dLNADevice.getDeviceType();
						
						TestLog.info("Devcie type "+deviceType);
						String friendlyName = dLNADevice.getFriendlyName();
						int deviceId = dLNADevice.getDeviceID();
 
						
						
						TestLog.info(" Device ID " + deviceId
								+ " Friendly name  " + friendlyName);

			//			  dLNADevice.getDeviceType();
						
						
						deviceGot = true;
						stall(0);
						
						
						
						
					}
				}

	
		}

	}

}
