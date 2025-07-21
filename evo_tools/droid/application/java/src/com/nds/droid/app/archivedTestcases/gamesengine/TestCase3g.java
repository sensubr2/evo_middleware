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
 *  File Name               :  TestCase3g.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.Game;
import com.nds.core.gamesengine.GamesEngineException;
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
 * Validate the collision result after collision
 * 
 */
public class TestCase3g extends TestCase implements CollisionListener {

	private TestCaseParam tc = null;

	private Game game;

	private ArcSprite as1, as2;

	private int xValue1, yValue1, width1, height1 = 0;

	private int xValue2, yValue2, width2, height2 = 0;

	private boolean fill1 = false;

	private boolean fill2 = false;

	private int startangle1 = 0;

	private int startangle2 = 0;

	private int endangle1 = 0;

	private int endangle2 = 0;

	private boolean callBackRecieved = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		tc = param;
		xValue1 = ParameterExtractor.getIntParamValue(tc, "x1");
		yValue1 = ParameterExtractor.getIntParamValue(tc, "y1");
		width1 = ParameterExtractor.getIntParamValue(tc, "width1");
		height1 = ParameterExtractor.getIntParamValue(tc, "height1");
		xValue2 = ParameterExtractor.getIntParamValue(tc, "x2");
		yValue2 = ParameterExtractor.getIntParamValue(tc, "y2");
		width2 = ParameterExtractor.getIntParamValue(tc, "width2");
		height2 = ParameterExtractor.getIntParamValue(tc, "height2");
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
		TestLog.debug("[TestCase3g] [execute] Setting the collision listener");
		game = Game.getInstance();
		game.start();
		try {
			CollisionManager.getCollisionManager().setCollisionListener(this);
			stall(gamesengineSuite.STALL_TIME);
		} catch (GamesEngineException e) {
			TestLog.debug("GamesEngineException" + e.getErrorMessage());
		}
	}

	public void unInit() {

		CollisionManager.getCollisionManager().removeCollisionInterest(as1,
				as2, false);
		if (callBackRecieved) {
			setResult(PASS);
		} else {
			TestLog
					.debug("[TestCase3g] [unInit] Fail to recieve the required callback");
			setResult(FAIL);
		}
	}

	public void onCollision(Sprite[] collisionGroup) {

		TestLog.debug("[TestCase3g] [onCollision] Required call back recieved"
				+ collisionGroup.length);
		TestLog.debug("[TestCase3g] [onCollision] Stopping.");
		game.stop();

		if (CollisionManager.checkCollision(as1, as2)) {
			callBackRecieved = true;
		} else {
			TestLog
					.debug("[TestCase3g] [onCollision] Failed to validate collision results"
							+ CollisionManager.getCollisionManager()
									.getCollisionResult().length
							+ CollisionManager.checkCollision(as1, as2));
		}
	}

}
