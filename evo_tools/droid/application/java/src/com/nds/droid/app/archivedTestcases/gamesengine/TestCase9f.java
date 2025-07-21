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
 *  File Name               :  TestCase9f.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import java.awt.Point;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.collision.RectangleCollisionArea;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * The getOffsetPosition of rectangle should not thrown any exception
 * 
 */
public class TestCase9f extends TestCase {

	private int point1;

	private int point2;

	public boolean init(String sequenceId, TestCaseParam param) {
		point1 = ParameterExtractor.getIntParamValue(param, "point1");
		point2 = ParameterExtractor.getIntParamValue(param, "point2");
		return true;
	}

	public void execute() {
		RectangleCollisionArea rectangleCollisionArea = new RectangleCollisionArea();
		Point offsetPosition = new Point(point1, point2);
		try {
			rectangleCollisionArea.setOffsetPosition(offsetPosition);
			rectangleCollisionArea.getOffsetPosition();
			setResult(PASS);
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase9f] [execute] Exception caught while setting offsetPosition");
			setResult(FAIL);
		}
	}

	public void unInit() {
		System.gc();
	}

}
