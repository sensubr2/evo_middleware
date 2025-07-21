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
 *  File Name               :  TestCase7e.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import java.awt.Point;

import com.nds.core.gamesengine.sprite.LineSprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * validate the points using setter and getter methods of Line Sprite
 * 
 */
public class TestCase7e extends TestCase {
	TestCaseParam testcaseparam = null;

	int x1, x2, y1, y2, testcaseType = -1;

	boolean testcasePassed = false;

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
		LineSprite Lines = new LineSprite();
		Lines.setPoints(point1, point2);

		TestLog.debug("[TestCase7e] [execute] Orig points : ("+x1+", "+y1+"), ("+x2+", "+y2+")");
		TestLog.debug("[TestCase7e] [execute] Final points: ("
				+ Lines.getPoint1().x + ", " + Lines.getPoint1().y + "), ("
				+ Lines.getPoint2().x + ", " + Lines.getPoint2().y + ")");
		
		if ((point1.x == Lines.getPoint1().x)
				&& (point1.y == Lines.getPoint1().y)
				&& (point2.x == Lines.getPoint2().x)
				&& (point2.y == Lines.getPoint2().y)) {
			testcasePassed = true;
		} else {
			TestLog
					.debug("[TestCase7e] [execute] Mismatch in the value of the value set and the value retrieved");
			TestLog.debug("[TestCase7e] [execute] Point1 x value"
					+ Lines.getPoint1().x + "intial value" + point1.x);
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
		testcaseType = 0;
		System.gc();
	}

}
