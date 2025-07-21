/*************************************************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies 
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 **************************************************************************************************************
 *
 *  Project Name            :  Engine DROID
 *  Task/Module Name   		:  Performance Automation
 *  File Name               :  performanceSuite.java
 *  Author                  :  Ajayk
 *
 **************************************************************************************************************/

package com.nds.droid.app.testcases.performance;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

public class performanceSuite extends Suite{

	public void init(TestCaseParam param) {
		TestLog.debug("init of performanceSuite");		
	}

	public void unInit() {
		TestLog.debug("uninit of performanceSuite");
	}

}
