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
 *  File Name               :  TestCase24c.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.animation.RotationAnimation;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Perform the set angle on Rotation Animation should not thrown any exception
 *  
 */
public class TestCase24c extends TestCase {

	private int steps = 0;

	private int angle = 0;

	public boolean init(String sequenceId, TestCaseParam tcp) {
		steps = ParameterExtractor.getIntParamValue(tcp, "steps");
		angle = ParameterExtractor.getIntParamValue(tcp, "angle");
		return true;
	}

	public void execute() {

		try {
			RotationAnimation rotationAnimation = new RotationAnimation(45,
					steps);
			rotationAnimation.setAngle(angle);
			setResult(PASS);
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase24c] [execute] Exception caught while perforing operation on RotationAnimation object");
			setResult(FAIL);
		}

	}

	public void unInit() {
		System.gc();
	}

}
