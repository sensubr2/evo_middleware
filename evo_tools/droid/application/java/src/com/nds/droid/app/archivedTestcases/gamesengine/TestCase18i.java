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
 *  File Name               :  TestCase18i.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import java.awt.Point;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.math.Math;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Perform the getAngle operation of Math library
 * 
 */
public class TestCase18i extends TestCase {

	private TestCaseParam testCaseParam = null;

	private int x1, x2, y1, y2;

	private Point p1, p2;

	public boolean init(String sequenceId, TestCaseParam param) {
		testCaseParam = param;
		x1 = ParameterExtractor.getIntParamValue(testCaseParam, "x1");
		y1 = ParameterExtractor.getIntParamValue(testCaseParam, "y1");
		x2 = ParameterExtractor.getIntParamValue(testCaseParam, "x2");
		y2 = ParameterExtractor.getIntParamValue(testCaseParam, "y2");
		p1 = new Point(x1, y1);
		p2 = new Point(x2, y2);
		return true;
	}

	public void execute() {
		try {
			int result = Math.getAngle(p1, p2);
			TestLog.debug("[TestCase18i] [execute] The result of getAngle for ("+x1+","+y1+") and ("+x2+","+y2+" is "
					+ result);
			if(result == ParameterExtractor.getIntParamValue(testCaseParam, "ExpectedResult")) {
				setResult(PASS);
			} else {
				setResult(FAIL);
			}
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase18i] [execute] Exception caught while performing get angle opearation");
			setResult(FAIL);
		}
	}

	public void unInit() {
		testCaseParam = null;
		x1 = 0;
		x2 = 0;
		y1 = 0;
		y2 = 0;
		p1 = null;
		p2 = null;
		System.gc();
	}

}
