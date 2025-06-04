/* ***************************************************************************
 *  Created on Aug 9, 2009
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  DVRLiteLiveToPVR
 *  File Name           :  DVRLITESuite.java
 *  Author              :  Vikash Shah
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.DVRLiteLiveToPVR;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Common functionalities/variables used in the package DVRLITE
 * 
 */
public class DVRLITESuite extends Suite{
	
	/*
	 * Index value for DVRLITE TestCases.
	 */
	public static final int INDEX = 0;
	
	public void init(TestCaseParam param) {
		TestLog.info("Init suite started");
	}
	
	public void unInit() {
		TestLog.info(" unInit  of suite started");
	}
}