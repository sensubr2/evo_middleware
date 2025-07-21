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
 *  File Name               :  TestCase27n.java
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
 * 
 *Validate the pen height of a sprite
 */
public class TestCase27n extends TestCase {

	private Sprite currentSprite;

	private int penHieght;

	public boolean init(String sequenceId, TestCaseParam param) {
		currentSprite = gamesengineSuite.getSpriteToBeTested(ParameterExtractor
				.getIntParamValue(param, "spriteType"));
		penHieght = ParameterExtractor.getIntParamValue(param, "penHeight");
		return true;
	}

	public void execute() {
		try {
			currentSprite.setPenHeight(penHieght);

			if (penHieght == currentSprite.getPenHeight()) {
				setResult(PASS);
			} else {
				TestLog.debug("[TestCase27n] [execute] Expected pen height"
						+ penHieght + "actual height"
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
