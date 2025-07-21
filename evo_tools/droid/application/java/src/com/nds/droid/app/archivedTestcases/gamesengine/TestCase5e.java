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
 *  File Name               :  TestCase5e.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.Game;
import com.nds.core.gamesengine.GamesEngineException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * The setFps() methods of Game class should not thrown any exception
 * 
 */
public class TestCase5e extends TestCase {

	private TestCaseParam tc = null;
	private Game game;
	private boolean testcasepassed = false;
	private int fpsCount;

	public boolean init(String sequenceId, TestCaseParam param) {
		tc = param;
		fpsCount = ParameterExtractor.getIntParamValue(tc, "fps_count");
		return true;
	}

	public void execute() {
		game = Game.getInstance();
		game.start();

		try {
			game.setFPS(fpsCount);
			testcasepassed = true;
		} catch (GamesEngineException e) {
			TestLog.debug("[TestCase5e] [execute] Error Message" + e.getErrorMessage());
			if (fpsCount > 0) {
				testcasepassed = false;
			} else {
				testcasepassed = true;
			}
			TestLog.debug("" + e);
		}

		if (testcasepassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	public void unInit() {
		System.gc();
		game.stop();
	}

}
