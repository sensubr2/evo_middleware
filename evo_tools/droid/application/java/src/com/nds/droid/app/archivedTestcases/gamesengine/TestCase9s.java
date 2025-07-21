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
 *  File Name               :  TestCase9s.java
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
 * 
 * Validate the bounds of the rectangular collision area
 * 
 */
public class TestCase9s extends TestCase {

	private TestCaseParam testCaseParam = null;

	private RectangleCollisionArea rca = null;

	private Rectangle rect = null;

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
		return true;
	}

	public void execute() {
		rect = new Rectangle(xValue, yValue, width, height);
		rca = new RectangleCollisionArea(rect);
		int rectHeight = 0;
		int rectWidth = 0;
		int rectX = 0;
		int rectY = 0;

		try {
			Rectangle rect1 = rca.getBounds();
			rectHeight = rect1.height;
			rectWidth = rect1.width;
			rectX = rect1.x;
			rectY = rect1.y;

			if (rectHeight == height && rectWidth == width && rectX == xValue
					&& rectY == yValue) {
				setResult(PASS);
			} else {
				TestLog.debug("[TestCase9s] [execute] Mismatch "
						+ "in the bounds set and bounds retrieved");
				setResult(FAIL);
			}
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase9s] [execute] Exception caught while perfroming get bound operation");
			setResult(FAIL);
		}

	}

	public void unInit() {
		System.gc();
	}

}
