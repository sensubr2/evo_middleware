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
 * 	File Name  				: Mrdvr_007_DeviceDiscoveryStopDiscoveryOnceDiscveryComplete.java             
 * 	Author  				: sunilh                 
 *   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.MRDVRDeviceDiscovery;


import com.nds.core.dlna.DLNADeviceHandler;
import com.nds.core.dlna.DLNAException;
import com.nds.core.dlna.DLNAManager;
import com.nds.core.dlna.DeviceDiscoveryStatus;
import com.nds.core.dlna.DeviceDiscoveryStatusListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;



/**********************************************************************************************************
 * 1) get  dlnaDeviceHandler of type DLNADeviceHandler.DISCOVERY_DEVICE_TYPE_DMS.                         *
 *           set device discover filter as MRDVR                                                          *
 * 2) register DeviceDiscoveryStatusListener  listner .                                                   *             
 * 3) start device discovery , wait for notification                                                      *
 * 4) check for   DeviceDiscoveryStatus.DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED                       *
 *          status in call back method deviceDiscoveryStatusReceived().                                   *
 * 5) get the device list if DeviceDiscoveryStatus is                                                     *
 *               DeviceDiscoveryStatus.DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED .                      *                                      
 * 6) stop device discovery .                                                                             *                                                                 
 * 7) pass test cases if no error or exception raised while stop discovery                                *                                          
 * ********************************************************************************************************/
public class Mrdvr_007_DeviceDiscoveryStopDiscoveryOnceDiscveryComplete extends TestCase implements
		DeviceDiscoveryStatusListener{

	private boolean deviceDiscoveyTriggered;
	private DLNAManager dlnaManger;
	private DLNADeviceHandler dlnaDeviceHandler;

	private boolean deviceDiscoverySucess;

	private boolean stopDiscoverySucess;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("Test case :Mrdvr_007_DeviceDiscoveryStopDiscoveryOnceDiscveryComplete  block :init() started ");
		dlnaManger = DLNAManager.getInstance();

		dlnaDeviceHandler = dlnaManger
				.getDLNADeviceHandler(MRDVRDeviceDiscoverySuite.discoverDeviceType);

		dlnaDeviceHandler.setDeviceDiscoveryFilter(MRDVRDeviceDiscoverySuite.discoverFilterTypeMrdvr);
		
		dlnaDeviceHandler.addDeviceDiscoveryStatusListener(this);
	
		try {
			dlnaDeviceHandler.startDeviceDiscovery();
			TestLog.info("wait for 50000 milisecond seconds");
			deviceDiscoveyTriggered = true;
			stall(MRDVRDeviceDiscoverySuite.WAITING_TIME_DEVICE_DISCOVERY);
		} catch (DLNAException e) {
			TestLog.info("DLNAException : while staring scan "
					+ e.getExceptionId());
		}

		TestLog.info("Test case :Mrdvr_007_DeviceDiscoveryStopDiscoveryOnceDiscveryComplete  block :init() ended ");

		return deviceDiscoveyTriggered;
	}

	public void execute() {
		TestLog.info("Test case :Mrdvr_007_DeviceDiscoveryStopDiscoveryOnceDiscveryComplete  block :execute() started ");

		if (deviceDiscoverySucess) {

			TestLog.info("device discovery is sucess");
			if (stopDiscoverySucess) {
				TestLog.info("Test case pass");
				setResult(PASS);
			} else {
				TestLog.info("Test case fail");
				setResult(FAIL);

			}
		} else {
			TestLog.info("device discovery is not sucess");

		}
		
		TestLog.info("Test case :Mrdvr_007_DeviceDiscoveryStopDiscoveryOnceDiscveryComplete  block :execute() ended ");
	}

	public void unInit() {
		TestLog.info("Test case :Mrdvr_007_DeviceDiscoveryStopDiscoveryOnceDiscveryComplete  block :unInit() started ");

		dlnaDeviceHandler.removeDeviceDiscoveryStatusListener(this);
		
	
		dlnaManger = null;
		dlnaDeviceHandler = null;
	

		TestLog.info("Test case :Mrdvr_007_DeviceDiscoveryStopDiscoveryOnceDiscveryComplete  block :unInit() ended ");
	}

	public void deviceDiscoveryStatusReceived(
			DeviceDiscoveryStatus deviceDiscoveryStatus) {

		TestLog.info(" Test case :Mrdvr_007_DeviceDiscoveryStopDiscoveryOnceDiscveryComplete: deviceDiscoveryStatusReceived and status:"
				+ deviceDiscoveryStatus.getDiscoveryStatus());

		if (deviceDiscoveryStatus.getDiscoveryStatus() == DeviceDiscoveryStatus.DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED) {
			TestLog
					.debug("Test case :Mrdvr_007_DeviceDiscoveryStopDiscoveryOnceDiscveryComplete: got notification as DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED:");
			deviceDiscoverySucess = true;
			
				try {
					dlnaDeviceHandler.stopDeviceDiscovery();
					stopDiscoverySucess=true;
					stall(5*1000);
				} catch (DLNAException e) {
					TestLog.info("DLNAException : while stoping discovery "
							+ e.getExceptionId());
				
			}
			
		}

	}


	

}
