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
 *  File Name               :  TestCase9u.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.collision.RectangleCollisionArea;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Validate the values set using setter methods of rectangular collision areas
 */
public class TestCase9u extends TestCase {

	private RectangleCollisionArea rca = null;

	private TestCaseParam testCaseParam = null;

	private boolean testcasePassed = false;

	private int xValue = 0;

	private int yValue = 0;

	private int width = 0;

	private int height = 0;

	public boolean init(String sequenceId, TestCaseParam param) {

		testCaseParam = param;
		xValue = ParameterExtractor.getIntParamValue(testCaseParam, "xValue");
		yValue = ParameterExtractor.getIntParamValue(testCaseParam, "yValue");
		width = ParameterExtractor.getIntParamValue(testCaseParam, "width");
		height = ParameterExtractor.getIntParamValue(testCaseParam, "height");
		return true;
	}

	public void execute() {
		TestLog.debug("execute::");

		try {
			rca = new RectangleCollisionArea(xValue, yValue, width, height);
			int tempHeight = rca.getHeight();
			int tempWidth = rca.getWidth();
			int x = rca.getOffsetX();
			int y = rca.getOffsetY();
			TestLog.debug("Height::" + tempHeight + " " + height + " Width::"
					+ width + " " + width + " X::" + x + " " + xValue + " :Y::"
					+ y + " " + yValue);
			if (tempHeight == height && tempWidth == width && x == xValue
					&& y == yValue) {
				testcasePassed = true;
			}
		} catch (GamesEngineException e) {
			TestLog.debug("[TestCase9u] [execute] GamesEngineException"
					+ e.getErrorMessage());
			setResult(FAIL);
		}

		if (testcasePassed) {
			setResult(PASS);
		} else {
			TestLog
					.debug("[TestCase9u] [execute] Mismatch in the value set and retrieved");
			setResult(FAIL);
		}

	}

	public void unInit() {
		System.gc();
	}

}
