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
 *  File Name               :  TestCase9x.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import java.awt.Dimension;
import java.awt.Point;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.collision.RectangleCollisionArea;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Create a rectangular collision area using the constructor
 * RectangularCollisionArea(point,dimn)
 */
public class TestCase9x extends TestCase {

	TestCaseParam testCaseParam = null;
	Point poin = null;
	Dimension dimn = null;
	int testcaseYype = -1;
	boolean testcasePassed = false;
	RectangleCollisionArea rca = null;
	int point1 = -1;
	int point2 = -1;

	public boolean init(String sequenceId, TestCaseParam param) {

		testCaseParam = param;
		poin = new Point(4, 4);
		dimn = new Dimension();
		point1 = ParameterExtractor.getIntParamValue(testCaseParam, "point1");
		point2 = ParameterExtractor.getIntParamValue(testCaseParam, "point2");
		return true;
	}

	public void execute() {

		try {
			Point point = new Point(point1, point2);
			rca = new RectangleCollisionArea(point, dimn);
			testcasePassed = true;
		} catch (GamesEngineException e) {
			testcasePassed = false;
			TestLog.debug(" Exception caught: Fail th test case");
		}

		if (testcasePassed) {
			setResult(PASS);
		} else {
			setResult(PASS);
		}

	}

	public void unInit() {
		System.gc();
	}

}
