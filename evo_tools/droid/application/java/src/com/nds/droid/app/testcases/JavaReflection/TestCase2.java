/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  mchai
 *  Task/Module Name	    :  JavaReflection
 *  File Name           	:  TestCase2.java
 *  Author              	:  DipankarD
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.JavaReflection;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * @author DipankarD
 * 
 */
public class TestCase2 extends TestCase {

	public void testPassed() {
		setResult(PASS);
	}

	public void testFailed() {
		setResult(FAIL);
	}
	
	public boolean init(String SequenceId, TestCaseParam tcp) {

		TestLog.fwLog("Entering TestCase2: init ");

		return true;
	}

	public void execute() {
		new MethodTest().StartTest(this);
	}

	public void unInit() {
		TestLog.fwLog("Entering TestCase2: unInit");
	}
}
