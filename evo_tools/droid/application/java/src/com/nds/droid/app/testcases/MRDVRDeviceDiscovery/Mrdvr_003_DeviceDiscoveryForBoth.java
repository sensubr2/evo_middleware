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
 *  Task/Module Name   		: com.nds.droid.app.testcases.MRDVRDeviceDiscovery    	  
 * 	File Name  				: Mrdvr_003_DeviceDiscoveryForBoth.java             
 * 	Author  				: sunilh                 
 *   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.MRDVRDeviceDiscovery;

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
* 1) get  dlnaDeviceHandler of type DLNADeviceHandler.DISCOVERY_DEVICE_TYPE_DMS.                          *
* 2) set DeviceDiscoveryFilter as  both.                                                                  *
* 2) register DeviceDiscoveryStatusListener  listner .                                                    *             
* 3) start device discovery , wait for notification                                                       *
* 4) check for   DeviceDiscoveryStatus.DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED                        *
*          status in call back method deviceDiscoveryStatusReceived().                                    *
* 5) get the device list if DeviceDiscoveryStatus is                                                      *
*               DeviceDiscoveryStatus.DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED .                       *                                      
* 6) check weather all devices type are MediaShare.                                                       *                                                                 
* 7) pass test cases if all devices are MediaShare.                                                       *                                          
* ********************************************************************************************************/

public class Mrdvr_003_DeviceDiscoveryForBoth extends TestCase implements
		DeviceDiscoveryStatusListener {

	private boolean deviceDiscoveyTriggered;
	private DLNAManager dlnaManger;
	private DLNADeviceHandler dlnaDeviceHandler;
	private DLNADeviceList dlnaDeviceList;
	private boolean deviceDiscoverySucess;
	private DLNADevice dLNADevice;
	private boolean deviceGot;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("Test case :Mrdvr_003_DeviceDiscoveryForBoth  block :init() started ");
		dlnaManger = DLNAManager.getInstance();

		dlnaDeviceHandler = dlnaManger
				.getDLNADeviceHandler(MRDVRDeviceDiscoverySuite.discoverDeviceType);
		dlnaDeviceHandler.setDeviceDiscoveryFilter(DLNADeviceHandler.DISCOVERY_DEVICE_TYPE_ALL );
		
		dlnaDeviceHandler.addDeviceDiscoveryStatusListener(this);
		
		try {
			dlnaDeviceHandler.startDeviceDiscovery();
			TestLog.info("wait for start discovery  "+MRDVRDeviceDiscoverySuite.WAITING_TIME_DEVICE_DISCOVERY+" milli second");
			deviceDiscoveyTriggered = true;
			stall(MRDVRDeviceDiscoverySuite.WAITING_TIME_DEVICE_DISCOVERY);
		} catch (DLNAException e) {
			TestLog.info("DLNAException : while staring scan "
					+ e.getExceptionId());
		}

		TestLog.info("Test case :Mrdvr_003_DeviceDiscoveryForBoth  block :init() ended ");

		return deviceDiscoveyTriggered;
	}

	public void execute() {
		TestLog.info("Test case :Mrdvr_003_DeviceDiscoveryForBoth  block :execute() started ");

		if (deviceDiscoverySucess) {

			TestLog.info("device discovery is sucess");
			if (deviceGot) {
				TestLog.info("Test case pass");
				setResult(PASS);
			} else {
				TestLog.info("Test case fail");
				setResult(FAIL);

			}
		} else {
			TestLog.info("device discovery is not sucess");

		}

		if(deviceDiscoverySucess || deviceGot)
		{
			
			try {
				dlnaDeviceHandler.stopDeviceDiscovery();
				stall(5*1000);
			} catch (DLNAException e) {
				TestLog.info("DLNAException : while stoping discovery "
						+ e.getExceptionId());
			}
			
		}
		TestLog.info("Test case :Mrdvr_003_DeviceDiscoveryForBoth  block :execute() ended ");
	}

	public void unInit() {
		TestLog.info("Test case :Mrdvr_003_DeviceDiscoveryForBoth  block :unInit() started ");

		dlnaDeviceHandler.removeDeviceDiscoveryStatusListener(this);
	
	
		dlnaManger = null;
		dlnaDeviceHandler = null;
		dlnaDeviceList = null;
		dLNADevice = null;

		TestLog.info("Test case :Mrdvr_003_DeviceDiscoveryForBoth  block :unInit() ended ");
	}

	public void deviceDiscoveryStatusReceived(
			DeviceDiscoveryStatus deviceDiscoveryStatus) {

		TestLog.info(" Test case :Mrdvr_003_DeviceDiscoveryForBoth: deviceDiscoveryStatusReceived and status:"
				+ deviceDiscoveryStatus.getDiscoveryStatus());

		if (deviceDiscoveryStatus.getDiscoveryStatus() == DeviceDiscoveryStatus.DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED) {
			TestLog
					.debug("Test case :Mrdvr_003_DeviceDiscoveryForBoth: got notification as DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED:");
			deviceDiscoverySucess = true;
			try {
				dlnaDeviceList = dlnaDeviceHandler.getDeviceList();
				TestLog.info("DLNA Device list is " + dlnaDeviceList.size());
				if (dlnaDeviceList.size() > 0) {

					for (int i = 0; i < dlnaDeviceList.size(); i++) {
						dLNADevice = (DLNADevice) dlnaDeviceList.get(i);

						String deviceType=dLNADevice.getDeviceType();
						
						System.out.println("Devcie type "+deviceType);
						String friendlyName = dLNADevice.getFriendlyName();
						int deviceId = dLNADevice.getDeviceID();

						
						
						TestLog.info(" Device ID " + deviceId
								+ " Friendly name  " + friendlyName);

						  dLNADevice.getDeviceType();
						
						
						deviceGot = true;
						stall(0);
						/**
						 * TODO: need to check how to validate devices are MRDVR.
						 * 
						 **/
					}
				}

			} catch (DLNAException e) {

				TestLog.info("DLNAException : while getting Device list"
						+ e.getExceptionId());
			}
		}

	}


	
}
