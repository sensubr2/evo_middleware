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
 * 	File Name  				: Mrdvr_008_DeviceDiscoveryStopDiscoveryWihoutStaringSearch.java             
 * 	Author  				: SunilH                 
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

/**
 * @author SunilH
 *
 */
public class Mrdvr_008_DeviceDiscoveryStopDiscoveryWihoutStaringSearch extends TestCase implements
 DeviceDiscoveryStatusListener {

	private boolean isTestCasepass;
	private DLNAManager dlnaManger;
	private DLNADeviceHandler dlnaDeviceHandler;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
				.info("Test case :Mrdvr_007_DeviceDiscoveryStopDiscoveryOnceDiscveryComplete  block :init() started ");
		dlnaManger = DLNAManager.getInstance();

		dlnaDeviceHandler = dlnaManger
				.getDLNADeviceHandler(MRDVRDeviceDiscoverySuite.discoverDeviceType);

		dlnaDeviceHandler
				.setDeviceDiscoveryFilter(MRDVRDeviceDiscoverySuite.discoverFilterTypeMrdvr);

		

		try {
			dlnaDeviceHandler.stopDeviceDiscovery();
			isTestCasepass = false;
		} catch (DLNAException e) {
			TestLog.info("DLNAException : while staring scan "
					+ e.getExceptionId());

			isTestCasepass = true;
		}

		TestLog
				.info("Test case :Mrdvr_007_DeviceDiscoveryStopDiscoveryOnceDiscveryComplete  block :init() ended ");

		return isTestCasepass;
	}

	public void execute() {
		TestLog
				.info("Test case :Mrdvr_007_DeviceDiscoveryStopDiscoveryOnceDiscveryComplete  block :execute() started ");

		if (isTestCasepass) {
			TestLog.info("Test case pass");
			setResult(PASS);
		} else {
			TestLog.info("Test case fail");
			setResult(FAIL);
		}
		TestLog
				.info("Test case :Mrdvr_007_DeviceDiscoveryStopDiscoveryOnceDiscveryComplete  block :execute() ended ");
	}

	public void unInit() {
		TestLog
				.info("Test case :Mrdvr_007_DeviceDiscoveryStopDiscoveryOnceDiscveryComplete  block :unInit() started ");

		dlnaDeviceHandler.removeDeviceDiscoveryStatusListener(this);

		dlnaManger = null;
		dlnaDeviceHandler = null;

		TestLog
				.info("Test case :Mrdvr_007_DeviceDiscoveryStopDiscoveryOnceDiscveryComplete  block :unInit() ended ");
	}

	public void deviceDiscoveryStatusReceived(
			DeviceDiscoveryStatus deviceDiscoveryStatus) {

		TestLog
				.info(" Test case :Mrdvr_007_DeviceDiscoveryStopDiscoveryOnceDiscveryComplete: deviceDiscoveryStatusReceived and status:"
						+ deviceDiscoveryStatus.getDiscoveryStatus());
		stall(0);

	}
}
