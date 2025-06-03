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
 *  File Name               :  TestCase7c.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import java.awt.Point;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.sprite.LineSprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * The setPoints API of LineSprite class should not thrown any exception
 * 
 */
public class TestCase7c extends TestCase {
	TestCaseParam testcaseparam = null;

	private int x1, x2, y1, y2;

	public boolean init(String sequenteId, TestCaseParam param) {
		testcaseparam = param;
		TestLog.debug("Enterd in init");
		x1 = ParameterExtractor.getIntParamValue(testcaseparam, "x1");
		TestLog.debug("parameter value x1 is taken");
		x2 = ParameterExtractor.getIntParamValue(testcaseparam, "x2");
		TestLog.debug("parameter value x2 is taken");
		y1 = ParameterExtractor.getIntParamValue(testcaseparam, "y1");
		TestLog.debug("parameter value y1 is taken");
		y2 = ParameterExtractor.getIntParamValue(testcaseparam, "y2");
		TestLog.debug("parameter value y2 is taken");
		return true;
	}

	public void execute() {

		Point point1 = new Point(x1, y1);
		Point point2 = new Point(x2, y2);
		LineSprite Lines = new LineSprite(x1, y1, x2, y2);
		try {
			Lines.setPoints(point1, point2);
			TestLog.debug("In execute(try block) with positive test case");
			setResult(PASS);
		} catch (GamesEngineException e) {
			TestLog.debug("in execute(catch block) with positive test case");
			setResult(FAIL);
		}

	}

	public void unInit() {
		x1 = 0;
		x2 = 0;
		y1 = 0;
		y2 = 0;
		System.gc();
	}

}
