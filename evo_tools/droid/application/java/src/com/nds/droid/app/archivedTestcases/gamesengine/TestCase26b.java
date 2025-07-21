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
 *  File Name               :  TestCase26b.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

/**
 * Validate type of wrap animation
 */
import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.animation.Animation;
import com.nds.core.gamesengine.animation.WrapAnimation;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

public class TestCase26b extends TestCase {

	private int offsetX, offsetY, steps;

	public boolean init(String sequenceId, TestCaseParam param) {
		offsetX = ParameterExtractor.getIntParamValue(param, "offsetX");
		offsetY = ParameterExtractor.getIntParamValue(param, "offsetY");
		steps = ParameterExtractor.getIntParamValue(param, "steps");
		return true;
	}

	public void execute() {
		try {
			WrapAnimation wrapAnimation= new WrapAnimation(offsetX, offsetY, steps);
			if (wrapAnimation.getType() == Animation.ANIMATION_TYPE_WRAP)
				setResult(PASS);
			else {
				TestLog.debug("[TestCase25b] [execute] Invalid animation type found");
				setResult(FAIL);
			}
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase25a] [execute] Failed to create ScaleAnimation" + e.getErrorMessage());
			setResult(FAIL);
		}
	}

	public void unInit() {
		System.gc();
	}

}
