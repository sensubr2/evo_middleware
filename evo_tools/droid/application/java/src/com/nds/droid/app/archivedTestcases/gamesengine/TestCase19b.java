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
 *  File Name               :  TestCase19b.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import java.awt.Point;

import com.nds.core.gamesengine.sprite.PolySprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Validate the getPoints() API poly sprite
 * 
 */
public class TestCase19b extends TestCase {
	TestCaseParam testcaseparam = null;

	private int x1, x2, x3, x4, x5, x6, y1, y2, y3, y4, y5, y6;

	private Point[] point = { new Point(x1, y1), new Point(x2, y2),
			new Point(x3, y3), new Point(x4, y4), new Point(x5, y5),
			new Point(x6, y6) };

	int testcasetype = -1;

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
		testcasetype = ParameterExtractor.getIntParamValue(testcaseparam,
				"testcaseType");
		return true;
	}

	public void execute() {
		int i = 0;
		Point[] point = { new Point(x1, y1), new Point(x2, y2),
				new Point(x3, y3), new Point(x4, y4), new Point(x5, y5),
				new Point(x6, y6) };
		PolySprite psprite = new PolySprite(point, false);

		try {
			Point[] pointArray = psprite.getPoints();
			TestLog.debug("[TestCase19b] [execute] The length of the array"
					+ pointArray.length);

			if (point.length != pointArray.length) {
				TestLog
						.debug("[TestCase19b] [execute] The points set and retrieved"
								+ " points array does not match");
				setResult(FAIL);
			} else {
				for(i = 0; i < point.length; i++)
				{
					TestLog.debug(point[i].x + ", " + point[i].y + " ---"
							+ pointArray[i].x + ", " + pointArray[i].y);
					if((point[i].x != pointArray[i].x) || (point[i].y != pointArray[i].y))
					{
						// Should fail
						break;
					}
				}
				if(i == point.length)
				{
					setResult(PASS);
				}
				else
				{
					setResult(FAIL);
				}
			}

		} catch (Exception e) {
			TestLog
					.debug("[TestCase19b] [execute] Exception caught while get pointa");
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
		point = null;
		System.gc();
	}
	
}
