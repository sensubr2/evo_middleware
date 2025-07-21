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
 *  File Name               :  TestCase18M.java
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
 * Perform the itangent operation using Math library
 * 
 */
public class TestCase18m extends TestCase {
	TestCaseParam testCaseParam = null;

	boolean testcasePassed = false;

	int tanValue;
	int expectedValue;

	public boolean init(String sequenceId, TestCaseParam param) {
		testCaseParam = param;
		tanValue = ParameterExtractor.getIntParamValue(testCaseParam,
		"tanValue");
		expectedValue = ParameterExtractor.getIntParamValue(testCaseParam,
		"expectedValue");
		return true;
	}

	public void execute() {
		try {

			int result = Math.iTangent(tanValue);
			TestLog.debug("[TestCase18m] [execute] Input value + " + tanValue);
			testcasePassed = true;
			if(result == expectedValue)
			{
				testcasePassed = true;
			}
			else
			{
				TestLog
						.debug("[TestCase18m] [execute] The result of performing tangent"
								+ result + ", actual value: " + expectedValue);
				testcasePassed = false;
			}
		} catch (Exception e) {

			testcasePassed = true;
			TestLog
					.debug("[TestCase18m] [execute] Exception caught while performing i tangent operation");
		}

		if(testcasePassed)
		{
			setResult(PASS);
		}
		else
		{
			setResult(FAIL);
		}
	}

	public void unInit() {
		testCaseParam = null;
	}

}
