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
 *  File Name               :  TestCase12e.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.collision.CollisionListener;
import com.nds.core.gamesengine.collision.CollisionManager;
import com.nds.core.gamesengine.collision.CollisionResult;
import com.nds.core.gamesengine.sprite.ArcSprite;
import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Create a Collision result object using the constructor CollisionResult(Sprite
 * sprite) should not thrown any exception
 * 
 */

public class TestCase12f extends TestCase implements CollisionListener {

	private TestCaseParam tc = null;

	private ArcSprite as1;

	private int xValue1, yValue1, width1, height1 = 0;

	private int xValue2, yValue2, width2, height2 = 0;

	private boolean fill1 = false;

	private boolean fill2 = false;

	private int startangle1 = 0;

	private int startangle2 = 0;

	private int endangle1 = 0;

	private int endangle2 = 0;

	private boolean testCasePassed = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		tc = param;

		xValue1 = ParameterExtractor.getIntParamValue(tc, "x1");
		TestLog.debug("xValue1:" + xValue1);
		yValue1 = ParameterExtractor.getIntParamValue(tc, "y1");
		TestLog.debug("yValue1:" + yValue1);
		width1 = ParameterExtractor.getIntParamValue(tc, "width1");
		TestLog.debug("width1:" + width1);
		height1 = ParameterExtractor.getIntParamValue(tc, "height1");
		TestLog.debug("height1:" + height1);

		xValue2 = ParameterExtractor.getIntParamValue(tc, "x2");
		TestLog.debug("xValue2:" + xValue2);
		yValue2 = ParameterExtractor.getIntParamValue(tc, "y2");
		TestLog.debug("yValue2:" + yValue2);
		width2 = ParameterExtractor.getIntParamValue(tc, "width2");
		TestLog.debug("width2:" + width2);
		height2 = ParameterExtractor.getIntParamValue(tc, "height2");

		TestLog.debug("height2:" + height2);
		startangle1 = ParameterExtractor.getIntParamValue(tc, "startangle1");
		startangle2 = ParameterExtractor.getIntParamValue(tc, "startangle2");

		endangle1 = ParameterExtractor.getIntParamValue(tc, "endangle1");
		endangle2 = ParameterExtractor.getIntParamValue(tc, "endangle2");

		return true;
	}

	public void execute() {
		as1 = new ArcSprite(xValue1, yValue1, width1, height1, startangle1,
				endangle1, fill1);
		ArcSprite as2 = new ArcSprite(xValue2, yValue2, width2, height2,
				startangle2, endangle2, fill2);
		CollisionManager.getCollisionManager().addCollisionInterest(as1, as2,
				true);

		try {
			CollisionManager.getCollisionManager().setCollisionListener(this);
			stall(gamesengineSuite.STALL_TIME);
		} catch (Exception e) {
			TestLog
					.debug("Exception caught Fail the test case"
							+ e.getMessage());
			setResult(FAIL);
		}

	}

	public void unInit() {
		if (testCasePassed) {
			setResult(PASS);
		} else {
			TestLog.debug("[TestCase12a] [unInit] Failed to get callback");
		}
	}

	public void onCollision(Sprite[] collisionGroup) {

		try {
			stall(gamesengineSuite.STALL_TIME);
			CollisionResult collisionResult = new CollisionResult(as1);
			collisionResult.unlink(as1);
			if (collisionResult.getSprites().length == 1) {
				testCasePassed = true;
				TestLog
						.debug("[TestCase12f] [onCollision] Collision result successfully created");
			} else {
				TestLog
						.debug("[TestCase12e] [onCollision] mismatch in the count of the collision array");
				testCasePassed = false;
			}
		} catch (Exception e) {
			TestLog
					.debug("[TestCase12a] [onCollision] Exception creation while creating collision result object ");
			testCasePassed = false;
		}

	}
}
