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
 *  File Name               :  TestCase13b.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.sprite.RectangleSprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

public class TestCase13b extends TestCase {

	private int x;

	private int y;

	private int height;

	private int width;

	private boolean fill;

	public boolean init(String sequenceId, TestCaseParam param) {
		x = ParameterExtractor.getIntParamValue(param, "offsetX");
		TestLog.debug("[TestCase13b] [init] The value of x" + x);
		y = ParameterExtractor.getIntParamValue(param, "offsetY");
		TestLog.debug("[TestCase13b] [init] the value of y" + y);
		height = ParameterExtractor.getIntParamValue(param, "height");
		TestLog.debug("[TestCase13b] [init] the value of height" + height);
		width = ParameterExtractor.getIntParamValue(param, "width");
		TestLog.debug("[TestCase13b] [init] the value of the width" + width);
		fill = ParameterExtractor.getStringParamValue(param, "fill").equals(
				"true") ? true : false;
		TestLog.debug("[TestCase13b] [init] the value of the fill is " + fill);
		return true;
	}

	public void execute() {

		try {
			new RectangleSprite(x, y, width, height, fill);
			setResult(PASS);
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase13b] [execute] Exception caught while creating a rectangle sprite"
							+ e.getMessage());
			setResult(FAIL);
		}

	}

	public void unInit() {
		System.gc();
	}

}
