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
 * 	File Name  				: Mrdvr_005_DeviceDiscoveryGetUpdateOnAddingOrRemovingDevice.java             
 * 	Author  				: sunilh                 
 *   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.MRDVRDeviceDiscovery;


import com.nds.core.dlna.DLNADeviceHandler;
import com.nds.core.dlna.DLNADeviceUpdateEvent;
import com.nds.core.dlna.DLNADeviceUpdateListener;
import com.nds.core.dlna.DLNAException;
import com.nds.core.dlna.DLNAManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/********************************************************************************************************
 * 1) get  dlnaDeviceHandler of type DLNADeviceHandler.DISCOVERY_DEVICE_TYPE_DMS.                       *
 *                  set  DeviceDiscoveryFilter as DLNADeviceHandler.DISCOVERY_DEVICE_FILTER_MRDVR.      *
 * 2) register DLNADeviceUpdateListener  listner .                                                      *             
 * 3) start device discovery , wait for notification                                                    *
 * 4) check for   DLNADeviceUpdateEvent.COMPATIBLE_DEVICE_ADDED                                         *
 *          status in call back method deviceUpdateReceived().                                          *
 *																										*
 ****** **************************************************************************************************/
public class Mrdvr_005_DeviceDiscoveryGetUpdateOnAddingOrRemovingDevice extends TestCase implements
		 DLNADeviceUpdateListener {


	private DLNAManager dlnaManger;
	private DLNADeviceHandler dlnaDeviceHandler;
	private boolean deviceDiscoveryTriggered;
	private boolean gotDeviceUpdateStatus;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("Test case :Mrdvr_005_DeviceDiscoveryGetUpdateOnAddingOrRemovingDevice  block :init() started ");
		dlnaManger = DLNAManager.getInstance();

		dlnaDeviceHandler = dlnaManger
				.getDLNADeviceHandler(MRDVRDeviceDiscoverySuite.discoverDeviceType);

		dlnaDeviceHandler.setDeviceDiscoveryFilter(MRDVRDeviceDiscoverySuite.discoverFilterTypeMrdvr);
		
		
		dlnaDeviceHandler.addDeviceUpdateListener(this);
		try {
			dlnaDeviceHandler.startDeviceDiscovery();
			TestLog.info("wait for 50000 milisecond seconds");
			deviceDiscoveryTriggered = true;
			stall(MRDVRDeviceDiscoverySuite.WAITING_TIME_DEVICE_DISCOVERY);
		} catch (DLNAException e) {
			TestLog.info("DLNAException : while staring scan "
					+ e.getExceptionId());
		}

		TestLog.info("Test case :Mrdvr_005_DeviceDiscoveryGetUpdateOnAddingOrRemovingDevice  block :init() ended ");

		return deviceDiscoveryTriggered;
	}

	public void execute() {
		TestLog.info("Test case :Mrdvr_005_DeviceDiscoveryGetUpdateOnAddingOrRemovingDevice  block :execute() started ");

		if (deviceDiscoveryTriggered) {

			TestLog.info("device discovery is triggered");
			if (gotDeviceUpdateStatus) {
				TestLog.info("Test case pass");
				setResult(PASS);
			} else {
				TestLog.info("Test case fail");
				setResult(FAIL);

			}
		} else {
			TestLog.info("device discovery is not sucess");

		}
		if(deviceDiscoveryTriggered || gotDeviceUpdateStatus)
		{
			
			try {
				dlnaDeviceHandler.stopDeviceDiscovery();
				stall(5*1000);
			} catch (DLNAException e) {
				TestLog.info("DLNAException : while stoping discovery "
						+ e.getExceptionId());
			}
			
		}
		TestLog.info("Test case :Mrdvr_005_DeviceDiscoveryGetUpdateOnAddingOrRemovingDevice  block :execute() ended ");
	}

	public void unInit() {
		TestLog.info("Test case :Mrdvr_005_DeviceDiscoveryGetUpdateOnAddingOrRemovingDevice  block :unInit() started ");

	
		dlnaDeviceHandler.addDeviceUpdateListener(this);
	
		dlnaManger = null;
		dlnaDeviceHandler = null;
		

		TestLog.info("Test case :Mrdvr_005_DeviceDiscoveryGetUpdateOnAddingOrRemovingDevice  block :unInit() ended ");
	}




	public void deviceUpdateReceived(DLNADeviceUpdateEvent deviceUpdateEvent) {
		TestLog.info("Test case :Mrdvr_005_DeviceDiscoveryGetUpdateOnAddingOrRemovingDevice  block :deviceUpdateReceived() started: status "+deviceUpdateEvent.getId());
		
		TestLog.info("got DLNADeviceUpdateListener notification:");

		if (deviceUpdateEvent.getId() == DLNADeviceUpdateEvent.COMPATIBLE_DEVICE_ADDED) {
			TestLog
					.info("COMPATIBLE_DEVICE_ADDED into the List, so Testcase passed:");
			gotDeviceUpdateStatus=true;
			stall(0);
			
		} else if (deviceUpdateEvent.getId() == DLNADeviceUpdateEvent.DEVICE_REMOVED) {
			TestLog.info("DEVICE_REMOVED from the list, so Testcase passed:");
			gotDeviceUpdateStatus=true;
			stall(0);
		} else if (deviceUpdateEvent.getId() == DLNADeviceUpdateEvent.DEVICE_UPDATED) {
			TestLog.info("DEVICE_UPDATED in the list,So Testcase Passed:");
			gotDeviceUpdateStatus=true;
			stall(0);
		} else {
			TestLog.info("got Unknown callback ,so Testcase Failed:");
			gotDeviceUpdateStatus=false;
			stall(0);
		}
	}

}

