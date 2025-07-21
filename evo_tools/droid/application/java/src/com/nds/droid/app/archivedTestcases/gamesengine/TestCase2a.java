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
 *  File Name               :  TestCase2a.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.collision.CircleCollisionArea;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Validate the creation of parameterized constructor of circle collision area.
 * 
 */
public class TestCase2a extends TestCase {

	private int xOffset;

	private int yOffset;

	private int radius;

	int testCaseType = -1;

	boolean testCasePassed = false;

	public boolean init(String sequenceId, TestCaseParam param) {

		xOffset = ParameterExtractor.getIntParamValue(param, "xOffset");
		yOffset = ParameterExtractor.getIntParamValue(param, "yOffset");
		radius = ParameterExtractor.getIntParamValue(param, "radius");
		testCaseType = ParameterExtractor.getIntParamValue(param,
				"testcaseType");
		return true;
	}

	public void execute() {

		if (testCaseType == 1) {
			TestLog.debug("[TestCase2a] [execute] Validating Positive values");
			try {
				new CircleCollisionArea(xOffset, yOffset, radius);
				testCasePassed = true;
			} catch (GamesEngineException e) {
				TestLog
						.debug("[TestCase2a] [execute] Exception caught during creation of constructor"
								+ e.getErrorMessage());
				testCasePassed = false;
			}
		} else {
			TestLog
					.debug("[TestCase2a] [execute] Validating the negative values");
			try {
				new CircleCollisionArea(xOffset, yOffset, radius);
				TestLog
						.debug("[TestCase2a] [execute] Circle collision created successfully Hence failing test case");
				testCasePassed = false;
			} catch (GamesEngineException e) {
				TestLog
						.debug("[TestCase2a] [execute] Exception caught during creation of constructor"
								+ e.getErrorMessage());
				testCasePassed = true;
			}
		}

		if (testCasePassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	public void unInit() {
		System.gc();
	}

}
