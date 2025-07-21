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
 *  Task/Module Name        :  GameEngine
 *  File Name               :  TestCase27o.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;


/**
 *Validate the pen width of a sprite
 */
public class TestCase27o extends TestCase {

	private Sprite currentSprite;

	private int penWidth;

	public boolean init(String sequenceId, TestCaseParam param) {
		currentSprite = gamesengineSuite.getSpriteToBeTested(ParameterExtractor
				.getIntParamValue(param, "spriteType"));
		penWidth = ParameterExtractor.getIntParamValue(param, "penWidth");
		return true;
	}

	public void execute() {
		try {
			currentSprite.setPenWidth(penWidth);

			if (penWidth == currentSprite.getPenWidth()) {
				setResult(PASS);
			} else {
				TestLog.debug("[TestCase27n] [execute] Expected pen width"
						+ penWidth + "actual width"
						+ currentSprite.getPenHeight());
			}
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase27n] [execute] GamesEngineException while validating pen height");
			setResult(FAIL);
		}
	}

	public void unInit() {
		System.gc();
	}

}
