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
 *  File Name               :  TestCase1j.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.sprite.ArcSprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Verify the Y value using getter and setter methods
 * 
 */
public class TestCase1j extends TestCase {

	private TestCaseParam testCaseParam = null;

	private ArcSprite arc;

	private int x, y, width, height, startAngle, arcAngle;

	private boolean testcasePassed = false;

	private boolean isFill;

	public boolean init(String sequenceId, TestCaseParam param) {
		testCaseParam = param;
		height = ParameterExtractor.getIntParamValue(testCaseParam, "height");
		startAngle = ParameterExtractor.getIntParamValue(testCaseParam,
				"startAngle");
		arcAngle = ParameterExtractor.getIntParamValue(testCaseParam,
				"arcAngle");
		isFill = ParameterExtractor.getStringParamValue(testCaseParam,
				"FillRequired").equals("true") ? true : false;
		x = ParameterExtractor.getIntParamValue(testCaseParam, "x");
		y = ParameterExtractor.getIntParamValue(testCaseParam, "y");
		width = ParameterExtractor.getIntParamValue(testCaseParam, "width");
		y = ParameterExtractor.getIntParamValue(testCaseParam, "y");
		return true;
	}

	public void execute() {

		arc = new ArcSprite(x, y, width, height, startAngle, arcAngle, isFill);
		arc.setY(y);

		if (y == arc.getY()) {
			testcasePassed = true;
		} else {
			TestLog.debug("[TestCase1j] [execute] Mismatch in the value in the "
					+ "retrieved value of y: Test case Failed");
			testcasePassed = false;
		}

		if (testcasePassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	public void unInit() {
		x = 0;
		y = 0;
		width = 0;
		height = 0;
		startAngle = 0;
		arcAngle = 0;
		arc = null;
		System.gc();
	}
}
