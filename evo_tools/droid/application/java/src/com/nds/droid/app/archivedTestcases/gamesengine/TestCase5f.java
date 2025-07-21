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
 *  File Name               :  TestCase5f.java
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
 * The set listener of the games engine should not thrown any exception
 * 
 */
public class TestCase5f extends TestCase implements Runnable {

	private Game game;
	private boolean testcasepassed = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		game = Game.getInstance();
		try {
			game.setListener(this);
		} catch (Exception e) {
			testcasepassed = false;
		}
		game.start();
		stall(gamesengineSuite.STALL_TIME);
		return true;
	}

	public void execute() {

		if (testcasepassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

		game.stop();

	}

	public void unInit() {
		System.gc();
		game.stop();
	}

	public void run() {
		testcasepassed = true;
		TestLog.debug("testcase 5f: Running !");
	}

}
