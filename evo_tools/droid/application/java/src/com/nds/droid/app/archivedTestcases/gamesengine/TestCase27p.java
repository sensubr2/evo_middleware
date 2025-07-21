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
 *  File Name               :  TestCase27p.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import java.awt.Point;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Validate the Position set for a sprite
 *
 */
public class TestCase27p extends TestCase {

	private Sprite currentSprite;

	private int x, y;

	public boolean init(String sequenceId, TestCaseParam param) {
		currentSprite = gamesengineSuite.getSpriteToBeTested(ParameterExtractor
				.getIntParamValue(param, "spriteType"));
		x = ParameterExtractor.getIntParamValue(param, "x");
		y = ParameterExtractor.getIntParamValue(param, "y");
		return true;
	}

	public void execute() {

		try {
			currentSprite.setPosition(x, y);
			Point retrievedPoint = currentSprite.getPosition();
			if (x == retrievedPoint.x && y == retrievedPoint.y) {
				setResult(PASS);
			} else {
				TestLog.debug("[TestCase27p] [execute] Actual values: x"
						+ retrievedPoint.x + "Y:" + retrievedPoint.y
						+ "Expected value x:" + x + "Y:" + y);
				setResult(FAIL);
			}

		} catch (GamesEngineException e) {
			TestLog.debug("[TestCase27p] [execute] GameEngineException"
					+ e.getErrorMessage());
			setResult(FAIL);
		}

	}

	public void unInit() {
		System.gc();
	}

}
