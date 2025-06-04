/* ***************************************************************************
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
 *  Task/Module Name    :  com.nds.droid.framework.testapp.TestCase
 *  File Name           :  TestCaseEx.java
 *  Author              :  Gururaj Kheni
 *
 ******************************************************************************/

package com.nds.droid.framework.testapp;

import com.nds.droid.framework.util.ResultScreen;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.util.TestResult;
import com.nds.epg.droid.RunTimeConfig;

/*
 * @(#) TestCaseEx.java 
 */

public abstract class TestCaseEx extends TestCase {

	public TestCaseEx() {
	}

	/**
	 * Resumes the test case after reboot.
	 * 
	 * @param sequenceId
	 *            the sequence id
	 * @param param
	 *            the param
	 * 
	 * @return void
	 */
	public abstract void resume(String sequenceId, TestCaseParam param);

        /**
         * Sets reboot flag
         * @return true/false
         */
	protected boolean setReboot() {
		RunTimeConfig runTimeConfig = new RunTimeConfig();
		if(runTimeConfig.getRebootFlag() == true) {
			TestLog.fwLog("GK: TestCaseEx: Reboot flag is already set");
        	setRebootStatus(false);
			return false;
        } else {
        	TestLog.fwLog("GK: TestCaseEx: Reboot flag is being set here");
        	setRebootStatus(true);
			stall(10 * 1000);
			return true;
        }
	}

}

