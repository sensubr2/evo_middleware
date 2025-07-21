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
 *  File Name               :  TestCase8o.java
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
 * Validate the Gravity values using getters and setters
 * 
 */
public class TestCase8o extends TestCase {

	private MotionAnimation motionAnimation = null;

	private int gravity;

	public boolean init(String sequenceId, TestCaseParam tcp) {

		motionAnimation = new MotionAnimation();
		gravity = ParameterExtractor.getIntParamValue(tcp, "gravity");
		return true;
	}

	public void execute() {

		try {

			motionAnimation.setGravity(gravity);
			int currentGravity = motionAnimation.getGravity();
			if (currentGravity == gravity) {
				setResult(PASS);
			} else {
				setResult(FAIL);
			}

		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase8o] [execute] Exception caught: Testcase failed"
							+ e.getMessage());
			setResult(FAIL);
		}

	}

	public void unInit() {
		System.gc();
	}

}
