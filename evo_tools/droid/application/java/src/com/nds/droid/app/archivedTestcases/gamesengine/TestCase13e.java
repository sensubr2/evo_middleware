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
 *  Task/Module Name        :  VOD
 *  File Name               :  TestCase13e.java.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import java.awt.Point;
import java.awt.Rectangle;

import com.nds.core.gamesengine.sprite.RectangleSprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

public class TestCase13e extends TestCase {

	private Rectangle rectangle;

	public boolean init(String sequenceId, TestCaseParam param) {

		int x = ParameterExtractor.getIntParamValue(param, "offsetX");

		int y = ParameterExtractor.getIntParamValue(param, "offsetY");

		Point point = new Point(x, y);

		rectangle = new Rectangle(point);

		return true;
	}

	public void execute() {

		RectangleSprite rectangleSprite = new RectangleSprite();
		try {
			rectangleSprite.setBounds(rectangle);
			setResult(PASS);
		} catch (Exception e) {
			TestLog.debug("[TestCase13e] [execute] " + e.getMessage());
			setResult(FAIL);
		}

	}

	public void unInit() {
	}

}
