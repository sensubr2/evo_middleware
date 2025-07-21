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
 *  File Name               :  TestCase19a.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import java.awt.Point;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.sprite.PolySprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Validate the get number of points of the polly sprite
 * 
 */
public class TestCase19a extends TestCase {
	TestCaseParam testcaseparam = null;

	private int x1, x2, x3, x4, x5, x6, y1, y2, y3, y4, y5, y6;

	public boolean init(String sequenceId, TestCaseParam param) {
		testcaseparam = param;
		TestLog.debug("Enterd in init");
		x1 = ParameterExtractor.getIntParamValue(testcaseparam, "x1");
		TestLog.debug("parameter value x1 is taken");
		x2 = ParameterExtractor.getIntParamValue(testcaseparam, "x2");
		TestLog.debug("parameter value x2 is taken");
		x3 = ParameterExtractor.getIntParamValue(testcaseparam, "x3");
		TestLog.debug("parameter value x3 is taken");
		x4 = ParameterExtractor.getIntParamValue(testcaseparam, "x4");
		TestLog.debug("parameter value x4 is taken");
		x5 = ParameterExtractor.getIntParamValue(testcaseparam, "x5");
		TestLog.debug("parameter value x5 is taken");
		x6 = ParameterExtractor.getIntParamValue(testcaseparam, "x6");
		TestLog.debug("parameter value x6 is taken");
		y1 = ParameterExtractor.getIntParamValue(testcaseparam, "y1");
		TestLog.debug("parameter value y1 is taken");
		y2 = ParameterExtractor.getIntParamValue(testcaseparam, "y2");
		TestLog.debug("parameter value y2 is taken");
		y3 = ParameterExtractor.getIntParamValue(testcaseparam, "y3");
		TestLog.debug("parameter value y3 is taken");
		y4 = ParameterExtractor.getIntParamValue(testcaseparam, "y4");
		TestLog.debug("parameter value y4 is taken");
		y5 = ParameterExtractor.getIntParamValue(testcaseparam, "y5");
		TestLog.debug("parameter value y5 is taken");
		y6 = ParameterExtractor.getIntParamValue(testcaseparam, "y6");
		TestLog.debug("parameter value y6 is taken");
		return true;
	}

	public void execute() {

		Point[] point = { new Point(x1, y1), new Point(x2, y2),
				new Point(x3, y3), new Point(x4, y4), new Point(x5, y5),
				new Point(x6, y6) };
		TestLog.debug("Length: " + point.length);
		PolySprite polysprite = new PolySprite(point, false);

		try {
			int numOfPoints = polysprite.getNumPoints();
			TestLog.debug("[TestCase19a] [execute] The number of points"
					+ numOfPoints + "The lenght of the points array is "
					+ point.length);

			if (numOfPoints == point.length) {
				TestLog
						.debug("[TestCase19a] [execute] All the vertices are properly set ");
				setResult(PASS);
			} else {
				TestLog
						.debug("[TestCase19a] [execute] Mismatch in the points vertices set and "
								+ "number of vertices recieved Expected is "
								+ point.length + " actual is " + numOfPoints);
				setResult(FAIL);
			}
		} catch (GamesEngineException e) {
			TestLog.debug("in executte(catch block) with positive test case");
			setResult(FAIL);
		}

	}

	public void unInit() {
		testcaseparam = null;
		x1 = 0;
		x2 = 0;
		x3 = 0;
		x4 = 0;
		x5 = 0;
		x6 = 0;
		y1 = 0;
		y2 = 0;
		y3 = 0;
		y4 = 0;
		y5 = 0;
		y6 = 0;
		System.gc();
	}

}
