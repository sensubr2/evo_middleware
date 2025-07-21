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
 *  Task/Module Name        :  GamesEngine
 *  File Name               :  TestCase27j.java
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
 * set the fill color of Sprites should not thrown any exception
 * 
 */
public class TestCase27j extends TestCase {

	private Sprite currentSprite;

	public boolean init(String sequenceId, TestCaseParam param) {
		currentSprite = gamesengineSuite.getSpriteToBeTested(ParameterExtractor
				.getIntParamValue(param, "spriteType"));
		return true;
	}

	public void execute() {

		try {
			currentSprite.setFillColor(Color.BLACK);
			Color retrievedColors = currentSprite.getFillColor();
			if (retrievedColors != null) {
				setResult(PASS);
			} else {
				TestLog
						.debug("[TestCase27j] [execute] Failed to set the color for a sprite");
				setResult(FAIL);
			}
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase27j] [execute] GamesEngineException While setting a color for sprite");
			setResult(FAIL);
		}
	}

	public void unInit() {
		System.gc();
	}

}
