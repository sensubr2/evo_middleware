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
 *  File Name               :  TestCase22c.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.collision.CircleCollisionArea;
import com.nds.core.gamesengine.sprite.CollisionSprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 *	Performing a transform operation on collision sprite should not thrown any exception
 * 
 */
public class TestCase22d extends TestCase {

	private int xOffset;

	private int yOffset;

	private int radius;

	private int wrapx,wrapy,scalex,scaley,rotationAngle; 

	public boolean init(String sequenceId, TestCaseParam param) {

		xOffset = 30;
		yOffset = 40;
		radius = 20;
		wrapx = ParameterExtractor.getIntParamValue(param, "Wrapx");
		wrapy = ParameterExtractor.getIntParamValue(param, "Wrapy");
		scalex = ParameterExtractor.getIntParamValue(param, "scalex");
		scaley = ParameterExtractor.getIntParamValue(param, "scaley");
		rotationAngle = ParameterExtractor.getIntParamValue(param,"rotationAngle");
		return true;
	}

	public void execute() {

		CircleCollisionArea circleCircleCollisionArea = new CircleCollisionArea(
				xOffset, yOffset, radius);
		try {
			CollisionSprite collisionSprite = new CollisionSprite(circleCircleCollisionArea);
			collisionSprite.transform(wrapx, wrapy, rotationAngle, scalex, scaley);
			setResult(PASS);
		}catch (GamesEngineException e) {
			TestLog.debug("[TestCase22d] [execute] GamesEngineException while performing a tranform operation on collision" +
					" sprite ");
			setResult(FAIL);
		}
	}

	public void unInit() {
		System.gc();
	}

}
