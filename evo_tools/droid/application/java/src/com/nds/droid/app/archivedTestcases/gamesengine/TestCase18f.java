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
 *  File Name               :  TestCase18f.java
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
 * Perform the fixed PowerOf on two numbers using math library
 * 
 */
public class TestCase18f extends TestCase {

	private TestCaseParam testCaseParam = null;

	private int number, power;

	public boolean init(String sequenceId, TestCaseParam param) {
		testCaseParam = param;
		number = ParameterExtractor.getIntParamValue(testCaseParam, "num");
		power = ParameterExtractor.getIntParamValue(testCaseParam, "power");
		return true;
	}

	public void execute() {

		try {
			int result = Math.fixPow(Math.intToFix(number), power);
			int result1 = Math.fixPow(Math.intToFix(3), 5);
			setResult(PASS);
			TestLog.debug("[TestCase18f] [execute] The result of ("+number+" ^ " + power + ") is " + result);
			TestLog.debug("[TestCase18f] [execute] The result of (3.0f ^ 5) is " + result1);
		} catch (GamesEngineException e) {
			TestLog
					.debug("Exception caught while performing multiplcation operation");
			setResult(FAIL);
		}

	}

	public void unInit() {
		number = 0;
		power = 0;
		System.gc();
	}
}
