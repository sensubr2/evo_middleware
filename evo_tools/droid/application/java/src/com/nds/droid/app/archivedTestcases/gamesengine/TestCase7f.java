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
 *  File Name               :  TestCase7f.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.sprite.LineSprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Invoke the transform call on Line sprite API should not thrown any Exception
 * 
 */
public class TestCase7f extends TestCase {

	private TestCaseParam testcaseparam = null;

	private int wrapX, wrapY, rotAngle, scaleX, scaleY;

	private int y1 = 0;

	private int x1 = 0;

	private int x2 = 0;

	private int y2 = 0;

	boolean testcasePassed = false;

	public boolean init(String sequenteId, TestCaseParam param) {
		testcaseparam = param;
		TestLog.debug("Enterd in init");
		x1 = ParameterExtractor.getIntParamValue(testcaseparam, "x1");
		x2 = ParameterExtractor.getIntParamValue(testcaseparam, "x2");
		y1 = ParameterExtractor.getIntParamValue(testcaseparam, "y1");
		y2 = ParameterExtractor.getIntParamValue(testcaseparam, "y2");
		wrapX = ParameterExtractor.getIntParamValue(testcaseparam, "wrapX");
		wrapY = ParameterExtractor.getIntParamValue(testcaseparam, "wrapY");
		rotAngle = ParameterExtractor.getIntParamValue(testcaseparam,
				"rotAngle");
		scaleX = ParameterExtractor.getIntParamValue(testcaseparam, "scaleX");
		scaleY = ParameterExtractor.getIntParamValue(testcaseparam, "scaleY");
		return true;
	}

	public void execute() {

		LineSprite Lines = new LineSprite(x1, y1, x2, y2);
		try {
			Lines.transform(wrapX, wrapY, rotAngle, scaleX, scaleY);
			testcasePassed = true;
			TestLog.debug("In execute(try block) with positive test case");

		} catch (GamesEngineException e) {
			TestLog.debug("in executte(catch block) with positive test case");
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
		x1 = 0;
		x2 = 0;
		y1 = 0;
		y2 = 0;
		wrapX = 0;
		wrapY = 0;
		rotAngle = 0;
		scaleX = 0;
		scaleY = 0;
		System.gc();
	}

}
