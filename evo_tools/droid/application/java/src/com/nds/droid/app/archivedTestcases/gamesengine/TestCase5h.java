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
 *  File Name               :  TestCase5h.java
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
 * The Game.stop() of Game instance should not thrown any exception
 * 
 */
public class TestCase5h extends TestCase implements Runnable {
	private Game game;
	private boolean testcasepassed;

	public boolean init(String sequenceId, TestCaseParam param) {
		return true;
	}

	public void execute() {
		game = Game.getInstance();
		game.start();
		stall(gamesengineSuite.STALL_TIME);
		try {
			game.stop();
			testcasepassed = true;
		} catch (Exception e) {
			TestLog
					.debug("[TestCase5h] [execute] Execption caught while stoping the game insatance");
			testcasepassed = false;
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
		game.stop();
		System.gc();
	}

}
