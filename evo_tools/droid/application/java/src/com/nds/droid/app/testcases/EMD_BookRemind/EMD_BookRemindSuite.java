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
 * Task/Module Name 	:	 Book Reminder
 * File Name			:	 EMD_BookRemindSuite.java
 * Author				:	 Basawaraj B
 * Date					:	 Nov 28, 2015
 * ***************************************************************************
 */
package com.nds.droid.app.testcases.EMD_BookRemind;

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


public class EMD_BookRemindSuite extends Suite {

	private String SN = "EMD_BookRemindSuite, ";	
	static final int WAIT_TIME_40_SEC = 40000;
	public static int serviceNumWith5minEvtDuration = 0;
	public static int MAX_BOOKING_REMINDER = 0;

	public void init(TestCaseParam param) {
		log("init, start");
		
		// perform all pre-requsites required for suite 
		prerequisites();
		
		//this time is needed for boxboot up
		stall(WAIT_TIME_40_SEC);
		log("init, end");
	}

	public void unInit() {
		log("unInit, start");
		log("unInit, end");
	}

	private void prerequisites(){
		log("prerequisites, start");
		
		// disable auto standby and passive standby
		disableAutoAndPassiveStandby();
		
		// read droid.cfg to get service number which has 5 min event duration
		readDroidCfgParam();
				
		log("prerequisites, end");
	}
	
	private void disableAutoAndPassiveStandby(){
		log("disableAutoAndPassiveStandby, start");
		AutoStandbyControl autoStandby;
		PassiveStandbyControl passiveStandby;
		
		autoStandby = new AutoStandbyControlImpl();
		passiveStandby = new PassiveStandbyControlImpl();
		
		log("disableAutoAndPassiveStandby, before setting auto standby, mode = " + autoStandby.getAutoStandbyMode());
		log("disableAutoAndPassiveStandby, before setting passive standby, isPassiveStandbyEnabled = " + passiveStandby.isPassiveStandbyEnabled());
		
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
			MAX_BOOKING_REMINDER = droidCfg.getInteger("COMMON", "MAX_BOOKING_REMINDER");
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
		//System.out.println(SN + msg);
		TestLog.info(SN + msg);		
	}

}
