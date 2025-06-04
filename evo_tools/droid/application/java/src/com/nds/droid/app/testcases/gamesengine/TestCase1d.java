/* ***************************************************************************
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
 *  File Name               :  TestCase1d.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.sprite.ArcSprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Creation of arch sprite using parameterized constructor object should not
 * thrown any exception
 * 
 */
public class TestCase1d extends TestCase {

	private TestCaseParam testCaseParam = null;

	private int x, y, width, height, startAngle, arcAngle;

	private boolean testcasePassed = false;

	private boolean isFill;

	public boolean init(String sequenceId, TestCaseParam param) {
		testCaseParam = param;
		width = ParameterExtractor.getIntParamValue(testCaseParam, "width");
		height = ParameterExtractor.getIntParamValue(testCaseParam, "height");
		startAngle = ParameterExtractor.getIntParamValue(testCaseParam,
				"startAngle");
		arcAngle = ParameterExtractor.getIntParamValue(testCaseParam,
				"arcAngle");
		isFill = ParameterExtractor.getStringParamValue(testCaseParam,
		"FillRequired").equals("true") ? true : false;
		x = ParameterExtractor.getIntParamValue(testCaseParam, "x");
		y = ParameterExtractor.getIntParamValue(testCaseParam, "y");
		return true;
	}

	public void execute() {

		try {
			new ArcSprite(x, y, width, height, startAngle, arcAngle, isFill);
			testcasePassed = true;
			TestLog
					.debug("[TestCase1d] [execute] Successfuly created arc sprite object");
		} catch (Exception e) {
			testcasePassed = false;
			TestLog.debug("[TestCase1d] [execute] Exception caught while "
					+ "creating Arc sprite object: Test case Fail");
		}

		if (testcasePassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	public void unInit() {
		System.gc();
	}
}
