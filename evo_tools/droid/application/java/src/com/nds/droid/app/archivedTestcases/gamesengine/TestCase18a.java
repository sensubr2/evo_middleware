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
 *  File Name               :  TestCase18a.java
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
 * perform the cosine of various angle and validate the results with the actual
 * results
 * 
 */
public class TestCase18a extends TestCase {

	private int angle1;

	private int expectedAngle1;

	public boolean init(String sequenceId, TestCaseParam param) {
		angle1 = ParameterExtractor.getIntParamValue(param, "angle1");
		expectedAngle1 = ParameterExtractor.getIntParamValue(param,
				"expectedAngle1");
		return true;
	}

	public void execute() {

		if (Math.cosine(angle1) == expectedAngle1) {
			setResult(PASS);
		} else {
			TestLog.debug("COSINE VALUE OF 30:" + Math.cosine(30)
					+ "Expected value is 28377");
			TestLog.debug("COSINE VALUE OF 45:" + Math.cosine(45)
					+ "Excpected value is 23170");
			setResult(FAIL);
		}

	}

	public void unInit() {
		System.gc();
	}

}
