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
 *  File Name               :  TestCase9v.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import java.awt.Rectangle;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.collision.RectangleCollisionArea;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Validate the behavior of rectangular collision constructor area with bounds
 * 
 */
public class TestCase9v extends TestCase {

	private RectangleCollisionArea rca = null;

	private TestCaseParam testCaseParam = null;

	private int x = 0;

	private int y = 0;

	private int width = 0;

	private int height = 0;

	private int testcaseType = -1;

	private Rectangle rect = null;

	private boolean testcasePassed = false;

	public boolean init(String sequenceId, TestCaseParam param) {

		testCaseParam = param;
		x = ParameterExtractor.getIntParamValue(testCaseParam, "xValue");
		y = ParameterExtractor.getIntParamValue(testCaseParam, "yValue");
		width = ParameterExtractor.getIntParamValue(testCaseParam, "width");
		height = ParameterExtractor.getIntParamValue(testCaseParam, "height");
		testcaseType = ParameterExtractor.getIntParamValue(testCaseParam,
				"testCaseType");
		TestLog.debug("[TestCase9v] [init] test case type" + testcaseType);
		return true;
	}

	public void execute() {

		if (testcaseType == 1) {

			try {
				rect = new Rectangle(x, y, width, height);
				rca = new RectangleCollisionArea(rect);
				testcasePassed = true;
			} catch (GamesEngineException e) {
				testcasePassed = false;
				TestLog
						.debug("[TestCase9v] [execute] Exception caught while ceating rectangular collision object bounds");
			}
		} else {
			try {
				TestLog
						.debug("[TestCase9v] [execute] set the negative hieght values");
				rect = new Rectangle(x, y, width, height);
				rca = new RectangleCollisionArea(rect);
				testcasePassed = false;
			} catch (GamesEngineException e) {
				TestLog.debug("[TestCase9v] [execute] Passing the test case");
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
		System.gc();
	}

}
