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
 * Task/Module Name 	:	 TBR
 * File Name			:	 EMD_TBRSuite.java
 * Author				:	 Ajayk
 * Date					:	 OCt 20, 2015
 * ***************************************************************************
 */
package com.nds.droid.app.testcases.EMD_TBR;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

public class EMD_TBRSuite extends Suite {

	private String SN = "EMD_TBRSuite, ";
	static final int WAIT_TIME_20_SEC = 20000;

	public void init(TestCaseParam param) {
		log("init start");
		//this time is needed for boxboot up
		stall(WAIT_TIME_20_SEC);
		log("init end");
	}

	public void unInit() {
		log("unInit start");
		log("unInit end");
	}

	private void log(String msg){
		//System.out.println(SN + msg);
		TestLog.info(SN + msg);		
	}

}
