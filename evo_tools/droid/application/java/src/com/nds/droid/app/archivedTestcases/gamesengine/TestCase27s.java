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
 *  File Name               :  TestCase27s.java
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
 * Validate the X position of Sprite 
 *
 */
public class TestCase27s extends TestCase {

	private Sprite currentSprite;

	private int x;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		currentSprite = gamesengineSuite.getSpriteToBeTested(ParameterExtractor
				.getIntParamValue(param, "spriteType"));
		x = ParameterExtractor.getIntParamValue(param, "x");
		return true;
	}

	public void execute() {
		try {
			currentSprite.setX(x);
			
			if(x == currentSprite.getX()) {
				setResult(PASS);
			} else {
				TestLog.debug("[TestCase27s] [execute] Expected values is " + x
						+ "Actual values x:" + x);
				setResult(FAIL);
			}
			
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase27] [execute] GamesEngineException whle retrieveing size of a sprite"
							+ e.getErrorMessage());
			setResult(FAIL);
		}
	}

	public void unInit() {
		System.gc();
	}

}
