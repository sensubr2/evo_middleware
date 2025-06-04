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
 *  File Name               :  TestCase18p.java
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
 * Perform radian to degree conversion using math library
 * 
 */
public class TestCase18p extends TestCase {
	TestCaseParam testCaseParam = null;

	private int radian;

	private int expectedResult;

	public boolean init(String sequenceId, TestCaseParam param) {

		testCaseParam = param;
		radian = ParameterExtractor.getIntParamValue(testCaseParam, "radian");
		expectedResult = ParameterExtractor.getIntParamValue(testCaseParam, "expectedResult");
		TestLog.debug("In init method");
		return true;
	}

	public void execute() {

		try {
			int result = Math.radTodeg(radian);
			if (result == expectedResult) {
				setResult(PASS);
			} else {
				TestLog.debug("[TestCase18j] [execute] Expected result"
						+ expectedResult + "actual result" + result);
				setResult(FAIL);
			}		
		} catch (Exception e) {
			setResult(FAIL);
			TestLog
					.debug("[TestCase18p] [execute] Exception caught while perform radian to degree conversion");
		}

	}

	public void unInit() {
		testCaseParam = null;
	}

}
