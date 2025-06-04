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
 *  File Name               :  TestCase16c.java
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
 * Validates the points of polygon collision area set using setPoint();
 * 
 */
public class TestCase16c extends TestCase {

	private TestCaseParam tCaseParam = null;

	private boolean testcasePassed = false;

	private final Point points[] = { null, null };

	private PolygonCollisionArea pca = new PolygonCollisionArea();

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
		pca = new PolygonCollisionArea(points);
		Point p[] = { null, null };
		try {
			testcasePassed = true;
			p = pca.getPoints();
			for (int i = 0; i < p.length; i++) {
				if ((points[i].x != p[i].x) || (points[i].y != p[i].y)) {
					TestLog
							.debug("[TestCase16c] [execute] The points set and retrieved are not matching");
					testcasePassed = false;
					break;
				}
				TestLog.debug("POINTS :::" + i + " ::" + p[i] + " Points[" + i
						+ "]" + points[i]);
			}

		} catch (Exception e) {
			testcasePassed = false;
			TestLog
					.debug("[TestCase16c] [execute] Exception caught while retrieving points");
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
