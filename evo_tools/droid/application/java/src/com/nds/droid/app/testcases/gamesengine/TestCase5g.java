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
 *  File Name               :  TestCase5g.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.Game;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * The start API of the game class should not thrown any exception
 * 
 */
public class TestCase5g extends TestCase implements Runnable {
	private Game game;
	private boolean testcasepassed = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		return true;
	}

	public void execute() {
		game = Game.getInstance();
		try {
			game.start();
			testcasepassed = true;
		} catch (Exception e) {
			testcasepassed = false;
			TestLog
					.debug("[TestCase5g] [execute] Exception caught while GAme start: Test Case failed");
		}

		if (testcasepassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	public void run() {
	}

	public void unInit() {
		if(testcasepassed)
		{
			game.stop();
		}
		System.gc();
	}

}
