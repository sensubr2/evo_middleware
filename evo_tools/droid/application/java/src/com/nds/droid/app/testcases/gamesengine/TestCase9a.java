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
 *  File Name               :  TestCase9a.java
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
 * Create a rectangle collision object using constructor
 * RectangleCollisionArea(int offsetX, int offsetY, int width, int height)
 * 
 */
public class TestCase9a extends TestCase {
	RectangleCollisionArea rca = null;
	TestCaseParam testCaseParam = null;
	int x = 0;
	int y = 0;
	int width = 0;
	int height = 0;
	int testcaseYype = -1;
	Rectangle rect = null;
	boolean testcasePassed = false;

	public boolean init(String sequenceId, TestCaseParam param) {

		testCaseParam = param;
		x = ParameterExtractor.getIntParamValue(testCaseParam, "xValue");
		y = ParameterExtractor.getIntParamValue(testCaseParam, "yValue");
		width = ParameterExtractor.getIntParamValue(testCaseParam, "width");
		height = ParameterExtractor.getIntParamValue(testCaseParam, "height");
		testcaseYype = ParameterExtractor.getIntParamValue(testCaseParam,
				"testCaseType");

		return true;
	}

	public void execute() {

		if (testcaseYype == 1) {

			try {
				rca = new RectangleCollisionArea(x, y, width, height);
				testcasePassed = true;
			} catch (GamesEngineException e) {
				TestLog
						.debug(" [TEstCase9a] [execute] Exception caught while creation of Rectangle Collision area object Fail the test case");
			}
		} else {
			try {
				rect = new Rectangle(x, y, width, height);
				rca = new RectangleCollisionArea(rect);
			} catch (GamesEngineException e) {
				testcasePassed = true;
				TestLog.debug("[TsstCase9a] [execute] Passing the test case");
				TestLog.debug(" Pass the test case since exception is caught");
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
