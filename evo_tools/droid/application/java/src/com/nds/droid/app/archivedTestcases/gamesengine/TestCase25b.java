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
 *  File Name               :  TestCase25b.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

/**
 * Validate type of scale animation
 */
import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.animation.Animation;
import com.nds.core.gamesengine.animation.ScaleAnimation;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

public class TestCase25b extends TestCase {

	private int scaleX, scaleY, steps;

	public boolean init(String sequenceId, TestCaseParam param) {
		scaleX = ParameterExtractor.getIntParamValue(param, "scaleX");
		scaleY = ParameterExtractor.getIntParamValue(param, "scaleY");
		steps = ParameterExtractor.getIntParamValue(param, "steps");
		return true;
	}

	public void execute() {
		try {
			ScaleAnimation scaleAnimation = new ScaleAnimation(scaleX, scaleY,
					steps);
			if (scaleAnimation.getType() == Animation.ANIMATION_TYPE_SCALE)
				setResult(PASS);
			else {
				TestLog.debug("[TestCase25b] [execute] Invalid animation type found");
				setResult(FAIL);
			}
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase25a] [execute] Failed to create ScaleAnimation");
			setResult(FAIL);
		}
	}

	public void unInit() {
		System.gc();
	}

}
