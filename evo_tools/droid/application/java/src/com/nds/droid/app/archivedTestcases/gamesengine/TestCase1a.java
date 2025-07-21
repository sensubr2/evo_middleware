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
 *  File Name               :  TestCase1a.java
 *  Author                  :  Prathik R 
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.sprite.ArcSprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Test case to verify the creation of constructor of ARC sprite ArcSprite(int
 * width, int height,int startAngle, int arcAngle, boolean fill)
 */
public class TestCase1a extends TestCase {

	private TestCaseParam testCaseParam = null;

	private int width, height, startAngle, arcAngle;
	
	private boolean isFill;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("[TestCase1a] [init] Executing test1a");
		testCaseParam = param;
		width = ParameterExtractor.getIntParamValue(testCaseParam, "width");
		height = ParameterExtractor.getIntParamValue(testCaseParam, "height");
		startAngle = ParameterExtractor.getIntParamValue(testCaseParam,
				"startAngle");
		arcAngle = ParameterExtractor.getIntParamValue(testCaseParam,
				"arcAngle");
		isFill = ParameterExtractor.getStringParamValue(testCaseParam,
				"FillRequired").equals("true") ? true : false;
		TestLog.debug("[TestCase1a] [init] width" + width + "height" + height
				+ "start angle" + startAngle + "arc angle" + arcAngle
				);
		return true;
	}

	public void execute() {

		try {
			new ArcSprite(width, height, startAngle, arcAngle, isFill);
			setResult(PASS);
		} catch (Exception e) {
			TestLog.debug("[TestCase1a] [execute] Exception caught"
					+ e.getMessage());
			setResult(FAIL);
		}

	}

	public void unInit() {
		System.gc();
	}

}
