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
 *  File Name               :  TestCase8b.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.animation.MotionAnimation;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;

/**
 * 
 * The get angle API should get the angle without any exception
 * 
 */
public class TestCase8b extends TestCase {

	private MotionAnimation motionAnimation = null;

	private int angle;

	boolean testCasePassed = false;

	public boolean init(String sequenceId, TestCaseParam tcp) {

		motionAnimation = new MotionAnimation();
		angle = ParameterExtractor.getIntParamValue(tcp, "angle");
		motionAnimation.setAngle(angle);
		return true;
	}

	public void execute() {
		try {
			motionAnimation.getAngle();
			testCasePassed = true;
		} catch (GamesEngineException e) {
			testCasePassed = false;
		}

		if (testCasePassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

	public void unInit() {
		System.gc();
	}

}
