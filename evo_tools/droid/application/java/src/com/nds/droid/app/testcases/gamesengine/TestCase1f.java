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
 *  File Name               :  TestCase1f.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.sprite.ArcSprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * To perform Transform operation on arc sprite object with given parameters
 * 
 */
public class TestCase1f extends TestCase {

	private TestCaseParam testCaseParam = null;

	private int wrapX, wrapY, rotAngle, scaleX, scaleY, x, y, width, height,
			startAngle, arcAngle;

	private boolean testcasePassed = false;

	private int testcaseType = -1;

	private ArcSprite Arc;

	private boolean isFill;

	public boolean init(String sequenceId, TestCaseParam param) {
		testCaseParam = param;
		wrapX = ParameterExtractor.getIntParamValue(testCaseParam, "wrapX");
		wrapY = ParameterExtractor.getIntParamValue(testCaseParam, "wrapY");
		rotAngle = ParameterExtractor.getIntParamValue(testCaseParam,
				"rotAngle");
		scaleX = ParameterExtractor.getIntParamValue(testCaseParam, "scaleX");
		scaleY = ParameterExtractor.getIntParamValue(testCaseParam, "scaleY");
		testcaseType = ParameterExtractor.getIntParamValue(testCaseParam,
				"testcaseType");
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
		 Arc = new ArcSprite(x, y, width, height, startAngle, arcAngle,
				 isFill);
		return true;
	}

	public void execute() {
		if (testcaseType == 1) {
			try {
				Arc.transform(wrapX, wrapY, rotAngle, scaleX, scaleY);
				testcasePassed = true;
				TestLog
						.debug("[TestCase1f] [execute] Sucessfully transformed ARC sprite");
			} catch (Exception e) {
				testcasePassed = false;
			}
		} else {
			try {
				Arc.transform(wrapX, wrapY, rotAngle, scaleX, scaleY);
				testcasePassed = false;
				TestLog
						.debug("[TestCase1f] [execute] Test Case Failed: Transformed with negative value");
			} catch (GamesEngineException e) {
				TestLog
						.debug("[TestCase1f] [execute] Exception caught: Testcase passed");
				testcasePassed = true;
			}
		}

		if (testcasePassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

	public void unInit() {
		wrapX = 0;
		wrapY = 0;
		rotAngle = 0;
		scaleX = 0;
		scaleY = 0;
		x = 0;
		y = 0;
		width = 0;
		height = 0;
		startAngle = 0;
		arcAngle = 0;
		testcaseType = 0;
		Arc = null;
		System.gc();
	}
}
