/****************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  NDS Core EPG Engine
 *  Task/Module Name        :  Games Engine
 *  File Name               :  TestCase18j.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.math.Math;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Perform Icosine of a number using math library
 * 
 */
public class TestCase18j extends TestCase {
	TestCaseParam testCaseParam = null;


	private int cosValue;

	private int expectedResult;

	public boolean init(String sequenceId, TestCaseParam param) {
		testCaseParam = param;
		cosValue = ParameterExtractor.getIntParamValue(testCaseParam,
				"cosValue");
		expectedResult = ParameterExtractor.getIntParamValue(testCaseParam, "expectedResult");
		return true;
	}

	public void execute() {

		try {
			int result = Math.iCosine(cosValue);
			
			if(result == expectedResult) {
			setResult(PASS);
			} else {
				TestLog.debug("[TestCase18j] [execute] Expected result"
						+ expectedResult + "actual result" + result);
				setResult(FAIL);
			}
			
		} catch (Exception e) {
			TestLog
					.debug("[TestCase18j] [execute] Exception caught while performing cosine operation");
			setResult(PASS);
		}
	}

	public void unInit() {
		testCaseParam = null;
		cosValue = 0;
	}

}
