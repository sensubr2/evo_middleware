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
 *  File Name               :  TestCase18e.java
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
 * Perform the fixed multiplication on two numbers and validate the results
 * 
 */
public class TestCase18e extends TestCase {

	private TestCaseParam testCaseParam = null;

	private int num1, num2;

	private int expectedResult;

	public boolean init(String sequenceId, TestCaseParam param) {
		testCaseParam = param;
		num1 = ParameterExtractor.getIntParamValue(testCaseParam, "num1");
		num2 = ParameterExtractor.getIntParamValue(testCaseParam, "num2");
		num1 = Math.intToFix(num1);
		num2 = Math.intToFix(num2);
		expectedResult = ParameterExtractor.getIntParamValue(testCaseParam,
				"expectedResult");
		return true;
	}

	public void execute() {

		try {
			int actualResult = Math.fixMul(num1, num2);
			if (actualResult == expectedResult) {
				setResult(PASS);
			} else {
				TestLog.debug("[TestCase18e] [execute] The actual result"
						+ actualResult + "Expected result" + expectedResult);
				setResult(FAIL);
			}

		} catch (GamesEngineException e) {

			setResult(FAIL);
		}
	}

	public void unInit() {
		num1 = 0;
		num2 = 0;
	}

}
