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
 *  File Name               :  TestCase27m.java.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import java.awt.Color;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 *   
 *  Validate the pen color of a sprite 
 */
public class TestCase27m extends TestCase {

	private Sprite currentSprite;

	public boolean init(String sequenceId, TestCaseParam param) {
		currentSprite = gamesengineSuite.getSpriteToBeTested(ParameterExtractor
				.getIntParamValue(param, "spriteType"));
		return true;
	}

	public void execute() {
		try {
			currentSprite.setPenColor(Color.blue);
			TestLog.debug("The properties of blue is  red"
					+ Color.blue.getRed() + "Green" + Color.blue.getGreen()
					+ "Blue" + Color.blue.getBlue() + "Alpha"
					+ Color.blue.getAlpha());
			Color currentColor = currentSprite.getPenColor();
			if (Color.blue.getRed() == currentColor.getRed()
					&& Color.blue.getGreen() == currentColor.getGreen()
					&& Color.blue.getBlue() == currentColor.getBlue()) {
			setResult(PASS);
			} else {
				TestLog.debug("The properties of blue is  red"
						+ Color.blue.getRed() + "Green" + Color.blue.getGreen()
						+ "Blue" + Color.blue.getBlue() + "Alpha"
						+ Color.blue.getAlpha() + "actual colors expected is " + currentColor);
				setResult(FAIL);
			}
		} catch (GamesEngineException e) {
			TestLog.debug("[TestCase27m] [execute] GamesEngineException"
					+ e.getErrorMessage());
			setResult(FAIL);
		}
	}

	public void unInit() {
		System.gc();
	}

}
