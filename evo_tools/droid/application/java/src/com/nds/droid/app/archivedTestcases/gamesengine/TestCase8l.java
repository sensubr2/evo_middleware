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
 *  File Name               :  TestCase8l.java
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
 * Validate the friction values using getters and setters
 * 
 */
public class TestCase8l extends TestCase {

	private MotionAnimation motionAnimation = null;

	private int friction;

	public boolean init(String sequenceId, TestCaseParam tcp) {

		motionAnimation = new MotionAnimation();
		friction = ParameterExtractor.getIntParamValue(tcp, "friction");
		return true;
	}

	public void execute() {

		try {

			motionAnimation.setFriction(friction);
			int currentFriction = motionAnimation.getFriction();
			if (currentFriction == friction) {
				setResult(PASS);
			} else {
				setResult(FAIL);
			}

		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase8l] [execute] Exception caught: Testcase failed"
							+ e.getMessage());
			setResult(FAIL);
		}

	}

	public void unInit() {
		System.gc();
	}

}
