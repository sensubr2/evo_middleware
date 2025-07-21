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
 *  File Name               :  TestCase19e.java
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
 * Perform the poly sprite transform should not thrown any exception
 * 
 */
public class TestCase19e extends TestCase {

	private TestCaseParam testcaseparam = null;

	private int wrapX;

	private int wrapY;

	private int rotAngle;

	private int scaleX;

	private int scaleY;

	int x1 = 2, x2 = 4, x3 = 6, x4 = 8, x5 = 10, x6 = 2, y1 = 4, y2 = 6,
			y3 = 8, y4 = 10, y5 = 12, y6 = 4;

	Point[] point = { new Point(x1, y1), new Point(x2, y2), new Point(x3, y3),
			new Point(x4, y4), new Point(x5, y5), new Point(x6, y6) };

	PolySprite psprite = new PolySprite(point, false);

	boolean testcasePassed = false;

	int testcaseType = -1;

	public boolean init(String sequenceId, TestCaseParam param) {
		testcaseparam = param;
		TestLog.debug("Enterd in init");
		wrapX = ParameterExtractor.getIntParamValue(testcaseparam, "wrapX");
		TestLog.debug("parameter value wrapX is taken");
		wrapY = ParameterExtractor.getIntParamValue(testcaseparam, "wrapY");
		TestLog.debug("parameter value wrapY is taken");
		rotAngle = ParameterExtractor.getIntParamValue(testcaseparam,
				"rotAngle");
		TestLog.debug("parameter value rotAngle is taken");
		scaleX = ParameterExtractor.getIntParamValue(testcaseparam, "scaleX");
		TestLog.debug("parameter value scaleX is taken");
		scaleY = ParameterExtractor.getIntParamValue(testcaseparam, "scaleY");
		TestLog.debug("parameter value scaleY is taken");
		testcaseType = ParameterExtractor.getIntParamValue(testcaseparam,
				"testcaseType");
		return true;
	}

	public void execute() {

		try {
			PolySprite psprite = new PolySprite(point, true);
			psprite.transform(wrapX, wrapY, rotAngle, scaleX, scaleY);
			TestLog
					.debug("[TestCase19e] [execute] Transform operation completed");
			setResult(PASS);
		} catch (Exception e) {
			TestLog
					.debug("[TestCase19e] [execute] Excepion caught while peforming transform operation");
			setResult(FAIL);
		}

	}

	public void unInit() {
		wrapX = 0;
		wrapY = 0;
		rotAngle = 0;
		scaleX = 0;
		scaleY = 0;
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
		psprite = null;
		testcaseType = 0;
		System.gc();
	}

}
