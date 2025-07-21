/*****************************************************************************
 *  Copyright (c) 2009  : CISCO Video Technologies Pvt. Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  Engine DROID
 *  Task/Module Name   		:  LiveStreaming
 *  File Name               :  LS_005_SAC4Status.java
 *  Author                  :  Asif Kamal
 *	Date					:  07/14/2014
 *****************************************************************************/

package com.nds.droid.app.testcases.LiveStreamingClient.Streaming;

import com.nds.core.dlna.DLNADevice;
import com.nds.core.dlna.DLNADeviceList;
import com.nds.droid.app.testcases.LiveStreamingClient.LiveStreamingClientSuite;
import com.nds.droid.app.testcases.LiveStreamingClient.LiveStreamingClientHelper.DeviceDiscoveryHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/*
 *After box boot_up check the SAC4 status whether it is established or not.
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *get DLNADeviceList from DeviceDiscoveryHelper
 *pass the testcase if SAC4 status is DLNADevice.DEVICE_AUTHENTICATED
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class LS_005_SAC4Status extends TestCase {
	private String testCaseName = "LS_005_SAC4Status";
	private DeviceDiscoveryHelper deviceDiscoveryHelper = null;
	private DLNADeviceList dlnaDeviceList = null;
	private DLNADevice dlnaDevice = null;
	private boolean result;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(testCaseName + "  init() : start ");
		boolean status = false;
		
		deviceDiscoveryHelper = DeviceDiscoveryHelper.getInstance();
		dlnaDeviceList = deviceDiscoveryHelper.getDeviceList();
		if((dlnaDeviceList != null) 
				&& (dlnaDeviceList.size() > LiveStreamingClientSuite.ZERO_VALUE_MASK)) 
			status = true;
		else
			TestLog.info("dlnaDeviceList is null or less than zero");
		
		TestLog.info(testCaseName + "  init() : end ");
		return status;
	}
	
	public void execute() {
		TestLog.info(testCaseName + "  execute() : start ");
		dlnaDevice = (DLNADevice) dlnaDeviceList.get(LiveStreamingClientSuite.ZERO_INDEX_MASK);
		if(dlnaDevice != null) {
			if(dlnaDevice.getDeviceAuthenticationStatus() == DLNADevice.DEVICE_AUTHENTICATED)
				result = true;
			TestLog.info("dlnaDevice.getDeviceAuthenticationStatus() :: "+dlnaDevice.getDeviceAuthenticationStatus());
		} else {
			TestLog.info("dlnaDevice is null");
		}
		TestLog.info(testCaseName + "  execute() : end ");
	}

	public void unInit() {
		TestLog.info(testCaseName + "  unInit() : start ");
		if (result) 
			setResult(PASS);
		else 
			setResult(FAIL);
		deviceDiscoveryHelper = null;
		dlnaDeviceList = null;
		dlnaDevice = null;
		TestLog.info(testCaseName + "  unInit() : end ");
	}
}
