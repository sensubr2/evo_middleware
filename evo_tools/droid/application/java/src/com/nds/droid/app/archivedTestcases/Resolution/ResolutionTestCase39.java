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
 *  Task/Module Name        :  Resolution
 *  File Name           	:  ResolutionTestCase39.java
 *  Description             :  Test case to set the resolution to 720p for 
 *                             YPrPb Port, go to stand by and come out of stand 
 *                             by and check the resolution.
 *  Author              	:  Daniel Rex
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Resolution;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.droid.NativeTestCaseExecutor;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;


public class ResolutionTestCase39 extends TestCase {

	private NativeTestCaseExecutor droidTestExecutor = new NativeTestCaseExecutor();

    private TestCaseParam tcp 					= null;
	
	ServiceSelector 		serviceSelector 		= null;

	int						testcase_id         = 0;
	

	public boolean init(String sequenceId, TestCaseParam param) {

	tcp = param;

	TestLog.debug("Inside init test case 39\n");
	testcase_id     = ParameterExtractor.getIntParamValue(tcp, "TESTCASE_ID");

	return true;
	
   }

    public void execute() {

		TestLog.debug("Inside execute test case 39\n");

		int retValue;

	try {
				
		retValue = droidTestExecutor.executeNativeTestCase(testcase_id);

		if(retValue == PASS)
		{
			setResult(PASS);
			TestLog.logResult("TestCase Passed");
		}
		else if (retValue == FAIL)
		{
			setResult(FAIL);
			TestLog.logResult("TestCase Failed");
		}
		else 
		{
			stall(retValue);
			TestLog.logResult("Wait for : XXX");
		}
		
	}catch (Exception e) {
			
				TestLog.debug("ERR: General Exception: "+e.getMessage());
				setResult(FAIL);
			}

    }

    public void unInit() {

	TestLog.debug("Inside unInit test case 39\n");

	droidTestExecutor = null;

    }

}