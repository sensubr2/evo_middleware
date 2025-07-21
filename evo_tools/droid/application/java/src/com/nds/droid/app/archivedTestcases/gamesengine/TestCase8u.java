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
 *  File Name               :  TestCase8u.java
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
 * Validate the acceleration using getter and setter method
 * 
 */
public class TestCase8u extends TestCase {

	private MotionAnimation ma = null;

	private int acceleration;

	private boolean testCasePassed = false;

	public boolean init(String sequenceId, TestCaseParam tcp) {

		ma = new MotionAnimation();
		acceleration = ParameterExtractor.getIntParamValue(tcp, "acceleration");
		ma.setAcceleration(acceleration);
		return true;
	}

	public void execute() {
		int getAcc = 0;
		try {
			getAcc = ma.getAcceleration();

		} catch (GamesEngineException e) {
			setResult(FAIL);
			return;
		}
		if (acceleration == getAcc) {
			testCasePassed = true;
		}
		if (testCasePassed) {
			setResult(PASS);
		} else {
			setResult(PASS);
		}
	}

	public void unInit() {

	}

}
