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
 *  File Name               :  TestCase5a.java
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
 * Validate the fps values using setFps and getFps
 * 
 */
public class TestCase5a extends TestCase {

	private TestCaseParam tc = null;

	private boolean testcasepassed = false;

	private Game game;

	private int fpsCount;

	public boolean init(String sequenceId, TestCaseParam param) {
		tc = param;
		fpsCount = ParameterExtractor.getIntParamValue(tc, "fpsCount");

		return true;
	}

	public void execute() {
		game = Game.getInstance();
		try {
			game.start();
			game.setFPS(fpsCount);

			int currentFpsCount = game.getFPS();
			if (currentFpsCount != fpsCount) {
				TestLog.debug("[TestCase5a] [execute] Expected and observed: "
						+ fpsCount + "," + currentFpsCount);
				testcasepassed = false;
			} else {
				testcasepassed = true;
			}
		} catch (GamesEngineException e) {
			if (fpsCount <= 0) {
				testcasepassed = true;
			} else {
				testcasepassed = false;
			}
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
