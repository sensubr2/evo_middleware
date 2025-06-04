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
 *  File Name               :  TestCase27z.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;


import java.awt.Point;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.animation.Animation;
import com.nds.core.gamesengine.animation.AnimationListener;
import com.nds.core.gamesengine.animation.MotionAnimation;
import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 *
 *  Perform a reset animation on a sprite object should not thrown any exception
 *
 */
public class TestCase27z extends TestCase {

	private Sprite spriteToBeTested;
	private Animation animationToBeAdded;

	public boolean init(String sequenceId, TestCaseParam param) {
		spriteToBeTested = gamesengineSuite
				.getSpriteToBeTested(ParameterExtractor.getIntParamValue(param,
						"spriteType"));
		animationToBeAdded = new MotionAnimation(10);
		
		spriteToBeTested.addAnimation(animationToBeAdded);
		animationToBeAdded.setStartDelay(10);
		animationToBeAdded.setCallbackType(AnimationListener.ANIMATION_STARTED);
		spriteToBeTested.startAnimation(animationToBeAdded);
		stall(gamesengineSuite.STALL_TIME);
		return true;
	}

	public void execute() {

		try {
			spriteToBeTested.stopAnimation(animationToBeAdded);
			spriteToBeTested.resetAnimation(animationToBeAdded);
			setResult(PASS);
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase27w] [execute] GamesEngineException while adding animation to ARC sprite"
							+ e.getErrorMessage());
			setResult(FAIL);
		}
	}

	public void unInit() {
		Point point = spriteToBeTested.getPosition();
		TestLog.debug("[TestCase27z] [execute] Postion after " + point.x + point.y);
		System.gc();
	}

}
