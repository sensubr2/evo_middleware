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
import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Validate the type of a collision sprite
 * 
 */
public class TestCase22c extends TestCase {

	private int xOffset;

	private int yOffset;

	private int radius;

	int testCaseType = -1;


	public boolean init(String sequenceId, TestCaseParam param) {

		xOffset = ParameterExtractor.getIntParamValue(param, "xOffset");
		yOffset = ParameterExtractor.getIntParamValue(param, "yOffset");
		radius = ParameterExtractor.getIntParamValue(param, "radius");
		
		return true;
	}

	public void execute() {

		CircleCollisionArea circlCircleCollisionArea = new CircleCollisionArea(
				xOffset, yOffset, radius);

		try {
			CollisionSprite collisionSprite = new CollisionSprite(
					circlCircleCollisionArea);
			TestLog.debug("[TestCase22c] [execute] Check the condition ");
			if (collisionSprite.getType() == Sprite.TYPE_COLLISION) {
				setResult(PASS);
			} else {
				setResult(FAIL);
				TestLog
						.debug("[TestCase22c] [execute] Invalid Sprite type found"
								+ Sprite.TYPE_COLLISION);
			}
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase22c] [execute] GamesEngine Exception while creation of collision sprite"
							+ e.getErrorMessage());
			setResult(FAIL);
		}
		

	}

	public void unInit() {
		System.gc();
	}

}
