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
 *  File Name               :  TestCase2f.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.sprite.CollisionSprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Validate the offset y of a 
 * 
 */
public class TestCase2f extends TestCase {

	private TestCaseParam testCaseParam = null;

	private CollisionSprite Cls;

	private int wrapX, wrapY, rotAngle, scaleX, scaleY;

	private boolean testcasePassed = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		testCaseParam = param;
		wrapX = ParameterExtractor.getIntParamValue(testCaseParam, "wrapX");
		wrapY = ParameterExtractor.getIntParamValue(testCaseParam, "wrapY");
		rotAngle = ParameterExtractor.getIntParamValue(testCaseParam,
				"rotAngle");
		scaleX = ParameterExtractor.getIntParamValue(testCaseParam, "scaleX");
		scaleY = ParameterExtractor.getIntParamValue(testCaseParam, "scaleY");
		return true;
	}

	public void execute() {

		try {
			Cls = new CollisionSprite();
			Cls.transform(wrapX, wrapY, rotAngle, scaleX, scaleY);
			testcasePassed = true;
		} catch (Exception e) {
			TestLog.debug("[TestCase2f] [execute] Exception caught "
					+ "while performing transform operation: Test case failed");
			testcasePassed = false;
		}

		if (testcasePassed) {
			TestLog.debug("passed ");
			setResult(PASS);
		} else {
			TestLog.debug("FAILED ");
			setResult(FAIL);
		}
	}

	public void unInit() {
		System.gc();
		wrapX = 0;
		wrapY = 0;
		rotAngle = 0;
		scaleX = 0;
		scaleY = 0;
		Cls = null;
	}
}
