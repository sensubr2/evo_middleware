/**
 * **************************************************************************
 * <p/>
 * Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 * <p/>
 * P R O P R I E T A R Y        C O N F I D E N T I A L
 * <p/>
 * The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 * whose prior written permission its contents must not be published,adapted
 * or reproduced in any form or disclosed or issued to any third party.
 * ****************************************************************************
 * <p/>
 * Project Name   		:	 EMD
 * Task/Module Name 	:	 EMD_BookRecord
 * File Name			:	 EMD_BookRecordSuite.java
 * Author				:	 Muthuraj
 * Date					:	 Nov 20, 2015
 * ***************************************************************************
 */
package com.nds.droid.app.testcases.EMD_BookRecord;

import java.io.IOException;

import com.nds.core.epg.system.AutoStandbyControlImpl;
import com.nds.core.epg.system.pmm.PassiveStandbyControlImpl;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.system.AutoStandbyControl;
import com.nds.epg.system.pmm.PassiveStandbyControl;

public class EMD_BookRecordSuite extends Suite {

	private String SUITE_NAME = "EMD_BookRecordSuite, ";
	static final int WAIT_TIME_30_SEC = 30000;
	public static int serviceNumWith5minEvtDuration = 0;
	public static int MAX_BOOKING_RECORD=0;
	private AutoStandbyControl autoStandby;
	private PassiveStandbyControl passiveStandby;

	public void init(TestCaseParam param) {
		log("init start");
		
		// disabling auto standby and passive standby
		disableAutoAndPassiveStandby();
		
		// read droid.cfg to get service number which has 5 min event duration
		readDroidCfgParam();
		
		//this time is needed for PVR boxboot up
		stall(WAIT_TIME_30_SEC);
		log("init end");
	}

	public void unInit() {
		log("unInit start");
		log("unInit end");
	}

	private void disableAutoAndPassiveStandby(){
		log("disableAutoAndPassiveStandby, start");
		
		autoStandby = new AutoStandbyControlImpl();
		passiveStandby = new PassiveStandbyControlImpl();
		
		log("disableAutoAndPassiveStandby, before auto standby mode = " + autoStandby.getAutoStandbyMode());
		log("disableAutoAndPassiveStandby, before passive standby, isPassiveStandbyEnabled = " + passiveStandby.isPassiveStandbyEnabled());
		
		// Disabling Auto and passive standby feature, as droid image going to passive standby
		log("disableAutoAndPassiveStandby, Disabling auto standby");
		autoStandby.setAutoStandbyMode(AutoStandbyControl.MODE_DISABLE);
		
		log("disableAutoAndPassiveStandby, Disabling passive standby");
		passiveStandby.disablePassiveStandby();

		log("disableAutoAndPassiveStandby, auto standby mode = " + autoStandby.getAutoStandbyMode());
		log("disableAutoAndPassiveStandby, passive standby, isPassiveStandbyEnabled = " + passiveStandby.isPassiveStandbyEnabled());
		
		log("disableAutoAndPassiveStandby, end");
	}
	
	private void readDroidCfgParam(){
		DroidConfig droidCfg = new DroidConfig();
		
		log("readDroidCfgParam, start");
		
		try {
			droidCfg.openDroidCfgFile();			

			serviceNumWith5minEvtDuration = droidCfg.getInteger("COMMON", "5MIN_EVT_DURATION_SERVICE_NUM");	
			MAX_BOOKING_RECORD = droidCfg.getInteger("COMMON", "MAX_BOOKING_RECORD");
			log("readDroidCfgParam, serviceNumWith5minEvtDuration = " + serviceNumWith5minEvtDuration);			
			
			droidCfg.closeFile();
		} catch (IOException e) {
			log("readDroidCfgParam, IOException while openDroidCfgFile or closeFile call " + e.getMessage());			
			e.printStackTrace();
		}catch (InvalidParameterException e1) {
			log("readDroidCfgParam, InvalidParameterException while openDroidCfgFile or closeFile call " + e1.getMessage());			
			e1.printStackTrace();
		}
		
		log("readDroidCfgParam, end");
	}
	
	private void log(String msg){
		TestLog.info(SUITE_NAME + msg);		
	}
}
