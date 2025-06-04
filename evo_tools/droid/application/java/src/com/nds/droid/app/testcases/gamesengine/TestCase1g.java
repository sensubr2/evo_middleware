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
 *  File Name               :  TestCase1g.java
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
 * Validate the height values of Arc sprite constructor
 * 
 */
public class TestCase1g extends TestCase {
	TestCaseParam testCaseParam = null;
	ArcSprite Arc;
	int x, y, width, height, startAngle, arcAngle;
	boolean testcasePassed = false;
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
		 Arc = new ArcSprite(x, y, width, height, startAngle, arcAngle,
				 isFill);
		height = ParameterExtractor.getIntParamValue(testCaseParam, "height");
		return true;
	}

	public void execute() {
		Arc = new ArcSprite(x, y, width, height, startAngle, arcAngle, isFill);

		try {
		if (height == Arc.getHeight()) {
			testcasePassed = true;
		} else {
			TestLog
					.debug("[TestCase1g] [execute] Mismatch in height values: Test case failed");
			testcasePassed = false;
		}
		} catch(GamesEngineException e) {
			if(height < 0 ) {
				testcasePassed = true;
			} else {
				TestLog.debug("Games Engine Exception" + e.getErrorMessage());
				testcasePassed = false;
			}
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
		Arc = null;
		System.gc();
	}
}
