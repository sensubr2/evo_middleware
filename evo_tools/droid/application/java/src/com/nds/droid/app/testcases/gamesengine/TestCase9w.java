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
 *  File Name               :  TestCase9w.java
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
 * 
 * Validate the behavior of rectangular collision area with bounds
 * RectangleCollisionArea(xValue, yValue, width, height);
 * 
 */
public class TestCase9w extends TestCase {

	private TestCaseParam testCaseParam = null;

	private int testcaseType = -1;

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
		testcaseType = ParameterExtractor.getIntParamValue(testCaseParam,
				"testCaseType");
		return true;
	}

	public void execute() {
		if (testcaseType == 1) {

			try {
				new RectangleCollisionArea(xValue, yValue, width, height);
				testcasePassed = true;
			} catch (GamesEngineException e) {
				TestLog
						.debug("[TestCase9w] [execute] Exception caugth while creating rectangular collision area");
				testcasePassed = false;
			}
		} else {
			try {
				TestLog.debug("NEGATIVE::::WIDTH::" + width + " HEIGHT::"
						+ height);
				new RectangleCollisionArea(xValue, yValue, width, height);
				testcasePassed = false;
			} catch (GamesEngineException e) {
				testcasePassed = true;
				TestLog.debug(" EXCEPTION abc PASSED:::");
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
