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

import com.nds.core.gamesengine.sprite.RectangleSprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Invoke setBounds should not thrown any exception
 * 
 */
public class TestCase13d extends TestCase {

	private int x;

	private int y;

	private int height;

	private int width;

	public boolean init(String sequenceId, TestCaseParam param) {
		x = ParameterExtractor.getIntParamValue(param, "offsetX");

		y = ParameterExtractor.getIntParamValue(param, "offsetY");

		height = ParameterExtractor.getIntParamValue(param, "height");

		width = ParameterExtractor.getIntParamValue(param, "width");

		return true;
	}

	public void execute() {

		try {
			RectangleSprite rectangleSprite = new RectangleSprite();
			rectangleSprite.setBounds(x, y, width, height);
			setResult(PASS);
		} catch (Exception e) {
			TestLog
					.debug("[TestCase13b] [execute] Exception caught while creating a rectangle sprite"
							+ e.getMessage());
			setResult(FAIL);
		}

	}

	public void unInit() {
	}

}
