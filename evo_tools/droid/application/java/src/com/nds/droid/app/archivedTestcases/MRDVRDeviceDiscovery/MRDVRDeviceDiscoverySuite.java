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
 * 	File Name  				: MRDVRDeviceDiscoverySuite.java             
 * 	Author  				: sunilh                 
 *   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.MRDVRDeviceDiscovery;

import com.nds.core.dlna.DLNADeviceHandler;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;


public class MRDVRDeviceDiscoverySuite extends Suite{

	/**
	 * duration for device discovery
	 **/
	public static final int WAITING_TIME_DEVICE_DISCOVERY = 2*60*1000;
	
	/**
	 * discovery device type  
	 * */
	public static int discoverDeviceType=DLNADeviceHandler.DISCOVERY_DEVICE_TYPE_DMS;
	
	/**
	 * discovery device filter type  
	 * */
	public static int discoverFilterTypeMrdvr=DLNADeviceHandler.DISCOVERY_DEVICE_FILTER_MRDVR;

	
	/**
	 * discovery device filter type  
	 * */
	public static int discoverFilterTypeMS=DLNADeviceHandler.DISCOVERY_DEVICE_FILTER_MEDIASHARE;

	
	public void init(TestCaseParam param) {
		TestLog.info("MRDVRDeviceDiscoverySuite : block: init() started");

		stall(5*1000);

		TestLog.info("MRDVRDeviceDiscoverySuite : block: init() ended");
	}

	public void unInit() {
		TestLog.info("MRDVRDeviceDiscoverySuite : block: unInit() started");

		TestLog.info("MRDVRDeviceDiscoverySuite : block: unInit() ended");

	}

}
