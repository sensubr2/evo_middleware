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
 *  File Name               :  TestCase3b.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.Game;
import com.nds.core.gamesengine.collision.CollisionListener;
import com.nds.core.gamesengine.collision.CollisionManager;
import com.nds.core.gamesengine.sprite.ArcSprite;
import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Test case to verify the collision results
 * 
 */

public class TestCase3b extends TestCase implements CollisionListener {

	private TestCaseParam tc = null;

	private ArcSprite as1, as2;

	private int xValue1, yValue1, width1, height1 = 0;

	private int xValue2, yValue2, width2, height2 = 0;

	private boolean fill1 = false;

	private boolean fill2 = false;

	private int startangle1 = 0;

	private int startangle2 = 0;

	private int endangle1 = 0;

	private int endangle2 = 0;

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
		as2 = new ArcSprite(xValue2, yValue2, width2, height2, startangle2,
				endangle2, fill2);
		CollisionManager.getCollisionManager().addCollisionInterest(as1, as2,
				true);
		Game gameInstace = Game.getInstance();
		gameInstace.start();
		try {
			CollisionManager.getCollisionManager().setCollisionListener(this);
		} catch (Exception e) {
			TestLog
					.debug("Exception caught Fail the test case"
							+ e.getMessage());
			setResult(FAIL);
		}
		stall(gamesengineSuite.STALL_TIME);
	}

	public void unInit() {
		CollisionManager.getCollisionManager().removeCollisionInterest(as1,
				as2, false);
		System.gc();
	}

	public void onCollision(Sprite[] collisionGroup) {

		TestLog
				.debug("[TestCase3b] [onCollision] The length of the collision group"
						+ collisionGroup.length);
		ArcSprite as1 = (ArcSprite) collisionGroup[0];
		if (xValue1 == as1.getX() && yValue1 == as1.getY()
				&& width1 == as1.getWidth() && height1 == as1.getHeight()) {
			TestLog
					.debug("[TestCase3b] [onCollision] Values set and values retrieved match");
			setResult(PASS);
		} else {
			TestLog
					.debug("[TestCase3b] [onCollision] Values set and values retrieved does not match xvalue1"
							+ as1.getX()
							+ "yvalue1"
							+ as1.getY()
							+ "height"
							+ as1.getHeight() + "width" + as1.getWidth());
			setResult(FAIL);
		}

	}
}
