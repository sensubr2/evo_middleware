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
 *  File Name               :  TestCase18c.java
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
 * Perform degree to radian conversion using math library
 */
public class TestCase18c extends TestCase {

	private TestCaseParam testCaseParam = null;

	private int degree;

	private int expectedRadianValue;

	public boolean init(String sequenceId, TestCaseParam param) {

		testCaseParam = param;
		degree = ParameterExtractor.getIntParamValue(testCaseParam, "degree");
		expectedRadianValue = ParameterExtractor.getIntParamValue(
				testCaseParam, "expectedRadianValue");
		return true;
	}

	public void execute() {

		try {
			int radianValue = Math.degToRad(degree);

			if (radianValue == expectedRadianValue) {
				setResult(PASS);
			} else {
				TestLog.debug("[TestCase18c] [execute] Expect value of degree"
						+ degree + "is" + expectedRadianValue + "Actual value"
						+ radianValue);
				setResult(FAIL);
			}
		} catch (GamesEngineException e) {
			setResult(FAIL);
			TestLog
					.debug("Exception caught while performing degree to radian  operation");
		}

	}

	public void unInit() {
		degree = 0;
		System.gc();
	}

}
