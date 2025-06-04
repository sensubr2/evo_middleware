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
 *  File Name               :  TestCase18q.java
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
 * Perform the tangent operation using Math library
 * 
 */
public class TestCase18q extends TestCase {
	TestCaseParam testCaseParam = null;

	boolean testcasePassed = false;

	int tanValue;

	private int expectedResult;

	public boolean init(String sequenceId, TestCaseParam param) {
		testCaseParam = param;
		tanValue = ParameterExtractor.getIntParamValue(testCaseParam, "radian");
		expectedResult = ParameterExtractor.getIntParamValue(testCaseParam, "expectedResult");
		return true;
	}

	public void execute() {
		try {

			int result = Math.tangent(tanValue);
			if (result == expectedResult) {
				setResult(PASS);
			} else {
				TestLog.debug("[TestCase18j] [execute] Expected result"
						+ expectedResult + "actual result" + result);
				setResult(FAIL);
			}		
		} catch (Exception e) {
			testcasePassed = false;
			TestLog
					.debug("[TestCase18q] [execute] Exception caught while performing i tangent operation");
			setResult(FAIL);
		}

	}

	public void unInit() {
		testCaseParam = null;
	}

}
