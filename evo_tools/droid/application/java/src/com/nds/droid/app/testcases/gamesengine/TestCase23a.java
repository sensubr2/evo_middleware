/****************************************************************************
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
 *  File Name               :  TestCase23a.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.animation.MotionAnimation;
import com.nds.core.gamesengine.animation.MultiFrameAnimation;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Create a Multiframe animation object using
 * MultiFrameAnimation(retainFrame,steps) constructor
 * 
 */
public class TestCase23a extends TestCase {

	private int steps = 0;

	private int testCaseType = -1;

	private boolean testcasePassed = false;

	MotionAnimation motionAnimation;

	public boolean init(String sequenceId, TestCaseParam tcp) {
		steps = ParameterExtractor.getIntParamValue(tcp, "steps");
		testCaseType = ParameterExtractor.getIntParamValue(tcp, "testCaseType");
		return true;
	}

	public void execute() {
		if (testCaseType == 1) {
			try {
				new MultiFrameAnimation(true, steps);
				testcasePassed = true;
			} catch (GamesEngineException e) {
				TestLog
						.debug("[TestCase23a] [execute] Exception caught while creating a motion animation "
								+ "object");
				testcasePassed = false;
			}
		} else {
			try {
				motionAnimation = new MotionAnimation(steps);
				testcasePassed = false;
			} catch (GamesEngineException e) {
				TestLog
						.debug("[TestCase23a] [execute] Exception caught when passed negative step value test case passed");
				testcasePassed = true;
			}
		}
		
		if (testcasePassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	public void unInit() {
		System.gc();
	}

}
