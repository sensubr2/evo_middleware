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
 *  Task/Module Name        :  Subtitle
 *  File Name           	:  TestCase8.java
 *  Description             :  To test enabling of subtitle in service with 
 *								subtitle data where the subtitle is already
 *								enabled.
 *  Author              	:  Daniel Rex
 *
 *****************************************************************************
 */


package com.nds.droid.app.testcases.Subtitle;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.droid.NativeTestCaseExecutor;
import com.nds.epg.droid.NativeTestCaseStatusListener;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;



public class TestCase8 extends TestCase {

	private NativeTestCaseExecutor droidTestExecutor = new NativeTestCaseExecutor();

	private TestCaseParam tcp 					= null;

	NativeTestCaseListener testcaselistener = null;

	ServiceSelector 		serviceSelector 		= null;

	boolean 				status 				= 	false;

	

	public boolean init(String sequenceId, TestCaseParam param) {

	
	int channelnumber = -1;
	
    tcp = param;	

	TestLog.logResult("Inside init test case8");

   	droidTestExecutor.registerNativeTestCaseStatusListener(testcaselistener = new NativeTestCaseListener());

	try {

		serviceSelector = new ServiceSelector();
       
        channelnumber = ParameterExtractor.getIntParamValue(tcp, "CHANNELNUMBER");
		
		serviceSelector.tuneToChannel(channelnumber);

		stall(60000);/* wait increase to insure enough time to tune a channel for subtitle component */

		status =true;
				
				
		}catch (ServiceNotFoundException e) {
			    TestLog.info("ServiceNotFoundException:"+e.getMessage());
				setResult(FAIL);
		} catch (InvalidLocatorException e) {
			    TestLog.info("InvalidLocatorException:"+e.getMessage());
				setResult(FAIL);
		} catch (StreamException e) {
			    TestLog.info("StreamException:"+e.getMessage());
				setResult(FAIL);
		} catch (IllegalArgumentException e) {
			    TestLog.info("IllegalArgumentException:"+e.getMessage());
				setResult(FAIL);
		}
	

   	return true;
	
   }

    public void execute() {

		TestLog.logResult("Inside execute test case8");

		int retValue;

	try {
				
		retValue = droidTestExecutor.executeNativeTestCase(20008);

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
			setResult(retValue);
			TestLog.logResult("Wait for : XXX");
		}
		
	}catch (Exception e) {
			
				TestLog.logResult("ERR: General Exception: "+e.getMessage());
				setResult(FAIL);
			}

    }

    public class NativeTestCaseListener implements NativeTestCaseStatusListener {

		public void nativeTestCaseStatus(int testcaseID, int testcaseStatus) {

			TestLog.logResult("Got Test Case Status call back for the Test Case ID: " + testcaseID);

			if (testcaseStatus == PASS)
			{
				TestLog.logResult("Test Case is passed");
				setResult(PASS);
			}
			else if (testcaseStatus == FAIL)
			{
				TestLog.logResult("Test Case is failed");
				setResult(FAIL);
			}
			else
			{
				TestLog.logResult("Test Case execution error");
			}
			try{
				setResult(0);
				}
			catch(Exception e){
				TestLog.debug("Exception caught in stall " + e.getMessage());
				}	
		}
	}

    public void unInit() {

	TestLog.logResult("Inside unInit test case8");
	
	droidTestExecutor.deRegisterNativeTestCaseStatusListener(testcaselistener);

	droidTestExecutor = null;

	testcaselistener  = null;
    }

}
