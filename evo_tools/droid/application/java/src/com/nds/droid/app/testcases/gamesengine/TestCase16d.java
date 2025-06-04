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
 *  File Name               :  TestCase16d.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import java.awt.Point;

import com.nds.core.gamesengine.collision.PolygonCollisionArea;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Create a polygon collision area using constructor
 * PolygonCollisionArea(point[] points)
 */
public class TestCase16d extends TestCase {

	TestCaseParam tCaseParam = null;

	boolean testcasePassed = false;
	Point points[] = { null, null };
	PolygonCollisionArea pca = new PolygonCollisionArea();

	public boolean init(String str, TestCaseParam tcp) {
		tCaseParam = tcp;

		int temp1 = ParameterExtractor.getIntParamValue(tCaseParam,
				"FirstPairFirstPoint");
		int temp2 = ParameterExtractor.getIntParamValue(tCaseParam,
				"FirstPairSecondPoint");
		int temp3 = ParameterExtractor.getIntParamValue(tCaseParam,
				"SecondPairFirstPoint");
		int temp4 = ParameterExtractor.getIntParamValue(tCaseParam,
				"SecondPairSecondPoint");

		points[0] = new Point(temp1, temp2);
		points[1] = new Point(temp3, temp4);
		return true;
	}

	public void execute() {

		try {
			pca = new PolygonCollisionArea(points);
			testcasePassed = true;
		} catch (Exception e) {
			testcasePassed = false;
			TestLog
					.debug("[TestCase16d] [execute] Exception caught while creating poygon collision area");
		}

		int type = pca.getType();
		TestLog.debug("TYPE :::" + type);
		if (testcasePassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

	public void unInit() {

	}
}
