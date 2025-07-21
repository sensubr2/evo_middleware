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
 *  File Name               :  TestCase9t.java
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
 * Validate the behavior set methods of rectangular collision area Set the
 * positive values Exception should be thrown when negatives are set
 */
public class TestCase9t extends TestCase {

	private TestCaseParam testCaseParam = null;

	private RectangleCollisionArea rca = null;

	private int xValue = 0;

	private int yValue = 0;

	private int width = 0;

	private int height = 0;

	private int testCaseType = -1;

	private boolean testcasePassed = false;

	public boolean init(String sequenceId, TestCaseParam param) {

		testCaseParam = param;
		xValue = ParameterExtractor.getIntParamValue(testCaseParam, "xValue");
		yValue = ParameterExtractor.getIntParamValue(testCaseParam, "yValue");
		width = ParameterExtractor.getIntParamValue(testCaseParam, "width");
		height = ParameterExtractor.getIntParamValue(testCaseParam, "height");
		testCaseType = ParameterExtractor.getIntParamValue(testCaseParam,
				"testCaseType");
		return true;
	}

	public void execute() {
		rca = new RectangleCollisionArea();

		if (testCaseType == 1) {
			try {
				rca.setHeight(height);
				rca.setWidth(width);
				rca.setOffsetX(xValue);
				rca.setOffsetY(yValue);
				testcasePassed = true;
			} catch (GamesEngineException e) {
				testcasePassed = false;
			}
		} else {
			try {
				TestLog.debug("[TestCase9t] [execute] Set negative values");
				rca.setHeight(height);
				rca.setWidth(width);
				rca.setOffsetX(xValue);
				rca.setOffsetY(yValue);
				TestLog.debug("[TestCase9t] [execute] Values sucessfully set");
				testcasePassed = false;
			} catch (GamesEngineException e) {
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
