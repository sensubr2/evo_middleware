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
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name  	:  FFS
 *  File Name         		:  TestCase20.java
 *  Description        	:  File creation in O_WRONLY mode 
 *  Author             		:  Manjunath B
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.FFS;

import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.droid.NativeTestCaseExecutor;
import com.nds.epg.droid.NativeTestCaseStatusListener;
import com.nds.epg.stream.StreamException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.InvalidLocatorException;


public class TestCase20 extends TestCase {

	private NativeTestCaseExecutor droidTestExecutor = new NativeTestCaseExecutor();
	
	NativeTestCaseListener testcaselistener = null;

	boolean status 	= 	false;

	public boolean init(String sequenceId, TestCaseParam param) {

	TestLog.logResult("Inside init test case20");

   	droidTestExecutor.registerNativeTestCaseStatusListener(testcaselistener = new NativeTestCaseListener());

	return true;
	
   }

    public void execute() {

		TestLog.logResult("Inside execute test case20");

		int retValue;

	try {
				
		retValue = droidTestExecutor.executeNativeTestCase(20120);

		if(retValue == PASS)
		{
			complete(PASS);
			TestLog.logResult("TestCase Passed");
		}
		else if (retValue == FAIL)
		{
			complete(FAIL);
			TestLog.logResult("TestCase Failed");
		}
		else 
		{
			wait(retValue);
			TestLog.logResult("Wait for : XXX");
		}
		
	}catch (Exception e) {
			
				TestLog.logResult("ERR: General Exception: "+e.getMessage());
				complete(FAIL);
			}

    }

    public class NativeTestCaseListener implements NativeTestCaseStatusListener {

		public void nativeTestCaseStatus(int testcaseID, int testcaseStatus) {

			TestLog.logResult("Got Test Case Status call back for the Test Case ID: " + testcaseID);

			if (testcaseStatus == PASS)
			{
				TestLog.logResult("Test Case is passed");
				complete(PASS);
			}
			else if (testcaseStatus == FAIL)
			{
				TestLog.logResult("Test Case is failed");
				complete(FAIL);
			}
			else
			{
				TestLog.logResult("Test Case execution error");
			}
			try{
				wait(0);
				}
			catch(Exception e){
				TestLog.debug("Exception caught in stall " + e.getMessage());
				}	
		}
	}

    public void unInit() {

	TestLog.logResult("Inside unInit test case20");

	droidTestExecutor.deRegisterNativeTestCaseStatusListener(testcaselistener);

	droidTestExecutor = null;

	testcaselistener  = null;
    }

}