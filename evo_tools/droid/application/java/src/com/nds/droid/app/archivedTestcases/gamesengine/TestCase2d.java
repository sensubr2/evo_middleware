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
 *  File Name               :  TestCase2d.java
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
 * Set the radius values of circle collision area
 * 
 */
public class TestCase2d extends TestCase {

	private int xOffset = 0;

	private int yOffset = 0;

	private int radius = 0;

	private boolean xySet = false;

	private boolean testCasePassed = false;

	private TestCaseParam tcParam = null;

	private CircleCollisionArea circColnAreaWithEmptyConstr = null;

	int testCaseType = -1;

	public boolean init(String str, TestCaseParam tcp) {
		tcParam = tcp;
		xOffset = ParameterExtractor.getIntParamValue(tcParam, "xOffset");
		yOffset = ParameterExtractor.getIntParamValue(tcParam, "yOffset");
		radius = ParameterExtractor.getIntParamValue(tcParam, "radius");
		testCaseType = ParameterExtractor.getIntParamValue(tcParam,
				"testCaseType");
		return true;
	}

	public void execute() {

		createObject();

		setXYParams();

		setRadius();
		TestLog.debug(" [TestCase2d] [execute] XOFFSET::" + xOffset
				+ " YOFFSET::" + yOffset + "  RADIUS::" + radius);
		TestLog.debug("[TestCase2d] [execute] XYSET:::" + xySet
				+ " radiusSet:::" + testCasePassed);

		if (testCasePassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	public void createObject() {
		try {
			circColnAreaWithEmptyConstr = new CircleCollisionArea();
		} catch (Exception e) {
			TestLog
					.debug(" [TestCase2d] [execute] FAILED while Creating CircleCollisionArea object:");
			testCasePassed = false;
		}

	}

	public void setXYParams() {
		try {
			circColnAreaWithEmptyConstr.setOffset(xOffset, yOffset);
			xySet = true;
		} catch (Exception e) {

			TestLog
					.debug(" [TestCase2d] [setXYParams] Exception FAILED while settin"
							+ "g X & Y OFFSET::");
			testCasePassed = false;
		}
	}

	public void setRadius() {

		if (radius >= 0) {
			try {
				circColnAreaWithEmptyConstr.setRadius(radius);
				testCasePassed = true;
			} catch (GamesEngineException e) {
				testCasePassed = false;
				TestLog
						.debug("[TestCase2d] [setXYParams] FAILED while setting RADIUS::");
			}
		} else {
			try {
				circColnAreaWithEmptyConstr.setRadius(radius);
				testCasePassed = false;
			} catch (GamesEngineException e) {
				TestLog
						.debug("[TestCase2d] [setRadius] Games Engine Exception caught test case passed"
								+ e.getMessage());
				testCasePassed = true;

			}
		}
	}

	public void unInit() {
		System.gc();
	}
}
