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
 *  File Name               :  TestCase8s.java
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
 * Validate the speed values using getters and setters
 * 
 */
public class TestCase8r extends TestCase {

	private MotionAnimation motionAnimation = null;

	private int speed;

	public boolean init(String sequenceId, TestCaseParam tcp) {

		motionAnimation = new MotionAnimation();
		speed = ParameterExtractor.getIntParamValue(tcp, "speed");
		return true;
	}

	public void execute() {

		try {

			motionAnimation.setSpeed(speed);
			int currentSpeed = motionAnimation.getSpeed();
			if (currentSpeed == speed) {
				setResult(PASS);
			} else {
				setResult(FAIL);
			}

		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase8s] [execute] Exception caught: Testcase failed"
							+ e.getMessage());
			setResult(FAIL);
		}

	}

	public void unInit() {
		System.gc();
	}

}
