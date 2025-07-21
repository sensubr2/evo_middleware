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
 *  File Name               :  TestCase18h.java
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
 * perform fix to integer conversion
 * 
 */
public class TestCase18h extends TestCase {

	private TestCaseParam testCaseParam = null;

	private int intnum,expectedResult;

	public boolean init(String sequenceId, TestCaseParam param) {

		testCaseParam = param;
		intnum = ParameterExtractor.getIntParamValue(testCaseParam, "intnum");
		expectedResult = ParameterExtractor.getIntParamValue(testCaseParam, "expectedResult");
		return true;
	}

	public void execute() {
		int result = Math.fixToInt(intnum);

		try {
			if(result == expectedResult) {
			setResult(PASS);
			} else {
				TestLog.debug("[TestCase18h] [execute] Expected result +"
						+ expectedResult + "actual result" + result);
				setResult(FAIL);
			}
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase18h] [execute] Exception caught performing Fix to int");
			setResult(FAIL);
		}
	}

	public void unInit() {
		testCaseParam = null;
		intnum = 0;
		System.gc();
	}

}
