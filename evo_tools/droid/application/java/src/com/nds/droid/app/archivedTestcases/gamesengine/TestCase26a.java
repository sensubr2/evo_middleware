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
 *  File Name               :  TestCase26a.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.animation.WrapAnimation;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Create a wrap operation should not thrown any exception
 *
 */
public class TestCase26a extends TestCase {

	private int offsetX, offsetY, steps;

	public boolean init(String sequenceId, TestCaseParam param) {

		offsetX = ParameterExtractor.getIntParamValue(param, "offsetX");
		offsetY = ParameterExtractor.getIntParamValue(param, "offsetY");
		steps = ParameterExtractor.getIntParamValue(param, "steps");
		return true;
	}

	public void execute() {
		if (steps > 0) {
			try {
				new WrapAnimation(offsetX, offsetY, steps);
				setResult(PASS);
			} catch (GamesEngineException e) {
				TestLog
						.debug("[TestCase26a] [execute] GamesEngine Exception while performin"
								+ e.getErrorMessage());
				setResult(FAIL);
			}
		} else {
			try {
				new WrapAnimation(offsetX, offsetY, steps);
				TestLog.debug("[TestCase26a] [execute] Expection expected with negative value");
				setResult(FAIL);
			}catch (GamesEngineException e) {
				TestLog.debug("[TestCase26a] [execute] Expection caught when negative value passed");
				setResult(PASS);
			}
			
		}
	}

	public void unInit() {
	}

}
