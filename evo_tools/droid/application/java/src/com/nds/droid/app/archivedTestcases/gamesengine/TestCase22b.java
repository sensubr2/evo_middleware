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
 *  File Name               :  TestCase22b.java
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
 * Create collision sprite using parameterized constructor
 * 
 */
public class TestCase22b extends TestCase {

	private int xOffset;

	private int yOffset;

	private int radius;

	int testCaseType = -1;

	boolean testCasePassed = false;

	public boolean init(String sequenceId, TestCaseParam param) {

		xOffset = ParameterExtractor.getIntParamValue(param, "xOffset");
		yOffset = ParameterExtractor.getIntParamValue(param, "yOffset");
		radius = ParameterExtractor.getIntParamValue(param, "radius");
		
		return true;
	}

	public void execute() {

		CircleCollisionArea circlCircleCollisionArea = new CircleCollisionArea(xOffset, yOffset, radius);

		try {
			new CollisionSprite(circlCircleCollisionArea);
			setResult(PASS);
		}catch(GamesEngineException e) {
			TestLog
					.debug("[TestCase22b] [execute] GamesEngine Exception while creation of collision sprite"
							+ e.getErrorMessage());
			setResult(FAIL);
		}
		
	}

	public void unInit() {
		System.gc();
	}

}
