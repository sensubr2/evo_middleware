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
 *  File Name               :  TestCase18d.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.math.Math;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Perform the fixed division on two numbers using math library
 * 
 */
public class TestCase18d extends TestCase {

	private TestCaseParam testCaseParam = null;

	private int num1, num2;

	private int expectedResult;

	public boolean init(String sequenceId, TestCaseParam param) {

		testCaseParam = param;
		num1 = ParameterExtractor.getIntParamValue(testCaseParam, "num1");
		num1 = Math.intToFix(num1);
		num2 = ParameterExtractor.getIntParamValue(testCaseParam, "num2");
		num2 = Math.intToFix(num2);
		expectedResult = ParameterExtractor.getIntParamValue(testCaseParam, "ExpectedResult");;
		return true;
	}

	public void execute() {
		
		try {
			int currentDivValue = Math.fixDiv(num1, num2);
			if(currentDivValue == expectedResult) {
			setResult(PASS);
		} else {
				TestLog.debug("[TestCase18d] [execute] Expected value is "
						+ expectedResult + "actual result" + currentDivValue);
			setResult(FAIL);
		}
		} catch (GamesEngineException e) {
			setResult(FAIL);
	}
}

	public void unInit() {
		num1 = 0;
		num2 = 0;
		System.gc();
	}

}
