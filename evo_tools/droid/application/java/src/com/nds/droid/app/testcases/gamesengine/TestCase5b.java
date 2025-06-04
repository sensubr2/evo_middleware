/***************************************************************************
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
 *  File Name               :  TestCase5b.java
 *  Author                  :  Prathik R
 *
 ******************************************************************************/

package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.Game;
import com.nds.core.gamesengine.LayerManager;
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
 * Validate the fps values after successful creation of arc sprite's which
 * collide with each other *
 */
public class TestCase5b extends TestCase implements CollisionListener {

	private TestCaseParam tc = null;

	private int xValue1, yValue1;

	private int xValue2, yValue2, width2, height2 = 0;

	private final boolean fill1 = false;

	private final boolean fill2 = false;

	private Game game;

	private ArcSprite as1;

	private ArcSprite as2;

	private int startangle1 = 0;

	private int startangle2 = 0;

	private int endangle1 = 0;

	private int endangle2 = 0;

	private boolean testcasepassed = false;

	int fpsCount = 0;

	public boolean init(String sequenceId, TestCaseParam param) {
		tc = param;
		xValue1 = ParameterExtractor.getIntParamValue(tc, "x1");
		yValue1 = ParameterExtractor.getIntParamValue(tc, "y1");
		xValue2 = ParameterExtractor.getIntParamValue(tc, "x2");
		yValue2 = ParameterExtractor.getIntParamValue(tc, "y2");
		width2 = ParameterExtractor.getIntParamValue(tc, "width2");
		height2 = ParameterExtractor.getIntParamValue(tc, "height2");
		startangle1 = ParameterExtractor.getIntParamValue(tc, "startangle1");
		startangle2 = ParameterExtractor.getIntParamValue(tc, "startangle2");
		endangle1 = ParameterExtractor.getIntParamValue(tc, "endangle1");
		endangle2 = ParameterExtractor.getIntParamValue(tc, "endangle2");
		fpsCount = ParameterExtractor.getIntParamValue(tc, "fps_count");
		return true;
	}

	public void execute() {
		game = Game.getInstance();
		game.setFPS(fpsCount);
		as1 = new ArcSprite(xValue1, yValue1, width2, height2, startangle1,
				endangle1, fill1);
		as2 = new ArcSprite(xValue2, yValue2, width2, height2, startangle2,
				endangle2, fill2);
		TestLog.debug("Created arc sprite objects");
		CollisionManager.getCollisionManager().addCollisionInterest(as1, as2,
				true);
		CollisionManager.getCollisionManager().setCollisionListener(this);
		
		LayerManager.getInstance().add(as1);
		LayerManager.getInstance().add(as2);
		game.start();

		int fpsGot = -1;
		fpsGot = game.getFPS();
		if (fpsGot == fpsCount) {
			testcasepassed = true;
		} else {
			testcasepassed = false;
		}

		game.update();

		if (testcasepassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

	public void unInit() {
		CollisionManager.getCollisionManager().removeCollisionInterest(as1, as2, true);
		LayerManager.getInstance().remove(as1);
		LayerManager.getInstance().remove(as2);
		as1 = as2 = null;
		game.stop();
		System.gc();
	}

	public void onCollision(Sprite[] spr) {
		spr[0].getCollisionResult();
		spr[1].getCollisionResult();
	}

}
