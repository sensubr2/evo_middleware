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
 *  File Name               :  TestCase27r.java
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
 * The width of the sprite should not be 0 
 *
 */
public class TestCase27r extends TestCase {

	private Sprite currentSprite;

	public boolean init(String sequenceId, TestCaseParam param) {
		currentSprite = gamesengineSuite.getSpriteToBeTested(ParameterExtractor
				.getIntParamValue(param, "spriteType"));
		return true;
	}

	public void execute() {
		try {
			TestLog.debug("[TestCase27r] [execute] The width of the sprite" + currentSprite.getWidth());
			if (currentSprite.getWidth() != 0) {
				setResult(PASS);
			} else {
				TestLog
						.debug("[TestCase27q] [execute] The size of the sprite cannot be 0");
				setResult(FAIL);
			}
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase27q] [execute] GamesEngineException whle retrieveing size of a sprite"
							+ e.getErrorMessage());
			setResult(FAIL);
		}
	}

	public void unInit() {
		System.gc();
	}

}
