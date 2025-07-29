/* ***************************************************************************
 *  Copyright (c) Synamedia Limited 2025.
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *****************************************************************************
 *
 *  Project Name        	:  droid
 *  Task/Module Name        :  Resolution
 *  File Name           	:  S10_T1_Resolution.java
 *  Description             :  To test HD Port related tests.
 *  Author              	:  Generated from Resolution Test Case Template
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
import com.nds.epg.droid.NativeTestCaseStatusListener;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;

/**
 * Combined Test: S7_T1_SIData - SI Data Combined Test Cases
 * 
 * This test combines four SI data validation scenarios:
 * Test Case 1: To set the resolution to 576i for HDMI_AV_PORT
 * Test Case 2: To set the resolution to 576p for HDMI_AV_PORT
 * Test Case 3: To set the resolution to 720p for HDMI_AV_PORT
 * Test Case 4: To set the resolution to 1080i for HDMI_AV_PORT
 * 
 * Test Case 1 Steps:
 * 1) Enable the HDMI_AV_PORT
 * 2) Get the status of the HDMI_AV_PORT
 * 3) Set the resolution as DR_720X576I
 * 4) Validate NativeTestCaseListener with currentTestCaseId and test status as PASS
 * 
 * Test Case 2 Steps:
 * 1) Enable the HDMI_AV_PORT
 * 2) Get the status of the HDMI_AV_PORT
 * 3) Set the resolution as DR_720X576P
 * 4) Validate NativeTestCaseListener with currentTestCaseId and test status as PASS
 * 
 * Test Case 3 Steps:
 * 1) Enable the HDMI_AV_PORT
 * 2) Get the status of the HDMI_AV_PORT
 * 3) Set the resolution as DR_1280X720P
 * 4) Validate NativeTestCaseListener with currentTestCaseId and test status as PASS
 * 
 * Test Case 4 Steps:
 * 1) Enable the HDMI_AV_PORT
 * 2) Get the status of the HDMI_AV_PORT
 * 3) Set the resolution as DR_1920X1080I
 * 4) Validate NativeTestCaseListener with currentTestCaseId and test status as PASS
 *
 * The test will execute each of the above test cases sequentially and log the results.
 */

public class S10_T1_Resolution extends TestCase {

	private NativeTestCaseExecutor droidTestExecutor = null;
    private TestCaseParam tcp = null;
	private int noOfHDResolutionTests = 0;
	private ServiceSelector serviceSelector = null;
	private int passCount = 0;
	private int failCount = 0;
	private boolean exceptionCaught = false;
	private int currentTestIndex = 1;
	private int currentTestCaseId = 0;
	private NativeTestCaseListener testcaselistener = null;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			tcp = param;
			droidTestExecutor = new NativeTestCaseExecutor();
			droidTestExecutor.registerNativeTestCaseStatusListener(testcaselistener = new NativeTestCaseListener());
			noOfHDResolutionTests = ParameterExtractor.getIntParamValue(param, "noOfHDResolutionTests");
			TestLog.debug("S10_T1_Resolution init with noOfHDResolutionTests:" + noOfHDResolutionTests);
		} catch (Exception e) {			
			TestLog.debug("ERR: init General Exception: "+e.getMessage());
			exceptionCaught = true;
		}
		return true;
   }

    public void execute() {
	try {
		currentTestIndex = 1;
		executeNextTestCase();
	} catch (Exception e) {			
		TestLog.debug("ERR: execute General Exception: "+e.getMessage());
		exceptionCaught = true;
		setResult(FAIL);
	}
    }
	
	private void executeNextTestCase() {
		if (currentTestIndex > noOfHDResolutionTests) {
			// All test cases completed, evaluate final result
			TestLog.debug("S10_T1_Resolution passCount:"+ passCount + " failCount:"+ failCount);
			if ((passCount == noOfHDResolutionTests) && (failCount == 0)) {
				setResult(PASS);
			} else {
				setResult(FAIL);
			}
			return;
		}
		
		try {

			TestLog.debug("S10_T1_Resolution execute test case:" + currentTestIndex);
			currentTestCaseId = ParameterExtractor.getIntParamValue(tcp, "TESTCASE_ID" + currentTestIndex);
			int retValue = droidTestExecutor.executeNativeTestCase(currentTestCaseId);
			TestLog.debug("S10_T1_Resolution TESTCASE_ID" + currentTestCaseId + "  retValue:" + retValue);
			
			if(retValue == PASS) {
				passCount++;
				TestLog.debug("TestCase Passed");
				currentTestIndex++;
				executeNextTestCase();
			} else if (retValue == FAIL) {
				failCount++;
				TestLog.debug("TestCase Failed");
				currentTestIndex++;
				executeNextTestCase();
			} else {
				// Wait for async callback - nativeTestCaseStatus will be called
				TestLog.debug("Wait for async callback");
				stall(retValue);
			}
		} catch (Exception e) {
			TestLog.debug("ERR: executeNextTestCase General Exception: " + e.getMessage());
			exceptionCaught = true;
			failCount++;
			currentTestIndex++;
			executeNextTestCase();
		}
	}
	
    public class NativeTestCaseListener implements NativeTestCaseStatusListener {

		public void nativeTestCaseStatus(int testcaseID, int testcaseStatus) {

			TestLog.debug("Got Test Case Status call back for the Test Case ID: " + testcaseID);
			if (currentTestCaseId == testcaseID) {
				if (testcaseStatus == PASS) {
					TestLog.debug("Test Case is passed");
					passCount++;
				} else if (testcaseStatus == FAIL) {
					TestLog.debug("Test Case is failed");
					failCount++;
				} else {
					TestLog.debug("Test Case execution error");
					failCount++;
				}
				
				currentTestIndex++;
				
				try {
					stall(0);
				} catch(Exception e) {
					TestLog.debug("Exception caught in stall " + e.getMessage());
				}
				
				// Continue with next test case
				executeNextTestCase();
			} else {
				TestLog.debug("received unexpected testcaseID:"+ testcaseID + " currentTestCaseId:"+currentTestCaseId);
			}
		}
	}
    public void unInit() {

	TestLog.debug("S10_T1_Resolution unInit with passCount:"+ passCount + " failCount:"+ failCount + "noOfHDResolutionTests: "+noOfHDResolutionTests);
	if ((passCount == noOfHDResolutionTests) && (exceptionCaught == false)) {
		setResult(PASS);
	} else {
		setResult(FAIL);
	}
	if (droidTestExecutor != null && testcaselistener != null) {
		droidTestExecutor.deRegisterNativeTestCaseStatusListener(testcaselistener);
	}
	droidTestExecutor = null;
	testcaselistener = null;
	
    }

}
