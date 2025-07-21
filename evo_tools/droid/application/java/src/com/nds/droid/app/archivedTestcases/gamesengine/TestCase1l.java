/****************************************************************************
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
 *  File Name               :  TestCase1l.java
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
 *  Perform removeAll from the sprites should not thrown any exception 
 *
 */
public class TestCase1l extends TestCase implements AnimationListener  {

	private Sprite spriteToBeTested;
	private Animation animationToBeAdded;

	public boolean init(String sequenceId, TestCaseParam param) {
		spriteToBeTested = gamesengineSuite
				.getSpriteToBeTested(ParameterExtractor.getIntParamValue(param,
						"spriteType"));
		animationToBeAdded = new MotionAnimation(10);
		spriteToBeTested.addAnimation(animationToBeAdded);
		spriteToBeTested.setAnimationListener(this);
		animationToBeAdded.setStartDelay(10);
		animationToBeAdded.setCallbackType(AnimationListener.ANIMATION_STARTED);
		spriteToBeTested.startAnimation(animationToBeAdded);
		
		return true;
	}

	public void execute() {

		try {
			TestLog.debug("[TestCase1l] [execute] Before start animation "
					+ spriteToBeTested.getX() + "Ypostion" + spriteToBeTested.getY());
			Point point = spriteToBeTested.getPosition();
			TestLog.debug("[TestCase1l] [execute] position before " + point.x + point.y);
			spriteToBeTested.removeAllAnimations();
			stall(gamesengineSuite.STALL_TIME);
			setResult(PASS);
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase27b] [execute] GamesEngineException while adding animation to ARC sprite"
							+ e.getErrorMessage());
			setResult(FAIL);
		}
	}

	public void unInit() {
		TestLog.debug("[TestCase1l] [execute] After animation Finished"
				+ spriteToBeTested.getX() + "Ypostion"
				+ spriteToBeTested.getY() + "Current Animation state"
				+ animationToBeAdded.getState() + ANIMATION_STARTED);
		Point point = spriteToBeTested.getPosition();
		TestLog.debug("[TestCase1l] [execute] Postion after " + point.x + point.y);
		System.gc();
	}

	public void animationStatusChanged(Animation[] animations, Sprite sprite) {
		TestLog.debug("[TestCase1l] [animationStatusChanged] Callback Recieved");
	}

	
}
