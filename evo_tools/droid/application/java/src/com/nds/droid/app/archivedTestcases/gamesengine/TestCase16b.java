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
 *  File Name               :  TestCase16b.java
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
 * Create a polygon collision area and set points should not thrown any
 * exception
 */
public class TestCase16b extends TestCase {

	private TestCaseParam tCaseParam = null;

	private PolygonCollisionArea pca = null;

	private final Point points[] = { null, null };

	private boolean testcasePassed = false;

	public boolean init(String str, TestCaseParam tcp) {
		tCaseParam = tcp;

		int point1 = ParameterExtractor.getIntParamValue(tCaseParam,
				"FirstPairFirstPoint");
		int point2 = ParameterExtractor.getIntParamValue(tCaseParam,
				"FirstPairSecondPoint");
		int point3 = ParameterExtractor.getIntParamValue(tCaseParam,
				"SecondPairFirstPoint");
		int point4 = ParameterExtractor.getIntParamValue(tCaseParam,
				"SecondPairSecondPoint");

		points[0] = new Point(point1, point2);
		points[1] = new Point(point3, point4);
		return true;
	}

	public void execute() {
		pca = new PolygonCollisionArea();

		try {
			pca.setPoints(points);
			testcasePassed = true;
		} catch (Exception e) {
			testcasePassed = false;
			TestLog
					.debug("[TestCase16b] [execute] Exception caught while set points");
		}

		if (testcasePassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

	public void unInit() {

	}
}
