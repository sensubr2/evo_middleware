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
 *  File Name               :  TestCase8c.java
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
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Validate the angle using set and get angle methods
 * 
 */
public class TestCase8c extends TestCase {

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
			int currentAngle = motionAnimation.getAngle();
			TestLog.debug("[TestCase8c] [execute] comparing two angles: "+angle+", "+currentAngle);
			if (angle == currentAngle) {
				testCasePassed = true;
			} else {
				TestLog
						.debug("[TestCase8c] [execute] Mismatach in the angle set and retrieved Expected angled"
								+ angle + "Actual angle" + currentAngle);
				testCasePassed = false;
			}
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
