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
 *  File Name               :  TestCase18n.java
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
 * Perform the PowerOf on two numbers using math library
 * 
 */
public class TestCase18n extends TestCase {

	private TestCaseParam testCaseParam = null;

	private int number, power;

	private int expectedResult;

	public boolean init(String sequenceId, TestCaseParam param) {
		testCaseParam = param;
		number = ParameterExtractor.getIntParamValue(testCaseParam, "num");
		power = ParameterExtractor.getIntParamValue(testCaseParam, "power");
		expectedResult = ParameterExtractor.getIntParamValue(testCaseParam,
				"ExpectedResult");
		return true;
	}

	public void execute() {

		try {
			int result = Math.pow(number, power);
			if (expectedResult == result) {
				setResult(PASS);
			} else {
				setResult(FAIL);
				TestLog.debug("[TestCase18n] [execute] Expected result is "
						+ expectedResult);
			}
			TestLog.debug("[TestCase18n] [execute] The result of (" + number
					+ " ^ " + power + ") is " + result);
		} catch (GamesEngineException e) {
			TestLog
					.debug("Exception caught while performing multiplcation operation");
			if (power > 0) {
				setResult(FAIL);
			} else {
				setResult(PASS);
			}
		}

	}

	public void unInit() {
		System.gc();
		number = 0;
		power = 0;
	}
}
