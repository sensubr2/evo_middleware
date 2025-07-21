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
 *  Task/Module Name        :  VOD
 *  File Name               :  TestCase25a.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

/**
 * Create a scale animation using constructor ScaleAnimation(scaleX,scaleY,steps)
 */
import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.animation.ScaleAnimation;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

public class TestCase25a extends TestCase {

	private int scaleX, scaleY, steps;

	public boolean init(String sequenceId, TestCaseParam param) {
		scaleX = ParameterExtractor.getIntParamValue(param, "scaleX");
		scaleY = ParameterExtractor.getIntParamValue(param, "scaleY");
		steps = ParameterExtractor.getIntParamValue(param, "steps");
		return true;
	}

	public void execute() {
		if (steps >= 0) {
			try {
				new ScaleAnimation(scaleX, scaleY, steps);
				setResult(PASS);
			} catch (GamesEngineException e) {
				TestLog
						.debug("[TestCase25a] [execute] Failed to create ScaleAnimation");
				setResult(FAIL);
			}
		} else {
			try {
				new ScaleAnimation(scaleX, scaleY, steps);
				TestLog.debug("[TestCase25a] [execute] Sucessfully created scale animation using negative steps " +
						"TestCase failed");
				setResult(FAIL);
			}catch (GamesEngineException e) {
				TestLog
						.debug("[TestCase25a] [execute] Exception caught with negative step Test case Passed");
				setResult(PASS);
			}
		}
	}

	public void unInit() {
		System.gc();
	}

}
