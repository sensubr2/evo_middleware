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
 *  File Name               :  TestCase3d.java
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
 * Addition of collision interest of collision manager should not thrown any
 * exception
 * 
 */
public class TestCase3d extends TestCase implements CollisionListener {

	private TestCaseParam tc = null;

	private int xValue1, yValue1, width1, height1 = 0;

	private int xValue2, yValue2, width2, height2 = 0;

	private boolean fill1 = false;

	private boolean fill2 = false;

	private int startangle1 = 0;

	private int startangle2 = 0;

	private int endangle1 = 0;

	private int endangle2 = 0;

	private Game game;

	private ArcSprite as1;

	private ArcSprite as2;

	private boolean testcasepassed = false;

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

		try {
			CollisionManager.getCollisionManager().addCollisionInterest(as1,
					as2, true);
			testcasepassed = true;
		} catch (Exception e) {
			testcasepassed = false;
			TestLog
					.debug("[TestCase3d] [execute] Exception caught while adding collision interest: Testcase faileds");
		}

		CollisionManager.getCollisionManager().setCollisionListener(this);
		game = Game.getInstance();
		game.start();
		
		if (testcasepassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	public void unInit() {
		System.gc();
	}

	public void onCollision(Sprite[] spr) {
		spr[0].getCollisionResult();
		spr[1].getCollisionResult();
	}

}
