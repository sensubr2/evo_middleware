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
 *  File Name               :  TestCase27b.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.animation.Animation;
import com.nds.core.gamesengine.animation.MotionAnimation;
import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 *
 *  Add animation to ARC sprite should not thrown any exception
 *
 */
public class TestCase27b extends TestCase {

	private Sprite spriteToBeTested;
	private Animation animationToBeAdded;

	public boolean init(String sequenceId, TestCaseParam param) {
		spriteToBeTested = gamesengineSuite
				.getSpriteToBeTested(ParameterExtractor.getIntParamValue(param,
						"spriteType"));
		animationToBeAdded = new MotionAnimation(10);
		return true;
	}

	public void execute() {

		try {
			spriteToBeTested.addAnimation(animationToBeAdded);
			setResult(PASS);
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase27b] [execute] GamesEngineException while adding animation to ARC sprite"
							+ e.getErrorMessage());
			setResult(FAIL);
		}
	}

	public void unInit() {
		spriteToBeTested.stopAnimation(animationToBeAdded);
		System.gc();
	}

}
