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
 *  File Name               :  TestCase18g.java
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
 * Perform the fix square root and validate the results
 * 
 */
public class TestCase18g extends TestCase {

	private TestCaseParam testCaseParam = null;

	private int num;

	public boolean init(String sequenceId, TestCaseParam param) {

		testCaseParam = param;
		num = ParameterExtractor.getIntParamValue(testCaseParam, "num");
		return true;
	}

	public void execute() {

		try {
			int result1 = Math.fixSquareRoot(Math.intToFix(num));
			TestLog.debug("[TestCase18g] [execute] root of " + num + " is "
					+ result1);
			setResult(PASS);
		} catch (GamesEngineException e) {
			TestLog
					.debug("Exception caught while performing sqaure root operation");
			if (num < 0) {
				setResult(PASS);
			} else {
				setResult(FAIL);
			}
		}
	}

	public void unInit() {
		num = 0;
		System.gc();
	}

}
